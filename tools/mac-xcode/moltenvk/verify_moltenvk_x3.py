#!/usr/bin/env python3
"""Static verifier for the X3 MoltenVK registration.

Runs on any OS (the preparation VM is Linux, no Mac/Metal):
  1. bash -n on check_moltenvk.sh;
  2. --check probes locally, downloads nothing, and names its
     result (WF_MVK_FOUND / WF_MVK_NOT_FOUND);
  3. --fetch without --owner-approved refuses by name
     (WF_MVK_E_NO_OWNER_APPROVAL) and creates no vendor dir;
  4. CMakeLists.txt: WF_ENABLE_MOLTENVK defaults OFF, the
     lookup is APPLE-gated with a named not-found warning,
     and no FetchContent pulls MoltenVK;
  5. docs/DEPENDENCIES.md registration carries the pinned
     version, Apache-2.0, the to-be-recorded SHA wording and
     NOT_VERIFIED, with no fabricated 64-hex SHA in the X3
     section;
  6. .gitignore covers the local vendor landing zone;
  7. README documents the approval gate and NOT_VERIFIED.

This is static evidence only. Downloading, linking and
running MoltenVK on a real Mac stays NOT_VERIFIED (X3
acceptance) until the owner approves the fetch, runs it
there and reports back.
"""

import re
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
SCRIPT = HERE / "check_moltenvk.sh"
README = HERE / "README.md"
CMAKE = REPO / "CMakeLists.txt"
DEPS = REPO / "docs" / "DEPENDENCIES.md"
GITIGNORE = REPO / ".gitignore"
VENDOR = REPO / "third_party" / "moltenvk-local"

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
        args, capture_output=True, text=True, timeout=60)


def main():
    for path, label in [
            (SCRIPT, "check_moltenvk.sh exists"),
            (README, "moltenvk README.md exists"),
            (CMAKE, "CMakeLists.txt exists"),
            (DEPS, "docs/DEPENDENCIES.md exists")]:
        check(path.is_file(), label)
    if failures:
        return finish()

    proc = run(["bash", "-n", str(SCRIPT)])
    check(proc.returncode == 0,
          "bash -n check_moltenvk.sh (%s)" % proc.stderr.strip())

    proc = run(["bash", str(SCRIPT), "--check"])
    out = proc.stdout + proc.stderr
    check(proc.returncode == 0, "--check exits 0")
    check("WF_MVK_FOUND" in out or "WF_MVK_NOT_FOUND" in out,
          "--check names its result (FOUND/NOT_FOUND)")
    check("NOT_VERIFIED" in out,
          "--check states NOT_VERIFIED, no Mac claim")
    check("curl" not in out and "downloading" not in out.lower(),
          "--check downloads nothing")

    vendor_before = VENDOR.exists()
    proc = run(["bash", str(SCRIPT), "--fetch"])
    out = proc.stdout + proc.stderr
    check(proc.returncode != 0,
          "--fetch without approval exits nonzero")
    check("WF_MVK_E_NO_OWNER_APPROVAL" in out,
          "--fetch without approval refuses by name")
    check(VENDOR.exists() == vendor_before,
          "refused --fetch created no vendor directory")

    proc = run(["bash", str(SCRIPT), "--bogus"])
    check(proc.returncode != 0
          and "WF_MVK_E_BAD_ARG" in proc.stdout + proc.stderr,
          "unknown argument refuses by name")

    cmake = CMAKE.read_text(encoding="utf-8")
    check(re.search(
        r'option\(WF_ENABLE_MOLTENVK\s+"[^"]*"\s+OFF\)', cmake)
        is not None,
        "CMake WF_ENABLE_MOLTENVK defaults OFF")
    check("find_library(WF_MOLTENVK_LIBRARY" in cmake
          and "MoltenVK" in cmake,
          "CMake find_library MoltenVK lookup present")
    check("WF_MOLTENVK_NOT_FOUND" in cmake,
          "CMake not-found path warns by name")
    check("WF_HAVE_MOLTENVK" in cmake,
          "CMake defines WF_HAVE_MOLTENVK only when found")
    molten_fetch = [
        line for line in cmake.splitlines()
        if "FetchContent" in line and "molten" in line.lower()]
    check(not molten_fetch,
          "no FetchContent auto-download of MoltenVK")

    deps = DEPS.read_text(encoding="utf-8")
    x3 = deps.split("## X3 MoltenVK", 1)
    check(len(x3) == 2, "DEPENDENCIES.md has X3 MoltenVK section")
    if len(x3) == 2:
        section = x3[1]
        for needle, label in [
                ("KhronosGroup/MoltenVK", "source registered"),
                ("v1.2.11", "pinned version v1.2.11 registered"),
                ("Apache-2.0", "license Apache-2.0 registered"),
                ("待获取时记录", "SHA marked to-be-recorded"),
                ("NOT_VERIFIED", "Mac NOT_VERIFIED stated"),
                ("Homebrew", "Homebrew alternative recorded"),
                ("原生 Metal", "native Metal long-term route noted")]:
            check(needle in section, "X3 registration: %s" % label)
        check(re.search(r"\b[0-9a-f]{64}\b", section) is None,
              "X3 section invents no SHA-256")

    gitignore = GITIGNORE.read_text(encoding="utf-8")
    check("third_party/moltenvk-local/" in gitignore,
          ".gitignore covers third_party/moltenvk-local/")

    readme = README.read_text(encoding="utf-8")
    for needle, label in [
            ("--owner-approved", "README documents approval gate"),
            ("NOT_VERIFIED", "README states NOT_VERIFIED"),
            ("未下载、未链接、未运行", "README states not downloaded/linked/run")]:
        check(needle in readme, label)

    return finish()


def finish():
    print("verify_moltenvk_x3: %d checks, %d failures"
          % (checks, len(failures)))
    if failures:
        for label in failures:
            print("FAIL %s" % label)
        return 1
    print("verify_moltenvk_x3: OK (static only; Mac "
          "download/link/run NOT_VERIFIED)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
