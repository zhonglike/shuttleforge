#!/usr/bin/env bash
# Shuttleforge X1: generate the Xcode project from CMake.
#
# CMakeLists.txt is the single source of truth for the build.
# The .xcodeproj this script produces is a generated artifact:
# never commit it, never hand-edit it. To change the build,
# change CMake and re-run this script (it is idempotent).
#
# Real generation runs on macOS only. On any other host the
# script refuses by name (WF_XCODE_E_NOT_DARWIN), except for
# the static self-check modes --check / --dry-run, which run
# anywhere and only validate layout and print the command
# that would run on a Mac. Static checks are not Mac evidence:
# generation/open/build on a real Mac stays NOT_VERIFIED
# until the owner runs this there and reports back.
#
# Plan: docs/design/MAC_XCODE_METAL_PLAN.md (X1).
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"

# Defaults. Deployment target 13.0 matches
# native/macos-beach-loop (LSMinimumSystemVersion 13.0,
# -target arm64-apple-macosx13.0). Architecture defaults to
# arm64 (Apple Silicon); override for Intel or universal.
BUILD_DIR="${WF_XCODE_BUILD_DIR:-${REPO_ROOT}/build-xcode}"
DEPLOYMENT_TARGET="${WF_MACOS_DEPLOYMENT_TARGET:-13.0}"
ARCHITECTURES="${WF_OSX_ARCHITECTURES:-arm64}"
MODE="generate"   # generate | check | dry-run
OPEN_XCODE=0
EXTRA_CMAKE_ARGS=()

# Scheme targets: friendly name -> real CMake target.
# CMake names a generated scheme after its target, so these
# are also the expected .xcscheme basenames after generation.
SCHEME_TARGETS=("weftforge_editor_app" "weftforge_game" "weftforge_tests")

err() {
  # err <NAMED_CODE> <message...>
  local code="$1"; shift
  printf 'gen_xcode_project: %s: %s\n' "${code}" "$*" >&2
  exit 1
}

usage() {
  cat <<'EOF'
Usage: tools/mac-xcode/gen_xcode_project.sh [options] [-- <extra cmake -D args>]

Generate build-xcode/weftforge.xcodeproj from CMake (Xcode generator).
Run on macOS with Xcode installed. Re-running is safe (idempotent):
CMake reconfigures the same build directory in place.

Options:
  --open                  Open the generated project in Xcode afterwards.
  --build-dir DIR         Output directory (default: <repo>/build-xcode,
                          or $WF_XCODE_BUILD_DIR). Generated output;
                          gitignored, never commit it.
  --arch LIST             CMAKE_OSX_ARCHITECTURES, ';'-separated subset
                          of arm64;x86_64 (default: arm64, or
                          $WF_OSX_ARCHITECTURES). Universal: --arch 'arm64;x86_64'
  --deployment-target VER macOS deployment target (default: 13.0, or
                          $WF_MACOS_DEPLOYMENT_TARGET; matches
                          native/macos-beach-loop).
  --check                 Static self-check only: verify repo layout,
                          CMake target names, Info.plist template and
                          .gitignore coverage, print the planned cmake
                          command. Runs on any OS; generates nothing.
  --dry-run               Print the exact cmake command that would run
                          on macOS, then exit. Runs on any OS.
  -h, --help              Show this help.

Extra cmake arguments after '--' are appended last and override the
defaults above, e.g.:
  gen_xcode_project.sh -- -DWF_WERROR=OFF

Schemes generated (shared, named after their CMake target):
  editor -> weftforge_editor_app
  game   -> weftforge_game
  tests  -> weftforge_tests

Red lines: the .xcodeproj is a generated artifact (not committed,
not hand-edited); signing is ad-hoc only here, real signing /
notarization credentials belong to the owner. Mac generation and
build are NOT_VERIFIED until run on a real Mac.
EOF
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --open) OPEN_XCODE=1; shift ;;
    --check) MODE="check"; shift ;;
    --dry-run) MODE="dry-run"; shift ;;
    --build-dir)
      [[ $# -ge 2 ]] || err WF_XCODE_E_BAD_ARG "--build-dir needs a directory argument"
      BUILD_DIR="$2"; shift 2 ;;
    --arch)
      [[ $# -ge 2 ]] || err WF_XCODE_E_BAD_ARG "--arch needs a value (arm64, x86_64, or 'arm64;x86_64')"
      ARCHITECTURES="$2"; shift 2 ;;
    --deployment-target)
      [[ $# -ge 2 ]] || err WF_XCODE_E_BAD_ARG "--deployment-target needs a version like 13.0"
      DEPLOYMENT_TARGET="$2"; shift 2 ;;
    -h|--help) usage; exit 0 ;;
    --) shift; EXTRA_CMAKE_ARGS=("$@"); break ;;
    *) err WF_XCODE_E_BAD_ARG "unknown argument: $1 (see --help)" ;;
  esac
done

# --- Validate option values (all modes) -------------------------------
if [[ ! "${DEPLOYMENT_TARGET}" =~ ^[0-9]+\.[0-9]+$ ]]; then
  err WF_XCODE_E_BAD_DEPLOYMENT_TARGET \
    "deployment target '${DEPLOYMENT_TARGET}' is not of the form MAJOR.MINOR (e.g. 13.0)"
fi
IFS=';' read -r -a _arch_list <<< "${ARCHITECTURES}"
for _arch in "${_arch_list[@]}"; do
  case "${_arch}" in
    arm64|x86_64) ;;
    *) err WF_XCODE_E_BAD_ARCH \
         "architecture '${_arch}' not supported; use arm64, x86_64, or 'arm64;x86_64'" ;;
  esac
done

# --- The cmake command (single definition, used by every mode) --------
# CMAKE_XCODE_GENERATE_SCHEME stays OFF globally on purpose: the
# project has hundreds of demo/test targets and a scheme per target
# would flood Xcode. The three scheme targets opt in individually
# via the XCODE_GENERATE_SCHEME target property in CMakeLists.txt
# (APPLE block, X1). Editor/tests are forced ON so their schemes
# exist; override via extra args after '--' if ever needed.
CMAKE_CMD=(
  cmake
  -S "${REPO_ROOT}"
  -B "${BUILD_DIR}"
  -G Xcode
  "-DCMAKE_OSX_DEPLOYMENT_TARGET=${DEPLOYMENT_TARGET}"
  "-DCMAKE_OSX_ARCHITECTURES=${ARCHITECTURES}"
  -DCMAKE_XCODE_GENERATE_SCHEME=OFF
  -DWF_BUILD_EDITOR=ON
  -DWF_BUILD_TESTS=ON
)
if [[ ${#EXTRA_CMAKE_ARGS[@]} -gt 0 ]]; then
  CMAKE_CMD+=("${EXTRA_CMAKE_ARGS[@]}")
fi

print_planned_command() {
  printf 'planned cmake command:\n  '
  printf '%q ' "${CMAKE_CMD[@]}"
  printf '\n'
}

# --- Static layout checks (all modes; the whole point of --check) -----
check_layout() {
  local cmakelists="${REPO_ROOT}/CMakeLists.txt"
  [[ -f "${cmakelists}" ]] || err WF_XCODE_E_REPO_LAYOUT \
    "CMakeLists.txt not found at ${cmakelists}; script must live in tools/mac-xcode/ of the repo"
  local target
  for target in "${SCHEME_TARGETS[@]}"; do
    if ! grep -Eq "add_executable\(${target}([[:space:])]|$)" "${cmakelists}"; then
      err WF_XCODE_E_TARGET_MISSING \
        "CMake target '${target}' not found via add_executable in CMakeLists.txt; scheme list is stale"
    fi
    printf 'check: target %-22s present in CMakeLists.txt\n' "${target}"
  done
  [[ -f "${SCRIPT_DIR}/Info.plist.in" ]] || err WF_XCODE_E_REPO_LAYOUT \
    "Info.plist.in template missing next to this script (${SCRIPT_DIR}/Info.plist.in)"
  printf 'check: Info.plist.in template present\n'
  local gitignore="${REPO_ROOT}/.gitignore"
  if [[ -f "${gitignore}" ]]; then
    local pattern
    for pattern in 'build-xcode/' '*.xcodeproj/' 'xcuserdata/'; do
      if ! grep -Fxq "${pattern}" "${gitignore}"; then
        err WF_XCODE_E_GITIGNORE \
          ".gitignore does not ignore '${pattern}'; generated Xcode output could be committed by accident"
      fi
    done
    printf 'check: .gitignore covers build-xcode/, *.xcodeproj/, xcuserdata/\n'
  else
    printf 'check: WARNING no .gitignore at repo root; generated output is not ignored\n' >&2
  fi
}

if [[ "${MODE}" == "check" ]]; then
  check_layout
  print_planned_command
  printf 'check: host is %s; generation itself requires macOS + Xcode (NOT_VERIFIED until run there)\n' \
    "$(uname -s)"
  printf 'check: OK (static self-check only; nothing generated)\n'
  exit 0
fi

if [[ "${MODE}" == "dry-run" ]]; then
  check_layout
  print_planned_command
  printf 'dry-run: nothing executed. On macOS this generates %s/weftforge.xcodeproj\n' "${BUILD_DIR}"
  exit 0
fi

# --- Real generation: macOS only, named refusals ----------------------
if [[ "$(uname -s)" != "Darwin" ]]; then
  err WF_XCODE_E_NOT_DARWIN \
    "Xcode project generation requires macOS (host is $(uname -s)). Use --check or --dry-run for the static self-check on this host."
fi

check_layout

command -v xcodebuild >/dev/null 2>&1 || err WF_XCODE_E_NO_XCODEBUILD \
  "xcodebuild not found; install Xcode from the App Store, then run: sudo xcode-select -s /Applications/Xcode.app"
XCODEBUILD_VERSION="$(xcodebuild -version 2>/dev/null | head -n 1 || true)"
[[ -n "${XCODEBUILD_VERSION}" ]] || err WF_XCODE_E_NO_XCODEBUILD \
  "xcodebuild exists but 'xcodebuild -version' failed; check 'xcode-select -p' points at a full Xcode install"
printf 'xcodebuild: %s\n' "${XCODEBUILD_VERSION}"

command -v cmake >/dev/null 2>&1 || err WF_XCODE_E_NO_CMAKE \
  "cmake not found; install CMake >= 3.24 (https://cmake.org/download/ or 'brew install cmake')"
CMAKE_VERSION="$(cmake --version | head -n 1 | sed -E 's/^cmake version //')"
printf 'cmake: %s\n' "${CMAKE_VERSION}"
# Numeric >= 3.24 check (CMakeLists.txt cmake_minimum_required).
_cmake_major="${CMAKE_VERSION%%.*}"
_cmake_rest="${CMAKE_VERSION#*.}"
_cmake_minor="${_cmake_rest%%.*}"
if [[ "${_cmake_major}" -lt 3 || ( "${_cmake_major}" -eq 3 && "${_cmake_minor}" -lt 24 ) ]]; then
  err WF_XCODE_E_CMAKE_TOO_OLD \
    "cmake ${CMAKE_VERSION} is too old; this project requires >= 3.24"
fi

print_planned_command
mkdir -p "${BUILD_DIR}"
if ! "${CMAKE_CMD[@]}"; then
  err WF_XCODE_E_GENERATE_FAILED \
    "cmake Xcode generation failed (see output above). If ${BUILD_DIR} was previously configured with another generator, delete that generated directory yourself and re-run; this script never deletes."
fi

PROJECT="${BUILD_DIR}/weftforge.xcodeproj"
[[ -d "${PROJECT}" ]] || err WF_XCODE_E_GENERATE_FAILED \
  "cmake reported success but ${PROJECT} does not exist"

# Verify the shared schemes CMake was asked to generate. A missing
# scheme means the XCODE_GENERATE_SCHEME target properties in
# CMakeLists.txt (APPLE block, X1) did not take effect.
for target in "${SCHEME_TARGETS[@]}"; do
  scheme="${PROJECT}/xcshareddata/xcschemes/${target}.xcscheme"
  [[ -f "${scheme}" ]] || err WF_XCODE_E_SCHEME_MISSING \
    "shared scheme not generated: ${scheme} (expected from XCODE_GENERATE_SCHEME on target ${target})"
  printf 'scheme: %s\n' "${scheme}"
done

printf 'generated: %s\n' "${PROJECT}"
printf 'next: open it in Xcode, pick scheme weftforge_editor_app, build. Report the result back; until then Mac build is NOT_VERIFIED.\n'

if [[ "${OPEN_XCODE}" -eq 1 ]]; then
  command -v open >/dev/null 2>&1 || err WF_XCODE_E_OPEN_FAILED \
    "'open' not found; open ${PROJECT} in Xcode manually"
  open "${PROJECT}" || err WF_XCODE_E_OPEN_FAILED \
    "failed to open ${PROJECT}; open it in Xcode manually"
fi
