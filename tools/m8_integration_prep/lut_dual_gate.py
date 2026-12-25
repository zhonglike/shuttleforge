#!/usr/bin/env python3
"""LUT abs+rel dual-gate evaluation (candidate prep, CPU reference).

GPT 2026-12-16 01:55: LUT measurement accepted, tolerance NOT
frozen; abs+rel dual-threshold DIRECTION approved, numeric values
NOT approved. This probe evaluates a PROPOSED gate
(pass iff abs_err <= ABS_GATE OR rel_err <= REL_GATE) across input
distributions the first probe did not cover: boundary-near,
low-radiance (night side), high-dynamic-range (high sun / low
view), and azimuth mismatch (LUT built at azimuth_diff=60 sampled
against other azimuths = misuse distribution, expected to fail --
proves azimuth must be a LUT axis or a frozen constraint).
Values below are proposals for integration-branch decision only.
Status: preparation evidence, NOT VERIFIED, no GPU claim.
"""
import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..",
                                "m8_sky_prototype"))
from lut_probe import build_lut, sample_lut          # noqa: E402
from sky_prototype import sky_radiance_approx        # noqa: E402

ABS_GATE = 1.0e-3     # PROPOSED, not frozen, not GPT-approved
REL_GATE = 0.03       # PROPOSED, not frozen, not GPT-approved


def _grid(sun_lo, sun_hi, view_lo, view_hi, n=24):
    for a in range(n):
        sun = sun_lo + (sun_hi - sun_lo) * (a + 0.5) / n
        for b in range(n):
            view = view_lo + (view_hi - view_lo) * (b + 0.5) / n
            yield sun, view


DISTRIBUTIONS = {
    # name: (sun range, view range, azimuth_diff of truth)
    "uniform_offset": ((-1.0, 59.0), (1.0, 89.0), 60.0),
    "boundary_near_horizon": ((-2.0, 2.0), (0.0, 5.0), 60.0),
    "boundary_zenith_edge": ((55.0, 60.0), (85.0, 90.0), 60.0),
    "low_radiance_night": ((-2.0, 0.5), (0.0, 90.0), 60.0),
    "high_dynamic_range": ((45.0, 60.0), (0.0, 10.0), 60.0),
    "azimuth_mismatch_0": ((-1.0, 59.0), (1.0, 89.0), 0.0),
    "azimuth_mismatch_180": ((-1.0, 59.0), (1.0, 89.0), 180.0),
}


def evaluate(abs_gate=ABS_GATE, rel_gate=REL_GATE):
    lut = build_lut()
    report = {}
    for name, ((slo, shi), (vlo, vhi), az) in DISTRIBUTIONS.items():
        rows = []
        for sun, view in _grid(slo, shi, vlo, vhi):
            ref = sky_radiance_approx(sun, view, az)
            got = sample_lut(lut, sun, view)
            err = max(abs(ref[c] - got[c]) for c in range(3))
            rel = err / max(max(ref), 1e-9)
            rows.append((err, rel, sun, view, max(ref)))
        n = len(rows)
        abs_sorted = sorted(r[0] for r in rows)
        rel_sorted = sorted(r[1] for r in rows)
        fails = [r for r in rows
                 if not (r[0] <= abs_gate or r[1] <= rel_gate)]
        fails.sort(reverse=True)
        report[name] = {
            "samples": n,
            "truth_azimuth_diff": az,
            "abs_p50": abs_sorted[n // 2],
            "abs_p95": abs_sorted[min(n - 1, int(0.95 * n))],
            "abs_max": abs_sorted[-1],
            "rel_p95": rel_sorted[min(n - 1, int(0.95 * n))],
            "rel_max": rel_sorted[-1],
            "ref_radiance_max": max(r[4] for r in rows),
            "dual_gate_pass_rate": 1.0 - len(fails) / n,
            "dual_gate_fail_count": len(fails),
            "worst_failures": [
                {"abs_err": r[0], "rel_err": r[1],
                 "sun_elev_deg": r[2], "view_elev_deg": r[3]}
                for r in fails[:5]],
        }
    return {
        "proposed_gate": {"abs": abs_gate, "rel": rel_gate,
                          "semantics": "pass iff abs<=ABS or rel<=REL",
                          "frozen": False,
                          "gpt_numeric_approval": False},
        "lut_dims": [63, 46], "lut_azimuth_diff": 60.0,
        "distributions": report,
        "note": "CPU reference; proposal only. Tolerance freeze "
                "requires integration branch + real hardware. "
                "NOT VERIFIED.",
    }


if __name__ == "__main__":
    print(json.dumps(evaluate(), indent=2, sort_keys=True))
