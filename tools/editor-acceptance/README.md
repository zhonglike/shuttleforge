# Editor real-machine acceptance package

Eighty-eighth cut, B group (2026-12-26). Prepares the
real-machine acceptance of the 65-panel editor
(implemented 65/65, stubs 0 after the eighty-sixth cut;
whole-window headless evidence in the eighty-seventh).
**NOT_VERIFIED: none of this has run on a real machine
yet** — the VM has no DISPLAY, and the Windows node /
second machine were busy with other verification when
this was prepared. Real-window GUI, real clicks and real
GPU stay NOT_VERIFIED until CHECKLIST.md is filled in on
the machine. carrier 0/4, template 0/7, READY NONE,
formal 0; A3 unauthorized, AiPolicy not widened.

| File | What |
|---|---|
| `CHECKLIST.md` | The acceptance checklist: launch, 65 panels 1:1 with `editor_registry73.h`, dock drag / tab merge / floating, 29 shortcuts 1:1 with `editor_shortcuts73.h`, layout ini persistence, View menu 14 categories, font AA / CJK gap, ≥1920x1080 screenshots, PASS/FAIL/BLOCKED record format. Known gaps pre-marked (macOS Cocoa backend wired in the ninetieth cut but never run on a real Mac, layout ini not wired into the real window, real-window shortcuts are a subset, CJK glyphs not in the atlas). |
| `build_run_windows.ps1` | Windows: VS2022/MSVC Release build (`WF_BUILD_EDITOR=ON`, `WF_ENABLE_AICL=ON`, `WF_WERROR=ON` → `/W4 /WX`, target `weftforge_editor_app`), then a visible `--win32` window at 1920x1080. Logs to `build-editor-acceptance-win/acceptance-logs/`, named exit codes. Run from a visible desktop PowerShell. |
| `build_run_macos.sh` | macOS: Xcode CLT clang Release build, same WF options. Default run is the visible native Cocoa window (`--cocoa` at 1920x1080, wired in the ninetieth cut B group; `--help` checked for the `--cocoa` line first). Mac compilation/window/clicks/Metal drawable/real GPU stay NOT_VERIFIED and the visible-window rows stay BLOCKED by name (`MacCocoaWindowBackendMissing`) until a real Mac run passes; the expected current blocker is the named RHI refusal `CocoaMetalSurfaceNotWired` (script exit 25). `WF_ACCEPT_MAC_HEADLESS=1` runs the headless smoke + screenshot; `WF_ACCEPT_MAC_X11=1` attempts an X11 window under XQuartz, labelled X11. |
| `verify_checklist.py` | Static 1:1 check: checklist panels/shortcuts/View counts vs the real headers, script CMake alignment, no credential text. |
| `test_editor_acceptance88.cpp` | Single-TU C++ self-check: registry/panels86/whole87/shortcuts73/window75 caliber (65/65, stubs 0, 29, 14) plus checklist row coverage. Build line in its header comment; `-O0`, zero warnings. |

Static checks (run before handing to a real machine):

```sh
python3 tools/editor-acceptance/verify_checklist.py
bash -n tools/editor-acceptance/build_run_macos.sh
g++ -std=c++20 -O0 -Wall -Wextra -Wpedantic -Werror \
  -Iinclude -Ithird_party/imgui \
  tools/editor-acceptance/test_editor_acceptance88.cpp \
  -o /tmp/test_editor_acceptance88
/tmp/test_editor_acceptance88 tools/editor-acceptance/CHECKLIST.md
```

The PowerShell script could not be machine-checked in
the preparation environment (no pwsh); it was reviewed
by hand against the CMake target/options. Its first
real run is part of the acceptance — record the named
exit code and log either way.
