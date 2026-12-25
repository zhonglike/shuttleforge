#!/usr/bin/env python3
"""M8 candidate INDEPENDENT REVIEW probes (local CPU, DRAFT).

Each probe asserts the CURRENT candidate behavior, including
demonstrated defects (labelled DEFECT). A green run therefore
means "behavior reproduced as reviewed", NOT "candidate clean".
Findings graded in docs/reports/
M8_CANDIDATE_INDEPENDENT_REVIEW.md. No VM/Windows evidence,
NOT VERIFIED, contract not frozen, candidate not merged.
"""
import math
import os
import sys
from datetime import datetime, timezone

sys.path.insert(0, os.path.dirname(__file__))
from adapter import (AsyncJob, M8Adapter, M8AdapterError,  # noqa: E402
                     ResourceLedger, _Resource)

CFG = {"lat_deg": 38.9, "lon_deg": 121.6, "enabled": True,
       "use_lut": True}
UTC = datetime(2026, 12, 16, 4, 0, tzinfo=timezone.utc)
FINDINGS = []


def record(fid, severity, title, detail):
    FINDINGS.append({"id": fid, "severity": severity,
                     "title": title, "detail": detail})
    print(f"[{severity}] {fid} {title}: {detail}")


def expect_code(code, fn):
    try:
        fn()
    except M8AdapterError as e:
        assert e.code == code, (e.code, code)
        return
    raise AssertionError(f"expected {code}")


def probe_flag_off_render():
    # REV-01: enabled=False update() returns fallback and never
    # sets _sky_state; render_pass_draft checks sky_state BEFORE
    # the flag, so the flag-off path raises instead of fallback.
    a = M8Adapter().init({**CFG, "enabled": False})
    assert a.update(UTC, 0.0) == {"fallback": "existing_sky_water_path"}
    expect_code("LIFECYCLE",
                lambda: a.render_pass_draft((0, 2, 0), (0, 0, -1)))
    # flag-off still allocates all resources at init
    assert a.live_resources == 3
    record("REV-01", "HIGH", "flag-off render raises, allocates",
           "update fallback but render LIFECYCLE; 3 resources "
           "owned while disabled")
    a.shutdown()


def probe_generation_stale_jobs():
    # REV-02: jobs registry survives shutdown+re-init; a job
    # completed in generation 1 keeps its result readable in
    # generation 2 (stale write/read across generation), and
    # describe() lists dead-generation jobs. Registry unbounded.
    a = M8Adapter().init(CFG)
    done = a.schedule_async("gen1_lut"); done.begin()
    done.complete({"lut": "gen1"})
    a.shutdown(); a.init(CFG)
    assert a.generation == 2
    assert done.result() == {"lut": "gen1"}          # stale read
    assert ("gen1_lut", "completed") in a.describe()["jobs"]
    record("REV-02", "HIGH", "stale job result across generation",
           "gen1 result readable in gen2; registry never pruned")
    a.shutdown()


def probe_failed_reinit_state():
    # REV-03: resource-failed re-init leaves state=uninitialized
    # but enabled/_cfg from the previous generation (describe
    # lies); invalid-config re-init leaves state=shutdown.
    # Inconsistent failure-state contract.
    calls = {"n": 0}
    def flaky(name, kind):
        calls["n"] += 1
        if calls["n"] > 3:      # first init ok, re-init fails #1
            raise RuntimeError("simulated RHI failure")
        return _Resource(name, kind)
    a = M8Adapter(resource_factory=flaky).init(CFG)
    a.shutdown()
    expect_code("RESOURCE_CREATE_FAILED", lambda: a.init(CFG))
    d = a.describe()
    assert a.state == "uninitialized" and d["enabled"] is True
    assert d["use_lut"] is True and a.live_resources == 0
    b = M8Adapter().init(CFG); b.shutdown()
    expect_code("INVALID_CONFIG",
                lambda: b.init({**CFG, "turbidity": -1}))
    assert b.state == "shutdown"     # different failure state
    record("REV-03", "MEDIUM", "failed re-init state inconsistent",
           "resource-fail -> uninitialized+stale enabled/cfg; "
           "config-fail -> shutdown")
    a.shutdown(); b.shutdown()


def probe_ledger_foreign_and_alias():
    # REV-04: ledger.release accepts foreign resources (not
    # owned) and marks them released; factory aliasing the
    # same object twice makes rollback_all raise mid-way,
    # leaving later resources unreleased.
    led = ResourceLedger()
    foreign = _Resource("foreign", "buffer")
    led.release(foreign)
    assert foreign.released and led.live_count == 0
    shared = _Resource("shared", "buffer")
    led2 = ResourceLedger(factory=lambda n, k: shared)
    led2.create("a", "buffer"); led2.create("b", "buffer")
    expect_code("DOUBLE_RELEASE", led2.rollback_all)
    assert led2.live_count == 1     # rollback aborted mid-way
    record("REV-04", "MEDIUM", "ledger foreign/alias holes",
           "foreign release accepted; aliased rollback aborts "
           "with residue")


def probe_config_validation_gaps():
    # REV-05: missing keys raise bare KeyError (not named);
    # empty waves, bool lat, NaN sim_time / query inputs pass.
    a = M8Adapter()
    try:
        a.init({"lon_deg": 121.6})
        raise AssertionError("expected KeyError")
    except KeyError:
        pass
    b = M8Adapter().init({**CFG, "waves": ()})
    assert b.update(UTC, float("nan"))["sim_time_s"] != \
        b.update(UTC, float("nan"))["sim_time_s"]  # NaN stored
    c = M8Adapter().init({**CFG, "gameplay_query_enabled": True})
    out = c.sample_height_normal(float("nan"), 0.0, 0.0)
    assert math.isnan(out["height_m"])             # NaN propagates
    record("REV-05", "MEDIUM", "validation gaps",
           "KeyError unnamed; empty waves ok; NaN time/query "
           "propagate silently")
    b.shutdown(); c.shutdown()


def probe_async_semantics():
    # REV-06: cancel() idempotent only from cancelled; fail()
    # from pending rejected (pending job cannot fail); result()
    # after fail hides the failure code; no generation tag,
    # no thread-safety (documented harness limit).
    j = AsyncJob("x"); j.cancel(); j.cancel()
    assert j.state == "cancelled"
    j2 = AsyncJob("y")
    expect_code("ASYNC_STATE", lambda: j2.fail("OOM"))
    j3 = AsyncJob("z"); j3.begin(); j3.fail("OOM")
    expect_code("ASYNC_NOT_READY", j3.result)   # code lost
    record("REV-06", "LOW", "async semantics asymmetries",
           "pending cannot fail; failure code not retrievable")


def probe_render_convention():
    # REV-07: render hardcodes view_elev=15/azimuth_diff=60,
    # ignores camera y and view_dir elevation; linear units
    # documented in docstring only, no units field in output.
    a = M8Adapter().init(CFG); a.update(UTC, 1.0)
    r1 = a.render_pass_draft((0, 2, 0), (0, 0, -1))
    r2 = a.render_pass_draft((0, 500, 0), (0, 1, 0))
    assert r1["linear_sky_radiance"] == r2["linear_sky_radiance"]
    assert r1["exposure_applied"] is False
    assert "units" not in r1 and "color_space" not in r1
    record("REV-07", "MEDIUM", "render convention implicit",
           "view fixed 15deg/az60, camera y ignored, no "
           "units/colorspace fields in output")
    a.shutdown()


def probe_good_paths():
    # Confirmed-good: shutdown cancels in-flight, late complete
    # rejected, rollback reverse order, query default off,
    # double shutdown idempotent, init-while-initialized named.
    a = M8Adapter().init(CFG)
    j = a.schedule_async("lut"); j.begin()
    expect_code("LIFECYCLE", lambda: a.init(CFG))
    expect_code("QUERY_DISABLED",
                lambda: a.sample_height_normal(0, 0, 0))
    a.shutdown(); a.shutdown()
    assert j.state == "cancelled" and a.live_resources == 0
    expect_code("ASYNC_CANCELLED", lambda: j.complete(1))
    record("REV-00", "PASS", "core contract paths hold",
           "shutdown-cancel/late-complete/rollback/query-gate/"
           "idempotent shutdown as designed")


if __name__ == "__main__":
    probe_good_paths()
    probe_flag_off_render()
    probe_generation_stale_jobs()
    probe_failed_reinit_state()
    probe_ledger_foreign_and_alias()
    probe_config_validation_gaps()
    probe_async_semantics()
    probe_render_convention()
    print(f"review probes reproduced: {len(FINDINGS)} findings "
          "[candidate NOT clean, NOT VERIFIED]")
