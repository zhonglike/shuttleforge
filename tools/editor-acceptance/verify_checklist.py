#!/usr/bin/env python3
"""Static 1:1 check for the editor acceptance package
(eighty-eighth cut, B group).

Asserts, against the real headers (never a copied list):
  * CHECKLIST.md panel table == registry73 default_registry
    (65 panels, same ids, same order, each exactly once);
  * CHECKLIST.md shortcut table == shortcuts73 default_table
    (29 actions, same ids/chords);
  * View-menu category counts in CHECKLIST.md == registry
    category histogram (14 categories, sum 65);
  * implemented caliber strings present (65/65, stubs 0,
    NOT_VERIFIED, carrier 0/4, template 0/7, READY NONE);
  * both build scripts carry the aligned CMake options
    (Release, WF_BUILD_EDITOR=ON, WF_ENABLE_AICL=ON,
    WF_WERROR=ON, target weftforge_editor_app) and named
    failure exits, and contain no credential-looking text.

Exit 0 = all checks pass; exit 1 = named mismatch lines.
This is a static check only: it does not run the editor
and proves nothing about a real window (NOT_VERIFIED).
"""

import collections
import pathlib
import re
import sys

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent.parent

failures = []


def check(name, ok, detail=""):
    if ok:
        print(f"OK {name}")
    else:
        failures.append(name)
        print(f"FAIL {name} {detail}")


registry_src = (ROOT / "include/weftforge/editor/editor_registry73.h").read_text(
    encoding="utf-8"
)
panel_pat = re.compile(
    r'add\("([^"]+)",\s*"([^"]+)",\s*C::(\w+),\s*(\d+),\s*"([^"]+)",\s*"([^"]+)"\)',
    re.S,
)
panels = panel_pat.findall(registry_src)
check("registry_panels_65", len(panels) == 65, f"count={len(panels)}")

checklist = (HERE / "CHECKLIST.md").read_text(encoding="utf-8")

# Panel rows: "| <n> | `<panel_id>` |" in table order.
row_ids = re.findall(r"^\| \d+ \| `([a-z_]+)` \|", checklist, re.M)
# Shortcut rows share the shape; panel table comes first
# and has exactly the registry ids, so compare the first
# 65 row ids as panels and the next 29 as shortcuts.
check(
    "checklist_rows_65_plus_29",
    len(row_ids) == 65 + 29,
    f"rows={len(row_ids)} expected=94",
)
checklist_panel_ids = row_ids[:65]
registry_ids = [p[0] for p in panels]
check(
    "checklist_panels_1to1_registry_order",
    checklist_panel_ids == registry_ids,
    "first_mismatch="
    + next(
        (
            f"{a}!={b}"
            for a, b in zip(checklist_panel_ids, registry_ids)
            if a != b
        ),
        "length",
    ),
)
check(
    "checklist_panels_unique",
    len(set(checklist_panel_ids)) == 65,
    f"unique={len(set(checklist_panel_ids))}",
)
for panel_id, title, _cat, cut, header, _kw in panels:
    if f"`{header}`" not in checklist or title not in checklist:
        check(f"checklist_panel_detail_{panel_id}", False, "title/header missing")
        break
else:
    check("checklist_panel_titles_headers_present", True)

shortcuts_src = (
    ROOT / "include/weftforge/editor/editor_shortcuts73.h"
).read_text(encoding="utf-8")
shortcut_pat = re.compile(
    r'add\("([^"]+)",\s*"([^"]+)",\s*"([^"]+)",\s*X::(\w+),\s*"([^"]+)"\)',
    re.S,
)
shortcuts = shortcut_pat.findall(shortcuts_src)
check("shortcuts_table_29", len(shortcuts) == 29, f"count={len(shortcuts)}")
checklist_shortcut_ids = row_ids[65:]
check(
    "checklist_shortcuts_1to1_table_order",
    checklist_shortcut_ids == [s[0] for s in shortcuts],
    f"checklist={checklist_shortcut_ids[:3]} table={[s[0] for s in shortcuts[:3]]}",
)
for action_id, _label, chord, _ctx, _panel in shortcuts:
    if f"`{chord}`" not in checklist:
        check(f"checklist_shortcut_chord_{action_id}", False, chord)
        break
else:
    check("checklist_shortcut_chords_present", True)

# View categories: histogram from the registry vs the
# counts printed in CHECKLIST.md section 6.
display = {"Ai": "AI"}
histogram = collections.Counter(display.get(p[2], p[2]) for p in panels)
check("view_categories_14", len(histogram) == 14, f"count={len(histogram)}")
check("view_categories_sum_65", sum(histogram.values()) == 65)
printed = dict(
    re.findall(
        r"^\| \d+ \| (Core|Scene|Viewport|Content|Rendering|Animation|"
        r"World|Gameplay|Systems|Scripting|AI|Interface|Platform|Tools)"
        r" \| (\d+) \|",
        checklist,
        re.M,
    )
)
check(
    "checklist_view_counts_match_registry",
    {k: int(v) for k, v in printed.items()} == dict(histogram),
    f"printed={printed} registry={dict(histogram)}",
)

for needle in [
    "implemented 65/65",
    "stubs 0",
    "NOT_VERIFIED",
    "脚本未在真机跑过",
    "carrier 0/4",
    "template 0/7",
    "READY NONE",
    "1920x1080",
    "MacCocoaWindowBackendMissing",
    "--cocoa",
    "CocoaMetalSurfaceNotWired",
    "CocoaBackendRequiresApple",
    "LayoutIniVersionMismatch",
    "CjkGlyphMissing",
    "ShortcutNotWiredInRealApp",
]:
    check(f"checklist_contains_{needle}", needle in checklist)

for script_name in ["build_run_windows.ps1", "build_run_macos.sh"]:
    text = (HERE / script_name).read_text(encoding="utf-8")
    for needle in [
        "Release",
        "WF_BUILD_EDITOR=ON",
        "WF_ENABLE_AICL=ON",
        "WF_WERROR=ON",
        "WF_SHIPPING=OFF",
        "weftforge_editor_app",
        "NOT_VERIFIED",
        "EDITOR_ACCEPTANCE_FAIL",
    ]:
        check(f"{script_name}_contains_{needle}", needle in text)
    check(
        f"{script_name}_no_credential_text",
        re.search(r"(?i)(password|api[_-]?key|secret|token)\s*=", text) is None,
    )

win = (HERE / "build_run_windows.ps1").read_text(encoding="utf-8")
check("windows_vs2022_generator", "Visual Studio 17 2022" in win)
check("windows_visible_win32", "--win32" in win)
mac = (HERE / "build_run_macos.sh").read_text(encoding="utf-8")
check("macos_clang_clt", "clang++" in mac and "xcode-select" in mac)
check("macos_cocoa_gap_named", "MacCocoaWindowBackendMissing" in mac)
# Ninetieth cut B group: default Mac run is the
# visible --cocoa window; headless/X11 are explicit
# env opt-ins; the named Metal-surface blocker and
# its exit code are recorded, gap stays open.
check("macos_visible_cocoa_default",
      '"$exe" --cocoa' in mac and "visible_cocoa" in mac)
check("macos_cocoa_metal_blocker_named",
      "CocoaMetalSurfaceNotWired" in mac and "exit 25" in mac)
check("macos_headless_opt_in", "WF_ACCEPT_MAC_HEADLESS" in mac)
check("macos_help_checks_cocoa",
      '"$exe" --help' in mac and "help_lists_cocoa" in mac)

if failures:
    print(f"EDITOR_ACCEPTANCE_VERIFY_FAIL failures={len(failures)} {failures}")
    sys.exit(1)
print(
    "EDITOR_ACCEPTANCE_VERIFY_OK panels=65/65 shortcuts=29/29 "
    "view_categories=14 implemented=65/65 stubs=0 real_window=NOT_VERIFIED"
)
