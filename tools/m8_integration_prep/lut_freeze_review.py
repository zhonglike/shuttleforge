#!/usr/bin/env python3
"""LUT B freeze-review preparation (GPT 2026-12-16 03:01 PASS
WITH CONDITIONS: zenith fix ACCEPTED, full freeze deferred).

1. Residual 0.17% failures (v2 uniform/azimuth-offset, seed
   20261217) classified per-sample: raw input, ref, got,
   abs/rel error, bins by sun/view/az/ref magnitude.
2. Near-zero rel rule formalized: rel is only meaningful
   when ref_max >= REL_REF_FLOOR; below it the abs leg is
   the sole criterion (counted separately, never hidden).
3. A/B/C paired on identical sets, all with zenith axis
   (isolates azimuth scheme): memory/query/error/determinism.
4. Final validation set: NEW seed 20261218, new distributions,
   evaluated once, never used for tuning. If it fails, the
   failure stands; no retuning on it.
Thresholds dual-gate abs1e-3/rel3% candidate NOT frozen.
CPU reference NOT VERIFIED."""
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
from lut_combined_review import ABS_GATE, REL_GATE, err_of  # noqa
from lut_targeted_refine import SCHEMES  # noqa
from lut_zenith import ZENITH_VIEWS, Lut3DZenith, fresh_sets_v2  # noqa
from sky_prototype import sky_radiance_approx  # noqa

REL_REF_FLOOR = 0.01  # rel leg meaningful only above this ref


def classify(fails):
    bins = {"sun_lt0": 0, "sun_0_12": 0, "sun_12_40": 0,
            "sun_gt40": 0, "view_lt4": 0, "view_4_30": 0,
            "view_30_80": 0, "view_gt80": 0, "ref_lt_floor": 0,
            "ref_0.01_0.1": 0, "ref_gt0.1": 0,
            "abs_only_marginal": 0}
    for f in fails:
        s, v, r = f["sun"], f["view"], f["ref_max"]
        bins["sun_lt0" if s < 0 else "sun_0_12" if s < 12 else
             "sun_12_40" if s < 40 else "sun_gt40"] += 1
        bins["view_lt4" if v < 4 else "view_4_30" if v < 30 else
             "view_30_80" if v < 80 else "view_gt80"] += 1
        bins["ref_lt_floor" if r < REL_REF_FLOOR else
             "ref_0.01_0.1" if r < 0.1 else "ref_gt0.1"] += 1
        if f["abs_err"] <= 2 * ABS_GATE:
            bins["abs_only_marginal"] += 1
    return bins


def evaluate(lut, samples):
    fails, near_zero, rows = [], 0, []
    for s, v, az in samples:
        ref = sky_radiance_approx(s, v, az)
        got = lut.sample(s, v, az)
        e, rel = err_of(ref, got)
        rmax = max(ref)
        if rmax < REL_REF_FLOOR:
            near_zero += 1
        ok = e <= ABS_GATE or (rmax >= REL_REF_FLOOR
                               and rel <= REL_GATE)
        rows.append((e, rel))
        if not ok:
            fails.append({"sun": round(s, 4), "view": round(v, 4),
                          "az": round(az, 4),
                          "ref": [round(x, 6) for x in ref],
                          "got": [round(x, 6) for x in got],
                          "abs_err": e, "rel_err": rel,
                          "ref_max": rmax})
    n = len(samples)
    return {"samples": n, "fail_count": len(fails),
            "pass_rate": round(1 - len(fails) / n, 6),
            "abs_max": max(r[0] for r in rows),
            "near_zero_ref_below_floor": near_zero,
            "failures": fails}


def final_validation_sets():
    """Seed 20261218, distributions disjoint in shape from v2.
    Evaluated once; never tuned on."""
    rng = random.Random(20261218)
    def rnd(n, sf, vf, af):
        return [(sf(rng), vf(rng), af(rng)) for _ in range(n)]
    return {
        "fv_stratified": rnd(
            800, lambda r: r.uniform(-3, 65),
            lambda r: 90 * r.random() ** 0.7,
            lambda r: 180 * r.random() ** 1.3),
        "fv_sun_band": rnd(
            600, lambda r: r.choice([r.uniform(-2, 3),
                                     r.uniform(40, 62)]),
            lambda r: r.uniform(0, 90),
            lambda r: r.uniform(0, 180)),
        "fv_edge_mix": rnd(
            600, lambda r: r.uniform(-2, 60),
            lambda r: r.choice([0.0, 0.5, 45.0, 88.0, 89.9,
                                90.0, r.uniform(0, 90)]),
            lambda r: r.choice([0.0, 7.5, 15.0, 90.0, 172.5,
                                180.0, r.uniform(0, 180)])),
    }


def main():
    v2 = fresh_sets_v2()
    fv = final_validation_sets()
    out = {"thresholds_frozen": False, "abs_gate": ABS_GATE,
           "rel_gate": REL_GATE, "rel_ref_floor": REL_REF_FLOOR,
           "near_zero_rule": "rel leg applies only when "
           "ref_max>=0.01; below floor abs leg is sole "
           "criterion; near-zero samples counted separately",
           "residual_seed": 20261217, "final_seed": 20261218,
           "declared_domain": {"sun": [-2.0, 60.0],
                               "view": [0.0, 90.0],
                               "az": [0.0, 180.0]},
           "domain_note": "fv sets deliberately exceed sun "
           "domain; out-of-domain counted separately, "
           "in-domain pass reported alongside raw",
           "schemes": {}}
    for name, azs in SCHEMES.items():
        t0 = time.perf_counter()
        lut = Lut3DZenith(ZENITH_VIEWS, azs)
        build_s = time.perf_counter() - t0
        probe = v2["v2_uniform"][:300]
        t0 = time.perf_counter()
        r1 = [lut.sample(*p) for p in probe]
        q_us = (time.perf_counter() - t0) / len(probe) * 1e6
        entry = {"planes": len(azs),
                 "memory_bytes": lut.memory_bytes,
                 "build_s": round(build_s, 4),
                 "query_us": round(q_us, 2),
                 "repeat_deterministic":
                     r1 == [lut.sample(*p) for p in probe],
                 "probe_sha256": hashlib.sha256(
                     repr(r1).encode()).hexdigest()[:16],
                 "v2_paired": {}, "final_validation": {}}
        all_fails = []
        for sname, samples in v2.items():
            r = evaluate(lut, samples)
            all_fails += [dict(f, set=sname)
                          for f in r["failures"]]
            entry["v2_paired"][sname] = {
                k: r[k] for k in ("samples", "fail_count",
                                  "pass_rate", "abs_max",
                                  "near_zero_ref_below_floor")}
        entry["v2_residual_failures"] = all_fails
        entry["v2_residual_classification"] = classify(all_fails)
        for sname, samples in fv.items():
            r = evaluate(lut, samples)
            in_dom = [p for p in samples
                      if -2.0 <= p[0] <= 60.0]
            r_in = evaluate(lut, in_dom)
            entry["final_validation"][sname + "_in_domain"] = {
                k: r_in[k] for k in ("samples", "fail_count",
                                     "pass_rate", "abs_max")}
            entry["final_validation"][sname +
                                      "_out_of_domain_count"] = \
                len(samples) - len(in_dom)
            entry["final_validation"][sname] = {
                k: r[k] for k in ("samples", "fail_count",
                                  "pass_rate", "abs_max",
                                  "near_zero_ref_below_floor")}
            entry["final_validation"][sname]["failures"] = \
                r["failures"][:50]
        out["schemes"][name] = entry
        print(name, "mem", entry["memory_bytes"],
              "v2fails", len(all_fails),
              entry["v2_residual_classification"],
              "fv", {k: v["pass_rate"] for k, v in
                     entry["final_validation"].items()
                     if isinstance(v, dict)})
    path = os.path.join(os.path.dirname(__file__), "..", "..",
                        "docs", "reports",
                        "m8-mainline-integration",
                        "lut_freeze_review.json")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        json.dump(out, f, indent=1)
    print("LUT freeze review done [NOT frozen, NOT VERIFIED]")


if __name__ == "__main__":
    main()
