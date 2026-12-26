// 118th cut B group: recent files / project
// browser data layer + panel registered as the
// 68th app-registry panel and mounted in
// EditorApp (editor_recent118.h). Covers:
//   - registration ripple: historical registry73
//     default stays 65, settings111 stays 66 and
//     undohistory117 stays 67 as scoped, app
//     registry 68 with recent_projects (Content,
//     cut 118), View menu 68 items / 14
//     categories, dock seed 68 entries, settings
//     visibility 68 (hidden by default, layout
//     rows 68), i18n app table 114 entries / 68
//     panel titles validating 1:1, localized
//     en/zh titles, rendered 68/68 stubs 0;
//   - command palette source: catalog 113
//     commands / 68 panels, panel:recent_projects
//     open/focus executes to visibility, zh title
//     searchable, 115 mount opens over the 68
//     registry + 114 table;
//   - CJK atlas: every drawn zh codepoint (title
//     + authored body copy) is in the cjk112 merge
//     set and resolves in the live UiContext atlas
//     without fallback;
//   - recent list: normalization + de-duplication,
//     pinned-first deterministic order, capacity
//     eviction counted, all-pinned capacity refusal
//     transactional, missing marked never deleted,
//     explicit removal, display-path desensitizing,
//     serialization round-trip (spaces escaped) and
//     malformed texts refused by name with the
//     target untouched;
//   - project browser: root marker probe (nested
//     marker does not count), scene/script/asset
//     classification + counts, deterministic sort
//     independent of input order, escaping /
//     duplicate relative paths refused, real
//     directory scan over a temp fixture;
//   - headless whole-window en + zh frames
//     CPU-rasterized to PNG evidence (menu bar,
//     panel titles, recent panel open with pinned
//     + missing rows and the browser listing),
//     injected row click reports the open request.
// Fixture paths are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO only);
// EditorApp::frame needs an RHI device, so the
// evidence mirrors the chrome around the real
// panel body (editor_app.cpp is syntax-checked
// separately); the recent list is session state,
// not persisted to disk yet. A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext and vendored
// ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb -O0
//   -Wall -Wextra -Wshadow -Werror
//   tests/test_editor118.cpp
//   src/editor/ui_context.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance118-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_cmdpalette115.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_settings111.h"
#include "weftforge/editor/editor_theme108.h"
#include "weftforge/editor/editor_undohistory117.h"
#include "weftforge/editor/editor_window75.h"
#include "weftforge/editor/ui_context.h"

namespace {
int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool contains(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}

namespace rc = wf::editor::recent118;
namespace uh117 = wf::editor::undohistory117;
namespace reg = wf::editor::registry73;
namespace s111 = wf::editor::settings111;
namespace s110 = wf::editor::settings110;
namespace win = wf::editor::window75;
namespace i18n = wf::editor::i18n106;
namespace cp114 = wf::editor::cmdpalette114;
namespace cp115 = wf::editor::cmdpalette115;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

void test_registration_ripple() {
  // Historical scopes stay true as scoped.
  check(reg::default_registry().panels.size() == 65,
        "registry73 default stays 65");
  check(s111::app_registry111().panels.size() == 66,
        "settings111 app registry stays 66 scoped");
  check(uh117::app_registry117().panels.size() == 67 &&
            uh117::app_i18n_table117().entries.size() == 113,
        "undohistory117 registry 67 i18n 113 scoped");
  check(reg::find_panel(uh117::app_registry117(),
                        "recent_projects") == nullptr,
        "recent_projects absent from 117 registry scoped");
  check(reg::kLastCut == 118, "kLastCut gate 118");

  const reg::PanelRegistry registry = rc::app_registry118();
  check(registry.panels.size() == 68 &&
            rc::kAppPanelCount == 68 && rc::kRegisteredAsPanel &&
            rc::kEditorAppMounted && !rc::kRecentPersistedToDisk,
        "app registry 68 registered mounted not persisted");
  const reg::PanelEntry* entry =
      reg::find_panel(registry, "recent_projects");
  check(entry != nullptr &&
            entry->title == "Recent Files & Projects" &&
            entry->category == reg::PanelCategory::Content &&
            entry->introduced_cut == 118 &&
            entry->header_file == "editor_recent118.h",
        "recent_projects entry fields");
  check(reg::validate_registry(registry).empty(),
        "68 registry validates");
  reg::PanelRegistry dup = registry;
  check(contains(reg::register_panel(
                     &dup, rc::recent_panel_entry118()),
                 "RegistryDuplicatePanelIdRefused") &&
            dup.panels.size() == 68,
        "duplicate recent_projects refused transactional");

  const s110::EditorSettings110 defaults =
      s111::default_app_settings111();
  check(s110::validate_settings110(defaults, registry).empty(),
        "settings validate over 68");
  check(!win::is_visible(defaults.visibility,
                         "recent_projects") &&
            win::visible_count(defaults.visibility) == 5,
        "recent_projects hidden by default visible 5");
  const win::ViewMenu menu =
      win::build_view_menu(registry, defaults.visibility);
  check(menu.ok() && menu.item_count == 68 &&
            menu.categories.size() == 14,
        "view menu 68 items 14 categories");
  bool in_content = false;
  for (const win::ViewMenuCategory& group : menu.categories)
    for (const win::ViewMenuItem& item : group.items)
      if (item.panel_id == "recent_projects")
        in_content =
            group.category == reg::PanelCategory::Content &&
            !item.visible &&
            item.window_title ==
                "Recent Files & Projects###recent_projects";
  check(in_content, "view menu recent_projects in content hidden");
  const win::DockSeed seed =
      win::build_dock_seed(registry, defaults.visibility);
  check(seed.ok() && seed.entries.size() == 68 &&
            seed.visible_by_default == 5,
        "dock seed 68 entries visible 5");
  bool seeded = false;
  for (const win::DockSeedEntry& seed_entry : seed.entries)
    if (seed_entry.panel_id == "recent_projects")
      seeded = seed_entry.zone == win::DockZone::BottomLeft &&
               seed_entry.window_title ==
                   "Recent Files & Projects###recent_projects" &&
               !seed_entry.visible_by_default;
  check(seeded, "dock seed recent_projects bottom_left");

  s110::EditorSettings110 settings = defaults;
  check(s110::set_panel_visible110(&settings, "recent_projects",
                                   true, registry)
                .empty() &&
            win::is_visible(settings.visibility,
                            "recent_projects"),
        "settings visibility recent_projects on");
  check(s110::set_panel_visible110(&settings, "recent_projects",
                                   false, registry)
                .empty() &&
            !win::is_visible(settings.visibility,
                             "recent_projects"),
        "settings visibility recent_projects off");

  const i18n::Table table = rc::app_i18n_table118();
  check(table.entries.size() == 114 &&
            table.count_kind(i18n::EntryKind::Panel) == 68,
        "i18n 114 entries 68 panel titles");
  const i18n::TableReport report =
      i18n::report_table(table, registry);
  check(report.ok() && report.entries == 114 &&
            report.panels == 68 && report.menus == 5 &&
            report.categories == 14,
        "i18n validates 1:1 over 68");
  i18n::I18nState en_state;
  const s111::LocalizedCopy111 en_copy =
      s111::build_localized_copy111(table, &en_state);
  check(en_copy.ok() &&
            en_copy.panel_title("recent_projects") ==
                "Recent Files & Projects" &&
            en_copy.panel_titles().size() == 68 &&
            en_copy.fallback_keys.empty(),
        "en copy recent title 68 titles no fallback");
  i18n::I18nState zh_state;
  zh_state.current = i18n::Language::ZhCn;
  const s111::LocalizedCopy111 zh_copy =
      s111::build_localized_copy111(table, &zh_state);
  check(zh_copy.ok() &&
            zh_copy.panel_title("recent_projects") ==
                "最近文件与项目" &&
            zh_copy.panel_title("undo_history") == "撤销历史" &&
            zh_copy.fallback_keys.empty(),
        "zh copy recent title no fallback");

  check(rc::stub_remaining118(registry) == 0 &&
            rc::is_rendered118("recent_projects") &&
            !uh117::is_rendered117("recent_projects"),
        "stubs 0 of 68 rendered");
  int rendered = 0;
  for (const reg::PanelEntry& panel : registry.panels)
    if (rc::is_rendered118(panel.panel_id)) ++rendered;
  check(rendered == 68, "rendered 68 of 68");
  std::printf(
      "EVIDENCE registry panels=%zu view=%zu dock=%zu "
      "i18n_entries=%zu i18n_panels=%zu rendered=%d "
      "stubs=%zu\n",
      registry.panels.size(), menu.item_count,
      seed.entries.size(), table.entries.size(),
      table.count_kind(i18n::EntryKind::Panel), rendered,
      rc::stub_remaining118(registry));
}

void test_catalog() {
  const cp114::Catalog114 catalog = rc::default_catalog118();
  check(catalog.ok() && catalog.panel_count == 68 &&
            catalog.commands.size() == 113,
        "catalog 113 commands 68 panels");
  const cp114::Command114* command =
      catalog.find("panel:recent_projects");
  check(command != nullptr &&
            command->kind == cp114::CommandKind::Panel &&
            command->title_en ==
                "Open panel: Recent Files & Projects" &&
            command->title_zh == "打开面板：最近文件与项目" &&
            command->detail == "content hidden",
        "panel:recent_projects command en zh detail");
  const cp114::Catalog114 historical =
      uh117::default_catalog117();
  check(historical.ok() && historical.panel_count == 67 &&
            historical.commands.size() == 112 &&
            historical.find("panel:recent_projects") == nullptr,
        "117 catalog stays 112/67 scoped");

  s110::EditorSettings110 settings =
      s111::default_app_settings111();
  cp114::Backends114 backends;
  backends.settings = &settings;
  backends.registry = rc::app_registry118();
  const cp114::ExecuteResult114 opened = cp114::execute114(
      catalog, "panel:recent_projects", &backends);
  check(opened.ok() && opened.outcome == "opened" &&
            win::is_visible(settings.visibility,
                            "recent_projects"),
        "palette execute opens recent_projects");
  const cp114::ExecuteResult114 again = cp114::execute114(
      catalog, "panel:recent_projects", &backends);
  check(again.ok() && again.outcome == "already_visible",
        "palette execute already visible named");

  s110::EditorSettings110 zh_settings =
      s111::default_app_settings111();
  check(s110::set_language110(&zh_settings,
                              i18n::Language::ZhCn,
                              rc::app_registry118())
            .empty(),
        "zh settings over 68");
  cp115::Mount115 mount;
  check(cp115::open_mount115(&mount, zh_settings,
                             rc::app_registry118(),
                             rc::app_i18n_table118())
            .empty() &&
            mount.catalog.panel_count == 68,
        "mount opens catalog 68 panels");
  check(cp115::route_text115(&mount, "最近文件与项目").ok() &&
            !mount.state.hits.empty() &&
            mount.state.hits[0].command_id ==
                "panel:recent_projects",
        "zh query hits recent_projects first");
  std::printf(
      "EVIDENCE catalog commands=%zu panels=%zu zh_hit=%s\n",
      catalog.commands.size(), catalog.panel_count,
      mount.state.hits.empty()
          ? "<none>"
          : mount.state.hits[0].command_id.c_str());
}

void test_atlas() {
  const c112::AppCodepoints112 codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114,
        "atlas codepoints over 114 table");
  const auto in_merge = [&codepoints](std::uint32_t cp) {
    return std::binary_search(
        codepoints.merge_codepoints.begin(),
        codepoints.merge_codepoints.end(), cp);
  };
  bool drawn_covered = true;
  std::size_t drawn_cps = 0;
  for (const std::string& text : rc::drawn_zh_copy118()) {
    std::vector<std::uint32_t> cps;
    if (!i18n::decode_utf8(text, &cps).empty())
      drawn_covered = false;
    for (std::uint32_t cp : cps) {
      if (cp < 0x80) continue;
      ++drawn_cps;
      if (!in_merge(cp)) drawn_covered = false;
    }
  }
  check(drawn_covered && drawn_cps > 0,
        "every drawn zh codepoint in merge set");
  bool authored_covered = true;
  for (const std::string& text :
       i18n::authored_recent_zh_copy106()) {
    std::vector<std::uint32_t> cps;
    if (!i18n::decode_utf8(text, &cps).empty())
      authored_covered = false;
    for (std::uint32_t cp : cps)
      if (cp >= 0x80 && !in_merge(cp)) authored_covered = false;
  }
  check(authored_covered, "authored recent copy in merge set");
  const c112::AppCodepoints112 ui_set =
      c112::app_codepoints112();
  check(ui_set.ok() &&
            ui_set.merge_codepoints.size() ==
                codepoints.merge_codepoints.size(),
        "ui merge set same size as 118 set");
  std::printf(
      "EVIDENCE atlas merge=%zu authored_extra=%zu "
      "drawn_zh_cps=%zu\n",
      codepoints.merge_codepoints.size(),
      codepoints.authored_extra_count, drawn_cps);

  UiContext ui;
  check(ui.init().ok(), "ui init for atlas");
  check(ui.cjk_merged() &&
            ui.cjk_glyph_count() ==
                ui_set.merge_codepoints.size(),
        "ui atlas full merge incl recent copy");
  ui.begin_frame({}, 1280, 800, 1.0f, 1.0f / 60.0f);
  ImFont* font = ImGui::GetFont();
  check(font != nullptr, "ui font present");
  bool glyphs = font != nullptr;
  const char* probe =
      "最近文件与项目浏览器置顶已失效取消暂无未打开标记"
      "已找到场景脚本资产其他";
  std::vector<std::uint32_t> cps;
  check(i18n::decode_utf8(probe, &cps).empty(),
        "glyph probe decodes");
  for (std::uint32_t cp : cps)
    if (font != nullptr &&
        font->FindGlyphNoFallback(
            static_cast<ImWchar>(cp)) == nullptr)
      glyphs = false;
  check(glyphs, "recent zh glyphs resolve no fallback");
  (void)ui.end_frame();
  ui.shutdown();
}

// Shared neutral-placeholder fixture for the data
// and frame tests: one pinned project, one scene,
// one older project, one missing project.
rc::RecentList118 fixture_list() {
  rc::RecentList118 list;
  (void)rc::record_recent118(&list, "projects/beta",
                             rc::EntryKind118::Project, 100);
  (void)rc::record_recent118(
      &list, "projects/alpha/scenes/main.wfscene",
      rc::EntryKind118::Scene, 300);
  (void)rc::record_recent118(&list, "projects/alpha",
                             rc::EntryKind118::Project, 200);
  (void)rc::record_recent118(&list, "projects/gone",
                             rc::EntryKind118::Project, 50);
  (void)rc::set_pinned118(&list, "projects/alpha", true);
  (void)rc::refresh_missing118(
      &list, [](const std::string& path) {
        return path != "projects/gone";
      });
  return list;
}

rc::ProjectBrowser118 fixture_browser() {
  std::vector<rc::ProjectFile118> listing;
  const char* paths[] = {"notes.txt",
                         "assets/textures/ground.png",
                         "scripts/intro.wfscript",
                         "project.wfproj",
                         "scenes/main.wfscene",
                         "scenes/level2.wfscene",
                         "assets/meshes/rock.glb"};
  for (const char* path : paths) {
    rc::ProjectFile118 file;
    file.rel_path = path;
    file.size_bytes = 128;
    listing.push_back(file);
  }
  return rc::browse_project118("projects/alpha", listing);
}

void test_recent_data() {
  // Normalization: lexical, no disk access.
  std::string normalized;
  check(rc::normalize_path118(
            "projects\\alpha\\.\\scenes\\..\\project.wfproj",
            &normalized)
                .empty() &&
            normalized == "projects/alpha/project.wfproj",
        "normalize folds backslash dot dotdot");
  check(rc::normalize_path118("/a/b/../../c", &normalized)
                .empty() &&
            normalized == "/c",
        "normalize clamps absolute dotdot");
  check(rc::normalize_path118("../x", &normalized).empty() &&
            normalized == "../x",
        "normalize keeps relative escape");
  check(rc::normalize_path118("~/projects/a/", &normalized)
                .empty() &&
            normalized == "~/projects/a",
        "normalize home anchor trailing slash");
  check(contains(rc::normalize_path118("  ", &normalized),
                 "EmptyPathRefused"),
        "empty path refused named");
  check(contains(rc::normalize_path118("a\tb", &normalized),
                 "ControlCharInPathRefused"),
        "control char refused named");

  // Display desensitizing.
  check(rc::display_path118("/home/someone/projects/a") ==
            "/home/~/projects/a",
        "display masks linux home user");
  check(rc::display_path118("/Users/someone/projects/a") ==
            "/Users/~/projects/a",
        "display masks mac home user");
  check(rc::display_path118("C:/Users/someone/projects/a") ==
            "C:/Users/~/projects/a",
        "display masks windows home user");
  check(rc::display_path118("/srv/work/projects/a",
                            "/srv/work") == "~/projects/a",
        "display collapses explicit home prefix");
  check(rc::display_path118("projects/alpha") ==
            "projects/alpha",
        "display neutral placeholder unchanged");

  // Classification.
  check(rc::classify_path118("projects/a/project.wfproj") ==
            rc::EntryKind118::Project &&
            rc::classify_path118("scenes/main.wfscene") ==
                rc::EntryKind118::Scene &&
            rc::classify_path118("scripts/intro.wfscript") ==
                rc::EntryKind118::Script &&
            rc::classify_path118("assets/ground.PNG") ==
                rc::EntryKind118::Asset &&
            rc::classify_path118("notes.txt") ==
                rc::EntryKind118::Other,
        "classify marker scene script asset other");

  // Fixture order: pinned first, then newest.
  rc::RecentList118 list = fixture_list();
  check(rc::validate_recent118(list).empty() &&
            list.entries.size() == 4 &&
            list.entries[0].path == "projects/alpha" &&
            list.entries[0].pinned &&
            list.entries[1].path ==
                "projects/alpha/scenes/main.wfscene" &&
            list.entries[2].path == "projects/beta" &&
            list.entries[3].path == "projects/gone" &&
            list.entries[3].missing &&
            rc::pinned_count118(list) == 1 &&
            rc::missing_count118(list) == 1,
        "fixture pinned first newest missing marked");

  // De-duplication on the normalized path: pin and
  // kind survive, timestamp updates, count stable.
  const rc::RecordResult118 again = rc::record_recent118(
      &list, "projects\\alpha", rc::EntryKind118::Other, 400);
  check(again.ok() && !again.inserted && again.evicted == 0 &&
            list.entries.size() == 4 &&
            list.entries[0].path == "projects/alpha" &&
            list.entries[0].pinned &&
            list.entries[0].kind == rc::EntryKind118::Project &&
            list.entries[0].last_opened_unix == 400,
        "record dedup pin kind survive ts updates");
  // Re-recording a missing entry clears the mark.
  check(rc::record_recent118(&list, "projects/gone",
                             rc::EntryKind118::Project, 500)
                .ok() &&
            rc::missing_count118(list) == 0 &&
            list.entries[1].path == "projects/gone",
        "re-record clears missing mark");

  // Capacity: eviction counted, oldest unpinned.
  rc::RecentList118 small;
  small.capacity = 3;
  (void)rc::record_recent118(&small, "projects/one",
                             rc::EntryKind118::Project, 10);
  (void)rc::record_recent118(&small, "projects/two",
                             rc::EntryKind118::Project, 20);
  (void)rc::record_recent118(&small, "projects/three",
                             rc::EntryKind118::Project, 30);
  const rc::RecordResult118 overflow = rc::record_recent118(
      &small, "projects/four", rc::EntryKind118::Project, 40);
  check(overflow.ok() && overflow.inserted &&
            overflow.evicted == 1 &&
            small.entries.size() == 3 &&
            small.entries.back().path == "projects/two",
        "capacity evicts oldest unpinned counted");
  // All pinned: refusal, list untouched.
  {
    std::vector<std::string> paths;
    for (const rc::RecentEntry118& entry : small.entries)
      paths.push_back(entry.path);
    for (const std::string& path : paths)
      (void)rc::set_pinned118(&small, path, true);
  }
  const rc::RecentList118 before = small;
  const rc::RecordResult118 refused = rc::record_recent118(
      &small, "projects/five", rc::EntryKind118::Project, 50);
  check(contains(refused.error, "CapacityPinnedRefused") &&
            small == before,
        "all pinned capacity refusal transactional");
  check(contains(rc::record_recent118(
                     &small, "projects/six",
                     rc::EntryKind118::Project, -1)
                     .error,
                 "NegativeTimestampRefused") &&
            small == before,
        "negative timestamp refused transactional");

  // Pin / remove of unknown entries refuse by name;
  // removal is explicit and works.
  check(contains(rc::set_pinned118(&list, "projects/nope", true),
                 "EntryNotFoundRefused"),
        "pin unknown refused named");
  check(rc::remove_recent118(&list, "projects/beta").empty() &&
            list.entries.size() == 3,
        "explicit removal works");
  check(contains(rc::remove_recent118(&list, "projects/beta"),
                 "EntryNotFoundRefused"),
        "remove unknown refused named");

  // Refresh marks, never deletes.
  const rc::RefreshResult118 refreshed = rc::refresh_missing118(
      &list, [](const std::string&) { return false; });
  check(refreshed.ok() && refreshed.missing == 3 &&
            refreshed.present == 0 && list.entries.size() == 3,
        "refresh marks all missing deletes none");
  check(contains(rc::refresh_missing118(&list, nullptr).error,
                 "NullPredicateRefused"),
        "null predicate refused named");
  std::printf("EVIDENCE %s\n",
              rc::describe118(list, fixture_browser()).c_str());
}

void test_serialization() {
  rc::RecentList118 list = fixture_list();
  (void)rc::record_recent118(
      &list, "projects/my project/scenes/main.wfscene",
      rc::EntryKind118::Scene, 600);
  std::string text;
  check(rc::serialize_recent118(list, &text).empty() &&
            contains(text, "shuttleforge-recent118 v1") &&
            contains(text, "projects/my%20project"),
        "serialize header escaped space");
  rc::RecentList118 parsed;
  check(rc::parse_recent118(text, &parsed).empty() &&
            parsed == list,
        "serialize parse round-trip identical");

  // Malformed texts refuse by name, target untouched.
  const rc::RecentList118 sentinel = fixture_list();
  const auto malformed = [&sentinel](const std::string& bad,
                                     const char* name,
                                     const char* what) {
    rc::RecentList118 target = sentinel;
    check(contains(rc::parse_recent118(bad, &target), name) &&
              target == sentinel,
          what);
  };
  malformed("", "EmptyDocumentRefused", "empty doc refused");
  malformed("nope v1 capacity=4\n", "BadHeaderRefused",
            "bad header refused");
  malformed("shuttleforge-recent118 v1 capacity=0\n",
            "BadCapacityRefused", "zero capacity refused");
  malformed("shuttleforge-recent118 v1 capacity=9999\n",
            "BadCapacityRefused", "huge capacity refused");
  malformed(
      "shuttleforge-recent118 v1 capacity=4\n"
      "entry kind=weird pinned=0 missing=0 ts=1 path=a/b\n",
      "UnknownKindRefused", "unknown kind refused");
  malformed(
      "shuttleforge-recent118 v1 capacity=4\n"
      "entry kind=scene pinned=2 missing=0 ts=1 path=a/b\n",
      "BadFlagRefused", "bad flag refused");
  malformed(
      "shuttleforge-recent118 v1 capacity=4\n"
      "entry kind=scene pinned=0 missing=0 ts=-1 path=a/b\n",
      "BadTimestampRefused", "negative ts refused");
  malformed(
      "shuttleforge-recent118 v1 capacity=4\n"
      "entry kind=scene pinned=0 missing=0 ts=1 path=a%2\n",
      "BadEscapeRefused", "bad escape refused");
  malformed(
      "shuttleforge-recent118 v1 capacity=4\n"
      "entry kind=scene pinned=0 missing=0 ts=1 path=a/b x=1\n",
      "BadEntryLineRefused", "extra field refused");
  malformed(
      "shuttleforge-recent118 v1 capacity=4\n"
      "entry kind=scene pinned=0 missing=0 ts=1 path=a/../b\n",
      "PathNotNormalizedRefused", "non-normalized path refused");
  malformed(
      "shuttleforge-recent118 v1 capacity=4\n"
      "entry kind=scene pinned=0 missing=0 ts=1 path=a/b\n"
      "entry kind=scene pinned=0 missing=0 ts=2 path=a/b\n",
      "DuplicatePathRefused", "duplicate path refused");
  malformed(
      "shuttleforge-recent118 v1 capacity=1\n"
      "entry kind=scene pinned=0 missing=0 ts=1 path=a/b\n"
      "entry kind=scene pinned=0 missing=0 ts=2 path=a/c\n",
      "OverCapacityRefused", "over capacity refused");
  malformed("shuttleforge-recent118 v1 capacity=4\n\n",
            "BlankLineRefused", "blank line refused");
  // Empty list round-trips too.
  rc::RecentList118 empty;
  std::string empty_text;
  rc::RecentList118 empty_parsed;
  empty_parsed.capacity = 7;
  check(rc::serialize_recent118(empty, &empty_text).empty() &&
            rc::parse_recent118(empty_text, &empty_parsed)
                .empty() &&
            empty_parsed == empty,
        "empty list round-trip");
}

void test_browser() {
  const rc::ProjectBrowser118 browser = fixture_browser();
  check(browser.ok() && browser.marker_found &&
            browser.total() == 7 && browser.scene_count == 2 &&
            browser.script_count == 1 &&
            browser.asset_count == 2 &&
            browser.other_count == 2 &&
            browser.root_label == "projects/alpha",
        "browser marker counts total");
  check(browser.files[0].rel_path == "project.wfproj" &&
            browser.files[1].rel_path == "scenes/level2.wfscene" &&
            browser.files[2].rel_path == "scenes/main.wfscene" &&
            browser.files[3].rel_path == "scripts/intro.wfscript" &&
            browser.files[4].rel_path ==
                "assets/meshes/rock.glb" &&
            browser.files[5].rel_path ==
                "assets/textures/ground.png" &&
            browser.files[6].rel_path == "notes.txt",
        "browser deterministic kind-group sort");
  // Input order does not change the result.
  std::vector<rc::ProjectFile118> reversed = browser.files;
  std::reverse(reversed.begin(), reversed.end());
  const rc::ProjectBrowser118 again =
      rc::browse_project118("projects/alpha", reversed);
  check(again.ok() && again.files == browser.files &&
            again.marker_found,
        "browser sort input-order independent");
  // Nested marker is not the root marker.
  std::vector<rc::ProjectFile118> nested;
  rc::ProjectFile118 nested_file;
  nested_file.rel_path = "sub/project.wfproj";
  nested.push_back(nested_file);
  const rc::ProjectBrowser118 nested_browser =
      rc::browse_project118("projects/alpha", nested);
  check(nested_browser.ok() && !nested_browser.marker_found &&
            nested_browser.other_count == 1,
        "nested marker not root marker");
  // Escaping / duplicate relative paths refuse.
  std::vector<rc::ProjectFile118> escaping;
  rc::ProjectFile118 escape_file;
  escape_file.rel_path = "../outside.wfscene";
  escaping.push_back(escape_file);
  check(contains(rc::browse_project118("projects/alpha", escaping)
                     .error,
                 "RelPathEscapesRootRefused"),
        "escaping rel path refused");
  std::vector<rc::ProjectFile118> dup_listing;
  rc::ProjectFile118 dup_file;
  dup_file.rel_path = "scenes/main.wfscene";
  dup_listing.push_back(dup_file);
  dup_listing.push_back(dup_file);
  check(contains(
            rc::browse_project118("projects/alpha", dup_listing)
                .error,
            "DuplicateRelPathRefused"),
        "duplicate rel path refused");
  // Honest empty browser.
  const rc::ProjectBrowser118 empty =
      rc::browse_project118("", {});
  check(empty.ok() && !empty.marker_found && empty.total() == 0,
        "empty browser honest empty");

  // Real directory scan over a temp fixture.
  namespace fs = std::filesystem;
  const fs::path root =
      fs::temp_directory_path() / "wf_recent118_scan_fixture";
  std::error_code ec;
  fs::remove_all(root, ec);
  fs::create_directories(root / "scenes", ec);
  fs::create_directories(root / "scripts", ec);
  fs::create_directories(root / "assets", ec);
  const auto write_file = [](const fs::path& path) {
    std::ofstream out(path);
    out << "fixture\n";
  };
  write_file(root / "project.wfproj");
  write_file(root / "scenes" / "main.wfscene");
  write_file(root / "scripts" / "intro.wfscript");
  write_file(root / "assets" / "ground.png");
  const rc::ProjectBrowser118 scanned =
      rc::scan_project_dir118(root.string(), "projects/alpha");
  check(scanned.ok() && scanned.marker_found &&
            scanned.total() == 4 && scanned.scene_count == 1 &&
            scanned.script_count == 1 &&
            scanned.asset_count == 1 &&
            scanned.root_label == "projects/alpha",
        "scan temp project marker counts");
  check(contains(rc::scan_project_dir118(
                     (root / "nope").string(), "projects/nope")
                     .error,
                 "ProjectRootNotDirectoryRefused"),
        "scan missing root refused named");
  fs::remove_all(root, ec);
  std::printf(
      "EVIDENCE browser files=%zu scenes=%zu scripts=%zu "
      "assets=%zu other=%zu marker=%s\n",
      browser.total(), browser.scene_count,
      browser.script_count, browser.asset_count,
      browser.other_count,
      browser.marker_found ? "found" : "not_found");
}
// CPU rasterizer over draw data sampling the
// atlas RGBA alpha (cut-110/113 route).
std::vector<std::uint8_t> rasterize(
    const std::uint8_t* atlas_rgba, int atlas_w, int atlas_h,
    const th::Color& bg, int width, int height) {
  std::vector<std::uint8_t> image(
      static_cast<std::size_t>(width) *
          static_cast<std::size_t>(height) * 4,
      255);
  for (std::size_t i = 0; i + 3 < image.size(); i += 4) {
    image[i] = bg.r;
    image[i + 1] = bg.g;
    image[i + 2] = bg.b;
    image[i + 3] = 255;
  }
  const ImDrawData* draw = ImGui::GetDrawData();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "raster draw data present");
  if (draw == nullptr) return image;
  for (int list_index = 0; list_index < draw->CmdListsCount;
       ++list_index) {
    const ImDrawList* list = draw->CmdLists[list_index];
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
      const int clip_x0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.x)));
      const int clip_y0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.y)));
      const int clip_x1 = std::min(
          width, static_cast<int>(std::ceil(cmd.ClipRect.z)));
      const int clip_y1 = std::min(
          height, static_cast<int>(std::ceil(cmd.ClipRect.w)));
      for (unsigned int e = 0; e + 2 < cmd.ElemCount; e += 3) {
        const ImDrawVert& a =
            list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset + e]];
        const ImDrawVert& b = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 1]];
        const ImDrawVert& c = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 2]];
        const float area = (b.pos.x - a.pos.x) *
                               (c.pos.y - a.pos.y) -
                           (b.pos.y - a.pos.y) *
                               (c.pos.x - a.pos.x);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(
            clip_x0,
            static_cast<int>(std::floor(std::min(
                a.pos.x, std::min(b.pos.x, c.pos.x)))));
        const int x1 = std::min(
            clip_x1,
            static_cast<int>(std::ceil(std::max(
                a.pos.x, std::max(b.pos.x, c.pos.x)))));
        const int y0 = std::max(
            clip_y0,
            static_cast<int>(std::floor(std::min(
                a.pos.y, std::min(b.pos.y, c.pos.y)))));
        const int y1 = std::min(
            clip_y1,
            static_cast<int>(std::ceil(std::max(
                a.pos.y, std::max(b.pos.y, c.pos.y)))));
        for (int y = y0; y < y1; ++y) {
          for (int x = x0; x < x1; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float w0 = ((b.pos.x - px) * (c.pos.y - py) -
                              (b.pos.y - py) * (c.pos.x - px)) /
                             area;
            const float w1 = ((c.pos.x - px) * (a.pos.y - py) -
                              (c.pos.y - py) * (a.pos.x - px)) /
                             area;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            const float u = w0 * a.uv.x + w1 * b.uv.x +
                            w2 * c.uv.x;
            const float v = w0 * a.uv.y + w1 * b.uv.y +
                            w2 * c.uv.y;
            const int tx = std::clamp(
                static_cast<int>(u * static_cast<float>(atlas_w)),
                0, atlas_w - 1);
            const int ty = std::clamp(
                static_cast<int>(v * static_cast<float>(atlas_h)),
                0, atlas_h - 1);
            const std::size_t texel =
                (static_cast<std::size_t>(ty) *
                     static_cast<std::size_t>(atlas_w) +
                 static_cast<std::size_t>(tx)) *
                4;
            const ImDrawVert* verts[3] = {&a, &b, &c};
            const float weights[3] = {w0, w1, w2};
            float src[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            for (int k = 0; k < 3; ++k) {
              const std::uint32_t col = verts[k]->col;
              src[0] += weights[k] *
                        static_cast<float>(col & 0xffu);
              src[1] += weights[k] *
                        static_cast<float>((col >> 8) & 0xffu);
              src[2] += weights[k] *
                        static_cast<float>((col >> 16) & 0xffu);
              src[3] += weights[k] *
                        static_cast<float>((col >> 24) & 0xffu);
            }
            const float alpha =
                (src[3] / 255.0f) *
                (static_cast<float>(atlas_rgba[texel + 3]) /
                 255.0f);
            if (alpha <= 0.0f) continue;
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            for (int ch = 0; ch < 3; ++ch) {
              const float tex = static_cast<float>(
                  atlas_rgba[texel + static_cast<std::size_t>(ch)]);
              const float shaded = src[ch] * tex / 255.0f;
              const float dst =
                  static_cast<float>(image[pixel + ch]);
              image[pixel + ch] = static_cast<std::uint8_t>(
                  std::clamp(shaded * alpha + dst * (1.0f - alpha),
                             0.0f, 255.0f));
            }
            image[pixel + 3] = 255;
          }
        }
      }
    }
  }
  return image;
}

std::size_t count_non_clear(const std::vector<std::uint8_t>& img,
                            const th::Color& bg) {
  std::size_t count = 0;
  for (std::size_t i = 0; i + 3 < img.size(); i += 4)
    if (img[i] != bg.r || img[i + 1] != bg.g ||
        img[i + 2] != bg.b)
      ++count;
  return count;
}

bool png_sig_ok(const std::vector<std::uint8_t>& png) {
  const std::uint8_t sig[8] = {137, 80, 78, 71,
                               13,  10, 26, 10};
  if (png.size() < 24) return false;
  for (int i = 0; i < 8; ++i)
    if (png[static_cast<std::size_t>(i)] != sig[i])
      return false;
  return true;
}
std::uint32_t png_be32(const std::vector<std::uint8_t>& png,
                       std::size_t at) {
  return (static_cast<std::uint32_t>(png[at]) << 24) |
         (static_cast<std::uint32_t>(png[at + 1]) << 16) |
         (static_cast<std::uint32_t>(png[at + 2]) << 8) |
         png[at + 3];
}

void write_evidence_png(const std::string& dir,
                        const char* name,
                        const std::vector<std::uint8_t>& image,
                        int width, int height) {
  std::filesystem::create_directories(dir);
  const std::string path = dir + "/" + name;
  const int written = stbi_write_png(
      path.c_str(), width, height, 4, image.data(), width * 4);
  check(written != 0, "evidence png written");
  std::ifstream in(path, std::ios::binary);
  std::vector<std::uint8_t> png(
      (std::istreambuf_iterator<char>(in)),
      std::istreambuf_iterator<char>());
  check(png_sig_ok(png), "evidence png signature");
  check(png_be32(png, 16) == static_cast<std::uint32_t>(width) &&
            png_be32(png, 20) ==
                static_cast<std::uint32_t>(height),
        "evidence png IHDR dimensions");
  check(png.size() > 5000, "evidence png size sane");
  std::printf("EVIDENCE png=%s bytes=%zu canvas=%dx%d\n",
              path.c_str(), png.size(), width, height);
}


void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 800;
  rc::RecentList118 list = fixture_list();
  const rc::ProjectBrowser118 browser = fixture_browser();

  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font = ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0, "frame font pixels");
    const th::Color bg = th::gray(18);
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000, "frame ink");
    write_evidence_png(dir, name, image, width, height);
  };
  const auto render_whole =
      [&](const s110::EditorSettings110& settings,
          rc::WholeWindowProbe118* probe) {
        i18n::I18nState state = settings.language;
        const s111::LocalizedCopy111 copy =
            s111::build_localized_copy111(
                rc::app_i18n_table118(), &state);
        check(copy.ok(), "frame copy builds");
        ui.begin_frame({}, static_cast<std::uint32_t>(width),
                       static_cast<std::uint32_t>(height), 1.0f,
                       1.0f / 60.0f);
        const std::string error = rc::render_whole_window118(
            &list, browser, settings, copy, probe);
        ImDrawData* draw = ui.end_frame();
        check(draw != nullptr && draw->TotalVtxCount > 0,
              "frame draw data");
        return error;
      };

  // Settings layout rows over 68 (separate frame,
  // not captured).
  {
    s110::EditorSettings110 settings =
        s111::default_app_settings111();
    ui.begin_frame({}, static_cast<std::uint32_t>(width),
                   static_cast<std::uint32_t>(height), 1.0f,
                   1.0f / 60.0f);
    s110::SettingsPanelProbe110 settings_probe;
    bool open = true;
    const std::string error =
        s111::render_settings_window111(
            &settings, &settings_probe, "Editor Settings",
            nullptr, &open, rc::app_registry118());
    check(error.empty() && settings_probe.panel_rows == 68,
          "settings layout rows 68");
    (void)ui.end_frame();
  }

  // EN whole window, recent panel open.
  s110::EditorSettings110 en_settings =
      s111::default_app_settings111();
  check(s110::set_panel_visible110(&en_settings,
                                   "recent_projects", true,
                                   rc::app_registry118())
            .empty(),
        "en settings recent visible");
  rc::WholeWindowProbe118 en_probe;
  check(render_whole(en_settings, &en_probe).empty(),
        "en whole window renders");
  check(en_probe.menu_labels == 3 &&
            en_probe.panel_titles == 8 &&
            en_probe.view_menu_items == 68 &&
            en_probe.dock_seed_entries == 68 &&
            en_probe.recent.recent_rows == 4 &&
            en_probe.recent.pinned_rows == 1 &&
            en_probe.recent.missing_rows == 1 &&
            en_probe.recent.browser_rows == 7,
        "en probe menu titles rows browser");
  capture("recent118_en_whole.png");

  // Injected click on the pinned project row.
  const rc::RowRect118 first = en_probe.recent.row_rects.front();
  check(first.path == "projects/alpha", "first row pinned alpha");
  const float cx = (first.x0 + first.x1) * 0.5f;
  const float cy = (first.y0 + first.y1) * 0.5f;
  rc::WholeWindowProbe118 click_probe;
  for (int step = 0; step < 3; ++step) {
    std::vector<wf::WindowEvent> events;
    wf::WindowEvent move;
    move.type = wf::WindowEventType::MouseMoved;
    move.mouse_x = cx;
    move.mouse_y = cy;
    events.push_back(move);
    if (step == 1) {
      wf::WindowEvent press;
      press.type = wf::WindowEventType::MouseButtonPressed;
      press.button = wf::MouseButton::Left;
      press.mouse_x = cx;
      press.mouse_y = cy;
      events.push_back(press);
    }
    if (step == 2) {
      wf::WindowEvent release;
      release.type = wf::WindowEventType::MouseButtonReleased;
      release.button = wf::MouseButton::Left;
      release.mouse_x = cx;
      release.mouse_y = cy;
      events.push_back(release);
    }
    ui.begin_frame(events, static_cast<std::uint32_t>(width),
                   static_cast<std::uint32_t>(height), 1.0f,
                   1.0f / 60.0f);
    i18n::I18nState state = en_settings.language;
    const s111::LocalizedCopy111 copy =
        s111::build_localized_copy111(rc::app_i18n_table118(),
                                      &state);
    (void)rc::render_whole_window118(&list, browser,
                                     en_settings, copy,
                                     &click_probe);
    (void)ui.end_frame();
  }
  check(click_probe.recent.clicked &&
            click_probe.recent.clicked_path == "projects/alpha" &&
            click_probe.recent.clicked_kind ==
                rc::EntryKind118::Project &&
            !click_probe.recent.clicked_missing,
        "injected row click reports project open request");
  std::printf("EVIDENCE click path=%s kind=%s\n",
              click_probe.recent.clicked_path.c_str(),
              rc::kind_name118(click_probe.recent.clicked_kind));

  // ZH whole window, zh title + body.
  s110::EditorSettings110 zh_settings = en_settings;
  check(s110::set_language110(&zh_settings,
                              i18n::Language::ZhCn,
                              rc::app_registry118())
            .empty(),
        "zh settings");
  rc::WholeWindowProbe118 zh_probe;
  check(render_whole(zh_settings, &zh_probe).empty(),
        "zh whole window renders");
  check(zh_probe.view_menu_items == 68 &&
            zh_probe.recent.recent_rows == 4 &&
            zh_probe.recent.pinned_rows == 1 &&
            zh_probe.recent.missing_rows == 1 &&
            zh_probe.recent.browser_rows == 7,
        "zh probe rows browser");
  capture("recent118_zh_whole.png");
  ui.shutdown();
}
}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance118-20261227";
  test_registration_ripple();
  test_catalog();
  test_atlas();
  test_recent_data();
  test_serialization();
  test_browser();
  test_frames(dir);
  std::printf("editor118 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
