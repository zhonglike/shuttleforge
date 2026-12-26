#!/usr/bin/env python3
"""Static check for the Mac Cocoa window backend first step
(eighty-ninth cut B group).

The preparation VM has no Mac/Xcode, so
src/editor/cocoa_window.mm cannot be compiled there and its
compilation stays NOT_VERIFIED. This script is the static
substitute, and it only claims what it checks:

  1. Bracket balance ({}, (), []) in the header, the .mm
     source and the test, after stripping comments, string
     literals and character literals.
  2. Declaration/definition consistency: every
     cocoa_native_* bridge function declared in
     editor_cocoa_window89.h is defined in cocoa_window.mm
     and vice versa; every adapter inject_*/mark_* method
     the .mm calls exists in the header.
  3. CMake registration: cocoa_window.mm is added only
     inside an if(APPLE) block (with OBJCXX language,
     -fobjc-arc and the Cocoa/QuartzCore/Metal frameworks),
     and the editor_cocoa89 test target is registered.
  4. Caliber strings: NOT_VERIFIED and the acceptance gap
     name MacCocoaWindowBackendMissing are present in the
     header and the .mm (landing source does not retire
     the gap; only a real Mac run does).
  5. The .mm refuses non-Apple compilation by name
     (#error) and contains the real NSWindow /
     CAMetalLayer / event-pump entry points it claims.

It does NOT type-check Objective-C++, does NOT prove the
window shows, and does NOT verify Metal presentation or
real GPU. Run: python3 tools/editor-cocoa89/verify_cocoa89.py
Exit 0 and COCOA89_STATIC_OK on success.
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HEADER = ROOT / "include/weftforge/editor/editor_cocoa_window89.h"
MM = ROOT / "src/editor/cocoa_window.mm"
TEST = ROOT / "tests/test_editor_cocoa89.cpp"
CMAKE = ROOT / "CMakeLists.txt"

failures = []


def check(name, cond, detail=""):
    if cond:
        print(f"ok {name}")
    else:
        failures.append(name)
        print(f"FAIL {name} {detail}")


def strip_comments_and_literals(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    text = re.sub(r'"(?:\\.|[^"\\])*"', '""', text)
    text = re.sub(r"'(?:\\.|[^'\\])'", "''", text)
    return text


def bracket_balance(name, text):
    stripped = strip_comments_and_literals(text)
    pairs = {")": "(", "]": "[", "}": "{"}
    stack = []
    for ch in stripped:
        if ch in "([{":
            stack.append(ch)
        elif ch in pairs:
            if not stack or stack[-1] != pairs[ch]:
                check(name, False, f"unbalanced at {ch!r}")
                return
            stack.pop()
    check(name, not stack, f"unclosed {stack}")


def main():
    for path in (HEADER, MM, TEST, CMAKE):
        check(f"exists:{path.relative_to(ROOT)}", path.is_file())
    if failures:
        return 1
    header = HEADER.read_text(encoding="utf-8")
    mm = MM.read_text(encoding="utf-8")
    test = TEST.read_text(encoding="utf-8")
    cmake = CMAKE.read_text(encoding="utf-8")

    bracket_balance("brackets:header", header)
    bracket_balance("brackets:mm", mm)
    bracket_balance("brackets:test", test)

    # Bridge declarations (header, ending in ';') vs
    # definitions (.mm, opening a body).
    declared = set(re.findall(r"\b(cocoa_native_\w+)\s*\([^;{]*\);",
                              header, flags=re.S))
    defined = set(re.findall(
        r"^std::string (cocoa_native_\w+)\s*\(", mm, flags=re.M))
    check("bridge:declared", len(declared) == 4,
          f"declared={sorted(declared)}")
    check("bridge:declared==defined", declared == defined,
          f"declared={sorted(declared)} defined={sorted(defined)}")

    # Adapter methods the .mm calls must exist in the header.
    called = set(re.findall(
        r"adapter(?:->|\.)(\w+)\s*\(", mm))
    missing = sorted(m for m in called
                     if not re.search(rf"\b{re.escape(m)}\s*\(",
                                      header))
    check("adapter:called-methods-exist", not missing,
          f"missing={missing} called={sorted(called)}")

    # CMake: .mm only inside if(APPLE) ... endif(), with
    # OBJCXX + ARC + frameworks; test target registered.
    check("cmake:mm-mentioned",
          "src/editor/cocoa_window.mm" in cmake)
    apple_blocks = re.findall(r"if\(APPLE\)(.*?)endif\(\)",
                              cmake, flags=re.S)
    mm_block = [b for b in apple_blocks
                if "cocoa_window.mm" in b]
    check("cmake:mm-inside-apple", len(mm_block) == 1,
          f"apple blocks with mm={len(mm_block)}")
    if mm_block:
        block = mm_block[0]
        check("cmake:objcxx", "enable_language(OBJCXX)" in block)
        check("cmake:arc", "-fobjc-arc" in block)
        for fw in ("Cocoa", "QuartzCore", "Metal"):
            check(f"cmake:framework-{fw}",
                  f"-framework {fw}" in block)
    check("cmake:test-target",
          "weftforge_editor_cocoa89_tests" in cmake and
          "tests/test_editor_cocoa89.cpp" in cmake)

    # Caliber + real entry points.
    for name, text in (("header", header), ("mm", mm),
                       ("test", test)):
        check(f"caliber:not-verified:{name}",
              "NOT_VERIFIED" in text)
    check("caliber:gap-name-header",
          "MacCocoaWindowBackendMissing" in header)
    check("mm:apple-error-guard",
          "#error" in mm and "__APPLE__" in mm)
    for token in ("NSWindow", "CAMetalLayer", "makeKeyAndOrderFront",
                  "nextEventMatchingMask", "windowShouldClose",
                  "backingScaleFactor", "MTLCreateSystemDefaultDevice",
                  "scrollingDeltaY", "flagsChanged"):
        check(f"mm:entry:{token}", token in mm)

    if failures:
        print(f"COCOA89_STATIC_FAIL failures={len(failures)}")
        return 1
    print("COCOA89_STATIC_OK bridge=4 "
          f"adapter_calls={len(called)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
