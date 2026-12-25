#!/usr/bin/env python3
"""LUT targeted 7.5/15 refinement (GPT 2026-12-16 02:37:
Densified+Local preferred, targeted 7.5/15 refinement,
thresholds NOT frozen). Three schemes compared on
memory/Offset/Boundary/Independent/continuity; HDR three
groups (paired/new/independent) regression. CPU reference,
NOT VERIFIED, not production default."""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..",
                                "m8_sky_prototype"))
from lut_refine_experiment import CONFIG, Lut3D, grid  # noqa
from lut_combined_review import sample_sets, eval_lut, continuity  # noqa

VIEWS = CONFIG["view_axes"]["densified_horizon"]
LOCAL = CONFIG["azimuth_axes"]["local_refine_fwd"]
SCHEMES = {
    # A: current preferred Densified+Local
    "A_densified_local": LOCAL,
    # B: A + targeted midpoints in coarse 30..90 region where
    # offset (7.5/15) failures classified (azimuth779)
    "B_densified_local_targeted7p5_15": sorted(
        set(LOCAL) | {37.5, 52.5, 67.5, 82.5, 97.5, 112.5}),
    # C: uniform 7.5 control with densified views
    "C_densified_uniform7p5": CONFIG["azimuth_axes"]["uniform_step7p5"],
}


def hdr_sets():
    return {
        "paired_baseline_grid": [(s, v, az)
                                 for az in (0.0, 30.0, 60.0, 90.0)
                                 for s, v in grid(40, 60, 0, 4)],
        "new_offset_grid": [(s, v, az)
                            for az in (7.5, 37.5, 67.5)
                            for s, v in grid(40, 60, 0, 4,
                                             phase=0.25)],
        "independent_phase_shifted": [
            (s, v, az) for az in (3.0, 41.0, 97.0)
            for s, v in grid(40, 60, 0, 4, n=13, phase=0.31)],
    }


def main():
    sets = sample_sets()
    hdr = hdr_sets()
    out = {"thresholds_frozen": False, "schemes": {}}
    for name, azs in SCHEMES.items():
        lut = Lut3D(VIEWS, azs)
        entry = {"planes": len(azs),
                 "memory_bytes": lut.memory_bytes,
                 "continuity": continuity(lut)}
        for sname in ("full_domain", "offset", "boundary",
                      "independent_phase_shifted"):
            r = eval_lut(lut, sets[sname])
            entry[sname] = {k: r[k] for k in
                            ("samples", "dual_gate_pass_rate",
                             "fail_count", "abs_max")}
        entry["hdr"] = {}
        for hname, samples in hdr.items():
            r = eval_lut(lut, samples)
            entry["hdr"][hname] = {
                k: r[k] for k in ("samples", "dual_gate_pass_rate",
                                  "fail_count", "abs_max")}
        out["schemes"][name] = entry
        print(name, "planes", len(azs), "mem", lut.memory_bytes,
              "offset", round(entry["offset"]["dual_gate_pass_rate"], 4),
              "boundary",
              round(entry["boundary"]["dual_gate_pass_rate"], 4),
              "independent",
              round(entry["independent_phase_shifted"]
                    ["dual_gate_pass_rate"], 4),
              "hdr", {k: round(v["dual_gate_pass_rate"], 4)
                      for k, v in entry["hdr"].items()})
    path = os.path.join(os.path.dirname(__file__), "..", "..",
                        "docs", "reports",
                        "m8-mainline-integration",
                        "lut_targeted_refine.json")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        json.dump(out, f, indent=1)
    print("LUT targeted refine done [thresholds NOT frozen, "
          "NOT VERIFIED]")


if __name__ == "__main__":
    main()
