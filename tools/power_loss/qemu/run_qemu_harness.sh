#!/bin/bash
# Builds the TD-M5-008-01-D QEMU guest initramfs and runs the
# dm-log-writes harness. Host requirements: qemu-system-x86_64,
# linux-image-generic (guest kernel 6.8), busybox-static, lvm2,
# e2fsprogs, replay-log built from josefbacik/log-writes,
# build/wf_save_crash_child. Evidence lands in the output dir:
# serial.log (WFEV lines), data.img, log.img + hashes.
set -euo pipefail
cd "$(dirname "$0")/../../.."
ROOT=$(pwd)
OUT=${1:-$ROOT/docs/evidence/td00801d_qemu}
mkdir -p "$OUT"
WORK=$(mktemp -d /tmp/wf-td00801d-XXXXXX)
echo "work=$WORK out=$OUT"

KVER=$(ls /boot/vmlinuz-* | sort | tail -1 | sed 's|/boot/vmlinuz-||')
echo "guest kernel $KVER"

# replay-log (upstream log-writes userspace replay tool).
if [ ! -x "$WORK/replay-log" ]; then
  git clone -q --depth 1 https://github.com/josefbacik/log-writes.git "$WORK/log-writes-src"
  (cd "$WORK/log-writes-src" && make -s replay-log)
  cp "$WORK/log-writes-src/replay-log" "$WORK/replay-log"
fi
git -C "$WORK/log-writes-src" rev-parse HEAD > "$OUT/replay_log_source_commit.txt" || true

# Initramfs tree.
IRD="$WORK/initramfs"
mkdir -p "$IRD"/{bin,sbin,usr/bin,usr/sbin,lib,lib64,proc,sys,dev,tmp,mnt,mnt2,etc}
: > "$IRD/etc/fstab"
cp /bin/busybox "$IRD/bin/busybox"
for a in sh mount umount mkdir sleep cat echo cut tr grep find sort head tail dd sync poweroff insmod blockdev losetup sha256sum ls cp rm; do
  ln -sf busybox "$IRD/bin/$a"
done
ln -sf /bin/busybox "$IRD/sbin/init"
cp tools/power_loss/qemu/guest_init.sh "$IRD/init"
chmod +x "$IRD/init"

copy_bin() {
  # copy binary + its shared libs preserving paths
  local bin=$1 dest=$2
  cp "$bin" "$IRD$dest"
  ldd "$bin" | awk '/=>/ {print $3} /ld-linux/ {print $1}' | while read lib; do
    [ -n "$lib" ] && mkdir -p "$IRD$(dirname "$lib")" && cp -L "$lib" "$IRD$lib"
  done
}
copy_bin /usr/sbin/dmsetup /usr/sbin/dmsetup
copy_bin /usr/sbin/mkfs.ext4 /usr/sbin/mkfs.ext4
copy_bin "$WORK/replay-log" /usr/bin/replay-log
copy_bin "$ROOT/build/wf_save_crash_child" /wf_save_crash_child
copy_bin "$ROOT/build/wf_save_seed" /wf_save_seed

# dm-log-writes module (decompressed).
zstd -d -q -f "/lib/modules/$KVER/kernel/drivers/md/dm-log-writes.ko.zst" -o "$IRD/dm-log-writes.ko"

(cd "$IRD" && find . | cpio -o -H newc 2>/dev/null | gzip -9 > "$WORK/initramfs.cpio.gz")

# Disks: data + log, 128 MiB each (guest script assumes 128).
truncate -s 128M "$OUT/data.img"
truncate -s 128M "$OUT/log.img"

set +e
timeout 1800 qemu-system-x86_64 \
  -machine q35 -m 1024 -smp 2 -display none \
  -kernel "/boot/vmlinuz-$KVER" -initrd "$WORK/initramfs.cpio.gz" \
  -append "console=ttyS0 panic=-1" \
  -drive file="$OUT/data.img",format=raw,if=virtio \
  -drive file="$OUT/log.img",format=raw,if=virtio \
  -serial file:"$OUT/serial.log" -monitor none
QRC=$?
set -e
echo "qemu rc=$QRC"
sha256sum "$OUT/data.img" "$OUT/log.img" > "$OUT/disk_hashes.txt"
grep -c "^WFEV" "$OUT/serial.log" || true
grep "^WFEV" "$OUT/serial.log" | tail -20
rm -rf "$WORK"
