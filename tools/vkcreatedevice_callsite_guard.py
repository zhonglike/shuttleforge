#!/usr/bin/env python3
"""vkCreateDevice call-site anti-regression guard (B120 source scan,
B121 macro-expansion scan).

Formal scope (src/, include/, apps/): exactly one registered call site,
src/rhi/vulkan_backend.cpp, behind the B118 pre-creation isolation gate.

Source scan (always): direct call / bare reference / ProcAddr string
lookup / PFN type, comments stripped. Diagnostic probes under tools/
are registered separately and reported, not failed.

Preprocess scan (--preprocess, B121): every formal TU (src/, apps/
*.cpp/.cc/.cxx) is run through the compiler preprocessor
($CXX or --cxx, default c++); expanded text is searched with line
markers attributing each hit to its originating file. Only hits whose
origin is inside the formal scope count, so system Vulkan headers
(declaration, PFN typedef) are ignored while macro alias / token
pasting / multi-layer / cross-file macro calls originating in formal
code are caught. Any preprocessing failure is GUARD_ERROR (exit 2):
the guard never silently passes on incomplete input.

Source paste scan (B122): token-paste chains (a##b##...), paste-macro
invocations (CAT(vkCreate,Device) with CAT defined as a##b anywhere in
formal scope), object-like macro resolution of chain pieces, and
adjacent string-literal concatenation forming the name are detected in
every formal file regardless of #if 0 branches or whether any TU
includes the file -- closing the two B121 registered limits
(cond_branch_off_paste, unincluded_header_paste).

Known limits (registered, not claimed covered): runtime-constructed
lookup strings; dlsym on a symbol name built at runtime; paste pieces
that are themselves macro invocations with arguments; names formed by
char-array assembly. Exit 0 pass, 1 violation, 2 usage/io error.
"""
import argparse, concurrent.futures, json, os, re, shlex, subprocess, sys

REGISTERED = {"src/rhi/vulkan_backend.cpp": 1}
DIAGNOSTIC = {"tools/dual_device_init_probe.cpp": 1,
              "tools/isolation_lifecycle_probe.cpp": 1}
FORMAL_DIRS = ("src", "include", "apps")
TU_DIRS = ("src", "apps")
EXTS = (".cpp", ".h", ".hpp", ".cc", ".cxx")
TU_EXTS = (".cpp", ".cc", ".cxx")
PATTERNS = [
    ("call", re.compile(r"\bvkCreateDevice\s*\(")),
    ("bare_ref", re.compile(r"\bvkCreateDevice\b(?!\s*\()")),
    ("pfn_type", re.compile(r"\bPFN_vkCreateDevice\b")),
]
MARKER = re.compile(r'^# \d+ "([^"]+)"')

def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"),
                  text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)

def classify(line):
    """Return hit kind for one code line, or None."""
    if '"vkCreateDevice"' in line and re.search(
            r"ProcAddr|dlsym|GetProcAddress", line):
        return "string_lookup"
    code = re.sub(r'"(?:[^"\\]|\\.)*"', '""', line)
    for kind, pat in PATTERNS:
        if pat.search(code):
            return kind
    return None

TARGET = "vkCreateDevice"
IDENT = r"[A-Za-z_][A-Za-z0-9_]*"
PASTE_CHAIN = re.compile(rf"\b{IDENT}(?:\s*##\s*{IDENT})+\b")
OBJ_MACRO = re.compile(rf"^\s*#\s*define\s+({IDENT})\s+({IDENT})\s*$", re.M)
PASTE_MACRO = re.compile(
    rf"^\s*#\s*define\s+({IDENT})\(([^)]*)\)\s*(.+)$", re.M)
STRING_LIT = re.compile(r'"((?:[^"\\]|\\.)*)"')

def collect_macros(texts):
    """Object-like ident macros and paste function macros, formal scope."""
    obj, paste_fn = {}, {}
    for text in texts.values():
        for name, repl in OBJ_MACRO.findall(text):
            obj.setdefault(name, repl)
        for name, params, body in PASTE_MACRO.findall(text):
            ps = [p.strip() for p in params.split(",")]
            body = body.strip()
            if re.fullmatch(rf"{IDENT}(?:\s*##\s*{IDENT})+", body):
                pieces = [p.strip() for p in body.split("##")]
                if all(p in ps for p in pieces):
                    paste_fn[name] = [ps.index(p) for p in pieces]
    return obj, paste_fn

def resolve_piece(piece, obj, depth=0):
    while piece in obj and depth < 8:
        piece = obj[piece]
        depth += 1
    return piece

def scan_paste_forms(rel, text, obj, paste_fn):
    """Paste chains / paste-macro calls / adjacent strings forming the
    target name; sees #if 0 branches and unincluded headers (B122)."""
    hits = []
    lines = text.splitlines()
    code = re.sub(r'"(?:[^"\\]|\\.)*"', '""', text)
    for m in PASTE_CHAIN.finditer(code):
        pieces = [p.strip() for p in m.group(0).split("##")]
        joined = "".join(resolve_piece(p, obj) for p in pieces)
        if TARGET in joined:
            ln = code.count("\n", 0, m.start()) + 1
            hits.append((rel, ln, "paste_form",
                         lines[ln - 1].strip()[:120]))
    for name, order in paste_fn.items():
        for m in re.finditer(rf"\b{name}\s*\(([^()]*)\)", code):
            args = [a.strip() for a in m.group(1).split(",")]
            if len(args) <= max(order) or not all(
                    re.fullmatch(IDENT, a) for a in args):
                continue
            joined = "".join(resolve_piece(args[i], obj) for i in order)
            if TARGET in joined:
                ln = code.count("\n", 0, m.start()) + 1
                hits.append((rel, ln, "paste_macro_call",
                             lines[ln - 1].strip()[:120]))
    for i, line in enumerate(lines, 1):
        lits = STRING_LIT.findall(line)
        for j in range(len(lits) - 1):
            if lits[j] + lits[j + 1] == TARGET:
                hits.append((rel, i, "string_concat", line.strip()[:120]))
    return hits

def scan_source(root):
    hits, texts = [], {}
    for d in FORMAL_DIRS + ("tools",):
        base = os.path.join(root, d)
        if not os.path.isdir(base):
            continue
        for dirpath, _, files in os.walk(base):
            for fn in sorted(files):
                if not fn.endswith(EXTS):
                    continue
                path = os.path.join(dirpath, fn)
                rel = os.path.relpath(path, root)
                with open(path, encoding="utf-8", errors="replace") as f:
                    text = strip_comments(f.read())
                texts[rel] = text
                for i, line in enumerate(text.splitlines(), 1):
                    kind = classify(line)
                    if kind:
                        hits.append((rel, i, kind, line.strip()[:120]))
    formal_texts = {r: t for r, t in texts.items()
                    if not r.startswith("tools/")}
    obj, paste_fn = collect_macros(formal_texts)
    for rel, text in formal_texts.items():
        hits.extend(scan_paste_forms(rel, text, obj, paste_fn))
    return hits

def preprocess_one(args):
    root, rel, cxx, build_dir, cc_cmd = args
    if cc_cmd:
        # B122: exact build flags from compile_commands.json (defines,
        # includes, std, config), compile step replaced by -E.
        cmd, skip = [], False
        for tok in shlex.split(cc_cmd):
            if skip:
                skip = False
                continue
            if tok in ("-o", "-MF", "-MT", "-MQ"):
                skip = True
                continue
            if tok in ("-c", "-MD", "-MMD"):
                continue
            cmd.append(tok)
        cmd.append("-E")
    else:
        inc = [os.path.join(root, p) for p in
               ("include", "third_party", "third_party/stb",
                "third_party/imgui", ".")]
        if build_dir:
            inc.append(os.path.join(build_dir, "generated"))
        cmd = [cxx, "-E", "-std=c++20"] + [f"-I{p}" for p in inc
                                            if os.path.isdir(p)]
        cmd.append(os.path.join(root, rel))
    try:
        r = subprocess.run(cmd, capture_output=True, text=True,
                           timeout=300)
    except (OSError, subprocess.TimeoutExpired) as e:
        return rel, None, f"{type(e).__name__}: {e}"
    if r.returncode != 0:
        tail = r.stderr.strip().splitlines()
        return rel, None, tail[-1][:200] if tail else f"exit {r.returncode}"
    return rel, r.stdout, None

def load_compile_commands(root, build_dir):
    """{relpath: command} for formal TUs, or {} if unavailable."""
    if not build_dir:
        return {}
    path = os.path.join(build_dir, "compile_commands.json")
    if not os.path.isfile(path):
        return {}
    try:
        with open(path, encoding="utf-8") as f:
            entries = json.load(f)
    except (OSError, ValueError):
        return {}
    out = {}
    for e in entries:
        rel = os.path.relpath(e["file"], os.path.abspath(root))
        if rel.split(os.sep)[0] in TU_DIRS:
            out[rel] = e.get("command") or " ".join(e.get("arguments", []))
    return out

def scan_preprocessed(root, cxx, build_dir, jobs):
    tus = []
    for d in TU_DIRS:
        base = os.path.join(root, d)
        if not os.path.isdir(base):
            continue
        for dirpath, _, files in os.walk(base):
            for fn in sorted(files):
                if fn.endswith(TU_EXTS):
                    tus.append(os.path.relpath(
                        os.path.join(dirpath, fn), root))
    cc = load_compile_commands(root, build_dir)
    root_abs = os.path.abspath(root)
    hits, errors = [], []
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as ex:
        results = ex.map(preprocess_one,
                         [(root, rel, cxx, build_dir, cc.get(rel))
                          for rel in tus])
        for rel, text, err in results:
            if err is not None:
                errors.append((rel, err))
                continue
            origin = rel
            for line in text.splitlines():
                m = MARKER.match(line)
                if m:
                    origin = os.path.relpath(
                        os.path.abspath(m.group(1)), root_abs)
                    continue
                if origin.startswith("..") or not origin.startswith(
                        tuple(d + os.sep for d in FORMAL_DIRS)):
                    continue
                kind = classify(line)
                if kind:
                    hits.append((origin, 0, kind,
                                 f"via {rel}: {line.strip()[:100]}"))
    # Same origin line can repeat across TUs (header inline); dedupe by
    # origin+kind+text tail, keep first TU attribution.
    seen, uniq = set(), []
    for h in hits:
        key = (h[0], h[2], h[3].split(": ", 1)[-1])
        if key not in seen:
            seen.add(key)
            uniq.append(h)
    return uniq, errors, len(tus)

def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("root", nargs="?", default=".")
    ap.add_argument("--preprocess", action="store_true")
    ap.add_argument("--build-dir", default=None)
    ap.add_argument("--cxx", default=os.environ.get("CXX", "c++"))
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--registered", action="append", default=None,
                    help="relpath:count override (repeatable, tests)")
    a = ap.parse_args(argv[1:])
    root = a.root
    if not os.path.isdir(root):
        print(f"GUARD_ERROR root not a directory: {root}")
        return 2
    registered = dict(REGISTERED)
    if a.registered:
        registered = {}
        for item in a.registered:
            path, _, n = item.rpartition(":")
            registered[path] = int(n)
    hits = scan_source(root)
    formal = [h for h in hits if not h[0].startswith("tools/")]
    diag = [h for h in hits if h[0].startswith("tools/")]
    violations = []
    src_counts = {}
    for rel, line, kind, text in formal:
        if kind == "call":
            src_counts[rel] = src_counts.get(rel, 0) + 1
        if kind != "call" or rel not in registered:
            violations.append((rel, line, kind, text))
    pp_hits, pp_tus = [], 0
    if a.preprocess:
        pp_hits, errors, pp_tus = scan_preprocessed(
            root, a.cxx, a.build_dir, a.jobs)
        if errors:
            for rel, err in errors:
                print(f"GUARD_ERROR preprocess failed {rel}: {err}")
            print(f"VKCREATEDEVICE_CALLSITE_GUARD ERROR "
                  f"preprocess_failures={len(errors)}/{pp_tus}")
            return 2
        pp_counts = {}
        for rel, line, kind, text in pp_hits:
            if kind == "call":
                pp_counts[rel] = pp_counts.get(rel, 0) + 1
            if kind != "call" or rel not in registered:
                violations.append((rel, line, "pp_" + kind, text))
        for rel, want in registered.items():
            got = pp_counts.get(rel, 0)
            if got != want:
                violations.append((rel, 0, "pp_registered_count",
                                   f"expected {want}, found {got}"))
    else:
        for rel, want in registered.items():
            got = src_counts.get(rel, 0)
            if got != want:
                violations.append((rel, 0, "registered_count",
                                   f"expected {want} call site(s), "
                                   f"found {got}"))
    for rel, line, kind, text in formal:
        print(f"formal {rel}:{line} kind={kind} {text}")
    for rel, line, kind, text in pp_hits:
        print(f"preprocessed {rel} kind={kind} {text}")
    for rel, line, kind, text in diag:
        print(f"diagnostic_registered {rel}:{line} kind={kind} {text}")
    if violations:
        for rel, line, kind, text in violations:
            print(f"VIOLATION {rel}:{line} kind={kind} {text}")
        print(f"VKCREATEDEVICE_CALLSITE_GUARD FAIL "
              f"violations={len(violations)}")
        return 1
    print(f"VKCREATEDEVICE_CALLSITE_GUARD PASS formal_sites={len(formal)} "
          f"diagnostic_sites={len(diag)} preprocess_tus={pp_tus} "
          f"preprocessed_hits={len(pp_hits)}")
    return 0

if __name__ == "__main__":
    sys.exit(main(sys.argv))
