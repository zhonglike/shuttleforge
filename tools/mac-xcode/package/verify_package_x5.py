#!/usr/bin/env python3
"""Static verifier for the X5 .app packaging tool.

Runs on any OS (the preparation VM is Linux, no Mac/Xcode):
  1. package_app.sh exists, is executable, passes bash -n,
     uses set -euo pipefail;
  2. every named WF_PKG_E_* refusal is present in the script;
  3. no credential solicitation (no password prompt, no keychain
     read, no Apple ID / password env consumption) and no
     dangerous deletion (no rm at all);
  4. Info.plist.in template carries the required keys;
  5. bundle ids in the script match CMakeLists.txt APPLE block
     verbatim (editor/game), deployment target pinned 13.0;
  6. ad-hoc sign / verify / spctl / notarytool-plan strings and
     the icon-placeholder formal_assets=0 marking are present;
  7. --check / --dry-run / --notarize-plan / --help run clean
     here and create no dist-app output;
  8. named refusals actually fire: bad --app, missing input,
     missing resource, missing icon, and (off macOS) real
     packaging refuses WF_PKG_E_NOT_DARWIN;
  9. .gitignore covers dist-app/ and *.app/;
 10. README + plan doc carry the placeholder marking, the
     ad-hoc vs notarization distinction and NOT_VERIFIED.

This is static evidence only. Assembling, signing and opening
the .app on a real Mac stays NOT_VERIFIED (X5 acceptance)
until the owner runs it there and reports back.
"""

import os
import platform
import re
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
SCRIPT = HERE / "package_app.sh"
README = HERE / "README.md"
TEMPLATE = HERE.parent / "Info.plist.in"
CMAKE = REPO / "CMakeLists.txt"
GITIGNORE = REPO / ".gitignore"
PLAN = REPO / "docs" / "design" / "MAC_XCODE_METAL_PLAN.md"

NAMED_ERRORS = [
    "WF_PKG_E_BAD_ARG",
    "WF_PKG_E_BAD_APP",
    "WF_PKG_E_BAD_DEPLOYMENT_TARGET",
    "WF_PKG_E_BAD_VERSION",
    "WF_PKG_E_BAD_OUTPUT",
    "WF_PKG_E_VERSION_UNKNOWN",
    "WF_PKG_E_NOT_DARWIN",
    "WF_PKG_E_INPUT_MISSING",
    "WF_PKG_E_INPUT_INVALID",
    "WF_PKG_E_BUNDLE_STRUCTURE",
    "WF_PKG_E_TEMPLATE_MISSING",
    "WF_PKG_E_BUNDLE_ID_DRIFT",
    "WF_PKG_E_REPO_LAYOUT",
    "WF_PKG_E_RESOURCE_MISSING",
    "WF_PKG_E_ICON_MISSING",
    "WF_PKG_E_OUTPUT_EXISTS",
    "WF_PKG_E_NO_CODESIGN",
    "WF_PKG_E_SIGN_FAILED",
    "WF_PKG_E_VERIFY_FAILED",
    "WF_PKG_E_PLIST_UNEXPANDED",
    "WF_PKG_E_PLIST_INVALID",
]

PLIST_KEYS = [
    "CFBundleName",
    "CFBundleDisplayName",
    "CFBundleIdentifier",
    "CFBundleExecutable",
    "CFBundlePackageType",
    "CFBundleShortVersionString",
    "CFBundleVersion",
    "LSMinimumSystemVersion",
    "NSHighResolutionCapable",
    "NSPrincipalClass",
]

BUNDLE_IDS = [
    "tech.zhonglike.shuttleforge.editor",
    "tech.zhonglike.shuttleforge.game",
]

failures = []
checks = 0


def check(ok, label):
    global checks
    checks += 1
    print("%s %s" % ("ok  " if ok else "FAIL", label))
    if not ok:
        failures.append(label)


def run(args):
    return subprocess.run(
        args, capture_output=True, text=True, timeout=60, cwd=str(REPO))


def main():
    for path, label in [
            (SCRIPT, "package_app.sh exists"),
            (README, "package README.md exists"),
            (TEMPLATE, "shared Info.plist.in template exists"),
            (PLAN, "MAC_XCODE_METAL_PLAN.md exists")]:
        check(path.is_file(), label)
    if failures:
        return finish()

    check(os.access(SCRIPT, os.X_OK), "package_app.sh is executable")
    script = SCRIPT.read_text(encoding="utf-8")
    readme = README.read_text(encoding="utf-8")
    template = TEMPLATE.read_text(encoding="utf-8")
    cmake = CMAKE.read_text(encoding="utf-8")
    gitignore = GITIGNORE.read_text(encoding="utf-8")
    plan = PLAN.read_text(encoding="utf-8")

    r = run(["bash", "-n", str(SCRIPT)])
    check(r.returncode == 0, "bash -n package_app.sh")
    check("set -euo pipefail" in script, "script uses set -euo pipefail")

    for code in NAMED_ERRORS:
        check(code in script, "named refusal present: %s" % code)

    # No credential solicitation: the script must never prompt for,
    # read from the keychain, or consume credential env vars. The
    # notarization checklist may *mention* credentials (owner-run),
    # but no line may collect them.
    check(not re.search(r"\bread\s+-[a-z]*s", script),
          "no silent password prompt (read -s)")
    check("security find-" not in script and "security unlock" not in script,
          "no keychain credential read")
    check(not re.search(r"\$\{?WF_[A-Z_]*(PASSWORD|APPLE_ID|TEAM_ID)", script),
          "no credential env var consumption")
    check("never asks" in script and "绝不" in readme,
          "credential ownership stated (script + README)")
    check("--sign -" in script, "ad-hoc signing identity '-' used")
    check(not re.search(r'codesign[^\n]*--sign\s+"Developer', script),
          "no Developer ID signing executed by script")

    # No deletion at all: overwrite is in-place, --force gated.
    check(not re.search(r"(?m)^\s*rm\s", script), "script contains no rm command")
    check("rm -rf" not in script, "script contains no rm -rf")

    for key in PLIST_KEYS:
        check("<key>%s</key>" % key in template,
              "Info.plist.in key present: %s" % key)
    for var in ["MACOSX_BUNDLE_BUNDLE_NAME", "MACOSX_BUNDLE_GUI_IDENTIFIER",
                "MACOSX_BUNDLE_EXECUTABLE_NAME",
                "MACOSX_BUNDLE_SHORT_VERSION_STRING",
                "MACOSX_BUNDLE_BUNDLE_VERSION",
                "CMAKE_OSX_DEPLOYMENT_TARGET"]:
        check("${%s}" % var in template and var in script,
              "template variable expanded by script: %s" % var)

    for bid in BUNDLE_IDS:
        check('"%s"' % bid in cmake, "bundle id in CMakeLists.txt: %s" % bid)
        check(bid in script, "bundle id in package_app.sh: %s" % bid)
        check(bid in readme, "bundle id in README: %s" % bid)
    check("13.0" in script and "13.0" in readme,
          "deployment target 13.0 pinned (script + README)")

    for needle, label in [
            ("codesign --force --deep --sign -", "ad-hoc sign step"),
            ("codesign --verify --deep --strict", "signature verify step"),
            ("spctl --assess --type execute", "spctl assessment step"),
            ("notarytool", "notarization checklist mentions notarytool"),
            ("stapler staple", "notarization checklist mentions stapler"),
            ("ICON_PLACEHOLDER", "icon placeholder file"),
            ("formal_assets=0", "formal_assets=0 marking"),
            ("Shader.metal", "Shader.metal in resource manifest"),
            ("Contents/Resources", "Resources bundle path"),
            ("Contents/MacOS", "MacOS bundle path"),
            ("NOT_VERIFIED", "NOT_VERIFIED wording")]:
        check(needle in script, "script contains %s (%s)" % (label, needle))

    for needle, label in [
            ("formal_assets=0", "README icon placeholder marking"),
            ("Gatekeeper", "README Gatekeeper distinction"),
            ("右键", "README right-click-open owner path"),
            ("NOT_VERIFIED", "README NOT_VERIFIED list"),
            ("codesign --verify", "README owner acceptance verify step"),
            ("截图", "README owner acceptance screenshot step")]:
        check(needle in readme, "README contains %s (%s)" % (label, needle))

    check("dist-app/" in gitignore, ".gitignore covers dist-app/")
    check("*.app/" in gitignore, ".gitignore covers *.app/")

    x5 = plan.split("X5", 1)[-1] if "X5" in plan else ""
    check("tools/mac-xcode/package/" in plan,
          "plan doc X5 points at tools/mac-xcode/package/")
    check("NOT_VERIFIED" in x5, "plan doc X5 keeps NOT_VERIFIED wording")

    # Static modes run here and create nothing.
    dist_app = REPO / "dist-app"
    existed_before = dist_app.exists()
    r = run([str(SCRIPT), "--check"])
    check(r.returncode == 0, "--check exits 0")
    check("formal_assets=0" in r.stdout, "--check prints icon placeholder marking")
    check("codesign --force --deep --sign -" in r.stdout,
          "--check prints ad-hoc sign plan")
    check("NOT_VERIFIED" in r.stdout, "--check prints NOT_VERIFIED")
    r = run([str(SCRIPT), "--app", "game", "--dry-run"])
    check(r.returncode == 0, "--app game --dry-run exits 0")
    check("tech.zhonglike.shuttleforge.game" in r.stdout,
          "--dry-run game bundle id")
    r = run([str(SCRIPT), "--notarize-plan"])
    check(r.returncode == 0, "--notarize-plan exits 0")
    check("notarytool" in r.stdout and "never asks" in r.stdout,
          "--notarize-plan prints checklist + credential ownership")
    r = run([str(SCRIPT), "--help"])
    check(r.returncode == 0 and "Usage:" in r.stdout, "--help exits 0")
    check(dist_app.exists() == existed_before,
          "static modes created no dist-app output")

    # Named refusals actually fire.
    cases = [
        (["--app", "bogus", "--check"], "WF_PKG_E_BAD_APP"),
        (["--input", "/nonexistent-wf-pkg", "--check"],
         "WF_PKG_E_INPUT_MISSING"),
        (["--resource", "nonexistent-wf-pkg.txt", "--check"],
         "WF_PKG_E_RESOURCE_MISSING"),
        (["--icon", "/nonexistent-wf-pkg.icns", "--check"],
         "WF_PKG_E_ICON_MISSING"),
        (["--deployment-target", "banana", "--check"],
         "WF_PKG_E_BAD_DEPLOYMENT_TARGET"),
        (["--output", "not-an-app", "--check"], "WF_PKG_E_BAD_OUTPUT"),
        (["--bogus-flag"], "WF_PKG_E_BAD_ARG"),
    ]
    for args, code in cases:
        r = run([str(SCRIPT)] + args)
        check(r.returncode != 0 and code in r.stderr,
              "refusal fires: %s (%s)" % (code, " ".join(args)))
    if platform.system() != "Darwin":
        r = run([str(SCRIPT), "--input", "/bin/true"])
        check(r.returncode != 0 and "WF_PKG_E_NOT_DARWIN" in r.stderr,
              "refusal fires: WF_PKG_E_NOT_DARWIN (real packaging off macOS)")
    else:
        print("skip WF_PKG_E_NOT_DARWIN live check (host is macOS)")

    return finish()


def finish():
    print("verify_package_x5: %d checks, %d failures" % (checks, len(failures)))
    if failures:
        for label in failures:
            print("FAIL %s" % label)
        return 1
    print("verify_package_x5: ALL PASS (static only; Mac packaging NOT_VERIFIED)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
