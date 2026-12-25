#!/usr/bin/env python3
"""C6 optional-capability degradation matrix + complete
embed call chain (BACKEND-08 tasks 2 and 4).

GPT 2026-12-16 05:31 PASS WITH CONDITIONS: C6 CANDIDATE;
complete the JSON exception paths, optional-capability
degradation, fallback-declaration consistency, complete
embed call, and C1-C5 regression, then APPLY for VERIFIED
(not self-declared). Each scenario runs in a child process
whose import system blocks named optional modules
(subprocess / shutil / hashlib / threading / json /
platform): every single absence, every pair, all six at
once, plus a supplement-platform whose calls raise. Per
scenario the child records capability discovery, fallback
selection, the COMPLETE call chain
init(flag-off)->update/render/schedule->shutdown, then
init(use_lut on)->update->render->schedule->complete,
init(use_lut off)->render, device-lost->recover->render,
shutdown (+ second shutdown named), and probe main()
evidence text (parent parses it with real json). Every
absence must be observable and degrade named
(NOT_COVERED / named fallback): 0 fabricated values, 0
import-time crashes, 0 violations required. This is a
local simulation; the real embed runtime stays NOT
COVERED. Children run serially (memory-tight host).
"""
import argparse
import itertools
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
OPTIONAL = ("subprocess", "shutil", "hashlib", "threading",
            "json", "platform")

CHILD = r'''
import sys
blocked = set(sys.argv[1].split(",")) if sys.argv[1] else set()
fake_platform = len(sys.argv) > 2 and sys.argv[2] == "fake_platform"
evidence_path = sys.argv[4]

class Blocker:
    def find_spec(self, name, path=None, target=None):
        if name.split(".")[0] in blocked:
            raise ImportError("blocked for embed sim: " + name)
        return None
sys.meta_path.insert(0, Blocker())
for m in list(blocked):
    sys.modules.pop(m, None)
if fake_platform:
    import types
    fp = types.ModuleType("platform")
    def boom(*a, **k):
        raise ImportError("supplement platform needs subprocess")
    fp.system = fp.release = fp.platform = boom
    fp.machine = fp.python_version = boom
    sys.modules["platform"] = fp

sys.path.insert(0, sys.argv[3])
import mini_json
out = {"blocked": sorted(blocked),
       "fake_platform": fake_platform, "steps": []}
def step(name, value):
    out["steps"].append(name)
    return value
from datetime import datetime, timezone
UTC = datetime(2026, 6, 21, 4, tzinfo=timezone.utc)

# --- capability discovery + fallback selection ---
import c6_platform_probe as probe
vk = probe.vulkan_devices()
out["discovery"] = {
    "json_available": probe.json is not None,
    "platform_available": probe.platform is not None,
    "subprocess_available": probe.subprocess is not None,
    "shutil_available": probe.shutil is not None,
    "hashlib_available": probe.hashlib is not None,
    "vulkan_status": vk.get("status", "PROBED"),
    "vulkan_devices": vk["devices"],
    "float_digest": probe.float_digest(),
    "decision": probe.decide(vk),
}
try:
    out["discovery"]["platform_system"] = \
        probe.platform.system()
except Exception as e:
    out["discovery"]["platform_system"] = \
        "NOT_COVERED (%s)" % type(e).__name__

import adapter as ad
out["adapter_threading_available"] = ad.THREADING_AVAILABLE
out["adapter_hashlib_available"] = ad.hashlib is not None

def err_code(fn):
    try:
        fn()
        return None
    except ad.M8AdapterError as e:
        return e.code

# --- complete chain 1: flag-off ---
a = ad.M8Adapter().init({"lat_deg": 38.9, "lon_deg": 121.6,
                         "enabled": False,
                         "use_lut": True})
step("flagoff_init", None)
out["flag_off"] = {
    "update": a.update(UTC, 0.0),
    "render": a.render_pass_draft((0, 10, 0), (0, 0.5, 1)),
    "schedule_error": err_code(
        lambda: a.schedule_async("flagoff_job")),
    "live_resources": a.live_resources,
    "describe": a.describe(),
}
step("flagoff_update_render_schedule", None)
a.shutdown(); step("flagoff_shutdown", None)
out["flag_off"]["second_shutdown_error"] = err_code(
    a.shutdown)

# --- complete chain 2: enabled, use_lut ON ---
b = ad.M8Adapter().init({"lat_deg": 38.9, "lon_deg": 121.6,
                         "enabled": True, "use_lut": True,
                         "lut_clamp": True})
step("luton_init", None)
b.update(UTC, 0.0); step("luton_update", None)
r = b.render_pass_draft((0, 10, 0), (0, 0.5, 1))
step("luton_render", None)
job = b.schedule_async("embed_job"); job.begin()
job.complete({"ok": True})
step("luton_schedule_complete", None)
d = b.describe()
out["lut_on"] = {
    "sky_source": r["sky_source"], "lut_used": r["lut_used"],
    "lut_identity_status": r["lut_identity_status"],
    "lut_fallback": r["lut_fallback"],
    "lut_build_error": d["lut_identity"]["build_error"],
    "identity_verified":
        d["lut_identity"]["identity_verified"],
    "job_state": job.state, "job_result": job.result(),
    "live_resources": b.live_resources,
    "contract": d["contract"],
    "threading_available": d["threading_available"],
}
# device-lost -> recover -> render, then shutdown
job2 = b.schedule_async("lost_job"); job2.begin()
rep = b.inject_device_lost("embed_matrix")
out["device_lost"] = {
    "job_state": job2.state,
    "job_failure_code": job2.failure_code,
    "unrecovered_render_error": err_code(
        lambda: b.render_pass_draft((0, 10, 0),
                                    (0, 0.5, 1))),
    "idempotent_repeat": rep["idempotent_repeat"],
}
step("device_lost_inject", None)
b.recover_device(); b.update(UTC, 1.0)
r2 = b.render_pass_draft((0, 10, 0), (0, 0.5, 1))
out["device_lost"]["post_recover_sky_source"] = \
    r2["sky_source"]
step("device_lost_recover_render", None)
b.shutdown(); step("luton_shutdown", None)
out["lut_on"]["second_shutdown_error"] = err_code(b.shutdown)
out["lut_on"]["live_after_shutdown"] = b.live_resources

# --- complete chain 3: enabled, use_lut OFF ---
c = ad.M8Adapter().init({"lat_deg": 38.9, "lon_deg": 121.6,
                         "enabled": True, "use_lut": False})
step("lutoff_init", None)
c.update(UTC, 0.0)
r3 = c.render_pass_draft((0, 10, 0), (0, 0.5, 1))
job3 = c.schedule_async("ref_job"); job3.begin()
job3.cancel()
out["lut_off"] = {
    "sky_source": r3["sky_source"], "lut_used": r3["lut_used"],
    "lut_identity": c.describe()["lut_identity"],
    "job_state": job3.state,
    "live_resources": c.live_resources,
}
step("lutoff_render_schedule_cancel", None)
c.shutdown(); step("lutoff_shutdown", None)
out["lut_off"]["live_after_shutdown"] = c.live_resources

out["c5_race_semantics"] = (
    "COVERED_SOFTWARE" if ad.THREADING_AVAILABLE else
    "NOT_COVERED (threading absent, single-thread dummy "
    "locks)")
# probe main() end-to-end under this module subset
probe.main(["--json-out", evidence_path])
with open(evidence_path) as f:
    out["probe_main_evidence_text"] = f.read()
step("probe_main_evidence", None)
print("EMBED_MATRIX_JSON " + mini_json.dumps(out))
'''


def scenarios():
    yield "baseline_full_runtime", [], False
    for m in OPTIONAL:
        yield f"no_{m}", [m], False
    for pair in itertools.combinations(OPTIONAL, 2):
        yield "no_" + "_".join(pair), list(pair), False
    yield "no_all_six_embed_subset", list(OPTIONAL), False
    yield "platform_needs_subprocess", \
        ["subprocess", "shutil"], True
    yield "fake_platform_only", [], True


def run_child(blocked, fake, evidence_path):
    env = dict(os.environ, PYTHONDONTWRITEBYTECODE="1")
    p = subprocess.run(
        [sys.executable, "-c", CHILD, ",".join(blocked),
         "fake_platform" if fake else "-", HERE,
         evidence_path],
        capture_output=True, text=True, timeout=300, env=env)
    for line in p.stdout.splitlines():
        if line.startswith("EMBED_MATRIX_JSON "):
            return p.returncode, json.loads(line[18:]), \
                p.stderr
    return p.returncode, None, (p.stdout + p.stderr)[-2000:]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--json-out", default=os.path.join(
        REPO, "docs", "reports", "backend08",
        "c6_capability_matrix_test.json"))
    args = ap.parse_args(argv)
    out_dir = os.path.dirname(os.path.abspath(args.json_out))
    os.makedirs(out_dir, exist_ok=True)
    tmp_evidence = os.path.join(out_dir,
                                ".probe_evidence_tmp.json")
    violations, results = [], {}
    for name, blocked, fake in scenarios():
        rc, out, err = run_child(blocked, fake, tmp_evidence)
        if os.path.exists(tmp_evidence):
            os.unlink(tmp_evidence)
        results[name] = {"blocked": blocked,
                         "fake_platform": fake, "exit": rc,
                         "result": out,
                         "stderr_tail": err[-500:] if err
                         else ""}

        def chk(cond, msg, _n=name):
            if not cond:
                violations.append(f"{_n}: {msg}")

        chk(rc == 0 and out is not None,
            f"child exit={rc} err={err[-300:]}")
        if out is None:
            print(name, "CHILD FAILED", rc)
            continue
        disc = out["discovery"]
        # discovery must observe exactly the blocked set
        # (a blocked module may also knock out a dependent,
        # e.g. shutil needs subprocess: that knock-out must
        # itself be observable, never silently present)
        for m in OPTIONAL:
            avail = disc.get(f"{m}_available")
            if avail is None and m == "threading":
                avail = out["adapter_threading_available"]
            if m in blocked:
                chk(avail is False,
                    f"{m} blocked but reported available")
        if "subprocess" in blocked or "shutil" in blocked:
            chk(disc["vulkan_status"] == "NOT_COVERED"
                and disc["vulkan_devices"] == [],
                f"vulkan must be named NOT_COVERED {disc}")
            chk(disc["decision"]["path"]
                == "probe_not_covered_named_fallback",
                f"decision {disc['decision']}")
        if "hashlib" in blocked:
            chk(disc["float_digest"].startswith(
                "NOT_COVERED"),
                f"float digest fabricated {disc}")
        if "platform" in blocked or fake:
            chk(str(disc["platform_system"]).startswith(
                "NOT_COVERED"),
                f"platform must degrade named {disc}")
        # LUT identity: verified only when hashlib+json
        # both present; otherwise named reference fallback
        lut = out["lut_on"]
        if "hashlib" in blocked or "json" in blocked:
            chk(lut["sky_source"]
                == "reference_sky_radiance_approx"
                and lut["identity_verified"] is False
                and lut["lut_identity_status"]
                == "LUT_IDENTITY_MISMATCH_FALLBACK_REFERENCE"
                and lut["lut_fallback"]
                == "existing_sky_water_path",
                f"LUT fallback must be named {lut}")
        else:
            chk(lut["sky_source"] == "lut_br_1_0_0"
                and lut["identity_verified"] is True
                and lut["lut_fallback"] is None,
                f"LUT must bind verified {lut}")
        if "threading" in blocked:
            chk(out["adapter_threading_available"] is False
                and lut["threading_available"] is False
                and out["c5_race_semantics"].startswith(
                    "NOT_COVERED"),
                "threading absence must be observable")
        # complete chain invariants in every scenario
        fo = out["flag_off"]
        chk(fo["update"] == {"fallback":
                             "existing_sky_water_path"}
            and fo["render"] == fo["update"]
            and fo["live_resources"] == 0
            and fo["schedule_error"] == "FLAG_DISABLED"
            and fo["second_shutdown_error"] == "LIFECYCLE",
            f"flag-off chain {fo}")
        chk(lut["job_state"] == "completed"
            and lut["job_result"] == {"ok": True}
            and lut["second_shutdown_error"] == "LIFECYCLE"
            and lut["live_after_shutdown"] == 0,
            f"lut-on chain {lut}")
        dl = out["device_lost"]
        chk(dl["job_state"] == "failed"
            and dl["job_failure_code"] == "DEVICE_LOST"
            and dl["unrecovered_render_error"]
            == "DEVICE_LOST"
            and dl["post_recover_sky_source"]
            == lut["sky_source"],
            f"device-lost chain {dl}")
        lo = out["lut_off"]
        chk(lo["sky_source"]
            == "reference_sky_radiance_approx"
            and lo["lut_used"] is False
            and lo["lut_identity"] is None
            and lo["job_state"] == "cancelled"
            and lo["live_after_shutdown"] == 0,
            f"lut-off chain {lo}")
        chk(out["steps"] == [
            "flagoff_init", "flagoff_update_render_schedule",
            "flagoff_shutdown", "luton_init", "luton_update",
            "luton_render", "luton_schedule_complete",
            "device_lost_inject",
            "device_lost_recover_render", "luton_shutdown",
            "lutoff_init", "lutoff_render_schedule_cancel",
            "lutoff_shutdown", "probe_main_evidence"],
            f"complete chain steps {out['steps']}")
        chk("OVERALL_CANDIDATE" in lut["contract"]
            and "EMBED_NOT_COVERED" in lut["contract"]
            and "VERIFIED" not in lut["contract"],
            f"contract {lut['contract']}")
        # probe evidence parses with real json in parent,
        # incl. json-absent (mini_json serializer path)
        try:
            pev = json.loads(out["probe_main_evidence_text"])
            chk(pev["probe_coverage"]["json_available"]
                is ("json" not in blocked),
                "probe evidence json flag")
            chk(pev["probe_coverage"]["platform_available"]
                is ("platform" not in blocked),
                "probe evidence platform flag")
            if "json" in blocked:
                chk(pev["serialization"].startswith(
                    "NOT_COVERED"),
                    f"serialization named {pev}")
            if "platform" in blocked or fake:
                chk(str(pev["probed_platform"]["system"])
                    .startswith("NOT_COVERED"),
                    "probe platform field named")
        except Exception as e:  # noqa: BLE001
            chk(False, f"probe evidence invalid JSON: {e}")
        print(name, "exit", rc, "decision",
              disc["decision"]["path"], "sky",
              lut["sky_source"], "steps", len(out["steps"]))
    result = {
        "authority": "GPT 2026-12-16 05:31 PASS WITH "
                     "CONDITIONS; BACKEND-08 tasks 2+4; C6 "
                     "CANDIDATE (VERIFIED applied for only)",
        "scope": "LOCAL SIMULATION of embed module subset "
                 "via import blocking (singles + all pairs "
                 "+ all six + fake platform); real embed "
                 "runtime NOT COVERED",
        "optional_modules": list(OPTIONAL),
        "knockout_note": "blocking threading also knocks "
                         "out subprocess (stdlib subprocess "
                         "imports threading); the knock-out "
                         "is itself observable in discovery "
                         "(subprocess_available=false, "
                         "vulkan NOT_COVERED), never hidden",
        "scenario_count": len(results),
        "scenarios": results,
        "violations": violations,
        "not_covered": [
            "real portable embed runtime behaviour",
            "embed C5 race semantics when threading absent",
            "LUT identity verification when hashlib or "
            "json absent (named fallback, not verified)",
            "Vulkan/tooling probe when subprocess or "
            "shutil absent",
            "platform fields when platform absent/raising",
            "C6 VERIFIED (application only, GPT decides)"],
    }
    with open(args.json_out, "w") as f:
        json.dump(result, f, indent=1, default=str)
        f.write("\n")
    print(f"scenarios {len(results)} "
          f"violations={violations}")
    print("evidence ->", args.json_out)
    return 1 if violations else 0


if __name__ == "__main__":
    sys.exit(main())
