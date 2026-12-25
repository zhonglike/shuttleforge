#!/usr/bin/env bash
# WEFTFORGE environment check / lavapipe recovery (M7 batch36, P0).
# Repeatable recovery without network: the pinned toolchain prefix
# (.toolchain-prefix/, mesa 25.2.8-0ubuntu0.24.04.5) lives in the
# workspace, which survives VM replacement; apt packages do not.
# Usage:
#   tools/env_check.sh           # report only, exit 0 iff lavapipe usable
#   tools/env_check.sh --env     # print export lines for eval
# Configure with: -DCMAKE_PREFIX_PATH=$CMAKE_PREFIX_PATH
#   -DCMAKE_SKIP_BUILD_RPATH=ON  (else prefix path embeds
#   in RUNPATH and shipping audit fails on /home/)
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PREFIX="$ROOT/.toolchain-prefix"
ICD="$PREFIX/usr/share/vulkan/icd.d/lvp_icd.json"
LIB="$PREFIX/usr/lib/x86_64-linux-gnu/libvulkan_lvp.so"
MANIFEST="$ROOT/tools/env_manifest.sha256"
fail=0
check() { if [ -e "$2" ]; then echo "OK   $1 $2"; else echo "MISS $1 $2"; fail=1; fi; }
check lavapipe_icd "$ICD"
check lavapipe_lib "$LIB"
check ninja "$PREFIX/usr/bin/ninja"
check glslangValidator "$PREFIX/usr/bin/glslangValidator"
if [ -f "$MANIFEST" ]; then
  if (cd "$ROOT" && sha256sum -c --quiet "$MANIFEST" 2>/dev/null); then
    echo "OK   manifest_sha256"
  else
    echo "FAIL manifest_sha256"; fail=1
  fi
else
  echo "MISS manifest $MANIFEST"; fail=1
fi
if [ "${1:-}" = "--env" ]; then
  echo "export VK_ICD_FILENAMES=$ICD"
  echo "export LD_LIBRARY_PATH=$PREFIX/usr/lib/x86_64-linux-gnu:\${LD_LIBRARY_PATH:-}"
  echo "export PATH=$PREFIX/usr/bin:\$PATH"
  echo "export CMAKE_PREFIX_PATH=$PREFIX/usr"
fi
# Functional probe: loader must enumerate the llvmpipe device.
if [ "$fail" -eq 0 ] && command -v python3 >/dev/null; then
  VK_ICD_FILENAMES="$ICD" LD_LIBRARY_PATH="$PREFIX/usr/lib/x86_64-linux-gnu" \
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
app = AppInfo(0, None, b"wf-env-check", 1, b"wf", 1, (1 << 22))
ci = CreateInfo(1, None, 0, ctypes.cast(ctypes.byref(app), ctypes.c_void_p), 0, None, 0, None)
inst = ctypes.c_void_p()
r = vk.vkCreateInstance(ctypes.byref(ci), None, ctypes.byref(inst))
if r != 0:
    print(f"FAIL vkCreateInstance={r}"); sys.exit(1)
n = ctypes.c_uint32(0)
vk.vkEnumeratePhysicalDevices(inst, ctypes.byref(n), None)
print(f"OK   vulkan_physical_devices={n.value}")
vk.vkDestroyInstance(inst, None)
sys.exit(0 if n.value >= 1 else 1)
PY
fi
echo "env_check_exit=$fail"
exit "$fail"
