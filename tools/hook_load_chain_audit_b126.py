#!/usr/bin/env python3
"""B126 read-only NOT_LOADED load-chain audit for wf-icd-restore hook.

Static/read-only only: parses config files, checks enable symlink, exec
path/permissions, dependencies/stage, whether a systemd user manager
instance exists to read the unit, bus query result, and log evidence.
Never starts/stops services, never executes the hook, never writes.
File existence is NOT treated as loaded. Unknown -> OPEN, exit 2.
Exit 0 = audit chain complete and root cause IDENTIFIED (not "healthy").
"""
import configparser
import os
import subprocess
import sys

HOME = os.path.expanduser("~")
UNIT = os.path.join(HOME, ".config/systemd/user/wf-icd-restore.service")
WANTS = os.path.join(HOME, ".config/systemd/user/default.target.wants/wf-icd-restore.service")
HOOK = os.path.join(HOME, ".local/bin/wf-icd-restore-hook.sh")
LOG = os.path.join(HOME, ".local/state/wf-icd/boot-hook.log")
RESTORE = os.path.join(HOME, "workspace/weftforge/tools/icd_restore.sh")
SRC = os.path.join(HOME, "workspace/weftforge/.toolchain-prefix/usr/share/vulkan/icd.d/lvp_icd.json")
DST = "/usr/share/vulkan/icd.d/lvp_icd.json"


def boot_id():
    try:
        return open("/proc/sys/kernel/random/boot_id").read().strip()
    except OSError:
        return "unknown"


def user_manager_processes():
    found = []
    for pid in os.listdir("/proc"):
        if not pid.isdigit():
            continue
        try:
            raw = open(f"/proc/{pid}/cmdline", "rb").read()
        except OSError:
            continue
        args = [a.decode(errors="replace") for a in raw.split(b"\0") if a]
        if args and os.path.basename(args[0]) == "systemd" and "--user" in args:
            found.append((pid, " ".join(args)))
    return found


def main():
    links = []
    print(f"boot_id={boot_id()}")
    print(f"uid={os.getuid()} home={HOME}")

    # 1. config exists + valid parse + required keys
    cfg = configparser.ConfigParser(interpolation=None)
    cfg.optionxform = str
    parse_ok = False
    keys = {}
    try:
        with open(UNIT) as fh:
            cfg.read_file(fh)
        for sec in ("Unit", "Service", "Install"):
            for k, v in cfg.items(sec):
                keys[f"{sec}.{k}"] = v
        parse_ok = (
            keys.get("Service.Type") == "oneshot"
            and keys.get("Install.WantedBy") == "default.target"
            and keys.get("Service.ExecStart", "").startswith(HOOK)
        )
    except (OSError, configparser.Error) as exc:
        print(f"config_parse_error={type(exc).__name__}:{exc}")
    print(f"link1_config_exists={int(os.path.isfile(UNIT))} parse_valid={int(parse_ok)}")
    for k in sorted(keys):
        print(f"  unit_key {k}={keys[k]}")
    cond_keys = [k for k in keys if "Condition" in k or "Assert" in k]
    print(f"  unit_condition_keys={cond_keys} (empty=no condition gate in unit)")
    links.append(("config_valid", parse_ok))

    # 2. enabled: wants symlink resolves to the unit
    is_link = os.path.islink(WANTS)
    target = os.readlink(WANTS) if is_link else "none"
    resolved = os.path.realpath(WANTS) if is_link else "none"
    enabled = is_link and resolved == os.path.realpath(UNIT) and os.path.isfile(resolved)
    print(f"link2_enabled_symlink={int(is_link)} target={target} resolved={resolved} enabled={int(enabled)}")
    links.append(("enabled", enabled))

    # 3. referenced path + permissions (owner uid context)
    hook_exec = os.path.isfile(HOOK) and os.access(HOOK, os.X_OK)
    shebang = ""
    try:
        shebang = open(HOOK).readline().strip()
    except OSError as exc:
        print(f"hook_read_error={exc}")
    st = os.stat(HOOK) if os.path.exists(HOOK) else None
    print(f"link3_hook_exists={int(os.path.isfile(HOOK))} executable={int(hook_exec)} "
          f"mode={oct(st.st_mode & 0o777) if st else 'none'} owner_uid={st.st_uid if st else 'none'} shebang={shebang}")
    print(f"  restore_script_exists={int(os.path.isfile(RESTORE))} src_manifest_exists={int(os.path.isfile(SRC))} dst_manifest_exists={int(os.path.isfile(DST))}")
    links.append(("exec_path_permission", hook_exec and shebang == "#!/usr/bin/env bash"))

    # 4. dependencies / stage
    deps = {k: v for k, v in keys.items() if any(t in k for t in ("After", "Before", "Requires", "Wants", "WantedBy"))}
    print(f"link4_dependencies={deps}")
    print("  stage=user-manager default.target transaction (not system boot, not pre-login); "
          "After=default.target is ordering only, no Requires/Wants hard dependency")

    # 5. startup manager present? does it read the unit? (existence != loaded)
    mgr = user_manager_processes()
    run_user = f"/run/user/{os.getuid()}"
    print(f"link5_user_manager_processes={mgr}")
    print(f"  run_user_dir={run_user} exists={int(os.path.isdir(run_user))} "
          f"XDG_RUNTIME_DIR={os.environ.get('XDG_RUNTIME_DIR', 'unset')}")
    q = subprocess.run(["systemctl", "--user", "show", "wf-icd-restore.service"],
                       capture_output=True, text=True, timeout=15)
    print(f"  systemctl_user_show_exit={q.returncode} stderr={q.stderr.strip()!r} stdout={q.stdout.strip()[:200]!r}")
    manager_absent = (not mgr) and not os.path.isdir(run_user) and q.returncode != 0
    print(f"  manager_absent={int(manager_absent)}")
    links.append(("manager_absent_evidence", manager_absent))

    # 6. parse-failure-skip / log evidence chain
    starts_total = starts_this_boot = 0
    sources = {}
    try:
        for line in open(LOG):
            if "event=start" in line:
                starts_total += 1
                if f"boot={boot_id()}" in line:
                    starts_this_boot += 1
                for tok in line.split():
                    if tok.startswith("source="):
                        sources[tok[7:]] = sources.get(tok[7:], 0) + 1
    except OSError as exc:
        print(f"hook_log_read_error={exc}")
    print(f"link6_hook_log_starts_total={starts_total} starts_this_boot={starts_this_boot} sources={sources}")
    print("  manager_load_log=missing (no user manager => no load/parse event could occur this boot; "
          "parse-failure-skip excluded as cause by absence of the parser, not by a parse-success record)")

    chain_ok = all(v for _, v in links)
    for name, v in links:
        print(f"chain_link {name}={'OK' if v else 'OPEN'}")
    if chain_ok and starts_this_boot == 0:
        print("NOT_LOADED_ROOT_CAUSE=IDENTIFIED_NO_USER_MANAGER_INSTANCE")
        print("meaning=config valid + enabled + exec path OK, but no systemd user manager "
              "instance exists in this environment to read/load the unit; file existence != loaded")
        print("health=NOT_HEALTHY_TRIGGER_ABSENT")
        return 0
    print("NOT_LOADED_ROOT_CAUSE=OPEN")
    print("health=UNKNOWN_NOT_DEFAULT_HEALTHY")
    return 2


if __name__ == "__main__":
    sys.exit(main())
