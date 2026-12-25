#!/usr/bin/env python3
"""B9-04 CTest temp-directory governance.

Root cause (batch8): /tmp is a 512M tmpfs; test temp dirs
(wf_* prefixes from make_temp_directory) leaked ~1729 dirs,
filling tmpfs and failing Shipping packaging with ENOSPC
inside repeat_stability. This tool provides:

  capacity   report free/total + wf_* usage of a temp root
  cleanup    isolated cleanup: only wf_* directories under
             the given root, older than --min-age-minutes;
             dry-run unless --apply. Never touches other
             names, symlinks, or paths outside the root.
  preflight  packaging space precheck: fail (exit 2) with a
             named reason when free space < required bytes
             (default: estimate = source tree size x factor)
  classify   classify a log/text snippet: ENOSPC_ENV
             (environment capacity) vs TEST_FAILURE vs
             UNKNOWN, so env reds are not read as product
             regressions and product reds are not excused.

Exit codes: 0 ok, 2 preflight/capacity gate failed,
3 usage/io error. No deletion without --apply.
"""
import argparse
import os
import shutil
import sys
import time

WF_PREFIX = "wf_"


def wf_dirs(root):
    out = []
    try:
        names = os.listdir(root)
    except OSError as e:
        raise SystemExit(f"io_error: list {root}: {e}")
    for name in names:
        if not name.startswith(WF_PREFIX):
            continue
        path = os.path.join(root, name)
        if os.path.islink(path) or not os.path.isdir(path):
            continue
        out.append(path)
    return sorted(out)


def dir_size(path):
    total = 0
    for base, _dirs, files in os.walk(path):
        for f in files:
            try:
                total += os.path.getsize(os.path.join(base, f))
            except OSError:
                pass
    return total


def cmd_capacity(args):
    usage = shutil.disk_usage(args.root)
    dirs = wf_dirs(args.root)
    wf_bytes = sum(dir_size(d) for d in dirs)
    print(f"root={args.root} total={usage.total} used={usage.used} "
          f"free={usage.free} free_pct={100.0*usage.free/usage.total:.1f}")
    print(f"wf_dirs={len(dirs)} wf_bytes={wf_bytes}")
    if usage.free < args.min_free_bytes:
        print(f"CAPACITY_GATE_FAIL free={usage.free} "
              f"required>={args.min_free_bytes}")
        return 2
    print("CAPACITY_OK")
    return 0


def cmd_cleanup(args):
    root = os.path.realpath(args.root)
    now = time.time()
    removed = kept = freed = 0
    for path in wf_dirs(root):
        real = os.path.realpath(path)
        # Isolation: must stay directly under the root.
        if os.path.dirname(real) != root:
            print(f"skip_outside_root {path}")
            kept += 1
            continue
        age_min = (now - os.path.getmtime(real)) / 60.0
        if age_min < args.min_age_minutes:
            kept += 1
            continue
        size = dir_size(real)
        if args.apply:
            shutil.rmtree(real, ignore_errors=True)
            if os.path.exists(real):
                print(f"remove_failed {real}")
                kept += 1
                continue
        removed += 1
        freed += size
        print(f"{'removed' if args.apply else 'would_remove'} "
              f"{real} bytes={size} age_min={age_min:.1f}")
    print(f"cleanup apply={args.apply} removed={removed} "
          f"kept={kept} freed_bytes={freed}")
    return 0


def cmd_preflight(args):
    required = args.required_bytes
    if required <= 0 and args.source:
        required = int(dir_size(args.source) * args.factor)
    usage = shutil.disk_usage(args.root)
    print(f"preflight root={args.root} free={usage.free} "
          f"required={required}")
    if usage.free < required:
        print("PREFLIGHT_FAIL reason=insufficient_space "
              "action=run temp_governance cleanup or free space; "
              "do not start packaging")
        return 2
    print("PREFLIGHT_OK")
    return 0


def classify_text(text):
    low = text.lower()
    enospc = ("no space left on device" in low or "enospc" in low
              or "errno 28" in low)
    if enospc:
        return "ENOSPC_ENV"
    if "failed" in low or "error" in low:
        return "TEST_FAILURE"
    return "UNKNOWN"


def cmd_classify(args):
    text = sys.stdin.read() if args.file == "-" else \
        open(args.file, errors="replace").read()
    print(classify_text(text))
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("capacity")
    p.add_argument("--root", default="/tmp")
    p.add_argument("--min-free-bytes", type=int, default=64 * 1024 * 1024)
    p.set_defaults(fn=cmd_capacity)
    p = sub.add_parser("cleanup")
    p.add_argument("--root", default="/tmp")
    p.add_argument("--min-age-minutes", type=float, default=60.0)
    p.add_argument("--apply", action="store_true")
    p.set_defaults(fn=cmd_cleanup)
    p = sub.add_parser("preflight")
    p.add_argument("--root", default="/tmp")
    p.add_argument("--required-bytes", type=int, default=0)
    p.add_argument("--source", default="")
    p.add_argument("--factor", type=float, default=2.0)
    p.set_defaults(fn=cmd_preflight)
    p = sub.add_parser("classify")
    p.add_argument("file")
    p.set_defaults(fn=cmd_classify)
    args = ap.parse_args()
    return args.fn(args)


if __name__ == "__main__":
    sys.exit(main())
