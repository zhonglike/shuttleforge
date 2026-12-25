#!/usr/bin/env python3
"""B1 instantiation tests: 7 templates generate+verify, determinism,
named rejections, tamper detection. Lightweight (no C++ build)."""
import os
import shutil
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import template_instantiate as ti  # noqa: E402

failures = []


def check(label, cond, detail=""):
    print(f"{'PASS' if cond else 'FAIL'} {label} {detail}")
    if not cond:
        failures.append(label)


def main():
    root = tempfile.mkdtemp(prefix="b1_inst_")
    try:
        for name in sorted(ti.TEMPLATES):
            spec = ti.TEMPLATES[name]
            out = os.path.join(root, name)
            gen = ti.instantiate(name, spec["version"], out)
            check(f"{name}:generate", len(gen["files"]) == 9,
                  f"files={len(gen['files'])}")
            check(f"{name}:verify", ti.verify(out) == [],
                  str(ti.verify(out)))
            check(f"{name}:missing_named", len(gen["missing_named"]) >= 3,
                  ",".join(gen["missing_named"]))
            # determinism: second generation byte-identical manifest
            out2 = os.path.join(root, name + "_again")
            ti.instantiate(name, spec["version"], out2)
            with open(os.path.join(out, "GENERATED_MANIFEST.json"),
                      "rb") as fh:
                a = fh.read()
            with open(os.path.join(out2, "GENERATED_MANIFEST.json"),
                      "rb") as fh:
                b = fh.read()
            check(f"{name}:deterministic", a == b)
        # named rejections
        for label, fn in [
            ("unknown_template",
             lambda: ti.instantiate("nope", "x", os.path.join(root, "z1"))),
            ("version_mismatch",
             lambda: ti.instantiate("modern", "b999-0000000",
                                    os.path.join(root, "z2"))),
            ("out_dir_not_empty",
             lambda: ti.instantiate("modern",
                                    ti.TEMPLATES["modern"]["version"],
                                    os.path.join(root, "modern"))),
        ]:
            try:
                fn()
                check(label, False, "no rejection raised")
            except ti.InstantiateError as exc:
                check(label, True, str(exc))
        # tamper detection
        victim = os.path.join(root, "modern", "ui", "tokens.json")
        with open(victim, "ab") as fh:
            fh.write(b" ")
        problems = ti.verify(os.path.join(root, "modern"))
        check("tamper_detected",
              any(p.startswith("HASH_MISMATCH") for p in problems),
              " ".join(problems))
    finally:
        shutil.rmtree(root, ignore_errors=True)
    print(f"RESULT {'ALL_PASS' if not failures else 'FAILURES=' + ','.join(failures)}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
