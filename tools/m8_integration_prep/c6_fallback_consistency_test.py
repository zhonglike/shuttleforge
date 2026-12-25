#!/usr/bin/env python3
"""C6 fallback declaration-vs-behaviour consistency
(BACKEND-08 task 3).

GPT 2026-12-16 05:31 PASS WITH CONDITIONS: C6 CANDIDATE.
Every fallback the code DECLARES (adapter.describe(),
render output fields, probe.decide() paths) is checked
item by item against what the code actually DOES:
flag-off zero-allocation existing_sky_water_path,
cpu_reference_named_fallback (software Vulkan only),
LUT identity fallback on mismatch, probe_not_covered /
flag_off named fallbacks, gpu_candidate non-claim,
lut_clamp declaration, threading/exposure/query
declarations, and the contract status string (CANDIDATE,
EMBED_NOT_COVERED, no VERIFIED self-declaration).
Exit 1 on any inconsistency.
"""
import argparse
import json
import os
import sys
from datetime import datetime, timezone

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, HERE)
import adapter as ad  # noqa: E402
import c6_platform_probe as probe  # noqa: E402

UTC = datetime(2026, 6, 21, 4, tzinfo=timezone.utc)
FB = {"fallback": "existing_sky_water_path"}
checks, violations = [], []


def check(name, ok, detail=""):
    checks.append({"name": name, "pass": bool(ok),
                   "detail": str(detail)[:300]})
    if not ok:
        violations.append(f"{name}: {detail}")


def err_code(fn):
    try:
        fn()
        return None
    except ad.M8AdapterError as e:
        return e.code


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--json-out", default=os.path.join(
        REPO, "docs", "reports", "backend08",
        "c6_fallback_consistency_test.json"))
    args = ap.parse_args(argv)

    # 1. flag-off declaration vs behaviour (zero allocation)
    a = ad.M8Adapter().init({"lat_deg": 38.9, "lon_deg": 121.6,
                             "enabled": False,
                             "use_lut": True})
    d = a.describe()
    check("flagoff_describe_declares_fallback",
          d["enabled"] is False
          and d["live_resources"] == 0
          and d["lut_identity"]["status"]
          == "not_built_flag_off"
          and d["lut_identity"]["fallback"]
          == "existing_sky_water_path"
          and d["lut_identity"]["identity_verified"] is False,
          d["lut_identity"])
    check("flagoff_behaviour_matches",
          a.update(UTC, 0.0) == FB
          and a.render_pass_draft((0, 10, 0), (0, 0.5, 1))
          == FB
          and a.live_resources == 0
          and err_code(lambda: a.schedule_async("j"))
          == "FLAG_DISABLED")
    # flag on->off returns to the declared fallback, zero res
    a.set_enabled(True)
    check("flagon_allocates_as_declared",
          a.live_resources > 0 and a.describe()["enabled"])
    a.set_enabled(False)
    check("flagoff_again_zero_allocation",
          a.live_resources == 0 and a.update(UTC, 0.0) == FB
          and a.describe()["lut_identity"]["status"]
          == "not_built_flag_off")
    a.shutdown()

    # 2. use_lut verified: declaration bound/fallback None
    b = ad.M8Adapter().init({"lat_deg": 38.9, "lon_deg": 121.6,
                             "enabled": True, "use_lut": True,
                             "lut_clamp": True})
    b.update(UTC, 0.0)
    r = b.render_pass_draft((0, 10, 0), (0, 0.5, 1))
    d = b.describe()
    check("lut_verified_declaration",
          d["lut_identity"]["status"] == "bound"
          and d["lut_identity"]["identity_verified"] is True
          and d["lut_identity"]["fallback"] is None
          and d["use_lut"] is True, d["lut_identity"])
    check("lut_verified_behaviour",
          r["sky_source"] == "lut_br_1_0_0"
          and r["lut_used"] is True
          and r["lut_fallback"] is None
          and r["lut_identity_status"] == "bound", r)
    # lut_clamp declaration vs render observability:
    # 04:00 UTC sun elev ~74.5 > domain hi 60, so the
    # declared clamp must be observable in the render
    check("lut_clamp_declaration_matches_render",
          d["lut_clamp"] is True
          and r["lut_clamp_enabled"] is True
          and r["lut_clamped"] is True
          and r["lut_clamped_axes"] == ["sun_elev_deg"], r)
    b.update(datetime(2026, 6, 21, 0, tzinfo=timezone.utc),
             1.0)
    r_in = b.render_pass_draft((0, 10, 0), (0, 0.5, 1))
    check("lut_in_domain_no_clamp",
          r_in["lut_clamped"] is False
          and r_in["lut_clamped_axes"] == [], r_in)
    b.shutdown()

    # 3. LUT identity mismatch: declared fallback is taken
    c = ad.M8Adapter().init(
        {"lat_deg": 38.9, "lon_deg": 121.6, "enabled": True,
         "use_lut": True, "lut_clamp": True,
         "lut_expected_table_f64_sha256": "0" * 64})
    c.update(UTC, 0.0)
    r = c.render_pass_draft((0, 10, 0), (0, 0.5, 1))
    d = c.describe()
    check("lut_mismatch_declaration",
          d["lut_identity"]["status"]
          == "LUT_IDENTITY_MISMATCH_FALLBACK_REFERENCE"
          and d["lut_identity"]["identity_verified"] is False
          and d["lut_identity"]["fallback"]
          == "existing_sky_water_path", d["lut_identity"])
    check("lut_mismatch_behaviour_reference",
          r["sky_source"] == "reference_sky_radiance_approx"
          and r["lut_used"] is False
          and r["lut_fallback"] == "existing_sky_water_path"
          and r["lut_identity_status"]
          == "LUT_IDENTITY_MISMATCH_FALLBACK_REFERENCE", r)
    c.shutdown()

    # 4. use_lut off: no identity claimed, reference path
    e = ad.M8Adapter().init({"lat_deg": 38.9, "lon_deg": 121.6,
                             "enabled": True,
                             "use_lut": False})
    e.update(UTC, 0.0)
    r = e.render_pass_draft((0, 10, 0), (0, 0.5, 1))
    check("lut_off_declaration_and_behaviour",
          e.describe()["lut_identity"] is None
          and e.describe()["use_lut"] is False
          and r["sky_source"]
          == "reference_sky_radiance_approx"
          and r["lut_used"] is False
          and r["lut_fallback"] is None)
    # exposure / threading / query declarations
    check("exposure_declaration_matches_render",
          e.describe()["exposure_applied"] is False
          and r["exposure_applied"] is False
          and r["transfer"] == "linear_identity")
    check("threading_declaration_matches_module",
          e.describe()["threading_available"]
          is ad.THREADING_AVAILABLE)
    check("query_declaration_matches_behaviour",
          e.describe()["gameplay_query_enabled"] is False
          and err_code(lambda: e.sample_height_normal(
              0.0, 0.0, 0.0)) == "QUERY_DISABLED")
    e.shutdown()

    # 5. lut_clamp OFF: out-of-domain named rejection
    # (night sun elevation below LUT domain floor -2)
    night = datetime(2026, 6, 21, 16, tzinfo=timezone.utc)
    f = ad.M8Adapter().init({"lat_deg": 38.9, "lon_deg": 121.6,
                             "enabled": True, "use_lut": True,
                             "lut_clamp": False})
    f.update(night, 0.0)
    code = err_code(lambda: f.render_pass_draft(
        (0, 10, 0), (0, 0.5, 1)))
    check("lut_clamp_off_rejects_named",
          f.describe()["lut_clamp"] is False
          and code == "LUT_INPUT_OUT_OF_DOMAIN", code)
    f.shutdown()
    # same instant with clamp ON: observable clamp, renders
    g = ad.M8Adapter().init({"lat_deg": 38.9, "lon_deg": 121.6,
                             "enabled": True, "use_lut": True,
                             "lut_clamp": True})
    g.update(night, 0.0)
    r = g.render_pass_draft((0, 10, 0), (0, 0.5, 1))
    check("lut_clamp_on_observable",
          r["lut_clamp_enabled"] is True
          and r["lut_clamped"] is True
          and "sun_elev_deg" in r["lut_clamped_axes"], r)
    g.shutdown()

    # 6. probe.decide() declarations vs adapter behaviour
    dec = probe.decide({"status": "NOT_COVERED",
                        "devices": []})
    check("decide_probe_not_covered_named",
          dec["path"] == "probe_not_covered_named_fallback"
          and "existing_sky_water_path" in dec["status"], dec)
    dec = probe.decide({"devices": [
        {"deviceName": "llvmpipe (LLVM)", "software": True}]})
    check("decide_cpu_reference_named_fallback",
          dec["path"] == "cpu_reference_named_fallback"
          and "not a GPU" in dec["status"]
          and "no GPU claim" in dec["status"], dec)
    # cpu_reference behaviour really exists and renders
    h = ad.M8Adapter().init({"lat_deg": 38.9, "lon_deg": 121.6,
                             "enabled": True,
                             "use_lut": False})
    h.update(UTC, 0.0)
    check("cpu_reference_path_actually_renders",
          h.render_pass_draft((0, 10, 0), (0, 0.5, 1))
          ["sky_source"] == "reference_sky_radiance_approx")
    h.shutdown()
    dec = probe.decide({"devices": []})
    check("decide_flag_off_named_fallback",
          dec["path"] == "flag_off_named_fallback"
          and "zero M8 allocation" in dec["status"], dec)
    dec = probe.decide({"devices": [
        {"deviceName": "RealGPU", "software": False}]})
    check("decide_gpu_candidate_no_claim",
          dec["path"] == "gpu_candidate"
          and "NOT VERIFIED" in dec["status"], dec)

    # 7. contract status declaration honesty
    check("contract_status_honest",
          "OVERALL_CANDIDATE" in ad.CONTRACT_STATUS
          and "C6_WINDOWS_ACCEPTED_EMBED_NOT_COVERED"
          in ad.CONTRACT_STATUS
          and "C5_DEVICE_LOST_SOFTWARE_SIM_REAL_NOT_COVERED"
          in ad.CONTRACT_STATUS
          and "VERIFIED" not in ad.CONTRACT_STATUS
          and "FROZEN" not in ad.CONTRACT_STATUS.split(";")[1],
          ad.CONTRACT_STATUS)

    result = {
        "authority": "GPT 2026-12-16 05:31 PASS WITH "
                     "CONDITIONS; BACKEND-08 task 3; C6 "
                     "CANDIDATE (VERIFIED applied for only)",
        "scope": "describe()/render/decide() fallback "
                 "declarations checked item by item "
                 "against actual behaviour",
        "checks": checks,
        "checks_pass": sum(c["pass"] for c in checks),
        "checks_total": len(checks),
        "violations": violations,
        "not_covered": ["real GPU fallback behaviour",
                        "real embed runtime",
                        "C6 VERIFIED (application only)"],
    }
    os.makedirs(os.path.dirname(os.path.abspath(
        args.json_out)), exist_ok=True)
    with open(args.json_out, "w") as fh:
        json.dump(result, fh, indent=1)
        fh.write("\n")
    print(f"checks {result['checks_pass']}/{len(checks)} "
          f"violations={violations}")
    print("evidence ->", args.json_out)
    return 1 if violations else 0


if __name__ == "__main__":
    sys.exit(main())
