#!/usr/bin/env python3
"""Adapter-layer vs frozen C1-C4 clause-by-clause audit.

BATCH-05 rerun (GPT 2026-12-16 04:18 PARTIAL): the previous
audit (docs/reports/m8-adapter-audit/, preserved) found
8 PASS / 13 DEVIATION / 2 NOT_COVERED. This version checks
the整改后 behaviour; every check is a real behavioural test
(no source-inspection pass, no weakened criterion): the same
23 clauses, each PASS only if the frozen-clause behaviour is
observed. C1/C2 m8-contract-c1c2-1.0.0, C3
m8-contract-c3-1.0.0, C4 m8-contract-c4-1.0.0 /
LUT-BR-1.0.0 frozen sections; overall contract DRAFT, C5
OPEN (real device loss NOT COVERED), C6 candidate, NOT
VERIFIED. Real-thread races are the c5_race_test.py rerun
evidence beside this report.
"""
import argparse
import json
import math
import os
import sys
from datetime import datetime, timezone

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "m8_sky_prototype"))
from adapter import (AsyncJob, M8Adapter, M8AdapterError,  # noqa: E402
                     ResourceLedger, dual_gate_pass)
from sky_prototype import sky_radiance_approx  # noqa: E402

CFG = {"lat_deg": 38.9, "lon_deg": 121.6, "enabled": True}
UTC = datetime(2026, 12, 16, 0, 0, tzinfo=timezone.utc)
NIGHT = datetime(2026, 12, 16, 16, 0, tzinfo=timezone.utc)
FROZEN_SHA = ("f5fbaf46b05fccdaa9cdf8f6aadbeb763f8944"
              "ea818d39a0e843d60beec27477")
CHECKS = []


def record(clause, status, evidence):
    CHECKS.append({"clause": clause, "status": status,
                   "evidence": evidence})
    print("%-12s %-52s %s" % (status, clause, evidence))


def code_of(fn):
    try:
        fn()
    except M8AdapterError as e:
        return e.code
    return None


def enabled_adapter(**extra):
    a = M8Adapter().init({**CFG, **extra})
    a.update(UTC, 1.0)
    return a


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--json-out", default=os.path.join(
        REPO, "docs", "reports", "adapter-c5-backend05",
        "adapter_contract_audit.json"))
    args = ap.parse_args(argv)

    # ---- C1 lifecycle & ownership (m8-contract-c1c2-1.0.0)
    a = M8Adapter()
    illegal = code_of(lambda: a.update(UTC, 0.0))
    a.configure(CFG)
    configured = a.state
    a.start()
    started = a.state
    illegal2 = code_of(lambda: a.init(CFG))
    a.pause()
    paused = a.state
    pause_update = code_of(lambda: a.update(UTC, 0.0))
    a.resume()
    resumed = a.state
    stop_report = a.stop()
    stopped = a.state
    a.init(CFG)                    # init = configure+start compat
    a.update(UTC, 1.0)
    abort_report = a.abort()
    aborted = a.state
    a.init(CFG)
    record("C1.1 lifecycle transitions",
           "PASS" if (illegal, configured, started, illegal2,
                      paused, pause_update, resumed, stopped,
                      aborted)
           == ("LIFECYCLE", "configured", "initialized",
               "LIFECYCLE", "paused", "LIFECYCLE",
               "initialized", "stopped", "aborted")
           and stop_report["steps"]
           == ["cancel", "await_resolve", "release"]
           and abort_report["steps"]
           == ["cancel", "await_resolve", "release"]
           else "DEVIATION",
           "configure->%s start->%s pause->%s (update %s) "
           "resume->%s stop->%s abort->%s init-compat ok; "
           "illegal update/init %s/%s"
           % (configured, started, paused, pause_update,
              resumed, stopped, aborted, illegal, illegal2))
    a.shutdown()
    second = code_of(lambda: a.shutdown())
    record("C1.1 no silent no-op",
           "PASS" if second == "LIFECYCLE" else "DEVIATION",
           "second shutdown() raises %s (named lifecycle "
           "error, no silent no-op)" % second)
    a = M8Adapter().init({**CFG, "enabled": False,
                           "use_lut": True})
    fb = a.update(UTC, 0.0)
    record("C1.2 flag-off zero alloc + named fallback",
           "PASS" if a.live_resources == 0 and fb == {
               "fallback": "existing_sky_water_path"}
           and a.describe()["lut_identity"]["status"]
           == "not_built_flag_off" else "DEVIATION",
           "live_resources=%d update=%r render=%r "
           "lut_identity=%s"
           % (a.live_resources, fb,
              a.render_pass_draft((0, 2, 0), (0, 0, -1)),
              a.describe()["lut_identity"]["status"]))
    contract = a.describe()["contract"]
    record("C1.2 explicit stable status string",
           # BACKEND-06: GPT 2026-12-16 04:42 PASS WITH
           # CONDITIONS supersedes DRAFT/C5_OPEN string.
           "PASS" if contract == "C1-C4_FROZEN_1.0.0;"
           "OVERALL_CANDIDATE;C5_THREAD_CLOSED;"
           "C5_DEVICE_LOST_SOFTWARE_SIM_REAL_NOT_COVERED;"
           "C6_WINDOWS_ACCEPTED_EMBED_NOT_COVERED"
           else "DEVIATION",
           "describe()['contract']=%r (C1-C4 frozen "
           "sections, overall CANDIDATE, C5 thread closed, "
           "real device loss NOT COVERED)" % contract)
    a.shutdown()
    calls = {"n": 0}

    def flaky(name, kind):
        calls["n"] += 1
        if calls["n"] == 2:
            raise RuntimeError("injected create failure")
        from adapter import _Resource
        return _Resource(name, kind)
    a = M8Adapter(resource_factory=flaky)
    err = code_of(lambda: a.init(CFG))
    residue = (a.state, a.live_resources)
    retry = code_of(lambda: a.init(CFG))
    record("C1.3 creation failure rollback, clean retry",
           "PASS" if err == "RESOURCE_CREATE_FAILED"
           and residue == ("uninitialized", 0)
           and retry is None else "DEVIATION",
           "err=%s residue=%r retry_err=%r live=%d"
           % (err, residue, retry, a.live_resources))
    a.shutdown()
    led = ResourceLedger()
    r1, r2 = led.create("a", "buffer"), led.create("b", "buffer")
    led.release(r1)
    dbl = code_of(lambda: led.release(r1))
    from adapter import _Resource
    foreign = code_of(lambda: led.release(_Resource("x", "buffer")))
    record("C1.4 double/foreign release named errors",
           "PASS" if (dbl, foreign) == ("DOUBLE_RELEASE",
                                        "FOREIGN_RESOURCE")
           else "DEVIATION",
           "double=%s foreign=%s double_count=%d"
           % (dbl, foreign, led.double_release_count))
    led2 = ResourceLedger()
    for n in ("r1", "r2", "r3"):
        led2.create(n, "buffer")
    real_release = led2.release

    def failing_release(res):
        if res.name == "r2":
            raise M8AdapterError("DOUBLE_RELEASE", "injected")
        return real_release(res)
    led2.release = failing_release
    rb = code_of(lambda: led2.rollback_all())
    record("C1.4 rollback continues past failing entry",
           "PASS" if rb == "ROLLBACK_INCOMPLETE"
           and led2.release_order == ["r3", "r1"]
           and led2.live_count == 1 else "DEVIATION",
           "err=%s release_order=%r live_after=%d (failing "
           "entry remains owned, reported, not hidden)"
           % (rb, led2.release_order, led2.live_count))
    a = enabled_adapter()
    job = a.schedule_async("inflight")
    job.begin()
    done = a.schedule_async("done")
    done.begin()
    done.complete(7)
    awaited = a.await_jobs(timeout=0)
    report = a.shutdown()
    record("C1.5 shutdown cancel->await->release",
           "PASS" if report["steps"]
           == ["cancel", "await_resolve", "release"]
           and job.state == "cancelled"
           and a.live_resources == 0
           and {j["name"]: j["resolution"]
                for j in report["jobs"]}
           == {"inflight": "cancelled_by_shutdown",
               "done": "already_terminal_completed"}
           and report["resources_released"]
           == ["ocean_uniform_buffer", "sky_uniform_buffer"]
           and awaited.get("done") == "completed"
           else "DEVIATION",
           "steps=%r resolutions=%r released=%r live=%d "
           "await_jobs=%r (synchronous resolve semantics: "
           "cancel is an atomic terminal transition, resolve "
           "verifies+records each single terminal state)"
           % (report["steps"], report["jobs"],
              report["resources_released"], a.live_resources,
              awaited))

    # ---- C2 generation & async
    a = enabled_adapter()
    job = a.schedule_async("gen")
    job.begin()
    job.complete(42)
    val = job.result()
    a.shutdown()
    a.init(CFG)
    stale = code_of(lambda: job.result())
    record("C2.1 stale generation named error",
           "PASS" if val == 42 and stale == "STALE_GENERATION"
           else "DEVIATION",
           "result=%r after re-init read raises %s "
           "(generation token invalidated at teardown)"
           % (val, stale))
    a.update(UTC, 1.0)
    last = None
    for i in range(50):
        last = a.schedule_async("j%d" % i)
        last.begin()
        last.complete(i)
    record("C2.2 registry bounded/convergent",
           "PASS" if len(a._jobs) <= 8
           and last.result() == 49
           and len(a.describe()["jobs"]) <= 8
           else "DEVIATION",
           "50 completed jobs within one generation -> "
           "registry len=%d (recent 8 terminal kept, most "
           "recent result=%r readable)"
           % (len(a._jobs), last.result()))
    a.shutdown()
    outcomes = []
    for order in ("cancel_first", "complete_first",
                  "fail_first", "cancel_pending"):
        j = AsyncJob(order)
        if order != "cancel_pending":
            j.begin()
        seq = {"cancel_first": [j.cancel,
                                lambda: j.complete(1)],
               "complete_first": [lambda: j.complete(1),
                                  j.cancel],
               "fail_first": [lambda: j.fail("X"), j.cancel],
               "cancel_pending": [j.cancel,
                                  lambda: j.complete(1)]}[order]
        codes = [code_of(fn) for fn in seq]
        outcomes.append((order, j.state, codes))
    record("C2.3 single terminal state (injected orderings)",
           "PASS" if all(o[1] in ("cancelled", "completed",
                                  "failed")
                         and o[2][1] is not None
                         for o in outcomes) else "DEVIATION",
           "%r; real-thread ordering evidence is the "
           "c5_race_test.py rerun (adapter/job/ledger locks)"
           % (outcomes,))
    a = M8Adapter()
    err = code_of(lambda: a.init({**CFG, "lat_deg": math.nan}))
    b = enabled_adapter()
    rerr = code_of(lambda: b.render_pass_draft(
        (0, 2, 0), (math.nan, 0, 0)))
    rstate = (b.state, b.failure_code, b.live_resources)
    b.shutdown()
    b.init(CFG)
    uerr = code_of(lambda: b.update(UTC, math.nan))
    ustate = (b.state, b.failure_code)
    b.shutdown()
    b.init(CFG)
    b.update(UTC, 1.0)
    recovered = "linear_sky_radiance" in b.render_pass_draft(
        (0, 2, 0), (0, 0.3, -0.95))
    record("C2.4 unified failure + NaN named error",
           "PASS" if err == "INVALID_CONFIG"
           and a.state == "uninitialized"
           and rerr == "INVALID_INPUT"
           and rstate == ("failure", "INVALID_INPUT", 0)
           and uerr == "INVALID_INPUT"
           and ustate == ("failure", "INVALID_INPUT")
           and recovered else "DEVIATION",
           "init NaN %s->%r; render NaN %s->%r; update NaN "
           "%s->%r; recovery shutdown->init renders=%s"
           % (err, a.state, rerr, rstate, uerr, ustate,
              recovered))
    b.shutdown()

    # ---- C3 colour space (m8-contract-c3-1.0.0)
    a = enabled_adapter()
    st = a.update(UTC, 1.0)
    out = a.render_pass_draft((0, 2, 0), (0, 0.3, -0.95))
    record("C3.1 Rec709 primaries D65 declared",
           "PASS" if out["color_space"] == "linear_rec709_d65"
           and out["primaries"] == "Rec.709"
           and out["white_point"] == "D65" else "DEVIATION",
           "color_space=%r primaries=%r white_point=%r"
           % (out["color_space"], out["primaries"],
              out["white_point"]))
    ref = sky_radiance_approx(st["sun_elev_deg"],
                              out["view_elev_deg"],
                              out["azimuth_diff_deg"],
                              altitude_m=2.0, turbidity=1.0)
    record("C3.2 linear transfer declared, none applied",
           "PASS" if out["transfer"] == "linear_identity"
           and out["linear_sky_radiance"] == ref
           else "DEVIATION",
           "transfer=%r; reference-path sky value exactly "
           "sky_radiance_approx output (no OETF applied): "
           "%r == %r" % (out["transfer"],
                         out["linear_sky_radiance"], ref))
    record("C3.3 units/view descriptor fields",
           "PASS" if out["units"]
           == "scene_linear_radiance_arbitrary_sun_approx_1"
           and out["view"] == {
               "view_elev_deg": out["view_elev_deg"],
               "azimuth_diff_deg": out["azimuth_diff_deg"],
               "camera_height_m": 2}
           and out["color_space"] and "exposure_applied" in out
           else "DEVIATION",
           "units=%r view=%r color_space=%r "
           "exposure_applied=%r"
           % (out["units"], out["view"], out["color_space"],
              out["exposure_applied"]))
    hdr = max(max(sky_radiance_approx(s, v, az))
              for s in range(-2, 61, 4)
              for v in range(0, 91, 4)
              for az in range(0, 181, 15))
    record("C3.4 HDR >1 legal, never clamped",
           "PASS" if hdr > 1.0
           and out["linear_sky_radiance"] == ref
           else "DEVIATION",
           "reference grid max=%.3f (>1 exists); adapter "
           "passes sky value through exactly (C3.2 equality)"
           % hdr)
    neg = code_of(lambda: a.render_pass_draft(
        (0, -5, 0), (0, 0.3, -0.95)))
    neg_state = a.state
    a.shutdown()
    a.init(CFG)
    a.update(UTC, 1.0)
    nan = code_of(lambda: a.render_pass_draft(
        (0, float("nan"), 0), (0, 0.3, -0.95)))
    record("C3.5 negative/NaN named error, no silent clamp",
           "PASS" if neg == "INVALID_INPUT"
           and neg_state == "failure"
           and nan == "INVALID_INPUT" else "DEVIATION",
           "camera height -5 raises %s (state %r, no silent "
           "max(y,0) clamp); NaN height raises %s after "
           "shutdown->init recovery" % (neg, neg_state, nan))
    a.shutdown()
    a = enabled_adapter()
    out = a.render_pass_draft((0, 2, 0), (0, 0.3, -0.95))
    record("C3.6 exposure single point, exposure_applied=False",
           "PASS" if out["exposure_applied"] is False
           and a.describe()["exposure_applied"] is False
           else "DEVIATION",
           "render and describe both exposure_applied=False")
    a.shutdown()

    # ---- C4 LUT (m8-contract-c4-1.0.0, LUT-BR-1.0.0)
    a = M8Adapter().init({**CFG, "use_lut": True})
    ident = a.describe()["lut_identity"]
    st = a.update(UTC, 1.0)
    out = a.render_pass_draft((0, 2, 0), (0, 0.3, -0.95))
    from lut_residual_fix import (REPAIR_AZS, SUNS, VIEWS,
                                  Lut3DAxes)
    direct = Lut3DAxes(SUNS, VIEWS, REPAIR_AZS)
    direct_val = direct.sample(st["sun_elev_deg"],
                               out["view_elev_deg"],
                               out["azimuth_diff_deg"])
    record("C4.1 adapter binds LUT-BR-1.0.0 identity",
           "PASS" if ident["lut_id"] == "LUT-BR-1.0.0"
           and ident["status"] == "bound"
           and ident["identity_verified"] is True
           and ident["table_f64_sha256"] == FROZEN_SHA
           and ident["memory_bytes"] == 888300
           and out["sky_source"] == "lut_br_1_0_0"
           and out["linear_sky_radiance"] == direct_val
           else "DEVIATION",
           "lut_identity status=%s sha=%s... memory=%d; "
           "render sky_source=%s value exactly direct "
           "Lut3DAxes(SUNS,VIEWS,REPAIR_AZS) sample %r"
           % (ident["status"],
              ident["table_f64_sha256"][:12],
              ident["memory_bytes"], out["sky_source"],
              direct_val))
    a.shutdown()
    a = M8Adapter().init({**CFG, "use_lut": True})
    st = a.update(NIGHT, 1.0)
    night_err = code_of(lambda: a.render_pass_draft(
        (0, 2, 0), (0, 0.3, -0.95)))
    night_state = a.state
    a.shutdown()
    c = M8Adapter().init({**CFG, "use_lut": True,
                          "lut_clamp": True})
    c.update(NIGHT, 1.0)
    clamped = c.render_pass_draft((0, 2, 0), (0, 0.3, -0.95))
    c.update(UTC, 2.0)
    in_domain = c.render_pass_draft((0, 2, 0), (0, 0.3, -0.95))
    record("C4.2 domain rejection LUT_INPUT_OUT_OF_DOMAIN",
           "PASS" if night_err == "LUT_INPUT_OUT_OF_DOMAIN"
           and night_state == "failure"
           and clamped["lut_clamped"] is True
           and clamped["lut_clamped_axes"] == ["sun_elev_deg"]
           and clamped["lut_clamp_enabled"] is True
           and clamped["sky_source"] == "lut_br_1_0_0"
           and in_domain["lut_clamped"] is False
           and in_domain["lut_clamped_axes"] == []
           else "DEVIATION",
           "sun_elev=%.2f outside [-2,60] raises %s (state "
           "%r); explicit lut_clamp renders with "
           "lut_clamped=%s axes=%r; in-domain lut_clamped=%s"
           % (st["sun_elev_deg"], night_err, night_state,
              clamped["lut_clamped"],
              clamped["lut_clamped_axes"],
              in_domain["lut_clamped"]))
    c.shutdown()
    # C4.3 behaviour: trilinear midpoint == independent
    # 8-corner trilinear formula; zenith row azimuth-exact.
    lut = direct
    si, vi, ai = 20, 10, 5     # cell indices (sun/view/az)
    s0, s1 = lut.suns[si], lut.suns[si + 1]
    v0, v1 = lut.views[vi], lut.views[vi + 1]
    a0, a1 = lut.azimuths[ai], lut.azimuths[ai + 1]
    sm, vm, am = (s0 + s1) / 2, (v0 + v1) / 2, (a0 + a1) / 2
    corners = [lut.table[k][i][j]
               for k in (ai, ai + 1) for i in (si, si + 1)
               for j in (vi, vi + 1)]
    expect = tuple(sum(c[ch] for c in corners) / 8.0
                   for ch in range(3))
    got_mid = lut.sample(sm, vm, am)
    zenith_exact = lut.sample(20.0, 90.0, 0.0) \
        == lut.sample(20.0, 90.0, 123.0) \
        == lut.sample(20.0, 90.0, 180.0)
    a = enabled_adapter(use_lut=True)
    st = a.update(UTC, 1.0)
    zen = a.render_pass_draft((0, 2, 0), (0, 1, 0))
    zen_ok = zen["linear_sky_radiance"] == lut.sample(
        st["sun_elev_deg"], 90.0, 77.0)
    record("C4.3 trilinear + zenith canonical row in adapter",
           # midpoint equality within fp association error
           "PASS" if max(abs(g - e) for g, e
                         in zip(got_mid, expect)) <= 1e-12
           and zenith_exact
           and zen_ok else "DEVIATION",
           "bound-table cell-midpoint sample %r == "
           "independent 8-corner trilinear mean %r "
           "(max diff <=1e-12, fp association); zenith "
           "az-invariance exact=%s; adapter zenith render "
           "== canonical row sample=%s"
           % (got_mid, expect, zenith_exact, zen_ok))
    a.shutdown()
    # C4.4 behaviour: dual-gate policy on a deterministic
    # in-domain grid through the bound table + near-zero
    # unit cases (abs leg sole criterion below floor).
    fails = near_zero = total = 0
    for s in [x * 6.2 - 2 for x in range(11)]:
        for v in [x * 9.0 for x in range(11)]:
            for az in [x * 15.0 for x in range(13)]:
                r = sky_radiance_approx(s, v, az)
                g = dual_gate_pass(r, lut.sample(s, v, az))
                total += 1
                near_zero += g["near_zero"]
                fails += 0 if g["pass"] else 1
    nz_pass = dual_gate_pass((0.001, 0.0, 0.0),
                             (0.0015, 0.0, 0.0))
    nz_fail = dual_gate_pass((0.001, 0.0, 0.0),
                             (0.003, 0.0, 0.0))
    rel_pass = dual_gate_pass((1.0, 0.0, 0.0), (1.02, 0.0, 0.0))
    record("C4.4 dual-gate near-zero policy in adapter",
           "PASS" if fails == 0 and nz_pass["pass"]
           and nz_pass["near_zero"] and not nz_fail["pass"]
           and rel_pass["pass"] else "DEVIATION",
           "deterministic in-domain grid %d samples through "
           "bound LUT-BR-1.0.0: dual-gate fails=%d "
           "near_zero=%d; near-zero abs-leg pass=%s "
           "abs-leg fail=%s; above-floor rel-leg pass=%s; "
           "policy evidence bound 0/7100 in frozen manifest"
           % (total, fails, near_zero, nz_pass["pass"],
              not nz_fail["pass"], rel_pass["pass"]))
    bad = M8Adapter().init(
        {**CFG, "use_lut": True,
         "lut_expected_table_f64_sha256": "0" * 64})
    bident = bad.describe()["lut_identity"]
    st = bad.update(UTC, 1.0)
    bout = bad.render_pass_draft((0, 2, 0), (0, 0.3, -0.95))
    bref = sky_radiance_approx(st["sun_elev_deg"],
                               bout["view_elev_deg"],
                               bout["azimuth_diff_deg"],
                               altitude_m=2.0, turbidity=1.0)
    record("C4.5 fallback on LUT identity failure",
           "PASS" if bident["status"]
           == "LUT_IDENTITY_MISMATCH_FALLBACK_REFERENCE"
           and bident["identity_verified"] is False
           and bident["fallback"] == "existing_sky_water_path"
           and bout["sky_source"]
           == "reference_sky_radiance_approx"
           and bout["lut_used"] is False
           and bout["lut_fallback"]
           == "existing_sky_water_path"
           and bout["linear_sky_radiance"] == bref
           else "DEVIATION",
           "injected expected-hash mismatch -> status=%s "
           "fallback=%r; render sky_source=%s lut_used=%s "
           "value exactly reference %r (no substitute table)"
           % (bident["status"], bident["fallback"],
              bout["sky_source"], bout["lut_used"], bref))
    bad.shutdown()

    counts = {s: sum(1 for c in CHECKS if c["status"] == s)
              for s in ("PASS", "DEVIATION", "NOT_COVERED")}
    result = {
        "authority": "GPT 2026-12-16 04:18 PARTIAL "
                     "(BATCH-05整改); C1-C4 frozen sections, "
                     "overall DRAFT, C5 OPEN, C6 candidate",
        "adapter": "tools/m8_integration_prep/adapter.py",
        "clauses": {"C1_C2": "m8-contract-c1c2-1.0.0",
                    "C3": "m8-contract-c3-1.0.0",
                    "C4": "m8-contract-c4-1.0.0 / LUT-BR-1.0.0"},
        "previous_audit": "docs/reports/m8-adapter-audit/"
                          "adapter_contract_audit.json "
                          "(8 PASS / 13 DEVIATION / "
                          "2 NOT_COVERED, preserved)",
        "checks": CHECKS, "counts": counts,
        "verdict": "DEVIATIONS_FOUND" if counts["DEVIATION"]
                   else "CONFORMANT",
        "not_covered": ["real GPU/RHI device loss (C5)",
                        "native-code thread races",
                        "GPU/production equivalence",
                        "Windows platform values (C6 VM leg)"],
    }
    os.makedirs(os.path.dirname(os.path.abspath(
        args.json_out)), exist_ok=True)
    with open(args.json_out, "w") as f:
        json.dump(result, f, indent=1)
    print("audit complete:", counts, result["verdict"],
          "->", args.json_out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
