#!/usr/bin/env python3
"""C6 portable-embed semantics simulation (BACKEND-07 P1).

GPT 2026-12-16 05:06 PASS WITH CONDITIONS: C6 local fix
accepted, overall CANDIDATE, complete embed rerun incl.
the JSON dependency. BACKEND-07 fix: neither this child
nor c6_platform_probe requires stdlib json -- evidence is
serialized with the bundled mini_json serializer and the
full-runtime parent parses it back with real json, proving
validity. The frozen LUT build chain imports json
unguarded (hashed files, must not edit): without json the
LUT build fails and the adapter falls back named, exactly
like the hashlib case. The real
embed runtime is not available here, so this script simulates
its module subset locally: each scenario runs in a child
process whose import system blocks named modules
(subprocess/shutil/hashlib/threading, plus a platform module
whose calls raise like the supplement platform.py needing the
missing subprocess). Per scenario it records, item by item:
capability discovery, fallback selection, actual call,
failure return, and observability. A missing module must
degrade to a named NOT_COVERED / named fallback -- never a
fabricated value, never an import-time crash. This is a
simulation; the real embed leg stays NOT COVERED until the
VM bundle (docs/reports/c5-device-c6-backend06/VM_BUNDLE.md)
runs on the actual embed runtime. Exit 1 on any violation.
Children run serially (memory-tight host).
"""
import argparse
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))

CHILD = r'''
import sys
blocked = set(sys.argv[1].split(",")) if sys.argv[1] else set()
fake_platform = len(sys.argv) > 2 and sys.argv[2] == "fake_platform"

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
out = {"blocked": sorted(blocked), "fake_platform": fake_platform,
       "child_json_module": ("present" if "json" in sys.modules
                             else "absent")}
from datetime import datetime, timezone
UTC = datetime(2026, 6, 21, 4, tzinfo=timezone.utc)

# --- capability discovery + fallback selection (probe) ---
import c6_platform_probe as probe
vk = probe.vulkan_devices()
out["discovery"] = {
    "json_available": probe.json is not None,
    "subprocess_available": probe.subprocess is not None,
    "shutil_available": probe.shutil is not None,
    "hashlib_available": probe.hashlib is not None,
    "vulkan_status": vk.get("status", "PROBED"),
    "vulkan_devices": vk["devices"],
    "float_digest": probe.float_digest(),
    "decision": probe.decide(vk),
}
try:
    out["discovery"]["platform_system"] = probe.platform.system()
except Exception as e:
    out["discovery"]["platform_system"] = \
        "NOT_COVERED (%s)" % type(e).__name__

# --- actual call: adapter flag-off fallback + enabled render ---
import adapter as ad
out["adapter_threading_available"] = ad.THREADING_AVAILABLE
out["adapter_hashlib_available"] = ad.hashlib is not None
a = ad.M8Adapter().init({"lat_deg": 38.9, "lon_deg": 121.6,
                         "enabled": False})
out["flag_off_call"] = a.update(UTC, 0.0)
out["flag_off_live"] = a.live_resources
a.shutdown()

b = ad.M8Adapter().init({"lat_deg": 38.9, "lon_deg": 121.6,
                         "enabled": True, "use_lut": True,
                         "lut_clamp": True})
b.update(UTC, 0.0)
r = b.render_pass_draft((0, 10, 0), (0, 0.5, 1))
d = b.describe()
out["enabled_call"] = {
    "lut_build_error": d["lut_identity"]["build_error"],
    "sky_source": r["sky_source"],
    "lut_identity_status": r["lut_identity_status"],
    "lut_fallback": r["lut_fallback"],
    "live_resources": b.live_resources,
}
# --- failure return: device-lost named, recover, render ---
job = b.schedule_async("embed_job"); job.begin()
rep = b.inject_device_lost("embed_sim")
try:
    b.render_pass_draft((0, 10, 0), (0, 0.5, 1))
    render_err = None
except ad.M8AdapterError as e:
    render_err = e.code
b.recover_device(); b.update(UTC, 1.0)
r2 = b.render_pass_draft((0, 10, 0), (0, 0.5, 1))
out["failure_return"] = {
    "job_state": job.state, "job_failure_code": job.failure_code,
    "unrecovered_render_error": render_err,
    "post_recover_sky_source": r2["sky_source"],
    "idempotent_repeat": rep["idempotent_repeat"],
}
# --- observability ---
out["observability"] = {
    "contract": d["contract"],
    "threading_available": d["threading_available"],
    "lut_identity": d["lut_identity"],
    "device_lost_count": b.describe()["device_lost_count"],
    "c5_race_semantics": ("COVERED_SOFTWARE"
                          if ad.THREADING_AVAILABLE else
                          "NOT_COVERED (threading absent, "
                          "single-thread dummy locks)"),
}
b.shutdown()
# probe main() end-to-end under this module subset: evidence
# file must be valid JSON even without stdlib json. Raw text
# is returned for the parent to parse with real json.
import os, tempfile
fd, tmp = tempfile.mkstemp(suffix=".json"); os.close(fd)
probe.main(["--json-out", tmp])
with open(tmp) as f:
    out["probe_main_evidence_text"] = f.read()
os.unlink(tmp)
print("EMBED_SIM_JSON " + mini_json.dumps(out))
'''

SCENARIOS = [
    ("baseline_full_runtime", [], False),
    ("no_subprocess_shutil", ["subprocess", "shutil"], False),
    ("no_hashlib", ["hashlib"], False),
    ("no_threading", ["threading"], False),
    ("embed_subset_all", ["subprocess", "shutil", "hashlib",
                          "threading"], False),
    ("platform_needs_subprocess", ["subprocess", "shutil"],
     True),
    ("no_json", ["json"], False),
    ("no_json_embed_subset_all",
     ["json", "subprocess", "shutil", "hashlib",
      "threading"], False),
]


def run_child(blocked, fake_platform):
    env = dict(os.environ, PYTHONDONTWRITEBYTECODE="1")
    p = subprocess.run(
        [sys.executable, "-c", CHILD, ",".join(blocked),
         "fake_platform" if fake_platform else "-", HERE],
        capture_output=True, text=True, timeout=120, env=env)
    for line in p.stdout.splitlines():
        if line.startswith("EMBED_SIM_JSON "):
            return p.returncode, json.loads(line[15:]), p.stderr
    return p.returncode, None, (p.stdout + p.stderr)[-2000:]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--json-out", default=os.path.join(
        REPO, "docs", "reports", "backend07",
        "c6_embed_sim_test.json"))
    args = ap.parse_args(argv)
    violations, results = [], {}
    for name, blocked, fake in SCENARIOS:
        rc, out, err = run_child(blocked, fake)
        results[name] = {"exit": rc, "result": out,
                         "stderr_tail": err[-500:] if err else ""}
        def chk(cond, msg):
            if not cond:
                violations.append(f"{name}: {msg}")
        chk(rc == 0 and out is not None,
            f"child exit={rc} err={err[-300:]}")
        if out is None:
            continue
        disc = out["discovery"]
        if "subprocess" in blocked:
            chk(disc["vulkan_status"] == "NOT_COVERED"
                and disc["vulkan_devices"] == [],
                f"vulkan must be named NOT_COVERED, got {disc}")
            chk(disc["decision"]["path"]
                == "probe_not_covered_named_fallback",
                f"decision {disc['decision']}")
        # probe main() evidence must parse with real json in
        # every scenario, incl. json-absent (mini_json path)
        try:
            pev = json.loads(out["probe_main_evidence_text"])
            chk(pev["probe_coverage"]["json_available"]
                is ("json" not in blocked),
                f"probe evidence json flag {pev}")
            if "json" in blocked:
                chk(pev["serialization"].startswith(
                    "NOT_COVERED"),
                    f"serialization must name degradation: "
                    f"{pev['serialization']}")
        except Exception as e:
            chk(False, f"probe evidence not valid JSON: {e}")
        if "json" in blocked:
            chk(disc["json_available"] is False
                and out["child_json_module"] == "absent",
                f"json absence must be observable: {disc}")
            chk(out["enabled_call"]["sky_source"]
                == "reference_sky_radiance_approx"
                and out["enabled_call"]["lut_identity_status"]
                == "LUT_IDENTITY_MISMATCH_FALLBACK_REFERENCE"
                and "json" in str(
                    out["enabled_call"]["lut_build_error"]),
                f"frozen LUT chain needs json: named "
                f"fallback expected: {out['enabled_call']}")
        if "hashlib" in blocked:
            chk(disc["float_digest"].startswith("NOT_COVERED"),
                f"float digest fabricated: {disc['float_digest']}")
            chk(out["enabled_call"]["sky_source"]
                == "reference_sky_radiance_approx"
                and out["enabled_call"]["lut_identity_status"]
                == "LUT_IDENTITY_MISMATCH_FALLBACK_REFERENCE",
                f"LUT identity must fall back named: "
                f"{out['enabled_call']}")
        elif "json" not in blocked:
            chk(out["enabled_call"]["sky_source"]
                == "lut_br_1_0_0", f"{out['enabled_call']}")
        if "threading" in blocked:
            chk(out["adapter_threading_available"] is False
                and out["observability"]["c5_race_semantics"]
                .startswith("NOT_COVERED"),
                "threading absence must be observable "
                "NOT_COVERED")
        if fake:
            chk(str(disc["platform_system"])
                .startswith("NOT_COVERED"),
                f"platform must degrade named: {disc}")
        chk(out["flag_off_call"]
            == {"fallback": "existing_sky_water_path"}
            and out["flag_off_live"] == 0,
            f"flag-off fallback {out['flag_off_call']}")
        fr = out["failure_return"]
        chk(fr["job_state"] == "failed"
            and fr["job_failure_code"] == "DEVICE_LOST"
            and fr["unrecovered_render_error"] == "DEVICE_LOST",
            f"failure return {fr}")
        chk("OVERALL_CANDIDATE" in out["observability"]["contract"]
            and "EMBED_NOT_COVERED"
            in out["observability"]["contract"],
            f"contract {out['observability']['contract']}")
        print(name, "exit", rc,
              "vulkan", disc["vulkan_status"],
              "decision", disc["decision"]["path"],
              "sky", out["enabled_call"]["sky_source"],
              "threading", out["adapter_threading_available"])
    result = {
        "authority": "GPT 2026-12-16 05:06 PASS WITH "
                     "CONDITIONS; BACKEND-07 P1 complete "
                     "embed rerun incl. JSON dependency",
        "scope": "LOCAL SIMULATION of embed module subset via "
                 "import blocking; real embed runtime "
                 "NOT COVERED until VM bundle runs there",
        "scenarios": results,
        "violations": violations,
        "not_covered": [
            "real portable embed runtime behaviour",
            "embed C5 race semantics when threading absent",
            "LUT identity verification when hashlib absent "
            "(named fallback, not verified)",
            "Vulkan/tooling probe when subprocess absent",
            "frozen LUT build when json absent (named "
            "fallback; hashed build chain unedited)",
            "stdlib json parsing in embed (serializer-only "
            "mini_json; no parser claimed)"],
    }
    out_path = args.json_out
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    with open(out_path, "w") as f:
        json.dump(result, f, indent=1, default=str)
    print("violations:", violations)
    print("evidence ->", out_path)
    return 1 if violations else 0


if __name__ == "__main__":
    sys.exit(main())
