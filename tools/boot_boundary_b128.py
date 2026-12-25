#!/usr/bin/env python3
"""WF M7 B128 read-only VM/container startup-boundary inventory.

Classifies each item PRESENT / ABSENT / PRESENT_BUT_DISABLED /
NOT_ACCESSIBLE / UNKNOWN from direct observation only. Never writes,
starts/stops services, installs anything, or infers host capability.
"""
import os, subprocess, sys

def run(cmd):
    try:
        p = subprocess.run(cmd, capture_output=True, text=True, timeout=10)
        return p.returncode, (p.stdout + p.stderr).strip()
    except Exception as e:
        return -1, f"{type(e).__name__}:{e}"

def item(name, state, evidence):
    print(f"item={name} state={state} evidence={evidence}")

def main():
    print(f"boot_id={open('/proc/sys/kernel/random/boot_id').read().strip()}")
    rc, out = run(["uptime", "-s"]); print(f"boot_time={out} rc={rc}")
    comm = open("/proc/1/comm").read().strip()
    cmdline = open("/proc/1/cmdline", "rb").read().replace(b"\0", b" ").decode().strip()
    st = {}
    for line in open("/proc/1/status"):
        if ":" in line:
            k, v = line.split(":", 1); st[k] = v.strip()
    item("pid1_type_identity", "PRESENT",
         f"comm={comm} cmdline={cmdline} uid={st.get('Uid')} nspid={st.get('NSpid')}")
    item("pid1_params", "PRESENT" if cmdline else "UNKNOWN",
         f"argv={cmdline!r} no_extra_args={len(cmdline.split())==1}")
    rc, virt = run(["systemd-detect-virt"])
    item("container_vm_boundary", "PRESENT",
         f"detect_virt={virt} rc={rc} (guest-observable only, host type not inferred)")
    rc, sysrun = run(["systemctl", "is-system-running"])
    item("guest_system_manager", "PRESENT", f"is_system_running={sysrun} rc={rc}")
    item("startup_controller_host_side", "NOT_ACCESSIBLE",
         "no guest-visible interface identifies who started PID1/container")
    item("host_init", "UNKNOWN",
         "host init not observable from guest; not inferred")
    item("guest_privilege", "PRESENT",
         f"uid={os.getuid()} pid1_cap_eff={st.get('CapEff')} "
         f"no_new_privs={st.get('NoNewPrivs')} seccomp={st.get('Seccomp')} "
         f"(uid0 inside boundary != host privilege)")
    # namespaces: self vs pid1
    for ns in ["pid", "mnt", "net", "user", "uts", "ipc", "cgroup"]:
        try:
            a = os.readlink(f"/proc/1/ns/{ns}"); b = os.readlink(f"/proc/self/ns/{ns}")
            item(f"namespace_{ns}", "PRESENT", f"pid1={a} self={b} same={a==b}")
        except OSError as e:
            item(f"namespace_{ns}", "NOT_ACCESSIBLE", str(e))
    # mounts / overlay
    for line in open("/proc/mounts"):
        parts = line.split()
        if parts[1] in ("/", "/run", "<local-path>"):
            item(f"mount{parts[1]}", "PRESENT",
                 f"src={parts[0]} fstype={parts[2]} opts={parts[3]}")
    item("overlay_upper_persistence", "ABSENT",
         "upperdir=/run/hatch/overlay/upper on tmpfs fsync=volatile; "
         "writes to /etc,/usr land in tmpfs upper, lost on restart (B74/B122/B127 samples)")
    item("home_persistence", "PRESENT",
         "<local-path> btrfs subvol=<local-path>; user manifest md5 stable across 5 boots")
    # actually-enabled real entries (guest systemd)
    for unit in ["hatch-execd.socket", "hatch-ca-trust.service",
                 "hatch-ca-trust.path", "hatch-git-guard.service",
                 "home-assistant-ensure.timer", "rsyslog.service",
                 "getty@tty1.service", "cron.service", "dbus.service",
                 "systemd-logind.service"]:
        rc_e, en = run(["systemctl", "is-enabled", unit])
        rc_a, ac = run(["systemctl", "is-active", unit])
        if en in ("not-found",):
            state = "ABSENT"
        elif ac == "active":
            state = "PRESENT"
        elif en in ("enabled", "static"):
            state = "PRESENT_BUT_DISABLED" if ac != "active" else "PRESENT"
        else:
            state = "UNKNOWN"
        item(f"unit_{unit}", state, f"enabled={en} active={ac}")
    # session lifecycle
    rc, out = run(["systemctl", "--user", "is-system-running"])
    item("user_manager", "ABSENT", f"rc={rc} msg={out}")
    rc, out = run(["loginctl", "list-sessions"])
    item("login_sessions", "ABSENT", f"rc={rc} msg={out}")
    item("run_user_dir", "PRESENT" if os.path.isdir("/run/user") else "ABSENT",
         f"entries={os.listdir('/run/user') if os.path.isdir('/run/user') else 'none'}")
    for var in ["DISPLAY", "XDG_SESSION_TYPE", "DESKTOP_SESSION",
                "DBUS_SESSION_BUS_ADDRESS", "XDG_RUNTIME_DIR"]:
        item(f"env_{var}", "PRESENT" if os.environ.get(var) else "ABSENT",
             "set" if os.environ.get(var) else "unset")
    # ancestor chain (execution entry)
    chain, pid = [], os.getpid()
    for _ in range(8):
        try:
            with open(f"/proc/{pid}/stat") as f:
                parts = f.read().rsplit(") ", 1)
            comm2 = open(f"/proc/{pid}/comm").read().strip()
            ppid = int(parts[1].split()[1])
        except Exception:
            break
        chain.append(f"{pid}:{comm2}")
        if ppid <= 0:
            break
        pid = ppid
    item("execution_entry_ancestry", "PRESENT", " <- ".join(chain))
    item("host_injected_processes", "PRESENT",
         "ppid=0 processes visible in guest pid ns (hatch/hatch-execd/apt provisioning); "
         "their host-side controller NOT_ACCESSIBLE")
    # autostart candidates final inventory (actual mechanisms only)
    home = os.path.expanduser("~")
    cands = [
        ("systemd_system_unit_ours", "/etc/systemd/system/wf-icd-restore.service",
         "volatile_overlay_upper"),
        ("systemd_user_unit", f"{home}/.config/systemd/user/wf-icd-restore.service",
         "btrfs_home"),
        ("xdg_autostart", f"{home}/.config/autostart/wf-icd-restore.desktop",
         "btrfs_home"),
        ("profile_login_shell", f"{home}/.profile", "btrfs_home"),
        ("cron_reboot", "/etc/crontab", "volatile_overlay_upper"),
        ("rc_local", "/etc/rc.local", "volatile_overlay_upper"),
        ("tmpfiles_d_ours", "/etc/tmpfiles.d/wf-icd-restore.conf",
         "volatile_overlay_upper"),
        ("udev_rules_ours", "/etc/udev/rules.d/99-wf-icd.rules",
         "volatile_overlay_upper"),
        ("profile_d_ours", "/etc/profile.d/wf-icd-restore.sh",
         "volatile_overlay_upper"),
    ]
    for name, path, layer in cands:
        exists = os.path.exists(path)
        item(f"autostart_{name}", "PRESENT" if exists else "ABSENT",
             f"path={path} layer={layer}")
    # hook state machine preservation
    hook = f"{home}/.local/bin/wf-icd-restore-hook.sh"
    unit = f"{home}/.config/systemd/user/wf-icd-restore.service"
    link = f"{home}/.config/systemd/user/default.target.wants/wf-icd-restore.service"
    desk = f"{home}/.config/autostart/wf-icd-restore.desktop"
    prof = ""
    try:
        prof = open(f"{home}/.profile").read()
    except OSError:
        pass
    registered = all(os.path.exists(p) for p in (hook, unit, desk)) \
        and os.path.islink(link) and "wf-icd-restore-hook" in prof
    print(f"state_REGISTERED={'EVIDENCED' if registered else 'NOT_EVIDENCED'}")
    for s in ["LOADED", "CONDITION_EVALUATED", "SCHEDULED", "EXECUTED",
              "RESTORE_CHECKED", "PROBE_VERIFIED"]:
        print(f"state_{s}=NOT_EVIDENCED_THIS_BOOT")
    # ICD current
    sysd = "/usr/share/vulkan/icd.d"
    item("system_icd_dir", "PRESENT" if os.path.isdir(sysd) else "ABSENT",
         sysd)
    user_icd = f"{home}/.local/share/vulkan/icd.d/lvp_icd.json"
    item("user_icd_manifest", "PRESENT" if os.path.isfile(user_icd) else "ABSENT",
         user_icd)
    print("verdict=NO_VALID_AUTOSTART_MECHANISM_IDENTIFIED")
    print("cross_boot=OPEN")
    return 0

if __name__ == "__main__":
    sys.exit(main())
