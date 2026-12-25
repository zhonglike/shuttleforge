#!/usr/bin/env python3
"""snapshot_copy controlled-load paired test (B12-06).

Alternates idle / controlled-CPU-load runs of the
existing Catch2 case "p3 snapshot lock copy cost is
measured and bounded" (5 ms bound unchanged), records
raw mean/max samples plus loadavg/MemAvailable per
run. Purpose: paired evidence for the batch10 timing
red attribution (load-inflated), not a bound change
and not a replacement for repeat_stability. Historical
red retained regardless of outcome here.
"""
import os
import re
import subprocess
import sys
import time

CASE = "p3 snapshot lock copy cost is measured and bounded"
PAIRS = 6
LOAD_WORKERS = 3


def mem_available_kb():
    with open("/proc/meminfo") as fh:
        for line in fh:
            if line.startswith("MemAvailable:"):
                return int(line.split()[1])
    return -1


def run_case(binary):
    started = time.time()
    proc = subprocess.run(
        [binary, CASE, "-s"], capture_output=True, text=True,
        timeout=300)
    wall = time.time() - started
    match = re.search(
        r"snapshot_copy_ms mean=([0-9.eE+-]+) max=([0-9.eE+-]+)",
        proc.stdout)
    passed = "All tests passed" in proc.stdout
    return {
        "mean_ms": float(match.group(1)) if match else None,
        "max_ms": float(match.group(2)) if match else None,
        "passed": passed, "exit": proc.returncode,
        "wall_s": round(wall, 2),
    }


def main():
    binary = sys.argv[1] if len(sys.argv) > 1 else \
        "build-m7b8/weftforge_tests"
    print(f"snapshot paired load test binary={binary} "
          f"pairs={PAIRS} load_workers={LOAD_WORKERS} "
          f"bound_ms=5 (unchanged)")
    rows = []
    for pair in range(PAIRS):
        for arm in ("idle", "load"):
            workers = []
            if arm == "load":
                for _ in range(LOAD_WORKERS):
                    workers.append(subprocess.Popen(
                        [sys.executable, "-c",
                         "import time\n"
                         "end=time.time()+120\n"
                         "x=0\n"
                         "while time.time()<end:\n"
                         "    x+=1\n"],
                        stdout=subprocess.DEVNULL,
                        stderr=subprocess.DEVNULL))
                time.sleep(1.0)  # let load register
            loadavg = os.getloadavg()
            mem_kb = mem_available_kb()
            try:
                result = run_case(binary)
            finally:
                for w in workers:
                    w.terminate()
                for w in workers:
                    w.wait(timeout=10)
            row = {"pair": pair, "arm": arm,
                   "loadavg1": round(loadavg[0], 2),
                   "mem_available_kb": mem_kb, **result}
            rows.append(row)
            print(f"pair={pair} arm={arm} "
                  f"loadavg1={row['loadavg1']} "
                  f"mem_available_kb={mem_kb} "
                  f"mean_ms={result['mean_ms']} "
                  f"max_ms={result['max_ms']} "
                  f"passed={result['passed']} "
                  f"wall_s={result['wall_s']}")
            time.sleep(1.0)
    for arm in ("idle", "load"):
        arm_rows = [r for r in rows if r["arm"] == arm]
        means = sorted(r["mean_ms"] for r in arm_rows)
        maxes = sorted(r["max_ms"] for r in arm_rows)
        print(f"summary arm={arm} mean_ms median="
              f"{means[len(means)//2]:.4f} range="
              f"{means[0]:.4f}..{means[-1]:.4f} "
              f"max_ms worst={maxes[-1]:.4f} "
              f"all_passed={all(r['passed'] for r in arm_rows)}")
    print("historical batch10 red (max 27.15 ms) retained; "
          "this paired run does not overwrite it")
    return 0 if all(r["passed"] for r in rows) else 1


if __name__ == "__main__":
    sys.exit(main())
