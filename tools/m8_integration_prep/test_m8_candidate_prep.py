#!/usr/bin/env python3
"""M8 integration-candidate prep tests (local CPU reference only).

Covers candidate increment: async cancel/complete race timing,
resource create-failure/rollback matrix (every creation index),
adapter introspection + shutdown-cancels-jobs, extended scene
sample determinism, LUT dual-gate evaluation shape.
DRAFT contract, NOT merged, NOT VERIFIED, no VM/Windows evidence.
"""
import os
import sys
from datetime import datetime, timezone

sys.path.insert(0, os.path.dirname(__file__))
from adapter import (AsyncJob, M8Adapter, M8AdapterError,  # noqa: E402
                     ResourceLedger)
import lut_dual_gate  # noqa: E402
import scene_sample_extended  # noqa: E402

CFG = {"lat_deg": 38.9, "lon_deg": 121.6, "enabled": True,
       "use_lut": True}
UTC = datetime(2026, 12, 16, 0, 0, tzinfo=timezone.utc)


def expect_code(code, fn):
    try:
        fn()
    except M8AdapterError as e:
        assert e.code == code, (e.code, code)
        return
    raise AssertionError(f"expected {code}")


def test_async_race_matrix():
    # cancel wins over later complete (completion timing race)
    j = AsyncJob("lut"); j.begin(); j.cancel()
    expect_code("ASYNC_CANCELLED", lambda: j.complete(1))
    expect_code("ASYNC_NOT_READY", j.result)
    # complete wins over later cancel
    j = AsyncJob("lut"); j.begin(); j.complete(42)
    expect_code("ASYNC_STATE", j.cancel)
    assert j.result() == 42
    # fail then cancel / complete both rejected
    j = AsyncJob("lut"); j.begin(); j.fail("OOM")
    expect_code("ASYNC_STATE", j.cancel)
    expect_code("ASYNC_STATE", lambda: j.complete(1))
    # cancel from pending; double begin; complete before begin
    j = AsyncJob("lut"); j.cancel()
    expect_code("ASYNC_STATE", j.begin)
    j = AsyncJob("lut")
    expect_code("ASYNC_STATE", lambda: j.complete(1))
    j.begin(); expect_code("ASYNC_STATE", j.begin)
    # repeated cancel is a no-op state hold, not an error cascade
    j.cancel(); j.cancel(); assert j.state == "cancelled"
    print("async cancel/complete race matrix PASS")


def test_shutdown_cancels_jobs_and_describe():
    a = M8Adapter().init(CFG)
    d = a.describe()
    # BACKEND-06: GPT 2026-12-16 04:42 PASS WITH CONDITIONS
    # (overall CANDIDATE, C5 thread closed, embed NOT COVERED).
    assert d["contract"] == \
        "C1-C4_FROZEN_1.0.0;OVERALL_CANDIDATE;C5_THREAD_CLOSED;" \
        "C5_DEVICE_LOST_SOFTWARE_SIM_REAL_NOT_COVERED;" \
        "C6_WINDOWS_ACCEPTED_EMBED_NOT_COVERED"
    assert d["gameplay_query_enabled"] is False   # default OFF kept
    assert d["use_lut"] is True and d["live_resources"] == 3
    assert d["generation"] == 1 and d["exposure_applied"] is False
    j1 = a.schedule_async("lut_build"); j1.begin()
    j2 = a.schedule_async("probe")               # stays pending
    j3 = a.schedule_async("done"); j3.begin(); j3.complete("ok")
    a.shutdown()
    assert (j1.state, j2.state, j3.state) == \
        ("cancelled", "cancelled", "completed")
    expect_code("ASYNC_CANCELLED", lambda: j1.complete("late"))
    assert a.live_resources == 0
    a.init(CFG)                                   # re-init generation
    assert a.describe()["generation"] == 2
    a.shutdown()
    print("shutdown cancels jobs / describe PASS")


def test_resource_failure_matrix():
    # fail creation at EVERY index (3 resources with LUT on):
    # rollback reverse order, zero residue, named error, retry ok
    for fail_at in (1, 2, 3):
        calls = {"n": 0}
        def flaky(name, kind, fail_at=fail_at, calls=calls):
            calls["n"] += 1
            if calls["n"] == fail_at:
                raise RuntimeError(f"simulated RHI failure #{fail_at}")
            from adapter import _Resource
            return _Resource(name, kind)
        a = M8Adapter(resource_factory=flaky)
        expect_code("RESOURCE_CREATE_FAILED", lambda: a.init(CFG))
        assert a.state == "uninitialized" and a.live_resources == 0
        a2 = M8Adapter().init(CFG)                # clean retry path
        assert a2.live_resources == 3
        a2.shutdown(); assert a2.live_resources == 0
    # ledger-level: reverse rollback order + double-release named
    led = ResourceLedger()
    rs = [led.create(n, "buffer") for n in ("a", "b", "c")]
    led.rollback_all()
    assert led.release_order == ["c", "b", "a"] and led.live_count == 0
    expect_code("DOUBLE_RELEASE", lambda: led.release(rs[0]))
    assert led.double_release_count == 1
    # invalid config after a good init/shutdown cycle: no residue
    a = M8Adapter().init(CFG); a.shutdown()
    expect_code("INVALID_CONFIG",
                lambda: a.init({**CFG, "turbidity": -1}))
    assert a.live_resources == 0
    print("resource failure/rollback matrix PASS")


def test_scene_sample_extended_deterministic():
    r1 = scene_sample_extended.run_sequence()
    r2 = scene_sample_extended.run_sequence()
    assert r1 == r2                               # byte-level repeat
    labels = [row["label"] for row in r1]
    assert labels == ["night", "sunrise", "noon", "dusk"]
    for row in r1:
        assert row["exposure_applied"] is False
        assert row["query_gate"] == "QUERY_DISABLED"
    print("extended scene sample determinism PASS")


def test_lut_dual_gate_shape():
    rep = lut_dual_gate.evaluate()
    gate = rep["proposed_gate"]
    assert gate["frozen"] is False
    assert gate["gpt_numeric_approval"] is False
    dist = rep["distributions"]
    for name in ("uniform_offset", "boundary_near_horizon",
                 "low_radiance_night", "high_dynamic_range",
                 "azimuth_mismatch_0", "azimuth_mismatch_180"):
        assert name in dist and dist[name]["samples"] == 576
        assert 0.0 <= dist[name]["dual_gate_pass_rate"] <= 1.0
    # azimuth misuse must be visible, not silently passing
    assert dist["azimuth_mismatch_180"]["dual_gate_pass_rate"] < \
        dist["uniform_offset"]["dual_gate_pass_rate"]
    print("LUT dual-gate evaluation shape PASS")


if __name__ == "__main__":
    test_async_race_matrix()
    test_shutdown_cancels_jobs_and_describe()
    test_resource_failure_matrix()
    test_scene_sample_extended_deterministic()
    test_lut_dual_gate_shape()
    print("M8 candidate prep tests PASS [DRAFT, NOT VERIFIED]")
