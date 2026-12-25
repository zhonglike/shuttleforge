#!/usr/bin/env python3
"""LUT residual-2 root cause + local repair experiment
(GPT 2026-12-16 03:09 PASS WITH CONDITIONS: LUT production
freeze deferred; thresholds dual-gate abs1e-3/rel3% candidate
NOT frozen, NOT changed here; no samples removed).

Residual: scheme B failed 2/2900 on seed-20261217 sets
(v2_uniform 1, v2_azimuth_offset 1; sun12-40 view4-30,
rel 3.47%/3.06%). This script:
1. Locates both failures in the sun/view/az grid: containing
   cell, cell size, phase (fraction across cell), distance to
   nearest node, and reference-function curvature (central
   second difference) per axis/channel.
2. Decomposes the error per axis two ways: (a) analytic 1-D
   linear-interpolation error term +f''/2*phase*(1-phase)*h^2
   per axis (signed, per channel) summed vs actual got-ref;
   (b) empirical single-axis refinement controls (sun step
   halved / view midpoints 10..31 / az midpoints 15..30),
   each alone vs baseline on the 2 failures. Decomposition
   only -- no repair claim is made from the failure set.
3. Predeclared repair candidate (chosen from the axis
   decomposition + forward-scattering geometry, BEFORE the
   new validation set is evaluated): B + azimuth planes
   18.75 and 26.25 (midpoints of the two 7.5-deg cells
   15-22.5 and 22.5-30, where B's azimuth step jumps from
   3.75 to 7.5 while forward-scattering curvature is still
   high). Nothing else changes.
4. Validates baseline B vs repair candidate paired on a NEW
   independent set: seed 20261219, new distributions, all
   in declared domain sun[-2,60] view[0,90] az[0,180].
   Neither the 20261217 failure set nor the 20261218 final
   set is used to tune or to claim the repair; the original
   2 failures are retained and reported before/after on the
   same samples for the record only.
CPU reference, NOT FROZEN, NOT VERIFIED, not production."""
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
from lut_freeze_review import REL_REF_FLOOR, evaluate  # noqa
from lut_probe import _bracket  # noqa
from lut_targeted_refine import SCHEMES  # noqa
from lut_zenith import ZENITH_VIEWS, fresh_sets_v2  # noqa
from sky_prototype import sky_radiance_approx  # noqa

B_AZS = [float(a) for a in
         SCHEMES["B_densified_local_targeted7p5_15"]]
VIEWS = [float(v) for v in ZENITH_VIEWS]
SUNS = [-2.0 + i for i in range(63)]  # sun axis [-2,60] step 1
REPAIR_AZS = sorted(set(B_AZS) | {18.75, 26.25})


class Lut3DAxes:
    """Trilinear LUT with explicit sun/view/az node lists.
    Same sampling semantics as Lut3DZenith for in-domain
    inputs (view=90 canonical az-independent row); needed
    here because Lut3D hard-codes the sun axis."""

    def __init__(self, suns, views, azimuths):
        self.suns, self.views = list(suns), list(views)
        self.azimuths = [float(a) for a in azimuths]
        self.table = [[[sky_radiance_approx(s, v, a)
                        for v in self.views]
                       for s in self.suns]
                      for a in self.azimuths]

    @property
    def memory_bytes(self):
        return (len(self.azimuths) * len(self.suns)
                * len(self.views) * 3 * 4)

    def sample(self, sun, view, az):
        if view >= 90.0:
            view, az = 90.0, 0.0  # canonical zenith row
        if view < 0.0:
            view = 0.0
        az = min(max(az, 0.0), 180.0)
        i, fs = _bracket(self.suns, sun)
        j, fv = _bracket(self.views, view)
        k, fa = _bracket(self.azimuths, az)
        t = self.table
        out = []
        for c in range(3):
            lo = ((t[k][i][j][c] * (1 - fs)
                   + t[k][i + 1][j][c] * fs) * (1 - fv)
                  + (t[k][i][j + 1][c] * (1 - fs)
                     + t[k][i + 1][j + 1][c] * fs) * fv)
            hi = ((t[k + 1][i][j][c] * (1 - fs)
                   + t[k + 1][i + 1][j][c] * fs) * (1 - fv)
                  + (t[k + 1][i][j + 1][c] * (1 - fs)
                     + t[k + 1][i + 1][j + 1][c] * fs) * fv)
            out.append(lo * (1 - fa) + hi * fa)
        return tuple(out)


def cell_info(nodes, x):
    i, phase = _bracket(nodes, x)
    lo, hi = nodes[i], nodes[i + 1]
    return {"cell": [lo, hi], "cell_size": hi - lo,
            "phase": phase,
            "dist_nearest_node": min(x - lo, hi - x)}


def curvature(p, axis, h=1.0):
    """Central second difference of the reference, per channel."""
    pp, pm = list(p), list(p)
    pp[axis] += h
    pm[axis] -= h
    ref = sky_radiance_approx(*p)
    rp, rm = sky_radiance_approx(*pp), sky_radiance_approx(*pm)
    return [(rp[c] - 2 * ref[c] + rm[c]) / h ** 2
            for c in range(3)]


def locate_failures():
    """Regenerate seed-20261217 sets; return exact failing
    samples for baseline B (must be exactly the recorded 2)."""
    lut = Lut3DAxes(SUNS, VIEWS, B_AZS)
    fails = []
    for sname, samples in fresh_sets_v2().items():
        for p in samples:
            ref = sky_radiance_approx(*p)
            e, rel = err_of(ref, lut.sample(*p))
            ok = e <= ABS_GATE or (max(ref) >= REL_REF_FLOOR
                                   and rel <= REL_GATE)
            if not ok:
                fails.append((sname, p))
    return lut, fails


def analyse_failure(sname, p, lut):
    ref = sky_radiance_approx(*p)
    got = lut.sample(*p)
    e, rel = err_of(ref, got)
    axes = {}
    analytic = [0.0, 0.0, 0.0]  # summed signed interp error
    for axis, (name, nodes) in enumerate(
            (("sun", SUNS), ("view", VIEWS), ("az", B_AZS))):
        ci = cell_info(nodes, p[axis])
        d2 = curvature(p, axis)
        # 1-D linear interp: L(x)-f(x) ~= +f''/2*phase*(1-phase)*h^2
        term = [0.5 * d2[c] * ci["phase"] * (1 - ci["phase"])
                * ci["cell_size"] ** 2 for c in range(3)]
        for c in range(3):
            analytic[c] += term[c]
        axes[name] = dict(ci, curvature_d2_per_deg2=d2,
                          analytic_interp_error_term=term)
    return {"set": sname, "sun": p[0], "view": p[1], "az": p[2],
            "ref": list(ref), "got_baseline_B": list(got),
            "abs_err": e, "rel_err": rel, "ref_max": max(ref),
            "axes": axes,
            "analytic_error_sum_per_channel": analytic,
            "actual_got_minus_ref_per_channel":
                [got[c] - ref[c] for c in range(3)]}


def new_validation_sets():
    """Seed 20261219, distributions disjoint in shape from
    20261217 v2 and 20261218 final sets. All in-domain."""
    rng = random.Random(20261219)
    def rnd(n, sf, vf, af):
        return [(sf(rng), vf(rng), af(rng)) for _ in range(n)]
    return {
        # plain uniform over the declared domain
        "nv_uniform": rnd(800, lambda r: r.uniform(-2, 60),
                          lambda r: r.uniform(0, 90),
                          lambda r: r.uniform(0, 180)),
        # forward-scattering band: az concentrated 0..45 where
        # azimuth curvature is highest, sun/view mid-range
        "nv_forward_az": rnd(
            800, lambda r: r.uniform(0, 50),
            lambda r: r.uniform(2, 45),
            lambda r: 45 * r.random() ** 1.6),
        # sun/view stratified grid with jitter (cell-phase
        # coverage different from pure random)
        "nv_stratified": [
            (-2 + 62 * (i + rng.random()) / 25,
             90 * (j + rng.random()) / 20,
             rng.uniform(0, 180))
            for i in range(25) for j in range(20)],
        # low-sun HDR + horizon/zenith edges, in-domain
        "nv_low_sun_edge": rnd(
            600, lambda r: r.uniform(-2, 10),
            lambda r: r.choice([r.uniform(0, 3),
                                r.uniform(85, 90), 90.0]),
            lambda r: r.uniform(0, 180)),
        # azimuth cell-midpoint stress: az near midpoints of
        # B's coarse cells (worst phase), random sun/view
        "nv_az_midpoint": rnd(
            600, lambda r: r.uniform(-2, 60),
            lambda r: r.uniform(0, 60),
            lambda r: r.choice([18.75, 26.25, 33.75, 41.25,
                                48.75, 56.25, 63.75, 71.25,
                                78.75, 86.25, 93.75, 101.25,
                                108.75, 127.5, 142.5, 157.5,
                                172.5]) + r.uniform(-1.5, 1.5)),
    }


def main():
    t_start = time.perf_counter()
    baseline, fails = locate_failures()
    assert len(fails) == 2, f"expected residual 2, got {len(fails)}"
    analyses = [analyse_failure(s, p, baseline) for s, p in fails]

    # Empirical single-axis refinement controls (decomposition
    # on the 2 failures only; not a repair claim).
    controls = {
        "baseline_B": baseline,
        "sun_step_halved": Lut3DAxes(
            [-2.0 + 0.5 * i for i in range(125)], VIEWS, B_AZS),
        "view_midpoints_10_31": Lut3DAxes(
            SUNS,
            sorted(set(VIEWS) | {11.5, 14.5, 17.5, 20.5, 23.5,
                                 26.5, 29.5}),
            B_AZS),
        "az_midpoints_15_30_REPAIR_CANDIDATE": Lut3DAxes(
            SUNS, VIEWS, REPAIR_AZS),
    }
    control_rows = {}
    for name, lut in controls.items():
        rows = []
        for sname, p in fails:
            ref = sky_radiance_approx(*p)
            e, rel = err_of(ref, lut.sample(*p))
            rows.append({"set": sname, "abs_err": e,
                         "rel_err": rel,
                         "pass": bool(e <= ABS_GATE or
                                      (max(ref) >= REL_REF_FLOOR
                                       and rel <= REL_GATE))})
        control_rows[name] = {
            "sun_nodes": len(lut.suns),
            "view_nodes": len(lut.views),
            "az_planes": len(lut.azimuths),
            "memory_bytes": lut.memory_bytes,
            "on_original_2_failures": rows}
    repair = controls["az_midpoints_15_30_REPAIR_CANDIDATE"]

    # New independent validation, paired baseline vs repair.
    nv = new_validation_sets()
    validation = {}
    for sname, samples in nv.items():
        rb = evaluate(baseline, samples)
        rr = evaluate(repair, samples)
        validation[sname] = {
            "samples": len(samples),
            "baseline_B": {k: rb[k] for k in
                           ("fail_count", "pass_rate", "abs_max",
                            "near_zero_ref_below_floor")},
            "baseline_B_failures": rb["failures"],
            "repair_candidate": {k: rr[k] for k in
                                 ("fail_count", "pass_rate",
                                  "abs_max",
                                  "near_zero_ref_below_floor")},
            "repair_candidate_failures": rr["failures"]}
    tot_b = sum(v["baseline_B"]["fail_count"]
                for v in validation.values())
    tot_r = sum(v["repair_candidate"]["fail_count"]
                for v in validation.values())
    tot_n = sum(v["samples"] for v in validation.values())

    out = {
        "gpt_ruling": "2026-12-16 03:09 PASS WITH CONDITIONS; "
                      "LUT production freeze deferred",
        "thresholds_frozen": False, "abs_gate": ABS_GATE,
        "rel_gate": REL_GATE, "rel_ref_floor": REL_REF_FLOOR,
        "declared_domain": {"sun": [-2.0, 60.0],
                            "view": [0.0, 90.0],
                            "az": [0.0, 180.0]},
        "residual_source": "seed 20261217 v2 sets, scheme B, "
                           "2/2900 (retained, not removed)",
        "failures_located": analyses,
        "axis_refinement_controls": control_rows,
        "repair_candidate": {
            "definition": "B + azimuth planes 18.75, 26.25 "
                          "(midpoints of cells 15-22.5, "
                          "22.5-30); sun/view axes unchanged",
            "predeclared_before_new_validation": True,
            "az_planes_before": len(B_AZS),
            "az_planes_after": len(REPAIR_AZS),
            "memory_bytes_before": baseline.memory_bytes,
            "memory_bytes_after": repair.memory_bytes,
            "memory_delta_bytes":
                repair.memory_bytes - baseline.memory_bytes,
            "memory_delta_pct": round(
                100.0 * (repair.memory_bytes
                         - baseline.memory_bytes)
                / baseline.memory_bytes, 2)},
        "new_validation": {
            "seed": 20261219,
            "note": "new seed + new distributions; not used "
                    "for tuning; 20261217/20261218 sets not "
                    "used to claim repair",
            "sets": validation,
            "total_samples": tot_n,
            "baseline_B_total_fails": tot_b,
            "baseline_B_total_pass_rate":
                round(1 - tot_b / tot_n, 6),
            "repair_total_fails": tot_r,
            "repair_total_pass_rate":
                round(1 - tot_r / tot_n, 6)},
        "status": "experiment only; NOT FROZEN, NOT VERIFIED",
        "runtime_s": round(time.perf_counter() - t_start, 2),
    }
    path = os.path.join(os.path.dirname(__file__), "..", "..",
                        "docs", "reports",
                        "m8-mainline-integration",
                        "lut_residual_fix.json")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        json.dump(out, f, indent=1)
    for a in analyses:
        print(a["set"], "sun%.3f view%.3f az%.3f" %
              (a["sun"], a["view"], a["az"]),
              "rel%.3f%%" % (100 * a["rel_err"]),
              {k: (v["cell"], round(v["phase"], 3))
               for k, v in a["axes"].items()},
              "analytic", [round(x, 6) for x in
                           a["analytic_error_sum_per_channel"]],
              "actual", [round(x, 6) for x in
                         a["actual_got_minus_ref_per_channel"]])
    for name, row in control_rows.items():
        print(name, "mem", row["memory_bytes"],
              [(round(r["rel_err"] * 100, 3), r["pass"])
               for r in row["on_original_2_failures"]])
    for sname, v in validation.items():
        print(sname, v["samples"],
              "B fails", v["baseline_B"]["fail_count"],
              "repair fails",
              v["repair_candidate"]["fail_count"])
    print("total", tot_n, "B", tot_b, "repair", tot_r,
          "[NOT FROZEN, NOT VERIFIED]")


if __name__ == "__main__":
    main()
