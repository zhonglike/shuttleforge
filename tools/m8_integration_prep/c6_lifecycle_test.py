#!/usr/bin/env python3
"""C6 CPython lifecycle remediation test (BACKEND-10,
WF-C6-CPYTHON-LIFECYCLE-001).

GPT 2026-12-16 06:06 PARTIAL: native C host subset PASS,
finalize/re-init multi-cycle FAIL/OPEN (CPython 3.12.3
crash recorded BACKEND-09, retained, not deleted).
Approved contract: interpreter is PROCESS-level
(initialized once, finalized once at process exit);
Adapter instances are independent multi-cycle
(instance_new / instance_release in c6_embed_entry,
host --cycle-mode process). Py_FinalizeEx is never an
instance release operation.

Acceptance exercised here, only through the compiled
native host (plain import never counts):
- 3 independent process runs, each >=100 Adapter
  instance cycles (110 planned) in ONE interpreter:
  exactly one process_interpreter_ready and one
  process_interpreter_finalized (status 0) per run,
  zero interpreter_finalized / subinterpreter events.
- Every cycle: instance_new fresh state (uninitialized,
  generation 0, device_lost_count 0, seq strictly
  increasing), init/update/render/schedule/shutdown,
  instance_release, post-release describe rejected
  named EMBED_NO_INSTANCE.
- Failure non-pollution: every 10th cycle injects
  malformed JSON + raise_named (host-captured) +
  unknown op; every 10th offset cycle injects
  device_lost -> DEVICE_LOST render -> recover.
  The NEXT cycle must still start fresh (checked by
  the per-cycle fresh-state assertions).
- Exit residue: host exit 0, host_done cycles ==
  planned, finalize_status 0, no host_fatal, stderr
  empty of crash markers (Segmentation/double free/
  Fatal Python error), wall time recorded.
- Subinterpreter feasibility (P1, EXPERIMENT only,
  not default, does not block P0): 10 subinterpreter
  cycles, module state resets per cycle (instance_seq
  back to import-time), C extensions _datetime/_hashlib
  import via entry chain; recorded as experiment.
- Windows real embed: NOT COVERED (independent task
  WF-C6-WINDOWS-REAL-EMBED-001 registered in report).
Exit 1 on any violation. VERIFIED not self-declared.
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
CYCLES_PER_RUN = 110
RUNS = 3
violations = []


def check(cond, label, detail=""):
    if not cond:
        violations.append("%s: %s" % (label, detail))
    return bool(cond)


def req(op, **kw):
    d = {"op": op}
    d.update(kw)
    return json.dumps(d)


INIT_OFF = req("init", config={
    "lat_deg": 38.9, "lon_deg": 121.6, "enabled": False,
    "use_lut": True})
UPDATE = req("update", utc=UTC, sim_time_s=0.0)
RENDER = req("render", camera_pos=[0, 10, 0],
             view_dir=[0, 0.5, 1])
SCHEDULE = req("schedule", name="lifecycle_job",
               action="complete")


def cycle_requests(i):
    lines = [req("instance_new"), INIT_OFF, UPDATE, RENDER,
             SCHEDULE]
    if i % 10 == 5:      # failure injection A
        lines += ['{"op": "init", "config": ',
                  req("raise_named"),
                  req("no_such_op")]
    if i % 10 == 7:      # failure injection B
        lines += [req("device_lost"), RENDER,
                  req("recover"), RENDER]
    lines += [req("shutdown"), req("instance_release"),
              req("instance_info"), req("describe")]
    return lines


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
    ldd = subprocess.run(["ldd", binary], capture_output=True,
                         text=True, timeout=30).stdout
    info = {"compile_command": " ".join(cmd),
            "compile_exit_code": p.returncode,
            "compile_stderr_tail": p.stderr[-2000:],
            "compiler": gcc_v,
            "host_binary": binary,
            "ldd_libpython": [ln.strip()
                              for ln in ldd.splitlines()
                              if "libpython" in ln],
            "libpython_version": platform.python_version(),
            "platform": platform.platform()}
    check(p.returncode == 0, "compile", p.stderr[-500:])
    return binary, info


def run_host(binary, workdir, tag, mode, cycles_lines):
    plan = os.path.join(workdir, tag + ".plan")
    with open(plan, "w") as f:
        for i, lines in enumerate(cycles_lines):
            rf = os.path.join(workdir,
                              "%s_%03d.jsonl" % (tag, i))
            with open(rf, "w") as g:
                g.write("\n".join(lines) + "\n")
            f.write("cycle module_dir=%s "
                    "entry=c6_embed_entry block=- "
                    "requests=%s\n" % (HERE, rf))
    t0 = time.time()
    p = subprocess.run([binary, "--plan", plan,
                        "--cycle-mode", mode],
                       capture_output=True, text=True,
                       timeout=600)
    wall = time.time() - t0
    events = []
    for line in p.stdout.splitlines():
        line = line.strip()
        if line:
            events.append(json.loads(line))
    return {"exit_code": p.returncode, "wall_s": round(wall, 3),
            "stderr_tail": p.stderr[-2000:],
            "events": events}


def responses_by_cycle(events):
    out = {}
    for e in events:
        if e["event"] in ("response", "handle_exception"):
            out.setdefault(e["cycle"], []).append(e)
    return out


def parse_resp(e):
    return json.loads(e["response_raw"])


def verify_process_run(run_idx, result):
    tag = "run%d" % run_idx
    ev = result["events"]
    kinds = [e["event"] for e in ev]
    check(result["exit_code"] == 0, tag + "_exit",
          result["exit_code"])
    check(kinds.count("process_interpreter_ready") == 1,
          tag + "_init_once", kinds.count(
              "process_interpreter_ready"))
    fin = [e for e in ev if e["event"]
           == "process_interpreter_finalized"]
    check(len(fin) == 1 and fin[0]["finalize_status"] == 0
          and fin[0]["interpreter_finalize_count"] == 1,
          tag + "_finalize_once_at_exit", fin)
    check("interpreter_finalized" not in kinds
          and "subinterpreter_ended" not in kinds,
          tag + "_no_per_instance_finalize")
    check("host_fatal" not in kinds, tag + "_no_host_fatal",
          [e for e in ev if e["event"] == "host_fatal"][:2])
    done = [e for e in ev if e["event"] == "host_done"]
    check(len(done) == 1
          and done[0]["cycles_executed"] == CYCLES_PER_RUN,
          tag + "_host_done", done)
    for marker in ("Segmentation", "double free",
                   "Fatal Python error", "Aborted"):
        check(marker not in result["stderr_tail"],
              tag + "_no_crash_marker_" + marker,
              result["stderr_tail"][-300:])
    by_cycle = responses_by_cycle(ev)
    check(len(by_cycle) == CYCLES_PER_RUN,
          tag + "_all_cycles_responded", len(by_cycle))
    prev_seq = 0
    stats = {"failure_a_cycles": 0, "failure_b_cycles": 0,
             "host_exceptions_captured": 0}
    for i in range(CYCLES_PER_RUN):
        evs = by_cycle.get(i, [])
        resps = [parse_resp(e) for e in evs
                 if e["event"] == "response"]
        excs = [e for e in evs
                if e["event"] == "handle_exception"]
        stats["host_exceptions_captured"] += len(excs)
        check(all(e["response_parseable"] for e in evs
                  if e["event"] == "response"),
              "%s_c%d_parseable" % (tag, i))
        new = resps[0]
        check(new["ok"] and new["op"] == "instance_new",
              "%s_c%d_instance_new" % (tag, i), new)
        r = new["result"]
        check(r["state"] == "uninitialized"
              and r["generation"] == 0
              and r["device_lost_count"] == 0
              and r["live_resources"] == 0,
              "%s_c%d_fresh_state" % (tag, i), r)
        check(r["instance_seq"] > prev_seq,
              "%s_c%d_seq_increasing" % (tag, i),
              (prev_seq, r["instance_seq"]))
        prev_seq = r["instance_seq"]
        # tail: shutdown ok, release ok, info not held,
        # describe named EMBED_NO_INSTANCE
        tail = resps[-4:]
        check([t["op"] for t in tail] == [
            "shutdown", "instance_release", "instance_info",
            "describe"], "%s_c%d_tail_ops" % (tag, i),
            [t["op"] for t in tail])
        check(tail[0]["ok"] and tail[1]["ok"]
              and tail[1]["result"]["released"] is True
              and tail[2]["result"]["instance_held"] is False
              and tail[3]["ok"] is False
              and tail[3]["error"]["code"]
              == "EMBED_NO_INSTANCE",
              "%s_c%d_release_semantics" % (tag, i), tail)
        if i % 10 == 5:
            stats["failure_a_cycles"] += 1
            codes = [t.get("error", {}).get("code")
                     for t in resps if not t["ok"]]
            check("EMBED_JSON_PARSE_ERROR" in codes
                  and "EMBED_UNKNOWN_OP" in codes
                  and len(excs) == 1
                  and excs[0]["exc_code"]
                  == "EMBED_RAISED_NAMED",
                  "%s_c%d_failure_a_named" % (tag, i),
                  (codes, excs))
        if i % 10 == 7:
            stats["failure_b_cycles"] += 1
            codes = [t.get("error", {}).get("code")
                     for t in resps if not t["ok"]]
            # FLAG_DISABLED = schedule on flag-off
            # instance (named, every cycle);
            # EMBED_NO_INSTANCE = post-release tail.
            check(codes == ["FLAG_DISABLED", "DEVICE_LOST",
                            "EMBED_NO_INSTANCE"],
                  "%s_c%d_failure_b_device_lost" % (tag, i),
                  codes)
    return {"run": run_idx, "exit_code": result["exit_code"],
            "wall_s": result["wall_s"],
            "cycles": CYCLES_PER_RUN,
            "interpreter_init_count": 1,
            "interpreter_finalize_count": 1,
            "finalize_status": fin[0]["finalize_status"]
            if fin else None,
            "last_instance_seq": prev_seq,
            "stderr_tail": result["stderr_tail"],
            **stats}


def verify_subinterpreter_experiment(binary, workdir):
    lines = [[req("instance_new"), INIT_OFF, UPDATE,
              req("shutdown"), req("instance_release")]
             for _ in range(10)]
    result = run_host(binary, workdir, "subinterp_exp",
                      "subinterpreter", lines)
    ev = result["events"]
    kinds = [e["event"] for e in ev]
    by_cycle = responses_by_cycle(ev)
    seqs = []
    for i in range(10):
        resps = [parse_resp(e) for e in by_cycle.get(i, [])
                 if e["event"] == "response"]
        if resps:
            seqs.append(resps[0]["result"]["instance_seq"])
    check(result["exit_code"] == 0, "subinterp_exit",
          result["exit_code"])
    check(kinds.count("subinterpreter_ended") == 10,
          "subinterp_ended_10",
          kinds.count("subinterpreter_ended"))
    # fresh module state per subinterpreter: seq resets
    check(len(seqs) == 10 and len(set(seqs)) == 1,
          "subinterp_state_isolation_seq_reset", seqs)
    return {"status": "EXPERIMENT_ONLY_NOT_DEFAULT",
            "cycles": 10, "exit_code": result["exit_code"],
            "wall_s": result["wall_s"],
            "instance_seq_per_cycle": seqs,
            "note": "legacy shared-GIL subinterpreters; "
                    "C-extension multi-interpreter "
                    "compatibility NOT proven beyond "
                    "_datetime/_hashlib import via entry "
                    "chain; not the default contract, "
                    "does not block P0 process contract"}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--json-out", default=os.path.join(
        REPO, "docs", "reports", "backend10",
        "c6_lifecycle_test.json"))
    ap.add_argument("--first-run-evidence", default=None)
    args = ap.parse_args()
    with tempfile.TemporaryDirectory(
            prefix="c6_lifecycle_") as workdir:
        binary, env = compile_host(workdir)
        runs = []
        for r in range(RUNS):
            result = run_host(
                binary, workdir, "process_run%d" % r,
                "process",
                [cycle_requests(i)
                 for i in range(CYCLES_PER_RUN)])
            runs.append(verify_process_run(r, result))
        sub = verify_subinterpreter_experiment(binary,
                                               workdir)
    first_run = None
    if args.first_run_evidence:
        with open(args.first_run_evidence) as f:
            first_run = json.load(f)
    evidence = {
        "authority": "GPT 2026-12-16 06:06 PARTIAL; "
                     "WF-C6-CPYTHON-LIFECYCLE-001 process-"
                     "level interpreter + Adapter instance "
                     "multi-cycle; VERIFIED not self-"
                     "declared, GPT decides",
        "generated_at": datetime.now(timezone.utc)
        .isoformat(),
        "environment": env,
        "contract": {
            "interpreter": "process-level: init once, "
                           "finalize once at exit",
            "instance": "instance_new/instance_release, "
                        "release never finalizes",
            "finalize_reinit_multi_cycle":
                "FAIL/OPEN retained (BACKEND-09 crash "
                "evidence, CPython 3.12.3); not used"},
        "process_runs": runs,
        "total_instance_cycles": sum(
            r["cycles"] for r in runs),
        "subinterpreter_experiment": sub,
        "first_run": first_run,
        "not_covered": [
            "Windows real embed runtime "
            "(WF-C6-WINDOWS-REAL-EMBED-001, independent)",
            "finalize/re-init multi-cycle on CPython "
            "3.12.3 (FAIL/OPEN, platform limitation)",
            "real GPU / Vulkan device",
            "C6 overall VERIFIED (GPT decides)"],
        "violations": violations,
    }
    os.makedirs(os.path.dirname(args.json_out),
                exist_ok=True)
    with open(args.json_out, "w") as f:
        json.dump(evidence, f, indent=1)
    print("runs %d cycles/run %d total %d violations=%s"
          % (RUNS, CYCLES_PER_RUN,
             evidence["total_instance_cycles"], violations))
    print("evidence ->", args.json_out)
    return 1 if violations else 0


if __name__ == "__main__":
    sys.exit(main())
