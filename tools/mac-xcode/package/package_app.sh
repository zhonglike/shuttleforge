#!/usr/bin/env bash
# Shuttleforge X5: assemble / validate a macOS .app bundle
# (editor or game), ad-hoc sign it, and print the notarization
# path assessment. Plan: docs/design/MAC_XCODE_METAL_PLAN.md (X5).
#
# Input is an already-built .app (CMake MACOSX_BUNDLE output from
# the X1 Xcode build) or a bare executable; this script never
# builds. It assembles a standard bundle:
#   <Name>.app/Contents/MacOS/<executable>
#   <Name>.app/Contents/Info.plist   (expanded from the shared
#                                     tools/mac-xcode/Info.plist.in)
#   <Name>.app/Contents/Resources/   (resource manifest, checked
#                                     item by item; missing = named
#                                     refusal, nothing half-copied)
#
# Signing here is ad-hoc only (codesign --sign -): enough for the
# owner's own Mac (right-click > Open once if Gatekeeper asks).
# Ad-hoc signing does NOT pass Gatekeeper notarization for
# distribution. Real Developer ID signing + notarization needs the
# owner's Apple ID / Developer ID certificate / app-specific
# password: those credentials belong to the owner, this script
# NEVER asks for, reads, or stores them; --notarize-plan only
# prints the checklist the owner would run by hand.
#
# Icon: there is no formal app icon yet (formal_assets=0). Without
# --icon the bundle carries Resources/ICON_PLACEHOLDER.txt saying
# so and macOS shows its generic default icon; the placeholder is
# never dressed up as a formal icon.
#
# Real packaging runs on macOS only (named refusal elsewhere).
# --check / --dry-run / --notarize-plan are static modes that run
# on any OS and only validate layout + print the plan; they are
# not Mac evidence. Mac packaging stays NOT_VERIFIED until the
# owner runs this on a real Mac and reports back (codesign verify
# output + double-click screenshot).
#
# This script never deletes files: an existing output without
# --force is a named refusal, and --force overwrites files in
# place (stale files from a previous bundle are left and called
# out, not silently removed).
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../../.." && pwd)"
PLIST_TEMPLATE="${SCRIPT_DIR}/../Info.plist.in"

APP_KIND="editor"          # editor | game
INPUT=""                   # built .app dir or bare executable
OUTPUT=""                  # default: <repo>/dist-app/<Name>.app
VERSION=""                 # default: project VERSION in CMakeLists.txt
DEPLOYMENT_TARGET="${WF_MACOS_DEPLOYMENT_TARGET:-13.0}"
ICON=""                    # optional .icns; absent = placeholder
FORCE=0
MODE="package"             # package | check | dry-run | notarize-plan
EXTRA_RESOURCES=()
USE_DEFAULT_RESOURCES=1

# Bundle identity. Must match the CMake APPLE block (X1) exactly;
# verify_package_x5.py greps both sides and fails on drift.
BUNDLE_NAME=""
BUNDLE_ID=""
EXECUTABLE_NAME=""

resolve_app_kind() {
  case "${APP_KIND}" in
    editor)
      BUNDLE_NAME="Shuttleforge Editor"
      BUNDLE_ID="tech.zhonglike.shuttleforge.editor"
      EXECUTABLE_NAME="weftforge_editor"
      ;;
    game)
      BUNDLE_NAME="Shuttleforge Game"
      BUNDLE_ID="tech.zhonglike.shuttleforge.game"
      EXECUTABLE_NAME="weftforge_game"
      ;;
    *)
      err WF_PKG_E_BAD_APP "--app must be 'editor' or 'game' (got '${APP_KIND}')"
      ;;
  esac
}

# Default resource manifest (repo-relative sources, copied into
# Contents/Resources/ under their basename). Every entry is checked
# for existence before anything is created; a missing entry is a
# named refusal, never a silently thinner bundle.
#   Shader.metal  native Metal shader source (beach-loop precedent,
#                 native/macos-beach-loop/build.command copies the
#                 same file into its bundle Resources)
#   LICENSE       project licence text shipped with the bundle
DEFAULT_RESOURCES=(
  "native/macos-beach-loop/Sources/Shader.metal"
  "LICENSE"
)

err() {
  # err <NAMED_CODE> <message...>
  local code="$1"; shift
  printf 'package_app: %s: %s\n' "${code}" "$*" >&2
  exit 1
}

usage() {
  cat <<'EOF'
Usage: tools/mac-xcode/package/package_app.sh [options]

Assemble a standard .app bundle from an already-built editor/game
.app or bare executable, expand Info.plist from the shared
tools/mac-xcode/Info.plist.in template, copy the resource manifest
into Contents/Resources, ad-hoc sign, and verify the signature.
Real packaging requires macOS; --check/--dry-run/--notarize-plan
run anywhere and only print the plan (static self-check, not Mac
evidence; Mac packaging is NOT_VERIFIED until run on a real Mac).

Options:
  --app editor|game     Which bundle (default: editor).
                        editor: "Shuttleforge Editor.app",
                          tech.zhonglike.shuttleforge.editor
                        game:   "Shuttleforge Game.app",
                          tech.zhonglike.shuttleforge.game
  --input PATH          Built .app directory or bare executable
                        (required for real packaging; optional in
                        --check/--dry-run, validated if given).
  --output PATH         Output .app path (default:
                        <repo>/dist-app/<Bundle Name>.app;
                        dist-app/ is gitignored).
  --version VER         CFBundleShortVersionString/CFBundleVersion
                        (default: project VERSION from CMakeLists.txt).
  --deployment-target V LSMinimumSystemVersion (default: 13.0, or
                        $WF_MACOS_DEPLOYMENT_TARGET).
  --icon PATH.icns      Formal app icon. Without it the bundle gets
                        an explicit ICON_PLACEHOLDER.txt and the
                        macOS generic default icon (formal_assets=0;
                        placeholder is not a formal icon).
  --resource PATH       Extra file copied into Contents/Resources/
                        (repeatable; checked to exist, missing is a
                        named refusal). Defaults already include
                        Shader.metal and LICENSE.
  --no-default-resources
                        Skip the default resource manifest.
  --force               Overwrite an existing output bundle in
                        place. Without --force an existing output
                        is refused by name. Files are never deleted;
                        stale files in a reused bundle stay and are
                        called out in the output.
  --check               Static self-check: template keys, bundle id
                        vs CMake, resource manifest existence, and
                        the printed packaging/signing plan.
  --dry-run             Print the exact commands real packaging
                        would run, then exit.
  --notarize-plan       Print the Developer ID + notarization
                        checklist only. Credentials (Apple ID,
                        Developer ID certificate, app-specific
                        password) belong to the owner; this script
                        never asks for or stores them.
  -h, --help            Show this help.

Signing is ad-hoc only (codesign --force --deep --sign -) plus
codesign --verify --deep --strict and an spctl assessment.
Ad-hoc does not pass Gatekeeper notarization: on the owner's own
Mac use right-click > Open if asked; distribution needs the
--notarize-plan path done by the owner.
EOF
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --app)
      [[ $# -ge 2 ]] || err WF_PKG_E_BAD_ARG "--app needs a value (editor or game)"
      APP_KIND="$2"; shift 2 ;;
    --input)
      [[ $# -ge 2 ]] || err WF_PKG_E_BAD_ARG "--input needs a path (built .app or bare executable)"
      INPUT="$2"; shift 2 ;;
    --output)
      [[ $# -ge 2 ]] || err WF_PKG_E_BAD_ARG "--output needs a .app path"
      OUTPUT="$2"; shift 2 ;;
    --version)
      [[ $# -ge 2 ]] || err WF_PKG_E_BAD_ARG "--version needs a version like 0.6.0"
      VERSION="$2"; shift 2 ;;
    --deployment-target)
      [[ $# -ge 2 ]] || err WF_PKG_E_BAD_ARG "--deployment-target needs a version like 13.0"
      DEPLOYMENT_TARGET="$2"; shift 2 ;;
    --icon)
      [[ $# -ge 2 ]] || err WF_PKG_E_BAD_ARG "--icon needs a .icns path"
      ICON="$2"; shift 2 ;;
    --resource)
      [[ $# -ge 2 ]] || err WF_PKG_E_BAD_ARG "--resource needs a file path"
      EXTRA_RESOURCES+=("$2"); shift 2 ;;
    --no-default-resources) USE_DEFAULT_RESOURCES=0; shift ;;
    --force) FORCE=1; shift ;;
    --check) MODE="check"; shift ;;
    --dry-run) MODE="dry-run"; shift ;;
    --notarize-plan) MODE="notarize-plan"; shift ;;
    -h|--help) usage; exit 0 ;;
    *) err WF_PKG_E_BAD_ARG "unknown argument: $1 (see --help)" ;;
  esac
done

resolve_app_kind

if [[ ! "${DEPLOYMENT_TARGET}" =~ ^[0-9]+\.[0-9]+$ ]]; then
  err WF_PKG_E_BAD_DEPLOYMENT_TARGET \
    "deployment target '${DEPLOYMENT_TARGET}' is not of the form MAJOR.MINOR (e.g. 13.0)"
fi

# Version: explicit flag wins; otherwise read project VERSION from
# CMakeLists.txt so the bundle never drifts from the build truth.
if [[ -z "${VERSION}" ]]; then
  VERSION="$(sed -n 's/^[[:space:]]*VERSION[[:space:]]*\([0-9][0-9.]*\).*/\1/p' \
    "${REPO_ROOT}/CMakeLists.txt" 2>/dev/null | head -n 1 || true)"
  [[ -n "${VERSION}" ]] || err WF_PKG_E_VERSION_UNKNOWN \
    "could not read project VERSION from CMakeLists.txt; pass --version explicitly"
fi
if [[ ! "${VERSION}" =~ ^[0-9]+(\.[0-9]+)*$ ]]; then
  err WF_PKG_E_BAD_VERSION "version '${VERSION}' is not numeric dotted form (e.g. 0.6.0)"
fi

if [[ -z "${OUTPUT}" ]]; then
  OUTPUT="${REPO_ROOT}/dist-app/${BUNDLE_NAME}.app"
fi
case "${OUTPUT}" in
  *.app) ;;
  *) err WF_PKG_E_BAD_OUTPUT "output '${OUTPUT}' does not end in .app" ;;
esac

# --- Resource manifest (absolute source paths) -------------------------
RESOURCES=()
if [[ "${USE_DEFAULT_RESOURCES}" -eq 1 ]]; then
  for _r in "${DEFAULT_RESOURCES[@]}"; do
    RESOURCES+=("${REPO_ROOT}/${_r}")
  done
fi
if [[ ${#EXTRA_RESOURCES[@]} -gt 0 ]]; then
  for _r in "${EXTRA_RESOURCES[@]}"; do
    case "${_r}" in
      /*) RESOURCES+=("${_r}") ;;
      *)  RESOURCES+=("${REPO_ROOT}/${_r}") ;;
    esac
  done
fi

# --- Preflight (all modes; before anything is created) ----------------
# Template, bundle-id-vs-CMake, every resource, icon, and (if given)
# the input are validated up front so a refusal never leaves a
# half-assembled bundle behind.
preflight() {
  [[ -f "${PLIST_TEMPLATE}" ]] || err WF_PKG_E_TEMPLATE_MISSING \
    "Info.plist template missing: ${PLIST_TEMPLATE} (shared X1 template, tools/mac-xcode/Info.plist.in)"
  local key
  for key in CFBundleName CFBundleIdentifier CFBundleExecutable \
             CFBundlePackageType CFBundleShortVersionString \
             CFBundleVersion LSMinimumSystemVersion; do
    grep -q "<key>${key}</key>" "${PLIST_TEMPLATE}" || err WF_PKG_E_TEMPLATE_MISSING \
      "Info.plist template ${PLIST_TEMPLATE} lacks required key ${key}"
  done
  printf 'check: Info.plist.in template present, required keys present\n'

  local cmakelists="${REPO_ROOT}/CMakeLists.txt"
  [[ -f "${cmakelists}" ]] || err WF_PKG_E_REPO_LAYOUT \
    "CMakeLists.txt not found at ${cmakelists}; script must live in tools/mac-xcode/package/ of the repo"
  grep -Fq "\"${BUNDLE_ID}\"" "${cmakelists}" || err WF_PKG_E_BUNDLE_ID_DRIFT \
    "bundle id ${BUNDLE_ID} not found in CMakeLists.txt APPLE block; script and CMake disagree"
  printf 'check: bundle id %s matches CMakeLists.txt\n' "${BUNDLE_ID}"

  if [[ ${#RESOURCES[@]} -gt 0 ]]; then
    local res
    for res in "${RESOURCES[@]}"; do
      [[ -f "${res}" ]] || err WF_PKG_E_RESOURCE_MISSING \
        "resource manifest entry missing: ${res} (refusing to assemble a thinner bundle silently)"
      printf 'check: resource %s -> Contents/Resources/%s\n' \
        "${res#"${REPO_ROOT}"/}" "$(basename "${res}")"
    done
  else
    printf 'check: resource manifest empty (--no-default-resources, no --resource)\n'
  fi

  if [[ -n "${ICON}" ]]; then
    [[ -f "${ICON}" ]] || err WF_PKG_E_ICON_MISSING \
      "icon file not found: ${ICON}"
    case "${ICON}" in
      *.icns) ;;
      *) err WF_PKG_E_ICON_MISSING "icon '${ICON}' is not a .icns file" ;;
    esac
    printf 'check: formal icon %s -> Contents/Resources/AppIcon.icns\n' "${ICON}"
  else
    printf 'check: no formal icon (formal_assets=0); bundle will carry ICON_PLACEHOLDER.txt and use the macOS generic default icon -- placeholder, not a formal icon\n'
  fi

  if [[ -n "${INPUT}" ]]; then
    resolve_input_executable >/dev/null
    printf 'check: input %s (executable: %s)\n' "${INPUT}" "${INPUT_EXECUTABLE}"
  fi

  if [[ -e "${OUTPUT}" && "${FORCE}" -ne 1 ]]; then
    printf 'check: output %s already exists; real packaging would refuse (WF_PKG_E_OUTPUT_EXISTS) without --force\n' \
      "${OUTPUT}"
  fi
}

# Sets INPUT_EXECUTABLE or refuses by name. Input is either a built
# .app directory (executable under Contents/MacOS/) or a bare
# executable file.
INPUT_EXECUTABLE=""
resolve_input_executable() {
  [[ -e "${INPUT}" ]] || err WF_PKG_E_INPUT_MISSING \
    "input not found: ${INPUT} (build editor/game first, e.g. via tools/mac-xcode/gen_xcode_project.sh on a Mac)"
  if [[ -d "${INPUT}" ]]; then
    case "${INPUT}" in
      *.app) ;;
      *) err WF_PKG_E_INPUT_INVALID \
           "input directory '${INPUT}' is not a .app bundle; pass a built .app or a bare executable file" ;;
    esac
    local macos_dir="${INPUT}/Contents/MacOS"
    [[ -d "${macos_dir}" ]] || err WF_PKG_E_BUNDLE_STRUCTURE \
      "input bundle ${INPUT} has no Contents/MacOS directory; not a standard .app"
    if [[ -f "${macos_dir}/${EXECUTABLE_NAME}" ]]; then
      INPUT_EXECUTABLE="${macos_dir}/${EXECUTABLE_NAME}"
    else
      # Fall back to the single file under Contents/MacOS, if unique.
      local found=() f
      for f in "${macos_dir}"/*; do
        [[ -f "${f}" ]] && found+=("${f}")
      done
      if [[ ${#found[@]} -eq 1 ]]; then
        INPUT_EXECUTABLE="${found[0]}"
      else
        err WF_PKG_E_BUNDLE_STRUCTURE \
          "input bundle ${INPUT}: expected Contents/MacOS/${EXECUTABLE_NAME} (found ${#found[@]} files there); cannot pick an executable unambiguously"
      fi
    fi
  elif [[ -f "${INPUT}" ]]; then
    [[ -x "${INPUT}" ]] || err WF_PKG_E_INPUT_INVALID \
      "input file '${INPUT}' is not executable; pass a built .app or an executable binary"
    INPUT_EXECUTABLE="${INPUT}"
  else
    err WF_PKG_E_INPUT_INVALID \
      "input '${INPUT}' is neither a .app directory nor an executable file"
  fi
}

print_plan() {
  printf 'plan: app=%s bundle="%s" id=%s version=%s deployment=%s\n' \
    "${APP_KIND}" "${BUNDLE_NAME}" "${BUNDLE_ID}" "${VERSION}" "${DEPLOYMENT_TARGET}"
  printf 'plan: output %s\n' "${OUTPUT}"
  printf 'plan:   mkdir -p "%s/Contents/MacOS" "%s/Contents/Resources"\n' "${OUTPUT}" "${OUTPUT}"
  if [[ -n "${INPUT}" ]]; then
    printf 'plan:   cp "%s" "%s/Contents/MacOS/%s" && chmod +x\n' \
      "${INPUT_EXECUTABLE}" "${OUTPUT}" "${EXECUTABLE_NAME}"
  else
    printf 'plan:   cp <input executable> "%s/Contents/MacOS/%s" && chmod +x\n' \
      "${OUTPUT}" "${EXECUTABLE_NAME}"
  fi
  printf 'plan:   expand %s -> "%s/Contents/Info.plist" (name/id/executable/version/%s)\n' \
    "${PLIST_TEMPLATE}" "${OUTPUT}" "${DEPLOYMENT_TARGET}"
  if [[ ${#RESOURCES[@]} -gt 0 ]]; then
    local res
    for res in "${RESOURCES[@]}"; do
      printf 'plan:   cp "%s" "%s/Contents/Resources/%s"\n' \
        "${res}" "${OUTPUT}" "$(basename "${res}")"
    done
  fi
  if [[ -n "${ICON}" ]]; then
    printf 'plan:   cp "%s" "%s/Contents/Resources/AppIcon.icns" + PlistBuddy CFBundleIconFile=AppIcon\n' \
      "${ICON}" "${OUTPUT}"
  else
    printf 'plan:   write Contents/Resources/ICON_PLACEHOLDER.txt (formal_assets=0, generic default icon, placeholder not formal)\n'
  fi
  printf 'plan:   codesign --force --deep --sign - "%s"   (ad-hoc only)\n' "${OUTPUT}"
  printf 'plan:   codesign --verify --deep --strict --verbose=2 "%s"\n' "${OUTPUT}"
  printf 'plan:   spctl --assess --type execute --verbose "%s"   (ad-hoc: expected to be rejected by Gatekeeper notarization; owner self-use via right-click > Open)\n' \
    "${OUTPUT}"
}

print_notarize_plan() {
  cat <<EOF
Notarization path assessment for "${BUNDLE_NAME}.app" (${BUNDLE_ID}).
This is a checklist only: nothing below is executed by this script.
Every credential in it belongs to the owner. This script never asks
for, reads, or stores an Apple ID, a Developer ID certificate, or
an app-specific password; the owner runs these steps by hand on
their own Mac if distribution beyond their own machine is wanted.

Where we are now:
  - Ad-hoc signing (codesign --sign -) proves bundle integrity for
    local use only. It does NOT pass Gatekeeper notarization:
    a downloaded/quarantined copy will be blocked, and spctl
    --assess will reject it. Owner self-use workaround: right-click
    the .app > Open, once.
  - No paid Apple Developer Program membership is assumed
    (zero-budget rule). Developer ID + notarization require that
    membership; without it the ad-hoc / right-click path above is
    the ceiling, and that is an accepted state, not a bug.

Owner-run checklist for Developer ID + notarization (future):
  1. Enrol in the Apple Developer Program with the owner's Apple ID
     (paid; owner's decision, owner's payment).
  2. In Xcode / developer portal, create a "Developer ID
     Application" certificate; install it in the owner's keychain.
  3. Re-sign with hardened runtime and a secure timestamp:
       codesign --force --deep --options runtime --timestamp \\
         --sign "Developer ID Application: <owner team>" "${OUTPUT}"
     (Hardened runtime may need entitlements review first; not
     assessed here, NOT_VERIFIED.)
  4. Zip the bundle preserving the signature:
       ditto -c -k --keepParent "${OUTPUT}" "${BUNDLE_NAME}.zip"
  5. Create an app-specific password for the owner's Apple ID
     (appleid.apple.com) and store it in the owner's keychain
     profile by hand:
       xcrun notarytool store-credentials <profile-name> \\
         --apple-id <owner Apple ID> --team-id <owner team id>
     (notarytool prompts the owner for the app-specific password
     itself; it never passes through this script or this repo.)
  6. Submit and wait:
       xcrun notarytool submit "${BUNDLE_NAME}.zip" \\
         --keychain-profile <profile-name> --wait
  7. Staple the ticket and re-assess:
       xcrun stapler staple "${OUTPUT}"
       spctl --assess --type execute --verbose "${OUTPUT}"
     Only a stapled, spctl-accepted bundle may be described as
     notarized. Until the owner does all of this and reports the
     output back, notarization is NOT_VERIFIED / not done.
EOF
}

if [[ "${MODE}" == "notarize-plan" ]]; then
  print_notarize_plan
  exit 0
fi

if [[ "${MODE}" == "check" || "${MODE}" == "dry-run" ]]; then
  preflight
  print_plan
  printf '%s: host is %s; real packaging requires macOS (NOT_VERIFIED until run there and reported back)\n' \
    "${MODE}" "$(uname -s)"
  printf '%s: OK (static self-check only; nothing packaged, nothing signed)\n' "${MODE}"
  exit 0
fi

# --- Real packaging: macOS only, named refusals -------------------------
if [[ "$(uname -s)" != "Darwin" ]]; then
  err WF_PKG_E_NOT_DARWIN \
    "real .app packaging requires macOS (host is $(uname -s)). Use --check, --dry-run, or --notarize-plan for the static modes on this host."
fi

[[ -n "${INPUT}" ]] || err WF_PKG_E_INPUT_MISSING \
  "no --input given; pass the built .app or bare executable to package"

preflight
resolve_input_executable

if [[ -e "${OUTPUT}" && "${FORCE}" -ne 1 ]]; then
  err WF_PKG_E_OUTPUT_EXISTS \
    "output already exists: ${OUTPUT}. Refusing to overwrite silently; re-run with --force to overwrite in place (files are never deleted), or pick another --output."
fi
if [[ -e "${OUTPUT}" && "${FORCE}" -eq 1 ]]; then
  printf 'warning: --force reuses existing bundle %s in place; stale files from the previous bundle are NOT deleted and may remain\n' \
    "${OUTPUT}" >&2
fi

command -v codesign >/dev/null 2>&1 || err WF_PKG_E_NO_CODESIGN \
  "codesign not found; install Xcode or Command Line Tools (xcode-select --install)"

print_plan

mkdir -p "${OUTPUT}/Contents/MacOS" "${OUTPUT}/Contents/Resources"
cp "${INPUT_EXECUTABLE}" "${OUTPUT}/Contents/MacOS/${EXECUTABLE_NAME}"
chmod +x "${OUTPUT}/Contents/MacOS/${EXECUTABLE_NAME}"

# Expand Info.plist from the shared X1 template. Same variables
# CMake substitutes at generate time; any leftover ${...} is a
# named failure, not a quietly broken plist.
sed_escape() {
  printf '%s' "$1" | sed -e 's/[\\&|]/\\&/g'
}
sed \
  -e "s|\${MACOSX_BUNDLE_BUNDLE_NAME}|$(sed_escape "${BUNDLE_NAME}")|g" \
  -e "s|\${MACOSX_BUNDLE_GUI_IDENTIFIER}|$(sed_escape "${BUNDLE_ID}")|g" \
  -e "s|\${MACOSX_BUNDLE_EXECUTABLE_NAME}|$(sed_escape "${EXECUTABLE_NAME}")|g" \
  -e "s|\${MACOSX_BUNDLE_SHORT_VERSION_STRING}|$(sed_escape "${VERSION}")|g" \
  -e "s|\${MACOSX_BUNDLE_BUNDLE_VERSION}|$(sed_escape "${VERSION}")|g" \
  -e "s|\${CMAKE_OSX_DEPLOYMENT_TARGET}|$(sed_escape "${DEPLOYMENT_TARGET}")|g" \
  "${PLIST_TEMPLATE}" > "${OUTPUT}/Contents/Info.plist"
if grep -q '\${' "${OUTPUT}/Contents/Info.plist"; then
  err WF_PKG_E_PLIST_UNEXPANDED \
    "expanded Info.plist still contains an unsubstituted variable; template ${PLIST_TEMPLATE} and this script disagree"
fi
if command -v plutil >/dev/null 2>&1; then
  plutil -lint "${OUTPUT}/Contents/Info.plist" >/dev/null || err WF_PKG_E_PLIST_INVALID \
    "plutil -lint rejected ${OUTPUT}/Contents/Info.plist"
fi

if [[ ${#RESOURCES[@]} -gt 0 ]]; then
  for res in "${RESOURCES[@]}"; do
    cp "${res}" "${OUTPUT}/Contents/Resources/$(basename "${res}")"
    printf 'resource: Contents/Resources/%s\n' "$(basename "${res}")"
  done
fi

if [[ -n "${ICON}" ]]; then
  cp "${ICON}" "${OUTPUT}/Contents/Resources/AppIcon.icns"
  /usr/libexec/PlistBuddy -c "Add :CFBundleIconFile string AppIcon" \
    "${OUTPUT}/Contents/Info.plist" 2>/dev/null \
    || /usr/libexec/PlistBuddy -c "Set :CFBundleIconFile AppIcon" \
         "${OUTPUT}/Contents/Info.plist" \
    || err WF_PKG_E_PLIST_INVALID \
         "PlistBuddy could not set CFBundleIconFile in ${OUTPUT}/Contents/Info.plist"
  printf 'icon: formal icon installed as Contents/Resources/AppIcon.icns\n'
else
  cat > "${OUTPUT}/Contents/Resources/ICON_PLACEHOLDER.txt" <<'EOF'
ICON PLACEHOLDER -- this bundle has no formal app icon yet
(formal_assets=0). macOS shows its generic default application
icon. This file exists so the placeholder state is explicit in
the bundle itself; it is not a formal icon and must not be
presented as one. Package with --icon <file.icns> once a formal
icon exists.
EOF
  printf 'icon: PLACEHOLDER (formal_assets=0, no formal icon; generic macOS default icon will show)\n'
fi

# Ad-hoc sign, then verify. Signing failure and verify failure are
# named hard failures; the spctl assessment is expected to reject
# an ad-hoc bundle and is reported, not fatal.
if ! codesign --force --deep --sign - "${OUTPUT}"; then
  err WF_PKG_E_SIGN_FAILED \
    "ad-hoc codesign failed for ${OUTPUT} (see output above)"
fi
printf 'signed: ad-hoc (codesign --force --deep --sign -)\n'

if ! codesign --verify --deep --strict --verbose=2 "${OUTPUT}"; then
  err WF_PKG_E_VERIFY_FAILED \
    "codesign --verify --deep --strict rejected ${OUTPUT} (see output above)"
fi
printf 'verified: codesign --verify --deep --strict passed\n'

if spctl --assess --type execute --verbose "${OUTPUT}"; then
  printf 'spctl: accepted (unexpected for ad-hoc; report this output back verbatim)\n'
else
  printf 'spctl: rejected, as expected for ad-hoc signing -- ad-hoc does not pass Gatekeeper notarization. Owner self-use: right-click the .app > Open once. Distribution needs the owner-run Developer ID + notarization path (--notarize-plan).\n'
fi

printf 'packaged: %s (version %s, deployment %s, icon %s)\n' \
  "${OUTPUT}" "${VERSION}" "${DEPLOYMENT_TARGET}" \
  "$([[ -n "${ICON}" ]] && printf 'formal' || printf 'PLACEHOLDER formal_assets=0')"
printf 'next: double-click it on this Mac, screenshot the result, and report codesign verify output + screenshot back; until then Mac packaging is NOT_VERIFIED.\n'
