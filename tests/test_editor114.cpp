// 114th cut B group: editor command palette
// (editor_cmdpalette114.h). Covers:
//   - catalog aggregation: shortcuts73 actions
//     (rebound chords reflected) merged with
//     actions54 menu descriptors + actions54-only
//     menu actions, 66 registry panels, settings
//     switches (theme/language/DPI/reset), self
//     action excluded by name, deterministic
//     order, invalid inputs refused;
//   - fuzzy search: subsequence + scoring order,
//     Chinese copy searchable, empty/whitespace
//     query named handling, invalid UTF-8 and
//     over-long query refused, limit + totals;
//   - chord check: Ctrl+Shift+P already held by
//     command_palette (primary, no table change),
//     Ctrl+P free + registrable dry-run but not
//     registered; rebound holders named and
//     toggling through them refused;
//   - keyboard state machine: open/query/move
//     wrap-around both ends, Enter executes and
//     closes, refused Enter stays open with
//     selection unchanged, Escape closes+clears;
//   - execution dispatch: dispatch93 host seam,
//     actions54 enable conditions, panel
//     visibility + settings setters transactional
//     (illegal commands leave settings/selection
//     untouched), native-ImGui action refused;
//   - headless evidence: palette frame (search
//     box + highlighted selection) on the default
//     atlas and a zh frame inside UiContext on
//     the merged CJK atlas, CPU-rasterized PNGs.
// Honest gap: palette not mounted in EditorApp
// (Ctrl+Shift+P still opens the actions panel
// there, Ctrl+P not in the master table); real
// window / click / key press / GPU upload
// NOT_VERIFIED. A3 unauthorized
// (a3_online_authorized=false). Own main, single
// TU plus UiContext and vendored ImGui sources.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb -O0
//   -Wall -Wextra -Werror tests/test_editor114.cpp
//   src/editor/ui_context.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance114-20261227).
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

#include "weftforge/editor/editor_cmdpalette114.h"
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

namespace cp = wf::editor::cmdpalette114;
namespace s110 = wf::editor::settings110;
namespace s111 = wf::editor::settings111;
namespace reg = wf::editor::registry73;
namespace sc = wf::editor::shortcuts73;
namespace d93 = wf::editor::dispatch93;
namespace a54 = wf::editor::actions54;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

struct FakeHost : d93::ShortcutHost93 {
  std::vector<std::string> executed;
  std::string refuse_action;
  d93::DispatchResult93 execute_shortcut_action(
      const std::string& action_id) override {
    d93::DispatchResult93 result;
    result.action_id = action_id;
    if (action_id == refuse_action) {
      result.outcome = d93::DispatchOutcome::RefusedNamed;
      result.message = "fake_host_refusal:" + action_id;
      return result;
    }
    executed.push_back(action_id);
    result.outcome = d93::DispatchOutcome::Executed;
    result.message = "fake_host_executed:" + action_id;
    return result;
  }
};

bool hit_has(const cp::SearchResult114& search,
             const char* command_id) {
  for (const cp::ScoredCommand114& hit : search.hits)
    if (hit.command_id == command_id) return true;
  return false;
}
int hit_index(const cp::SearchResult114& search,
              const char* command_id) {
  for (std::size_t i = 0; i < search.hits.size(); ++i)
    if (search.hits[i].command_id == command_id)
      return static_cast<int>(i);
  return -1;
}

void test_catalog() {
  check(!cp::kRealWindowVerified && !cp::kRealClickVerified &&
            !cp::kRealKeyPressVerified &&
            !cp::kGpuUploadVerified &&
            !cp::kEditorAppMounted &&
            !cp::kCtrlPRegisteredInTable && !cp::kA3Authorized &&
            !cp::kBeyondUeClaimed && cp::kWrapAround,
        "honest caliber flags");
  const cp::Catalog114 catalog = cp::default_catalog114();
  check(catalog.ok(), "default catalog builds");
  // 29 shortcut actions - self + 6 actions54-only
  // (delete_selection, play, pause, stop,
  // save_layout, reset_layout) = 34.
  check(catalog.action_count == 34, "action count 34");
  check(catalog.panel_count == 66, "panel count 66");
  check(catalog.setting_count == 11,
        "setting count 11 (3 theme 2 language 5 dpi reset)");
  check(catalog.commands.size() == 111, "total 111 commands");
  check(catalog.excluded_self == 1, "self excluded once");
  check(catalog.find("action:command_palette") == nullptr,
        "palette cannot open itself");
  const cp::Command114* save =
      catalog.find("action:save_scene");
  check(save != nullptr && save->title_en == "Save Scene" &&
            contains(save->detail, "Ctrl+S") &&
            contains(save->detail, "File/Save Scene") &&
            save->title_zh == "保存场景",
        "save_scene merged actions54+shortcuts73+i18n zh");
  const cp::Command114* play = catalog.find("action:play");
  check(play != nullptr && contains(play->detail, "F5"),
        "actions54-only play included with chord");
  const cp::Command114* settings_panel =
      catalog.find("panel:settings");
  check(settings_panel != nullptr &&
            contains(settings_panel->title_en, "Editor Settings") &&
            contains(settings_panel->title_zh, "编辑器设置") &&
            contains(settings_panel->detail, "hidden"),
        "settings panel command zh + hidden detail");
  const cp::Command114* theme =
      catalog.find("setting:theme:dark");
  check(theme != nullptr && theme->detail == "current" &&
            !theme->title_zh.empty(),
        "theme dark current marker + zh");
  check(catalog.find("setting:dpi_milli:1250") != nullptr &&
            catalog.find("setting:language:zh-CN") != nullptr &&
            catalog.find("setting:reset_shortcuts") != nullptr,
        "dpi/language/reset setting commands");
  // Deterministic: rebuild is byte-identical order.
  const cp::Catalog114 again = cp::default_catalog114();
  check(again.commands == catalog.commands,
        "catalog deterministic rebuild");
  bool sorted = true;
  for (std::size_t i = 1; i < catalog.commands.size(); ++i)
    if (static_cast<int>(catalog.commands[i - 1].kind) >
        static_cast<int>(catalog.commands[i].kind))
      sorted = false;
  check(sorted, "catalog kind order actions panels settings");

  // Rebound chord is reflected in the catalog.
  s110::EditorSettings110 settings =
      s111::default_app_settings111();
  check(s111::rebind_shortcut111(&settings, "save_scene",
                                 "Ctrl+Alt+S",
                                 s111::app_registry111())
            .empty(),
        "rebind save_scene for catalog test");
  const cp::Catalog114 rebound = cp::build_catalog114(
      s111::app_registry111(), settings,
      s111::app_i18n_table111());
  check(rebound.ok() &&
            contains(rebound.find("action:save_scene")->detail,
                     "Ctrl+Alt+S"),
        "catalog reflects rebound chord");

  // Invalid inputs refused by name, empty catalog.
  s110::EditorSettings110 bad = s111::default_app_settings111();
  bad.dpi_milli = 1;
  const cp::Catalog114 refused = cp::build_catalog114(
      s111::app_registry111(), bad, s111::app_i18n_table111());
  check(!refused.ok() && refused.commands.empty() &&
            contains(refused.error, "SettingsRefused"),
        "invalid settings catalog refused");
  i18n::Table bad_table = s111::app_i18n_table111();
  bad_table.entries.clear();
  i18n::Entry entry;
  entry.key = "panel.settings";
  entry.kind = i18n::EntryKind::Panel;
  entry.en = "";
  entry.zh = "";
  bad_table.entries.push_back(entry);
  const cp::Catalog114 refused_table = cp::build_catalog114(
      s111::app_registry111(), s111::default_app_settings111(),
      bad_table);
  check(!refused_table.ok() &&
            contains(refused_table.error, "I18nTableRefused"),
        "invalid i18n table catalog refused");
}

void test_search() {
  const cp::Catalog114 catalog = cp::default_catalog114();
  const cp::SearchResult114 empty = cp::search114(catalog, "");
  check(empty.ok() && empty.empty_query &&
            empty.hits.size() == catalog.commands.size() &&
            empty.total_matches == catalog.commands.size() &&
            empty.hits[0].score == 0,
        "empty query whole catalog named handling");
  const cp::SearchResult114 spaces =
      cp::search114(catalog, "  \t ");
  check(spaces.ok() && spaces.empty_query &&
            spaces.hits.size() == catalog.commands.size(),
        "whitespace query treated empty named");
  const cp::SearchResult114 limited =
      cp::search114(catalog, "", 5);
  check(limited.hits.size() == 5 &&
            limited.total_matches == catalog.commands.size(),
        "empty query limit + total");

  const cp::SearchResult114 save = cp::search114(catalog, "save");
  check(save.ok() && !save.empty_query &&
            hit_has(save, "action:save_scene") &&
            hit_has(save, "action:save_scene_as") &&
            hit_has(save, "action:save_layout"),
        "save hits actions");
  check(hit_index(save, "action:save_scene") <
            hit_index(save, "action:save_layout"),
        "save_scene ranks above save_layout");
  check(save.hits[0].score > 0, "positive scores");
  bool descending = true;
  for (std::size_t i = 1; i < save.hits.size(); ++i)
    if (save.hits[i - 1].score < save.hits[i].score)
      descending = false;
  check(descending, "scores descending");
  // Deterministic repeat.
  const cp::SearchResult114 save2 =
      cp::search114(catalog, "save");
  check(save2.hits.size() == save.hits.size() &&
            save2.hits[0].command_id == save.hits[0].command_id &&
            save2.hits[0].score == save.hits[0].score,
        "search deterministic");
  // Subsequence, case-insensitive.
  const cp::SearchResult114 sub = cp::search114(catalog, "SVSCN");
  check(hit_has(sub, "action:save_scene"),
        "subsequence case-insensitive SVSCN");
  // Chinese copy searchable.
  const cp::SearchResult114 zh =
      cp::search114(catalog, "保存场景");
  check(zh.ok() && !zh.hits.empty() &&
            zh.hits[0].command_id == "action:save_scene",
        "zh query 保存场景 top hit save_scene");
  const cp::SearchResult114 zh_panel =
      cp::search114(catalog, "编辑器设置");
  check(hit_has(zh_panel, "panel:settings"),
        "zh query 编辑器设置 hits settings panel");
  const cp::SearchResult114 zh_theme =
      cp::search114(catalog, "主题");
  check(hit_has(zh_theme, "setting:theme:dark") &&
            hit_has(zh_theme, "setting:theme:light"),
        "zh query 主题 hits theme settings");
  // Keywords / detail searchable.
  check(hit_has(cp::search114(catalog, "console"),
                "panel:console_log"),
        "keyword console hits panel");
  check(hit_has(cp::search114(catalog, "ctrl+shift+s"),
                "action:save_scene_as"),
        "chord detail searchable");
  // No match is ok with zero hits.
  const cp::SearchResult114 none =
      cp::search114(catalog, "zzzzqqqq");
  check(none.ok() && none.hits.empty() &&
            none.total_matches == 0,
        "no match zero hits ok");
  // Refusals.
  const std::string invalid_utf8 = "\xff\xfe";
  const cp::SearchResult114 bad =
      cp::search114(catalog, invalid_utf8);
  check(!bad.ok() && contains(bad.error, "QueryUtf8Refused"),
        "invalid utf8 query refused");
  const std::string overlong = "\xc0\x80";
  check(!cp::search114(catalog, overlong).ok(),
        "overlong utf8 refused");
  const std::string too_long(65, 'a');
  const cp::SearchResult114 long_result =
      cp::search114(catalog, too_long);
  check(!long_result.ok() &&
            contains(long_result.error, "QueryTooLongRefused"),
        "over-long query refused");
  cp::Catalog114 broken;
  broken.error = "synthetic";
  check(!cp::search114(broken, "save").ok(),
        "broken catalog search refused");
}

void test_chords() {
  const sc::ShortcutTable table = sc::default_table();
  check(table.shortcuts.size() == 29, "master table 29");
  const cp::ChordCheck114 chords = cp::check_chords114(table);
  check(chords.ok() && chords.primary_is_palette &&
            chords.primary_holder == "command_palette",
        "Ctrl+Shift+P already held by command_palette");
  check(chords.alias_free && chords.alias_holder.empty() &&
            chords.alias_registrable &&
            chords.alias_register_error.empty(),
        "Ctrl+P free and registrable dry-run");
  check(table.shortcuts.size() == 29,
        "dry-run did not register Ctrl+P in table");

  // Rebound: Ctrl+P taken by undo -> named holder,
  // not registrable, toggle refused.
  s110::EditorSettings110 settings =
      s111::default_app_settings111();
  check(s111::rebind_shortcut111(&settings, "undo", "Ctrl+P",
                                 s111::app_registry111())
            .empty(),
        "rebind undo to Ctrl+P");
  const cp::ChordCheck114 taken =
      cp::check_chords114(settings.shortcuts);
  check(taken.ok() && !taken.alias_free &&
            taken.alias_holder == "undo" &&
            !taken.alias_registrable &&
            contains(taken.alias_register_error, "Ctrl+P"),
        "Ctrl+P holder named after rebind");
  // Rebound primary away from the palette.
  s110::EditorSettings110 settings2 =
      s111::default_app_settings111();
  check(s111::rebind_shortcut111(&settings2, "command_palette",
                                 "Ctrl+Alt+P",
                                 s111::app_registry111())
            .empty(),
        "rebind palette chord away");
  const cp::ChordCheck114 moved =
      cp::check_chords114(settings2.shortcuts);
  check(moved.ok() && !moved.primary_is_palette &&
            moved.primary_holder.empty(),
        "primary chord vacated named empty holder");
  // Invalid table refused.
  sc::ShortcutTable invalid = table;
  invalid.shortcuts.push_back(invalid.shortcuts[0]);
  check(!cp::check_chords114(invalid).ok(),
        "invalid table chord check refused");
}

struct Fixture {
  cp::Catalog114 catalog = cp::default_catalog114();
  s110::EditorSettings110 settings =
      s111::default_app_settings111();
  FakeHost host;
  a54::ActionRegistry actions;
  cp::Backends114 backends;
  Fixture() {
    a54::register_builtin_actions(actions);
    backends.host = &host;
    backends.actions = &actions;
    backends.settings = &settings;
    backends.registry = s111::app_registry111();
    backends.action_context.has_document = true;
    backends.action_context.document_dirty = true;
    backends.action_context.has_selection = true;
  }
};

void test_execute() {
  Fixture fx;
  // dispatch93 host seam.
  cp::ExecuteResult114 result =
      cp::execute114(fx.catalog, "action:undo", &fx.backends);
  check(result.ok() && result.outcome == "executed" &&
            fx.host.executed.size() == 1 &&
            fx.host.executed[0] == "undo",
        "action via dispatch93 host seam");
  // Host refusal propagates named.
  fx.host.refuse_action = "redo";
  result = cp::execute114(fx.catalog, "action:redo",
                          &fx.backends);
  check(!result.ok() && contains(result.error, "HostRefused") &&
            contains(result.error, "fake_host_refusal"),
        "host refusal named");
  fx.host.refuse_action.clear();
  // Native ImGui action refused by name.
  result = cp::execute114(fx.catalog, "action:select_all_text",
                          &fx.backends);
  check(!result.ok() &&
            contains(result.error, "NativeImGuiRefused"),
        "select_all_text native refused");
  // Null host refused.
  cp::Backends114 no_host = fx.backends;
  no_host.host = nullptr;
  result = cp::execute114(fx.catalog, "action:undo", &no_host);
  check(!result.ok() && contains(result.error, "HostNullRefused"),
        "null host refused");
  // actions54-only action with enable condition.
  bool paused = false;
  check(fx.actions.bind("pause",
                        [&paused](const a54::ActionContext&) {
                          paused = true;
                          return std::string();
                        })
            .empty(),
        "bind pause callback");
  fx.backends.action_context.play =
      wf::editor::shell::PlayMode::Edit;
  result = cp::execute114(fx.catalog, "action:pause",
                          &fx.backends);
  check(!result.ok() && contains(result.error, "ActionRefused") &&
            contains(result.error, "ActionDisabled") && !paused,
        "pause disabled in edit mode refused, callback not run");
  fx.backends.action_context.play =
      wf::editor::shell::PlayMode::PlayInEditor;
  result = cp::execute114(fx.catalog, "action:pause",
                          &fx.backends);
  check(result.ok() && paused, "pause executes while playing");
  // No backends at all for actions54-only.
  cp::Backends114 bare;
  bare.settings = &fx.settings;
  result = cp::execute114(fx.catalog, "action:pause", &bare);
  check(!result.ok() &&
            contains(result.error, "NoBackendRefused"),
        "no backend refused named");
  // Unknown command.
  result = cp::execute114(fx.catalog, "action:nope", &fx.backends);
  check(!result.ok() &&
            contains(result.error, "CommandUnknownRefused"),
        "unknown command refused");
  check(!cp::execute114(fx.catalog, "action:undo", nullptr).ok(),
        "null backends refused");

  // Panel open transactional.
  const std::uint64_t rev0 = fx.settings.revision;
  result = cp::execute114(fx.catalog, "panel:settings",
                          &fx.backends);
  check(result.ok() && result.outcome == "opened" &&
            result.revision_before == rev0 &&
            result.revision_after == rev0 + 1 &&
            wf::editor::window75::is_visible(
                fx.settings.visibility, "settings"),
        "panel settings opened revision+1");
  result = cp::execute114(fx.catalog, "panel:settings",
                          &fx.backends);
  check(result.ok() && result.outcome == "already_visible" &&
            result.revision_after == rev0 + 1,
        "panel already visible no-op named");
  // Crafted unknown panel refused, settings untouched.
  cp::Catalog114 crafted = fx.catalog;
  cp::Command114 bogus;
  bogus.command_id = "panel:no_such_panel";
  bogus.kind = cp::CommandKind::Panel;
  bogus.target_id = "no_such_panel";
  bogus.title_en = "Open panel: bogus";
  crafted.commands.push_back(bogus);
  const s110::EditorSettings110 before = fx.settings;
  result = cp::execute114(crafted, "panel:no_such_panel",
                          &fx.backends);
  check(!result.ok() && contains(result.error, "PanelRefused") &&
            fx.settings == before,
        "unknown panel refused settings untouched");

  // Settings setters transactional.
  result = cp::execute114(fx.catalog, "setting:theme:light",
                          &fx.backends);
  check(result.ok() && result.outcome == "applied" &&
            fx.settings.theme.current == th::ThemeId::Light,
        "theme light applied");
  result = cp::execute114(fx.catalog, "setting:language:zh-CN",
                          &fx.backends);
  check(result.ok() &&
            fx.settings.language.current == i18n::Language::ZhCn,
        "language zh-CN applied");
  result = cp::execute114(fx.catalog, "setting:dpi_milli:1500",
                          &fx.backends);
  check(result.ok() && fx.settings.dpi_milli == 1500,
        "dpi 1500 applied");
  // Crafted illegal setting values refused untouched.
  cp::Command114 bad_theme;
  bad_theme.command_id = "setting:theme:neon";
  bad_theme.kind = cp::CommandKind::Setting;
  bad_theme.target_id = "theme";
  bad_theme.title_en = "Theme: Neon";
  bad_theme.setting_op = cp::SettingOp::Theme;
  bad_theme.setting_value = "neon";
  crafted.commands.push_back(bad_theme);
  cp::Command114 bad_dpi;
  bad_dpi.command_id = "setting:dpi_milli:99999";
  bad_dpi.kind = cp::CommandKind::Setting;
  bad_dpi.target_id = "dpi_milli";
  bad_dpi.title_en = "DPI scale: bogus";
  bad_dpi.setting_op = cp::SettingOp::DpiMilli;
  bad_dpi.setting_value = "99999";
  crafted.commands.push_back(bad_dpi);
  const s110::EditorSettings110 before2 = fx.settings;
  check(!cp::execute114(crafted, "setting:theme:neon",
                        &fx.backends)
             .ok() &&
            fx.settings == before2,
        "illegal theme refused untouched");
  check(!cp::execute114(crafted, "setting:dpi_milli:99999",
                        &fx.backends)
             .ok() &&
            fx.settings == before2,
        "illegal dpi refused untouched");
  // Reset shortcuts after a rebind.
  check(s111::rebind_shortcut111(&fx.settings, "undo", "Ctrl+P",
                                 fx.backends.registry)
            .empty(),
        "rebind before reset");
  result = cp::execute114(fx.catalog, "setting:reset_shortcuts",
                          &fx.backends);
  check(result.ok() &&
            s111::chord_for_action111(fx.settings, "undo") ==
                "Ctrl+Z",
        "reset shortcuts applied");
  // Null settings for panel/setting refused.
  cp::Backends114 no_settings = fx.backends;
  no_settings.settings = nullptr;
  check(!cp::execute114(fx.catalog, "panel:settings",
                        &no_settings)
             .ok(),
        "null settings panel refused");
}

void test_state_machine() {
  Fixture fx;
  const cp::ChordCheck114 chords =
      cp::check_chords114(fx.settings.shortcuts);
  cp::PaletteState114 state;
  check(!state.open && state.selected == -1, "starts closed");
  check(contains(cp::set_query114(&state, fx.catalog, "save"),
                 "PaletteClosedRefused"),
        "query while closed refused");
  check(contains(cp::move114(&state, 1), "PaletteClosedRefused"),
        "move while closed refused");

  cp::KeyResult114 key = cp::key114(
      &state, fx.catalog, chords,
      cp::PaletteKey114::TogglePrimary, &fx.backends);
  check(key.ok() && key.action == "opened" && state.open &&
            state.empty_query &&
            state.hits.size() == fx.catalog.commands.size() &&
            state.selected == 0,
        "Ctrl+Shift+P opens with full catalog");
  // Wrap-around both ends.
  check(cp::move114(&state, -1).empty() &&
            state.selected ==
                static_cast<int>(state.hits.size()) - 1,
        "up from first wraps to last");
  check(cp::move114(&state, 1).empty() && state.selected == 0,
        "down from last wraps to first");
  key = cp::key114(&state, fx.catalog, chords,
                   cp::PaletteKey114::Down, &fx.backends);
  check(key.ok() && key.action == "moved" &&
            state.selected == 1,
        "down moves");
  key = cp::key114(&state, fx.catalog, chords,
                   cp::PaletteKey114::Up, &fx.backends);
  check(key.ok() && state.selected == 0, "up moves back");

  // Query narrows and resets selection.
  check(cp::set_query114(&state, fx.catalog, "保存场景").empty() &&
            !state.hits.empty() && state.selected == 0 &&
            state.hits[0].command_id == "action:save_scene",
        "zh query narrows selection reset");
  // Refused query leaves state untouched.
  const std::string query_before = state.query;
  const int selected_before = state.selected;
  check(!cp::set_query114(&state, fx.catalog, "\xff").empty() &&
            state.query == query_before &&
            state.selected == selected_before,
        "invalid query state untouched");
  // Enter executes and closes.
  key = cp::key114(&state, fx.catalog, chords,
                   cp::PaletteKey114::Enter, &fx.backends);
  check(key.ok() && key.action == "executed_closed" &&
            !state.open && state.executed_count == 1 &&
            state.last_executed == "action:save_scene" &&
            fx.host.executed.back() == "save_scene",
        "enter executes save_scene and closes");

  // Alias toggle opens; Escape closes and clears.
  key = cp::key114(&state, fx.catalog, chords,
                   cp::PaletteKey114::ToggleAlias, &fx.backends);
  check(key.ok() && state.open, "Ctrl+P alias opens");
  check(cp::set_query114(&state, fx.catalog, "theme").empty(),
        "query theme");
  key = cp::key114(&state, fx.catalog, chords,
                   cp::PaletteKey114::Escape, &fx.backends);
  check(key.ok() && key.action == "closed" && !state.open &&
            state.query.empty() && state.hits.empty() &&
            state.selected == -1,
        "escape closes and clears");
  key = cp::key114(&state, fx.catalog, chords,
                   cp::PaletteKey114::Escape, &fx.backends);
  check(key.ok() && key.action == "ignored_closed",
        "escape while closed ignored");

  // Enter with no hits refused, stays open.
  check(cp::open114(&state, fx.catalog).empty(), "reopen");
  check(cp::set_query114(&state, fx.catalog, "zzzzqqqq")
            .empty() &&
            state.hits.empty() && state.selected == -1,
        "no-hit query selection -1");
  key = cp::key114(&state, fx.catalog, chords,
                   cp::PaletteKey114::Enter, &fx.backends);
  check(!key.ok() && contains(key.error, "NoSelectionRefused") &&
            state.open,
        "enter without hits refused stays open");
  key = cp::key114(&state, fx.catalog, chords,
                   cp::PaletteKey114::Down, &fx.backends);
  check(!key.ok() && state.open && state.selected == -1,
        "move without hits refused stays open");

  // Refused Enter (host) stays open, selection kept.
  check(cp::set_query114(&state, fx.catalog, "undo").empty(),
        "query undo");
  fx.host.refuse_action = "undo";
  const int sel = state.selected;
  key = cp::key114(&state, fx.catalog, chords,
                   cp::PaletteKey114::Enter, &fx.backends);
  check(!key.ok() && key.action == "refused_open" &&
            state.open && state.selected == sel &&
            contains(state.last_error, "HostRefused"),
        "refused enter stays open selection unchanged");
  fx.host.refuse_action.clear();
  key = cp::key114(&state, fx.catalog, chords,
                   cp::PaletteKey114::Enter, &fx.backends);
  check(key.ok() && !state.open, "enter after refusal succeeds");

  // Toggle through a held chord refused, state kept.
  s110::EditorSettings110 rebound =
      s111::default_app_settings111();
  check(s111::rebind_shortcut111(&rebound, "undo", "Ctrl+P",
                                 s111::app_registry111())
            .empty(),
        "rebind undo Ctrl+P for toggle refusal");
  const cp::ChordCheck114 held =
      cp::check_chords114(rebound.shortcuts);
  key = cp::key114(&state, fx.catalog, held,
                   cp::PaletteKey114::ToggleAlias, &fx.backends);
  check(!key.ok() && contains(key.error, "ChordHeldRefused") &&
            contains(key.error, "held_by=undo") && !state.open,
        "alias toggle refused when Ctrl+P held by undo");
  key = cp::key114(&state, fx.catalog, held,
                   cp::PaletteKey114::TogglePrimary,
                   &fx.backends);
  check(key.ok() && state.open,
        "primary toggle still works when alias held");
  check(cp::close114(&state).empty(), "close");
  check(contains(cp::describe114(fx.catalog, state),
                 "real_key=NOT_VERIFIED") &&
            contains(cp::describe114(fx.catalog, state),
                     "commands=111"),
        "describe honest");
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
  Fixture fx;
  cp::PaletteState114 state;
  check(cp::open114(&state, fx.catalog).empty(), "frame open");
  check(cp::set_query114(&state, fx.catalog, "save").empty(),
        "frame query save");
  check(cp::move114(&state, 1).empty(), "frame select second");
  const cp::PaletteFrame114 frame = cp::render_palette_frame114(
      state, fx.catalog, fx.settings, 1280, 800);
  check(frame.ok(), "palette frame renders");
  check(frame.probe.rows_drawn > 3 &&
            frame.probe.highlighted_rows == 1 &&
            frame.probe.selected_row == 1,
        "frame rows + one highlighted selection");
  check(frame.probe.search_x1 > frame.probe.search_x0 &&
            frame.probe.selected_x1 > frame.probe.selected_x0 &&
            frame.probe.selected_y0 > frame.probe.search_y1,
        "search box above highlighted row rects");
  check(contains(cp::describe_frame114(frame),
                 "gpu_upload=NOT_VERIFIED"),
        "frame describe honest");
  const cp::PaletteFrame114 again = cp::render_palette_frame114(
      state, fx.catalog, fx.settings, 1280, 800);
  check(again.evidence.total_vtx == frame.evidence.total_vtx &&
            again.evidence.total_idx == frame.evidence.total_idx,
        "frame deterministic");
  check(!cp::render_palette_frame114(state, fx.catalog,
                                     fx.settings, 100, 100)
             .ok(),
        "bad frame size refused");
  s110::EditorSettings110 invalid = fx.settings;
  invalid.dpi_milli = 1;
  check(!cp::render_palette_frame114(state, fx.catalog, invalid,
                                     1280, 800)
             .ok(),
        "invalid settings frame refused");

  // EN evidence PNG in a caller context (default
  // atlas), same body code as the frame above.
  const int width = 1280;
  const int height = 800;
  {
    ImGuiContext* context = ImGui::CreateContext();
    check(context != nullptr, "en context created");
    ImGui::SetCurrentContext(context);
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(static_cast<float>(width),
                            static_cast<float>(height));
    io.DeltaTime = 1.0f / 60.0f;
    io.IniFilename = nullptr;
    unsigned char* pixels = nullptr;
    int atlas_w = 0;
    int atlas_h = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &atlas_w, &atlas_h);
    check(pixels != nullptr && atlas_w > 0, "en atlas built");
    std::vector<std::uint8_t> atlas(
        pixels, pixels + static_cast<std::size_t>(atlas_w) *
                             static_cast<std::size_t>(atlas_h) *
                             4);
    io.Fonts->SetTexID(static_cast<ImTextureID>(1));
    th::Theme theme;
    check(th::current_theme(fx.settings.theme, &theme).empty(),
          "en theme resolved");
    check(wf::editor::theme109::apply_theme_scaled(
              theme, fx.settings.dpi_scale(), &ImGui::GetStyle())
              .empty(),
          "en theme applied");
    cp::PaletteState114 copy = state;
    cp::PaletteProbe114 probe;
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(243.0f, 80.0f));
    ImGui::SetNextWindowSize(ImVec2(794.0f, 576.0f));
    ImGui::Begin("CommandPalette###cmdpalette114_en", nullptr,
                 ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoCollapse |
                     ImGuiWindowFlags_NoTitleBar);
    check(cp::render_palette_body114(&copy, fx.catalog,
                                     fx.settings, &probe)
              .empty(),
          "en body renders");
    ImGui::End();
    ImGui::Render();
    const th::Color bg =
        theme.color_or(th::Token::Background, th::gray(0));
    const std::vector<std::uint8_t> image =
        rasterize(atlas.data(), atlas_w, atlas_h, bg, width,
                  height);
    check(count_non_clear(image, bg) > 20000,
          "en evidence ink present");
    write_evidence_png(dir, "cmdpalette114_en_save.png", image,
                       width, height);
    ImGui::DestroyContext();
  }

  // ZH evidence PNG inside UiContext on the
  // merged CJK atlas: query 保存, zh titles from
  // the i18n106 table, selection highlighted.
  {
    s110::EditorSettings110 zh_settings = fx.settings;
    check(s110::set_language110(&zh_settings, i18n::Language::ZhCn,
                                fx.backends.registry)
              .empty(),
          "zh settings language");
    cp::PaletteState114 zh_state;
    check(cp::open114(&zh_state, fx.catalog).empty(), "zh open");
    check(cp::set_query114(&zh_state, fx.catalog, "保存")
              .empty() &&
              !zh_state.hits.empty(),
          "zh query 保存 hits");
    UiContext ui;
    check(ui.init().ok(), "ui context init");
    check(ui.cjk_merged(), "ui context cjk merged");
    std::printf("EVIDENCE ui_context route=%s glyphs=%zu\n",
                ui.cjk_route().c_str(), ui.cjk_glyph_count());
    ui.begin_frame({}, static_cast<std::uint32_t>(width),
                   static_cast<std::uint32_t>(height), 1.0f,
                   1.0f / 60.0f);
    cp::PaletteProbe114 probe;
    ImGui::SetNextWindowPos(ImVec2(243.0f, 80.0f));
    ImGui::SetNextWindowSize(ImVec2(794.0f, 576.0f));
    ImGui::Begin("CommandPalette###cmdpalette114_zh", nullptr,
                 ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoCollapse |
                     ImGuiWindowFlags_NoTitleBar);
    check(cp::render_palette_body114(&zh_state, fx.catalog,
                                     zh_settings, &probe)
              .empty(),
          "zh body renders");
    ImGui::End();
    check(probe.rows_drawn >= 2 && probe.highlighted_rows == 1 &&
              probe.selected_row == 0,
          "zh rows + highlighted first");
    ImDrawData* draw = ui.end_frame();
    check(draw != nullptr && draw->TotalVtxCount > 0,
          "zh draw data present");
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font = ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0 && font_h > 0,
          "zh font pixels present");
    th::Theme theme;
    check(th::current_theme(zh_settings.theme, &theme).empty(),
          "zh theme resolved");
    const th::Color bg =
        theme.color_or(th::Token::Background, th::gray(0));
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w), static_cast<int>(font_h),
        bg, width, height);
    check(count_non_clear(image, bg) > 20000,
          "zh evidence ink present");
    write_evidence_png(dir, "cmdpalette114_zh_baocun.png", image,
                       width, height);
    ui.shutdown();
    check(!ui.initialized(), "ui context shutdown");
  }
}
}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance114-20261227";
  test_catalog();
  test_search();
  test_chords();
  test_execute();
  test_state_machine();
  test_frames(dir);
  std::printf("editor114 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
