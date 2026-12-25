#!/usr/bin/env python3
"""C6 REAL embed runtime closed-loop test (BACKEND-09,
WF-C6-REAL-EMBED-RUNTIME-001).

GPT 2026-12-16 05:59: C6 software verification PASS,
overall VERIFIED deferred; P0 is a real embed runtime
loop -- ordinary Python import must not impersonate it.
This test compiles the native C host (c6_embed_host.c,
gcc + python3-config --embed, binary in /tmp, never
committed) and drives c6_embed_entry.handle() ONLY
through that host: libpython embedded in a native
process, isolated PyConfig, JSON strings in/out.

Scenarios (serial; memory-tight host):
 a flag-off complete chain + probe decide + 2nd shutdown
   LIFECYCLE (finalize mode, single cycle)
 b use_lut init/update/render/schedule, device_lost,
   recover, render (finalize mode)
 c malformed/truncated/wrong-type JSON named rejection
 d raise_named/raise_unexpected propagate to C host,
   captured named, host alive for next request
 e entry module missing / handle symbol missing /
   import-time raise: named, host survives, next cycle
   good module recovers (subinterpreter mode, 4 cycles,
   one process)
 f dependency-missing degradation: block json /
   threading / hashlib / all three -- named, never
   disguised (mini parser+serializer declared,
   THREADING_AVAILABLE=False visible, LUT named
   fallback on identity failure)
 g same-process 3-cycle reload, fresh state each cycle
   (subinterpreter mode, real entry) + finalize-mode
   3-cycle reload with a pure-Python fixture entry
 platform limitation probe: finalize-mode re-init with
   the real entry (imports _datetime/_hashlib) crashes
   CPython 3.12.3 -- recorded honestly, not hidden and
   not counted as a code violation; multi-cycle real
   entry therefore runs subinterpreter mode. If a
   future libpython fixes re-init, the probe records
   limitation_not_reproduced instead.
 h environment: host binary, libpython, compiler,
   Python version, exit codes (top-level evidence).

First-run failures are retained: pass
--first-run-evidence <earlier evidence json> to embed
that run's violations/summary under "first_run".
Exit 1 on any violation. Windows real embed and real
GPU remain NOT COVERED; VERIFIED is not self-declared.
"""
import argparse
import json
import os
import platform
import subprocess
import sys
import tempfile
from datetime import datetime, timezone

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
UTC = "2026-06-21T04:00:00Z"
violations = []
scenarios = {}


def check(cond, label, detail=""):
    if not cond:
        violations.append("%s: %s" % (label, detail))
    return bool(cond)


def req(op, **kw):
    d = {"op": op}
    d.update(kw)
    return json.dumps(d)


INIT_FLAG_OFF = req("init", config={
    "lat_deg": 38.9, "lon_deg": 121.6, "enabled": False,
    "use_lut": True})
INIT_LUT = req("init", config={
    "lat_deg": 38.9, "lon_deg": 121.6, "enabled": True,
    "use_lut": True, "lut_clamp": True})
UPDATE0 = req("update", utc=UTC, sim_time_s=0.0)
UPDATE1 = req("update", utc=UTC, sim_time_s=1.0)
RENDER = req("render", camera_pos=[0, 10, 0],
             view_dir=[0, 0.5, 1])


class Host:
    def __init__(self, workdir):
        self.workdir = workdir
        self.binary = os.path.join(workdir, "c6_embed_host")
        self.counter = 0
        self.compile_info = self._compile()

    def _compile(self):
        def cfg(*args):
            return subprocess.run(
                ["python3-config", "--embed"] + list(args),
                capture_output=True, text=True,
                timeout=30).stdout.split()
        cflags, ldflags = cfg("--cflags"), cfg("--ldflags")
        cmd = (["gcc", "-O1", "-Wall", "-Wextra", "-o",
                self.binary,
                os.path.join(HERE, "c6_embed_host.c")]
               + cflags + ldflags)
        p = subprocess.run(cmd, capture_output=True,
                           text=True, timeout=180)
        gcc_v = subprocess.run(["gcc", "--version"],
                               capture_output=True, text=True,
                               timeout=30).stdout.splitlines()[0]
        ldd = subprocess.run(["ldd", self.binary],
                             capture_output=True, text=True,
                             timeout=30).stdout
        libpython = [ln.strip() for ln in ldd.splitlines()
                     if "libpython" in ln]
        info = {"compile_command": " ".join(cmd),
                "compile_exit_code": p.returncode,
                "compile_stderr_tail": p.stderr[-2000:],
                "compiler": gcc_v,
                "python3_config_embed_cflags": " ".join(cflags),
                "python3_config_embed_ldflags":
                    " ".join(ldflags),
                "ldd_libpython": libpython,
                "host_binary": self.binary}
        check(p.returncode == 0, "compile_host", p.stderr[-500:])
        check(bool(libpython), "host_links_libpython", ldd)
        return info

    def run(self, name, cycles, mode="finalize"):
        """cycles: list of dicts module_dir/entry/block/
        requests(list of raw strings). Returns record."""
        self.counter += 1
        tag = "%02d_%s" % (self.counter, name)
        plan_lines = []
        for i, c in enumerate(cycles):
            req_path = os.path.join(
                self.workdir, "%s_cycle%d.jsonl" % (tag, i))
            with open(req_path, "w") as f:
                for line in c["requests"]:
                    f.write(line + "\n")
            plan_lines.append(
                "cycle module_dir=%s entry=%s block=%s "
                "requests=%s" % (
                    c["module_dir"], c["entry"],
                    ",".join(c.get("block") or []) or "-",
                    req_path))
        plan_path = os.path.join(self.workdir, tag + ".plan")
        with open(plan_path, "w") as f:
            f.write("\n".join(plan_lines) + "\n")
        env = dict(os.environ, PYTHONDONTWRITEBYTECODE="1")
        p = subprocess.run(
            [self.binary, "--plan", plan_path,
             "--python-home", sys.base_prefix,
             "--cycle-mode", mode],
            capture_output=True, text=True, timeout=180,
            env=env)
        events, parse_errors = [], []
        for line in p.stdout.splitlines():
            try:
                events.append(json.loads(line))
            except ValueError as exc:
                parse_errors.append(
                    "%s: %s" % (exc, line[:200]))
        record = {"cycle_mode": mode,
                  "host_exit_code": p.returncode,
                  "events": events,
                  "stdout_parse_errors": parse_errors,
                  "stderr_tail": p.stderr[-3000:]}
        scenarios[name] = record
        return record


def responses(record, cycle=0):
    out = []
    for e in record["events"]:
        if e["event"] == "response" and e["cycle"] == cycle:
            out.append((e, json.loads(e["response_raw"])))
    return out


def events_of(record, kind, cycle=None):
    return [e for e in record["events"]
            if e["event"] == kind
            and (cycle is None or e.get("cycle") == cycle)]


def common_checks(name, record, expect_exit=0):
    check(record["host_exit_code"] == expect_exit,
          name + "_host_exit",
          (record["host_exit_code"],
           record["stderr_tail"][-300:]))
    check(not record["stdout_parse_errors"],
          name + "_stdout_jsonl", record["stdout_parse_errors"])
    check(not events_of(record, "host_fatal"),
          name + "_no_host_fatal",
          events_of(record, "host_fatal"))
    check(not events_of(record, "handle_bad_return"),
          name + "_no_bad_return",
          events_of(record, "handle_bad_return"))
    for e in events_of(record, "response"):
        check(e["response_parseable"] is True,
              name + "_response_parseable_c_validator",
              e["response_raw"][:200])


def result_of(pair):
    return pair[1].get("result") or {}


def error_code(pair):
    return (pair[1].get("error") or {}).get("code")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--json-out", default=os.path.join(
        REPO, "docs", "reports", "backend09",
        "c6_real_embed_test.json"))
    ap.add_argument("--first-run-evidence", default=None,
                    help="earlier evidence json to embed "
                         "under first_run (retained, not "
                         "hidden)")
    args = ap.parse_args(argv)
    started = datetime.now(timezone.utc).isoformat()
    workdir = tempfile.mkdtemp(prefix="c6_real_embed_")
    fx = os.path.join(workdir, "fixtures")
    os.makedirs(fx)
    with open(os.path.join(fx, "fixture_no_handle.py"),
              "w") as f:
        f.write('"""Fixture: no handle symbol."""\nVALUE = 1\n')
    with open(os.path.join(fx, "fixture_import_boom.py"),
              "w") as f:
        f.write('raise RuntimeError('
                '"fixture import boom (deliberate)")\n')
    with open(os.path.join(fx, "fixture_pure_counter.py"),
              "w") as f:
        f.write(
            '"""Pure-Python fixture (no _datetime/_hashlib)'
            ' for finalize-mode reload cycles."""\n'
            "_counter = [0]\n"
            "def handle(request_json):\n"
            "    _counter[0] += 1\n"
            "    return ('{\"ok\": true, \"counter\": %d, '\n"
            "            '\"fresh\": %s}' % (\n"
            "                _counter[0],\n"
            "                'true' if _counter[0] == 1\n"
            "                else 'false'))\n")

    host = Host(workdir)
    entry_cycle = lambda requests, block=None: {  # noqa: E731
        "module_dir": HERE, "entry": "c6_embed_entry",
        "block": block or [], "requests": requests}

    # --- a: flag-off complete chain + probe ---
    rec = host.run("a_flag_off_chain", [entry_cycle([
        req("discovery"), req("probe"), INIT_FLAG_OFF,
        req("describe"), UPDATE0, RENDER,
        req("schedule", name="flagoff_job"),
        req("shutdown"), req("shutdown")])])
    common_checks("a", rec)
    r = responses(rec)
    check(len(r) == 9, "a_response_count", len(r))
    disc = result_of(r[0])
    check(disc["adapter_state"] == "uninitialized"
          and disc["generation"] == 0
          and disc["json_module_available"] is True
          and disc["threading_available"] is True
          and disc["hashlib_available"] is True,
          "a_discovery", disc)
    check("EMBED_NOT_COVERED" in disc["contract"]
          and "VERIFIED" not in disc["contract"],
          "a_contract_honest", disc["contract"])
    ready = events_of(rec, "interpreter_ready")[0]
    check(ready["sys_path"][0] == HERE
          and not any("site-packages" in p
                      or "dist-packages" in p
                      for p in ready["sys_path"]),
          "a_controlled_sys_path", ready["sys_path"])
    probe_r = result_of(r[1])
    check(probe_r["decision"]["path"] in (
        "gpu_candidate", "cpu_reference_named_fallback",
        "flag_off_named_fallback",
        "probe_not_covered_named_fallback"),
        "a_probe_decide", probe_r["decision"])
    if probe_r["decision"]["path"] == "gpu_candidate":
        check("NOT VERIFIED" in probe_r["decision"]["status"],
              "a_probe_gpu_not_verified", probe_r["decision"])
    init_r = result_of(r[2])
    check(init_r["state"] == "initialized"
          and init_r["generation"] == 1
          and init_r["live_resources"] == 0
          and init_r["lut_identity"]["status"]
          == "not_built_flag_off", "a_init_flag_off", init_r)
    check(result_of(r[4]).get("fallback")
          == "existing_sky_water_path"
          and result_of(r[5]).get("fallback")
          == "existing_sky_water_path",
          "a_flag_off_fallback", (r[4][1], r[5][1]))
    check(error_code(r[6]) == "FLAG_DISABLED",
          "a_schedule_flag_disabled", r[6][1])
    check(r[7][1]["ok"] is True
          and error_code(r[8]) == "LIFECYCLE",
          "a_second_shutdown_lifecycle", (r[7][1], r[8][1]))
    fin = events_of(rec, "interpreter_finalized")
    check(len(fin) == 1 and fin[0]["finalize_status"] == 0,
          "a_finalize_status", fin)

    # --- b: use_lut + device_lost/recover ---
    rec = host.run("b_use_lut_device_lost", [entry_cycle([
        INIT_LUT, UPDATE0, RENDER,
        req("schedule", name="embed_job"),
        req("device_lost", reason="backend09_test"),
        RENDER, req("recover"), RENDER, UPDATE1, RENDER,
        req("describe"), req("shutdown")])])
    common_checks("b", rec)
    r = responses(rec)
    check(len(r) == 12, "b_response_count", len(r))
    check(result_of(r[0])["lut_identity"]
          ["identity_verified"] is True
          and result_of(r[0])["lut_identity"]["status"]
          == "bound", "b_lut_bound", result_of(r[0]))
    check(result_of(r[2])["lut_used"] is True
          and result_of(r[2])["sky_source"]
          == "lut_br_1_0_0", "b_render_lut", result_of(r[2]))
    check(result_of(r[3])["job_state"] == "completed"
          and result_of(r[3])["job_result"]["ok"] is True,
          "b_schedule_complete", result_of(r[3]))
    lost = result_of(r[4])
    check(lost["simulated"] is True
          and lost["real_hardware"] == "NOT_COVERED",
          "b_device_lost_honest", lost)
    check(error_code(r[5]) == "DEVICE_LOST",
          "b_render_while_lost", r[5][1])
    check(result_of(r[6])["recovered"] is True
          and result_of(r[6])["generation"] == 2,
          "b_recover_generation", result_of(r[6]))
    check(error_code(r[7]) == "LIFECYCLE",
          "b_render_before_update_after_recover", r[7][1])
    check(result_of(r[9])["lut_used"] is True,
          "b_render_after_recover_lut", result_of(r[9]))
    check(result_of(r[10])["device_lost_count"] == 1
          and result_of(r[10])["generation"] == 2,
          "b_describe_after_recover", result_of(r[10]))
    check(r[11][1]["ok"] is True, "b_shutdown", r[11][1])

    # --- c: malformed / wrong-type inputs ---
    malformed = [
        ('{"op":"init","config":', "EMBED_JSON_PARSE_ERROR"),
        ("not json at all", "EMBED_JSON_PARSE_ERROR"),
        ('{"op":"init",}', "EMBED_JSON_PARSE_ERROR"),
        ("{}", "EMBED_REQUEST_INVALID"),
        ("123", "EMBED_REQUEST_INVALID"),
        ('"hello"', "EMBED_REQUEST_INVALID"),
        ("[1,2]", "EMBED_REQUEST_INVALID"),
        ('{"op":123}', "EMBED_REQUEST_INVALID"),
        ('{"op":"no_such_op"}', "EMBED_UNKNOWN_OP"),
        ('{"op":"init","config":"nope"}',
         "EMBED_REQUEST_INVALID"),
        ('{"op":"init","config":{"lat_deg":"x",'
         '"lon_deg":121.6}}', "INVALID_CONFIG"),
        ('{"op":"init","config":{"lat_deg":38.9}}',
         "INVALID_CONFIG"),
        ('{"op":"update","utc":123,"sim_time_s":"x"}',
         "EMBED_REQUEST_INVALID"),
        (UPDATE0, "LIFECYCLE"),
        ('{"op":"render","camera_pos":"x"}',
         "EMBED_REQUEST_INVALID"),
    ]
    rec = host.run("c_malformed_inputs", [entry_cycle(
        [line for line, _ in malformed]
        + [req("discovery")])])
    common_checks("c", rec)
    r = responses(rec)
    check(len(r) == len(malformed) + 1,
          "c_response_count", len(r))
    for i, (line, code) in enumerate(malformed):
        check(r[i][1]["ok"] is False
              and error_code(r[i]) == code,
              "c_named_rejection_%d" % i,
              (line, r[i][1]))
    check(not events_of(rec, "handle_exception"),
          "c_no_exception_escape",
          events_of(rec, "handle_exception"))
    disc = result_of(r[-1])
    check(disc["adapter_state"] == "uninitialized"
          and disc["generation"] == 0,
          "c_no_residue_after_rejections", disc)

    # --- d: exception propagation to C host ---
    rec = host.run("d_exception_propagation", [entry_cycle([
        INIT_FLAG_OFF, req("raise_named"), req("discovery"),
        req("raise_unexpected"), req("describe"),
        req("shutdown")])])
    common_checks("d", rec)
    exc = events_of(rec, "handle_exception")
    check(len(exc) == 2, "d_exception_count", exc)
    if len(exc) == 2:
        check(exc[0]["exc_type"] == "M8AdapterError"
              and exc[0]["exc_code"] == "EMBED_RAISED_NAMED",
              "d_raise_named_captured", exc[0])
        check(exc[1]["exc_type"] == "RuntimeError"
              and exc[1]["exc_code"] is None,
              "d_raise_unexpected_captured", exc[1])
    r = responses(rec)
    check(len(r) == 4 and all(p[1]["ok"] for p in r),
          "d_host_alive_after_exceptions",
          [p[1] for p in r])

    # --- e: init failures + next-cycle recovery ---
    rec = host.run("e_init_failures_recovery", [
        {"module_dir": HERE,
         "entry": "nonexistent_entry_xyz", "block": [],
         "requests": [req("discovery")]},
        {"module_dir": fx, "entry": "fixture_no_handle",
         "block": [], "requests": [req("discovery")]},
        {"module_dir": fx, "entry": "fixture_import_boom",
         "block": [], "requests": [req("discovery")]},
        entry_cycle([req("discovery"), INIT_FLAG_OFF,
                     req("shutdown")]),
    ], mode="subinterpreter")
    common_checks("e", rec)
    imp0 = events_of(rec, "entry_import_error", cycle=0)
    check(len(imp0) == 1 and imp0[0]["exc_type"] in (
        "ModuleNotFoundError", "ImportError"),
        "e_module_missing_named", imp0)
    sym = events_of(rec, "entry_symbol_error", cycle=1)
    check(len(sym) == 1
          and sym[0]["exc_type"] == "AttributeError"
          and sym[0]["symbol"] == "handle",
          "e_symbol_missing_named", sym)
    imp2 = events_of(rec, "entry_import_error", cycle=2)
    check(len(imp2) == 1
          and imp2[0]["exc_type"] == "RuntimeError"
          and "fixture import boom"
          in imp2[0]["exc_message"],
          "e_import_raise_named", imp2)
    ends = events_of(rec, "cycle_end")
    check([e["status"] for e in ends] == [
        "entry_import_error", "entry_symbol_error",
        "entry_import_error", "ok"],
        "e_cycle_statuses", ends)
    r = responses(rec, cycle=3)
    check(len(r) == 3 and all(p[1]["ok"] for p in r)
          and result_of(r[0])["generation"] == 0,
          "e_good_module_recovers_next_cycle",
          [p[1] for p in r])
    check(len(events_of(rec, "subinterpreter_ended")) == 4
          and len(events_of(
              rec, "main_interpreter_finalized")) == 1,
          "e_subinterpreter_lifecycle", rec["events"][-3:])

    # --- f: dependency-missing degradation ---
    chain = [req("discovery"), INIT_LUT, UPDATE0, RENDER,
             req("describe"), req("shutdown")]
    rec = host.run("f_block_json",
                   [entry_cycle(chain, block=["json"])])
    common_checks("f_json", rec)
    r = responses(rec)
    disc = result_of(r[0])
    check(disc["json_module_available"] is False
          and "bundled_mini_parser" in disc["parser"]
          and "mini_json" in disc["serializer"],
          "f_json_named_degradation", disc)
    check(all(p[1]["json_module_available"] is False
              for p in r), "f_json_envelope_honest",
          [p[1]["json_module_available"] for p in r])
    lut_id = result_of(r[1])["lut_identity"]
    check(lut_id["identity_verified"] is False
          and lut_id["status"]
          == "LUT_IDENTITY_MISMATCH_FALLBACK_REFERENCE"
          and lut_id["build_error"]
          and "json" in lut_id["build_error"],
          "f_json_lut_named_fallback", lut_id)
    check(result_of(r[3])["lut_used"] is False
          and result_of(r[3])["sky_source"]
          == "reference_sky_radiance_approx",
          "f_json_render_reference", result_of(r[3]))
    check(r[5][1]["ok"] is True, "f_json_shutdown", r[5][1])

    rec = host.run("f_block_threading",
                   [entry_cycle(chain, block=["threading"])])
    common_checks("f_threading", rec)
    r = responses(rec)
    disc = result_of(r[0])
    check(disc["threading_available"] is False
          and disc["c5_race_semantics"].startswith(
              "NOT_COVERED")
          and disc["probe_modules"]["subprocess"] is False,
          "f_threading_visible_not_covered", disc)
    check(result_of(r[3])["lut_used"] is True,
          "f_threading_render_lut", result_of(r[3]))
    check(result_of(r[4])["threading_available"] is False,
          "f_threading_describe", result_of(r[4]))
    check(r[5][1]["ok"] is True,
          "f_threading_shutdown", r[5][1])

    rec = host.run("f_block_hashlib",
                   [entry_cycle(chain, block=["hashlib"])])
    common_checks("f_hashlib", rec)
    r = responses(rec)
    disc = result_of(r[0])
    check(disc["hashlib_available"] is False,
          "f_hashlib_discovery", disc)
    lut_id = result_of(r[1])["lut_identity"]
    check(lut_id["identity_verified"] is False
          and lut_id["status"]
          == "LUT_IDENTITY_MISMATCH_FALLBACK_REFERENCE"
          and lut_id["build_error"],
          "f_hashlib_lut_named_fallback", lut_id)
    check(result_of(r[3])["lut_used"] is False
          and result_of(r[3])["lut_fallback"]
          == "existing_sky_water_path",
          "f_hashlib_render_fallback", result_of(r[3]))
    check(r[5][1]["ok"] is True,
          "f_hashlib_shutdown", r[5][1])

    rec = host.run("f_block_all_three", [entry_cycle(
        chain, block=["json", "threading", "hashlib"])])
    common_checks("f_all", rec)
    r = responses(rec)
    disc = result_of(r[0])
    check(disc["json_module_available"] is False
          and disc["threading_available"] is False
          and disc["hashlib_available"] is False
          and "bundled_mini_parser" in disc["parser"],
          "f_all_three_discovery", disc)
    check(result_of(r[3])["lut_used"] is False
          and r[5][1]["ok"] is True,
          "f_all_three_chain_completes",
          (result_of(r[3]), r[5][1]))

    # --- g: 3-cycle fresh state (subinterpreter) ---
    g_chain = [req("discovery"), INIT_LUT, UPDATE0, RENDER,
               req("device_lost", reason="backend09_g"),
               req("recover"), UPDATE1, RENDER,
               req("shutdown")]
    rec = host.run("g_three_cycles_fresh_state",
                   [entry_cycle(g_chain) for _ in range(3)],
                   mode="subinterpreter")
    common_checks("g", rec)
    for cycle in range(3):
        r = responses(rec, cycle=cycle)
        check(len(r) == len(g_chain)
              and all(p[1]["ok"] for p in r),
              "g_cycle%d_all_ok" % cycle, [p[1] for p in r])
        disc = result_of(r[0])
        check(disc["generation"] == 0
              and disc["device_lost_count"] == 0
              and disc["adapter_state"] == "uninitialized",
              "g_cycle%d_fresh_state" % cycle, disc)
        check(result_of(r[1])["generation"] == 1
              and result_of(r[5])["generation"] == 2
              and result_of(r[3])["lut_used"] is True
              and result_of(r[7])["lut_used"] is True,
              "g_cycle%d_generation_sequence" % cycle,
              (result_of(r[1]), result_of(r[5])))

    # --- g2: finalize-mode 3 cycles, pure fixture ---
    rec = host.run("g_finalize_pure_fixture_cycles", [
        {"module_dir": fx, "entry": "fixture_pure_counter",
         "block": [],
         "requests": ['{"op":"ping"}', '{"op":"ping"}']}
        for _ in range(3)], mode="finalize")
    common_checks("g_finalize", rec)
    for cycle in range(3):
        r = responses(rec, cycle=cycle)
        check(len(r) == 2
              and r[0][1]["counter"] == 1
              and r[0][1]["fresh"] is True
              and r[1][1]["counter"] == 2,
              "g_finalize_cycle%d_fresh" % cycle,
              [p[1] for p in r])
    fins = events_of(rec, "interpreter_finalized")
    check(len(fins) == 3 and all(
        e["finalize_status"] == 0 for e in fins),
        "g_finalize_three_finalizes", fins)

    # --- platform limitation probe (recorded, honest) ---
    rec = host.run(
        "platform_limitation_finalize_reinit_real_entry",
        [entry_cycle([req("discovery"), INIT_FLAG_OFF,
                      req("shutdown")]) for _ in range(2)],
        mode="finalize")
    ends = events_of(rec, "cycle_end")
    check(bool(ends) and ends[0]["status"] == "ok"
          and ends[0]["cycle"] == 0,
          "limitation_cycle0_finalize_ok", ends)
    limitation = {
        "reproduced": rec["host_exit_code"] != 0,
        "host_exit_code": rec["host_exit_code"],
        "explanation": (
            "CPython 3.12.3 finalize-mode re-init crashes "
            "(double free in _datetime create_module / "
            "segfault with _hashlib) when the previous "
            "cycle imported those single-phase extensions; "
            "the real entry chain imports both. Multi-"
            "cycle real-entry runs therefore use "
            "subinterpreter mode in the same process; "
            "finalize-mode multi-cycle with a "
            "_datetime/_hashlib-importing entry is NOT "
            "COVERED on this libpython."
            if rec["host_exit_code"] != 0 else
            "limitation_not_reproduced: this libpython "
            "survived finalize-mode re-init with the real "
            "entry for 2 cycles"),
        "stderr_tail": rec["stderr_tail"],
        "events_before_exit": rec["events"],
    }
    scenarios["platform_limitation_finalize_reinit_real_entry"][
        "limitation"] = limitation

    first_run = None
    if args.first_run_evidence:
        with open(args.first_run_evidence) as f:
            prev = json.load(f)
        first_run = {
            "source": os.path.abspath(
                args.first_run_evidence),
            "violations": prev.get("violations"),
            "scenario_names": prev.get("scenario_names"),
            "note": "first full run of this test during "
                    "BACKEND-09 development, retained "
                    "verbatim (failures not hidden)"}

    host_start = None
    for record in scenarios.values():
        for e in record["events"]:
            if e["event"] == "host_start":
                host_start = e
                break
        if host_start:
            break
    result = {
        "authority": "GPT 2026-12-16 05:59; BACKEND-09 "
                     "WF-C6-REAL-EMBED-RUNTIME-001; C6 "
                     "software verification PASS, overall "
                     "VERIFIED deferred (not self-"
                     "declared); B50 independent, no main "
                     "merge, VM not connected",
        "started_utc": started,
        "environment": {
            "platform": platform.platform(),
            "python_version": sys.version,
            "python_executable": sys.executable,
            "python_home": sys.base_prefix,
            "libpython_version": (host_start or {}).get(
                "libpython_version"),
            "workdir_tmp_not_committed": workdir,
            **host.compile_info,
        },
        "scenario_names": sorted(scenarios),
        "scenario_count": len(scenarios),
        "scenarios": scenarios,
        "platform_limitation": limitation,
        "first_run": first_run,
        "not_covered": [
            "Windows real embed runtime",
            "real GPU behaviour / equivalence",
            "finalize-mode multi-cycle re-init with a "
            "_datetime/_hashlib-importing entry on "
            "CPython 3.12.3 (platform crash recorded; "
            "subinterpreter mode used instead)",
            "whole-contract freeze / VERIFIED"],
        "violations": violations,
    }
    os.makedirs(os.path.dirname(os.path.abspath(
        args.json_out)), exist_ok=True)
    with open(args.json_out, "w") as f:
        json.dump(result, f, indent=1)
    print("scenarios %d violations=%s"
          % (len(scenarios), violations))
    print("evidence ->", args.json_out)
    return 1 if violations else 0


if __name__ == "__main__":
    sys.exit(main())
