#!/usr/bin/env python3
"""ADR-0007 build-isolation audit: game/runtime libraries must not contain
editor symbols. Usage: check_no_editor_symbols.py <lib> [<lib>...]
Exits 1 (and prints offenders) if any defined symbol demangles into the
wf::editor namespace or references editor-only types.

On Windows (no nm), falls back to dumpbin /SYMBOLS and matches MSVC
mangled names (@editor@wf@@, @ImGui@@, ImGuiContext); undefined (UNDEF)
symbols are skipped to keep nm --defined-only semantics. For .exe
targets the object files under CMakeFiles/<target>.dir are audited too,
since MSVC executables carry no COFF symbol table.
"""
import glob
import os
import shutil
import subprocess
import sys

# Namespace-qualified: the game runtime legitimately has its own
# wf::runtime::UiRenderer; only editor-namespace symbols are forbidden.
FORBIDDEN = ("wf::editor", "ImGui::", "ImGuiContext")
FORBIDDEN_MANGLED = ("@editor@wf@@", "@ImGui@@", "ImGuiContext")


def symbols_nm(lib):
    result = subprocess.run(
        ["nm", "-C", "--defined-only", lib], capture_output=True, text=True
    )
    if result.returncode != 0:
        return None, f"nm failed for {lib}: {result.stderr.strip()}"
    return result.stdout.splitlines(), None


def symbols_dumpbin(lib):
    dumpbin = shutil.which("dumpbin")
    if dumpbin is None:
        return None, "dumpbin not found on PATH"
    targets = [lib]
    if lib.lower().endswith(".exe"):
        stem = os.path.splitext(os.path.basename(lib))[0]
        objdir = os.path.join(os.path.dirname(lib), "CMakeFiles", stem + ".dir")
        targets += sorted(glob.glob(os.path.join(objdir, "**", "*.obj"), recursive=True))
    lines = []
    for target in targets:
        result = subprocess.run(
            [dumpbin, "/SYMBOLS", target], capture_output=True, text=True
        )
        if result.returncode != 0:
            return None, f"dumpbin failed for {target}: {result.stderr.strip()}"
        for line in result.stdout.splitlines():
            if " UNDEF " in line:
                continue
            lines.append(line)
    return lines, None


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: check_no_editor_symbols.py <lib> [<lib>...]")
        return 2
    failures = []
    for lib in sys.argv[1:]:
        try:
            lines, error = symbols_nm(lib)
            needles = FORBIDDEN
        except FileNotFoundError:
            lines, error = symbols_dumpbin(lib)
            needles = FORBIDDEN + FORBIDDEN_MANGLED
        if error is not None:
            print(error)
            return 2
        for line in lines:
            for needle in needles:
                if needle in line:
                    failures.append(f"{lib}: {line.strip()}")
                    break
    if failures:
        print("EDITOR SYMBOLS FOUND IN GAME LIBRARIES:")
        for failure in failures[:50]:
            print(" ", failure)
        return 1
    print("NO_EDITOR_SYMBOLS_OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
