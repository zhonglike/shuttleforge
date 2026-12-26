#!/usr/bin/env bash
# Shuttleforge editor real-machine acceptance: macOS
# (eighty-eighth cut, B group, 2026-12-26).
#
# Builds weftforge_editor_app (OUTPUT_NAME weftforge_editor)
# with Apple clang from Xcode Command Line Tools, Release,
# WF_WERROR=ON (wf_apply_warnings adds -Wall -Wextra
# -Wpedantic -Werror for GNU|Clang), WF_BUILD_EDITOR=ON,
# WF_ENABLE_AICL=ON, WF_SHIPPING=OFF, then runs it.
#
# HONEST GAP, read before recording results: there is no
# Cocoa window backend in this tree. WindowBackend is
# Headless | X11 | Win32 (include/weftforge/platform/
# window.h); create_window refuses Win32 off Windows and
# X11 when WF_HAVE_X11 was not compiled in. So on macOS
# the default run below is a HEADLESS smoke with a
# 1920x1080 screenshot, and the visible-window part of
# CHECKLIST.md is BLOCKED by name
# (MacCocoaWindowBackendMissing) until a Cocoa backend
# exists. If XQuartz is installed and CMake found X11,
# WF_ACCEPT_MAC_X11=1 attempts a real X11 window instead;
# that is an X11 window, not a native Cocoa window, and
# must be recorded as such. Metal / MoltenVK presentation
# is NOT_VERIFIED either way.
#
# NOT_VERIFIED: this script has never been run on a real
# Mac by its author. First real run is the acceptance
# itself; record its log. carrier 0/4, template 0/7,
# READY NONE, formal 0. Real GPU NOT_VERIFIED.
#
# Named exit codes:
#   10 cmake not on PATH
#   11 Xcode Command Line Tools / clang++ missing
#   12 Vulkan SDK (MoltenVK) / glslangValidator not found
#       (CMakeLists: find_package(Vulkan REQUIRED) and
#        find_program(WF_GLSLANG glslangValidator REQUIRED);
#        on macOS that means the LunarG Vulkan SDK with
#        MoltenVK, VULKAN_SDK pointing at its macOS dir)
#   13 python3 not on PATH (shader embed step calls the
#       literal name "python3")
#   20 cmake configure failed
#   21 cmake build failed
#   22 editor executable missing after build
#   23 editor exited non-zero (1 = EDITOR_FAIL,
#       2 = Vulkan validation errors; apps/editor/main.cpp)
#   24 could not create log / build directory
#   30 not running on macOS
#
# No credentials and no machine-specific paths are baked
# in: source defaults to the repository this script lives
# in (tools/editor-acceptance/../..), everything else is
# an environment override or discovered from PATH /
# VULKAN_SDK.
#
# Overrides: WF_ACCEPT_SOURCE, WF_ACCEPT_BUILD,
# WF_ACCEPT_LOG_DIR, WF_ACCEPT_WIDTH, WF_ACCEPT_HEIGHT,
# WF_ACCEPT_FRAMES, WF_ACCEPT_JOBS, WF_ACCEPT_MAC_X11=1,
# WF_ACCEPT_BUILD_ONLY=1.

set -u

fail() {
  # $1 code, $2 name, $3 detail
  printf 'EDITOR_ACCEPTANCE_FAIL code=%s name=%s detail=%s\n' "$1" "$2" "$3"
  exit "$1"
}

if [ "$(uname -s)" != "Darwin" ]; then
  fail 30 "NotMacOS" "uname=$(uname -s); use build_run_windows.ps1 on Windows"
fi

script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
source_dir=${WF_ACCEPT_SOURCE:-$(CDPATH= cd -- "$script_dir/../.." && pwd)}
build_dir=${WF_ACCEPT_BUILD:-"$source_dir/build-editor-acceptance-mac"}
log_dir=${WF_ACCEPT_LOG_DIR:-"$build_dir/acceptance-logs"}
width=${WF_ACCEPT_WIDTH:-1920}
height=${WF_ACCEPT_HEIGHT:-1080}
# apps/editor/main.cpp pumps --frames frames then exits.
# Headless smoke wants few frames; a visible X11 window
# wants many (closing the window ends the loop early).
if [ "${WF_ACCEPT_MAC_X11:-0}" = "1" ]; then
  frames=${WF_ACCEPT_FRAMES:-1000000}
else
  frames=${WF_ACCEPT_FRAMES:-6}
fi
jobs=${WF_ACCEPT_JOBS:-2}

mkdir -p "$log_dir" || fail 24 "LogDirCreateFailed" "$log_dir"
stamp=$(date +%Y%m%d-%H%M%S)
log_file="$log_dir/editor-acceptance-mac-$stamp.log"

log() {
  printf '%s\n' "$1"
  printf '%s\n' "$1" >>"$log_file"
}

# Run a command, tee combined output to the log, and
# return the command's exit status (not tee's).
run_logged() {
  "$@" 2>&1 | tee -a "$log_file"
  return "${PIPESTATUS[0]}"
}

log "EDITOR_ACCEPTANCE platform=macos source=$source_dir build=$build_dir"
log "EDITOR_ACCEPTANCE config=Release compiler=apple-clang-xcode-clt WF_BUILD_EDITOR=ON WF_ENABLE_AICL=ON WF_WERROR=ON WF_SHIPPING=OFF WF_BUILD_TESTS=OFF target=weftforge_editor_app jobs=$jobs"
log "EDITOR_ACCEPTANCE real_window=NOT_VERIFIED cocoa_backend=missing real_gpu=NOT_VERIFIED carrier=0/4 template=0/7 READY=NONE formal=0"

if command -v git >/dev/null 2>&1; then
  rev=$(git -C "$source_dir" rev-parse --short HEAD 2>/dev/null || printf 'unknown')
  log "EDITOR_ACCEPTANCE git_revision=$rev"
else
  log "EDITOR_ACCEPTANCE git_revision=unknown-git-not-on-path"
fi

command -v cmake >/dev/null 2>&1 || fail 10 "CmakeNotFound" "cmake not on PATH"
log "EDITOR_ACCEPTANCE $(cmake --version | head -n 1)"

if ! xcode-select -p >/dev/null 2>&1 || ! command -v clang++ >/dev/null 2>&1; then
  fail 11 "XcodeCltOrClangMissing" "run: xcode-select --install"
fi
log "EDITOR_ACCEPTANCE xcode_clt=$(xcode-select -p)"
log "EDITOR_ACCEPTANCE $(clang++ --version | head -n 1)"

if [ -n "${VULKAN_SDK:-}" ] && [ -x "$VULKAN_SDK/bin/glslangValidator" ]; then
  PATH="$VULKAN_SDK/bin:$PATH"
  export PATH
fi
command -v glslangValidator >/dev/null 2>&1 ||
  fail 12 "VulkanSdkOrGlslangNotFound" "install the Vulkan SDK (MoltenVK) and set VULKAN_SDK to its macOS directory, or put glslangValidator on PATH"
log "EDITOR_ACCEPTANCE glslangValidator=$(command -v glslangValidator)"

command -v python3 >/dev/null 2>&1 ||
  fail 13 "Python3NotFound" "shader embed step calls literal python3"
log "EDITOR_ACCEPTANCE $(python3 --version 2>&1 | head -n 1)"

# Prefer Ninja when present; otherwise the default
# Makefile generator from Xcode CLT clang. Either way
# CMAKE_BUILD_TYPE=Release carries the configuration
# (single-config generators).
generator_args=""
if command -v ninja >/dev/null 2>&1; then
  generator_args="-G Ninja"
  log "EDITOR_ACCEPTANCE generator=Ninja"
else
  log "EDITOR_ACCEPTANCE generator=default-makefiles"
fi

log "EDITOR_ACCEPTANCE step=configure"
# shellcheck disable=SC2086 # generator_args is intentionally word-split
run_logged cmake -S "$source_dir" -B "$build_dir" $generator_args \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_COMPILER=clang++ \
  -DWF_BUILD_EDITOR=ON -DWF_ENABLE_AICL=ON -DWF_WERROR=ON \
  -DWF_SHIPPING=OFF -DWF_BUILD_TESTS=OFF ||
  fail 20 "CmakeConfigureFailed" "see $log_file"

log "EDITOR_ACCEPTANCE step=build target=weftforge_editor_app config=Release"
run_logged cmake --build "$build_dir" --config Release \
  --target weftforge_editor_app --parallel "$jobs" ||
  fail 21 "CmakeBuildFailed" "see $log_file"

exe="$build_dir/weftforge_editor"
[ -x "$exe" ] || fail 22 "EditorExeMissing" "$exe"
log "EDITOR_ACCEPTANCE exe=$exe"

if [ "${WF_ACCEPT_BUILD_ONLY:-0}" = "1" ]; then
  log "EDITOR_ACCEPTANCE_OK build_only=true real_window=NOT_VERIFIED log=$log_file"
  exit 0
fi

if [ "${WF_ACCEPT_MAC_X11:-0}" = "1" ]; then
  if [ -z "${DISPLAY:-}" ]; then
    fail 23 "MacX11DisplayMissing" "WF_ACCEPT_MAC_X11=1 but DISPLAY is empty; start XQuartz first"
  fi
  log "EDITOR_ACCEPTANCE step=run mode=visible_x11 width=$width height=$height frames=$frames"
  log "EDITOR_ACCEPTANCE this is an X11 window via XQuartz, not a native Cocoa window; record it as such in CHECKLIST.md"
  log "EDITOR_ACCEPTANCE close the editor window to finish; then fill CHECKLIST.md and keep this log with the screenshots"
  run_logged "$exe" --x11 --width "$width" --height "$height" --frames "$frames"
  code=$?
  [ "$code" -eq 0 ] || fail 23 "EditorRunFailed" "exit=$code see $log_file"
  log "EDITOR_ACCEPTANCE_OK mode=visible_x11 log=$log_file"
  exit 0
fi

shot="$log_dir/editor-headless-$stamp.png"
log "EDITOR_ACCEPTANCE step=run mode=headless_smoke width=$width height=$height frames=$frames screenshot=$shot"
log "EDITOR_ACCEPTANCE BLOCKED visible_window=MacCocoaWindowBackendMissing (WindowBackend has no Cocoa; headless smoke is not real-window evidence)"
run_logged "$exe" --width "$width" --height "$height" \
  --frames "$frames" --screenshot "$shot"
code=$?
[ "$code" -eq 0 ] || fail 23 "EditorRunFailed" "exit=$code see $log_file"
log "EDITOR_ACCEPTANCE_OK mode=headless_smoke real_window=NOT_VERIFIED screenshot=$shot log=$log_file"
log "EDITOR_ACCEPTANCE next=record CHECKLIST.md results; macOS visible-window rows stay BLOCKED until a Cocoa backend exists (or rerun with WF_ACCEPT_MAC_X11=1 under XQuartz and label X11)"
exit 0
