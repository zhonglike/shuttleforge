#!/usr/bin/env python3
"""C5 software-layer real-multithreading race tests (P3).

GPT 2026-12-16 03:34 CST PASS WITH CONDITIONS: C1-C4 frozen
sections, overall contract DRAFT, C5 OPEN, C6 candidate.
This advances C5 at the SOFTWARE layer only: real
threading.Thread concurrency (barrier-synchronised starts,
tiny switch interval, alternating thread order) against the
adapter harness, many rounds, single-terminal-state
statistics. Scenarios: cancel/complete race, cancel/fail
race, shutdown with in-flight jobs, generation pollution
(schedule vs shutdown+re-init), double release (ledger and
concurrent double shutdown), and a SIMULATED device-loss
semantics check.

Separation, stated plainly: simulated device loss is not
device loss. Real GPU/RHI device loss, real driver recovery,
and native-code thread races are NOT COVERED here; CPython's
GIL also means a zero-violation run would not prove
thread-safety of a native implementation. Violations found
are reported as-is and exit 1; a clean run exits 0.
"""
import argparse
import json
import os
import platform
import sys
import threading
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, HERE)
from adapter import (AsyncJob, M8Adapter, M8AdapterError,  # noqa: E402
                     ResourceLedger)

CFG = {"lat_deg": 38.9, "lon_deg": 121.6, "enabled": True}


def race(fns):
    """Run fns from a common barrier; return outcome codes."""
    barrier = threading.Barrier(len(fns))
    out = [None] * len(fns)

    def run(i, fn):
        barrier.wait()
        try:
            fn()
            out[i] = "ok"
        except M8AdapterError as e:
            out[i] = e.code
        except Exception as e:  # noqa: BLE001 - recorded
            out[i] = "UNEXPECTED:" + type(e).__name__

    threads = [threading.Thread(target=run, args=(i, f))
               for i, f in enumerate(fns)]
    for t in threads:
        t.start()
    for t in threads:
        t.join()
    return out


def scenario_cancel_complete(rounds):
    viol, dist = 0, Counter()
    for i in range(rounds):
        job = AsyncJob("race")
        job.begin()
        pair = [job.cancel, lambda: job.complete(1)]
        if i % 2:
            pair.reverse()
        out = race(pair)
        dist[(tuple(sorted(out)), job.state)] += 1
        if out.count("ok") != 1 or job.state not in (
                "cancelled", "completed"):
            viol += 1
        if job.state == "completed" and job._result != 1:
            viol += 1
    return viol, dist


def scenario_cancel_fail(rounds):
    viol, dist = 0, Counter()
    for i in range(rounds):
        job = AsyncJob("race")
        job.begin()
        pair = [job.cancel, lambda: job.fail("DEVICE_LOST")]
        if i % 2:
            pair.reverse()
        out = race(pair)
        dist[(tuple(sorted(out)), job.state)] += 1
        if out.count("ok") != 1 or job.state not in (
                "cancelled", "failed"):
            viol += 1
    return viol, dist


def scenario_shutdown_inflight(rounds):
    viol, dist = 0, Counter()
    for _ in range(rounds):
        a = M8Adapter().init(CFG)
        jobs = [a.schedule_async("j%d" % k) for k in range(4)]
        for j in jobs:
            j.begin()
        out = race([a.shutdown] +
                   [(lambda j=j: j.complete(1)) for j in jobs])
        dist[(out[0], a.state, a.live_resources,
              tuple(sorted(j.state for j in jobs)))] += 1
        if out[0] != "ok" or a.state != "shutdown" \
                or a.live_resources != 0:
            viol += 1
        if any(j.state not in ("cancelled", "completed")
               for j in jobs):
            viol += 1
        # a complete that reported success must own the
        # terminal state, and vice versa
        for code, j in zip(out[1:], jobs):
            if (code == "ok") != (j.state == "completed"):
                viol += 1
    return viol, dist


def scenario_generation_pollution(rounds):
    viol, dist = 0, Counter()
    for _ in range(rounds):
        a = M8Adapter().init(CFG)
        errors = []

        def sched():
            for _ in range(200):
                try:
                    a.schedule_async("s")
                except M8AdapterError as e:
                    errors.append(e.code)
                except Exception as e:  # noqa: BLE001
                    errors.append("UNEXPECTED:"
                                  + type(e).__name__)

        threads = [threading.Thread(target=sched)
                   for _ in range(3)]
        for t in threads:
            t.start()
        main_err = None
        try:
            a.shutdown()
            a.init(CFG)
        except Exception as e:  # noqa: BLE001
            main_err = getattr(e, "code", type(e).__name__)
        for t in threads:
            t.join()
        polluted = [j.generation for j in a._jobs
                    if j.generation != a.generation]
        bad = [e for e in errors
               if e not in ("LIFECYCLE", "FLAG_DISABLED")]
        dist[(main_err, len(polluted), len(bad),
              a.state)] += 1
        if polluted or bad or main_err is not None:
            viol += 1
        try:
            a.shutdown()
        except Exception:  # noqa: BLE001
            pass
    return viol, dist


def scenario_double_release(rounds):
    viol, dist = 0, Counter()
    for _ in range(rounds):
        led = ResourceLedger()
        res = led.create("a", "buffer")
        out = race([lambda: led.release(res),
                    lambda: led.release(res)])
        dist[(tuple(sorted(out)),
              tuple(led.release_order))] += 1
        if out.count("ok") != 1 \
                or len(led.release_order) != 1:
            viol += 1
    return viol, dist


def scenario_double_shutdown(rounds):
    viol, dist = 0, Counter()
    for _ in range(rounds):
        a = M8Adapter().init(CFG)
        ledger = a._ledger
        out = race([a.shutdown, a.shutdown])
        order = tuple(ledger.release_order)
        dist[(tuple(sorted(out)), a.state,
              a.live_resources, order)] += 1
        if a.state != "shutdown" or a.live_resources != 0 \
                or len(order) != len(set(order)):
            viol += 1
    return viol, dist


def scenario_device_loss_simulated():
    """SIMULATED semantics only: named DEVICE_LOST terminal,
    generation invalidation, explicit re-init. This is not
    real device-loss evidence."""
    a = M8Adapter().init(CFG)
    job = a.schedule_async("gpu_work")
    job.begin()
    job.fail("DEVICE_LOST")
    checks = {"terminal_state": job.state,
              "failure_code": job.failure_code}
    try:
        job.result()
        checks["result_error"] = None
    except M8AdapterError as e:
        checks["result_error"] = e.code
    a.shutdown()
    checks["live_after_shutdown"] = a.live_resources
    try:
        job.result()
        checks["stale_after_shutdown"] = None
    except M8AdapterError as e:
        checks["stale_after_shutdown"] = e.code
    a.init(CFG)  # explicit re-init, no auto-recreate
    checks["reinit_state"] = a.state
    checks["generation"] = a.generation
    a.shutdown()
    ok = checks["terminal_state"] == "failed" \
        and checks["result_error"] == "ASYNC_FAILED" \
        and checks["live_after_shutdown"] == 0 \
        and checks["stale_after_shutdown"] == "STALE_GENERATION" \
        and checks["reinit_state"] == "initialized"
    return (0 if ok else 1), Counter(
        {tuple(sorted(checks.items())): 1})


SCENARIOS = [
    ("cancel_vs_complete", scenario_cancel_complete, 3000),
    ("cancel_vs_fail", scenario_cancel_fail, 1500),
    ("shutdown_inflight", scenario_shutdown_inflight, 500),
    ("generation_pollution", scenario_generation_pollution, 200),
    ("double_release_ledger", scenario_double_release, 3000),
    ("double_shutdown", scenario_double_shutdown, 1000),
]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--scale", type=float, default=1.0,
                    help="round-count multiplier")
    # BATCH-05: post-fix rerun evidence lands in
    # adapter-c5-backend05/; the original 132-violation
    # record at docs/reports/m8-c5/c5_race_test.json is
    # preserved untouched.
    ap.add_argument("--json-out", default=os.path.join(
        REPO, "docs", "reports", "adapter-c5-backend05",
        "c5_race_test.json"))
    args = ap.parse_args(argv)
    old_interval = sys.getswitchinterval()
    sys.setswitchinterval(1e-7)
    results = {}
    try:
        for name, fn, rounds in SCENARIOS:
            n = max(1, int(rounds * args.scale))
            viol, dist = fn(n)
            results[name] = {
                "rounds": n, "violations": viol,
                "violation_rate": viol / n,
                "distribution": {" | ".join(map(str, k)): v
                                 for k, v in
                                 sorted(dist.items(),
                                        key=lambda kv: -kv[1])}}
            print("%-24s rounds=%-5d violations=%d"
                  % (name, n, viol))
        viol, dist = scenario_device_loss_simulated()
        results["device_loss_SIMULATED"] = {
            "rounds": 1, "violations": viol,
            "distribution": {" | ".join(map(str, k)): v
                             for k, v in dist.items()},
            "note": "simulated semantics only; real device "
                    "loss NOT COVERED"}
        print("%-24s rounds=1     violations=%d (SIMULATED)"
              % ("device_loss_SIMULATED", viol))
    finally:
        sys.setswitchinterval(old_interval)
    total_viol = sum(r["violations"] for r in results.values())
    out = {
        "authority": "GPT 2026-12-16 03:34 CST PASS WITH "
                     "CONDITIONS; C5 OPEN, overall DRAFT",
        "layer": "software only (CPython threading, GIL); "
                 "adapter harness, no native/GPU code",
        "python_version": platform.python_version(),
        "platform": platform.platform(),
        "switch_interval_s": 1e-7,
        "scenarios": results,
        "total_violations": total_viol,
        "verdict": "VIOLATIONS_FOUND" if total_viol
                   else "NO_VIOLATION_OBSERVED",
        "not_covered": [
            "real GPU/RHI device loss and driver recovery",
            "native-code thread races (C++ RHI)",
            "thread-safety proof (GIL; absence of observed "
            "violation is not proof)",
            "platform fallback (C6 candidate)"],
        "c5_status": ("OPEN overall DRAFT; software-thread "
                      "subitem closed by this rerun if zero "
                      "violations, real device loss / native "
                      "races NOT COVERED"),
    }
    os.makedirs(os.path.dirname(os.path.abspath(
        args.json_out)), exist_ok=True)
    with open(args.json_out, "w") as f:
        json.dump(out, f, indent=1)
    print("verdict", out["verdict"], "total violations",
          total_viol, "->", args.json_out)
    return 1 if total_viol else 0


if __name__ == "__main__":
    sys.exit(main())
