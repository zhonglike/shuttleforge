#!/usr/bin/env python3
"""LUT B+R FINAL independent confirmation (GPT 2026-12-16
03:24 PASS WITH CONDITIONS: one last fresh-seed round
approved; C1/C2/C3 FROZEN 1.0.0 untouched; overall
contract DRAFT; LUT NOT FROZEN until ruled).

PRE-REGISTRATION (fixed in this file BEFORE evaluation;
the JSON output repeats it verbatim):
- Seed: 20261220. Seeds 20261219 and earlier are FORBIDDEN
  for this round and are not used.
- Candidate frozen for this round, no change after seeing
  results: B+R = scheme B azimuth planes + 18.75/26.25
  (25 planes), sun axis [-2,60] step 1 (63 nodes), view
  axis ZENITH_VIEWS (47 nodes, incl. 88.5/89/89.5/90),
  trilinear interpolation, view=90 canonical
  azimuth-independent row, table built by evaluating
  sky_radiance_approx at every node. Memory model
  25*63*47*RGB*f32 = 888,300 B.
- Gate (unchanged candidate policy): pass iff
  abs_err <= 1e-3 OR (ref_max >= 0.01 AND rel_err <= 3%),
  abs_err = max-channel |got-ref|, rel_err = abs_err /
  ref_max. Near-zero (ref_max < 0.01): abs leg sole
  criterion, counted separately, never removed.
- Zero-failure rule: B+R must show ZERO failures on every
  group below. Any failure is reported as-is, enumerated
  per sample; no tuning, no threshold change, no extra
  round is authorised by this script.
- All samples strictly inside declared domain
  sun[-2,60] view[0,90] az[0,180] (asserted).
- Groups (3,800 samples; distribution SHAPES differ from
  20261217 v2 / 20261218 final / 20261219 validation --
  triangular/beta/Gaussian/Halton/exact-face constructions
  instead of uniform/power-law/stratified/midpoint ones):
  1. fc_az_failure_zone (900): az triangular(15,30,
     mode 22.5) -- the historical failure zone;
     sun triangular(-2,60,mode 18);
     view 50*beta(1.5,3.0).
  2. fc_zenith (700): view 90-2.5*beta(0.6,1.8), every
     7th sample view exactly 90.0; sun Gaussian(25,18)
     rejection-truncated to [-2,60]; az uniform[0,180].
  3. fc_low_sun_hdr (700): sun -2+14*beta(1.2,2.5);
     view 8*beta(0.7,2.2); az triangular(0,180,mode 30).
  4. fc_uniform_halton (900): scrambled Halton sequence
     (bases 2/3/5, seed-derived offsets) over the full
     domain -- low-discrepancy, not pseudo-random uniform.
  5. fc_boundary (600): 8 exact corners + 592 exact-face
     samples cycling the 6 faces, face coordinate at the
     bound or offset inward by 1e-4 / 0.01 deg in rotation,
     other coordinates uniform in-domain.
- B original (23 planes, no 18.75/26.25) is evaluated
  paired on the identical samples as control.
- Domain semantics re-checked with Lut3DDomainChecked
  built on REPAIR_AZS: its parent Lut3D hard-codes the
  sun axis [-2,60] step 1 (build_plane), verified below
  to be value-identical to B+R SUNS, so no substitute
  combination is needed. Out-of-domain / NaN / Inf must
  raise LUT_INPUT_OUT_OF_DOMAIN; explicit clamp must be
  observable; clamped results never enter statistics.
- Determinism: repeat queries byte-identical; a full
  rebuild must reproduce the table SHA256.
- Hashes recorded: axis definition, table data
  (float64 and float32 serialisations), and every source
  file that defines the candidate or the gate.
CPU reference, NOT FROZEN, NOT VERIFIED, no GPU claim."""
import hashlib
import json
import math
import os
import random
import struct
import sys
import time

sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..",
                                "m8_sky_prototype"))
from lut_combined_review import ABS_GATE, REL_GATE, err_of  # noqa
from lut_domain import (ERROR_CODE, Lut3DDomainChecked,  # noqa
                        LutDomainError, domain_violations)
from lut_freeze_review import REL_REF_FLOOR  # noqa
from lut_refine_experiment import build_plane  # noqa
from lut_residual_fix import B_AZS, REPAIR_AZS, SUNS, VIEWS, Lut3DAxes  # noqa
from sky_prototype import sky_radiance_approx  # noqa

SEED = 20261220
DOMAIN = {"sun": (-2.0, 60.0), "view": (0.0, 90.0),
          "az": (0.0, 180.0)}
PREREGISTRATION = {
    "seed": SEED,
    "forbidden_seeds": "20261219 and earlier; none used",
    "candidate": "B+R: 25 azimuth planes (B + 18.75/26.25), "
                 "sun [-2,60] step1 x63, ZENITH_VIEWS x47, "
                 "trilinear, view90 canonical row, "
                 "888300 B f32 model",
    "gate": {"abs_gate": ABS_GATE, "rel_gate": REL_GATE,
             "rel_ref_floor": REL_REF_FLOOR,
             "rule": "pass iff abs<=1e-3 OR (ref_max>=0.01 "
                     "AND rel<=3%); near-zero abs-sole, "
                     "counted separately"},
    "zero_failure_rule": "B+R zero failures on every group; "
                         "any failure reported as-is, no "
                         "tuning / no extra round",
    "domain": {k: list(v) for k, v in DOMAIN.items()},
    "groups": {
        "fc_az_failure_zone": {
            "samples": 900,
            "shape": "az triangular(15,30,mode22.5); sun "
                     "triangular(-2,60,mode18); view "
                     "50*beta(1.5,3.0)"},
        "fc_zenith": {
            "samples": 700,
            "shape": "view 90-2.5*beta(0.6,1.8), every 7th "
                     "exactly 90.0; sun Gaussian(25,18) "
                     "rejection-truncated [-2,60]; az "
                     "uniform[0,180]"},
        "fc_low_sun_hdr": {
            "samples": 700,
            "shape": "sun -2+14*beta(1.2,2.5); view "
                     "8*beta(0.7,2.2); az triangular"
                     "(0,180,mode30)"},
        "fc_uniform_halton": {
            "samples": 900,
            "shape": "scrambled Halton bases 2/3/5 over "
                     "full domain"},
        "fc_boundary": {
            "samples": 600,
            "shape": "8 exact corners + 592 exact-face "
                     "samples cycling 6 faces, inward "
                     "offset 0/1e-4/0.01 rotation, other "
                     "coords uniform"},
    },
    "control": "B original (23 planes) paired on identical "
               "samples, all groups",
    "no_change_after_results": True,
}


def halton(index, base):
    f, r = 1.0, 0.0
    while index > 0:
        f /= base
        r += f * (index % base)
        index //= base
    return r


def confirmation_sets():
    rng = random.Random(SEED)
    sets = {}
    sets["fc_az_failure_zone"] = [
        (rng.triangular(-2.0, 60.0, 18.0),
         50.0 * rng.betavariate(1.5, 3.0),
         rng.triangular(15.0, 30.0, 22.5))
        for _ in range(900)]
    zen = []
    for i in range(700):
        sun = rng.gauss(25.0, 18.0)
        while not (-2.0 <= sun <= 60.0):
            sun = rng.gauss(25.0, 18.0)
        view = 90.0 if i % 7 == 0 else \
            90.0 - 2.5 * rng.betavariate(0.6, 1.8)
        zen.append((sun, view, rng.uniform(0.0, 180.0)))
    sets["fc_zenith"] = zen
    sets["fc_low_sun_hdr"] = [
        (-2.0 + 14.0 * rng.betavariate(1.2, 2.5),
         8.0 * rng.betavariate(0.7, 2.2),
         rng.triangular(0.0, 180.0, 30.0))
        for _ in range(700)]
    off = [rng.random() for _ in range(3)]
    sets["fc_uniform_halton"] = [
        (-2.0 + 62.0 * ((halton(i + 1, 2) + off[0]) % 1.0),
         90.0 * ((halton(i + 1, 3) + off[1]) % 1.0),
         180.0 * ((halton(i + 1, 5) + off[2]) % 1.0))
        for i in range(900)]
    corners = [(s, v, a) for s in (-2.0, 60.0)
               for v in (0.0, 90.0) for a in (0.0, 180.0)]
    faces = [("sun", -2.0, 1), ("sun", 60.0, -1),
             ("view", 0.0, 1), ("view", 90.0, -1),
             ("az", 0.0, 1), ("az", 180.0, -1)]
    offsets = (0.0, 1e-4, 0.01)
    boundary = list(corners)
    for i in range(592):
        axis, bound, inward = faces[i % 6]
        p = {"sun": rng.uniform(-2.0, 60.0),
             "view": rng.uniform(0.0, 90.0),
             "az": rng.uniform(0.0, 180.0)}
        p[axis] = bound + inward * offsets[i % 3]
        boundary.append((p["sun"], p["view"], p["az"]))
    sets["fc_boundary"] = boundary
    for name, samples in sets.items():
        assert len(samples) == \
            PREREGISTRATION["groups"][name]["samples"], name
        for p in samples:
            assert not domain_violations(*p), (name, p)
    return sets


def quantile(sorted_vals, q):
    """Linear-interpolation quantile (numpy 'linear')."""
    n = len(sorted_vals)
    if n == 1:
        return sorted_vals[0]
    pos = q * (n - 1)
    lo = int(math.floor(pos))
    hi = min(lo + 1, n - 1)
    return sorted_vals[lo] + (sorted_vals[hi]
                               - sorted_vals[lo]) * (pos - lo)


def distribution(vals):
    s = sorted(vals)
    return {"p50": quantile(s, 0.50), "p90": quantile(s, 0.90),
            "p95": quantile(s, 0.95), "p99": quantile(s, 0.99),
            "max": s[-1]}


def evaluate_pair(lut_br, lut_b, samples):
    """Paired evaluation on identical samples; reference
    computed once per sample."""
    acc = {k: {"abs": [], "rel": [], "rel_above_floor": [],
               "near_zero": 0, "failures": []}
           for k in ("B_plus_R", "B_original")}
    for s, v, az in samples:
        ref = sky_radiance_approx(s, v, az)
        rmax = max(ref)
        for key, lut in (("B_plus_R", lut_br),
                         ("B_original", lut_b)):
            got = lut.sample(s, v, az)
            e, rel = err_of(ref, got)
            a = acc[key]
            a["abs"].append(e)
            a["rel"].append(rel)
            if rmax < REL_REF_FLOOR:
                a["near_zero"] += 1
            else:
                a["rel_above_floor"].append(rel)
            ok = e <= ABS_GATE or (rmax >= REL_REF_FLOOR
                                   and rel <= REL_GATE)
            if not ok:
                a["failures"].append({
                    "sun": s, "view": v, "az": az,
                    "ref": list(ref), "got": list(got),
                    "abs_err": e, "rel_err": rel,
                    "ref_max": rmax})
    out = {}
    for key, a in acc.items():
        out[key] = {
            "samples": len(samples),
            "fail_count": len(a["failures"]),
            "pass_rate": round(
                1 - len(a["failures"]) / len(samples), 6),
            "abs_max": max(a["abs"]),
            "rel_max": max(a["rel"]),
            "rel_max_ref_above_floor":
                max(a["rel_above_floor"])
                if a["rel_above_floor"] else None,
            "near_zero_ref_below_floor": a["near_zero"],
            "abs_distribution": distribution(a["abs"]),
            "rel_distribution_ref_above_floor":
                distribution(a["rel_above_floor"])
                if a["rel_above_floor"] else None,
            "failures": a["failures"]}
    return out


def table_hashes(lut):
    """SHA256 of axis definition and of table data in
    az/sun/view/channel order, float64 and float32."""
    axes = {"suns": lut.suns, "views": lut.views,
            "azimuths": lut.azimuths}
    axes_sha = hashlib.sha256(json.dumps(
        axes, sort_keys=True).encode()).hexdigest()
    h64, h32 = hashlib.sha256(), hashlib.sha256()
    for plane in lut.table:
        for row in plane:
            for px in row:
                h64.update(struct.pack("<3d", *px))
                h32.update(struct.pack("<3f", *px))
    return {"axes_sha256": axes_sha,
            "table_f64_sha256": h64.hexdigest(),
            "table_f32_sha256": h32.hexdigest()}


def source_hashes():
    here = os.path.dirname(os.path.abspath(__file__))
    files = {
        "lut_br_final_confirm.py":
            os.path.join(here, "lut_br_final_confirm.py"),
        "lut_residual_fix.py":
            os.path.join(here, "lut_residual_fix.py"),
        "lut_domain.py": os.path.join(here, "lut_domain.py"),
        "lut_freeze_review.py":
            os.path.join(here, "lut_freeze_review.py"),
        "lut_combined_review.py":
            os.path.join(here, "lut_combined_review.py"),
        "lut_refine_experiment.py":
            os.path.join(here, "lut_refine_experiment.py"),
        "lut_zenith.py": os.path.join(here, "lut_zenith.py"),
        "lut_targeted_refine.py":
            os.path.join(here, "lut_targeted_refine.py"),
        "lut_probe.py": os.path.join(here, "lut_probe.py"),
        "lut_dual_gate.py":
            os.path.join(here, "lut_dual_gate.py"),
        "sky_prototype.py": os.path.join(
            here, "..", "m8_sky_prototype", "sky_prototype.py"),
    }
    out = {}
    for name, path in files.items():
        with open(path, "rb") as f:
            out[name] = hashlib.sha256(f.read()).hexdigest()
    return out


def domain_recheck(lut_br, probe):
    """Lut3DDomainChecked on REPAIR_AZS. Parent Lut3D
    hard-codes sun axis via build_plane; verify it is
    value-identical to B+R SUNS before relying on it."""
    plane_suns = build_plane(VIEWS, 0.0)["suns"]
    sun_axis_identical = (plane_suns == SUNS)
    lut = Lut3DDomainChecked(VIEWS, REPAIR_AZS)
    checks = {"parent_sun_axis_identical_to_BR_SUNS":
              sun_axis_identical,
              "views_identical": list(lut.views) == VIEWS,
              "azimuths_identical":
                  list(lut.azimuths) == REPAIR_AZS,
              "memory_bytes": lut.memory_bytes}
    # in-domain agreement with the evaluated Lut3DAxes
    # (same nodes; float summation order may differ)
    max_diff, exact = 0.0, 0
    for p in probe:
        a, b = lut.sample(*p), lut_br.sample(*p)
        if a == b:
            exact += 1
        max_diff = max(max_diff,
                       max(abs(a[c] - b[c]) for c in range(3)))
    checks["in_domain_probe_samples"] = len(probe)
    checks["in_domain_exact_equal_count"] = exact
    checks["in_domain_max_abs_diff_vs_Lut3DAxes"] = max_diff
    checks["zenith90_az_independent_exact"] = (
        lut.sample(20.0, 90.0, 0.0)
        == lut.sample(20.0, 90.0, 123.0)
        == lut_br.sample(20.0, 90.0, 77.0))
    faces = {"sun_below": (-2.0001, 30.0, 45.0),
             "sun_above": (60.0001, 30.0, 45.0),
             "view_below": (20.0, -0.0001, 45.0),
             "view_above_zenith": (20.0, 90.0001, 45.0),
             "az_below": (20.0, 30.0, -0.0001),
             "az_above": (20.0, 30.0, 180.0001)}
    rejected = {}
    for name, p in faces.items():
        try:
            lut.sample(*p)
            rejected[name] = None
        except LutDomainError as e:
            rejected[name] = {"code": e.code,
                              "violations": list(e.violations)}
    checks["six_faces_rejected"] = rejected
    non_finite = [(math.nan, 30.0, 45.0), (20.0, math.nan, 45.0),
                  (20.0, 30.0, math.nan), (math.inf, 30.0, 45.0),
                  (20.0, -math.inf, 45.0),
                  (20.0, 30.0, math.inf)]
    def rejects(p, clamp=False):
        try:
            lut.sample(*p, clamp=clamp)
            return False
        except LutDomainError as e:
            return e.code == ERROR_CODE
    checks["nan_inf_rejected_all_axes"] = all(
        rejects(p) for p in non_finite)
    checks["nan_inf_rejected_even_with_clamp"] = all(
        rejects(p, clamp=True) for p in non_finite)
    val, clamped, axes = lut.sample(65.0, 95.0, 200.0,
                                    clamp=True)
    checks["explicit_clamp"] = {
        "clamped_flag": clamped, "clamped_axes": list(axes),
        "value_equals_domain_edge":
            val == lut.sample(60.0, 90.0, 180.0)}
    val2, clamped2, axes2 = lut.sample_clamped(20.0, 30.0, 45.0)
    checks["clamp_in_domain"] = {
        "clamped_flag": clamped2, "clamped_axes": list(axes2),
        "value_equals_strict": val2 == lut.sample(20.0, 30.0,
                                                  45.0)}
    val3, clamped3, axes3 = lut.sample_clamped(-5.0, 30.0, 45.0)
    checks["clamp_single_axis"] = {
        "clamped_flag": clamped3, "clamped_axes": list(axes3),
        "value_equals_edge":
            val3 == lut.sample(-2.0, 30.0, 45.0)}
    checks["all_domain_checks_pass"] = bool(
        sun_axis_identical and checks["views_identical"]
        and checks["azimuths_identical"]
        and checks["zenith90_az_independent_exact"]
        and all(r and r["code"] == ERROR_CODE
                for r in rejected.values())
        and checks["nan_inf_rejected_all_axes"]
        and checks["nan_inf_rejected_even_with_clamp"]
        and clamped and axes == ("az", "sun", "view")
        and checks["explicit_clamp"]["value_equals_domain_edge"]
        and not clamped2 and axes2 == ()
        and clamped3 and axes3 == ("sun",))
    del lut
    return checks


def main():
    t_start = time.perf_counter()
    sets = confirmation_sets()
    all_samples = [p for samples in sets.values()
                   for p in samples]

    t0 = time.perf_counter()
    lut_br = Lut3DAxes(SUNS, VIEWS, REPAIR_AZS)
    build_br_s = time.perf_counter() - t0
    hashes_br = table_hashes(lut_br)
    t0 = time.perf_counter()
    lut_b = Lut3DAxes(SUNS, VIEWS, B_AZS)
    build_b_s = time.perf_counter() - t0
    hashes_b = table_hashes(lut_b)

    groups = {}
    for name, samples in sets.items():
        groups[name] = evaluate_pair(lut_br, lut_b, samples)
    tot_n = len(all_samples)
    tot_br = sum(g["B_plus_R"]["fail_count"]
                 for g in groups.values())
    tot_b = sum(g["B_original"]["fail_count"]
                for g in groups.values())
    az_b = groups["fc_az_failure_zone"]["B_original"]

    # determinism: repeat queries + full rebuild hash
    probe = all_samples[::13]
    r1 = [lut_br.sample(*p) for p in probe]
    r2 = [lut_br.sample(*p) for p in probe]
    probe_sha = hashlib.sha256(repr(r1).encode()).hexdigest()
    rebuild = Lut3DAxes(SUNS, VIEWS, REPAIR_AZS)
    rebuild_hashes = table_hashes(rebuild)
    determinism = {
        "probe_samples": len(probe),
        "repeat_query_identical": r1 == r2,
        "probe_sha256": probe_sha,
        "rebuild_table_f64_sha256":
            rebuild_hashes["table_f64_sha256"],
        "rebuild_hash_identical":
            rebuild_hashes == hashes_br}
    del rebuild

    # query timing, median of 3 passes over all samples
    def query_us(lut):
        times = []
        for _ in range(3):
            t0 = time.perf_counter()
            for p in all_samples:
                lut.sample(*p)
            times.append((time.perf_counter() - t0)
                         / len(all_samples) * 1e6)
        return round(sorted(times)[1], 2)
    timing = {"B_plus_R_query_us_median": query_us(lut_br),
              "B_original_query_us_median": query_us(lut_b),
              "timed_samples": tot_n, "passes": 3}

    domain = domain_recheck(lut_br, probe)

    zero_failure = (tot_br == 0)
    out = {
        "gpt_ruling": "2026-12-16 03:24 PASS WITH CONDITIONS; "
                      "final independent confirmation round",
        "preregistration": PREREGISTRATION,
        "frozen_candidate": {
            "suns": SUNS, "views": VIEWS,
            "azimuths_B_plus_R": REPAIR_AZS,
            "azimuths_B_original": B_AZS,
            "sun_nodes": len(SUNS), "view_nodes": len(VIEWS),
            "az_planes_B_plus_R": len(REPAIR_AZS),
            "az_planes_B_original": len(B_AZS),
            "memory_bytes_B_plus_R": lut_br.memory_bytes,
            "memory_bytes_B_original": lut_b.memory_bytes,
            "interpolation": "trilinear; view=90 canonical "
                             "azimuth-independent row",
            "build": "sky_radiance_approx at every node; "
                     "no other parameters",
            "build_s_B_plus_R": round(build_br_s, 4),
            "build_s_B_original": round(build_b_s, 4),
            "hashes_B_plus_R": hashes_br,
            "hashes_B_original": hashes_b,
            "source_file_sha256": source_hashes()},
        "groups": groups,
        "totals": {
            "samples": tot_n,
            "B_plus_R_fail_count": tot_br,
            "B_plus_R_pass_rate": round(1 - tot_br / tot_n, 6),
            "B_original_fail_count": tot_b,
            "B_original_pass_rate":
                round(1 - tot_b / tot_n, 6),
            "B_original_az_zone_fail_count":
                az_b["fail_count"],
            "B_original_az_zone_samples": az_b["samples"],
            "near_zero_total_B_plus_R": sum(
                g["B_plus_R"]["near_zero_ref_below_floor"]
                for g in groups.values())},
        "zero_failure_rule": {
            "rule": "B+R zero failures on every group",
            "verdict": "PASS" if zero_failure else "FAIL",
            "B_plus_R_total_failures": tot_br,
            "failures_by_group": {
                name: g["B_plus_R"]["fail_count"]
                for name, g in groups.items()},
            "all_failures_enumerated_in_groups": True,
            "note": "reported as-is; no tuning, no "
                    "threshold change, no extra round"},
        "determinism": determinism,
        "query_timing": timing,
        "domain_semantics_recheck": domain,
        "contract_status": "C1/C2/C3 FROZEN 1.0.0; C4 DRAFT "
                           "pending B+R freeze ruling; C5 "
                           "OPEN; C6 candidate; overall "
                           "contract DRAFT; LUT NOT FROZEN",
        "status": "final confirmation evidence only; "
                  "NOT FROZEN, NOT VERIFIED",
        "runtime_s": round(time.perf_counter() - t_start, 2),
    }
    path = os.path.join(os.path.dirname(__file__), "..", "..",
                        "docs", "reports",
                        "m8-mainline-integration",
                        "lut_br_final_confirm.json")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        json.dump(out, f, indent=1)
    for name, g in groups.items():
        print(name, g["B_plus_R"]["samples"],
              "B+R fails", g["B_plus_R"]["fail_count"],
              "abs_max %.3e" % g["B_plus_R"]["abs_max"],
              "rel_max_floor %.3f%%" % (
                  100 * (g["B_plus_R"]
                         ["rel_max_ref_above_floor"] or 0)),
              "near_zero",
              g["B_plus_R"]["near_zero_ref_below_floor"],
              "| B fails", g["B_original"]["fail_count"])
    print("total", tot_n, "B+R fails", tot_br,
          "B fails", tot_b,
          "zero-failure verdict",
          out["zero_failure_rule"]["verdict"])
    print("table f64 sha256", hashes_br["table_f64_sha256"])
    print("domain checks pass", domain["all_domain_checks_pass"],
          "determinism", determinism["repeat_query_identical"],
          determinism["rebuild_hash_identical"],
          "[NOT FROZEN, NOT VERIFIED]")


if __name__ == "__main__":
    main()
