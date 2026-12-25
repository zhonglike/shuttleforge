#!/usr/bin/env python3
"""B125 fail-closed matrix for tools/icd_cross_boot_probe.py.
Each case records expected/actual exit, branch, stdout, stderr and
whether it was a false success. Exit 0 only if every case matches."""
import json, os, shutil, subprocess, sys, tempfile, threading, time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PROBE = os.path.join(ROOT, "tools/icd_cross_boot_probe.py")
VALID = {"ICD": {"api_version": "1.4.318",
                 "library_path": "libvulkan_lvp.so"},
         "file_format_version": "1.0.1"}

def run(args, user=None, probe=PROBE):
    env = dict(os.environ)
    p = subprocess.run([sys.executable, probe] + args,
                       capture_output=True, text=True, timeout=120,
                       user=user, env=env)
    return p.returncode, p.stdout, p.stderr

def main():
    tmp = tempfile.mkdtemp(prefix="b125probe-")
    os.chmod(tmp, 0o755)
    def w(name, content, mode=0o644):
        p = os.path.join(tmp, name)
        with open(p, "w") as f:
            f.write(content)
        os.chmod(p, mode)
        return p
    valid_sys = "/usr/share/vulkan/icd.d/lvp_icd.json"
    cases = []  # name, args, expected_exit, branch_substr, user, setup
    cases.append(("valid_complete", [], 0,
                  "READ_ONLY_CHECK_VALID", None, None))
    cases.append(("missing", ["--system-icd", tmp + "/nope.json"], 2,
                  "system_icd_state=MISSING", None, None))
    cases.append(("empty", ["--system-icd", w("empty.json", "")], 2,
                  "system_icd_state=EMPTY", None, None))
    full = json.dumps(VALID)
    cases.append(("truncated",
                  ["--system-icd", w("trunc.json", full[:len(full)//2])],
                  2, "system_icd_state=INVALID_JSON", None, None))
    bad = os.path.join(ROOT, "docs/evidence/m7_batch125/inputs/bad.json")
    cases.append(("invalid_format_original_bad",
                  ["--system-icd", bad], 2,
                  "system_icd_state=INVALID_JSON", None, None))
    cases.append(("field_missing",
                  ["--system-icd", w("nofield.json", json.dumps(
                      {"ICD": {"api_version": "1.4.318"},
                       "file_format_version": "1.0.1"}))],
                  2, "MISSING_FIELD field=ICD.library_path", None, None))
    cases.append(("invalid_field_type",
                  ["--system-icd", w("badtype.json", json.dumps(
                      {"ICD": {"api_version": "1.4.318",
                               "library_path": 42},
                       "file_format_version": "1.0.1"}))],
                  2, "INVALID_FIELD field=ICD.library_path", None, None))
    os.mkdir(tmp + "/adir")
    cases.append(("path_wrong_object_dir",
                  ["--system-icd", tmp + "/adir"], 2,
                  "NOT_REGULAR_FILE kind=DIR", None, None))
    os.mkfifo(tmp + "/afifo")
    cases.append(("path_wrong_object_fifo",
                  ["--system-icd", tmp + "/afifo"], 2,
                  "NOT_REGULAR_FILE kind=FIFO", None, None))
    noperm = w("noperm.json", full, mode=0o000)
    cases.append(("permission_denied_as_nobody",
                  ["--system-icd", noperm], 2,
                  "UNREADABLE_PERMISSION", 65534, None))
    link = tmp + "/readfail.json"
    os.symlink("/proc/self/mem", link)
    cases.append(("read_failed", ["--system-icd", link], 2,
                  "system_icd_state=READ_FAILED", None, None))
    cases.append(("digest_mismatch",
                  ["--expect-system-md5", "0" * 32], 2,
                  "DIGEST_MISMATCH", None, None))
    conflict = w("conflict.json", json.dumps(
        {"ICD": {"api_version": "1.0.0",
                 "library_path": "/usr/lib/x86_64-linux-gnu/"
                                 "libvulkan_lvp.so"},
         "file_format_version": "1.0.1"}))
    cases.append(("multi_manifest_conflict",
                  ["--extra-icd", conflict], 2,
                  "manifest_conflict=1", None, None))
    dead = os.path.join(ROOT,
                        "docs/evidence/m7_batch125/inputs/deadlib.json")
    cases.append(("dead_library_original", ["--system-icd", dead], 2,
                  "LIBRARY_MISSING", None, None))
    cases.append(("hook_missing",
                  ["--hook", tmp + "/nohook.sh"], 2,
                  "hook_state=MISSING", None, None))
    changing = w("changing.json", full)
    def swap():
        time.sleep(0.3)
        with open(changing, "w") as f:
            f.write(json.dumps({**VALID, "file_format_version": "1.0.0"}))
    cases.append(("changed_during_check",
                  ["--system-icd", changing,
                   "--recheck-delay-ms", "900"], 2,
                  "CHANGED_DURING_CHECK", None, swap))

    results = []
    for name, args, exp_exit, branch, user, setup in cases:
        if setup:
            threading.Thread(target=setup, daemon=True).start()
        probe = PROBE
        if user is not None:  # nobody cannot traverse $HOME
            probe = os.path.join(tmp, "probe_copy.py")
            shutil.copy(PROBE, probe); os.chmod(probe, 0o644)
        code, out, err = run(args, user=user, probe=probe)
        branch_ok = branch in out
        false_success = (code == 0 and exp_exit != 0)
        ok = (code == exp_exit and branch_ok and not false_success)
        results.append(ok)
        print(f"== case {name} args={args} user={user}")
        print(f"expected_exit={exp_exit} actual_exit={code} "
              f"expected_branch={branch} branch_found={int(branch_ok)} "
              f"false_success={int(false_success)} result="
              f"{'PASS' if ok else 'FAIL'}")
        print("--stdout--"); print(out, end="")
        print("--stderr--"); print(err, end="")
    print(f"matrix_total={len(results)} matrix_pass={sum(results)} "
          f"matrix_fail={len(results)-sum(results)}")
    return 0 if all(results) else 1

if __name__ == "__main__":
    sys.exit(main())
