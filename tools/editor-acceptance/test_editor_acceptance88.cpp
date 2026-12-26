// Eighty-eighth cut, B group: editor real-machine
// acceptance package self-check (single TU, own main).
//
// Asserts the acceptance checklist covers the registry
// 65/65 with the implemented caliber consistent across
// layers, without opening any window:
//   * registry73 default_registry: 65 panels, valid;
//   * panels86: kImplementedTotal == 65 and
//     stub_remaining_count == 0 (implemented 65/65);
//   * whole87: kExpectedPanels == 65,
//     kImplementedTotal == 65, kStubRemaining == 0,
//     kExpectedShortcuts == 29, validate_registry87
//     passes, kRealWindowVerified == false;
//   * shortcuts73 default_table: 29 entries, valid;
//   * window75: 14 View categories over the registry,
//     menu item count == 65;
//   * CHECKLIST.md (path from argv[1], default
//     tools/editor-acceptance/CHECKLIST.md): every
//     registry panel id appears exactly once as a table
//     row "| <n> | `<id>` |", every shortcut action id
//     likewise, and the caliber strings are present.
//
// Honest caliber: static/headless only. Real-window GUI,
// real clicks and real GPU stay NOT_VERIFIED; this test
// passing must never be recorded as real-machine
// acceptance. carrier 0/4, template 0/7, READY NONE,
// formal 0. A3 unauthorized, AiPolicy not widened.
//
// Build (repository root, -O0, zero warnings):
//   g++ -std=c++20 -O0 -Wall -Wextra -Wpedantic -Werror
//     -Iinclude -Ithird_party/imgui
//     tools/editor-acceptance/test_editor_acceptance88.cpp
//     -o /tmp/test_editor_acceptance88
//   /tmp/test_editor_acceptance88
//     tools/editor-acceptance/CHECKLIST.md

#include <cstddef>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "weftforge/editor/editor_panels86.h"
#include "weftforge/editor/editor_registry73.h"
#include "weftforge/editor/editor_shortcuts73.h"
#include "weftforge/editor/editor_whole87.h"
#include "weftforge/editor/editor_window75.h"

namespace {

int g_failures = 0;

void check(bool ok, const std::string& name) {
  std::printf("%s %s\n", ok ? "OK" : "FAIL", name.c_str());
  if (!ok) ++g_failures;
}

std::size_t count_occurrences(const std::string& text,
                              const std::string& needle) {
  std::size_t count = 0;
  std::size_t pos = 0;
  while ((pos = text.find(needle, pos)) != std::string::npos) {
    ++count;
    pos += needle.size();
  }
  return count;
}

// Checklist table rows look like "| 12 | `panel_id` |":
// the id is the second cell. Count only rows of that
// exact shape, so prose mentions and other tables'
// panel columns (the shortcut table names a panel per
// row) never inflate the count.
std::size_t count_table_rows(const std::string& text,
                             const std::string& id) {
  const std::string suffix = " | `" + id + "` |";
  std::size_t count = 0;
  std::istringstream lines(text);
  std::string line;
  while (std::getline(lines, line)) {
    if (line.rfind("| ", 0) != 0) continue;
    std::size_t i = 2;
    while (i < line.size() && line[i] >= '0' &&
           line[i] <= '9') {
      ++i;
    }
    if (i == 2) continue;  // no row number
    if (line.compare(i, suffix.size(), suffix) == 0) {
      ++count;
    }
  }
  return count;
}

}  // namespace

int main(int argc, char** argv) {
  namespace reg = wf::editor::registry73;
  namespace win = wf::editor::window75;
  namespace panels86 = wf::editor::panels86;
  namespace whole87 = wf::editor::whole87;
  namespace shortcuts73 = wf::editor::shortcuts73;

  const std::string checklist_path =
      argc > 1 ? argv[1]
               : "tools/editor-acceptance/CHECKLIST.md";
  std::ifstream in(checklist_path);
  if (!in) {
    std::printf("FAIL checklist_unreadable path=%s\n",
                checklist_path.c_str());
    return 1;
  }
  std::ostringstream buffer;
  buffer << in.rdbuf();
  const std::string checklist = buffer.str();
  check(!checklist.empty(), "checklist_nonempty");

  const reg::PanelRegistry registry = reg::default_registry();
  check(reg::validate_registry(registry).empty(),
        "registry73_valid");
  check(registry.panels.size() == 65, "registry73_panels_65");
  check(!registry.window_open, "registry73_window_open_false");

  // Implemented caliber, consistent across layers.
  check(panels86::kImplementedTotal == 65,
        "panels86_implemented_total_65");
  check(panels86::stub_remaining_count(registry) == 0,
        "panels86_stubs_remaining_0");
  check(panels86::stub_panels86(
            registry, win::default_visibility())
            .empty(),
        "panels86_stub_list_empty");
  check(whole87::kExpectedPanels == 65,
        "whole87_expected_panels_65");
  check(whole87::kImplementedTotal == 65,
        "whole87_implemented_65_of_65");
  check(whole87::kStubRemaining == 0, "whole87_stubs_0");
  check(whole87::validate_registry87(registry).empty(),
        "whole87_validate_registry87");
  check(!whole87::kRealWindowVerified,
        "whole87_real_window_not_verified");
  check(!panels86::kA3OnlineAuthorized, "a3_unauthorized");
  check(!panels86::kAiPolicyWidened, "ai_policy_not_widened");

  const shortcuts73::ShortcutTable table =
      shortcuts73::default_table();
  check(shortcuts73::validate_table(table).empty(),
        "shortcuts73_valid");
  check(table.shortcuts.size() == 29, "shortcuts73_count_29");
  check(whole87::kExpectedShortcuts == 29,
        "whole87_expected_shortcuts_29");

  const win::ViewMenu menu = win::build_view_menu(
      registry, win::default_visibility());
  check(menu.error.empty(), "window75_view_menu_valid");
  check(menu.categories.size() == 14,
        "window75_view_categories_14");
  check(menu.item_count == 65, "window75_view_items_65");
  check(win::kExpectedCategories == 14,
        "window75_expected_categories_14");

  // Checklist coverage: 65/65 panels, 29/29 shortcuts,
  // each exactly one table row.
  std::size_t panels_covered = 0;
  for (const reg::PanelEntry& entry : registry.panels) {
    if (count_table_rows(checklist, entry.panel_id) == 1) {
      ++panels_covered;
    } else {
      std::printf("FAIL checklist_panel_row id=%s rows=%zu\n",
                  entry.panel_id.c_str(),
                  count_table_rows(checklist, entry.panel_id));
      ++g_failures;
    }
  }
  check(panels_covered == 65, "checklist_panels_covered_65_of_65");

  std::size_t shortcuts_covered = 0;
  for (const shortcuts73::ShortcutEntry& entry :
       table.shortcuts) {
    if (count_table_rows(checklist, entry.action_id) == 1) {
      ++shortcuts_covered;
    } else {
      std::printf(
          "FAIL checklist_shortcut_row id=%s rows=%zu\n",
          entry.action_id.c_str(),
          count_table_rows(checklist, entry.action_id));
      ++g_failures;
    }
  }
  check(shortcuts_covered == 29,
        "checklist_shortcuts_covered_29_of_29");

  for (const char* needle :
       {"implemented 65/65", "stubs 0", "NOT_VERIFIED",
        "carrier 0/4", "template 0/7", "READY NONE",
        "1920x1080", "MacCocoaWindowBackendMissing",
        "--cocoa", "CocoaMetalSurfaceNotWired"}) {
    check(count_occurrences(checklist, needle) >= 1,
          std::string("checklist_contains_") + needle);
  }

  if (g_failures != 0) {
    std::printf(
        "EDITOR_ACCEPTANCE88_FAIL failures=%d "
        "real_window=NOT_VERIFIED\n",
        g_failures);
    return 1;
  }
  std::printf(
      "EDITOR_ACCEPTANCE88_OK panels=65/65 implemented=65/65 "
      "stubs=0 shortcuts=29/29 view_categories=14 "
      "real_window=NOT_VERIFIED real_gpu=NOT_VERIFIED "
      "carrier=0/4 template=0/7 READY=NONE formal=0\n");
  return 0;
}
