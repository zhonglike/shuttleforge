#!/usr/bin/env python3
"""Static check for the Cocoa wiring (ninetieth cut
B group).

The eighty-ninth cut landed the Cocoa backend first
step (verify_cocoa89.py); this cut wires it:
wf::WindowBackend::Cocoa in create_window, the
editor app --cocoa/--help flags, the RHI named
swapchain refusal, and the macOS acceptance script
visible-window path. The preparation VM has no
Mac/Xcode, so Mac compilation, the real NSWindow,
real clicks, CAMetalLayer drawable present and real
GPU stay NOT_VERIFIED and the acceptance gap
MacCocoaWindowBackendMissing stays open until a
real Mac run passes. This script only claims what
it checks:

  1. Bracket balance in the wiring header, the
     platform window header, the factory TU, the
     editor entry and the test.
  2. Factory wiring: WindowBackend::Cocoa exists;
     decide_window_factory carries the
     CocoaBackendRequiresApple /
     CocoaBackendNotRegistered refusals and the
     unchanged X11/Win32 refusal messages; the
     factory TU routes CocoaBridge to the registered
     bridge factory and registers nothing itself.
  3. Editor entry: --cocoa/--help parsed through the
     cocoa90 data layer, selection refusal before
     device creation, bridge registration only under
     __APPLE__, usage text lists --cocoa with its
     refusal name.
  4. Bridge definitions: cocoa_window.mm defines
     cocoa90::cocoa_window_factory and
     register_cocoa_window_bridge, the
     CocoaPlatformWindow wf::Window wrapper reports
     WindowBackend::Cocoa and exposes the
     CAMetalLayer as native_window; declarations in
     editor_cocoa_wiring90.h match.
  5. RHI: the Cocoa swapchain branch refuses by
     name (CocoaMetalSurfaceNotWired) before the X11
     surface branch, so a CAMetalLayer pointer can
     never fall into vkCreateXlibSurfaceKHR.
  6. Acceptance package: macOS script default run
     is the visible --cocoa window (headless/X11 are
     env opt-ins), --help is checked for --cocoa,
     the named blocker exits 25, and CHECKLIST.md /
     README.md keep the gap name + NOT_VERIFIED.
  7. CMake: cocoa90 test target registered; the .mm
     stays inside the APPLE block (also checked by
     verify_cocoa89.py).

It does NOT type-check Objective-C++, does NOT
prove the window shows, and does NOT verify Metal
presentation or real GPU.
Run: python3 tools/editor-cocoa89/verify_cocoa90.py
Exit 0 and COCOA90_STATIC_OK on success.
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
WINDOW_H = ROOT / "include/weftforge/platform/window.h"
FACTORY = ROOT / "src/platform/window_headless.cpp"
WIRING_H = ROOT / "include/weftforge/editor/editor_cocoa_wiring90.h"
MM = ROOT / "src/editor/cocoa_window.mm"
EDITOR_MAIN = ROOT / "apps/editor/main.cpp"
RHI = ROOT / "src/rhi/vulkan_backend.cpp"
TEST = ROOT / "tests/test_editor_cocoa90.cpp"
CMAKE = ROOT / "CMakeLists.txt"
MAC_SCRIPT = ROOT / "tools/editor-acceptance/build_run_macos.sh"
CHECKLIST = ROOT / "tools/editor-acceptance/CHECKLIST.md"
README = ROOT / "tools/editor-acceptance/README.md"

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
    paths = (WINDOW_H, FACTORY, WIRING_H, MM, EDITOR_MAIN,
             RHI, TEST, CMAKE, MAC_SCRIPT, CHECKLIST, README)
    for path in paths:
        check(f"exists:{path.relative_to(ROOT)}", path.is_file())
    if failures:
        return 1
    window_h = WINDOW_H.read_text(encoding="utf-8")
    factory = FACTORY.read_text(encoding="utf-8")
    wiring = WIRING_H.read_text(encoding="utf-8")
    mm = MM.read_text(encoding="utf-8")
    editor_main = EDITOR_MAIN.read_text(encoding="utf-8")
    rhi = RHI.read_text(encoding="utf-8")
    test = TEST.read_text(encoding="utf-8")
    cmake = CMAKE.read_text(encoding="utf-8")
    mac = MAC_SCRIPT.read_text(encoding="utf-8")
    checklist = CHECKLIST.read_text(encoding="utf-8")
    readme = README.read_text(encoding="utf-8")

    for name, text in (("window_h", window_h),
                       ("factory", factory),
                       ("wiring", wiring),
                       ("mm", mm),
                       ("editor_main", editor_main),
                       ("test", test)):
        bracket_balance(f"brackets:{name}", text)

    # 2. Factory wiring in the platform layer.
    check("window:backend-cocoa",
          "enum class WindowBackend { Headless, X11, Win32, Cocoa }"
          in window_h)
    for name in ("CocoaBackendRequiresApple",
                 "CocoaBackendNotRegistered",
                 "CocoaBackendConflict",
                 "CocoaMetalSurfaceNotWired"):
        check(f"window:refusal-name:{name}", name in window_h)
    check("window:decision-fn",
          "decide_window_factory" in window_h and
          "WindowFactoryRoute::CocoaBridge" in window_h)
    check("window:selection-fn",
          "select_window_backend" in window_h)
    check("window:register-decl",
          "register_cocoa_window_factory" in window_h and
          "cocoa_available" in window_h)
    check("window:x11-refusal-unchanged",
          '"X11 backend not compiled in"' in window_h)
    check("window:win32-refusal-unchanged",
          '"Win32 backend not compiled in"' in window_h)
    check("factory:uses-decision",
          "decide_window_factory(" in factory)
    check("factory:cocoa-bridge-route",
          "WindowFactoryRoute::CocoaBridge" in factory and
          "g_cocoa_window_factory(desc)" in factory)
    check("factory:apple-guard",
          "#if defined(__APPLE__)" in factory)
    check("factory:register-defined",
          "bool register_cocoa_window_factory" in factory and
          "bool cocoa_available()" in factory)
    # Platform layer must not include editor headers
    # (ADR-0007): the bridge registers instead.
    check("factory:no-editor-include",
          "weftforge/editor/" not in factory and
          "weftforge/editor/" not in window_h)

    # 3. Editor entry wiring.
    check("editor:includes-wiring",
          "editor_cocoa_wiring90.h" in editor_main)
    check("editor:parse-data-layer",
          "parse_editor_backend_args" in editor_main and
          "select_editor_backend" in editor_main)
    check("editor:cocoa-flag", '"--cocoa"' in wiring)
    check("editor:help-flag",
          '"--help"' in wiring and "editor_usage_text" in wiring)
    check("editor:usage-lists-cocoa",
          "--cocoa" in wiring and
          "CocoaBackendRequiresApple" in wiring)
    check("editor:selection-before-device",
          editor_main.index("select_editor_backend") <
          editor_main.index("Device::create"))
    check("editor:help-before-device",
          editor_main.index("editor_usage_text") <
          editor_main.index("Device::create"))
    check("editor:register-apple-only",
          "#if defined(__APPLE__)" in editor_main and
          "register_cocoa_window_bridge" in editor_main)
    check("editor:backend-from-selection",
          "window_desc.backend = backend_selection.backend"
          in editor_main)

    # 4. Bridge declarations vs definitions.
    for fn in ("cocoa_window_factory",
               "register_cocoa_window_bridge"):
        check(f"bridge:declared:{fn}",
              re.search(rf"\b{fn}\s*\([^;{{]*\);", wiring,
                        flags=re.S) is not None)
        check(f"bridge:defined:{fn}",
              re.search(rf"^{fn}\s*\(", mm, flags=re.M)
              is not None or f" {fn}(" in mm)
    check("mm:platform-window-wrapper",
          "class CocoaPlatformWindow" in mm and
          "public wf::Window" in mm)
    check("mm:backend-cocoa",
          "return wf::WindowBackend::Cocoa" in mm)
    check("mm:native-window-metal-layer",
          "native_handles().metal_layer" in mm)
    check("mm:registers-bridge",
          "::wf::register_cocoa_window_factory" in mm)
    check("mm:apple-error-guard",
          "#error" in mm and "__APPLE__" in mm)

    # 5. RHI named refusal before the X11 branch.
    check("rhi:cocoa-branch",
          "WindowBackend::Cocoa" in rhi and
          "kCocoaMetalSurfaceNotWired" in rhi)
    check("rhi:cocoa-before-xlib",
          rhi.index("kCocoaMetalSurfaceNotWired") <
          rhi.index("vkCreateXlibSurfaceKHR"))

    # 6. Acceptance package Mac path.
    check("accept:visible-cocoa-default",
          '"$exe" --cocoa' in mac and "visible_cocoa" in mac)
    check("accept:help-checked",
          '"$exe" --help' in mac and
          "help_lists_cocoa" in mac)
    check("accept:metal-blocker-exit25",
          "CocoaMetalSurfaceNotWired" in mac and
          "exit 25" in mac)
    check("accept:headless-opt-in",
          "WF_ACCEPT_MAC_HEADLESS" in mac)
    check("accept:x11-opt-in-labelled",
          "WF_ACCEPT_MAC_X11" in mac and
          "not a native Cocoa window" in mac)
    for name, text in (("mac_script", mac),
                       ("checklist", checklist),
                       ("readme", readme)):
        check(f"accept:gap-name:{name}",
              "MacCocoaWindowBackendMissing" in text)
        check(f"accept:not-verified:{name}",
              "NOT_VERIFIED" in text)
        check(f"accept:cocoa-flag:{name}", "--cocoa" in text)

    # 7. CMake test target; .mm APPLE block intact.
    check("cmake:test90-target",
          "weftforge_editor_cocoa90_tests" in cmake and
          "tests/test_editor_cocoa90.cpp" in cmake)
    apple_blocks = re.findall(r"if\(APPLE\)(.*?)endif\(\)",
                              cmake, flags=re.S)
    check("cmake:mm-inside-apple",
          len([b for b in apple_blocks
               if "cocoa_window.mm" in b]) == 1)

    # Caliber strings everywhere the wiring landed.
    for name, text in (("window_h", window_h),
                       ("wiring", wiring), ("mm", mm),
                       ("editor_main", editor_main),
                       ("test", test)):
        check(f"caliber:not-verified:{name}",
              "NOT_VERIFIED" in text)
    check("caliber:gap-name-wiring",
          "MacCocoaWindowBackendMissing" in wiring)
    check("caliber:real-mac-unverified",
          "kRealMacRunVerified = false" in wiring and
          "kMetalSurfaceWired = false" in wiring)

    if failures:
        print(f"COCOA90_STATIC_FAIL failures={len(failures)}")
        return 1
    print("COCOA90_STATIC_OK wiring=factory+editor+rhi+acceptance "
          "gap=MacCocoaWindowBackendMissing real_mac=NOT_VERIFIED")
    return 0


if __name__ == "__main__":
    sys.exit(main())
