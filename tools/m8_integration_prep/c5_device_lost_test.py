#!/usr/bin/env python3
"""C5 software device-loss simulation test (BACKEND-07 P2
joint regression rerun; originally BACKEND-06 P0).

GPT 2026-12-16 05:06 PASS WITH CONDITIONS: C5 software-sim
sub-item CLOSED, overall OPEN, real device NOT COVERED;
overall CANDIDATE, not frozen. This script
exercises the adapter-layer device-lost injection
(M8Adapter.inject_device_lost / recover_device) ONLY:
in-flight jobs fail named DEVICE_LOST with a single terminal
state, old-generation resources are released/invalidated,
repeated injection is idempotent, unrecovered render/update/
schedule raise named DEVICE_LOST, recovery rebuilds resources
for a new generation and render works again, and concurrent
device-lost vs complete/cancel/shutdown/repeat-callback races
show no double release and no generation pollution.

Real GPU/driver device loss is NOT COVERED: no real GPU exists
here (Vulkan enumeration below records the lavapipe/llvmpipe
software device as-is; a software device is not a GPU and
grants no hardware claim). Exit 1 on any violation.
"""
import argparse
import json
import os
import sys
import threading
from datetime import datetime, timezone

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, HERE)
from adapter import M8Adapter, M8AdapterError  # noqa: E402

CFG = {"lat_deg": 38.9, "lon_deg": 121.6, "enabled": True}
UTC = datetime(2026, 6, 21, 4, tzinfo=timezone.utc)
violations = []
checks = []


def check(name, ok, detail=""):
    checks.append({"name": name, "pass": bool(ok),
                   "detail": str(detail)})
    if not ok:
        violations.append(f"{name}: {detail}")


def code_of(fn):
    try:
        fn()
        return None
    except M8AdapterError as e:
        return e.code


def basic():
    a = M8Adapter().init(dict(CFG, use_lut=True, lut_clamp=True))
    a.update(UTC, 0.0)
    r0 = a.render_pass_draft((0, 10, 0), (0, 0.5, 1))
    check("pre_loss_render_lut", r0["sky_source"] == "lut_br_1_0_0",
          r0["sky_source"])
    done = a.schedule_async("done")
    done.begin(); done.complete(42)
    running = a.schedule_async("running"); running.begin()
    pending = a.schedule_async("pending")
    old_ledger, gen0 = a._ledger, a.generation
    rep = a.inject_device_lost("test_injection")
    check("state_device_lost", a.state == "device_lost", a.state)
    check("running_failed_named",
          running.state == "failed"
          and running.failure_code == "DEVICE_LOST",
          (running.state, running.failure_code))
    check("pending_failed_named",
          pending.state == "failed"
          and pending.failure_code == "DEVICE_LOST",
          (pending.state, pending.failure_code))
    check("completed_keeps_terminal", done.state == "completed",
          done.state)
    check("report_jobs_single_terminal",
          all(j["state"] in ("completed", "cancelled", "failed")
              for j in rep["jobs"]), rep["jobs"])
    check("resources_released", a.live_resources == 0
          and sorted(rep["resources_released"]) == [
              "ocean_uniform_buffer", "sky_lut",
              "sky_uniform_buffer"], rep["resources_released"])
    check("no_double_release",
          old_ledger.double_release_count == 0
          and len(old_ledger.release_order)
          == len(set(old_ledger.release_order)),
          old_ledger.release_order)
    check("stale_result_completed",
          code_of(done.result) == "STALE_GENERATION")
    check("stale_result_failed",
          code_of(running.result) == "STALE_GENERATION")
    for op, fn in (
            ("render", lambda: a.render_pass_draft(
                (0, 10, 0), (0, 0.5, 1))),
            ("update", lambda: a.update(UTC, 1.0)),
            ("schedule", lambda: a.schedule_async("x")),
            ("set_enabled", lambda: a.set_enabled(False))):
        check(f"unrecovered_{op}_named_device_lost",
              code_of(fn) == "DEVICE_LOST", code_of(fn))
    for i in range(3):
        rep2 = a.inject_device_lost("repeat")
        check(f"repeat_idempotent_{i}",
              rep2["idempotent_repeat"] is True
              and a.live_resources == 0
              and old_ledger.double_release_count == 0
              and a.device_lost_count == 1, rep2)
    d = a.describe()
    check("describe_observable",
          d["state"] == "device_lost"
          and d["failure_code"] == "DEVICE_LOST"
          and d["device_lost_count"] == 1
          and d["last_device_lost"]["simulated"] is True
          and d["last_device_lost"]["real_hardware"]
          == "NOT_COVERED", d["state"])
    rec = a.recover_device()
    check("recover_new_generation",
          rec["recovered"] and a.generation == gen0 + 1
          and a.state == "initialized"
          and a.live_resources == 3, rec)
    check("recover_render_needs_update",
          code_of(lambda: a.render_pass_draft(
              (0, 10, 0), (0, 0.5, 1))) == "LIFECYCLE")
    a.update(UTC, 2.0)
    r1 = a.render_pass_draft((0, 10, 0), (0, 0.5, 1))
    check("post_recover_render_lut",
          r1["sky_source"] == "lut_br_1_0_0"
          and r1["linear_sky_radiance"]
          == r0["linear_sky_radiance"], r1["sky_source"])
    job = a.schedule_async("after"); job.begin(); job.complete(7)
    check("post_recover_job_result", job.result() == 7)
    check("old_job_still_stale",
          code_of(done.result) == "STALE_GENERATION")
    a.shutdown()
    check("inject_after_shutdown_named",
          code_of(a.inject_device_lost) == "LIFECYCLE")
    check("recover_when_not_lost_named",
          code_of(a.recover_device) == "LIFECYCLE")


def flag_off_and_paused():
    a = M8Adapter().init({"lat_deg": 38.9, "lon_deg": 121.6,
                          "enabled": False})
    a.inject_device_lost()
    check("flag_off_device_lost", a.state == "device_lost"
          and a.live_resources == 0, a.state)
    check("flag_off_unrecovered_render_named",
          code_of(lambda: a.render_pass_draft(
              (0, 10, 0), (0, 0.5, 1))) == "DEVICE_LOST")
    a.recover_device()
    check("flag_off_recover_fallback",
          a.update(UTC, 0.0)
          == {"fallback": "existing_sky_water_path"}
          and a.live_resources == 0)
    a.pause()
    a.inject_device_lost()
    a.recover_device()
    check("paused_loss_recover_initialized",
          a.state == "initialized", a.state)
    a.shutdown()
    b = M8Adapter()
    check("inject_uninitialized_named",
          code_of(b.inject_device_lost) == "LIFECYCLE")


def recover_failure_retry():
    fail = {"on": False}

    def factory(name, kind):
        if fail["on"] and name == "ocean_uniform_buffer":
            raise RuntimeError("injected create failure")
        from adapter import _Resource
        return _Resource(name, kind)

    a = M8Adapter(resource_factory=factory).init(dict(CFG))
    a.inject_device_lost()
    fail["on"] = True
    check("recover_alloc_failure_named",
          code_of(a.recover_device) == "RESOURCE_CREATE_FAILED")
    check("recover_failure_stays_device_lost_zero_residue",
          a.state == "device_lost" and a.live_resources == 0
          and a.describe()["last_recovery"]["recovered"]
          is False, a.state)
    fail["on"] = False
    a.recover_device()
    a.update(UTC, 0.0)
    check("recover_retry_render",
          "linear_sky_radiance" in a.render_pass_draft(
              (0, 10, 0), (0, 0.5, 1)))
    a.shutdown()


def race(name, rounds, actions):
    """actions(adapter, job) -> list of callables raced from a
    barrier. Invariants checked every round."""
    bad = 0
    outcomes = {}
    for rnd in range(rounds):
        a = M8Adapter().init(dict(CFG))
        job = a.schedule_async("race"); job.begin()
        old_ledger = a._ledger
        fns = actions(a, job)
        barrier = threading.Barrier(len(fns))
        errors = []

        def run(fn):
            barrier.wait()
            try:
                fn()
            except M8AdapterError as e:
                errors.append(e.code)
            except Exception as e:  # noqa: BLE001
                errors.append("UNEXPECTED:%r" % (e,))

        threads = [threading.Thread(target=run, args=(f,))
                   for f in fns]
        order = threads if rnd % 2 == 0 else threads[::-1]
        for t in order:
            t.start()
        for t in threads:
            t.join(timeout=10)
        ok = (not any(t.is_alive() for t in threads)
              and job.state in ("completed", "cancelled",
                                "failed")
              and (job.state != "failed"
                   or job.failure_code == "DEVICE_LOST")
              and old_ledger.double_release_count == 0
              and len(old_ledger.release_order)
              == len(set(old_ledger.release_order))
              and a.state in ("device_lost", "shutdown",
                              "initialized")
              and (a.live_resources == 0
                   if a.state in ("device_lost", "shutdown")
                   else a.live_resources == 2)
              and not any(e.startswith("UNEXPECTED")
                          for e in errors)
              # loss/shutdown always invalidates old gen
              and code_of(job.result) == "STALE_GENERATION")
        # generation pollution: registry holds only current gen
        ok = ok and all(j.generation == a.generation
                        for j in a._jobs)
        outcomes[a.state + "/" + job.state] = \
            outcomes.get(a.state + "/" + job.state, 0) + 1
        if not ok:
            bad += 1
            if bad <= 3:
                violations.append(
                    f"{name} round {rnd}: state={a.state} "
                    f"job={job.state}/{job.failure_code} "
                    f"live={a.live_resources} errors={errors} "
                    f"release={old_ledger.release_order} "
                    f"double={old_ledger.double_release_count}")
        try:
            a.shutdown()
        except M8AdapterError:
            pass
    check(f"race_{name}", bad == 0,
          f"rounds={rounds} bad={bad} outcomes={outcomes}")
    return {"rounds": rounds, "violations": bad,
            "outcomes": outcomes}


def vulkan_enumeration():
    try:
        from c6_platform_probe import vulkan_devices
        vk = vulkan_devices()
    except Exception as e:  # noqa: BLE001
        vk = {"status": "NOT_COVERED", "note": repr(e),
              "devices": []}
    check("vulkan_enumeration_recorded", "devices" in vk, vk)
    return vk


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--json-out", default=os.path.join(
        REPO, "docs", "reports", "c5-device-c6-backend06",
        "c5_device_lost_test.json"))
    args = ap.parse_args(argv)
    sys.setswitchinterval(1e-7)
    basic()
    flag_off_and_paused()
    recover_failure_retry()
    races = {
        "device_lost_vs_complete": race(
            "device_lost_vs_complete", 300,
            lambda a, j: [a.inject_device_lost,
                          lambda: j.complete(1)]),
        "device_lost_vs_cancel": race(
            "device_lost_vs_cancel", 300,
            lambda a, j: [a.inject_device_lost, j.cancel]),
        "device_lost_vs_shutdown": race(
            "device_lost_vs_shutdown", 200,
            lambda a, j: [a.inject_device_lost, a.shutdown]),
        "multi_device_lost_callbacks": race(
            "multi_device_lost_callbacks", 200,
            lambda a, j: [a.inject_device_lost] * 4),
        "device_lost_vs_complete_cancel_shutdown": race(
            "device_lost_vs_complete_cancel_shutdown", 200,
            lambda a, j: [a.inject_device_lost,
                          lambda: j.complete(1), j.cancel,
                          a.shutdown]),
        "recover_vs_repeat_inject": race(
            "recover_vs_repeat_inject", 200,
            lambda a, j: [_lose_then_recover(a),
                          a.inject_device_lost]),
    }
    vk = vulkan_enumeration()
    result = {
        "authority": "GPT 2026-12-16 05:06 PASS WITH "
                     "CONDITIONS; BACKEND-07 P2 joint "
                     "regression (software sim only)",
        "scope": "software device-loss SIMULATION at adapter "
                 "layer; real GPU/driver loss NOT COVERED",
        "checks": checks,
        "checks_pass": sum(c["pass"] for c in checks),
        "checks_total": len(checks),
        "races": races,
        "vulkan_enumeration": vk,
        "vulkan_note": "lavapipe/llvmpipe software device(s) "
                       "are not a GPU; enumeration recorded "
                       "as-is, no hardware claim",
        "violations": violations,
        "not_covered": [
            "real GPU/RHI device loss and driver recovery",
            "native-code (C++) device-lost callbacks/races",
            "GPU equivalence of post-recovery render",
            "merge to main (waits for B50)"],
    }
    out = args.json_out
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w") as f:
        json.dump(result, f, indent=1, default=str)
    print(f"checks {result['checks_pass']}/{len(checks)} "
          f"violations={len(violations)}")
    for k, v in races.items():
        print(k, v)
    print("vulkan:", json.dumps(vk, default=str)[:400])
    print("evidence ->", out)
    return 1 if violations else 0


def _lose_then_recover(a):
    def fn():
        try:
            a.inject_device_lost()
        except M8AdapterError:
            pass
        try:
            a.recover_device()
        except M8AdapterError:
            pass
    return fn


if __name__ == "__main__":
    sys.exit(main())
