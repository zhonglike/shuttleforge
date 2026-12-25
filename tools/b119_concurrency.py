#!/usr/bin/env python3
"""B119 concurrency boundary rerun: isolated + explicit-default +
direct-reject viewer instances concurrently, per-process records."""
import os, subprocess, sys, tempfile

BUILD = sys.argv[1] if len(sys.argv) > 1 else "build-b118"
SYS_ICD = "/usr/share/vulkan/icd.d/lvp_icd.json"
ROUNDS = 5

def base_env():
    return {k: v for k, v in os.environ.items()
            if not k.startswith(("VK_ICD", "VK_DRIVER", "WF_VULKAN"))}

def main():
    planned = started = ok = rejected = terminated = 0
    with tempfile.TemporaryDirectory(prefix="wf-b119-") as cwd:
        for rnd in range(1, ROUNDS + 1):
            specs = [("iso0", {"VK_ICD_FILENAMES": SYS_ICD}, 0),
                     ("iso1", {"VK_ICD_FILENAMES": SYS_ICD}, 0),
                     ("default", {"WF_VULKAN_ISOLATION_MODE": "default"}, 0),
                     ("direct_reject", {}, 1)]
            procs = []
            for name, over, _ in specs:
                planned += 1
                env = base_env(); env.update(over)
                p = subprocess.Popen(
                    [os.path.abspath(os.path.join(BUILD, "weftforge_viewer")),
                     "--frames", "4"], env=env, cwd=cwd,
                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
                started += 1
                procs.append((name, p))
            for name, p in procs:
                out, _ = p.communicate(timeout=180)
                state = "none"
                for line in out.splitlines():
                    if "isolation gate: state=" in line:
                        state = line.split("state=")[1].split()[0]
                if p.returncode == 0:
                    ok += 1
                elif p.returncode == 1 and name == "direct_reject":
                    rejected += 1
                else:
                    terminated += 1
                print(f"round={rnd} name={name} pid={p.pid} exit={p.returncode} state={state}")
            # sibling default after round: must still see candidates=2
            env = base_env(); env["WF_VULKAN_ISOLATION_MODE"] = "default"
            p = subprocess.run([os.path.abspath(os.path.join(BUILD, "weftforge_viewer")),
                                "--frames", "2"], env=env, cwd=cwd,
                               capture_output=True, text=True, timeout=180)
            cand = "unknown"
            for line in (p.stdout + p.stderr).splitlines():
                if "candidates=" in line:
                    cand = line.split("candidates=")[1].split()[0]
            print(f"round={rnd} post_sibling_default exit={p.returncode} candidates={cand}")
    print(f"B119_CONCURRENCY rounds={ROUNDS} planned={planned} started={started} "
          f"init_ok={ok} rejected={rejected} terminated={terminated}")
    print(f"parent_env_vk_icd={'set' if 'VK_ICD_FILENAMES' in os.environ else 'unset'}")
    return 0 if terminated == 0 else 1

if __name__ == "__main__":
    sys.exit(main())
