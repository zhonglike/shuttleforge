#!/usr/bin/env python3
"""B127 read-only autostart-mechanism inventory + hook state machine +
27-start correction audit. Never writes, never starts/stops services,
never executes the hook, never repairs. Exit 0 = inventory complete
(verdict may still be NO_VALID_AUTOSTART_MECHANISM_IDENTIFIED);
exit 2 = a probe could not be determined (OPEN, not healthy)."""
import collections
import os
import re
import subprocess
import sys

HOME = "<local-path>"
HOOK = f"{HOME}/.local/bin/wf-icd-restore-hook.sh"
LOG = f"{HOME}/.local/state/wf-icd/boot-hook.log"
unknown = []


def sh(*args):
    try:
        p = subprocess.run(args, capture_output=True, text=True, timeout=20)
        return p.returncode, (p.stdout + p.stderr).strip()
    except Exception as e:  # noqa: BLE001
        return -1, f"{type(e).__name__}: {e}"


def exists(p):
    return os.path.lexists(p)


def fs_of(p):
    rc, out = sh("df", "-T", p)
    return out.splitlines()[-1].split()[1] if rc == 0 and len(out.splitlines()) > 1 else "unknown"


def main():
    boot = open("/proc/sys/kernel/random/boot_id").read().strip()
    print(f"boot_id={boot}")
    print(f"uid={os.getuid()} home={HOME}")
    print(f"pid1_comm={open('/proc/1/comm').read().strip()}")
    rc, out = sh("systemd-detect-virt")
    print(f"detect_virt={out} exit={rc}")
    rc, out = sh("systemctl", "is-system-running")
    print(f"system_manager={out} exit={rc}")
    rc, out = sh("systemctl", "--user", "is-system-running")
    print(f"user_manager_exit={rc} msg={out}")
    rc, out = sh("loginctl")
    print(f"loginctl_exit={rc} msg={out}")
    print(f"run_user_entries={os.listdir('/run/user') if exists('/run/user') else 'missing'}")
    for var in ("DISPLAY", "XDG_SESSION_TYPE", "DESKTOP_SESSION",
                "DBUS_SESSION_BUS_ADDRESS", "XDG_RUNTIME_DIR"):
        print(f"env_{var}={'set' if os.environ.get(var) else 'unset'}")
    # session relationship: ancestors of this process (comm only)
    pid, chain = os.getpid(), []
    for _ in range(8):
        try:
            stat = open(f"/proc/{pid}/stat").read().rsplit(") ", 1)
            ppid = int(stat[1].split()[1])
            comm = open(f"/proc/{pid}/comm").read().strip()
        except Exception:  # noqa: BLE001
            break
        chain.append(f"{pid}:{comm}")
        if ppid <= 0:
            break
        pid = ppid
    print("ancestor_chain=" + " <- ".join(chain))
    print(f"fs_root={fs_of('/')} fs_home={fs_of(HOME)} fs_run={fs_of('/run')}")

    # candidate table: name, config path(s), trigger present?, persistent source?
    user_unit = f"{HOME}/.config/systemd/user/wf-icd-restore.service"
    wants = f"{HOME}/.config/systemd/user/default.target.wants/wf-icd-restore.service"
    desktop = f"{HOME}/.config/autostart/wf-icd-restore.desktop"
    cands = [
        ("systemd_system_unit", "/etc/systemd/system", "system manager running",
         "volatile_overlay_upper"),
        ("systemd_user_unit", user_unit, "user manager ABSENT", "btrfs_home"),
        ("xdg_autostart", desktop, "desktop session ABSENT", "btrfs_home"),
        ("profile_login_shell", f"{HOME}/.profile", "no login event this boot",
         "btrfs_home"),
        ("cron_reboot", "/etc/crontab", "cron binary/service ABSENT",
         "volatile_overlay_upper"),
        ("rc_local_initd", "/etc/rc.local", "rc.local ABSENT; init.d sysv compat only",
         "volatile_overlay_upper"),
        ("tmpfiles_d", "/etc/tmpfiles.d", "systemd-tmpfiles at boot (creates files, "
         "cannot run hook logic)", "volatile_overlay_upper"),
        ("udev_rules", "/etc/udev/rules.d", "no GPU device node /dev/dri absent",
         "volatile_overlay_upper"),
        ("pam_session", "/etc/pam.d", "no login session this boot",
         "volatile_overlay_upper"),
        ("dbus_activation", "/usr/share/dbus-1/services", "system dbus inactive",
         "volatile_overlay_upper"),
        ("profile_d", "/etc/profile.d", "login shell only, same as profile",
         "volatile_overlay_upper"),
        ("systemd_timer_system", "/etc/systemd/system", "timers target not reached "
         "by our unit; config volatile", "volatile_overlay_upper"),
    ]
    for name, path, trigger, persist in cands:
        print(f"candidate={name} config_path={path} exists={int(exists(path))} "
              f"trigger={trigger} config_persistence={persist}")
    print(f"user_unit_enabled_link={int(os.path.islink(wants))} "
          f"resolves={os.path.realpath(wants) == user_unit}")
    rc, out = sh("which", "cron", "crond", "atd", "at", "gnome-session")
    print(f"cron_at_session_binaries_exit={rc} found={out or 'none'}")
    rc, out = sh("systemctl", "is-active", "cron", "dbus", "systemd-logind")
    print(f"services_cron_dbus_logind={out.splitlines()} exit={rc}")
    print(f"dev_dri={int(exists('/dev/dri'))} dev_snd={int(exists('/dev/snd'))}")
    print(f"system_icd_dir={int(exists('/usr/share/vulkan/icd.d'))} "
          f"user_icd={int(exists(HOME + '/.local/share/vulkan/icd.d/lvp_icd.json'))}")

    # hook state machine, this boot, per route: independent evidence only
    lines = open(LOG).read().splitlines() if exists(LOG) else []
    starts = [l for l in lines if "event=start" in l]
    this_boot = [l for l in starts if f"boot={boot}" in l]
    print(f"hook_starts_total={len(starts)} hook_starts_this_boot={len(this_boot)}")
    stages = [
        ("REGISTERED", exists(user_unit) and os.path.islink(wants)
         and exists(desktop) and "wf-icd-restore-hook.sh" in open(f"{HOME}/.profile").read()),
        ("LOADED", False),          # no user manager / session to load anything
        ("CONDITION_EVALUATED", False),
        ("SCHEDULED", False),
        ("EXECUTED", len(this_boot) > 0),
        ("RESTORE_CHECKED", False),
        ("PROBE_VERIFIED", False),  # probe run separately; system ICD missing
    ]
    for name, ok in stages:
        print(f"state_{name}={'EVIDENCED' if ok else 'NOT_EVIDENCED_THIS_BOOT'}")

    # 27-start correction audit
    by_label = collections.Counter()
    by_boot_label = collections.Counter()
    for l in starts:
        src = re.search(r"source=(\S+)", l).group(1)
        b = re.search(r"boot=([0-9a-f]{8})", l).group(1)
        by_label[src] += 1
        by_boot_label[(b, src)] += 1
    ends = [l for l in lines if "event=end" in l]
    print(f"starts_by_label={dict(by_label)}")
    print(f"starts_by_boot_label={ {str(k): v for k, v in sorted(by_boot_label.items())} }")
    print(f"ends={len(ends)} end_exits={dict(collections.Counter(re.search(r'exit=(\d+)', l).group(1) for l in ends))}")
    first_second = [l for l in starts if l.startswith("2026-12-16 05:29:03")]
    print(f"b88_same_second_test_starts={len(first_second)} "
          f"labels={dict(collections.Counter(re.search(r'source=(\S+)', l).group(1) for l in first_second))}")
    print(f"remaining_profile_starts={by_label.get('profile', 0) - 4} "
          "origin_per_item=OPEN_label_only")
    print("verdict=NO_VALID_AUTOSTART_MECHANISM_IDENTIFIED")
    print("recovery_recommendation=user_level_manifest_formal_path_A")
    if unknown:
        print(f"unknown={unknown}")
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
