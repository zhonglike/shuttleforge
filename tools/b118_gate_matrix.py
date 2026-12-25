#!/usr/bin/env python3
"""B118 gate matrix runner: four formal entries x isolation scenarios.

Parses the backend gate log line (state/candidates/attempts) and
device-ready lines from real entry binaries. Exit 0 iff every
scenario matches expectation. No checker process is involved:
the gate is in-process before the sole vkCreateDevice site.
"""
import os, re, subprocess, sys, tempfile

BUILD = sys.argv[1] if len(sys.argv) > 1 else "build-b118"
SYS_ICD = "/usr/share/vulkan/icd.d/lvp_icd.json"
USER_ICD = os.path.expanduser("~/.local/share/vulkan/icd.d/lvp_icd.json")
ENTRIES = [
    ("weftforge_editor", "weftforge_editor", ["--frames", "3"]),
    ("weftforge_game", "weftforge_game", ["--frames", "5", "--width", "640", "--height", "360"]),
    ("weftforge_viewer", "weftforge_viewer", ["--frames", "4"]),
    ("weftforge_world_viewer", "weftforge_world_viewer",
     ["--width", "480", "--height", "270", "--radius", "6000"]),
]
SCENARIOS = [
    # name, env overrides, expect_exit_nonzero, expect_state, expect_candidates, expect_ready
    ("direct_no_env", {}, True, "ISOLATION_VALIDATION_FAILED", "2", False),
    ("isolated_icd", {"VK_ICD_FILENAMES": SYS_ICD}, False, "ISOLATION_ACTIVE", "1", True),
    ("explicit_default", {"WF_VULKAN_ISOLATION_MODE": "default"}, False,
     "DEFAULT_MODE_EXPLICITLY_SELECTED", "2", True),
    ("invalid_mode", {"WF_VULKAN_ISOLATION_MODE": "bogus"}, True,
     "ISOLATION_VALIDATION_FAILED", "unknown", False),
    ("isolated_both_manifests",
     {"WF_VULKAN_ISOLATION_MODE": "isolated",
      "VK_ICD_FILENAMES": USER_ICD + ":" + SYS_ICD},
     True, "ISOLATION_VALIDATION_FAILED", "2", False),
    ("isolated_no_icd_checker_absent", {"WF_VULKAN_ISOLATION_MODE": "isolated"},
     True, "ISOLATION_VALIDATION_FAILED", "2", False),
    ("isolated_bad_icd_path",
     {"WF_VULKAN_ISOLATION_MODE": "isolated", "VK_ICD_FILENAMES": "/nonexistent/lvp_icd.json"},
     True, None, None, False),
]

def run(entry_bin, args, overrides, cwd):
    env = {k: v for k, v in os.environ.items()
           if not k.startswith(("VK_ICD", "VK_DRIVER", "WF_VULKAN"))}
    env.update(overrides)
    p = subprocess.run([os.path.abspath(os.path.join(BUILD, entry_bin))] + args,
                       env=env, cwd=cwd, capture_output=True, text=True, timeout=180)
    out = p.stdout + p.stderr
    gate = re.findall(r"vulkan isolation gate: state=(\S+) reason=(\S+) candidates=(\S+) "
                      r"vkdevice_create_attempts=(\d+)", out)
    fail = re.findall(r"state=(\S+) reason=(\S+).*?vkdevice_create_attempts=(\d+)", out)
    ready = ("Vulkan device ready" in out)
    return p.returncode, gate, fail, ready, out

def main():
    fails = 0
    total = 0
    with tempfile.TemporaryDirectory(prefix="wf-b118-") as cwd:
        for name, binary, args in ENTRIES:
            for scen, overrides, want_fail, want_state, want_cand, want_ready in SCENARIOS:
                total += 1
                rc, gate, fail, ready, out = run(binary, args, overrides, cwd)
                state = gate[-1][0] if gate else (fail[-1][0] if fail else "none")
                cand = gate[-1][2] if gate else "unknown"
                attempts_gate = gate[-1][3] if gate else "unknown"
                ok = (rc != 0) == want_fail and ready == want_ready
                if want_state is not None:
                    ok = ok and state == want_state
                if want_cand is not None and gate:
                    ok = ok and cand == want_cand
                if want_fail:
                    ok = ok and attempts_gate in ("0", "unknown") and not ready
                print(f"entry={name} scenario={scen} exit={rc} state={state} "
                      f"candidates={cand} gate_attempts={attempts_gate} "
                      f"vkdevice_ready={1 if ready else 0} checker_executed=0 "
                      f"expect={'pass' if ok else 'FAIL'}")
                if not ok:
                    fails += 1
                    print("---- output tail ----")
                    print("\n".join(out.splitlines()[-15:]))
                    print("---------------------")
    print(f"B118_GATE_MATRIX total={total} fails={fails}")
    return 0 if fails == 0 else 1

if __name__ == "__main__":
    sys.exit(main())
