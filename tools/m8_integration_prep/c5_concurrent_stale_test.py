#!/usr/bin/env python3
"""M8 C5 software deepening (2026-12-19, self-approval).

Beyond A12 single-thread lifecycle: concurrent schedule/inject/
recover hammering, stale-generation reads after recovery, and
exactly-one terminal state per job under complete/cancel/loss
races. SOFTWARE SIMULATION ONLY; real GPU/driver NOT COVERED,
C5 overall OPEN/BLOCKED HARDWARE UNAVAILABLE. Exit 1 on violation.
"""
import os, sys, threading
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
from adapter import M8Adapter, M8AdapterError  # noqa: E402
CFG = {"lat_deg": 38.9, "lon_deg": 121.6, "enabled": True}
fails = []
def check(name, ok, detail=""):
    print(("PASS " if ok else "FAIL ") + name, detail)
    if not ok: fails.append(name)
def code(fn):
    try: fn(); return None
    except M8AdapterError as e: return e.code

# 1) stale read: completed job of lost generation unreadable after recover
a = M8Adapter().init(dict(CFG)); g0 = a.generation
job = a.schedule_async("stale-probe"); job.begin(); job.complete(42)
check("result_before_loss", job.result() == 42)
a.inject_device_lost(); a.recover_device()
check("stale_result_named", code(job.result) == "STALE_GENERATION")
check("generation_advanced", a.generation == g0 + 1)
job2 = a.schedule_async("fresh"); job2.begin(); job2.complete(7)
check("fresh_result_readable", job2.result() == 7)

# 2) exactly-one terminal: complete vs cancel vs loss race, many rounds
bad = 0
for rnd in range(60):
    ad = M8Adapter().init(dict(CFG))
    j = ad.schedule_async(f"race{rnd}"); j.begin()
    def try_complete():
        try: j.complete(rnd)
        except M8AdapterError: pass
    def try_cancel():
        try: j.cancel()
        except M8AdapterError: pass
    def try_loss():
        try: ad.inject_device_lost()
        except M8AdapterError: pass
    ts = [threading.Thread(target=f)
          for f in (try_complete, try_cancel, try_loss)]
    for t in ts: t.start()
    for t in ts: t.join(timeout=10)
    if any(t.is_alive() for t in ts) or j.state not in (
            "completed", "cancelled", "failed"):
        bad += 1
    # second terminal attempt must be named, never silently flip
    before = j.state
    code(lambda: j.complete(-1)); code(lambda: j.fail("X"))
    if j.state != before: bad += 1
check("exactly_one_terminal_60_rounds", bad == 0, f"bad={bad}")

# 3) concurrent hammer: schedulers + loss/recover cycler, invariants hold
ad = M8Adapter().init(dict(CFG)); g_start = ad.generation
errors, stop = [], threading.Event()
def scheduler(n):
    i = 0
    while not stop.is_set():
        try:
            j = ad.schedule_async(f"s{n}-{i}"); j.begin(); j.complete(i)
        except M8AdapterError as e:
            if e.code not in ("DEVICE_LOST", "STALE_GENERATION",
                              "ASYNC_CANCELLED", "ASYNC_STATE"):
                errors.append(e.code)
        i += 1
def cycler():
    for _ in range(25):
        try: ad.inject_device_lost()
        except M8AdapterError: pass
        try: ad.recover_device()
        except M8AdapterError: pass
    stop.set()
threads = [threading.Thread(target=scheduler, args=(n,))
           for n in range(4)] + [threading.Thread(target=cycler)]
for t in threads: t.start()
for t in threads: t.join(timeout=30)
check("hammer_no_deadlock", not any(t.is_alive() for t in threads))
check("hammer_no_unnamed_errors", not errors, errors[:3])
if ad.state == "device_lost":
    ad.recover_device()
check("hammer_final_initialized", ad.state == "initialized"
      and ad.live_resources > 0, ad.state)
check("hammer_generation_monotonic", ad.generation > g_start,
      f"{g_start}->{ad.generation} losses={ad.device_lost_count}")
check("hammer_loss_count_bounded", 1 <= ad.device_lost_count <= 25)

print("C5_CONCURRENT_STALE", "ALL OK" if not fails else f"FAIL {fails}",
      "software-sim only, real GPU NOT_COVERED, C5 OPEN")
sys.exit(1 if fails else 0)
