#!/usr/bin/env python3
"""WF M7 B125 read-only CROSS_BOOT evidence probe (fail-closed).

NEVER writes, restores or repairs anything. Exit 0 ONLY when every
checked item is fully valid: system+user (+extra) manifests exist as
regular readable files, parse as ICD JSON with required fields,
library_path resolves to an existing file, optional expected md5
matches, manifests do not conflict (api_version / library basename),
file identity is stable across the check, hook file present, and
loader enumeration succeeds per-manifest and in default mode while
the none-mode negative control fails. Any missing/bad/changed/
unjudgeable state exits 2 with a named branch; unexpected probe
errors exit 1 with traceback on stderr (never swallowed).
Read-only check passing is NOT cross-boot persistence verification.
"""
import argparse, hashlib, json, os, stat, subprocess, sys, time, traceback

LIB_DIRS = ["/usr/lib/x86_64-linux-gnu", "/usr/lib64", "/usr/lib",
            "/lib/x86_64-linux-gnu", "/lib64", "/lib"]

def resolve_library(lib, manifest_dir):
    if os.path.isabs(lib):
        return lib if os.path.isfile(lib) else None
    for d in [manifest_dir] + LIB_DIRS:
        p = os.path.join(d, lib)
        if os.path.isfile(p):
            return p
    return None

def validate_manifest(label, path, expect_md5, recheck_delay_ms):
    """Return (ok, branch, info dict). Prints named state lines."""
    info = {}
    try:
        st1 = os.stat(path)
    except FileNotFoundError:
        print(f"{label}_present=0 {label}_path={path} {label}_state=MISSING")
        return False, "MISSING", info
    except OSError as e:
        print(f"{label}_path={path} {label}_state=STAT_FAILED "
              f"error={type(e).__name__}:{e}")
        return False, "STAT_FAILED", info
    if not stat.S_ISREG(st1.st_mode):
        kind = ("DIR" if stat.S_ISDIR(st1.st_mode) else
                "FIFO" if stat.S_ISFIFO(st1.st_mode) else "OTHER")
        print(f"{label}_present=0 {label}_path={path} "
              f"{label}_state=NOT_REGULAR_FILE kind={kind}")
        return False, "NOT_REGULAR_FILE", info
    try:
        with open(path, "rb") as f:
            data = f.read()
    except PermissionError as e:
        print(f"{label}_path={path} {label}_state=UNREADABLE_PERMISSION "
              f"error={type(e).__name__}:{e}")
        return False, "UNREADABLE_PERMISSION", info
    except OSError as e:
        print(f"{label}_path={path} {label}_state=READ_FAILED "
              f"error={type(e).__name__}:{e}")
        return False, "READ_FAILED", info
    if recheck_delay_ms:
        time.sleep(recheck_delay_ms / 1000.0)
    try:
        st2 = os.stat(path)
        with open(path, "rb") as f:
            data2 = f.read()
    except OSError as e:
        print(f"{label}_path={path} {label}_state=CHANGED_DURING_CHECK "
              f"error={type(e).__name__}:{e}")
        return False, "CHANGED_DURING_CHECK", info
    if (st1.st_ino, st1.st_size, st1.st_mtime_ns) != \
       (st2.st_ino, st2.st_size, st2.st_mtime_ns) or data != data2:
        print(f"{label}_path={path} {label}_state=CHANGED_DURING_CHECK")
        return False, "CHANGED_DURING_CHECK", info
    md5 = hashlib.md5(data).hexdigest()
    print(f"{label}_present=1 {label}_path={path} {label}_size={len(data)} "
          f"{label}_md5={md5} {label}_mtime={int(st1.st_mtime)}")
    if len(data) == 0:
        print(f"{label}_state=EMPTY")
        return False, "EMPTY", info
    if expect_md5 and md5 != expect_md5:
        print(f"{label}_state=DIGEST_MISMATCH expected_md5={expect_md5}")
        return False, "DIGEST_MISMATCH", info
    try:
        doc = json.loads(data.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as e:
        print(f"{label}_state=INVALID_JSON error={type(e).__name__}:{e}")
        return False, "INVALID_JSON", info
    if not isinstance(doc, dict) or not isinstance(doc.get("ICD"), dict):
        print(f"{label}_state=MISSING_FIELD field=ICD")
        return False, "MISSING_FIELD", info
    icd = doc["ICD"]
    for field in ("library_path", "api_version"):
        if field not in icd:
            print(f"{label}_state=MISSING_FIELD field=ICD.{field}")
            return False, "MISSING_FIELD", info
        if not isinstance(icd[field], str) or not icd[field]:
            print(f"{label}_state=INVALID_FIELD field=ICD.{field} "
                  f"value_type={type(icd[field]).__name__}")
            return False, "INVALID_FIELD", info
    if "file_format_version" not in doc:
        print(f"{label}_state=MISSING_FIELD field=file_format_version")
        return False, "MISSING_FIELD", info
    lib = resolve_library(icd["library_path"],
                          os.path.dirname(os.path.abspath(path)))
    if lib is None:
        print(f"{label}_state=LIBRARY_MISSING "
              f"library_path={icd['library_path']}")
        return False, "LIBRARY_MISSING", info
    info = {"api_version": icd["api_version"],
            "library_basename": os.path.basename(icd["library_path"]),
            "library_resolved": lib, "md5": md5}
    print(f"{label}_state=VALID api_version={icd['api_version']} "
          f"library_resolved={lib}")
    return True, "VALID", info

def enumerate_devices(icd_env):
    """Return (vkCreateInstance result, device count); raise on error."""
    code = (
        "import ctypes,sys\n"
        "vk=ctypes.CDLL('libvulkan.so.1')\n"
        "class A(ctypes.Structure):\n"
        " _fields_=[('s',ctypes.c_uint32),('p',ctypes.c_void_p),('a',ctypes.c_char_p),"
        "('av',ctypes.c_uint32),('e',ctypes.c_char_p),('ev',ctypes.c_uint32),('api',ctypes.c_uint32)]\n"
        "class C(ctypes.Structure):\n"
        " _fields_=[('s',ctypes.c_uint32),('p',ctypes.c_void_p),('f',ctypes.c_uint32),"
        "('a',ctypes.c_void_p),('nl',ctypes.c_uint32),('pl',ctypes.c_void_p),"
        "('ne',ctypes.c_uint32),('pe',ctypes.c_void_p)]\n"
        "app=A(0,None,b'wf-cross-boot-probe',1,b'wf',1,1<<22)\n"
        "ci=C(1,None,0,ctypes.cast(ctypes.byref(app),ctypes.c_void_p),0,None,0,None)\n"
        "inst=ctypes.c_void_p()\n"
        "r=vk.vkCreateInstance(ctypes.byref(ci),None,ctypes.byref(inst))\n"
        "n=ctypes.c_uint32(0)\n"
        "if r==0:\n"
        " vk.vkEnumeratePhysicalDevices(inst,ctypes.byref(n),None)\n"
        " vk.vkDestroyInstance(inst,None)\n"
        "print(f'{r} {n.value}')\n")
    env = dict(os.environ)
    env.pop("VK_ICD_FILENAMES", None); env.pop("VK_DRIVER_FILES", None)
    if icd_env is not None:
        env["VK_ICD_FILENAMES"] = icd_env
    out = subprocess.run([sys.executable, "-c", code], env=env,
                         capture_output=True, text=True, timeout=30)
    if out.returncode != 0:
        raise RuntimeError(f"enumerate_child_exit={out.returncode} "
                           f"stderr={out.stderr.strip()}")
    r, n = out.stdout.strip().split()
    return int(r), int(n)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--system-icd", default="/usr/share/vulkan/icd.d/lvp_icd.json")
    ap.add_argument("--user-icd", default=os.path.expanduser(
        "~/.local/share/vulkan/icd.d/lvp_icd.json"))
    ap.add_argument("--extra-icd", action="append", default=[])
    ap.add_argument("--expect-system-md5", default=None)
    ap.add_argument("--expect-user-md5", default=None)
    ap.add_argument("--hook", default=os.path.expanduser(
        "~/.local/bin/wf-icd-restore-hook.sh"))
    ap.add_argument("--hook-log", default=os.path.expanduser(
        "~/.local/state/wf-icd/boot-hook.log"))
    ap.add_argument("--recheck-delay-ms", type=int, default=0,
                    help="test hook: delay before stability recheck")
    a = ap.parse_args()
    failures = []
    print(f"probe_utc={time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime())}")
    try:
        boot = open("/proc/sys/kernel/random/boot_id").read().strip()
        print(f"boot_id={boot}")
    except OSError as e:
        boot = "unknown"
        print(f"boot_id_state=UNREADABLE error={type(e).__name__}:{e}")
        failures.append("BOOT_ID_UNREADABLE")
    checks = [("system_icd", a.system_icd, a.expect_system_md5),
              ("user_icd", a.user_icd, a.expect_user_md5)]
    checks += [(f"extra_icd_{i}", p, None)
               for i, p in enumerate(a.extra_icd)]
    infos = {}
    for label, path, expect in checks:
        ok, branch, info = validate_manifest(label, path, expect,
                                             a.recheck_delay_ms)
        if ok:
            infos[label] = info
        else:
            failures.append(f"{label}:{branch}")
    # multi-manifest conflict: differing api_version or library basename
    sigs = {(i["api_version"], i["library_basename"])
            for i in infos.values()}
    if len(sigs) > 1:
        print(f"manifest_conflict=1 signatures={sorted(sigs)}")
        failures.append("MANIFEST_CONFLICT")
    else:
        print(f"manifest_conflict=0 valid_manifests={len(infos)}")
    if os.path.isfile(a.hook):
        print(f"hook_present=1 hook_path={a.hook}")
    else:
        print(f"hook_present=0 hook_path={a.hook} hook_state=MISSING")
        failures.append("hook:MISSING")
    hook_runs_this_boot = 0
    try:
        with open(a.hook_log) as f:
            hook_runs_this_boot = sum(1 for ln in f if f"boot={boot}" in ln
                                      and "event=start" in ln)
    except OSError:
        print("hook_log_state=MISSING")
    print(f"hook_runs_this_boot={hook_runs_this_boot}")
    enum_specs = [("default", None, True),
                  ("system_only", a.system_icd, True),
                  ("user_only", a.user_icd, True),
                  ("none", "/nonexistent-wf.json", False)]
    enum_specs += [(f"extra_{i}_only", p, True)
                   for i, p in enumerate(a.extra_icd)]
    for label, env, must_succeed in enum_specs:
        try:
            r, n = enumerate_devices(env)
        except Exception as e:
            print(f"enumerate_{label}: error={type(e).__name__}:{e}")
            failures.append(f"enumerate_{label}:ERROR")
            continue
        print(f"enumerate_{label}: vkCreateInstance={r} devices={n}")
        if must_succeed and not (r == 0 and n >= 1):
            failures.append(f"enumerate_{label}:FAILED r={r} devices={n}")
        if not must_succeed and r == 0 and n >= 1:
            failures.append(f"enumerate_{label}:UNEXPECTED_SUCCESS")
    if failures:
        print("cross_boot_state=FAIL_CLOSED_NOT_REPAIRED "
              f"failures={';'.join(failures)}")
        return 2
    print("cross_boot_state=READ_ONLY_CHECK_VALID_NOT_PERSISTENCE_VERIFIED")
    return 0

if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception:
        traceback.print_exc()
        print("cross_boot_state=PROBE_INTERNAL_ERROR", file=sys.stderr)
        sys.exit(1)
