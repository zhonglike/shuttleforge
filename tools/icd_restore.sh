#!/usr/bin/env bash
# WF-M7-ICD-RESTART-PERSISTENCE-001 (batch41 P2).
# Finding (B40): system /usr/share/vulkan/icd.d/lvp_icd.json
# does NOT persist across VM restart; the pinned prefix copy
# (.toolchain-prefix/, workspace) does. This script restores
# the system ICD from the pinned prefix and verifies md5
# equality + loader enumeration. Idempotent; safe to re-run.
# Usage: tools/icd_restore.sh [--check-only]
# Exit 0 iff system ICD present, md5 matches prefix, and
# (when python3 available) Vulkan enumerates >=1 device
# via the system ICD path.
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PREFIX="$ROOT/.toolchain-prefix"
SRC="$PREFIX/usr/share/vulkan/icd.d/lvp_icd.json"
DST="/usr/share/vulkan/icd.d/lvp_icd.json"
LIBDIR="$PREFIX/usr/lib/x86_64-linux-gnu"
fail=0
if [ ! -f "$SRC" ]; then echo "MISS prefix_icd $SRC"; exit 1; fi
src_md5="$(md5sum "$SRC" | awk '{print $1}')"
echo "prefix_icd_md5=$src_md5"
if [ -f "$DST" ]; then
  dst_md5="$(md5sum "$DST" | awk '{print $1}')"
  echo "system_icd_present=1 system_icd_md5=$dst_md5"
else
  echo "system_icd_present=0"
  dst_md5=""
fi
if [ "${1:-}" != "--check-only" ] && [ "$dst_md5" != "$src_md5" ]; then
  mkdir -p "$(dirname "$DST")" 2>/dev/null
  if cp "$SRC" "$DST" 2>/dev/null; then
    echo "restore_action=copied_from_prefix"
  else
    echo "restore_action=FAILED_copy (permission?)"; fail=1
  fi
  # Refresh loader cache for the prefix library if possible.
  if command -v ldconfig >/dev/null 2>&1; then
    ldconfig "$LIBDIR" 2>/dev/null && echo "ldconfig=ok" || echo "ldconfig=skipped_or_failed"
  fi
fi
if [ -f "$DST" ]; then
  dst_md5="$(md5sum "$DST" | awk '{print $1}')"
  if [ "$dst_md5" = "$src_md5" ]; then echo "md5_match=1"; else echo "md5_match=0"; fail=1; fi
else
  echo "md5_match=0 system_icd_still_missing=1"; fail=1
fi
# RHI-init probe: enumerate via system ICD (prefix lib path).
if [ "$fail" -eq 0 ] && command -v python3 >/dev/null; then
  VK_ICD_FILENAMES="$DST" LD_LIBRARY_PATH="$LIBDIR:${LD_LIBRARY_PATH:-}" \
  python3 - <<'PY' || fail=1
import ctypes, sys
vk = ctypes.CDLL("libvulkan.so.1")
class AppInfo(ctypes.Structure):
    _fields_ = [("sType", ctypes.c_uint32), ("pNext", ctypes.c_void_p),
                ("pApp", ctypes.c_char_p), ("appVer", ctypes.c_uint32),
                ("pEng", ctypes.c_char_p), ("engVer", ctypes.c_uint32),
                ("apiVer", ctypes.c_uint32)]
class CreateInfo(ctypes.Structure):
    _fields_ = [("sType", ctypes.c_uint32), ("pNext", ctypes.c_void_p),
                ("flags", ctypes.c_uint32), ("pApp", ctypes.c_void_p),
                ("nLayer", ctypes.c_uint32), ("ppLayer", ctypes.c_void_p),
                ("nExt", ctypes.c_uint32), ("ppExt", ctypes.c_void_p)]
app = AppInfo(0, None, b"wf-icd-restore", 1, b"wf", 1, (1 << 22))
ci = CreateInfo(1, None, 0, ctypes.cast(ctypes.byref(app), ctypes.c_void_p), 0, None, 0, None)
inst = ctypes.c_void_p()
r = vk.vkCreateInstance(ctypes.byref(ci), None, ctypes.byref(inst))
if r != 0:
    print(f"rhi_init=FAIL vkCreateInstance={r}"); sys.exit(1)
n = ctypes.c_uint32(0)
vk.vkEnumeratePhysicalDevices(inst, ctypes.byref(n), None)
print(f"rhi_init=OK vulkan_physical_devices={n.value} via=system_icd")
vk.vkDestroyInstance(inst, None)
sys.exit(0 if n.value >= 1 else 1)
PY
fi
echo "icd_restore_exit=$fail"
exit "$fail"
