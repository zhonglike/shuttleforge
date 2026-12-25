#!/usr/bin/env bash
# WF-M7-ICD-RESTART-PERSISTENCE-001 (batch46 P1 actual fix attempt).
# Two-state split (B45 verdict): (1) system ICD persistence across VM
# restart OPEN (image reset wipes /usr/share/vulkan/icd.d copy);
# (2) restore automation separate. This script attempts a user-level
# persistence fix: install an ICD manifest under
# ~/.local/share/vulkan/icd.d/ (home survives VM replacement) with an
# absolute library_path into the pinned workspace prefix, so the Vulkan
# loader finds lavapipe without VK_ICD_FILENAMES and without the system
# copy. Cross-restart persistence is NOT VERIFIED until a real restart.
# Usage: tools/icd_persist_install.sh [--check-only]
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PREFIX="$ROOT/.toolchain-prefix"
LIB="$PREFIX/usr/lib/x86_64-linux-gnu/libvulkan_lvp.so"
USER_DIR="$HOME/.local/share/vulkan/icd.d"
USER_ICD="$USER_DIR/lvp_icd.json"
fail=0
if [ ! -f "$LIB" ]; then echo "MISS prefix_lib $LIB"; exit 1; fi
if [ "${1:-}" != "--check-only" ]; then
  mkdir -p "$USER_DIR"
  cat > "$USER_ICD" <<JSON
{
    "ICD": {
        "api_version": "1.4.318",
        "library_path": "$LIB"
    },
    "file_format_version": "1.0.1"
}
JSON
  echo "user_icd_installed=$USER_ICD"
fi
if [ -f "$USER_ICD" ]; then
  echo "user_icd_present=1 user_icd_md5=$(md5sum "$USER_ICD" | awk '{print $1}')"
  grep -q "$LIB" "$USER_ICD" && echo "library_path_absolute=1" || { echo "library_path_absolute=0"; fail=1; }
else
  echo "user_icd_present=0"; fail=1
fi
# Loader probe WITHOUT VK_ICD_FILENAMES: enumeration must succeed via
# loader search paths (system and/or user). Caller may mask the system
# copy to isolate the user path; that masking is recorded externally.
if [ "$fail" -eq 0 ] && command -v python3 >/dev/null; then
  env -u VK_ICD_FILENAMES python3 - <<'PY' || fail=1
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
app = AppInfo(0, None, b"wf-icd-persist", 1, b"wf", 1, (1 << 22))
ci = CreateInfo(1, None, 0, ctypes.cast(ctypes.byref(app), ctypes.c_void_p), 0, None, 0, None)
inst = ctypes.c_void_p()
r = vk.vkCreateInstance(ctypes.byref(ci), None, ctypes.byref(inst))
if r != 0:
    print(f"rhi_init=FAIL vkCreateInstance={r}"); sys.exit(1)
n = ctypes.c_uint32(0)
vk.vkEnumeratePhysicalDevices(inst, ctypes.byref(n), None)
print(f"rhi_init=OK vulkan_physical_devices={n.value} via=loader_search_no_env")
vk.vkDestroyInstance(inst, None)
sys.exit(0 if n.value >= 1 else 1)
PY
fi
echo "icd_persist_exit=$fail"
exit "$fail"
