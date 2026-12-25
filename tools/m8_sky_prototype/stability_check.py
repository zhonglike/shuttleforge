#!/usr/bin/env python3
"""SKY scattering stability + reference image (B11-06).

Isolated prototype evidence only: sweeps sun/view/
azimuth/turbidity for finite, non-negative, continuous
radiance; renders a deterministic reference gradient
(PPM) with SHA-256 for regression comparison.
NOT VERIFIED against measured sky radiance; no GPU,
no mainline integration.
"""
import hashlib
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sky_prototype import sky_radiance_approx


def sweep():
    cases = 0
    worst_jump = 0.0
    for turbidity in (0.5, 1.0, 2.0, 4.0):
        for azimuth_diff in (0.0, 45.0, 90.0, 180.0):
            prev = None
            elev = -5.0
            while elev <= 90.0:
                for view in (0.0, 15.0, 30.0, 60.0, 90.0):
                    rgb = sky_radiance_approx(elev, view,
                                              azimuth_diff,
                                              turbidity=turbidity)
                    assert all(math.isfinite(c) and c >= 0.0
                               for c in rgb), (elev, view, rgb)
                    cases += 1
                rgb = sky_radiance_approx(elev, 30.0, azimuth_diff,
                                          turbidity=turbidity)
                if prev is not None and elev > 2.0:
                    jump = max(abs(a - b) for a, b in zip(rgb, prev))
                    worst_jump = max(worst_jump, jump)
                prev = rgb
                elev += 1.0
    # Sanity ordering: noon brighter than low sun; blue
    # channel dominates away from sun at noon.
    noon = sky_radiance_approx(60.0, 30.0, 90.0)
    low = sky_radiance_approx(5.0, 30.0, 90.0)
    assert sum(noon) > sum(low), (noon, low)
    assert noon[2] > noon[0], noon
    # Night is exactly dark in this prototype (twilight
    # not modeled, declared boundary).
    assert sky_radiance_approx(-5.0, 30.0, 90.0) == (0.0, 0.0, 0.0)
    return cases, worst_jump


def reference_image(path, width=256, height=128):
    """Deterministic gradient: x=azimuth diff, y=view
    elevation, fixed sun elevation 35 deg. Simple
    Reinhard-ish tonemap to 8-bit PPM (P6)."""
    pixels = bytearray()
    for row in range(height):
        view = 90.0 * (1.0 - row / (height - 1))
        for col in range(width):
            azimuth_diff = 180.0 * col / (width - 1)
            rgb = sky_radiance_approx(35.0, view, azimuth_diff)
            for c in rgb:
                v = c / (1.0 + c)
                pixels.append(max(0, min(255, int(v * 255))))
    header = f"P6\n{width} {height}\n255\n".encode()
    data = header + bytes(pixels)
    with open(path, "wb") as fh:
        fh.write(data)
    return hashlib.sha256(data).hexdigest(), len(data)


if __name__ == "__main__":
    cases, worst_jump = sweep()
    print(f"sky stability sweep cases={cases} finite_nonnegative=PASS "
          f"worst_adjacent_jump_elev_gt2={worst_jump:.6f}")
    out = sys.argv[1] if len(sys.argv) > 1 else "sky_reference.ppm"
    digest, size = reference_image(out)
    print(f"sky reference image {out} bytes={size} sha256={digest} "
          f"[isolated prototype, NOT VERIFIED]")
