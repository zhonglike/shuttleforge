#!/usr/bin/env bash
# Shuttleforge X3: MoltenVK dependency check / fetch gate.
#
# Registration: docs/DEPENDENCIES.md (X3 section). Design:
# docs/design/METAL_COMPATIBILITY.md (MoltenVK = short-term
# Vulkan->Metal transition; native Metal RHI is the long-term
# route, X4). Plan: docs/design/MAC_XCODE_METAL_PLAN.md (X3).
#
# Zero-budget rule: this script NEVER downloads by default.
#   --check   (default) local presence probe only, any OS,
#             downloads nothing. "Not found" is a named,
#             expected result on a machine without MoltenVK.
#   --fetch   real download of the pinned official release.
#             Requires BOTH --fetch and --owner-approved
#             (owner nod for the download + disk use), and
#             macOS. Without the approval flag it refuses
#             by name and downloads nothing.
#
# Pinned version v1.2.11 is registered but NOT downloaded or
# verified by the preparation VM: at fetch time on the Mac,
# first confirm the release and asset name exist on the
# KhronosGroup/MoltenVK releases page, then record the
# tarball SHA-256 back into docs/DEPENDENCIES.md. No SHA is
# recorded yet and none may be invented.
#
# Mac truth: not downloaded, not linked, not run on any Mac
# yet -- everything Mac-side here is NOT_VERIFIED until the
# owner runs it there and reports back.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../../.." && pwd)"

PINNED_VERSION="v1.2.11"
RELEASE_BASE="https://github.com/KhronosGroup/MoltenVK/releases/download/${PINNED_VERSION}"
# Asset name as published for recent releases; MUST be
# re-confirmed on the release page at fetch time (the VM
# has not downloaded it). Override with WF_MVK_ASSET.
ASSET="${WF_MVK_ASSET:-MoltenVK-macos.tar}"
# Local, gitignored landing zone (see .gitignore). The
# downloaded tree is never committed.
VENDOR_DIR="${WF_MOLTENVK_HOME:-${REPO_ROOT}/third_party/moltenvk-local}"

MODE="check"        # check | fetch
REQUIRE=0
OWNER_APPROVED=0

err() {
  local code="$1"; shift
  printf 'check_moltenvk: %s: %s\n' "${code}" "$*" >&2
  exit 1
}

usage() {
  cat <<EOF
Usage: tools/mac-xcode/moltenvk/check_moltenvk.sh [options]

MoltenVK (X3) local presence check and gated fetch.
Pinned version: ${PINNED_VERSION} (registered in docs/DEPENDENCIES.md;
not downloaded/verified yet, SHA to be recorded at fetch time).

Options:
  --check            Probe local install locations only (default).
                     Downloads nothing; runs on any OS. Reports
                     WF_MVK_FOUND / WF_MVK_NOT_FOUND by name.
  --require          With --check: exit 1 if MoltenVK is absent
                     (for Mac build scripts that truly need it).
  --fetch            Download the pinned official release tarball
                     into ${VENDOR_DIR}
                     (gitignored, never committed). macOS only.
  --owner-approved   Required together with --fetch: confirms the
                     owner nodded to this download and its disk
                     use (zero-budget rule). Without it --fetch
                     refuses by name and downloads nothing.
  -h, --help         Show this help.

Environment:
  WF_MOLTENVK_ROOT   Extra install prefix to probe first
                     (lib/libMoltenVK.dylib or MoltenVK.framework).
  WF_MOLTENVK_HOME   Fetch landing zone override.
  WF_MVK_ASSET       Release asset name override (confirm on the
                     release page first).

Alternatives (docs/DEPENDENCIES.md X3): Homebrew 'brew install
molten-vk' (quick, version may drift from the pin -- record the
actual version), or source build from KhronosGroup/MoltenVK
(last resort, heavy). CMake side: -DWF_ENABLE_MOLTENVK=ON
(default OFF; never auto-downloads, no FetchContent).
Mac run/link remains NOT_VERIFIED until done on a real Mac.
EOF
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --check) MODE="check"; shift ;;
    --require) REQUIRE=1; shift ;;
    --fetch) MODE="fetch"; shift ;;
    --owner-approved) OWNER_APPROVED=1; shift ;;
    -h|--help) usage; exit 0 ;;
    *) err WF_MVK_E_BAD_ARG "unknown argument: $1 (see --help)" ;;
  esac
done

# Candidate library paths, most specific first. Mirrors the
# HINTS in CMakeLists.txt (WF_ENABLE_MOLTENVK block) so the
# script and CMake agree on where MoltenVK may live.
candidate_libs() {
  if [[ -n "${WF_MOLTENVK_ROOT:-}" ]]; then
    printf '%s\n' \
      "${WF_MOLTENVK_ROOT}/lib/libMoltenVK.dylib" \
      "${WF_MOLTENVK_ROOT}/libMoltenVK.dylib" \
      "${WF_MOLTENVK_ROOT}/MoltenVK.framework/MoltenVK" \
      "${WF_MOLTENVK_ROOT}/MoltenVK/dylib/macOS/libMoltenVK.dylib"
  fi
  printf '%s\n' \
    "${VENDOR_DIR}/MoltenVK/dylib/macOS/libMoltenVK.dylib" \
    "${VENDOR_DIR}/lib/libMoltenVK.dylib" \
    "/opt/homebrew/opt/molten-vk/lib/libMoltenVK.dylib" \
    "/usr/local/opt/molten-vk/lib/libMoltenVK.dylib" \
    "/opt/homebrew/lib/libMoltenVK.dylib" \
    "/usr/local/lib/libMoltenVK.dylib" \
    "${HOME}/VulkanSDK/macOS/lib/libMoltenVK.dylib"
}

sha256_of() {
  if command -v shasum >/dev/null 2>&1; then
    shasum -a 256 "$1" | awk '{print $1}'
  elif command -v sha256sum >/dev/null 2>&1; then
    sha256sum "$1" | awk '{print $1}'
  else
    printf 'unavailable (no shasum/sha256sum)'
  fi
}

do_check() {
  printf 'check: pinned MoltenVK %s (registered, not downloaded by this script)\n' \
    "${PINNED_VERSION}"
  printf 'check: host is %s; probe is local-filesystem only, nothing downloaded\n' \
    "$(uname -s)"
  local found=""
  local lib
  while IFS= read -r lib; do
    if [[ -f "${lib}" ]]; then
      found="${lib}"
      break
    fi
    printf 'check: absent  %s\n' "${lib}"
  done <<EOF
$(candidate_libs)
EOF
  if [[ -n "${found}" ]]; then
    printf 'WF_MVK_FOUND: %s\n' "${found}"
    printf 'check: size %s bytes, sha256 %s\n' \
      "$(wc -c < "${found}" | tr -d ' ')" "$(sha256_of "${found}")"
    printf 'check: record path/version/sha256 in docs/DEPENDENCIES.md; '
    printf 'linking/running on a Mac is still NOT_VERIFIED until built and run there\n'
    return 0
  fi
  printf 'WF_MVK_NOT_FOUND: no libMoltenVK.dylib in any probed location\n'
  printf 'check: this is expected before the owner-approved fetch; '
  printf 'CMake -DWF_ENABLE_MOLTENVK=ON will warn by name and stay disabled, never auto-download\n'
  printf 'check: OK (static probe only; MoltenVK NOT_VERIFIED on this host)\n'
  if [[ "${REQUIRE}" -eq 1 ]]; then
    err WF_MVK_E_REQUIRED_ABSENT \
      "MoltenVK required (--require) but not found; fetch needs owner approval: $0 --fetch --owner-approved"
  fi
  return 0
}

do_fetch() {
  if [[ "${OWNER_APPROVED}" -ne 1 ]]; then
    err WF_MVK_E_NO_OWNER_APPROVAL \
      "refusing to download MoltenVK ${PINNED_VERSION}: zero-budget rule -- real download needs the owner's nod first, then re-run: $0 --fetch --owner-approved"
  fi
  if [[ "$(uname -s)" != "Darwin" ]]; then
    err WF_MVK_E_NOT_DARWIN \
      "MoltenVK fetch targets macOS (host is $(uname -s)); use --check for the static probe on this host"
  fi
  command -v curl >/dev/null 2>&1 || err WF_MVK_E_NO_CURL \
    "curl not found; install Xcode Command Line Tools or fetch manually per docs/DEPENDENCIES.md"
  local url="${RELEASE_BASE}/${ASSET}"
  printf 'fetch: %s\n' "${url}"
  printf 'fetch: confirm this release/asset exists on the KhronosGroup/MoltenVK releases page; '
  printf 'if the asset name differs, stop and update the registration before downloading\n'
  mkdir -p "${VENDOR_DIR}"
  local tarball="${VENDOR_DIR}/${ASSET}"
  if ! curl -fL --progress-bar -o "${tarball}" "${url}"; then
    err WF_MVK_E_DOWNLOAD_FAILED \
      "download failed for ${url}; verify release ${PINNED_VERSION} and asset name on GitHub, update docs/DEPENDENCIES.md, do not guess a SHA"
  fi
  printf 'fetch: tarball sha256 %s\n' "$(sha256_of "${tarball}")"
  printf 'fetch: record that SHA-256 + actual version in docs/DEPENDENCIES.md before first use\n'
  if ! tar -xf "${tarball}" -C "${VENDOR_DIR}"; then
    err WF_MVK_E_EXTRACT_FAILED \
      "could not extract ${tarball}; inspect the archive layout manually, nothing was linked"
  fi
  printf 'fetch: extracted under %s (gitignored, never commit it)\n' "${VENDOR_DIR}"
  do_check
  printf 'fetch: next: cmake -DWF_ENABLE_MOLTENVK=ON -DWF_MOLTENVK_ROOT=%s ; Mac link/run NOT_VERIFIED until built and run there\n' \
    "${VENDOR_DIR}"
}

case "${MODE}" in
  check) do_check ;;
  fetch) do_fetch ;;
esac
