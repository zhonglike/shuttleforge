#!/usr/bin/env python3
"""Scan for MSVC C1054-risk initializer_list call arguments.

Background: Windows-host reverify5 (2026-12-27) failed both build
calibers at tests/test_m8_m11_advance47_aicl_m11.cpp:3637 with fatal
C1054 (initializer nesting too deep) on

    render_import_batch_deterministic_tail_console_merge(
        {serial, reversed}, {1, 4})

The 101st cut split deep-nested copy-init declarations
(chain depth >= 15 aggregate containment) but did not cover a braced
initializer_list argument whose elements are deep structs.  The
element type there, ImportBatchProgressReport, has containment chain
depth 6 and expanded member size 77; the same morphology with the
advance46 callee (return chain depth 16) compiled on MSVC, the
advance47 callee (return chain depth 17) did not.  Fixing only the
blow-up line would leave the identical morphology in the advance48-52
test TUs (each repeats the earlier layers), so every same-shape site
in the advance40-132 headers/tests is rewritten to explicit container
construction (default-init std::vector<T> + push_back, then pass the
variable).  Shallow braced arguments ({1, 4} worker counts,
std::vector<std::string> literals, empty {}, iterator pairs) are not
touched.

Deep-element criterion (calibrated on the advance47 blow-up):
  chain_depth(T) >= 15                      (101st-cut caliber), or
  chain_depth(T) >= 6 and expanded_size(T) >= 15
where chain_depth is the longest aggregate-containment chain through
struct members (vector<X> counts as X) and expanded_size is the
recursive member count.  ImportBatchProgressReport is 6 / 77.
Shallow examples stay below: int/std::string 0, ImportBatchHashChain-
Segment 1 / 5, VbvFourCategoryDryBatchInput 3 / 31 (return-braced in
m9m10 helpers, compiled on MSVC in reverify5 advance41-46 TUs),
AvOffsetSvgBatchItem 4 / 51 (same).

Flagged shapes, in advance40-132 headers + test TUs:
  1. braced direct call argument with a deep element expression
     (identifier / member access / call returning deep / explicit
     Deep{...}), or an empty/nested braced argument whose resolved
     parameter is a container of a deep element type;
  2. explicit container construction std::vector<Deep>{...} or
     std::vector<Deep>({...}) anywhere;
  3. braced return/assignment/declaration initializer with a deep
     element expression.
The hoisted push_back form is not flagged.

Usage:
  python3 tools/c1054_initializer_list_scan.py [--min 40] [--max 132]
  python3 tools/c1054_initializer_list_scan.py --self-test
Exit code 1 when TOTAL > 0.  Windows result stays NOT_VERIFIED until
the Windows-host single-TU probe + full reverify run.
"""

import argparse
import bisect
import collections
import glob
import os
import re
import sys

TOKEN = re.compile(
    r"""
    (?P<comment>//[^\n]*|/\*.*?\*/)
  | (?P<raw>R"([A-Za-z0-9_]*)\(.*?\)\3")
  | (?P<string>"(?:\\.|[^"\\])*")
  | (?P<char>'(?:\\.|[^'\\\n]){1,4}')
""",
    re.S | re.X,
)

CONTAINER = (
    r"(?:vector|array|optional|span|initializer_list|set|"
    r"unordered_set|list|deque)"
)


def strip(text):
    """Blank comments/strings/chars, preserving offsets and lines."""
    out = list(text)
    for m in TOKEN.finditer(text):
        for k in range(m.start(), m.end()):
            if out[k] != "\n":
                out[k] = " "
    return "".join(out)


def match(text, i, op, cl):
    depth = 0
    for j in range(i, len(text)):
        if text[j] == op:
            depth += 1
        elif text[j] == cl:
            depth -= 1
            if depth == 0:
                return j
    return -1


def split_args(s):
    parts, dp, db, dk, cur = [], 0, 0, 0, ""
    for ch in s:
        if ch == "(":
            dp += 1
        elif ch == "{":
            db += 1
        elif ch == "[":
            dk += 1
        elif ch == ")":
            dp -= 1
        elif ch == "}":
            db -= 1
        elif ch == "]":
            dk -= 1
        if ch == "," and dp == db == dk == 0:
            parts.append(cur)
            cur = ""
        else:
            cur += ch
    if cur.strip() or parts:
        parts.append(cur)
    return parts


def line_starts(text):
    starts = [0]
    for i, ch in enumerate(text):
        if ch == "\n":
            starts.append(i + 1)
    return starts


def lineno(starts, pos):
    return bisect.bisect_right(starts, pos)


def base_type(typ):
    typ = typ.strip()
    typ = re.sub(r"^const\s+", "", typ)
    typ = re.sub(r"\s*[&*]+$", "", typ).strip()
    m = re.match(r"(?:std::)?" + CONTAINER + r"<(.+)>$", typ, re.S)
    if m:
        return split_args(m.group(1))[0].strip()
    return typ


def container_elem(typ):
    typ = " ".join(typ.split()).strip()
    typ = re.sub(r"^const\s+", "", typ)
    typ = re.sub(r"\s*[&*]+$", "", typ).strip()
    m = re.match(r"(?:std::)?" + CONTAINER + r"<(.+)>$", typ, re.S)
    if not m:
        return None
    return split_args(m.group(1))[0].strip()


def parse_struct_members(header_texts):
    """name -> {member: declared type}; largest definition wins."""
    structs = {}
    for text in header_texts:
        t = strip(text)
        for m in re.finditer(
            r"\bstruct\s+([A-Za-z_]\w*)\s*(?:final\s*)?"
            r"(?::[^{;]*)?\{",
            t,
        ):
            name = m.group(1)
            i = m.end() - 1
            j = match(t, i, "{", "}")
            if j < 0:
                continue
            body = t[i + 1 : j]
            stmts, depth, cur = [], 0, ""
            for ch in body:
                if ch == "{":
                    depth += 1
                elif ch == "}":
                    depth -= 1
                if ch == ";" and depth == 0:
                    stmts.append(cur)
                    cur = ""
                else:
                    cur += ch
            members = {}
            for s in stmts:
                s = " ".join(s.split())
                if not s or s.startswith(
                    ("using ", "typedef", "static", "friend")
                ):
                    continue
                if "(" in s and "=" not in s.split("(")[0]:
                    continue  # method declaration
                s2 = s.split("=")[0].split("{")[0].strip()
                mm = re.match(r"(.+?)\s+([a-z_]\w*)(\[[^\]]*\])?$", s2)
                if mm:
                    members[mm.group(2)] = mm.group(1).strip()
            if name not in structs or len(members) > len(structs[name]):
                structs[name] = members
    return structs


class TypeGraph:
    def __init__(self, members):
        self.members = members
        self._chain = {}
        self._expanded = {}

    def chain_depth(self, name, seen=()):
        if name in self._chain:
            return self._chain[name]
        if name not in self.members or name in seen:
            return 0
        best = 0
        for typ in self.members[name].values():
            t = base_type(typ).split("::")[-1]
            if t in self.members:
                best = max(best, self.chain_depth(t, seen + (name,)))
        self._chain[name] = best + 1
        return self._chain[name]

    def expanded_size(self, name, seen=()):
        if name in self._expanded:
            return self._expanded[name]
        if name not in self.members or name in seen:
            return 1
        total = 1
        for typ in self.members[name].values():
            t = base_type(typ).split("::")[-1]
            if t in self.members:
                total += self.expanded_size(t, seen + (name,))
            else:
                total += 1
        self._expanded[name] = min(total, 100000)
        return self._expanded[name]

    def is_deep(self, name):
        if name not in self.members:
            return False
        chain = self.chain_depth(name)
        return chain >= 15 or (
            chain >= 6 and self.expanded_size(name) >= 15
        )


def param_type(p):
    p = p.split("=")[0].strip()
    m = re.match(r"^(.*?[\w:<>*&])\s+([a-z_]\w*)$", p)
    if m and m.group(1).strip() != "const":
        return m.group(1).strip()
    m = re.match(r"^(.*[&*])([a-z_]\w*)$", p)
    if m:
        return m.group(1).strip()
    return p


def parse_signatures(file_texts):
    """name -> [{file, line, ret, params}] for definitions/decls."""
    sigs = collections.defaultdict(list)
    for fname, text in file_texts:
        t = strip(text)
        starts = line_starts(t)
        for m in re.finditer(r"\b([a-z_][a-z0-9_]*)\s*\(", t):
            name = m.group(1)
            if name in (
                "if", "for", "while", "switch", "return",
                "sizeof", "catch", "CHECK",
            ):
                continue
            i = m.end() - 1
            j = match(t, i, "(", ")")
            if j < 0:
                continue
            after = t[j + 1 : j + 60].lstrip()
            if not re.match(r"(const\s*)?(noexcept\s*)?(\{|;)", after):
                continue
            before = t[max(0, m.start() - 200) : m.start()]
            if re.search(r"(=|\(|,|!|\|\||&&|\?|return|\.|->)\s*$",
                         before):
                continue
            mb = re.search(r"([A-Za-z_][\w:<>,\s\*&]*?)\s*$", before)
            if not mb:
                continue
            ret = " ".join(mb.group(1).split())
            ret = re.sub(
                r"^(inline|static|virtual|constexpr|explicit|friend)\s+",
                "", ret)
            if re.search(r"\b(if|else|while|for|return|case)\b", ret):
                continue
            params = (split_args(t[i + 1 : j])
                      if t[i + 1 : j].strip() else [])
            ok = True
            for p in params:
                p0 = p.split("=")[0]
                if re.search(r"==|!=|&&|\|\||->", p0):
                    ok = False
                if re.fullmatch(r"\s*[a-z_]\w*\s*", p0) and \
                        p0.strip() not in ("int", "bool", "double",
                                           "float", "char", "void"):
                    ok = False
                if re.fullmatch(r"\s*[\d\.]+\s*", p0):
                    ok = False
            if not ok:
                continue
            sigs[name].append({
                "file": fname,
                "line": lineno(starts, m.start()),
                "ret": ret,
                "params": [" ".join(p.split()) for p in params],
            })
    return sigs


def var_types(t):
    vt = collections.defaultdict(set)
    for m in re.finditer(
            r"\b(?:const\s+)?([A-Z][A-Za-z0-9_]*)\s+"
            r"([a-z_][a-z0-9_]*)\s*(?=[=;{\(\[])", t):
        vt[m.group(2)].add(m.group(1))
    for m in re.finditer(
            r"\b(?:const\s+)?([A-Z][A-Za-z0-9_]*)\s*&\s*"
            r"([a-z_][a-z0-9_]*)\s*(?=[=,\)])", t):
        vt[m.group(2)].add(m.group(1))
    for m in re.finditer(
            r"\b(?:const\s+)?std::vector<([A-Z][A-Za-z0-9_]*)>\s+"
            r"([a-z_][a-z0-9_]*)\s*(?=[=;{\(\[])", t):
        vt[m.group(2)].add("vector<" + m.group(1) + ">")
    return vt


class Scanner:
    def __init__(self, graph, sigs):
        self.graph = graph
        self.sigs = sigs

    def elem_types(self, expr, vt):
        e = expr.strip()
        m = re.fullmatch(r"([a-z_]\w*)", e)
        if m:
            return set(vt.get(m.group(1), set()))
        m = re.fullmatch(r"([a-z_]\w*)((?:\.[a-z_]\w*)+)", e)
        if m:
            types = set()
            for t0 in vt.get(m.group(1), set()):
                cur = t0
                for part in m.group(2).strip(".").split("."):
                    mem = self.graph.members.get(cur, {})
                    if part not in mem:
                        cur = None
                        break
                    cur = base_type(mem[part]).split("::")[-1]
                if cur:
                    types.add(cur)
            return types
        m = re.match(r"([a-z_][a-z0-9_]*)\s*\(", e)
        if m and m.group(1) in self.sigs:
            return {s["ret"].split("::")[-1]
                    for s in self.sigs[m.group(1)]}
        m = re.match(r"([A-Z][A-Za-z0-9_]*)\s*[\{\(]", e)
        if m:
            return {m.group(1)}
        return set()

    def deep_elems(self, elems, vt):
        deep = set()
        for e in elems:
            for t in self.elem_types(e, vt):
                if self.graph.is_deep(t):
                    deep.add(t)
        return deep

    def compatible_overloads(self, name, args, vt):
        """Overloads whose params can accept these arguments.

        Only used to resolve empty/nested braced arguments; a braced
        argument with deep elements is flagged regardless.
        """
        out = []
        for s in self.sigs.get(name, []):
            params = s["params"]
            required = sum(1 for p in params if "=" not in p)
            if not (required <= len(args) <= len(params)):
                continue
            ok = True
            for ai, a in enumerate(args):
                ptype = param_type(params[ai])
                pelem = container_elem(ptype)
                a2 = a.strip()
                if a2.startswith("{") and a2.endswith("}"):
                    inner = a2[1:-1].strip()
                    elems = split_args(inner) if inner else []
                    ets = set()
                    for e in elems:
                        ets |= self.elem_types(e, vt)
                    if ets:
                        want = pelem or base_type(ptype).split("::")[-1]
                        if want not in ets:
                            ok = False
                    elif elems and all(
                            re.fullmatch(r"-?[\d\.]+[fFuUlL]*",
                                         e.strip()) for e in elems):
                        if pelem not in ("int", "std::int64_t",
                                         "std::uint64_t", "double",
                                         "float", "std::size_t"):
                            ok = False
                else:
                    ets = self.elem_types(a2, vt)
                    if ets:
                        want = base_type(ptype).split("::")[-1]
                        if want not in ets and \
                                ("vector<" + want + ">") not in ets:
                            ok = False
                if not ok:
                    break
            if ok:
                out.append(s)
        return out

    def scan_file(self, fname, text):
        hits = []
        t = strip(text)
        starts = line_starts(t)
        vt = var_types(t)
        # 1. braced direct call arguments
        for m in re.finditer(r"\b([A-Za-z_][A-Za-z0-9_]*)\s*\(", t):
            name = m.group(1)
            i = m.end() - 1
            j = match(t, i, "(", ")")
            if j < 0:
                continue
            args = split_args(t[i + 1 : j]) if t[i + 1 : j].strip() \
                else []
            compat = None
            for ai, a in enumerate(args):
                a2 = a.strip()
                if not (a2.startswith("{") and a2.endswith("}")):
                    continue
                inner = a2[1:-1].strip()
                elems = split_args(inner) if inner else []
                deep = self.deep_elems(elems, vt)
                if deep:
                    hits.append((fname, lineno(starts, m.start()),
                                 "callarg %s arg%d deep=%s elems=%s"
                                 % (name, ai, sorted(deep),
                                    [e.strip()[:40] for e in elems])))
                    continue
                # empty or nested-braced: resolved param container
                # of a deep element type?
                if elems and not any(e.strip().startswith("{")
                                     for e in elems):
                    continue
                if compat is None:
                    compat = self.compatible_overloads(name, args, vt)
                if compat and all(
                        ai < len(s["params"]) and
                        container_elem(param_type(s["params"][ai]))
                        and self.graph.is_deep(container_elem(
                            param_type(s["params"][ai]))
                            .split("::")[-1])
                        for s in compat):
                    hits.append((fname, lineno(starts, m.start()),
                                 "callarg %s arg%d empty/nested braced "
                                 "for deep container param"
                                 % (name, ai)))
        # 2. explicit container construction of a deep element type
        for m in re.finditer(
                r"\b(?:std::)?" + CONTAINER +
                r"<\s*([A-Z][A-Za-z0-9_]*)\s*(?:,[^>]*)?>\s*"
                r"(\{|\(\s*\{)", t):
            if self.graph.is_deep(m.group(1)):
                hits.append((fname, lineno(starts, m.start()),
                             "explicit container<%s> braced"
                             % m.group(1)))
        # 3. braced return/assignment/declaration initializer with
        #    deep elements (single-level braces only; nested call
        #    arguments are covered by rule 1)
        for m in re.finditer(r"(=|return)\s*(\{[^{}]*\})\s*;", t):
            inner = m.group(2)[1:-1].strip()
            elems = split_args(inner) if inner else []
            deep = self.deep_elems(elems, vt)
            if deep:
                hits.append((fname, lineno(starts, m.start()),
                             "%s braced deep=%s elems=%s"
                             % (m.group(1), sorted(deep),
                                [e.strip()[:40] for e in elems])))
        for m in re.finditer(
                r"\b(?:std::)?vector<\s*([A-Z][A-Za-z0-9_]*)\s*>\s+"
                r"([a-z_]\w*)\s*(\{|=\s*\{)", t):
            if self.graph.is_deep(m.group(1)):
                hits.append((fname, lineno(starts, m.start()),
                             "vector<%s> declaration braced"
                             % m.group(1)))
        return hits


def scope_files(root, lo, hi):
    files = []
    for n in range(lo, hi + 1):
        files += glob.glob(os.path.join(
            root, "include/weftforge/render",
            "m8_m11_advance%d_*.h" % n))
        files += glob.glob(os.path.join(
            root, "include/weftforge/render",
            "m8_m11_advance%d.h" % n))
        files += glob.glob(os.path.join(
            root, "tests", "test_m8_m11_advance%d_*.cpp" % n))
        files += glob.glob(os.path.join(
            root, "tests", "test_m8_m11_advance%d.cpp" % n))
    return sorted(set(files))


def read(path):
    with open(path, errors="ignore") as f:
        return f.read()


def run(root, lo, hi):
    headers = sorted(glob.glob(os.path.join(root, "include/**/*.h"),
                               recursive=True))
    graph = TypeGraph(parse_struct_members([read(h) for h in headers]))
    sig_files = sorted(set(
        headers + glob.glob(os.path.join(
            root, "tests", "test_m8_m11_advance*.cpp"))))
    sigs = parse_signatures([(f, read(f)) for f in sig_files])
    scanner = Scanner(graph, sigs)
    files = scope_files(root, lo, hi)
    hits = []
    for f in files:
        hits += scanner.scan_file(os.path.relpath(f, root), read(f))
    for fname, line, what in sorted(hits):
        print("%s:%d: %s" % (fname, line, what))
    print("scope advance%d-%d files=%d" % (lo, hi, len(files)))
    print("ImportBatchProgressReport chain=%d expanded=%d deep=%s"
          % (graph.chain_depth("ImportBatchProgressReport"),
             graph.expanded_size("ImportBatchProgressReport"),
             graph.is_deep("ImportBatchProgressReport")))
    print("TOTAL %d" % len(hits))
    return 1 if hits else 0


def self_test():
    # Synthetic fixture: deep chain L1..L7 (each wraps the previous
    # plus scalar members), a shallow wide struct, and call sites.
    header = []
    header.append("struct L1 { int a = 0; int b = 0; int c = 0; };")
    for k in range(2, 8):
        header.append(
            "struct L%d { L%d base; int x = 0; int y = 0; "
            "std::string s; };" % (k, k - 1))
    header.append(
        "struct Wide { int a; int b; int c; int d; int e; int f; "
        "int g; int h; int i; int j; int k; int l; int m; int n; "
        "int o; int p; };")
    header.append(
        "struct Seg { int a = 0; int b = 0; };")
    header.append(
        "inline L7 render_thing(const std::vector<L7>& reports,\n"
        "                       const std::vector<int>& workers) {\n"
        "  return reports.empty() ? L7{} : reports[0];\n"
        "}\n"
        "inline int take_wide(const std::vector<Wide>& w) {\n"
        "  return (int)w.size();\n"
        "}\n"
        "inline int take_names(const std::vector<std::string>& n) {\n"
        "  return (int)n.size();\n"
        "}\n")
    graph = TypeGraph(parse_struct_members(header))
    assert graph.chain_depth("L7") == 7, graph.chain_depth("L7")
    assert graph.is_deep("L7")
    assert not graph.is_deep("Wide")  # chain 1, however wide
    assert not graph.is_deep("Seg")
    sigs = parse_signatures([("fixture.h", "\n".join(header))])
    scanner = Scanner(graph, sigs)
    bad = (
        "void f() {\n"
        "  const L7 serial = make();\n"
        "  const L7 reversed = make();\n"
        "  L7 r;\n"
        "  r = render_thing({serial, reversed}, {1, 4});\n"
        "  r = render_thing({}, {1, 4});\n"
        "  auto v = std::vector<L7>({serial, reversed});\n"
        "}\n")
    hits = scanner.scan_file("bad.cpp", bad)
    kinds = [h[2].split()[0] for h in hits]
    assert kinds.count("callarg") == 2, hits
    assert kinds.count("explicit") == 1, hits
    good = (
        "void f() {\n"
        "  const L7 serial = make();\n"
        "  const L7 reversed = make();\n"
        "  std::vector<L7> reports;\n"
        "  reports.push_back(serial);\n"
        "  reports.push_back(reversed);\n"
        "  L7 r;\n"
        "  r = render_thing(reports, {1, 4});\n"
        "  const Wide w1 = make_wide();\n"
        "  const Wide w2 = make_wide();\n"
        "  int n = take_wide({w1, w2});\n"
        "  int m = take_names({\"a\", \"b\"});\n"
        "  int e = take_names({});\n"
        "}\n")
    hits = scanner.scan_file("good.cpp", good)
    assert hits == [], hits
    print("self-test PASS (deep braced callarg x2 + explicit "
          "container flagged; hoisted push_back, {1,4}, wide-shallow, "
          "string vector, empty shallow not flagged)")
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--root", default=".")
    ap.add_argument("--min", type=int, default=40)
    ap.add_argument("--max", type=int, default=132)
    ap.add_argument("--self-test", action="store_true")
    args = ap.parse_args(argv)
    if args.self_test:
        return self_test()
    return run(args.root, args.min, args.max)


if __name__ == "__main__":
    sys.exit(main())
