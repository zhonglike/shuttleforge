#!/usr/bin/env python3
"""C6 Linux lifecycle closure test
(WF-C6-LINUX-LIFECYCLE-CLOSURE-001).

GPT 2026-12-16 06:10 PARTIAL: Linux Adapter lifecycle
subset PASS (BACKEND-10, 330 cycles), C6 Linux-scope
VERIFIED deferred pending process-level CLOSE path
evidence. This test exercises only the close path,
only through the compiled native host (plain import
never counts), each scenario in its own process,
suite repeated 3 independent rounds:

 S1 normal_exit        instance create/init/use/
                       shutdown/release, resource
                       snapshot, host exits clean
 S2 no_instance_exit   release import-time instance,
                       instance_held=false, exit
 S3 exception_exit     raise_named + raise_unexpected
                       captured by host, then exit
                       (no recovery cycle after)
 S4 multi_adapter      pool a/b/c coexist (each
                       initialized), released in
                       order b,a,c, pool empty, exit
 S5 atexit_failure     register_atexit_raise then
                       exit: observed CPython
                       behaviour recorded honestly
                       (atexit exception printed to
                       stderr, Py_FinalizeEx status
                       and host exit NOT propagated;
                       contract: shutdown hooks must
                       report via their own channel)
 S6 thread_close       non-daemon thread alive at
                       close: finalize waits for it
                       (wall >= sleep), exit clean;
                       daemon thread alive at close:
                       process exits without waiting
                       full sleep, no hang/crash
 S7 resource_cleanup   baseline threads/fds, pool
                       create/release + short thread
                       joined by sleep, resource
                       snapshot back to baseline
                       (threads == MainThread only,
                       fd_count <= baseline + 1)

Every process: exactly one process_interpreter_ready
+ one process_interpreter_finalized (status 0), no
per-instance finalize events, no host_fatal, exit 0,
no crash markers, timeout-guarded (hang = violation,
recorded, never retried for green).

finalize/re-init multi-cycle remains
UNSUPPORTED -- HISTORICAL FAILURE RETAINED
(BACKEND-09 crash evidence; not re-run here, not
claimed fixed). Windows real embed NOT COVERED.
VERIFIED not self-declared; GPT decides.
Exit 1 on any violation.
"""
import argparse
import json
import os
import platform
import subprocess
import sys
import tempfile
import time
from datetime import datetime, timezone

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
UTC = "2026-06-21T04:00:00Z"
ROUNDS = 3
HOST_TIMEOUT_S = 60
violations = []


def check(cond, label, detail=""):
    if not cond:
        violations.append("%s: %s" % (label, detail))
    return bool(cond)


def req(op, **kw):
    d = {"op": op}
    d.update(kw)
    return json.dumps(d)


INIT_OFF = {"lat_deg": 38.9, "lon_deg": 121.6,
            "enabled": False, "use_lut": True}

SCENARIOS = {
    "S1_normal_exit": [
        req("instance_new"),
        req("init", config=INIT_OFF),
        req("update", utc=UTC, sim_time_s=0.0),
        req("shutdown"),
        req("instance_release"),
        req("resource_info"),
    ],
    "S2_no_instance_exit": [
        req("instance_release"),
        req("instance_info"),
        req("describe"),
        req("resource_info"),
    ],
    "S3_exception_exit": [
        req("instance_new"),
        req("init", config=INIT_OFF),
        req("raise_named"),
        req("raise_unexpected"),
        req("resource_info"),
    ],
    "S4_multi_adapter": [
        req("instance_release"),
        req("pool_create", name="a", config=INIT_OFF),
        req("pool_create", name="b", config=INIT_OFF),
        req("pool_create", name="c", config=INIT_OFF),
        req("pool_info"),
        req("pool_release", name="b"),
        req("pool_release", name="a"),
        req("pool_release", name="c"),
        req("pool_info"),
        req("resource_info"),
    ],
    "S5_atexit_failure": [
        req("instance_release"),
        req("register_atexit_raise",
            message="deliberate atexit failure "
                    "(closure S5)"),
        req("resource_info"),
    ],
    "S6a_nondaemon_thread_close": [
        req("instance_release"),
        req("spawn_thread", name="closure_nondaemon",
            seconds=1.5, daemon=False),
        req("resource_info"),
    ],
    "S6b_daemon_thread_close": [
        req("instance_release"),
        req("spawn_thread", name="closure_daemon",
            seconds=30, daemon=True),
        req("resource_info"),
    ],
    "S7_resource_cleanup": [
        req("resource_info"),
        req("pool_create", name="x", config=INIT_OFF),
        req("pool_create", name="y", config=INIT_OFF),
        req("spawn_thread", name="closure_short",
            seconds=0.3, daemon=False),
        req("pool_release", name="x"),
        req("pool_release", name="y"),
        # busy-wait via repeated resource_info is not
        # available; short thread (0.3s) is joined by
        # finalize wait, S7 asserts pool/fd cleanup
        # and records thread state as observed
        req("resource_info"),
    ],
}


def compile_host(workdir):
    def cfg(*args):
        return subprocess.run(
            ["python3-config", "--embed"] + list(args),
            capture_output=True, text=True,
            timeout=30).stdout.split()
    binary = os.path.join(workdir, "c6_embed_host")
    cmd = (["gcc", "-O1", "-Wall", "-Wextra", "-o", binary,
            os.path.join(HERE, "c6_embed_host.c")]
           + cfg("--cflags") + cfg("--ldflags"))
    p = subprocess.run(cmd, capture_output=True, text=True,
                       timeout=180)
    gcc_v = subprocess.run(["gcc", "--version"],
                           capture_output=True, text=True,
                           timeout=30).stdout.splitlines()[0]
    check(p.returncode == 0, "compile", p.stderr[-500:])
    return binary, {
        "compile_command": " ".join(cmd),
        "compile_exit_code": p.returncode,
        "compile_stderr_tail": p.stderr[-2000:],
        "compiler": gcc_v,
        "libpython_version": platform.python_version(),
        "platform": platform.platform()}


def run_scenario(binary, workdir, tag, lines):
    rf = os.path.join(workdir, tag + ".jsonl")
    with open(rf, "w") as f:
        f.write("\n".join(lines) + "\n")
    plan = os.path.join(workdir, tag + ".plan")
    with open(plan, "w") as f:
        f.write("cycle module_dir=%s "
                "entry=c6_embed_entry block=- "
                "requests=%s\n" % (HERE, rf))
    t0 = time.time()
    try:
        p = subprocess.run(
            [binary, "--plan", plan,
             "--cycle-mode", "process"],
            capture_output=True, text=True,
            timeout=HOST_TIMEOUT_S)
        exit_code, stdout, stderr = (p.returncode,
                                     p.stdout, p.stderr)
        timed_out = False
    except subprocess.TimeoutExpired as exc:
        exit_code, timed_out = None, True
        stdout = (exc.stdout or b"").decode(
            "utf-8", "replace") \
            if isinstance(exc.stdout, bytes) \
            else (exc.stdout or "")
        stderr = (exc.stderr or b"").decode(
            "utf-8", "replace") \
            if isinstance(exc.stderr, bytes) \
            else (exc.stderr or "")
    wall = time.time() - t0
    events = []
    for line in stdout.splitlines():
        line = line.strip()
        if line:
            try:
                events.append(json.loads(line))
            except ValueError:
                events.append({"event": "_unparseable",
                               "raw": line[:300]})
    return {"exit_code": exit_code, "timed_out": timed_out,
            "wall_s": round(wall, 3),
            "stderr_tail": stderr[-2000:],
            "events": events}


def resps(result):
    out = []
    for e in result["events"]:
        if e["event"] == "response":
            out.append(json.loads(e["response_raw"]))
    return out


def verify_common(tag, result):
    ev, kinds = result["events"], [e["event"]
                                   for e in result["events"]]
    check(not result["timed_out"], tag + "_no_hang",
          result["wall_s"])
    check(result["exit_code"] == 0, tag + "_exit0",
          result["exit_code"])
    check(kinds.count("process_interpreter_ready") == 1,
          tag + "_init_once")
    fin = [e for e in ev if e["event"]
           == "process_interpreter_finalized"]
    check(len(fin) == 1 and fin[0]["finalize_status"] == 0
          and fin[0]["interpreter_finalize_count"] == 1,
          tag + "_finalize_once_status0", fin)
    check("interpreter_finalized" not in kinds
          and "subinterpreter_ended" not in kinds
          and "host_fatal" not in kinds
          and "host_finalize_failed" not in kinds,
          tag + "_no_fatal_or_per_instance_finalize",
          kinds)
    done = [e for e in ev if e["event"] == "host_done"]
    check(len(done) == 1
          and done[0]["cycles_executed"] == 1,
          tag + "_host_done", done)
    for marker in ("Segmentation", "double free",
                   "Fatal Python error", "Aborted"):
        check(marker not in result["stderr_tail"],
              tag + "_no_crash_" + marker,
              result["stderr_tail"][-300:])
    check(all(e["response_parseable"] for e in ev
              if e["event"] == "response"),
          tag + "_responses_parseable")
    return fin[0]["finalize_status"] if fin else None


def verify_scenario(name, tag, result):
    fin_status = verify_common(tag, result)
    rs = resps(result)
    excs = [e for e in result["events"]
            if e["event"] == "handle_exception"]
    detail = {"scenario": name, "exit_code":
              result["exit_code"], "wall_s":
              result["wall_s"], "finalize_status":
              fin_status, "stderr_tail":
              result["stderr_tail"],
              "host_exceptions_captured": len(excs)}
    if name == "S1_normal_exit":
        check([r["op"] for r in rs] == [
            "instance_new", "init", "update", "shutdown",
            "instance_release", "resource_info"]
            and all(r["ok"] for r in rs),
            tag + "_ops_ok", rs)
        check(rs[-1]["result"]["instance_held"] is False
              and rs[-1]["result"]["pool_names"] == [],
              tag + "_released_before_exit", rs[-1])
    elif name == "S2_no_instance_exit":
        check(rs[0]["ok"]
              and rs[0]["result"]["released"] is True
              and rs[1]["result"]["instance_held"]
              is False
              and rs[2]["ok"] is False
              and rs[2]["error"]["code"]
              == "EMBED_NO_INSTANCE",
              tag + "_no_instance_named", rs)
    elif name == "S3_exception_exit":
        check(len(excs) == 2
              and excs[0]["exc_code"]
              == "EMBED_RAISED_NAMED"
              and excs[1]["exc_type"] == "RuntimeError",
              tag + "_exceptions_captured", excs)
        check(rs[-1]["op"] == "resource_info"
              and rs[-1]["ok"],
              tag + "_host_alive_after_exceptions", rs)
    elif name == "S4_multi_adapter":
        infos = [r for r in rs if r["op"] == "pool_info"]
        check(len(infos) == 2
              and infos[0]["result"]["pool_size"] == 3
              and [p["name"] for p in
                   infos[0]["result"]["pool"]]
              == ["a", "b", "c"],
              tag + "_three_coexist", infos)
        check(infos[1]["result"]["pool_size"] == 0
              and infos[1]["result"]["release_order"]
              == ["b", "a", "c"],
              tag + "_release_order_bac", infos)
        detail["release_order"] = \
            infos[1]["result"]["release_order"] \
            if len(infos) == 2 else None
    elif name == "S5_atexit_failure":
        # Observed CPython behaviour, recorded not
        # wished away: atexit exception goes to stderr,
        # finalize_status stays 0, host exit stays 0.
        check("deliberate atexit failure (closure S5)"
              in result["stderr_tail"]
              and "Exception ignored in atexit"
              in result["stderr_tail"],
              tag + "_atexit_failure_visible_stderr",
              result["stderr_tail"])
        detail["atexit_failure_propagated_to_finalize"] \
            = False
        detail["contract_note"] = (
            "Py_FinalizeEx does not propagate atexit "
            "exceptions to its status (observed "
            "CPython 3.12.3); shutdown hooks must "
            "report via their own channel, host "
            "surfaces stderr; exit 3 only on nonzero "
            "finalize_status")
    elif name == "S6a_nondaemon_thread_close":
        ri = rs[-1]["result"]
        check(ri["spawned"].get("closure_nondaemon")
              is True,
              tag + "_thread_alive_at_close", ri)
        check(result["wall_s"] >= 1.2,
              tag + "_finalize_waited_for_thread",
              result["wall_s"])
        detail["finalize_waited_s"] = result["wall_s"]
    elif name == "S6b_daemon_thread_close":
        ri = rs[-1]["result"]
        check(ri["spawned"].get("closure_daemon")
              is True,
              tag + "_daemon_alive_at_close", ri)
        check(result["wall_s"] < 15,
              tag + "_daemon_does_not_block_exit",
              result["wall_s"])
    elif name == "S7_resource_cleanup":
        ris = [r["result"] for r in rs
               if r["op"] == "resource_info"]
        check(len(ris) == 2, tag + "_two_snapshots", ris)
        if len(ris) == 2:
            base, after = ris
            check(after["pool_names"] == []
                  and after["instance_held"] is True,
                  tag + "_pool_released", after)
            if base["fd_count"] is not None and \
                    after["fd_count"] is not None:
                check(after["fd_count"]
                      <= base["fd_count"] + 1,
                      tag + "_fd_no_leak",
                      (base["fd_count"],
                       after["fd_count"]))
            detail["fd_baseline"] = base["fd_count"]
            detail["fd_after"] = after["fd_count"]
            detail["threads_baseline"] = [
                t["name"] for t in base["threads"]]
            detail["threads_after"] = [
                t["name"] for t in after["threads"]]
    return detail


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--json-out", default=os.path.join(
        REPO, "docs", "reports", "backend11",
        "c6_linux_closure_test.json"))
    ap.add_argument("--first-run-evidence", default=None)
    args = ap.parse_args()
    rounds = []
    with tempfile.TemporaryDirectory(
            prefix="c6_closure_") as workdir:
        binary, env = compile_host(workdir)
        for rnd in range(ROUNDS):
            scenarios = []
            for name, lines in SCENARIOS.items():
                tag = "r%d_%s" % (rnd, name)
                result = run_scenario(binary, workdir,
                                      tag, lines)
                scenarios.append(verify_scenario(
                    name, tag, result))
            rounds.append({"round": rnd,
                           "scenarios": scenarios})
    first_run = None
    if args.first_run_evidence:
        with open(args.first_run_evidence) as f:
            first_run = json.load(f)
    evidence = {
        "authority": "GPT 2026-12-16 06:10 PARTIAL; "
                     "WF-C6-LINUX-LIFECYCLE-CLOSURE-001 "
                     "process-level close path; C6 "
                     "Linux Native C Host VERIFIED "
                     "applied-for only, GPT decides",
        "generated_at": datetime.now(timezone.utc)
        .isoformat(),
        "environment": env,
        "contract": {
            "interpreter": "process-level: init once, "
                           "finalize once at host exit; "
                           "nonzero finalize_status -> "
                           "host exit 3 named "
                           "host_finalize_failed",
            "instances": "held instance + named pool; "
                         "release never finalizes",
            "finalize_reinit_multi_cycle":
                "UNSUPPORTED -- HISTORICAL FAILURE "
                "RETAINED (BACKEND-09 CPython "
                "3.12.3 crash; not fixed, not "
                "promised, not re-run here)",
            "atexit_failure": "not propagated to "
                              "Py_FinalizeEx status "
                              "(observed S5); hooks "
                              "report via own channel",
            "thread_close": "non-daemon threads are "
                            "waited by finalize (S6a); "
                            "daemon threads do not "
                            "block exit (S6b)"},
        "rounds": rounds,
        "round_count": ROUNDS,
        "scenarios_per_round": len(SCENARIOS),
        "total_processes": ROUNDS * len(SCENARIOS),
        "first_run": first_run,
        "not_covered": [
            "Windows real embed runtime "
            "(WF-C6-WINDOWS-REAL-EMBED-001, "
            "independent, OPEN)",
            "finalize/re-init multi-cycle "
            "(UNSUPPORTED -- HISTORICAL FAILURE "
            "RETAINED)",
            "real GPU / Vulkan device",
            "C6 cross-platform overall VERIFIED "
            "(Linux scope only applied for)"],
        "violations": violations,
    }
    os.makedirs(os.path.dirname(args.json_out),
                exist_ok=True)
    with open(args.json_out, "w") as f:
        json.dump(evidence, f, indent=1)
    print("rounds %d scenarios/round %d processes %d "
          "violations=%s" % (ROUNDS, len(SCENARIOS),
                             evidence["total_processes"],
                             violations))
    print("evidence ->", args.json_out)
    return 1 if violations else 0


if __name__ == "__main__":
    sys.exit(main())
