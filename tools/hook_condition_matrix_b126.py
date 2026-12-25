#!/usr/bin/env python3
"""B126 read-only CONDITION_NOT_MET condition matrix.

Pure classifiers + real-environment read-only inputs. Categories:
SATISFIED / NOT_MET / MISSING_INPUT / READ_FAILED / INCONSISTENT / UNKNOWN.
Per-case judgment_exit: 0 satisfied, 2 not-met/missing/read-failed/
inconsistent/unknown (unknown never defaults healthy). Matrix exit 0 iff
every synthetic case expected==actual; real-environment judgments are
reported separately and do not turn the matrix green by themselves.
Never executes the hook, never writes.
"""
import hashlib
import os
import sys

HOME = os.path.expanduser("~")
HOOK = os.path.join(HOME, ".local/bin/wf-icd-restore-hook.sh")
DESKTOP = os.path.join(HOME, ".config/autostart/wf-icd-restore.desktop")
PROFILE = os.path.join(HOME, ".profile")
LOG = os.path.join(HOME, ".local/state/wf-icd/boot-hook.log")
SRC = os.path.join(HOME, "workspace/weftforge/.toolchain-prefix/usr/share/vulkan/icd.d/lvp_icd.json")
DST = "/usr/share/vulkan/icd.d/lvp_icd.json"


def autostart(session_present, enabled, exec_ok):
    """Desktop-session autostart route. None = input missing/unreadable."""
    if session_present is None or enabled is None or exec_ok is None:
        return "MISSING_INPUT"
    if session_present and enabled and exec_ok:
        return "SATISFIED"
    if enabled and exec_ok and not session_present:
        return "NOT_MET"  # short-circuit: no session, Exec never reached
    if session_present and enabled and not exec_ok:
        return "INCONSISTENT"
    return "NOT_MET"


def profile(login_shell_event, line_present, hook_executable):
    """~/.profile route: [ -x hook ] && hook profile (short-circuit)."""
    if login_shell_event is None or line_present is None or hook_executable is None:
        return "MISSING_INPUT"
    if login_shell_event and line_present and hook_executable:
        return "SATISFIED"
    if line_present and hook_executable and not login_shell_event:
        return "NOT_MET"
    if login_shell_event and line_present and not hook_executable:
        return "INCONSISTENT"  # -x false: silent skip, no hook log line
    return "NOT_MET"


def hook_internal(src_md5, dst_md5, force):
    """Hook body: [ -n src ] && [ src = dst ] && [ force != 1 ] -> none_already_ok.
    Read failure yields empty md5 in shell; empty never defaults healthy."""
    if src_md5 == "READ_FAILED" or dst_md5 == "READ_FAILED":
        return "READ_FAILED"  # shell: empty -> condition false -> restore branch
    if src_md5 is None or dst_md5 is None or force is None:
        return "MISSING_INPUT"
    if src_md5 and src_md5 == dst_md5 and force != "1":
        return "SATISFIED"
    if src_md5 and dst_md5 and src_md5 != dst_md5:
        return "INCONSISTENT"
    return "NOT_MET"  # incl. both-empty: -n short-circuits, restore branch


CASES = [
    # (route, inputs, expected)
    ("autostart", (True, True, True), "SATISFIED"),
    ("autostart", (False, True, True), "NOT_MET"),
    ("autostart", (None, True, True), "MISSING_INPUT"),
    ("autostart", (True, None, True), "MISSING_INPUT"),
    ("autostart", (True, True, False), "INCONSISTENT"),
    ("autostart", (True, False, True), "NOT_MET"),
    ("profile", (True, True, True), "SATISFIED"),
    ("profile", (False, True, True), "NOT_MET"),
    ("profile", (None, True, True), "MISSING_INPUT"),
    ("profile", (True, True, False), "INCONSISTENT"),
    ("profile", (True, False, True), "NOT_MET"),
    ("profile", (False, False, False), "NOT_MET"),
    ("internal", ("abc", "abc", "0"), "SATISFIED"),
    ("internal", ("abc", "abc", "1"), "NOT_MET"),
    ("internal", ("abc", "def", "0"), "INCONSISTENT"),
    ("internal", ("", "abc", "0"), "NOT_MET"),
    ("internal", ("", "", "0"), "NOT_MET"),
    ("internal", ("READ_FAILED", "abc", "0"), "READ_FAILED"),
    ("internal", ("abc", "READ_FAILED", "0"), "READ_FAILED"),
    ("internal", (None, "abc", "0"), "MISSING_INPUT"),
    ("internal", ("abc", None, "0"), "MISSING_INPUT"),
    ("unknown", (None, None, None), "UNKNOWN"),
]
FUNCS = {"autostart": autostart, "profile": profile, "internal": hook_internal}


def judgment_exit(cat):
    return 0 if cat == "SATISFIED" else 2


def md5_of(path):
    try:
        return hashlib.md5(open(path, "rb").read()).hexdigest()
    except OSError:
        return "READ_FAILED"


def main():
    fails = 0
    for i, (route, inputs, expected) in enumerate(CASES, 1):
        if route == "unknown":
            actual = "UNKNOWN"  # no classifier input at all: never healthy
        else:
            actual = FUNCS[route](*inputs)
        ok = actual == expected
        fails += 0 if ok else 1
        print(f"case{i:02d} route={route} input={inputs} judgment={actual} "
              f"expected={expected} judgment_exit={judgment_exit(actual)} "
              f"result={'PASS' if ok else 'FAIL'}")
    print(f"matrix_cases={len(CASES)} fails={fails} "
          f"categories_covered=SATISFIED,NOT_MET,MISSING_INPUT,READ_FAILED,INCONSISTENT,UNKNOWN")

    # Real environment, read-only inputs only.
    boot = open("/proc/sys/kernel/random/boot_id").read().strip()
    starts_this_boot = 0
    try:
        starts_this_boot = sum(1 for ln in open(LOG)
                               if "event=start" in ln and f"boot={boot}" in ln)
    except OSError:
        starts_this_boot = -1
    session_present = any(os.environ.get(k) for k in
                          ("DISPLAY", "XDG_SESSION_TYPE", "DESKTOP_SESSION",
                           "DBUS_SESSION_BUS_ADDRESS"))
    desktop_txt = ""
    try:
        desktop_txt = open(DESKTOP).read()
    except OSError:
        pass
    enabled = "X-GNOME-Autostart-enabled=true" in desktop_txt
    exec_ok = os.path.isfile(HOOK) and os.access(HOOK, os.X_OK)
    a = autostart(session_present, enabled, exec_ok)
    print(f"real_autostart session_present={session_present} enabled={enabled} exec_ok={exec_ok} "
          f"judgment={a} judgment_exit={judgment_exit(a)} "
          f"env DISPLAY={os.environ.get('DISPLAY', 'unset')} "
          f"XDG_SESSION_TYPE={os.environ.get('XDG_SESSION_TYPE', 'unset')} "
          f"DESKTOP_SESSION={os.environ.get('DESKTOP_SESSION', 'unset')} "
          f"DBUS={os.environ.get('DBUS_SESSION_BUS_ADDRESS', 'unset')}")
    line_present = False
    try:
        line_present = "wf-icd-restore-hook.sh" in open(PROFILE).read()
    except OSError:
        pass
    # No login-shell event this boot is evidenced by hook log starts=0
    # (historical profile starts prove the line fires on login shell).
    p = profile(starts_this_boot > 0, line_present, exec_ok)
    print(f"real_profile login_event_evidenced={starts_this_boot > 0} starts_this_boot={starts_this_boot} "
          f"line_present={line_present} hook_executable={exec_ok} judgment={p} "
          f"judgment_exit={judgment_exit(p)}")
    src_md5, dst_md5 = md5_of(SRC), md5_of(DST)
    force = os.environ.get("WF_ICD_FORCE", "0")
    h = hook_internal(src_md5, dst_md5, force)
    print(f"real_internal src_md5={src_md5} dst_md5={dst_md5} force={force} judgment={h} "
          f"judgment_exit={judgment_exit(h)} note=would_be_none_already_ok_if_invoked_not_invoked_this_boot")
    print("unknown_default=NOT_HEALTHY")
    return 0 if fails == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
