#!/usr/bin/env python3
"""LUT-vs-analytic error probe DESIGN + CPU reference run.

Contract 8.2: LUT only after integration-branch measurement
with pre-registered numeric tolerance. This probe pre-registers
the measurement method (CPU reference first): build a 2D LUT of
sky_radiance_approx over (sun_elev, view_elev) at fixed azimuth
diff, bilinear-sample it on an offset grid, and report numeric
error, max-error location, distribution percentiles, boundary
behavior, and memory footprint. No tolerance is frozen here;
numbers inform the future integration-branch decision.
Status: preparation evidence, NOT VERIFIED, no GPU claim.
"""
import json
import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..",
                                "m8_sky_prototype"))
from sky_prototype import sky_radiance_approx  # noqa: E402


def build_lut(sun_range=(-2.0, 60.0), view_range=(0.0, 90.0),
              n_sun=63, n_view=46, azimuth_diff=60.0):
    suns = [sun_range[0] + (sun_range[1] - sun_range[0]) * i / (n_sun - 1)
            for i in range(n_sun)]
    views = [view_range[0] + (view_range[1] - view_range[0]) * j / (n_view - 1)
             for j in range(n_view)]
    table = [[sky_radiance_approx(s, v, azimuth_diff) for v in views]
             for s in suns]
    return {"suns": suns, "views": views, "table": table,
            "azimuth_diff": azimuth_diff}


def _bracket(axis, value):
    if value <= axis[0]:
        return 0, 0.0
    if value >= axis[-1]:
        return len(axis) - 2, 1.0
    lo = 0
    while axis[lo + 1] < value:
        lo += 1
    return lo, (value - axis[lo]) / (axis[lo + 1] - axis[lo])


def sample_lut(lut, sun_elev, view_elev):
    """Bilinear sample; outside range clamps to edge (boundary
    behavior under test: clamp, never extrapolate)."""
    i, fs = _bracket(lut["suns"], sun_elev)
    j, fv = _bracket(lut["views"], view_elev)
    t = lut["table"]
    out = []
    for c in range(3):
        v00, v10 = t[i][j][c], t[i + 1][j][c]
        v01, v11 = t[i][j + 1][c], t[i + 1][j + 1][c]
        out.append((v00 * (1 - fs) + v10 * fs) * (1 - fv)
                   + (v01 * (1 - fs) + v11 * fs) * fv)
    return tuple(out)


def run_probe(n_sun=63, n_view=46, offset_steps=40):
    lut = build_lut(n_sun=n_sun, n_view=n_view)
    errors = []          # (abs_err_max_channel, sun, view)
    rel_errors = []
    for a in range(offset_steps):
        sun = -1.0 + 60.0 * (a + 0.5) / offset_steps   # offset grid
        for b in range(offset_steps):
            view = 1.0 + 88.0 * (b + 0.5) / offset_steps
            ref = sky_radiance_approx(sun, view, lut["azimuth_diff"])
            got = sample_lut(lut, sun, view)
            err = max(abs(ref[c] - got[c]) for c in range(3))
            errors.append((err, sun, view))
            denom = max(max(ref), 1e-9)
            rel_errors.append(err / denom)
    errors.sort()
    rel_errors.sort()
    n = len(errors)
    def pct(p):
        return errors[min(n - 1, int(p * n))][0]
    # Boundary: clamp behavior outside the table range.
    edge = sample_lut(lut, 200.0, -50.0)
    corner = lut["table"][-1][0]
    boundary_clamp_ok = all(abs(edge[c] - corner[c]) < 1e-12
                            for c in range(3))
    mem_bytes = n_sun * n_view * 3 * 4   # RGB float32 texel model
    return {
        "lut_dims": [n_sun, n_view],
        "samples": n,
        "abs_err_mean": sum(e for e, _, _ in errors) / n,
        "abs_err_p50": pct(0.50), "abs_err_p95": pct(0.95),
        "abs_err_p99": pct(0.99),
        "abs_err_max": errors[-1][0],
        "abs_err_max_at": {"sun_elev_deg": errors[-1][1],
                           "view_elev_deg": errors[-1][2]},
        "rel_err_p95": rel_errors[min(n - 1, int(0.95 * n))],
        "rel_err_max": rel_errors[-1],
        "boundary_clamp_ok": boundary_clamp_ok,
        "memory_bytes_rgb_f32": mem_bytes,
        "tolerance_frozen": False,
        "note": "CPU reference probe; tolerance to be pre-registered "
                "and frozen only on integration branch with real "
                "hardware measurement. NOT VERIFIED.",
    }


if __name__ == "__main__":
    print(json.dumps(run_probe(), indent=2, sort_keys=True))
