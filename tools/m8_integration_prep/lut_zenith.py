#!/usr/bin/env python3
"""LUT B zenith-domain fix (GPT 2026-12-16 02:53 ACCEPTED
WITH CONDITIONS: extend axis + dedicated zenith rule).

Defect: densified_horizon view axis ended at 88 deg, so
view=90 (zenith) samples used clamp extrapolation, rel err
3.0-4.9%, boundary pass 89.25% on fresh seed 20261216.

Fix, two parts, thresholds unchanged (dual-gate candidate
abs1e-3/rel3% NOT frozen):
1. View axis extended 88 -> 88.5, 89, 89.5, 90. No clamp
   extrapolation inside [0,90]; inputs outside domain are
   clamped to the domain edge by explicit rule (view>90 ->
   zenith canonical, view<0 -> horizon edge), never silently
   extrapolated.
2. Zenith rule: at view>=90 the azimuth is physically
   undefined, so sampling returns the azimuth-independent
   canonical value (az=0 plane at view=90). Near-zenith
   88..90 interpolates trilinearly toward that canonical
   row; every azimuth plane stores the same view=90 row
   (reference is az-independent there: cos(view)=0), so
   the transition is continuous and azimuth influence
   decays to exactly zero at 90. No fabricated azimuth.

CPU reference, NOT VERIFIED, not production default."""
import hashlib
import json
import math
import os
import random
import sys
import time

sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..",
                                "m8_sky_prototype"))
from lut_refine_experiment import CONFIG, Lut3D  # noqa
from lut_combined_review import eval_lut, continuity  # noqa
from lut_targeted_refine import SCHEMES, VIEWS  # noqa
from sky_prototype import sky_radiance_approx  # noqa

ZENITH_VIEWS = sorted(set(VIEWS) | {88.5, 89.0, 89.5, 90.0})


class Lut3DZenith(Lut3D):
    """Lut3D with zenith domain rule. Build with ZENITH_VIEWS."""

    def sample(self, sun, view, az):
        if view >= 90.0:
            # canonical azimuth-independent zenith value
            return super().sample(sun, 90.0, 0.0)
        if view < 0.0:
            view = 0.0
        return super().sample(sun, view, az)


def zenith_tests(lut):
    """Continuity 88-90, exact-90 azimuth invariance,
    near-zenith perturbation. Returns dict of worst values."""
    out = {}
    # 1. exact zenith azimuth invariance (must be exact)
    worst = 0.0
    for sun in (-1.0, 5.0, 20.0, 45.0, 60.0):
        base = lut.sample(sun, 90.0, 0.0)
        for az in range(0, 181, 15):
            got = lut.sample(sun, 90.0, float(az))
            worst = max(worst, max(abs(base[c] - got[c])
                                   for c in range(3)))
        # above-domain input follows same canonical rule
        got = lut.sample(sun, 95.0, 77.0)
        worst = max(worst, max(abs(base[c] - got[c])
                               for c in range(3)))
    out["zenith_azimuth_invariance_max_abs"] = worst
    # 2. continuity 88..90: max step jump per 0.05 deg,
    #    multiple azimuths / sun elevations incl HDR low sun
    worst_jump, worst_rel_step = 0.0, 0.0
    for sun in (-1.0, 2.0, 10.0, 30.0, 55.0):
        for az in (0.0, 22.5, 45.0, 90.0, 135.0, 180.0):
            prev = lut.sample(sun, 88.0, az)
            v = 88.05
            while v <= 90.0001:
                cur = lut.sample(sun, min(v, 90.0), az)
                jump = max(abs(cur[c] - prev[c]) for c in range(3))
                ref = sky_radiance_approx(sun, min(v, 90.0), az)
                rjump = max(abs(ref[c] -
                                sky_radiance_approx(sun, v - 0.05, az)[c])
                            for c in range(3))
                worst_jump = max(worst_jump, jump)
                # ratio only where reference step is meaningful;
                # near-zero steps make ratio an artifact (found
                # 10x at jump=1.7e-10, sun2/az90/view90)
                if rjump > 1e-6:
                    worst_rel_step = max(worst_rel_step,
                                         jump / rjump)
                prev, v = cur, v + 0.05
    out["continuity_88_90_max_step_abs"] = worst_jump
    out["continuity_step_vs_reference_max_ratio"] = worst_rel_step
    # 3. near-zenith perturbation: tiny direction change,
    #    output change bounded, no jump
    worst = 0.0
    for sun in (0.0, 15.0, 40.0):
        for view in (89.0, 89.5, 89.9, 89.99):
            for az in (0.0, 60.0, 120.0, 180.0):
                a = lut.sample(sun, view, az)
                b = lut.sample(sun, view + 0.01, az + 1.0)
                worst = max(worst, max(abs(a[c] - b[c])
                                       for c in range(3)))
    out["near_zenith_perturbation_max_abs"] = worst
    # 4. accuracy vs reference in zenith band 88..90
    samples = [(sun, view, az)
               for sun in (-1.0, 3.0, 12.0, 30.0, 50.0)
               for view in (88.0, 88.7, 89.3, 89.8, 90.0)
               for az in (0.0, 37.5, 90.0, 142.5, 180.0)]
    r = eval_lut(lut, samples)
    out["zenith_band_accuracy"] = {
        k: r[k] for k in ("samples", "dual_gate_pass_rate",
                          "fail_count", "abs_max")}
    return out


def fresh_sets_v2():
    """New seed + new distributions, never used for tuning.
    Boundary set keeps view=90 samples (not removed)."""
    rng = random.Random(20261217)
    def rnd(n, sun_rng, view_fn, az_fn):
        return [(rng.uniform(*sun_rng), view_fn(rng), az_fn(rng))
                for _ in range(n)]
    return {
        "v2_uniform": rnd(600, (-2, 60),
                          lambda r: r.uniform(0, 90),
                          lambda r: r.uniform(0, 180)),
        "v2_zenith_heavy": rnd(600, (-2, 60),
                               lambda r: 90 - 12 * r.random() ** 2,
                               lambda r: r.uniform(0, 180)),
        "v2_boundary": rnd(500, (-2, 60),
                           lambda r: r.choice(
                               [0.0, 90.0, 89.5, r.uniform(88, 90),
                                r.uniform(0, 1)]),
                           lambda r: r.choice(
                               [0.0, 180.0, r.uniform(170, 180),
                                r.uniform(0, 180)])),
        "v2_low_sun_hdr": rnd(600, (-2, 12),
                              lambda r: 6 * r.random() ** 2,
                              lambda r: r.uniform(0, 180)),
        "v2_azimuth_offset": rnd(
            600, (-2, 60), lambda r: r.uniform(0, 90),
            lambda r: min(180, max(0, r.choice(
                [3.75, 11.25, 26.25, 44.0, 71.0, 99.0])
                + r.uniform(-5, 5)))),
    }


def main():
    sets = fresh_sets_v2()
    out = {"seed": 20261217, "thresholds_frozen": False,
           "note": "zenith axis extended to 90 + canonical rule; "
                   "fresh seed/distributions never used for tuning; "
                   "zenith samples retained in boundary set",
           "zenith_views_tail": ZENITH_VIEWS[-6:], "schemes": {}}
    for name, azs in SCHEMES.items():
        # A/C controls keep old axis; B gets zenith fix.
        # Also report B-old-axis on same fresh sets for delta.
        variants = [(name + "_zenithfix", Lut3DZenith, ZENITH_VIEWS)] \
            if name.startswith("B_") else \
            [(name, Lut3D, VIEWS)]
        if name.startswith("B_"):
            variants.append((name + "_oldaxis88", Lut3D, VIEWS))
        for vname, cls, views in variants:
            t0 = time.perf_counter()
            lut = cls(views, azs)
            build_s = time.perf_counter() - t0
            entry = {"planes": len(azs), "view_nodes": len(views),
                     "memory_bytes": lut.memory_bytes,
                     "build_s": round(build_s, 4),
                     "continuity": continuity(lut), "sets": {}}
            probe = sets["v2_uniform"][:200]
            t0 = time.perf_counter()
            r1 = [lut.sample(*p) for p in probe]
            dt = time.perf_counter() - t0
            entry["query_us_per_sample"] = round(
                dt / len(probe) * 1e6, 2)
            entry["repeat_deterministic"] = (
                r1 == [lut.sample(*p) for p in probe])
            entry["probe_sha256"] = hashlib.sha256(
                repr(r1).encode()).hexdigest()[:16]
            for sname, samples in sets.items():
                r = eval_lut(lut, samples)
                entry["sets"][sname] = {
                    k: r[k] for k in ("samples", "dual_gate_pass_rate",
                                      "fail_count", "abs_max")}
            if cls is Lut3DZenith:
                entry["zenith_tests"] = zenith_tests(lut)
            out["schemes"][vname] = entry
            print(vname, "mem", entry["memory_bytes"],
                  {k: round(v["dual_gate_pass_rate"], 4)
                   for k, v in entry["sets"].items()})
            if "zenith_tests" in entry:
                print(" zenith", json.dumps(entry["zenith_tests"]))
    path = os.path.join(os.path.dirname(__file__), "..", "..",
                        "docs", "reports", "m8-mainline-integration",
                        "lut_zenith_review.json")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        json.dump(out, f, indent=1)
    print("LUT zenith review done [NOT frozen, NOT VERIFIED]")


if __name__ == "__main__":
    main()
