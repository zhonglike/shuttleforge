#!/usr/bin/env python3
"""REV-01/02/03/04/05/07 fix closure tests (GPT 2026-12-16
02:13 PARTIAL: HIGH must fix, MEDIUM same round with per-item
evidence; REV-06/08 LOW registered only). Local CPU reference,
DRAFT not frozen, candidate not merged, NOT VERIFIED.
Old defect evidence preserved in M8_CANDIDATE_INDEPENDENT_REVIEW
+ review_probe.py history; this file asserts FIXED behavior."""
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
FB = {"fallback": "existing_sky_water_path"}


def expect_code(code, fn):
    try:
        fn()
    except M8AdapterError as e:
        assert e.code == code, (e.code, code)
        return e
    raise AssertionError(f"expected {code}")


def test_rev01_flag_off_zero_alloc():
    # flag off: init allocates nothing, update+render fallback,
    # no偷启 (schedule rejected), describe truthful
    a = M8Adapter().init({**CFG, "enabled": False})
    assert a.live_resources == 0 and a.describe()["live_resources"] == 0
    assert a.update(UTC, 0.0) == FB
    assert a.render_pass_draft((0, 2, 0), (0, 0, -1)) == FB
    expect_code("FLAG_DISABLED", lambda: a.schedule_async("x"))
    assert a.live_resources == 0
    a.shutdown(); assert a.live_resources == 0
    # before init / after shutdown: predictable named failure
    b = M8Adapter()
    expect_code("LIFECYCLE", lambda: b.render_pass_draft((0, 0, 0), (0, 0, -1)))
    expect_code("LIFECYCLE", lambda: b.update(UTC, 0.0))
    b.init(CFG); b.update(UTC, 0.0); b.shutdown()
    expect_code("LIFECYCLE", lambda: b.render_pass_draft((0, 0, 0), (0, 0, -1)))
    assert b.live_resources == 0
    # switch on/off interleaved (deterministic concurrency model):
    # off releases all, on reallocates, counts exact each step
    c = M8Adapter().init({**CFG, "enabled": False})
    for _ in range(20):
        assert c.set_enabled(True) is True and c.live_resources == 3
        c.update(UTC, 1.0)
        assert c.render_pass_draft((0, 2, 0), (0, 0, -1))["exposure_applied"] is False
        assert c.set_enabled(False) is False and c.live_resources == 0
        assert c.render_pass_draft((0, 2, 0), (0, 0, -1)) == FB
    c.shutdown()
    # switch-on allocation failure: stays off, zero residue
    calls = {"n": 0}
    def flaky(name, kind):
        calls["n"] += 1
        if calls["n"] == 2:
            raise RuntimeError("simulated RHI failure")
        return _Resource(name, kind)
    d = M8Adapter(resource_factory=flaky).init({**CFG, "enabled": False})
    expect_code("RESOURCE_CREATE_FAILED", lambda: d.set_enabled(True))
    assert d.enabled is False and d.live_resources == 0
    assert d.render_pass_draft((0, 2, 0), (0, 0, -1)) == FB
    d.shutdown()
    print("REV-01 flag-off zero-alloc/fallback/switch PASS")


def test_rev02_generation_isolation():
    a = M8Adapter().init(CFG)
    done = a.schedule_async("gen1"); done.begin(); done.complete({"v": 1})
    assert done.result() == {"v": 1} and done.generation == 1
    a.shutdown()
    expect_code("STALE_GENERATION", done.result)   # after shutdown
    assert a.describe()["jobs"] == []              # registry converged
    a.init(CFG)
    assert a.generation == 2
    expect_code("STALE_GENERATION", done.result)   # gen1 unreadable in gen2
    assert a.describe()["jobs"] == []
    # cancel/complete race across shutdown: late complete named
    j = a.schedule_async("gen2"); j.begin(); a.shutdown()
    assert j.state == "cancelled"
    expect_code("ASYNC_CANCELLED", lambda: j.complete(1))
    expect_code("STALE_GENERATION", j.result)
    # repeated generations: registry bounded, only current listed
    for gen in range(3, 13):
        a.init(CFG)
        jj = a.schedule_async(f"g{gen}"); jj.begin(); jj.complete(gen)
        assert jj.result() == gen
        assert a.describe()["jobs"] == [(f"g{gen}", "completed", gen)]
        a.shutdown()
        assert a.describe()["jobs"] == []
    # standalone job (no owner) unaffected
    s = AsyncJob("solo"); s.begin(); s.complete(7); assert s.result() == 7
    print("REV-02 generation isolation/registry convergence PASS")


def test_rev03_unified_failure_state():
    calls = {"n": 0}
    def flaky(name, kind):
        calls["n"] += 1
        if calls["n"] > 3:
            raise RuntimeError("simulated RHI failure")
        return _Resource(name, kind)
    a = M8Adapter(resource_factory=flaky).init(CFG); a.shutdown()
    expect_code("RESOURCE_CREATE_FAILED", lambda: a.init(CFG))
    d = a.describe()
    assert a.state == "uninitialized" and d["enabled"] is False
    assert d["use_lut"] is False and d["jobs"] == [] and a.live_resources == 0
    b = M8Adapter().init(CFG); b.shutdown()
    expect_code("INVALID_CONFIG", lambda: b.init({**CFG, "turbidity": -1}))
    d = b.describe()   # SAME unified state as resource failure
    assert b.state == "uninitialized" and d["enabled"] is False
    assert d["use_lut"] is False and b.live_resources == 0
    # retry after either failure works cleanly
    b.init(CFG); assert b.live_resources == 3; b.shutdown()
    print("REV-03 unified failure state PASS")


def test_rev04_ledger_identity():
    led = ResourceLedger()
    foreign = _Resource("foreign", "buffer")
    expect_code("FOREIGN_RESOURCE", lambda: led.release(foreign))
    assert foreign.released is False and led.live_count == 0
    shared = _Resource("shared", "buffer")
    led2 = ResourceLedger(factory=lambda n, k: shared)
    led2.create("a", "buffer")
    expect_code("RESOURCE_ALIAS", lambda: led2.create("b", "buffer"))
    assert led2.live_count == 1
    led2.rollback_all(); assert led2.live_count == 0
    expect_code("DOUBLE_RELEASE", lambda: led2.release(shared))
    # rollback continues past a failing release, zero residue
    led3 = ResourceLedger()
    rs = [led3.create(n, "buffer") for n in ("a", "b", "c")]
    orig_release = led3.release
    def failing_release(res):
        if res.name == "b":
            # simulate one release failing mid-rollback; the
            # ledger must still release a/c and end zero-residue
            led3._owned = [o for o in led3._owned if o is not res]
            res.released = True
            raise M8AdapterError("DOUBLE_RELEASE", res.name)
        return orig_release(res)
    led3.release = failing_release
    try:
        led3.rollback_all(); raise AssertionError("expected rollback error")
    except M8AdapterError as e:
        assert e.code in ("ROLLBACK_INCOMPLETE", "DOUBLE_RELEASE")
    assert led3.live_count == 0
    print("REV-04 ledger foreign/alias/rollback-continue PASS")


def test_rev05_validation_named():
    a = M8Adapter()
    expect_code("INVALID_CONFIG", lambda: a.init({"lon_deg": 121.6}))
    expect_code("INVALID_CONFIG", lambda: a.init({**CFG, "lat_deg": True}))
    expect_code("INVALID_CONFIG", lambda: a.init({**CFG, "lat_deg": float("nan")}))
    expect_code("INVALID_CONFIG", lambda: a.init({**CFG, "waves": ()}))
    expect_code("INVALID_CONFIG", lambda: a.init({**CFG, "enabled": "yes"}))
    assert a.state == "uninitialized" and a.live_resources == 0
    b = M8Adapter().init(CFG)
    expect_code("INVALID_INPUT", lambda: b.update(UTC, float("nan")))
    # BATCH-05 C2.4整改: invalid update enters the unified
    # failure state; recovery is shutdown -> init (was: state
    # stayed initialized and a second invalid update repeated
    # INVALID_INPUT).
    assert b.state == "failure" and b.failure_code == "INVALID_INPUT"
    b.shutdown(); b.init(CFG)
    expect_code("INVALID_INPUT", lambda: b.update(UTC, float("inf")))
    assert b.state == "failure"
    b.shutdown()
    c = M8Adapter().init({**CFG, "gameplay_query_enabled": True})
    expect_code("INVALID_INPUT", lambda: c.sample_height_normal(float("nan"), 0, 0))
    expect_code("INVALID_INPUT", lambda: c.sample_height_normal(0, 0, float("inf")))
    out = c.sample_height_normal(1.0, 2.0, 3.0)
    assert math.isfinite(out["height_m"])
    c.shutdown()
    print("REV-05 named validation/no-NaN-propagation PASS")


def test_rev07_linear_output_self_describing():
    a = M8Adapter().init(CFG); a.update(UTC, 1.0)
    r1 = a.render_pass_draft((0, 2, 0), (0, 0, -1))
    r2 = a.render_pass_draft((0, 500, 0), (0, 1, 0))
    assert r1["units"] and r1["color_space"]
    assert r1["exposure_applied"] is False
    assert abs(r2["view_elev_deg"] - 90.0) < 1e-9
    assert r1["view_elev_deg"] == 0.0 and r2["camera_height_m"] == 500
    assert r1["linear_sky_radiance"] != r2["linear_sky_radiance"]
    expect_code("INVALID_INPUT", lambda: a.render_pass_draft((0, 0, 0), (0, 0, 0)))
    # BATCH-05 C2.4整改: invalid render -> unified failure
    # state; recover shutdown -> init before the next case.
    assert a.state == "failure"
    a.shutdown(); a.init(CFG); a.update(UTC, 1.0)
    expect_code("INVALID_INPUT", lambda: a.render_pass_draft((0, float("nan"), 0), (0, 0, -1)))
    assert a.state == "failure"
    a.shutdown()
    print("REV-07 explicit view/units/color_space PASS")


if __name__ == "__main__":
    test_rev01_flag_off_zero_alloc()
    test_rev02_generation_isolation()
    test_rev03_unified_failure_state()
    test_rev04_ledger_identity()
    test_rev05_validation_named()
    test_rev07_linear_output_self_describing()
    print("REV fix closure tests PASS [DRAFT, NOT VERIFIED]")
