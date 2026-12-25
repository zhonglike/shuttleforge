#!/usr/bin/env python3
"""Tests for lut_domain.Lut3DDomainChecked (GPT 2026-12-16
03:09 PASS WITH CONDITIONS; domain rejection, no silent
clamp). Covers: in-domain normal + equality with legacy
Lut3DZenith, all six domain faces rejected with named
error LUT_INPUT_OUT_OF_DOMAIN, NaN/Inf rejected (also
under clamp=True), explicit clamp with observable status,
legacy class behaviour unchanged (old evidence intact),
and a demo that out-of-domain samples are excluded from
accuracy statistics rather than silently clamped in.
Writes JSON evidence; exits nonzero on any failure.
NOT FROZEN, NOT VERIFIED."""
import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..",
                                "m8_sky_prototype"))
from lut_combined_review import ABS_GATE, REL_GATE, err_of  # noqa
from lut_domain import (DOMAIN, ERROR_CODE, Lut3DDomainChecked,  # noqa
                        LutDomainError)
from lut_freeze_review import REL_REF_FLOOR  # noqa
from lut_targeted_refine import SCHEMES  # noqa
from lut_zenith import ZENITH_VIEWS, Lut3DZenith  # noqa
from sky_prototype import sky_radiance_approx  # noqa

B_AZS = SCHEMES["B_densified_local_targeted7p5_15"]
RESULTS = []


def check(name, cond, detail=""):
    RESULTS.append({"test": name, "pass": bool(cond),
                    "detail": detail})
    print(("PASS " if cond else "FAIL ") + name, detail)
    return bool(cond)


def expect_reject(lut, p, clamp=False):
    try:
        lut.sample(*p, clamp=clamp)
    except LutDomainError as e:
        return e
    return None


def main():
    lut = Lut3DDomainChecked(ZENITH_VIEWS, B_AZS)
    legacy = Lut3DZenith(ZENITH_VIEWS, B_AZS)

    # 1. In-domain normal, identical to legacy incl. corners,
    #    edges, and view=90 canonical row (in-domain).
    in_domain = [(20.0, 30.0, 45.0), (-2.0, 0.0, 0.0),
                 (60.0, 90.0, 180.0), (-2.0, 90.0, 77.0),
                 (60.0, 0.0, 180.0), (13.6476, 13.2421, 17.2812),
                 (0.0, 89.99, 179.99)]
    check("in_domain_matches_legacy",
          all(lut.sample(*p) == legacy.sample(*p)
              for p in in_domain),
          "%d points incl corners/view90" % len(in_domain))
    check("zenith90_canonical_az_independent",
          lut.sample(20.0, 90.0, 0.0) == lut.sample(20.0, 90.0, 123.0))

    # 2. Six faces: just outside each bound rejected, named.
    faces = {
        "sun_below": (-2.0001, 30.0, 45.0),
        "sun_above": (60.0001, 30.0, 45.0),
        "view_below": (20.0, -0.0001, 45.0),
        "view_above_zenith": (20.0, 90.0001, 45.0),
        "az_below": (20.0, 30.0, -0.0001),
        "az_above": (20.0, 30.0, 180.0001),
        "sun_far_above": (65.0, 30.0, 45.0),
        "view_far_above": (20.0, 95.0, 45.0),
    }
    for name, p in faces.items():
        e = expect_reject(lut, p)
        check("reject_" + name,
              e is not None and e.code == ERROR_CODE
              and len(e.violations) >= 1,
              "" if e is None else
              "%s %s" % (e.code, e.violations))

    # 3. NaN / Inf on each axis rejected; also under clamp.
    non_finite = [(math.nan, 30.0, 45.0), (20.0, math.nan, 45.0),
                  (20.0, 30.0, math.nan), (math.inf, 30.0, 45.0),
                  (20.0, -math.inf, 45.0), (20.0, 30.0, math.inf)]
    check("reject_nan_inf_all_axes",
          all(expect_reject(lut, p) is not None
              for p in non_finite),
          "%d cases" % len(non_finite))
    check("reject_nan_inf_even_with_clamp",
          all(expect_reject(lut, p, clamp=True) is not None
              for p in non_finite))

    # 4. Explicit clamp: observable status, edge value.
    val, clamped, axes = lut.sample(65.0, 95.0, 200.0,
                                    clamp=True)
    check("clamp_explicit_status_observable",
          clamped is True and axes == ("az", "sun", "view"),
          "clamped=%s axes=%s" % (clamped, axes))
    check("clamp_value_equals_domain_edge",
          val == lut.sample(60.0, 90.0, 180.0))
    val2, clamped2, axes2 = lut.sample_clamped(20.0, 30.0, 45.0)
    check("clamp_in_domain_flag_false",
          clamped2 is False and axes2 == ()
          and val2 == lut.sample(20.0, 30.0, 45.0))
    val3, clamped3, axes3 = lut.sample_clamped(-5.0, 30.0, 45.0)
    check("clamp_single_axis",
          clamped3 is True and axes3 == ("sun",)
          and val3 == lut.sample(-2.0, 30.0, 45.0))

    # 5. Legacy class unchanged: old evidence reproducible
    #    (view>90 canonical, no rejection in legacy class).
    check("legacy_zenith_class_unchanged",
          legacy.sample(20.0, 95.0, 77.0)
          == legacy.sample(20.0, 90.0, 0.0)
          and legacy.sample(20.0, -3.0, 45.0)
          == legacy.sample(20.0, 0.0, 45.0))

    # 6. Accuracy-stats demo: mixed set; out-of-domain are
    #    counted separately and excluded from the pass-rate
    #    denominator, never silently clamped into the stats.
    mixed = [(20.0, 30.0, 45.0), (10.0, 10.0, 20.0),
             (65.0, 30.0, 45.0), (20.0, 95.0, 45.0),
             (math.nan, 30.0, 45.0), (40.0, 50.0, 90.0)]
    n_in = n_out = n_pass = 0
    for p in mixed:
        try:
            got = lut.sample(*p)
        except LutDomainError:
            n_out += 1
            continue
        n_in += 1
        ref = sky_radiance_approx(*p)
        e, rel = err_of(ref, got)
        if e <= ABS_GATE or (max(ref) >= REL_REF_FLOOR
                             and rel <= REL_GATE):
            n_pass += 1
    demo = {"mixed_samples": len(mixed), "in_domain": n_in,
            "out_of_domain_excluded": n_out,
            "in_domain_pass": n_pass,
            "pass_rate_denominator": n_in}
    # Demo asserts the counting rule only (denominator is
    # in-domain count); the in-domain pass count itself is
    # reported as-is, whatever it is.
    check("out_of_domain_excluded_from_accuracy_stats",
          n_in == 3 and n_out == 3
          and demo["pass_rate_denominator"] == 3,
          json.dumps(demo))

    n_fail = sum(1 for r in RESULTS if not r["pass"])
    out = {"gpt_ruling": "2026-12-16 03:09 PASS WITH "
                         "CONDITIONS",
           "domain": {k: list(v) for k, v in DOMAIN.items()},
           "error_code": ERROR_CODE,
           "tests": RESULTS, "test_count": len(RESULTS),
           "fail_count": n_fail,
           "accuracy_stats_demo": demo,
           "status": "NOT FROZEN, NOT VERIFIED"}
    path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
        os.path.dirname(__file__), "..", "..", "docs",
        "reports", "m8-mainline-integration",
        "lut_domain_test.json")  # BACKEND-07: redirectable
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        json.dump(out, f, indent=1)
    print("lut domain tests: %d/%d pass [NOT FROZEN, "
          "NOT VERIFIED]" % (len(RESULTS) - n_fail,
                             len(RESULTS)))
    return 1 if n_fail else 0


if __name__ == "__main__":
    sys.exit(main())
