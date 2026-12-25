#!/usr/bin/env python3
"""M8 integration-prep tests (local CPU reference only)."""
import os
import sys
from datetime import datetime, timezone

sys.path.insert(0, os.path.dirname(__file__))
from adapter import (AsyncJob, M8Adapter, M8AdapterError,  # noqa: E402
                     ResourceLedger, check_dependency_graph)
import lut_probe  # noqa: E402

CFG = {"lat_deg": 38.9, "lon_deg": 121.6, "enabled": True}
UTC = datetime(2026, 12, 16, 0, 0, tzinfo=timezone.utc)


def expect_code(code, fn):
    try:
        fn()
    except M8AdapterError as e:
        assert e.code == code, (e.code, code)
        return
    raise AssertionError(f"expected {code}")


def test_lifecycle_and_flag():
    a = M8Adapter()
    expect_code("LIFECYCLE", lambda: a.update(UTC, 0.0))
    a.init({**CFG, "enabled": False})
    assert a.update(UTC, 0.0) == {"fallback": "existing_sky_water_path"}
    expect_code("LIFECYCLE", lambda: a.init(CFG))
    a.shutdown()
    # BATCH-05 C1.1整改: second shutdown is a named LIFECYCLE
    # error (no silent no-op), was idempotent before.
    expect_code("LIFECYCLE", a.shutdown)
    assert a.live_resources == 0
    a.init(CFG)                          # re-init after shutdown
    st = a.update(UTC, 12.5)
    assert 0 < st["sun_elev_deg"] < 20
    out = a.render_pass_draft((0, 2, 0), (0, 0.3, -0.95))
    assert out["exposure_applied"] is False
    assert all(v >= 0 for v in out["linear_sky_radiance"])
    assert all(0 < v <= 1 for v in out["transmittance_1km"])
    a.shutdown()
    print("lifecycle/flag/linear-output PASS")


def test_config_validation_no_half_init():
    for bad in ({**CFG, "lat_deg": 91}, {**CFG, "lon_deg": -181},
                {**CFG, "waves": [(1, 0, -5, 0.1, 0.5, 1)]},
                {**CFG, "waves": [(1, 0, 10, 0.1, 2.0, 1)]},
                {**CFG, "turbidity": 0}):
        a = M8Adapter()
        expect_code("INVALID_CONFIG", lambda b=bad: a.init(b))
        assert a.state == "uninitialized" and a.live_resources == 0
    print("config validation / no half-init PASS")


def test_resource_rollback_on_create_failure():
    calls = {"n": 0}
    def flaky(name, kind):
        calls["n"] += 1
        if calls["n"] == 3:              # LUT creation fails
            raise RuntimeError("simulated RHI OOM")
        from adapter import _Resource
        return _Resource(name, kind)
    a = M8Adapter(resource_factory=flaky)
    expect_code("RESOURCE_CREATE_FAILED",
                lambda: a.init({**CFG, "use_lut": True}))
    assert a.state == "uninitialized" and a.live_resources == 0
    # Ledger: reverse-order rollback, double-release named.
    led = ResourceLedger()
    r1, r2 = led.create("a", "buffer"), led.create("b", "texture")
    led.rollback_all()
    assert led.release_order == ["b", "a"] and led.live_count == 0
    expect_code("DOUBLE_RELEASE", lambda: led.release(r1))
    assert led.double_release_count == 1
    print("resource create/rollback/double-release PASS")


def test_async_cancel_complete():
    j = AsyncJob("lut_build")
    expect_code("ASYNC_NOT_READY", j.result)
    j.begin(); j.cancel()
    expect_code("ASYNC_CANCELLED", lambda: j.complete(1))
    expect_code("ASYNC_NOT_READY", j.result)
    j2 = AsyncJob("uniform_upload")
    j2.begin(); j2.complete("done")
    assert j2.result() == "done"
    expect_code("ASYNC_STATE", j2.cancel)
    j3 = AsyncJob("x"); j3.begin(); j3.fail("OOM")
    assert j3.state == "failed"
    print("async cancel/complete/fail semantics PASS")


def test_dependency_graph():
    ok, cycle = check_dependency_graph()
    assert ok and cycle is None
    bad = {"a": ["b"], "b": ["a"]}
    ok, cycle = check_dependency_graph(bad)
    assert not ok and cycle[0] == cycle[-1]
    ok, _ = check_dependency_graph({"a": ["ghost"]})
    assert not ok
    print("dependency graph acyclic + cycle detection PASS")


def test_gameplay_query_gate_and_pure():
    a = M8Adapter().init(CFG)
    expect_code("QUERY_DISABLED", lambda: a.sample_height_normal(0, 0, 0))
    a.shutdown()
    a = M8Adapter().init({**CFG, "gameplay_query_enabled": True})
    q1 = a.sample_height_normal(3.0, -2.0, 7.5)
    q2 = a.sample_height_normal(3.0, -2.0, 7.5)
    assert q1 == q2                       # deterministic pure function
    a.shutdown()
    print("gameplay query gate + determinism PASS")


def test_lut_probe():
    r = lut_probe.run_probe()
    assert r["samples"] == 1600 and r["boundary_clamp_ok"]
    assert r["abs_err_p50"] <= r["abs_err_p95"] <= r["abs_err_max"]
    assert r["memory_bytes_rgb_f32"] == 63 * 46 * 12
    assert r["tolerance_frozen"] is False
    print(f"LUT probe PASS max={r['abs_err_max']:.6f} "
          f"p95={r['abs_err_p95']:.6f} rel_p95={r['rel_err_p95']:.4f} "
          f"rel_max={r['rel_err_max']:.4f} (low-radiance region)")


if __name__ == "__main__":
    test_lifecycle_and_flag()
    test_config_validation_no_half_init()
    test_resource_rollback_on_create_failure()
    test_async_cancel_complete()
    test_dependency_graph()
    test_gameplay_query_gate_and_pure()
    test_lut_probe()
    print("M8 integration prep tests PASS [DRAFT, NOT VERIFIED]")
