#!/usr/bin/env python3
"""C5 joint regression runner (BACKEND-07 P2).

GPT 2026-12-16 05:06 PASS WITH CONDITIONS: C5 software-sim
sub-item CLOSED, overall OPEN, real device NOT COVERED.
Runs, serially (memory-tight host), the five legs whose
joint pass the C5 software claim rests on, each writing
fresh evidence under docs/reports/backend07/ (historical
backend05/06 evidence untouched):
  race          c5_race_test.py
  device_lost   c5_device_lost_test.py
  adapter_audit adapter_contract_audit.py (23 clauses)
  matrix9       test_matrix9_execution.py
  lut_domain    test_lut_domain.py
Collects exit codes + headline numbers from each leg's
JSON; exit 1 if any leg fails. This is software-layer
evidence only; real hardware stays NOT COVERED (see
c5_real_device_admission.py verdict).
"""
import argparse
import json
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
OUT = os.path.join(REPO, "docs", "reports", "backend07")


def legs_for(out):
    # BACKEND-08: evidence dir parameterised so reruns land
    # in docs/reports/backend08/ and never overwrite the
    # historical backend07 evidence.
    return [
        ("race", "c5_race_test.py",
         ["--json-out", os.path.join(out, "c5_race_test.json")],
         "c5_race_test.json"),
        ("device_lost", "c5_device_lost_test.py",
         ["--json-out",
          os.path.join(out, "c5_device_lost_test.json")],
         "c5_device_lost_test.json"),
        ("adapter_audit", "adapter_contract_audit.py",
         ["--json-out",
          os.path.join(out, "adapter_contract_audit.json")],
         "adapter_contract_audit.json"),
        ("matrix9", "test_matrix9_execution.py",
         [os.path.join(out, "matrix9_execution.json")],
         "matrix9_execution.json"),
        ("lut_domain", "test_lut_domain.py",
         [os.path.join(out, "lut_domain_test.json")],
         "lut_domain_test.json"),
    ]


def headline(name, data):
    if not isinstance(data, dict):
        return {}
    keys = ("violations", "checks_pass", "checks_total",
            "pass", "fail", "test_count", "fail_count",
            "scenarios", "results", "clauses", "summary",
            "total_violations", "verdict", "status")
    out = {}
    for k in keys:
        if k in data:
            v = data[k]
            if isinstance(v, list):
                out[k] = len(v)
            elif isinstance(v, dict):
                out[k] = {kk: (len(vv) if isinstance(
                    vv, (list, dict)) else vv)
                    for kk, vv in list(v.items())[:12]}
            else:
                out[k] = v
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--out-dir", default=OUT,
                    help="evidence directory (default "
                         "backend07; BACKEND-08 reruns pass "
                         "docs/reports/backend08)")
    args = ap.parse_args(argv)
    out_dir = os.path.abspath(args.out_dir)
    os.makedirs(out_dir, exist_ok=True)
    legs, violations = {}, []
    for name, script, argv, evidence in legs_for(out_dir):
        t0 = time.time()
        env = dict(os.environ, PYTHONDONTWRITEBYTECODE="1")
        p = subprocess.run(
            [sys.executable, os.path.join(HERE, script)] + argv,
            capture_output=True, text=True, timeout=1800,
            env=env, cwd=REPO)
        data = None
        path = os.path.join(out_dir, evidence)
        if os.path.exists(path):
            try:
                with open(path) as f:
                    data = json.load(f)
            except Exception as e:  # noqa: BLE001
                violations.append(
                    "%s: evidence unparseable %r" % (name, e))
        legs[name] = {
            "script": script, "exit": p.returncode,
            "elapsed_s": round(time.time() - t0, 2),
            "evidence": os.path.relpath(
                os.path.join(out_dir, evidence), REPO),
            "headline": headline(name, data),
            "stdout_tail": p.stdout[-800:],
            "stderr_tail": p.stderr[-800:],
        }
        if p.returncode != 0:
            violations.append("%s: exit %d" % (name,
                                               p.returncode))
        print(name, "exit", p.returncode,
              legs[name]["headline"])
    result = {
        "authority": "GPT 2026-12-16 05:06 PASS WITH "
                     "CONDITIONS; BACKEND-07 P2 C5 joint "
                     "regression",
        "scope": "software layer only; real GPU/driver "
                 "device loss NOT COVERED (admission "
                 "verdict in c5_real_device_admission.json)",
        "legs": legs,
        "legs_pass": sum(1 for v in legs.values()
                         if v["exit"] == 0),
        "legs_total": len(legs),
        "violations": violations,
        "not_covered": ["real hardware device loss/recovery",
                        "native races/callbacks",
                        "GPU equivalence", "VERIFIED",
                        "merge to main (waits for B50)"],
    }
    out = os.path.join(out_dir,
                       "c5_joint_regression.json")
    with open(out, "w") as f:
        json.dump(result, f, indent=1)
        f.write("\n")
    print("legs", result["legs_pass"], "/", len(legs),
          "violations", violations)
    print("evidence ->", out)
    return 1 if violations else 0


if __name__ == "__main__":
    sys.exit(main())
