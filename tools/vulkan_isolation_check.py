#!/usr/bin/env python3
"""B115 prototype: WEFTFORGE process-scoped Vulkan isolation validator.

Design candidate only (not merged into formal RHI/launcher). Fail-closed:
never reports ISOLATION_ACTIVE unless a probe subprocess under the exact
child environment enumerates exactly the expected device count.
States: ISOLATION_ACTIVE / ISOLATION_UNAVAILABLE /
ISOLATION_VALIDATION_FAILED / DEFAULT_MODE_EXPLICITLY_SELECTED.
Exit 0 only for ACTIVE or explicit DEFAULT; 2 otherwise.
"""
import argparse, os, subprocess, sys

def probe(probe_bin, env):
    p = subprocess.run([probe_bin], env=env, capture_output=True, text=True, timeout=60)
    devices = None
    create = None
    for line in p.stdout.splitlines():
        if line.startswith("devices="):
            devices = int(line.split("=", 1)[1])
        if line.startswith("vkCreateInstance="):
            create = int(line.split("=", 1)[1])
    return p.returncode, create, devices, p.stdout.strip().splitlines()[:2]

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--probe", required=True)
    ap.add_argument("--manifest", default="/usr/share/vulkan/icd.d/lvp_icd.json")
    ap.add_argument("--expect-devices", type=int, default=1)
    ap.add_argument("--mode", choices=["isolated", "default"], default="isolated")
    ap.add_argument("--inherit-env", action="store_true",
                    help="use current environment as-is instead of setting VK_ICD_FILENAMES")
    a = ap.parse_args()
    env = dict(os.environ)
    for k in list(env):
        if k.startswith(("VK_ICD", "VK_DRIVER")):
            del env[k]
    if a.mode == "default":
        rc, create, devices, head = probe(a.probe, env)
        print(f"state=DEFAULT_MODE_EXPLICITLY_SELECTED vkCreateInstance={create} devices={devices} probe_exit={rc}")
        return 0 if create == 0 else 2
    if a.inherit_env:
        env = dict(os.environ)
        cfg = env.get("VK_ICD_FILENAMES", "")
    else:
        cfg = a.manifest
        env["VK_ICD_FILENAMES"] = cfg
    if not cfg:
        rc, create, devices, head = probe(a.probe, env)
        print(f"state=ISOLATION_VALIDATION_FAILED reason=config_missing vkCreateInstance={create} devices={devices} probe_exit={rc}")
        return 2
    if not os.path.isfile(cfg.split(":")[0]):
        rc, create, devices, head = probe(a.probe, env)
        print(f"state=ISOLATION_UNAVAILABLE reason=manifest_missing path={cfg} vkCreateInstance={create} devices={devices} probe_exit={rc}")
        return 2
    rc, create, devices, head = probe(a.probe, env)
    if create != 0 or devices is None:
        print(f"state=ISOLATION_UNAVAILABLE reason=instance_create_failed vkCreateInstance={create} devices={devices} probe_exit={rc}")
        return 2
    if devices != a.expect_devices:
        print(f"state=ISOLATION_VALIDATION_FAILED reason=device_count_mismatch expected={a.expect_devices} devices={devices} probe_exit={rc}")
        return 2
    print(f"state=ISOLATION_ACTIVE manifest={cfg} vkCreateInstance={create} devices={devices} probe_exit={rc}")
    return 0

if __name__ == "__main__":
    sys.exit(main())
