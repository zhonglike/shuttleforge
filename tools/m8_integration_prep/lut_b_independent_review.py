#!/usr/bin/env python3
"""LUT B independent-sample review (GPT 2026-12-16 02:45).
B targeted = preferred EXPERIMENT candidate, tolerance NOT
frozen. Fresh samples never used for tuning: new seed
20261216, new distributions (uniform-random, horizon-heavy,
azimuth-offset-random, low-sun). A/B/C reproducible control.
CPU reference NOT VERIFIED."""
import hashlib, json, os, random, sys, time
sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "m8_sky_prototype"))
from lut_refine_experiment import CONFIG, Lut3D  # noqa
from lut_combined_review import eval_lut, continuity  # noqa
from lut_targeted_refine import SCHEMES, VIEWS  # noqa

SEED = 20261216
def fresh_sets():
    rng = random.Random(SEED)
    def rnd(n, sun_rng, view_fn, az_fn):
        return [(rng.uniform(*sun_rng), view_fn(rng), az_fn(rng)) for _ in range(n)]
    return {
        "fresh_uniform_random": rnd(600, (-2, 60), lambda r: r.uniform(0, 90), lambda r: r.uniform(0, 180)),
        "fresh_horizon_heavy": rnd(600, (-2, 60), lambda r: 90 * r.random() ** 3, lambda r: r.uniform(0, 180)),
        "fresh_azimuth_offset": rnd(600, (-2, 60), lambda r: r.uniform(0, 90),
                                    lambda r: min(180, max(0, r.choice([7.5, 15, 37.5, 52.5, 67.5, 82.5]) + r.uniform(-6, 6)))),
        "fresh_low_sun_hdr": rnd(600, (-2, 12), lambda r: 6 * r.random() ** 2, lambda r: r.uniform(0, 180)),
        "fresh_boundary_random": rnd(400, (-2, 60), lambda r: r.choice([0.0, 90.0, r.uniform(0, 1)]),
                                     lambda r: r.choice([0.0, 180.0, r.uniform(170, 180)])),
    }

def main():
    sets = fresh_sets()
    out = {"seed": SEED, "thresholds_frozen": False,
           "note": "fresh seed/distributions, never used for tuning",
           "schemes": {}}
    for name, azs in SCHEMES.items():
        t0 = time.perf_counter(); lut = Lut3D(VIEWS, azs); build_s = time.perf_counter() - t0
        entry = {"planes": len(azs), "memory_bytes": lut.memory_bytes,
                 "build_s": round(build_s, 4), "continuity": continuity(lut), "sets": {}}
        # query latency + repeat determinism
        probe = sets["fresh_uniform_random"][:200]
        t0 = time.perf_counter(); r1 = [lut.sample(*p) for p in probe]; dt = time.perf_counter() - t0
        r2 = [lut.sample(*p) for p in probe]
        entry["query_us_per_sample"] = round(dt / len(probe) * 1e6, 2)
        entry["repeat_deterministic"] = (r1 == r2)
        entry["probe_sha256"] = hashlib.sha256(repr(r1).encode()).hexdigest()[:16]
        for sname, samples in sets.items():
            r = eval_lut(lut, samples)
            entry["sets"][sname] = {k: r[k] for k in ("samples", "dual_gate_pass_rate", "fail_count", "abs_max")}
        out["schemes"][name] = entry
        print(name, "mem", entry["memory_bytes"], "build_s", entry["build_s"],
              "query_us", entry["query_us_per_sample"],
              {k: round(v["dual_gate_pass_rate"], 4) for k, v in entry["sets"].items()})
    path = os.path.join(os.path.dirname(__file__), "..", "..", "docs", "reports",
                        "m8-mainline-integration", "lut_b_independent_review.json")
    with open(path, "w") as f: json.dump(out, f, indent=1)
    print("LUT B independent review done [NOT frozen, NOT VERIFIED]")

if __name__ == "__main__":
    main()
