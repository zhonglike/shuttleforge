#!/usr/bin/env python3
"""LUT refinement experiment (GPT 2026-12-16 02:13: 3D azimuth
axis + HDR view-axis densification approved to CONTINUE
experiment; thresholds NOT frozen, dual-gate abs1e-3/rel3%
candidate rule only).

Questions: (1) azimuth step7.5 local refinement vs uniform
7.5 vs coarser 15 -- memory/query cost/interpolation
continuity; full-domain / constraint-window / boundary
reported separately; constraint-window failures classified.
(2) HDR view<4deg/ref<0.1: view-axis densification near
horizon, paired per-sample before/after on the SAME grid,
plus a NEW offset grid reported separately (never pooled).
Raw config hashed; worst samples preserved. CPU reference,
NOT VERIFIED, no GPU claim."""
import hashlib
import json
import math
import os
import sys
import time

sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..",
                                "m8_sky_prototype"))
from lut_probe import _bracket  # noqa: E402
from lut_dual_gate import DISTRIBUTIONS, ABS_GATE, REL_GATE  # noqa: E402
from sky_prototype import sky_radiance_approx  # noqa: E402

CONFIG = {
    "gate_proposal": {"abs": ABS_GATE, "rel": REL_GATE, "frozen": False},
    "sun_axis": [-2.0, 60.0, 63],
    "view_axes": {
        "baseline_step2": [float(2 * i) for i in range(46)],
        "densified_horizon": [0, 0.25, 0.5, 0.75, 1, 1.5, 2, 2.5, 3,
                              3.5, 4, 5, 6, 7, 8, 9, 10]
                             + [float(v) for v in range(13, 91, 3)],
        "densified_horizon_xl": [0, 0.125, 0.25, 0.375, 0.5, 0.75, 1,
                                 1.25, 1.5, 2, 2.5, 3, 3.5, 4, 5, 6,
                                 7, 8, 10]
                                + [float(v) for v in range(14, 91, 4)],
    },
    "azimuth_axes": {
        "uniform_step15": [15.0 * i for i in range(13)],
        "uniform_step7p5": [7.5 * i for i in range(25)],
        "local_refine_fwd": [0, 3.75, 7.5, 11.25, 15, 22.5, 30, 45,
                             60, 75, 90, 105, 120, 135, 150, 165, 180],
        "local_refine_fwd_coarse_tail": [0, 3.75, 7.5, 11.25, 15,
                                         22.5, 30, 45, 67.5, 90,
                                         112.5, 135, 157.5, 180],
    },
}


def build_plane(views, az):
    suns = [-2.0 + 62.0 * i / 62 for i in range(63)]
    return {"suns": suns, "views": views,
            "table": [[sky_radiance_approx(s, v, az) for v in views]
                      for s in suns]}


def sample_plane(pl, sun, view):
    i, fs = _bracket(pl["suns"], sun)
    j, fv = _bracket(pl["views"], view)
    t = pl["table"]
    return tuple((t[i][j][c] * (1 - fs) + t[i + 1][j][c] * fs) * (1 - fv)
                 + (t[i][j + 1][c] * (1 - fs) + t[i + 1][j + 1][c] * fs) * fv
                 for c in range(3))


class Lut3D:
    def __init__(self, views, azimuths):
        self.views, self.azimuths = views, [float(a) for a in azimuths]
        self.planes = [build_plane(views, az) for az in self.azimuths]

    @property
    def memory_bytes(self):
        return len(self.planes) * 63 * len(self.views) * 3 * 4

    def sample(self, sun, view, az):
        az = min(max(az, 0.0), 180.0)
        i, f = _bracket(self.azimuths, az)
        lo = sample_plane(self.planes[i], sun, view)
        hi = sample_plane(self.planes[i + 1], sun, view)
        return tuple(lo[c] * (1 - f) + hi[c] * f for c in range(3))


def err_of(ref, got):
    e = max(abs(ref[c] - got[c]) for c in range(3))
    return e, e / max(max(ref), 1e-9)


def stats(rows):
    n = len(rows)
    fails = [r for r in rows if not (r[0] <= ABS_GATE or r[1] <= REL_GATE)]
    return {"samples": n, "dual_gate_pass_rate": 1 - len(fails) / n,
            "fail_count": len(fails),
            "abs_max": max(r[0] for r in rows),
            "rel_p95": sorted(r[1] for r in rows)[min(n - 1, int(0.95 * n))]}


def grid(slo, shi, vlo, vhi, n=16, phase=0.5):
    for a in range(n):
        for b in range(n):
            yield (slo + (shi - slo) * (a + phase) / n,
                   vlo + (vhi - vlo) * (b + phase) / n)


def azimuth_experiment():
    views = CONFIG["view_axes"]["baseline_step2"]
    # sample sets: full domain sweep, offset sweep, boundary
    full = [(s, v, float(az)) for az in range(0, 181, 15)
            for s, v in grid(-1, 59, 1, 89)]
    offset = [(s, v, 7.5 + 15 * i) for i in range(12)
              for s, v in grid(-1, 59, 1, 89)]
    boundary = [(s, v, az) for az in (0.0, 3.75, 176.25, 180.0)
                for s, v in grid(-2, 60, 0, 5)]
    window = [(s, v, az) for az in (45.0, 52.5, 60.0, 67.5, 75.0)
              for s, v in grid(-1, 59, 1, 89)]  # |az-60|<=15 served
    out = {}
    for name, azimuths in CONFIG["azimuth_axes"].items():
        lut = Lut3D(views, azimuths)
        entry = {"planes": len(azimuths),
                 "memory_bytes_rgb_f32": lut.memory_bytes,
                 "texel_fetches_per_sample": 8}
        for label, samples in (("full_domain", full), ("offset", offset),
                               ("boundary", boundary),
                               ("constraint_window_pm15", window)):
            rows = [err_of(sky_radiance_approx(s, v, az),
                           lut.sample(s, v, az)) for s, v, az in samples]
            entry[label] = stats(rows)
        # query cost: timed 4000 samples (relative, CPU reference)
        probe = full[::max(1, len(full) // 4000)][:4000]
        t0 = time.perf_counter()
        for s, v, az in probe:
            lut.sample(s, v, az)
        entry["query_us_per_sample_cpu_ref"] = \
            (time.perf_counter() - t0) / len(probe) * 1e6
        # interpolation continuity across azimuth plane boundaries
        worst_jump = 0.0
        for az in azimuths[1:-1]:
            for s, v in ((30.0, 5.0), (55.0, 2.0), (10.0, 30.0)):
                a = lut.sample(s, v, az - 1e-6)
                b = lut.sample(s, v, az + 1e-6)
                worst_jump = max(worst_jump,
                                 max(abs(a[c] - b[c]) for c in range(3)))
        entry["continuity_max_jump_at_planes"] = worst_jump
        out[name] = entry
    # combined: densified view axis + azimuth schemes (boundary
    # failures above are view-axis, not azimuth-axis)
    for cname, azs in (("combined_densified_local_refine",
                        CONFIG["azimuth_axes"]["local_refine_fwd"]),
                       ("combined_densified_uniform7p5",
                        CONFIG["azimuth_axes"]["uniform_step7p5"])):
        lut = Lut3D([float(v) for v in
                     CONFIG["view_axes"]["densified_horizon"]], azs)
        entry = {"planes": len(azs),
                 "memory_bytes_rgb_f32": lut.memory_bytes,
                 "texel_fetches_per_sample": 8}
        for label, samples in (("full_domain", full), ("offset", offset),
                               ("boundary", boundary),
                               ("constraint_window_pm15", window)):
            rows = [err_of(sky_radiance_approx(s, v, az),
                           lut.sample(s, v, az)) for s, v, az in samples]
            entry[label] = stats(rows)
        out[cname] = entry
    # constraint-window failure classification (2D az60 LUT, pm15)
    lut2d = Lut3D(views, [0.0, 180.0])  # placeholder replaced below
    plane60 = build_plane(views, 60.0)
    fails = []
    for s, v, az in window:
        ref = sky_radiance_approx(s, v, az)
        e, rel = err_of(ref, sample_plane(plane60, s, v))
        if not (e <= ABS_GATE or rel <= REL_GATE):
            fails.append({"sun": s, "view": v, "az": az, "abs_err": e,
                          "rel_err": rel, "ref_max": max(ref)})
    def count(pred):
        return sum(1 for f in fails if pred(f))
    out["constraint_pm15_2d_failure_classification"] = {
        "served_samples": len(window), "fail_count": len(fails),
        "fail_rate": len(fails) / len(window),
        "by_azimuth_offset": {str(d): count(lambda f, d=d: abs(f["az"] - 60) == d)
                              for d in (0.0, 7.5, 15.0)},
        "view_lt4": count(lambda f: f["view"] < 4),
        "ref_lt_0p1": count(lambda f: f["ref_max"] < 0.1),
        "worst_5": sorted(fails, key=lambda f: -f["abs_err"])[:5],
        "note": "window-served failures are azimuth-dimension error, "
                "not threshold noise"}
    return out


def hdr_experiment():
    (slo, shi), (vlo, vhi), az = DISTRIBUTIONS["high_dynamic_range"]
    paired_grid = list(grid(slo, shi, vlo, vhi, n=24, phase=0.5))
    new_grid = list(grid(slo, shi, vlo, vhi, n=24, phase=0.25))
    out = {}
    planes = {}
    for name, views in CONFIG["view_axes"].items():
        planes[name] = build_plane([float(v) for v in views], az)
    base = planes["baseline_step2"]
    for name, pl in planes.items():
        entry = {"view_nodes": len(pl["views"]),
                 "memory_bytes_rgb_f32": 63 * len(pl["views"]) * 3 * 4}
        for label, samples in (("paired_same_grid", paired_grid),
                               ("new_offset_grid_separate", new_grid)):
            rows, paired = [], {"improved": 0, "worsened": 0, "same": 0,
                                "fail_to_pass": 0, "pass_to_fail": 0}
            worst = []
            for s, v in samples:
                ref = sky_radiance_approx(s, v, az)
                e, rel = err_of(ref, sample_plane(pl, s, v))
                rows.append((e, rel))
                if name != "baseline_step2":
                    eb, relb = err_of(ref, sample_plane(base, s, v))
                    if e < eb - 1e-12:
                        paired["improved"] += 1
                    elif e > eb + 1e-12:
                        paired["worsened"] += 1
                    else:
                        paired["same"] += 1
                    pb = eb <= ABS_GATE or relb <= REL_GATE
                    pn = e <= ABS_GATE or rel <= REL_GATE
                    if pn and not pb:
                        paired["fail_to_pass"] += 1
                    if pb and not pn:
                        paired["pass_to_fail"] += 1
                if not (e <= ABS_GATE or rel <= REL_GATE):
                    worst.append({"sun": s, "view": v, "abs_err": e,
                                  "rel_err": rel, "ref_max": max(ref)})
            entry[label] = stats(rows)
            entry[label]["fail_view_lt4"] = sum(
                1 for w in worst if w["view"] < 4)
            entry[label]["fail_ref_lt_0p1"] = sum(
                1 for w in worst if w["ref_max"] < 0.1)
            entry[label]["worst_5"] = sorted(
                worst, key=lambda w: -w["abs_err"])[:5]
            if name != "baseline_step2":
                entry[label]["paired_vs_baseline"] = paired
        out[name] = entry
    return out


if __name__ == "__main__":
    cfg_json = json.dumps(CONFIG, sort_keys=True)
    result = {
        "config": CONFIG,
        "config_sha256": hashlib.sha256(cfg_json.encode()).hexdigest(),
        "gate_frozen": False,
        "azimuth": azimuth_experiment(),
        "hdr_view_densify": hdr_experiment(),
        "note": "CPU reference experiment; thresholds NOT frozen; "
                "NOT VERIFIED; no GPU claim",
    }
    print(json.dumps(result, indent=1, sort_keys=True))
