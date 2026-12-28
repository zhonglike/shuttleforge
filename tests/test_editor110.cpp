// 110th cut B group: unified editor settings
// panel data layer + persistence
// (editor_settings110.h).
// Covers:
//   - defaults gathered from the owning systems
//     (theme108 dark, i18n106 en, DPI 1.0,
//     shortcuts73 29 bindings, window75 default
//     visibility over the 65-panel registry);
//   - transactional field setters: theme /
//     language / DPI / shortcut rebind / panel
//     visibility, same-value no-ops, revision
//     counting, illegal values refused by name
//     with the live settings untouched;
//   - shortcut conflict detection (global
//     collides with everything, disjoint contexts
//     may share a chord, reserved chords refused,
//     dry-run check names conflicts);
//   - multi-field patch all-or-nothing, including
//     two rebinds conflicting with each other;
//   - whole-model validation mutations;
//   - serialization round-trip (subsystem blocks
//     delegated to their own parsers) and strict
//     tamper refusals, target untouched;
//   - ini persistence four states (disabled /
//     seed / load / refused) mirroring the theme
//     and layout ini opt-in pattern, shutdown
//     save only for clean seed/load, real temp
//     file where a refused file stays
//     byte-identical;
//   - headless settings panel frames (Appearance
//     / Display / Shortcuts / Layout sections):
//     draw data non-empty, probe counts, theme
//     switch changes vertex colors, same-settings
//     re-render deterministic, injected-event
//     click on the real radio rows switches theme
//     and language;
//   - CPU-rasterized panel frame PNG evidence
//     (draw triangles + font atlas sampling),
//     non-clear pixels and color diversity
//     asserted, raster determinism byte-equal.
// Real window GUI, real clicking and GPU upload
// NOT_VERIFIED (no DISPLAY, injected events,
// dummy TexID). The panel is not yet mounted in
// EditorApp and language / rebind / DPI /
// visibility are not yet applied by the app --
// named gaps in the header. A3 unauthorized
// (a3_online_authorized=false), AiPolicy not
// widened. Own main, single TU plus vendored
// ImGui sources.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb -O0
//   -Wall -Wextra -Werror tests/test_editor110.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance110-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_settings110.h"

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

namespace s110 = wf::editor::settings110;
namespace th = wf::editor::theme108;
namespace i18n = wf::editor::i18n106;
namespace sc = wf::editor::shortcuts73;
namespace w75 = wf::editor::window75;
using s110::EditorSettings110;

std::string chord_of(const EditorSettings110& settings,
                     const char* action_id) {
  for (const sc::ShortcutEntry& entry :
       settings.shortcuts.shortcuts)
    if (entry.action_id == action_id) return entry.chord;
  return "";
}

std::string replaced(std::string text, const char* from,
                     const char* to) {
  const std::size_t at = text.find(from);
  check(at != std::string::npos, "tamper anchor present");
  if (at != std::string::npos)
    text.replace(at, std::string(from).size(), to);
  return text;
}

void test_defaults_and_setters() {
  EditorSettings110 settings = s110::default_settings110();
  check(s110::validate_settings110(settings).empty(),
        "default settings validate");
  check(settings.theme.current == th::ThemeId::Dark,
        "default theme dark");
  check(settings.language.current == i18n::Language::En,
        "default language en");
  check(settings.dpi_milli == 1000 && settings.dpi_scale() == 1.0f,
        "default dpi 1.0");
  check(settings.shortcuts.shortcuts.size() == 29,
        "default shortcuts 29");
  check(settings.visibility.visible_ids.size() == 5,
        "default visible panels 5");
  check(settings.revision == 0, "default revision 0");
  check(contains(s110::describe_settings110(settings),
                 "theme=dark"),
        "describe names theme");
  check(contains(s110::describe_settings110(settings),
                 "a3_online_authorized=false"),
        "describe names a3 false");
  check(!s110::kEditorAppMounted && !s110::kA3Authorized &&
            !s110::kRealWindowVerified &&
            !s110::kRealClickVerified &&
            !s110::kGpuUploadVerified,
        "honest flags false");

  // Theme switching counts switches + revision once.
  check(s110::set_theme110(&settings, th::ThemeId::Light)
            .empty(),
        "set theme light ok");
  check(settings.theme.current == th::ThemeId::Light &&
            settings.theme.switch_count == 1 &&
            settings.revision == 1,
        "theme light counted");
  check(s110::set_theme110(&settings, th::ThemeId::Light)
            .empty(),
        "set same theme ok");
  check(settings.theme.switch_count == 1 &&
            settings.revision == 1,
        "same theme no-op");
  EditorSettings110 before = settings;
  std::string error = s110::set_theme110(
      &settings, static_cast<th::ThemeId>(99));
  check(contains(error, "ThemeIdRefused"),
        "illegal theme id refused by name");
  check(settings == before, "illegal theme untouched");
  check(s110::set_theme_by_name110(&settings, "high_contrast")
            .empty(),
        "set theme by name ok");
  before = settings;
  error = s110::set_theme_by_name110(&settings, "blue");
  check(contains(error, "ThemeNameRefused"),
        "unknown theme name refused by name");
  check(settings == before, "unknown theme untouched");
  check(contains(s110::set_theme110(nullptr, th::ThemeId::Dark),
                 "NullTarget"),
        "null theme target refused");

  // Language switching.
  check(s110::set_language_by_tag110(&settings, "zh-CN")
            .empty(),
        "set language zh ok");
  check(settings.language.current == i18n::Language::ZhCn &&
            settings.language.switch_count == 1,
        "language zh counted");
  const std::uint64_t revision = settings.revision;
  check(s110::set_language110(&settings, i18n::Language::ZhCn)
            .empty(),
        "set same language ok");
  check(settings.revision == revision, "same language no-op");
  before = settings;
  error = s110::set_language_by_tag110(&settings, "fr");
  check(contains(error, "LanguageTagRefused"),
        "unknown language tag refused by name");
  check(settings == before, "unknown language untouched");
  error = s110::set_language110(
      &settings, static_cast<i18n::Language>(7));
  check(contains(error, "LanguageValueRefused"),
        "illegal language value refused by name");
  check(settings == before, "illegal language untouched");

  // DPI milli bounds are the shared 0.25..8.
  check(s110::set_dpi_milli110(&settings, 250).empty(),
        "dpi 0.25 ok");
  check(s110::set_dpi_milli110(&settings, 8000).empty(),
        "dpi 8 ok");
  check(s110::set_dpi_scale110(&settings, 1.25f).empty(),
        "dpi float 1.25 ok");
  check(settings.dpi_milli == 1250, "dpi milli stored exact");
  const int bad_milli[] = {249, 8001, 0, -5};
  for (int bad : bad_milli) {
    before = settings;
    error = s110::set_dpi_milli110(&settings, bad);
    check(contains(error, "DpiRefused"),
          "dpi milli out of range refused by name");
    check(settings == before, "dpi refusal untouched");
  }
  const float bad_scale[] = {
      0.1f, 9.0f,
      std::numeric_limits<float>::quiet_NaN(),
      std::numeric_limits<float>::infinity()};
  for (float bad : bad_scale) {
    before = settings;
    error = s110::set_dpi_scale110(&settings, bad);
    check(contains(error, "DpiRefused"),
          "dpi scale illegal refused by name");
    check(settings == before, "dpi scale refusal untouched");
  }
}

void test_shortcuts() {
  EditorSettings110 settings = s110::default_settings110();
  const std::vector<s110::ShortcutRow110> rows =
      s110::shortcut_rows110(settings);
  check(rows.size() == 29, "shortcut rows 29");
  check(s110::find_conflicts110(settings.shortcuts).empty(),
        "default table conflict-free");
  check(chord_of(settings, "save_scene") == "Ctrl+S",
        "default save chord");

  // Dry-run normalizes and does not mutate.
  const EditorSettings110 before = settings;
  s110::RebindCheck110 dry =
      s110::check_rebind110(settings, "save_scene", "ctrl+q");
  check(dry.ok() && dry.normalized_chord == "Ctrl+Q",
        "dry-run rebind normalized");
  check(settings == before, "dry-run does not mutate");

  // Conflict dry-run: open_scene onto Ctrl+S (global).
  dry = s110::check_rebind110(settings, "open_scene",
                              "Ctrl+S");
  check(contains(dry.error, "ShortcutConflictRefused"),
        "conflict dry-run refused by name");
  check(dry.conflicts.size() == 1 &&
            dry.conflicts.front().chord == "Ctrl+S",
        "conflict dry-run names pair");
  check(settings == before, "conflict dry-run untouched");

  // Global chord onto a viewport action also collides.
  dry = s110::check_rebind110(settings, "gizmo_move",
                              "Ctrl+S");
  check(contains(dry.error, "ShortcutConflictRefused"),
        "global vs viewport conflict refused");

  // Disjoint contexts may share a chord: W is
  // viewport gizmo_move; rename_actor is outliner.
  dry = s110::check_rebind110(settings, "rename_actor", "W");
  check(dry.ok(), "disjoint contexts share chord ok");

  // Reserved / unknown / malformed refusals.
  dry = s110::check_rebind110(settings, "save_scene",
                              "Alt+F4");
  check(contains(dry.error, "ShortcutReservedChordRefused"),
        "reserved chord refused by name");
  dry = s110::check_rebind110(settings, "no_such_action",
                              "Ctrl+Q");
  check(contains(dry.error, "ShortcutActionUnknownRefused"),
        "unknown action refused by name");
  dry = s110::check_rebind110(settings, "save_scene",
                              "Ctrl+Banana");
  check(!dry.ok(), "unknown key refused");
  dry = s110::check_rebind110(settings, "save_scene",
                              "Ctrl+Ctrl+Q");
  check(contains(dry.error, "DuplicateModifier"),
        "duplicate modifier refused by name");

  // Real rebind commits once; same chord is a no-op.
  check(s110::rebind_shortcut110(&settings, "save_scene",
                                 "ctrl+q")
            .empty(),
        "rebind save ok");
  check(chord_of(settings, "save_scene") == "Ctrl+Q" &&
            settings.revision == 1,
        "rebind committed counted");
  check(s110::rebind_shortcut110(&settings, "save_scene",
                                 "Ctrl+Q")
            .empty(),
        "rebind same chord ok");
  check(settings.revision == 1, "rebind same chord no-op");

  // Conflicting rebind leaves the table untouched.
  const EditorSettings110 snapshot = settings;
  const std::string error = s110::rebind_shortcut110(
      &settings, "open_scene", "Ctrl+Q");
  check(contains(error, "ShortcutConflictRefused"),
        "conflicting rebind refused by name");
  check(settings == snapshot, "conflicting rebind untouched");

  // Reset restores defaults; second reset is a no-op.
  check(s110::reset_shortcuts110(&settings).empty(),
        "reset shortcuts ok");
  check(chord_of(settings, "save_scene") == "Ctrl+S",
        "reset restored chord");
  const std::uint64_t revision = settings.revision;
  check(s110::reset_shortcuts110(&settings).empty(),
        "reset again ok");
  check(settings.revision == revision, "reset again no-op");
}

void test_visibility_and_patch() {
  EditorSettings110 settings = s110::default_settings110();
  check(!w75::is_visible(settings.visibility, "console_log"),
        "console hidden by default");
  check(s110::set_panel_visible110(&settings, "console_log",
                                   true)
            .empty(),
        "show console ok");
  check(w75::is_visible(settings.visibility, "console_log") &&
            settings.visibility.visible_ids.size() == 6 &&
            settings.revision == 1,
        "show console counted");
  check(s110::set_panel_visible110(&settings, "console_log",
                                   true)
            .empty(),
        "show visible panel ok");
  check(settings.revision == 1, "show visible panel no-op");
  EditorSettings110 before = settings;
  std::string error = s110::set_panel_visible110(
      &settings, "no_such_panel", true);
  check(contains(error, "Window75UnknownPanelRefused"),
        "unknown panel refused by name");
  check(settings == before, "unknown panel untouched");
  check(s110::toggle_panel_visible110(&settings, "console_log")
            .empty(),
        "toggle console off ok");
  check(!w75::is_visible(settings.visibility, "console_log"),
        "toggle console off applied");
  before = settings;
  error = s110::toggle_panel_visible110(&settings, "nope");
  check(!error.empty() && settings == before,
        "toggle unknown refused untouched");

  // Patch: every field at once, one revision bump.
  s110::SettingsPatch110 patch;
  patch.theme = th::ThemeId::Light;
  patch.language = i18n::Language::ZhCn;
  patch.dpi_milli = 1500;
  s110::ShortcutRebind110 rebind;
  rebind.action_id = "save_scene";
  rebind.chord = "Ctrl+Q";
  patch.shortcut_rebinds.push_back(rebind);
  s110::PanelVisibilityChange110 change;
  change.panel_id = "console_log";
  change.visible = true;
  patch.panel_visibility.push_back(change);
  const std::uint64_t revision = settings.revision;
  check(s110::apply_patch110(&settings, patch).empty(),
        "full patch ok");
  check(settings.theme.current == th::ThemeId::Light &&
            settings.language.current == i18n::Language::ZhCn &&
            settings.dpi_milli == 1500 &&
            chord_of(settings, "save_scene") == "Ctrl+Q" &&
            w75::is_visible(settings.visibility,
                            "console_log"),
        "full patch applied all fields");
  check(settings.revision == revision + 1,
        "full patch one revision bump");

  // Patch with one illegal field: nothing applies.
  before = settings;
  s110::SettingsPatch110 bad_patch;
  bad_patch.theme = th::ThemeId::Dark;
  bad_patch.dpi_milli = 99999;
  error = s110::apply_patch110(&settings, bad_patch);
  check(contains(error, "PatchRefused") &&
            contains(error, "field=dpi_milli"),
        "bad patch refused by field name");
  check(settings == before, "bad patch all-or-nothing");

  // Two rebinds conflicting with each other.
  s110::SettingsPatch110 clash;
  s110::ShortcutRebind110 first;
  first.action_id = "save_scene";
  first.chord = "Ctrl+J";
  clash.shortcut_rebinds.push_back(first);
  s110::ShortcutRebind110 second;
  second.action_id = "open_scene";
  second.chord = "Ctrl+J";
  clash.shortcut_rebinds.push_back(second);
  error = s110::apply_patch110(&settings, clash);
  check(contains(error, "ShortcutConflictRefused"),
        "patch internal conflict refused");
  check(settings == before, "patch internal conflict untouched");

  // Empty patch is a no-op; unknown panel refused.
  check(s110::apply_patch110(&settings, s110::SettingsPatch110())
            .empty(),
        "empty patch ok");
  check(settings == before, "empty patch no-op");
  s110::SettingsPatch110 bad_panel;
  s110::PanelVisibilityChange110 bad_change;
  bad_change.panel_id = "ghost_panel";
  bad_change.visible = true;
  bad_panel.panel_visibility.push_back(bad_change);
  error = s110::apply_patch110(&settings, bad_panel);
  check(contains(error, "field=panel_visibility"),
        "patch unknown panel refused by field");
  check(settings == before, "patch unknown panel untouched");
}

void test_validate_mutations() {
  const EditorSettings110 good = s110::default_settings110();
  EditorSettings110 mutated = good;
  mutated.window_open = true;
  check(contains(s110::validate_settings110(mutated),
                 "WindowOpenRefused"),
        "window_open claim refused");
  mutated = good;
  mutated.theme.window_open = true;
  check(contains(s110::validate_settings110(mutated),
                 "field=theme"),
        "theme window_open refused");
  mutated = good;
  mutated.language.current = static_cast<i18n::Language>(3);
  check(contains(s110::validate_settings110(mutated),
                 "LanguageValueRefused"),
        "bad language enum refused");
  mutated = good;
  mutated.dpi_milli = 100;
  check(contains(s110::validate_settings110(mutated),
                 "DpiRefused"),
        "bad dpi refused");
  mutated = good;
  mutated.shortcuts.dispatched = true;
  check(contains(s110::validate_settings110(mutated),
                 "ShortcutDispatchedRefused"),
        "dispatched claim refused");
  mutated = good;
  mutated.shortcuts.shortcuts.push_back(
      mutated.shortcuts.shortcuts.front());
  check(!s110::validate_settings110(mutated).empty(),
        "duplicate shortcut refused");
  mutated = good;
  mutated.visibility.visible_ids.push_back("ghost_panel");
  std::sort(mutated.visibility.visible_ids.begin(),
            mutated.visibility.visible_ids.end());
  check(contains(s110::validate_settings110(mutated),
                 "Window75UnknownPanelRefused"),
        "unknown visible panel refused");
  mutated = good;
  std::reverse(mutated.visibility.visible_ids.begin(),
               mutated.visibility.visible_ids.end());
  check(contains(s110::validate_settings110(mutated),
                 "Window75VisibilityNotCanonical"),
        "unsorted visibility refused");
  // Revision overflow: a change at max revision is
  // refused transactionally.
  mutated = good;
  mutated.revision = static_cast<std::uint64_t>(-1);
  const EditorSettings110 snapshot = mutated;
  const std::string error =
      s110::set_theme110(&mutated, th::ThemeId::Light);
  check(contains(error, "RevisionOverflowRefused"),
        "revision overflow refused by name");
  check(mutated == snapshot, "revision overflow untouched");
}

EditorSettings110 modified_settings() {
  EditorSettings110 settings = s110::default_settings110();
  check(s110::set_theme110(&settings, th::ThemeId::Light)
            .empty(),
        "modified theme");
  check(s110::set_language_by_tag110(&settings, "zh-CN")
            .empty(),
        "modified language");
  check(s110::set_dpi_milli110(&settings, 1250).empty(),
        "modified dpi");
  check(s110::rebind_shortcut110(&settings, "save_scene",
                                 "Ctrl+Q")
            .empty(),
        "modified rebind");
  check(s110::set_panel_visible110(&settings, "console_log",
                                   true)
            .empty(),
        "modified visibility");
  return settings;
}

void test_serialization() {
  const EditorSettings110 settings = modified_settings();
  const s110::SerializeResult110 serialized =
      s110::serialize_settings110(settings);
  check(serialized.ok(), "serialize ok");
  check(contains(serialized.text,
                 "shuttleforge-editor-settings v1\n"),
        "serialize header");
  check(contains(serialized.text, "begin shortcuts\n") &&
            contains(serialized.text, "begin visibility\n"),
        "serialize blocks present");
  const s110::SerializeResult110 again =
      s110::serialize_settings110(settings);
  check(again.text == serialized.text,
        "serialize deterministic");
  EditorSettings110 parsed;
  check(s110::parse_settings110(serialized.text, &parsed)
            .empty(),
        "parse ok");
  check(parsed == settings, "round-trip equal");
  check(s110::serialize_settings110(parsed).text ==
            serialized.text,
        "round-trip text identical");

  // Invalid model refuses to serialize.
  EditorSettings110 invalid = settings;
  invalid.dpi_milli = 1;
  check(!s110::serialize_settings110(invalid).ok(),
        "serialize invalid refused");

  // Tamper matrix: every case refused by name and
  // the target left untouched.
  struct Tamper {
    const char* from;
    const char* to;
    const char* needle;
    const char* what;
  };
  const Tamper tampers[] = {
      {"shuttleforge-editor-settings v1",
       "shuttleforge-editor-settings v2",
       "SettingsIniVersionMismatch", "version header"},
      {"dpi_milli=1250", "dpi_milli=99999",
       "dpi_milli_range", "dpi range"},
      {"dpi_milli=1250", "dpi_milli=01250", "dpi_milli",
       "dpi leading zero"},
      {"revision=5", "revision=-1", "revision",
       "revision negative"},
      {"window_open=false\nbegin theme",
       "window_open=true\nbegin theme", "window_open",
       "window open claim"},
      {"theme=light", "theme=blue", "block_theme",
       "theme block value"},
      {"language=zh-CN", "language=fr", "block_language",
       "language block value"},
      {"begin language", "begin shortcuts", "block_begin",
       "block order"},
      {"end visibility\n", "", "block_end",
       "missing block end"},
  };
  for (const Tamper& tamper : tampers) {
    EditorSettings110 target = settings;
    const std::string text =
        replaced(serialized.text, tamper.from, tamper.to);
    const std::string error =
        s110::parse_settings110(text, &target);
    check(contains(error, tamper.needle), tamper.what);
    check(target == settings, "tamper target untouched");
  }
  // Shortcut conflict inside the block: open_scene
  // chord Ctrl+O -> Ctrl+Q collides with rebound save.
  {
    EditorSettings110 target = settings;
    const std::string text = replaced(
        serialized.text, "chord=Ctrl%2BO", "chord=Ctrl%2BQ");
    const std::string error =
        s110::parse_settings110(text, &target);
    check(contains(error, "block_shortcuts"),
          "shortcut block conflict refused");
    check(target == settings, "shortcut tamper untouched");
  }
  // Unknown panel inside the visibility block.
  {
    EditorSettings110 target = settings;
    const std::string text = replaced(
        serialized.text, "visible id=console_log",
        "visible id=ghost_panel");
    const std::string error =
        s110::parse_settings110(text, &target);
    check(contains(error, "block_visibility"),
          "visibility block unknown panel refused");
    check(target == settings, "visibility tamper untouched");
  }
  // Structural refusals.
  const EditorSettings110 snapshot = settings;
  EditorSettings110 target = settings;
  check(contains(s110::parse_settings110(
                     serialized.text + "extra=1\n", &target),
                 "trailing_lines"),
        "trailing line refused");
  check(contains(s110::parse_settings110(
                     serialized.text.substr(
                         0, serialized.text.size() - 1),
                     &target),
                 "missing_final_newline"),
        "missing final newline refused");
  check(contains(s110::parse_settings110(
                     replaced(serialized.text, "dpi_milli",
                              "dpi_milli\r"),
                     &target),
                 "carriage_return"),
        "carriage return refused");
  check(contains(s110::parse_settings110(
                     replaced(serialized.text, "revision=",
                              "\nrevision="),
                     &target),
                 "blank_line"),
        "blank line refused");
  check(contains(s110::parse_settings110("", &target),
                 "missing_final_newline"),
        "empty text refused");
  check(contains(s110::parse_settings110(serialized.text,
                                         nullptr),
                 "null_target"),
        "null parse target refused");
  check(target == snapshot, "structural tamper untouched");
}

std::string read_file(const std::filesystem::path& path) {
  std::ifstream in(path, std::ios::binary);
  std::ostringstream buffer;
  buffer << in.rdbuf();
  return buffer.str();
}
bool write_file(const std::filesystem::path& path,
                const std::string& text) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  out << text;
  return out.good();
}

void test_persistence() {
  check(s110::settings_ini_filename110(1) ==
            "shuttleforge_editor_settings.v1.ini",
        "settings ini filename");
  s110::SettingsIniPath110 path =
      s110::settings_ini_path110("cfg/dir/");
  check(path.ok() &&
            path.path ==
                "cfg/dir/shuttleforge_editor_settings.v1.ini",
        "settings ini path joins");
  path = s110::settings_ini_path110("");
  check(path.ok() &&
            path.path == "shuttleforge_editor_settings.v1.ini",
        "settings ini path bare");
  path = s110::settings_ini_path110("cfg", 2);
  check(contains(path.error, "SettingsIniVersionMismatch"),
        "settings ini version refused by name");
  path = s110::settings_ini_path110("../escape");
  check(contains(path.error, "DirectoryRefused"),
        "dotdot directory refused");
  path = s110::settings_ini_path110("cfg\\dir");
  check(path.ok() &&
            path.path ==
                "cfg/dir/shuttleforge_editor_settings.v1.ini",
        "native separator dir folded canonical");
  path = s110::settings_ini_path110("..\\escape");
  check(contains(path.error, "DirectoryRefused"),
        "backslash dotdot refused");

  const EditorSettings110 settings = modified_settings();
  const std::string text =
      s110::serialize_settings110(settings).text;

  // Disabled: host preset untouched, no save, even
  // with a malformed existing file present.
  s110::SettingsStartup110 startup =
      s110::decide_settings_startup110(
          false, "cfg", std::string("garbage\n"));
  check(startup.decision ==
            s110::SettingsStartupDecision110::Disabled,
        "startup disabled");
  check(!startup.persistence_active(),
        "disabled persistence inactive");
  check(startup.settings == s110::default_settings110(),
        "disabled runs defaults");
  s110::SettingsSave110 save =
      s110::prepare_settings_save110(startup, settings);
  check(contains(save.error, "SettingsIniSaveRefused") &&
            contains(save.error, "decision=disabled"),
        "disabled save refused by name");

  // Seed: enabled, no file yet; shutdown writes.
  startup = s110::decide_settings_startup110(true, "cfg",
                                             std::nullopt);
  check(startup.decision ==
            s110::SettingsStartupDecision110::SeedDefault,
        "startup seed");
  check(startup.persistence_active(), "seed persistence active");
  save = s110::prepare_settings_save110(startup, settings);
  check(save.ok() && save.text == text,
        "seed save prepares text");
  check(save.path ==
            "cfg/shuttleforge_editor_settings.v1.ini",
        "seed save path");

  // Load: existing valid file round-trips.
  startup = s110::decide_settings_startup110(true, "cfg", text);
  check(startup.decision ==
            s110::SettingsStartupDecision110::LoadExisting,
        "startup load");
  check(startup.settings == settings, "loaded settings equal");
  save = s110::prepare_settings_save110(startup,
                                        startup.settings);
  check(save.ok() && save.text == text, "load save round-trip");

  // Refused: malformed file named, defaults run,
  // shutdown never writes over it.
  const std::string malformed =
      replaced(text, "theme=light", "theme=blue");
  startup =
      s110::decide_settings_startup110(true, "cfg", malformed);
  check(startup.decision ==
            s110::SettingsStartupDecision110::RefusedNamed,
        "startup refused");
  check(contains(startup.status, "file_preserved"),
        "refused status names preservation");
  check(startup.settings == s110::default_settings110(),
        "refused runs defaults named");
  save = s110::prepare_settings_save110(startup, settings);
  check(contains(save.error, "decision=refused_named"),
        "refused save refused by name");

  // Bad directory is a named refusal too.
  startup = s110::decide_settings_startup110(true, "../x",
                                             std::nullopt);
  check(startup.decision ==
            s110::SettingsStartupDecision110::RefusedNamed,
        "bad directory startup refused");

  // Real temp file: refused file stays
  // byte-identical; seed save then reloads equal.
  const std::filesystem::path dir =
      std::filesystem::current_path() / "settings110_test_tmp";
  std::filesystem::create_directories(dir);
  const std::filesystem::path file =
      dir / "shuttleforge_editor_settings.v1.ini";
  check(write_file(file, malformed), "write malformed file");
  const std::string on_disk = read_file(file);
  startup = s110::decide_settings_startup110(
      true, dir.string(), on_disk);
  check(startup.decision ==
            s110::SettingsStartupDecision110::RefusedNamed,
        "real file refused startup");
  save = s110::prepare_settings_save110(startup, settings);
  check(!save.ok(), "real file refused save");
  check(read_file(file) == malformed,
        "refused file byte-identical");
  startup = s110::decide_settings_startup110(true, dir.string(),
                                             std::nullopt);
  save = s110::prepare_settings_save110(startup, settings);
  check(save.ok() && write_file(save.path, save.text),
        "seed save written");
  startup = s110::decide_settings_startup110(
      true, dir.string(), read_file(file));
  check(startup.decision ==
                s110::SettingsStartupDecision110::LoadExisting &&
            startup.settings == settings,
        "real file reload equal");
  std::filesystem::remove_all(dir);
}

void test_headless_frames() {
  const EditorSettings110 settings = s110::default_settings110();
  const s110::SettingsFrame110 frame =
      s110::render_settings_frame110(settings, 1280, 800);
  check(frame.ok(), "headless frame ok");
  // Scoped update (124th cut): the panel gained
  // a fifth Autosave section; the 110th cut's
  // four-section record stands for its scope.
  check(frame.probe.sections == 5, "frame five sections");
  check(frame.probe.theme_items == 3, "frame theme items 3");
  check(frame.probe.language_items == 2,
        "frame language items 2");
  check(frame.probe.shortcut_rows == 29,
        "frame shortcut rows 29");
  check(frame.probe.shortcut_conflicts == 0,
        "frame conflicts none");
  check(frame.probe.panel_rows == 65, "frame panel rows 65");
  check(frame.probe.visible_panels == 5,
        "frame visible panels 5");
  check(frame.evidence.draw_cmds >= 2, "frame draw cmds");
  check(frame.evidence.total_vtx > 1000, "frame vertices");
  check(frame.evidence.total_idx > frame.evidence.total_vtx,
        "frame indices");
  std::printf("EVIDENCE %s\n",
              s110::describe_frame110(frame).c_str());

  // Same settings re-render deterministically.
  const s110::SettingsFrame110 again =
      s110::render_settings_frame110(settings, 1280, 800);
  check(again.evidence.total_vtx == frame.evidence.total_vtx &&
            again.evidence.total_idx ==
                frame.evidence.total_idx &&
            again.evidence.vertex_colors ==
                frame.evidence.vertex_colors,
        "frame deterministic");

  // Light theme + zh + DPI changes the vertex colors.
  const EditorSettings110 modified = modified_settings();
  const s110::SettingsFrame110 light =
      s110::render_settings_frame110(modified, 1280, 800);
  check(light.ok(), "light frame ok");
  check(light.evidence.vertex_colors !=
            frame.evidence.vertex_colors,
        "theme switch changes vertex colors");
  check(light.probe.visible_panels == 6,
        "light frame visible panels 6");
  std::printf("EVIDENCE %s\n",
              s110::describe_frame110(light).c_str());

  // Refusals: bad size, invalid model.
  check(contains(s110::render_settings_frame110(settings, 100,
                                                800)
                     .error,
                 "FrameSizeRefused"),
        "bad frame size refused");
  EditorSettings110 invalid = settings;
  invalid.dpi_milli = 1;
  check(!s110::render_settings_frame110(invalid, 1280, 800)
             .ok(),
        "invalid settings frame refused");
}

// One panel frame in a caller-owned context with
// optional injected mouse, for click + raster
// evidence. Caller destroys the context.
struct PanelRun {
  EditorSettings110 settings;
  s110::SettingsPanelProbe110 probe;
  std::vector<std::uint8_t> atlas;
  int atlas_w = 0;
  int atlas_h = 0;
};

void panel_frame(PanelRun& run, float mouse_x, float mouse_y,
                 bool mouse_down) {
  ImGuiIO& io = ImGui::GetIO();
  io.MousePos = ImVec2(mouse_x, mouse_y);
  io.MouseDown[0] = mouse_down;
  ImGui::NewFrame();
  const std::string error =
      s110::render_settings_panel110(&run.settings, &run.probe);
  check(error.empty(), "panel frame renders");
  ImGui::Render();
}

PanelRun make_panel_run(const EditorSettings110& settings,
                        int width, int height) {
  PanelRun run;
  run.settings = settings;
  ImGuiContext* context = ImGui::CreateContext();
  check(context != nullptr, "panel context created");
  ImGui::SetCurrentContext(context);
  ImGuiIO& io = ImGui::GetIO();
  io.DisplaySize = ImVec2(static_cast<float>(width),
                          static_cast<float>(height));
  io.DeltaTime = 1.0f / 60.0f;
  io.IniFilename = nullptr;
  unsigned char* pixels = nullptr;
  io.Fonts->GetTexDataAsRGBA32(&pixels, &run.atlas_w,
                               &run.atlas_h);
  check(pixels != nullptr && run.atlas_w > 0,
        "font atlas built");
  run.atlas.assign(pixels,
                   pixels + static_cast<std::size_t>(run.atlas_w) *
                                static_cast<std::size_t>(run.atlas_h) *
                                4);
  io.Fonts->SetTexID(static_cast<ImTextureID>(1));
  th::Theme theme;
  check(th::current_theme(settings.theme, &theme).empty(),
        "panel theme resolved");
  check(wf::editor::theme109::apply_theme_scaled(
            theme, settings.dpi_scale(), &ImGui::GetStyle())
            .empty(),
        "panel theme applied");
  return run;
}

void test_injected_clicks() {
  PanelRun run =
      make_panel_run(s110::default_settings110(), 1280, 800);
  panel_frame(run, -100.0f, -100.0f, false);
  check(run.probe.theme_light_x1 > run.probe.theme_light_x0,
        "light radio rect probed");
  const float light_x =
      (run.probe.theme_light_x0 + run.probe.theme_light_x1) *
      0.5f;
  const float light_y =
      (run.probe.theme_light_y0 + run.probe.theme_light_y1) *
      0.5f;
  panel_frame(run, light_x, light_y, true);
  panel_frame(run, light_x, light_y, false);
  check(run.settings.theme.current == th::ThemeId::Light,
        "injected click switches theme");
  check(run.settings.revision == 1,
        "injected click counted once");
  const float zh_x =
      (run.probe.language_zh_x0 + run.probe.language_zh_x1) *
      0.5f;
  const float zh_y =
      (run.probe.language_zh_y0 + run.probe.language_zh_y1) *
      0.5f;
  check(zh_x > 0.0f && zh_y > 0.0f, "zh radio rect probed");
  panel_frame(run, zh_x, zh_y, true);
  panel_frame(run, zh_x, zh_y, false);
  check(run.settings.language.current == i18n::Language::ZhCn,
        "injected click switches language");
  check(run.settings.revision == 2,
        "second click counted once");
  ImGui::DestroyContext();
}

// CPU rasterizer for the evidence PNG: draw-list
// triangles, vertex colors, font atlas sampling,
// clip rects, alpha blending over the theme
// background token.
std::vector<std::uint8_t> rasterize(PanelRun& run, int width,
                                    int height) {
  th::Theme theme;
  check(th::current_theme(run.settings.theme, &theme).empty(),
        "raster theme resolved");
  const th::Color bg =
      theme.color_or(th::Token::Background, th::gray(0));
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
                static_cast<int>(u * static_cast<float>(run.atlas_w)),
                0, run.atlas_w - 1);
            const int ty = std::clamp(
                static_cast<int>(v * static_cast<float>(run.atlas_h)),
                0, run.atlas_h - 1);
            const std::size_t texel =
                (static_cast<std::size_t>(ty) *
                     static_cast<std::size_t>(run.atlas_w) +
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
                (static_cast<float>(run.atlas[texel + 3]) /
                 255.0f);
            if (alpha <= 0.0f) continue;
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            for (int ch = 0; ch < 3; ++ch) {
              const float tex = static_cast<float>(
                  run.atlas[texel + static_cast<std::size_t>(ch)]);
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

std::size_t count_colors(const std::vector<std::uint8_t>& img) {
  std::vector<std::uint32_t> colors;
  colors.reserve(img.size() / 4);
  for (std::size_t i = 0; i + 3 < img.size(); i += 4) {
    std::uint32_t packed = img[i];
    packed |= static_cast<std::uint32_t>(img[i + 1]) << 8;
    packed |= static_cast<std::uint32_t>(img[i + 2]) << 16;
    colors.push_back(packed);
  }
  std::sort(colors.begin(), colors.end());
  colors.erase(std::unique(colors.begin(), colors.end()),
               colors.end());
  return colors.size();
}

std::vector<std::uint8_t> render_panel_image(
    const EditorSettings110& settings, int width, int height) {
  PanelRun run = make_panel_run(settings, width, height);
  panel_frame(run, -100.0f, -100.0f, false);
  std::vector<std::uint8_t> image =
      rasterize(run, width, height);
  ImGui::DestroyContext();
  return image;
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
  check(png.size() > 10000, "evidence png size sane");
  std::printf("EVIDENCE png=%s bytes=%zu canvas=%dx%d\n",
              path.c_str(), png.size(), width, height);
}

void test_evidence_png(const std::string& dir) {
  const int width = 1280;
  const int height = 800;
  const EditorSettings110 settings = s110::default_settings110();
  const std::vector<std::uint8_t> image =
      render_panel_image(settings, width, height);
  th::Theme theme;
  check(th::current_theme(settings.theme, &theme).empty(),
        "evidence theme resolved");
  const th::Color bg =
      theme.color_or(th::Token::Background, th::gray(0));
  const std::size_t non_clear = count_non_clear(image, bg);
  const std::size_t colors = count_colors(image);
  check(non_clear > 200000, "panel raster non-empty");
  check(colors > 40, "panel raster color diversity");
  std::printf(
      "EVIDENCE raster non_clear=%zu colors=%zu canvas=%dx%d\n",
      non_clear, colors, width, height);

  // Raster determinism: same settings, byte-equal.
  const std::vector<std::uint8_t> again =
      render_panel_image(settings, width, height);
  check(again == image, "panel raster deterministic");

  write_evidence_png(dir, "settings110_panel_frame.png", image,
                     width, height);

  // Light + zh + DPI 1.25 variant differs visibly.
  const EditorSettings110 modified = modified_settings();
  const std::vector<std::uint8_t> light =
      render_panel_image(modified, width, height);
  check(light != image, "light panel raster differs");
  th::Theme light_theme;
  check(th::current_theme(modified.theme, &light_theme).empty(),
        "light evidence theme resolved");
  const th::Color light_bg =
      light_theme.color_or(th::Token::Background, th::gray(0));
  check(count_non_clear(light, light_bg) > 200000,
        "light panel raster non-empty");
  write_evidence_png(dir, "settings110_panel_frame_light.png",
                     light, width, height);
}

}  // namespace

int main(int argc, char** argv) {
  const std::string evidence_dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance110-20261227";
  test_defaults_and_setters();
  test_shortcuts();
  test_visibility_and_patch();
  test_validate_mutations();
  test_serialization();
  test_persistence();
  test_headless_frames();
  test_injected_clicks();
  test_evidence_png(evidence_dir);
  std::printf("editor110 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
