#!/usr/bin/env python3
"""A13 LUT cross-platform determinism probe (2026-12-18).
LUT-BR-1.0.0 FROZEN: this probe NEVER regenerates/overwrites the
frozen asset and uses no tolerance. It fingerprints the platform
libm transcendentals the generator chain depends on (pure-Python
math.* over sky_radiance_approx), so a Windows run can be diffed
function-by-function against Linux to localise the f64 table hash
mismatch (frozen f5fbaf46... vs Windows rebuild differing).
Root-cause hypothesis (to confirm by running on windows-test-host):
glibc libm vs Windows UCRT differ in last-ulp results for
exp/log/pow/sin/cos/atan2 etc.; the table hash is exact f64
bytes (struct '<3d'), so any 1-ulp input difference flips it.
Byte identity != generator reproducibility (separate axes)."""
import hashlib, math, platform, struct, sys
FUNCS = ["exp", "log", "log10", "pow", "sin", "cos", "tan",
         "asin", "acos", "atan", "atan2", "sinh", "cosh", "sqrt"]
def fingerprint():
    out = {}
    xs = [i / 97.0 for i in range(1, 500)] + [1e-6, 0.5, 1.0, 2.0, 10.0, 100.0]
    for name in FUNCS:
        f = getattr(math, name); h = hashlib.sha256()
        for x in xs:
            try:
                v = f(x, 1.7) if name in ("pow", "atan2") else f(x)
            except ValueError:
                v = float("nan")
            h.update(struct.pack("<d", v))
        out[name] = h.hexdigest()[:16]
    return out
if __name__ == "__main__":
    print("platform", platform.platform(), "python", sys.version.split()[0])
    for k, v in fingerprint().items():
        print(k, v)
    print("frozen_table_f64_sha256 f5fbaf46b05fccdaa9cdf8f6aadbeb763"
          "f8944ea818d39a0e843d60beec27477 (identity, do not regenerate)")
