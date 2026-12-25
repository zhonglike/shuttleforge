#!/usr/bin/env python3
"""A12 C5 software recovery state-machine补强 (2026-12-18).
Exhaustive lifecycle transitions around device_lost/recover:
illegal transitions named LIFECYCLE, legal paths preserve
generation monotonicity, no double release, stale reads named.
SOFTWARE SIMULATION ONLY; real GPU/driver NOT COVERED, C5 OPEN.
Exit 1 on violation."""
import os, sys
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
def fresh(): return M8Adapter().init(dict(CFG))

a = fresh(); g0 = a.generation
check("recover_without_loss_named", code(a.recover_device) == "LIFECYCLE")
check("pause_resume", a.pause().state == "paused" and a.resume().state == "initialized")
a.pause(); rep = a.inject_device_lost("a12")
check("inject_from_paused", a.state == "device_lost" and rep["lost_generation"] == g0)
check("repeat_inject_idempotent", a.inject_device_lost().get("idempotent_repeat") is True
      and a.device_lost_count == 1)
check("schedule_in_loss_named", code(lambda: a.schedule_async("x")) == "DEVICE_LOST")
check("pause_in_loss_named", code(a.pause) == "LIFECYCLE")
r = a.recover_device()
check("recover_new_generation", r["recovered"] and a.generation == g0 + 1
      and a.state == "initialized" and a.live_resources > 0, r)
check("double_recover_named", code(a.recover_device) == "LIFECYCLE")
# second loss/recover cycle: generation strictly monotonic
a.inject_device_lost(); a.recover_device()
check("second_cycle_generation", a.generation == g0 + 2)
# stop from device_lost, then re-init
a.inject_device_lost(); a.stop()
check("stop_from_loss", a.state == "stopped" and a.live_resources == 0)
a.init(dict(CFG)); check("reinit_after_stop", a.state == "initialized")
# shutdown from device_lost; double shutdown named; configure after shutdown
a.inject_device_lost(); a.shutdown()
check("shutdown_from_loss", a.state == "shutdown" and a.live_resources == 0)
check("double_shutdown_named", code(a.shutdown) == "LIFECYCLE")
check("inject_after_shutdown_named", code(a.inject_device_lost) == "LIFECYCLE")
a.init(dict(CFG)); check("reinit_after_shutdown", a.state == "initialized")
# abort from device_lost
a.inject_device_lost(); a.abort()
check("abort_from_loss", a.state == "aborted" and a.live_resources == 0)
print("A12_C5_RECOVERY", "ALL OK" if not fails else f"FAIL {fails}",
      "software-sim only, real GPU NOT_COVERED, C5 OPEN")
sys.exit(1 if fails else 0)
