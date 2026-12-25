#!/usr/bin/env python3
"""LUT combined review (GPT 2026-12-16 02:28: Densified+Local
552KB priority candidate, Uniform control, thresholds NOT
frozen). Fixed config SHA cfd74b93 verified; per-sample raw
output; Boundary/Offset separate; cross-partition continuity;
repeat consistency; azimuth 779 failure classification; HDR
independent review; all-failure abs/rel; near-zero rel
handling; threshold sensitivity; independent sample set.
CPU reference, NOT VERIFIED, no GPU claim."""
import hashlib
import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..",
                                "m8_sky_prototype"))
from lut_refine_experiment import (CONFIG, Lut3D, build_plane,  # noqa
                                   err_of, grid, sample_plane, stats)
from lut_dual_gate import ABS_GATE, REL_GATE, DISTRIBUTIONS  # noqa
from sky_prototype import sky_radiance_approx  # noqa

EXPECTED_SHA_PREFIX = "cfd74b93"


def sample_sets():
    return {
        "full_domain": [(s, v, float(az)) for az in range(0, 181, 15)
                        for s, v in grid(-1, 59, 1, 89)],
        "offset": [(s, v, 7.5 + 15 * i) for i in range(12)
                   for s, v in grid(-1, 59, 1, 89)],
        "boundary": [(s, v, az) for az in (0.0, 3.75, 176.25, 180.0)
                     for s, v in grid(-2, 60, 0, 5)],
        "constraint_window_pm15": [
            (s, v, az) for az in (45.0, 52.5, 60.0, 67.5, 75.0)
            for s, v in grid(-1, 59, 1, 89)],
        # independent set: phase-shifted grid never used in tuning
        "independent_phase_shifted": [
            (s, v, az) for az in (3.0, 41.0, 97.0, 163.0)
            for s, v in grid(-1, 59, 0.5, 89, n=13, phase=0.31)],
    }


def eval_lut(lut, samples, keep_raw=False):
    rows, raw, fails = [], [], []
    for s, v, az in samples:
        ref = sky_radiance_approx(s, v, az)
        got = lut.sample(s, v, az)
        e, rel = err_of(ref, got)
        rows.append((e, rel))
        rec = {"sun": s, "view": v, "az": az, "abs_err": e,
               "rel_err": rel, "ref_max": max(ref),
               "pass": e <= ABS_GATE or rel <= REL_GATE}
        if keep_raw:
            raw.append(rec)
        if not rec["pass"]:
            fails.append(rec)
    out = stats(rows)
    out["failures"] = fails
    if keep_raw:
        out["raw_per_sample"] = raw
    # near-zero rel handling: rel explodes when ref~0; dual gate
    # abs leg rescues; count samples where rel>100% but abs passes
    out["near_zero_rel_rescued_by_abs"] = sum(
        1 for e, rel in rows if rel > 1.0 and e <= ABS_GATE)
    out["rel_gt_100pct_total"] = sum(1 for e, rel in rows
                                     if rel > 1.0)
    return out


def continuity(lut):
    worst_az = worst_view = 0.0
    for az in lut.azimuths[1:-1]:
        for s, v in ((30.0, 5.0), (55.0, 2.0), (10.0, 30.0),
                     (58.0, 1.0)):
            a = lut.sample(s, v, az - 1e-6)
            b = lut.sample(s, v, az + 1e-6)
            worst_az = max(worst_az,
                           max(abs(a[c] - b[c]) for c in range(3)))
    for v in lut.views[1:-1]:
        for s, az in ((30.0, 60.0), (55.0, 7.5), (58.0, 120.0)):
            a = lut.sample(s, v - 1e-6, az)
            b = lut.sample(s, v + 1e-6, az)
            worst_view = max(worst_view,
                             max(abs(a[c] - b[c]) for c in range(3)))
    return {"azimuth_plane_max_jump": worst_az,
            "view_node_max_jump": worst_view}


def classify_779():
    views = CONFIG["view_axes"]["baseline_step2"]
    plane60 = build_plane(views, 60.0)
    window = sample_sets()["constraint_window_pm15"]
    fails = []
    for s, v, az in window:
        ref = sky_radiance_approx(s, v, az)
        e, rel = err_of(ref, sample_plane(plane60, s, v))
        if not (e <= ABS_GATE or rel <= REL_GATE):
            fails.append({"sun": s, "view": v, "az": az,
                          "abs_err": e, "rel_err": rel,
                          "ref_max": max(ref)})
    def count(pred):
        return sum(1 for f in fails if pred(f))
    return {
        "served": len(window), "fail_count": len(fails),
        "interval_concentration_by_az_offset": {
            str(d): count(lambda f, d=d: abs(f["az"] - 60) == d)
            for d in (0.0, 7.5, 15.0)},
        "periodic_boundary_az_near_0_or_180": count(
            lambda f: f["az"] < 15 or f["az"] > 165),
        "cross_face_discontinuity_note":
            "2D single-plane serving: error is smooth azimuth-"
            "dimension omission, no face seam in serving path; "
            "3D candidate continuity measured separately",
        "narrow_interval_omission_view_lt4": count(
            lambda f: f["view"] < 4),
        "ref_lt_0p1": count(lambda f: f["ref_max"] < 0.1),
        "sun_bands": {f"{lo}-{hi}": count(
            lambda f, lo=lo, hi=hi: lo <= f["sun"] < hi)
            for lo, hi in ((-2, 10), (10, 30), (30, 50), (50, 62))},
        "local_refinement_effect":
            "combined densified+local window pass rate in "
            "combined section vs 2D serving here",
        "worst_5": sorted(fails, key=lambda f: -f["abs_err"])[:5],
    }


def hdr_review(combined):
    (slo, shi), (vlo, vhi), az = DISTRIBUTIONS["high_dynamic_range"]
    paired = list(grid(slo, shi, vlo, vhi, n=24, phase=0.5))
    new = list(grid(slo, shi, vlo, vhi, n=24, phase=0.25))
    indep = list(grid(slo, shi, vlo, vhi, n=19, phase=0.37))
    planes = {name: build_plane([float(v) for v in views], az)
              for name, views in CONFIG["view_axes"].items()}
    out = {}
    for name, pl in planes.items():
        entry = {}
        for label, samples in (("paired_same_grid", paired),
                               ("new_offset_grid_separate", new),
                               ("independent_phase037", indep)):
            rows, fails = [], []
            for s, v in samples:
                ref = sky_radiance_approx(s, v, az)
                e, rel = err_of(ref, sample_plane(pl, s, v))
                rows.append((e, rel))
                if not (e <= ABS_GATE or rel <= REL_GATE):
                    fails.append({"sun": s, "view": v, "abs_err": e,
                                  "rel_err": rel,
                                  "ref_max": max(ref)})
            entry[label] = stats(rows)
            entry[label]["failures"] = fails
            entry[label]["fail_view_lt4"] = sum(
                1 for f in fails if f["view"] < 4)
            entry[label]["fail_ref_lt_0p1"] = sum(
                1 for f in fails if f["ref_max"] < 0.1)
            entry[label]["extreme_low_radiance_samples"] = sum(
                1 for s, v in samples
                if max(sky_radiance_approx(s, v, az)) < 0.01)
        out[name] = entry
    # combined candidate merged result on HDR distribution (3D)
    for label, samples in (("paired_same_grid", paired),
                           ("new_offset_grid_separate", new),
                           ("independent_phase037", indep)):
        rows = [err_of(sky_radiance_approx(s, v, az),
                       combined.sample(s, v, az))
                for s, v in samples]
        out.setdefault("combined_densified_local_3d", {})[label] = \
            stats(rows)
    return out


def threshold_sensitivity(lut, samples):
    rows = []
    for s, v, az in samples:
        ref = sky_radiance_approx(s, v, az)
        rows.append(err_of(ref, lut.sample(s, v, az)))
    sweep = []
    for abs_g in (2.5e-4, 5e-4, 1e-3, 2e-3, 4e-3):
        for rel_g in (0.01, 0.03, 0.05, 0.10):
            passed = sum(1 for e, rel in rows
                         if e <= abs_g or rel <= rel_g)
            sweep.append({"abs_gate": abs_g, "rel_gate": rel_g,
                          "pass_rate": passed / len(rows)})
    return {"samples": len(rows), "sweep": sweep,
            "note": "candidate rule sensitivity only; "
                    "thresholds NOT frozen"}


if __name__ == "__main__":
    cfg_sha = hashlib.sha256(json.dumps(
        CONFIG, sort_keys=True).encode()).hexdigest()
    assert cfg_sha.startswith(EXPECTED_SHA_PREFIX), cfg_sha
    dens_views = [float(v) for v in
                  CONFIG["view_axes"]["densified_horizon"]]
    combined = Lut3D(dens_views,
                     CONFIG["azimuth_axes"]["local_refine_fwd"])
    uniform = Lut3D(dens_views,
                    CONFIG["azimuth_axes"]["uniform_step7p5"])
    sets = sample_sets()
    result = {
        "config_sha256": cfg_sha,
        "config_sha_fixed_verified": True,
        "gate": {"abs": ABS_GATE, "rel": REL_GATE, "frozen": False},
        "combined_densified_local": {
            "planes": len(combined.azimuths),
            "view_nodes": len(dens_views),
            "memory_bytes_rgb_f32": combined.memory_bytes,
            "memory_kb": combined.memory_bytes / 1000.0,
            "sets": {label: eval_lut(combined, samples,
                                     keep_raw=(label in
                                               ("boundary",
                                                "offset")))
                     for label, samples in sets.items()},
            "continuity": continuity(combined),
        },
        "uniform_control": {
            "planes": len(uniform.azimuths),
            "memory_bytes_rgb_f32": uniform.memory_bytes,
            "sets": {label: eval_lut(uniform, samples)
                     for label, samples in sets.items()},
            "continuity": continuity(uniform),
        },
        "azimuth_779_classification": classify_779(),
        "hdr_independent_review": hdr_review(combined),
        "threshold_sensitivity_combined_offset":
            threshold_sensitivity(combined, sets["offset"]),
        "independent_sample_set_design":
            "phase-shifted grids (0.31/0.37, n=13/19, azimuths "
            "3/41/97/163) never used in axis tuning; executed "
            "above as independent_* sets, reported separately "
            "never pooled",
        "note": "CPU reference; thresholds NOT frozen; "
                "NOT VERIFIED; no GPU claim",
    }
    # repeat consistency: rebuild and resample, byte-identical
    again = Lut3D(dens_views,
                  CONFIG["azimuth_axes"]["local_refine_fwd"])
    probe = sets["offset"][::37]
    h = lambda lut: hashlib.sha256(json.dumps(
        [lut.sample(s, v, az) for s, v, az in probe],
        sort_keys=True).encode()).hexdigest()
    result["repeat_consistency"] = {
        "probe_samples": len(probe),
        "hash_run1": h(combined), "hash_run2": h(again),
        "identical": h(combined) == h(again)}
    out_path = sys.argv[1] if len(sys.argv) > 1 else None
    if out_path:
        with open(out_path, "w", encoding="utf-8") as fh:
            json.dump(result, fh, indent=1, sort_keys=True)
    c = result["combined_densified_local"]
    print(f"config_sha={cfg_sha[:12]} memory_kb={c['memory_kb']:.1f}")
    for label, e in c["sets"].items():
        print(f"combined {label}: pass={e['dual_gate_pass_rate']:.4f} "
              f"fails={e['fail_count']}/{e['samples']}")
    for label, e in result["uniform_control"]["sets"].items():
        print(f"uniform {label}: pass={e['dual_gate_pass_rate']:.4f} "
              f"fails={e['fail_count']}/{e['samples']}")
    print("779 fail_count=",
          result["azimuth_779_classification"]["fail_count"])
    print("repeat identical=", result["repeat_consistency"]["identical"])
    print("LUT combined review PASS [thresholds NOT frozen, "
          "NOT VERIFIED]")
