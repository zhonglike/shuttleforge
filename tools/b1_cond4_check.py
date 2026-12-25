#!/usr/bin/env python3
"""B1 condition-4 lightweight check (2026-12-19, self-approval).

For each of the seven templates: instantiate into scratch, verify,
then run the engine runner (wf::editor::open_project -> entry scene
-> save/reopen) on the scratch copy.

Build scope honesty: the runner is one TU compiled -O0 against the
prebuilt build-clean static libs; this is NOT a full engine rebuild
(memory gate) and NOT a generated-project game build. If the libs
are absent/stale the check fails named, never silently passes.
Software start/scene-entry only; TEMPLATE_VERIFIED stays 0/7.
"""
import os
import shutil
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import template_instantiate as ti  # noqa: E402

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def mem_available_mb():
    with open("/proc/meminfo", encoding="utf-8") as fh:
        for line in fh:
            if line.startswith("MemAvailable:"):
                return int(line.split()[1]) // 1024
    return -1


def main():
    print(f"MEM_AVAILABLE_MB={mem_available_mb()}")
    libs = [os.path.join(REPO, "build-clean", f"libweftforge_{n}.a")
            for n in ("editor_core", "core")]
    for lib in libs:
        if not os.path.isfile(lib):
            print(f"COND4_BLOCKED missing_prebuilt_lib={lib}")
            return 1
    scratch = tempfile.mkdtemp(prefix="b1_cond4_")
    failures = []
    try:
        runner = os.path.join(scratch, "b1_cond4_runner")
        t0 = time.time()
        build = subprocess.run(
            ["g++", "-std=c++20", "-O0", "-I", os.path.join(REPO, "include"),
             os.path.join(REPO, "tools", "b1_cond4_runner.cpp"),
             *libs, "-o", runner],
            capture_output=True, text=True, timeout=600)
        print(f"BUILD_RUNNER exit={build.returncode} "
              f"wall_s={time.time() - t0:.1f} scope=single_tu_prebuilt_libs")
        if build.returncode != 0:
            print(build.stdout[-2000:], build.stderr[-2000:])
            return 1
        for name in sorted(ti.TEMPLATES):
            spec = ti.TEMPLATES[name]
            out = os.path.join(scratch, name)
            ti.instantiate(name, spec["version"], out)
            problems = ti.verify(out)
            if problems:
                print(f"FAIL {name} verify={problems}")
                failures.append(name)
                continue
            run = subprocess.run([runner, out, name],
                                 capture_output=True, text=True, timeout=120)
            line = (run.stdout + run.stderr).strip()
            print(f"{'PASS' if run.returncode == 0 else 'FAIL'} "
                  f"{name} exit={run.returncode} {line}")
            if run.returncode != 0:
                failures.append(name)
        # Negative control: tampered scene must fail named, not pass.
        bad = os.path.join(scratch, "modern_bad")
        shutil.copytree(os.path.join(scratch, "modern"), bad)
        with open(os.path.join(bad, "scenes", "main.wfscene"), "w",
                  encoding="utf-8") as fh:
            fh.write('{"format":"weftforge-scene","schema_version":99}\n')
        run = subprocess.run([runner, bad, "modern"],
                             capture_output=True, text=True, timeout=120)
        ok = run.returncode != 0 and "COND4_FAIL" in run.stdout
        print(f"{'PASS' if ok else 'FAIL'} negative_control "
              f"exit={run.returncode} {run.stdout.strip()}")
        if not ok:
            failures.append("negative_control")
    finally:
        shutil.rmtree(scratch, ignore_errors=True)
    print(f"COND4_SUMMARY templates={7 - len([f for f in failures if f != 'negative_control'])}/7 "
          f"failures={failures} TEMPLATE_VERIFIED=0/7 carrier=0/4 "
          f"READY=NONE REAL_GPU=NOT_VERIFIED")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
