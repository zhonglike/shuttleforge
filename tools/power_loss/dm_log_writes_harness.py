#!/usr/bin/env python3
"""dm-log-writes power-loss harness (WF-M6-017, TD-M5-008-01).

Main-line method per docs/design/POWER_LOSS_EQUIVALENT_TEST_DESIGN.md:
record a real save transaction's block writes with the
dm-log-writes target, then replay every write prefix into
a fresh filesystem image and classify the surviving save
(complete-old / complete-new / named rejection) with the
wf_save_crash_child load oracle.

Modes:
  probe   Report environment capability as JSON. Exit 0
          always; "available": false carries named reasons
          (this VM: /dev/mapper/control mknod is not
          permitted, no kernel device-mapper channel).
  run     Execute the full record/replay/classify flow.
          Requires: dmsetup + dm-log-writes target, loop
          devices, mkfs.ext4, mount permission, the
          replay-log tool (log-writes userspace replay),
          and wf_save_crash_child. Writes an evidence
          directory with the write log, replay points,
          per-prefix image hashes, classifications,
          corruption locations (file-level diffs), and
          rollback hashes. Refuses to run (exit 3) when
          the probe is not clean -- no partial evidence is
          ever presented as dm-log-writes evidence.

Evidence chain (per WF-M6-BATCH4-REVIEW-001): every round
keeps the write log, replay points, image state hashes,
restart verification output, corruption locations,
pre/post-rollback hashes, and failure samples; summary
PASS alone is never the record.
"""

import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile


def run_cmd(argv, check=False, timeout=120):
    proc = subprocess.run(argv, capture_output=True, text=True, timeout=timeout)
    if check and proc.returncode != 0:
        raise RuntimeError(f"command failed: {' '.join(argv)}\n{proc.stdout}\n{proc.stderr}")
    return proc


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def probe():
    reasons = []
    record = {"kind": "dm-log-writes-probe", "available": False, "reasons": reasons}
    dmsetup = shutil.which("dmsetup")
    record["dmsetup"] = dmsetup
    if not dmsetup:
        reasons.append("dmsetup not installed")
        return record
    version = run_cmd([dmsetup, "version"])
    record["dmsetup_version_rc"] = version.returncode
    record["dmsetup_version_stderr"] = version.stderr.strip().splitlines()[:3]
    if version.returncode != 0:
        reasons.append("dmsetup cannot communicate with kernel device-mapper driver")
    if not os.path.exists("/dev/mapper/control"):
        mknodes = run_cmd([dmsetup, "mknodes"])
        record["mknodes_rc"] = mknodes.returncode
        record["mknodes_stderr"] = mknodes.stderr.strip().splitlines()[:3]
        if not os.path.exists("/dev/mapper/control"):
            reasons.append("/dev/mapper/control unavailable (mknod not permitted)")
    targets = run_cmd([dmsetup, "targets"])
    record["targets_rc"] = targets.returncode
    if targets.returncode == 0:
        record["log_writes_target"] = "log-writes" in targets.stdout
        if "log-writes" not in targets.stdout:
            reasons.append("dm-log-writes target not registered in kernel")
    else:
        record["log_writes_target"] = False
    record["loop_devices"] = sorted(
        p for p in (f"/dev/loop{i}" for i in range(8)) if os.path.exists(p)
    )
    if not record["loop_devices"]:
        reasons.append("no loop devices available")
    record["replay_log"] = shutil.which("replay-log")
    if not record["replay_log"]:
        reasons.append("replay-log tool (log-writes userspace replay) not installed")
    record["mkfs_ext4"] = shutil.which("mkfs.ext4")
    if not record["mkfs_ext4"]:
        reasons.append("mkfs.ext4 not installed")
    record["available"] = not reasons
    return record


def classify_with_child(child, save_dir):
    """Restart verification: fresh-process load oracle."""
    proc = run_cmd([child, save_dir, "load_only", "self", save_dir + ".marker"], timeout=180)
    out = proc.stdout.strip()
    if proc.returncode == 0 and "new" in out:
        return "new", proc.returncode, out
    if proc.returncode == 0 and "old" in out:
        return "old", proc.returncode, out
    if proc.returncode == 3:
        return "reject", proc.returncode, out
    return "mixed", proc.returncode, out


def file_manifest(root):
    manifest = {}
    for dirpath, _dirs, files in os.walk(root):
        for name in files:
            path = os.path.join(dirpath, name)
            manifest[os.path.relpath(path, root)] = sha256_file(path)
    return manifest


def corruption_locations(manifest, old_manifest, new_manifest):
    """Files whose content matches neither old nor new."""
    locations = []
    for path, digest in sorted(manifest.items()):
        if digest != old_manifest.get(path) and digest != new_manifest.get(path):
            locations.append(path)
    for path in sorted(set(old_manifest) | set(new_manifest)):
        if path not in manifest and path in new_manifest:
            locations.append(path + " (missing)")
    return locations


def do_run(args):
    record = probe()
    if not record["available"]:
        print(json.dumps(record, indent=2))
        print("REFUSED: dm-log-writes environment not capable; no evidence produced.",
              file=sys.stderr)
        return 3
    child = args.child
    if not os.path.isfile(child):
        print(f"REFUSED: crash child not found: {child}", file=sys.stderr)
        return 3
    evidence_dir = os.path.abspath(args.evidence_dir)
    os.makedirs(evidence_dir, exist_ok=True)
    with open(os.path.join(evidence_dir, "probe.json"), "w") as f:
        json.dump(record, f, indent=2)

    work = tempfile.mkdtemp(prefix="wf-dm-log-writes-")
    size_mb = args.size_mb
    backing = os.path.join(work, "backing.img")
    logdev = os.path.join(work, "log.img")
    run_cmd(["truncate", "-s", f"{size_mb}M", backing], check=True)
    run_cmd(["truncate", "-s", "64M", logdev], check=True)
    loop_backing = run_cmd(["losetup", "--find", "--show", backing], check=True).stdout.strip()
    loop_log = run_cmd(["losetup", "--find", "--show", logdev], check=True).stdout.strip()
    sectors = run_cmd(["blockdev", "--getsz", loop_backing], check=True).stdout.strip()
    dm_name = "wf-log-writes"
    created = False
    mount_point = os.path.join(work, "mnt")
    os.makedirs(mount_point)
    try:
        run_cmd(["dmsetup", "create", dm_name, "--table",
                 f"0 {sectors} log-writes {loop_backing} {loop_log}"], check=True)
        created = True
        dev = f"/dev/mapper/{dm_name}"
        run_cmd(["mkfs.ext4", "-q", "-F", dev], check=True)
        run_cmd(["mount", dev, mount_point], check=True)
        save_dir = os.path.join(mount_point, "save")
        os.makedirs(save_dir)
        # Old save (child 'none' completes the new-save
        # transaction; the old save is produced by the same
        # child flow the S8 harness uses: load + step + save.
        # The harness seeds it via a first control run on a
        # prebuilt old-save directory supplied by the caller.)
        if args.seed_dir:
            shutil.copytree(args.seed_dir, save_dir, dirs_exist_ok=True)
            run_cmd(["sync"], check=True)
        old_manifest = file_manifest(save_dir)
        run_cmd(["dmsetup", "message", dm_name, "0", "mark", "old-save"], check=True)
        # New save transaction under recording.
        proc = run_cmd([child, save_dir, "none", "self", save_dir + ".marker"], timeout=300)
        if proc.returncode != 0:
            raise RuntimeError(f"recorded save failed rc={proc.returncode}: {proc.stdout}")
        run_cmd(["sync"], check=True)
        run_cmd(["dmsetup", "message", dm_name, "0", "mark", "new-save"], check=True)
        new_manifest = file_manifest(save_dir)
        with open(os.path.join(evidence_dir, "old_manifest.json"), "w") as f:
            json.dump(old_manifest, f, indent=2)
        with open(os.path.join(evidence_dir, "new_manifest.json"), "w") as f:
            json.dump(new_manifest, f, indent=2)
        run_cmd(["umount", mount_point], check=True)
        run_cmd(["dmsetup", "remove", dm_name], check=True)
        created = False
        # Persist the write log itself as evidence.
        shutil.copyfile(logdev, os.path.join(evidence_dir, "write_log.img"))
        with open(os.path.join(evidence_dir, "write_log.sha256"), "w") as f:
            f.write(sha256_file(logdev) + "\n")

        # Replay every prefix. replay-log enumerates log
        # entries; --end-entry replays up to entry N into a
        # fresh copy of the backing image.
        entries = run_cmd(["replay-log", "--log", logdev, "--count"], check=True).stdout
        entry_count = int(entries.strip().split()[-1])
        results = []
        failures = []
        for entry in range(entry_count + 1):
            image = os.path.join(work, f"replay-{entry}.img")
            shutil.copyfile(backing, image)
            run_cmd(["replay-log", "--log", logdev, "--replay", image,
                     "--end-entry", str(entry)], check=True)
            image_hash = sha256_file(image)
            loop = run_cmd(["losetup", "--find", "--show", image], check=True).stdout.strip()
            try:
                run_cmd(["mount", "-o", "ro", loop, mount_point], check=True)
                replay_save = os.path.join(mount_point, "save")
                manifest = file_manifest(replay_save) if os.path.isdir(replay_save) else {}
                classification, rc, out = classify_with_child(child, replay_save)
                locations = corruption_locations(manifest, old_manifest, new_manifest)
                run_cmd(["umount", mount_point], check=True)
            finally:
                run_cmd(["losetup", "-d", loop])
            record_line = {
                "kind": "replay-point",
                "entry": entry,
                "image_sha256": image_hash,
                "classification": classification,
                "child_rc": rc,
                "child_stdout": out,
                "corruption_locations": locations,
                "files": manifest,
            }
            results.append(record_line)
            if classification == "mixed":
                failures.append(record_line)
                shutil.copyfile(image, os.path.join(evidence_dir, f"failure-{entry}.img"))
            os.unlink(image)
        with open(os.path.join(evidence_dir, "replay_results.jsonl"), "w") as f:
            for line in results:
                f.write(json.dumps(line) + "\n")
        summary = {
            "kind": "summary",
            "entries": entry_count,
            "old": sum(1 for r in results if r["classification"] == "old"),
            "new": sum(1 for r in results if r["classification"] == "new"),
            "reject": sum(1 for r in results if r["classification"] == "reject"),
            "mixed": len(failures),
            "g1_pass": not failures,
        }
        with open(os.path.join(evidence_dir, "summary.json"), "w") as f:
            json.dump(summary, f, indent=2)
        print(json.dumps(summary, indent=2))
        return 0 if not failures else 1
    finally:
        run_cmd(["umount", mount_point])
        if created:
            run_cmd(["dmsetup", "remove", dm_name])
        run_cmd(["losetup", "-d", loop_backing])
        run_cmd(["losetup", "-d", loop_log])
        shutil.rmtree(work, ignore_errors=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="mode", required=True)
    sub.add_parser("probe")
    run_parser = sub.add_parser("run")
    run_parser.add_argument("--child", required=True, help="path to wf_save_crash_child")
    run_parser.add_argument("--evidence-dir", required=True)
    run_parser.add_argument("--seed-dir", default="",
                            help="prebuilt old-save directory copied in before recording")
    run_parser.add_argument("--size-mb", type=int, default=256)
    args = parser.parse_args()
    if args.mode == "probe":
        print(json.dumps(probe(), indent=2))
        return 0
    return do_run(args)


if __name__ == "__main__":
    sys.exit(main())
