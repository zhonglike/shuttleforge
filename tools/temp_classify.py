#!/usr/bin/env python3
"""Legacy temp-dir classification (B11-02) — READ ONLY.

Classifies /tmp wf* entries left by pre-B10-02 runs into:
  active            open fd held by a live process
                    (mtime age alone never proves
                    activity: VM/tmpfs resets make all
                    legacy entries look young)
  orphan_candidate  wf_* directory, no open fd, mtime
                    older than 24h (disposal still needs
                    explicit authorization; this tool
                    never deletes)
  unknown           everything else (files, symlinks,
                    1-24h old, unreadable)

Usage: temp_classify.py [root]   (default /tmp)
"""
import os
import sys
import time


def open_paths():
    paths = set()
    for pid in os.listdir("/proc"):
        if not pid.isdigit():
            continue
        fd_dir = f"/proc/{pid}/fd"
        try:
            fds = os.listdir(fd_dir)
        except OSError:
            continue
        for fd in fds:
            try:
                target = os.readlink(os.path.join(fd_dir, fd))
            except OSError:
                continue
            paths.add(target)
    return paths


def dir_size(path):
    total = 0
    for root, _dirs, files in os.walk(path):
        for name in files:
            try:
                total += os.lstat(os.path.join(root, name)).st_size
            except OSError:
                pass
    return total


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else "/tmp"
    now = time.time()
    held = open_paths()
    classes = {"active": [], "orphan_candidate": [], "unknown": []}
    for name in sorted(os.listdir(root)):
        if not name.startswith("wf"):
            continue
        path = os.path.join(root, name)
        try:
            st = os.lstat(path)
        except OSError:
            classes["unknown"].append((name, 0, -1))
            continue
        age_h = (now - st.st_mtime) / 3600.0
        is_dir = os.path.isdir(path) and not os.path.islink(path)
        size = dir_size(path) if is_dir else st.st_size
        in_use = any(p == path or p.startswith(path + "/") for p in held)
        if in_use:
            cls = "active"
        elif is_dir and name.startswith("wf_") and age_h > 24.0:
            cls = "orphan_candidate"
        else:
            cls = "unknown"
        classes[cls].append((name, size, age_h))
    total = sum(len(v) for v in classes.values())
    print(f"temp_classify root={root} total_wf_entries={total} "
          f"[read-only, nothing deleted]")
    for cls, items in classes.items():
        size = sum(s for _n, s, _a in items)
        ages = [a for _n, _s, a in items if a >= 0]
        age_txt = (f"age_h min={min(ages):.1f} max={max(ages):.1f}"
                   if ages else "age_h n/a")
        print(f"{cls}: count={len(items)} bytes={size} {age_txt}")
        for name, s, a in items[:5]:
            print(f"  sample {name} bytes={s} age_h={a:.1f}")
    print("disposal: orphan_candidate still requires explicit "
          "authorization (bulk delete is owner-reserved); "
          "active/unknown must not be touched")
    return 0


if __name__ == "__main__":
    sys.exit(main())
