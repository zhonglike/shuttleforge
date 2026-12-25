#!/usr/bin/env python3
"""Verify LUT-BR-1.0.0 frozen identity against its manifest.

GPT 2026-12-16 03:34 CST PASS WITH CONDITIONS: LUT-BR-1.0.0
production freeze approved, C4 FROZEN 1.0.0 (m8-contract-c4-1.0.0);
C1-C4 frozen sections, overall contract DRAFT, C5 OPEN,
C6 candidate, NOT VERIFIED.

Rebuilds the LUT from the hashed sources, recomputes SHA256 of
axes / table f64 / table f32 / every hashed source file, and
compares each against
docs/reports/lut-frozen/lut_br_1_0_0_manifest.json.
Exit 0 iff every hash, axis list and the 888300 B memory model
match; exit 1 on any mismatch (each listed). A Python-version
difference from the recorded toolchain is a warning only: the
frozen identity is the hash set, so a toolchain reproducing
every hash is LUT-BR-1.0.0 and one that does not is not.
No silent replacement: a mismatch means the artefact in tree is
NOT LUT-BR-1.0.0; restore the frozen artefact or follow the
manifest version-upgrade flow. CPU reference only; GPU /
production equivalence NOT COVERED.
"""
import argparse
import hashlib
import json
import os
import platform
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "m8_sky_prototype"))
from lut_residual_fix import REPAIR_AZS, SUNS, VIEWS, Lut3DAxes  # noqa: E402

DEFAULT_MANIFEST = os.path.join(
    REPO, "docs", "reports", "lut-frozen",
    "lut_br_1_0_0_manifest.json")


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def recompute():
    lut = Lut3DAxes(SUNS, VIEWS, REPAIR_AZS)
    axes = {"suns": lut.suns, "views": lut.views,
            "azimuths": lut.azimuths}
    axes_sha = hashlib.sha256(json.dumps(
        axes, sort_keys=True).encode()).hexdigest()
    h64, h32 = hashlib.sha256(), hashlib.sha256()
    for plane in lut.table:          # az / sun / view / RGB
        for row in plane:
            for px in row:
                h64.update(struct.pack("<3d", *px))
                h32.update(struct.pack("<3f", *px))
    return {"axes": axes, "axes_sha256": axes_sha,
            "table_f64_sha256": h64.hexdigest(),
            "table_f32_sha256": h32.hexdigest(),
            "memory_bytes": lut.memory_bytes}


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--manifest", default=DEFAULT_MANIFEST)
    ap.add_argument("--json-out", default=None,
                    help="also write the result record as JSON")
    args = ap.parse_args(argv)
    with open(args.manifest) as f:
        man = json.load(f)
    got = recompute()
    checks = []

    def check(name, expected, actual):
        ok = expected == actual
        checks.append({"check": name, "ok": ok,
                       "expected": expected, "actual": actual})
        print("%s %s" % ("OK  " if ok else "FAIL", name))
        if not ok:
            print("     expected %r\n     actual   %r"
                  % (expected, actual))
        return ok

    cfg = man["configuration"]
    check("lut_id", "LUT-BR-1.0.0", man["lut_id"])
    check("axes.suns", cfg["axes_degrees"]["suns"],
          got["axes"]["suns"])
    check("axes.views", cfg["axes_degrees"]["views"],
          got["axes"]["views"])
    check("axes.azimuths", cfg["axes_degrees"]["azimuths"],
          got["axes"]["azimuths"])
    check("memory_bytes", cfg["memory_model_bytes"],
          got["memory_bytes"])
    check("memory_bytes_is_888300", 888300, got["memory_bytes"])
    check("sha256.axes", man["hashes_sha256"]["axes"],
          got["axes_sha256"])
    check("sha256.table_f64", man["hashes_sha256"]["table_f64"],
          got["table_f64_sha256"])
    check("sha256.table_f32", man["hashes_sha256"]["table_f32"],
          got["table_f32_sha256"])
    for src in man["source_files"]:
        path = os.path.join(REPO, src["path"])
        actual = sha256_file(path) if os.path.exists(path) \
            else "<missing>"
        check("sha256.source:" + src["path"], src["sha256"],
              actual)

    recorded_py = man["toolchain_at_freeze_landing"][
        "python_version"]
    warnings = []
    if platform.python_version() != recorded_py:
        warnings.append(
            "python %s != recorded toolchain %s (warning only; "
            "hash identity decides)" % (
                platform.python_version(), recorded_py))
        print("WARN " + warnings[-1])

    ok = all(c["ok"] for c in checks)
    result = {
        "lut_id": man["lut_id"],
        "authority": man["authority"],
        "manifest": os.path.relpath(args.manifest, REPO),
        "python_version": platform.python_version(),
        "recorded_toolchain_python": recorded_py,
        "platform": platform.platform(),
        "checks": checks,
        "warnings": warnings,
        "verdict": "PASS" if ok else "FAIL",
        "exit_code": 0 if ok else 1,
        "not_covered": man["not_covered"],
    }
    print("LUT-BR-1.0.0 verify: %s (%d/%d checks, python %s)"
          % (result["verdict"],
             sum(c["ok"] for c in checks), len(checks),
             platform.python_version()))
    if args.json_out:
        os.makedirs(os.path.dirname(
            os.path.abspath(args.json_out)), exist_ok=True)
        with open(args.json_out, "w") as f:
            json.dump(result, f, indent=1)
        print("wrote", args.json_out)
    return result["exit_code"]


if __name__ == "__main__":
    sys.exit(main())
