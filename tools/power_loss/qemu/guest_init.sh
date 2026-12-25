#!/bin/sh
# WEFTFORGE TD-M5-008-01-D guest harness (QEMU + dm-log-writes).
# Runs as init in a minimal initramfs. Emits WFEV-prefixed
# evidence lines on the serial console; the host captures them.
# Power-loss-observable states are flush/FUA boundaries:
# replay points = every flush boundary + every FUA + marks +
# final entry. Unflushed intermediate states cannot survive
# power loss on a device honoring FLUSH/FUA; sector-level
# tears of unflushed writes are covered by method C
# (tests/test_power_loss_equivalent.cpp) at the FS seam.

export PATH=/bin:/sbin:/usr/bin:/usr/sbin
mount -t proc proc /proc
mount -t sysfs sysfs /sys
mount -t devtmpfs devtmpfs /dev
mount -t tmpfs tmpfs /tmp -o size=512M
mkdir -p /mnt /mnt2

ev() { echo "WFEV $*"; }
fail() { ev "FATAL $*"; poweroff -f; }

insmod /dm-log-writes.ko || fail "insmod dm-log-writes"
sleep 1
[ -b /dev/vda ] || fail "no vda"
[ -b /dev/vdb ] || fail "no vdb"
SECTORS=$(blockdev --getsz /dev/vda)
ev "setup sectors=$SECTORS kernel=$(uname -r)"

dmsetup create wf --table "0 $SECTORS log-writes /dev/vda /dev/vdb" || fail "dmsetup create"
mkdir -p /dev/mapper
dmsetup mknodes 2>/dev/null
if [ ! -b /dev/mapper/wf ]; then
  # devtmpfs exposes the dm device as /dev/dm-N; link it.
  for d in /dev/dm-*; do [ -b "$d" ] && ln -sf "$d" /dev/mapper/wf; done
fi
[ -b /dev/mapper/wf ] || fail "no mapper node"
mkfs.ext4 -q -F /dev/mapper/wf || fail "mkfs"
mount /dev/mapper/wf /mnt || fail "mount"
mkdir -p /mnt/save

manifest() {
  (cd /mnt/save && find . -type f | sort | while read f; do
     sha256sum "$f"
   done)
}

# Old save (seed generator writes the canonical old state).
/wf_save_seed /mnt/save > /tmp/old_run.txt 2>&1
rc=$?
ev "old_save rc=$rc out=$(cat /tmp/old_run.txt | tr '\n' ' ')"
[ $rc -eq 0 ] || fail "old save"
sync
dmsetup message wf 0 mark old-save || fail "mark old"
manifest > /tmp/old_manifest.txt
ev "old_manifest_begin"; cat /tmp/old_manifest.txt | while read l; do ev "old_file $l"; done; ev "old_manifest_end"

# New save transaction under recording.
/wf_save_crash_child /mnt/save none self /tmp/marker2.txt > /tmp/new_run.txt 2>&1
rc=$?
ev "new_save rc=$rc out=$(cat /tmp/new_run.txt | tr '\n' ' ')"
[ $rc -eq 0 ] || fail "new save"
sync
dmsetup message wf 0 mark new-save || fail "mark new"
manifest > /tmp/new_manifest.txt
ev "new_manifest_begin"; cat /tmp/new_manifest.txt | while read l; do ev "new_file $l"; done; ev "new_manifest_end"

umount /mnt || fail "umount"
dmsetup remove wf || fail "dm remove"

ENTRIES=$(replay-log --log /dev/vdb --num-entries)
ev "log_entries=$ENTRIES"
LOGHASH=$(sha256sum /dev/vdb | cut -d' ' -f1)
ev "log_sha256=$LOGHASH"

# Enumerate flush + FUA boundary points.
POINTS=""
cur=0
while :; do
  nxt=$(replay-log --log /dev/vdb --find --next-flush --start-entry $cur 2>/dev/null)
  [ -z "$nxt" ] && break
  POINTS="$POINTS flush:$nxt"
  cur=$((nxt + 1))
  [ $cur -ge $ENTRIES ] && break
done
cur=0
while :; do
  nxt=$(replay-log --log /dev/vdb --find --next-fua --start-entry $cur 2>/dev/null)
  [ -z "$nxt" ] && break
  POINTS="$POINTS fua:$nxt"
  cur=$((nxt + 1))
  [ $cur -ge $ENTRIES ] && break
done
OLD_MARK=$(replay-log --log /dev/vdb --find --end-mark old-save 2>/dev/null)
NEW_MARK=$(replay-log --log /dev/vdb --find --end-mark new-save 2>/dev/null)
ev "marks old=$OLD_MARK new=$NEW_MARK"
POINTS="$POINTS mark-old:$OLD_MARK mark-new:$NEW_MARK final:$ENTRIES"
ev "points=$POINTS"

classify() {
  # $1 = limit, $2 = label
  limit=$1; label=$2
  dd if=/dev/zero of=/tmp/replay.img bs=1M count=128 2>/dev/null
  replay-log --log /dev/vdb --replay /tmp/replay.img --limit $limit 2>/tmp/replay_err.txt
  rc=$?
  if [ $rc -ne 0 ]; then ev "point label=$label limit=$limit replay_rc=$rc err=$(cat /tmp/replay_err.txt | tr '\n' ' ')"; return; fi
  IHASH=$(sha256sum /tmp/replay.img | cut -d' ' -f1)
  losetup /dev/loop0 /tmp/replay.img 2>/tmp/losetup_err.txt
  lrc=$?
  if [ $lrc -ne 0 ]; then
    ev "point label=$label limit=$limit losetup_rc=$lrc err=$(cat /tmp/losetup_err.txt | tr '\n' ' ')"
    return
  fi
  LOOP=/dev/loop0
  mount -t ext4 -o ro $LOOP /mnt2 2>/tmp/mount_err.txt
  mrc=$?
  if [ $mrc -ne 0 ]; then
    # Read-only mount can refuse a dirty journal; retry rw
    # (journal recovery is what a real reboot would do).
    mount -t ext4 $LOOP /mnt2 2>>/tmp/mount_err.txt
    mrc=$?
  fi
  if [ $mrc -ne 0 ]; then
    ev "point label=$label limit=$limit image_sha256=$IHASH classification=mount-reject mount_err=$(cat /tmp/mount_err.txt | tr '\n' ' ')"
    losetup -d $LOOP; return
  fi
  if [ -d /mnt2/save ]; then
    (cd /mnt2/save && find . -type f | sort | while read f; do sha256sum "$f"; done) > /tmp/replay_manifest.txt
    /wf_save_crash_child /mnt2/save load_only self /tmp/replay.marker > /tmp/load_out.txt 2>&1
    crc=$?
    out=$(cat /tmp/load_out.txt | tr '\n' ' ')
    if [ $crc -eq 0 ] && echo "$out" | grep -q new; then cls=new
    elif [ $crc -eq 0 ] && echo "$out" | grep -q old; then cls=old
    elif [ $crc -eq 3 ]; then cls=reject
    else cls=mixed; fi
  else
    cls=reject; crc=-1; out="no-save-dir"; : > /tmp/replay_manifest.txt
  fi
  ev "point label=$label limit=$limit image_sha256=$IHASH classification=$cls child_rc=$crc child_out=$out"
  cat /tmp/replay_manifest.txt | while read l; do ev "point_file label=$label $l"; done
  umount /mnt2
  losetup -d $LOOP
}

for p in $POINTS; do
  label=$(echo $p | cut -d: -f1)
  limit=$(echo $p | cut -d: -f2)
  # --limit counts entries from start; boundary entry index N
  # means replay N+1 entries to include the boundary write.
  classify $((limit + 1)) $label
done

# Rollback drill: on the final image, zero one 512B sector of
# the newest chunk content file; load must stay old-or-reject,
# never mixed.
dd if=/dev/zero of=/tmp/replay.img bs=1M count=128 2>/dev/null
replay-log --log /dev/vdb --replay /tmp/replay.img --limit $ENTRIES
losetup /dev/loop0 /tmp/replay.img || fail "rollback losetup"
LOOP=/dev/loop0
mount -t ext4 $LOOP /mnt2 || fail "rollback mount"
TARGET=$(find /mnt2/save -type f -name "*.wfchunk" | sort | head -1)
[ -z "$TARGET" ] && TARGET=$(find /mnt2/save -type f | sort | tail -1)
ev "rollback_target=$TARGET"
dd if=/dev/zero of=$TARGET bs=512 count=1 conv=notrunc 2>/dev/null
sync
/wf_save_crash_child /mnt2/save load_only self /tmp/rb.marker > /tmp/rb_out.txt 2>&1
rc=$?
ev "rollback_drill rc=$rc out=$(cat /tmp/rb_out.txt | tr '\n' ' ')"
umount /mnt2
losetup -d $LOOP

ev "done"
poweroff -f
