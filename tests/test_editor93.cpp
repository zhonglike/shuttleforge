// Ninety-third cut B group: editor ini real-window
// wiring + shortcut dispatch completion tests.
// Covers editor_dispatch93.h:
//   - ini startup decision: disabled / seed-default /
//     load-existing / refused-by-name, versioned
//     layout+ImGui ini sibling paths, illegal
//     directory and config-version refusals;
//   - write ini -> re-read layout consistency through
//     a real temp file, version tamper refused by
//     name with the file preserved (no silent
//     overwrite/upgrade), save preparation refused
//     for disabled/refused startups;
//   - shortcut coverage table matches the 29-chord
//     master table exactly (25 real + 3 panel + 1
//     native ImGui executed, 0 no-backend refused --
//     ninety-fourth cut B group gave the eight
//     formerly refused actions real backends in
//     editor_actions94.h);
//   - simulated key events dispatch every one of the
//     29 chords in its context through a recording
//     fake host; reserved chords (Alt+F4, Super+L,
//     Ctrl+Alt+Delete, Ctrl+Shift+Escape), a
//     conflicting table, unknown keys, unbound chords
//     and the text-edit gate all refuse/route by
//     name; context resolution (Ctrl+A/Ctrl+F
//     viewport/content vs text) and window-name ->
//     context mapping;
//   - new KeyCodes (I/L/N/O/P/F2/F4/F7/Super) name
//     mapping and Cocoa keycode map entries.
//
// Honest caliber: EditorApp's real-window path
// (io.IniFilename, status bar, panel actions) is
// syntax-checked only here; real-window GUI, real
// clicks and real key presses are NOT_VERIFIED
// (development VM has no DISPLAY). Win32/Cocoa key
// mapping compilation is NOT_VERIFIED on this VM.
// A3 unauthorized, AiPolicy not widened. Own main,
// single TU.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall
//   -Wextra -Wpedantic -Werror
//   tests/test_editor93.cpp -o /tmp/test_editor93
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "weftforge/editor/editor_cocoa_window89.h"
#include "weftforge/editor/editor_dispatch93.h"

namespace {

using namespace wf::editor;
namespace d93 = dispatch93;
namespace s73 = shortcuts73;
namespace cocoa = cocoa89;

int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool starts_with(const std::string& text, const char* prefix) {
  return text.rfind(prefix, 0) == 0;
}
bool contains(const std::string& text, const char* needle) {
  return text.find(needle) != std::string::npos;
}

struct FakeHost : d93::ShortcutHost93 {
  std::map<std::string, int> calls;
  d93::DispatchResult93 execute_shortcut_action(
      const std::string& action_id) override {
    ++calls[action_id];
    d93::DispatchResult93 result;
    result.outcome = d93::DispatchOutcome::Executed;
    result.action_id = action_id;
    result.message = "fake executed " + action_id;
    return result;
  }
  int total_calls() const {
    int total = 0;
    for (const auto& [id, count] : calls) total += count;
    return total;
  }
};

d93::KeyEvent93 event_for_chord(const std::string& chord) {
  d93::KeyEvent93 event;
  std::size_t pos = 0;
  while (true) {
    const std::size_t plus = chord.find('+', pos);
    const std::string part = chord.substr(
        pos, plus == std::string::npos ? std::string::npos
                                       : plus - pos);
    if (part == "Ctrl") event.ctrl = true;
    else if (part == "Alt") event.alt = true;
    else if (part == "Shift") event.shift = true;
    else if (part == "Super") event.super = true;
    else event.main_key = part;
    if (plus == std::string::npos) break;
    pos = plus + 1;
  }
  return event;
}

void test_caliber_and_paths() {
  check(!d93::kRealWindowVerified, "real window NOT_VERIFIED");
  check(!d93::kRealKeyPressVerified, "real key press NOT_VERIFIED");
  check(d93::kIniVersion == layout53::kLayoutIniVersion,
        "ini version matches layout53");
  check(d93::layout_ini_filename(1) ==
            "shuttleforge_editor_layout.v1.ini",
        "versioned layout filename");
  check(d93::imgui_ini_filename(1) ==
            "shuttleforge_editor_imgui.v1.ini",
        "versioned imgui filename");
  check(d93::layout_ini_filename(1) != d93::imgui_ini_filename(1),
        "layout and imgui ini are separate files");

  d93::IniConfig93 cfg;
  cfg.enabled = true;
  d93::IniPaths93 paths = d93::ini_paths93(cfg);
  check(paths.ok(), "cwd paths ok");
  check(paths.layout_path == "shuttleforge_editor_layout.v1.ini",
        "cwd layout path");
  check(paths.imgui_path == "shuttleforge_editor_imgui.v1.ini",
        "cwd imgui path");

  cfg.directory = "work/dir/";
  paths = d93::ini_paths93(cfg);
  check(paths.ok() &&
            paths.layout_path ==
                "work/dir/shuttleforge_editor_layout.v1.ini",
        "relative dir path normalised");
  cfg.directory = "/abs/work";
  paths = d93::ini_paths93(cfg);
  check(paths.ok() &&
            paths.imgui_path ==
                "/abs/work/shuttleforge_editor_imgui.v1.ini",
        "absolute dir path ok");

  // Native Windows separators fold to canonical form.
  cfg.directory = "a\\b";
  paths = d93::ini_paths93(cfg);
  check(paths.ok() &&
            paths.layout_path ==
                "a/b/shuttleforge_editor_layout.v1.ini",
        "native separator dir folded canonical");

  // Illegal paths refuse by name (dotdot through a
  // backslash included: folding precedes validation).
  for (const char* bad : {"../escape", "a/../b", "..",
                          "..\\escape", "layout.ini"}) {
    cfg.directory = bad;
    paths = d93::ini_paths93(cfg);
    check(!paths.ok() &&
              starts_with(paths.error, "LayoutIniDirectoryInvalid"),
          "illegal directory refused by name");
  }
  cfg.directory = std::string("bad") + '\x01' + "dir";
  check(starts_with(d93::ini_paths93(cfg).error,
                    "LayoutIniDirectoryInvalid"),
        "control char directory refused");
  cfg.directory = "";
  cfg.version = 99;
  check(starts_with(d93::ini_paths93(cfg).error,
                    "LayoutIniVersionMismatch"),
        "config version mismatch refused by name");
}

std::string read_file(const std::filesystem::path& path) {
  std::ifstream in(path, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(in),
                     std::istreambuf_iterator<char>());
}
bool write_file(const std::filesystem::path& path,
                const std::string& text) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  out << text;
  return static_cast<bool>(out);
}

void test_ini_startup_and_roundtrip() {
  const std::filesystem::path dir =
      std::filesystem::temp_directory_path() / "wf_editor93_test";
  std::error_code ec;
  std::filesystem::remove_all(dir, ec);
  std::filesystem::create_directories(dir, ec);
  check(!ec, "temp dir created");

  d93::IniConfig93 cfg;
  cfg.directory = dir.string();

  // Disabled: host did not enable; no paths, no layout.
  d93::IniStartup93 startup = d93::decide_ini_startup(cfg, std::nullopt);
  check(startup.decision == d93::IniStartupDecision::Disabled,
        "disabled decision");
  check(startup.imgui_ini_path.empty(),
        "disabled keeps IniFilename nullptr");
  check(!startup.layout.has_value(), "disabled applies no layout");
  check(contains(startup.status, "LayoutIniDisabled"),
        "disabled status named");
  check(!d93::prepare_ini_save(startup, d93::seeded_layout93()).ok(),
        "disabled save refused");

  // Enabled, no file yet: seed default.
  cfg.enabled = true;
  startup = d93::decide_ini_startup(cfg, std::nullopt);
  check(startup.decision == d93::IniStartupDecision::SeedDefault,
        "seed decision");
  check(startup.persistence_active(), "seed persistence active");
  check(contains(startup.imgui_ini_path, ".v1.ini"),
        "seed imgui ini versioned");
  check(startup.layout.has_value(), "seed layout present");
  if (startup.layout.has_value()) {
    const shell::LayoutParams& p = startup.layout->params;
    check(p.left_ratio > 0.23f && p.left_ratio < 0.24f,
          "seed left ratio matches pixel seed at 1280");
    check(p.bottom_split > 0.71f && p.bottom_split < 0.73f,
          "seed bottom split");
  }

  // Write ini -> re-read: layout consistency.
  shell::DockLayout current = d93::seeded_layout93();
  current.set_visible(shell::PanelId::History, true);
  current.set_visible(shell::PanelId::AiclPanel, false);
  current.params.left_ratio = 0.30f;
  const d93::IniSave93 save = d93::prepare_ini_save(startup, current);
  check(save.ok(), "seed save prepared");
  check(save.path == startup.layout_path, "save path is layout ini");
  check(contains(save.text, "version=1"), "ini carries version");
  check(write_file(save.path, save.text), "ini written to temp file");
  const std::string on_disk = read_file(save.path);
  check(on_disk == save.text, "ini bytes on disk match");

  const d93::IniStartup93 loaded =
      d93::decide_ini_startup(cfg, on_disk);
  check(loaded.decision == d93::IniStartupDecision::LoadExisting,
        "load decision");
  check(loaded.layout.has_value(), "loaded layout present");
  if (loaded.layout.has_value()) {
    check(layout53::serialize_layout_ini(*loaded.layout) == save.text,
          "write ini -> re-read layout identical");
    const shell::PanelDesc* history =
        loaded.layout->find(shell::PanelId::History);
    const shell::PanelDesc* aicl =
        loaded.layout->find(shell::PanelId::AiclPanel);
    check(history != nullptr && history->visible,
          "loaded history visible");
    check(aicl != nullptr && !aicl->visible, "loaded aicl hidden");
    check(loaded.layout->params.left_ratio > 0.299f &&
              loaded.layout->params.left_ratio < 0.301f,
          "loaded left ratio preserved");
  }
  check(loaded.imgui_ini_path == startup.imgui_ini_path,
        "loaded imgui ini path stable");

  // Version tamper: named refusal, no imgui path, no
  // save, file preserved byte-identical.
  std::string tampered = on_disk;
  const std::size_t vpos = tampered.find("version=1");
  check(vpos != std::string::npos, "version line found");
  // Guarded: an unguarded replace(npos) threw and
  // masked every earlier failure as a process
  // exception on Windows (Windows-host probe6).
  if (vpos != std::string::npos)
    tampered.replace(vpos, 9, "version=2");
  check(write_file(save.path, tampered), "tampered ini written");
  const d93::IniStartup93 refused =
      d93::decide_ini_startup(cfg, read_file(save.path));
  check(refused.decision == d93::IniStartupDecision::RefusedNamed,
        "version tamper refused");
  check(starts_with(refused.status, "LayoutIniVersionMismatch"),
        "version tamper named refusal");
  check(contains(refused.status, "file_preserved"),
        "version tamper preserves file");
  check(refused.imgui_ini_path.empty(),
        "refused keeps IniFilename nullptr");
  check(!refused.layout.has_value(),
        "refused applies no partial layout");
  const d93::IniSave93 refused_save =
      d93::prepare_ini_save(refused, current);
  check(!refused_save.ok() &&
            starts_with(refused_save.error, "LayoutIniSaveRefused"),
        "refused startup save refused by name");
  check(read_file(save.path) == tampered,
        "tampered file byte-identical after refusal");

  // Corrupt and missing-version files refuse by name.
  const d93::IniStartup93 corrupt =
      d93::decide_ini_startup(cfg, std::string("[Layout]\nversion=1\nbogus\n"));
  check(corrupt.decision == d93::IniStartupDecision::RefusedNamed &&
            contains(corrupt.status, "LayoutIniCorruptLine"),
        "corrupt ini refused by name");
  const d93::IniStartup93 no_version =
      d93::decide_ini_startup(cfg, std::string("[Layout]\nmenu_h=24\n"));
  check(no_version.decision == d93::IniStartupDecision::RefusedNamed &&
            contains(no_version.status, "LayoutIniMissingVersion"),
        "missing version refused by name");

  // Illegal directory at startup refuses by name.
  d93::IniConfig93 bad_cfg;
  bad_cfg.enabled = true;
  bad_cfg.directory = "../escape";
  const d93::IniStartup93 bad_dir =
      d93::decide_ini_startup(bad_cfg, std::nullopt);
  check(bad_dir.decision == d93::IniStartupDecision::RefusedNamed &&
            starts_with(bad_dir.status, "LayoutIniDirectoryInvalid"),
        "illegal directory startup refused by name");
  check(bad_dir.imgui_ini_path.empty(),
        "illegal directory keeps IniFilename nullptr");

  std::filesystem::remove_all(dir, ec);
}

void test_coverage_and_dispatch_all_29() {
  const s73::ShortcutTable table = s73::default_table();
  check(table.shortcuts.size() == 29, "master table has 29 chords");
  const d93::CoverageReport93 report = d93::validate_coverage93(table);
  check(report.ok(), "coverage matches master table");
  check(report.total == 29, "coverage total 29");
  check(report.real_action == 25, "25 real actions");
  check(report.panel_action == 3, "3 panel actions");
  check(report.native_imgui == 1, "1 native imgui action");
  check(report.no_backend_refused == 0, "0 no-backend refusals");
  check(report.executed() == 29, "29 executed of 29");

  // Simulated key event per chord, in its own context.
  FakeHost host;
  int executed = 0;
  int refused = 0;
  for (const s73::ShortcutEntry& entry : table.shortcuts) {
    const int before = host.total_calls();
    const d93::DispatchResult93 result = d93::dispatch_shortcut93(
        table, event_for_chord(entry.chord), entry.context, &host);
    check(result.action_id == entry.action_id,
          "dispatch resolves action");
    check(result.chord == entry.chord, "dispatch chord canonical");
    const d93::CoverageEntry93* coverage =
        d93::coverage_for(entry.action_id);
    check(coverage != nullptr, "coverage entry exists");
    if (coverage == nullptr) continue;
    if (coverage->backend == d93::DispatchBackend::NoBackendRefused) {
      ++refused;
      check(result.outcome == d93::DispatchOutcome::RefusedNamed,
            "no-backend chord refused by name");
      check(starts_with(result.message, "ShortcutNoBackendRefused"),
            "no-backend refusal named in status");
      check(host.total_calls() == before,
            "no-backend chord never reaches host");
    } else if (coverage->backend == d93::DispatchBackend::NativeImGui) {
      ++executed;
      check(result.executed(), "native chord executed");
      check(host.total_calls() == before,
            "native chord does not call host");
    } else {
      ++executed;
      check(result.executed(), "real/panel chord executed");
      check(host.total_calls() == before + 1,
            "real/panel chord reaches host once");
      check(host.calls[entry.action_id] == 1,
            "host received exact action");
    }
  }
  check(executed == 29, "29 chords executed in simulation");
  check(refused == 0, "0 chords refused in simulation");
  check(host.total_calls() == 28, "28 host executions simulated");
}

void test_reserved_conflict_and_gates() {
  const s73::ShortcutTable table = s73::default_table();
  FakeHost host;

  // Reserved OS chords refuse by name, host untouched.
  for (const char* chord :
       {"Alt+F4", "Super+L", "Ctrl+Alt+Delete",
        "Ctrl+Shift+Escape"}) {
    const d93::DispatchResult93 result = d93::dispatch_shortcut93(
        table, event_for_chord(chord), s73::ShortcutContext::Global,
        &host);
    check(result.outcome == d93::DispatchOutcome::ReservedRefused,
          "reserved chord refused");
    check(starts_with(result.message, "ShortcutReservedChordRefused"),
          "reserved refusal named");
  }
  check(host.total_calls() == 0, "reserved chords never reach host");

  // Conflicting table refuses by name before dispatch.
  s73::ShortcutTable conflict = table;
  s73::ShortcutEntry clash;
  clash.action_id = "clash_action";
  clash.label = "Clash";
  clash.chord = "Ctrl+S";
  clash.context = s73::ShortcutContext::Global;
  clash.panel_id = "shell";
  conflict.shortcuts.push_back(clash);
  const d93::DispatchResult93 conflicted = d93::dispatch_shortcut93(
      conflict, event_for_chord("Ctrl+S"),
      s73::ShortcutContext::Global, &host);
  check(conflicted.outcome == d93::DispatchOutcome::ConflictRefused,
        "conflicting table refused");
  check(contains(conflicted.message, "ShortcutConflictRefused"),
        "conflict refusal named");
  check(host.total_calls() == 0, "conflict never reaches host");
  check(!d93::validate_coverage93(conflict).ok(),
        "coverage validation rejects conflict table");

  // Registration path still refuses conflicts
  // transactionally (seventy-third cut rule).
  s73::ShortcutTable registered = table;
  check(!s73::register_shortcut(&registered, clash).empty(),
        "register conflicting chord refused");
  check(registered.shortcuts.size() == 29,
        "conflict registration transactional");

  // Unknown main key refuses by name.
  d93::KeyEvent93 unknown;
  unknown.main_key = "F13";
  const d93::DispatchResult93 unknown_result =
      d93::dispatch_shortcut93(table, unknown,
                               s73::ShortcutContext::Global, &host);
  check(unknown_result.outcome == d93::DispatchOutcome::RefusedNamed &&
            contains(unknown_result.message,
                     "ShortcutChordUnknownKeyRefused"),
        "unknown key refused by name");

  // Unbound chords are silent NotBound.
  const d93::DispatchResult93 unbound = d93::dispatch_shortcut93(
      table, event_for_chord("Ctrl+Q"), s73::ShortcutContext::Global,
      &host);
  check(unbound.outcome == d93::DispatchOutcome::NotBound &&
            unbound.message.empty(),
        "unbound chord silent");
  const d93::DispatchResult93 w_global = d93::dispatch_shortcut93(
      table, event_for_chord("W"), s73::ShortcutContext::Global,
      &host);
  check(w_global.outcome == d93::DispatchOutcome::NotBound,
        "viewport chord does not bind globally");
  const d93::DispatchResult93 w_viewport = d93::dispatch_shortcut93(
      table, event_for_chord("W"), s73::ShortcutContext::Viewport,
      &host);
  check(w_viewport.executed() &&
            w_viewport.action_id == "gizmo_move",
        "viewport chord binds in viewport");

  // Same chord, different contexts.
  const d93::DispatchResult93 ctrl_a_viewport =
      d93::dispatch_shortcut93(table, event_for_chord("Ctrl+A"),
                               s73::ShortcutContext::Viewport, &host);
  check(ctrl_a_viewport.action_id == "select_all_actors",
        "Ctrl+A viewport selects actors");
  const d93::DispatchResult93 ctrl_a_text = d93::dispatch_shortcut93(
      table, event_for_chord("Ctrl+A"), s73::ShortcutContext::TextEdit,
      &host);
  check(ctrl_a_text.action_id == "select_all_text" &&
            ctrl_a_text.executed(),
        "Ctrl+A text selects text natively");
  const d93::DispatchResult93 ctrl_f_content =
      d93::dispatch_shortcut93(
          table, event_for_chord("Ctrl+F"),
          s73::ShortcutContext::ContentBrowser, &host);
  check(ctrl_f_content.action_id == "search_content",
        "Ctrl+F content searches content");
  const d93::DispatchResult93 ctrl_f_text = d93::dispatch_shortcut93(
      table, event_for_chord("Ctrl+F"), s73::ShortcutContext::TextEdit,
      &host);
  // Ninety-fourth cut B: find_in_text has a real
  // backend (actions94), so it executes via the host.
  check(ctrl_f_text.action_id == "find_in_text" &&
            ctrl_f_text.executed(),
        "Ctrl+F text executes find backend");

  // Text-edit gate: global undo belongs to the field,
  // Ctrl+S save still dispatches, Delete does not
  // delete actors while typing.
  const d93::DispatchResult93 undo_text = d93::dispatch_shortcut93(
      table, event_for_chord("Ctrl+Z"), s73::ShortcutContext::TextEdit,
      &host);
  check(undo_text.outcome == d93::DispatchOutcome::RefusedNamed &&
            starts_with(undo_text.message, "ShortcutTextEditOwnsKey"),
        "text field owns Ctrl+Z");
  const d93::DispatchResult93 save_text = d93::dispatch_shortcut93(
      table, event_for_chord("Ctrl+S"), s73::ShortcutContext::TextEdit,
      &host);
  check(save_text.executed() && save_text.action_id == "save_scene",
        "Ctrl+S still saves while typing");
  const d93::DispatchResult93 delete_text = d93::dispatch_shortcut93(
      table, event_for_chord("Delete"),
      s73::ShortcutContext::TextEdit, &host);
  check(delete_text.outcome == d93::DispatchOutcome::NotBound,
        "Delete in text field does not delete actors");

  // Ctrl+Shift+S is save-as (actions94 backend since
  // the ninety-fourth cut), never plain save.
  const d93::DispatchResult93 save_as = d93::dispatch_shortcut93(
      table, event_for_chord("Ctrl+Shift+S"),
      s73::ShortcutContext::Global, &host);
  check(save_as.action_id == "save_scene_as" &&
            save_as.executed(),
        "Ctrl+Shift+S is save-as backend, not save");

  // Null host refuses by name for real actions.
  const d93::DispatchResult93 null_host = d93::dispatch_shortcut93(
      table, event_for_chord("Ctrl+Z"), s73::ShortcutContext::Global,
      nullptr);
  check(null_host.outcome == d93::DispatchOutcome::RefusedNamed &&
            starts_with(null_host.message, "ShortcutHostNullRefused"),
        "null host refused by name");
}

void test_keycodes_and_contexts() {
  check(std::string(d93::main_key_name(wf::KeyCode::I)) == "I",
        "KeyCode I named");
  check(std::string(d93::main_key_name(wf::KeyCode::L)) == "L",
        "KeyCode L named");
  check(std::string(d93::main_key_name(wf::KeyCode::N)) == "N",
        "KeyCode N named");
  check(std::string(d93::main_key_name(wf::KeyCode::O)) == "O",
        "KeyCode O named");
  check(std::string(d93::main_key_name(wf::KeyCode::P)) == "P",
        "KeyCode P named");
  check(std::string(d93::main_key_name(wf::KeyCode::F2)) == "F2",
        "KeyCode F2 named");
  check(std::string(d93::main_key_name(wf::KeyCode::F4)) == "F4",
        "KeyCode F4 named");
  check(std::string(d93::main_key_name(wf::KeyCode::F7)) == "F7",
        "KeyCode F7 named");
  check(std::string(d93::main_key_name(wf::KeyCode::Super)).empty(),
        "Super is a modifier, not a main key");
  check(std::string(d93::main_key_name(wf::KeyCode::Control)).empty(),
        "Control is a modifier, not a main key");
  check(static_cast<int>(wf::KeyCode::Super) < 64,
        "new KeyCodes fit InputState table");

  // Every master chord's main key is pollable.
  for (const s73::ShortcutEntry& entry :
       s73::default_table().shortcuts) {
    const std::string main_key = event_for_chord(entry.chord).main_key;
    bool pollable = false;
    for (wf::KeyCode key : d93::kDispatchMainKeys)
      if (main_key == d93::main_key_name(key)) pollable = true;
    check(pollable, "every chord main key pollable");
  }
  for (wf::KeyCode key : d93::kDispatchMainKeys)
    check(d93::main_key_name(key)[0] != '\0',
          "dispatch main keys all named");

  // Cocoa keycode map carries the new keys.
  check(cocoa::map_cocoa_keycode(34) == wf::KeyCode::I, "cocoa I");
  check(cocoa::map_cocoa_keycode(37) == wf::KeyCode::L, "cocoa L");
  check(cocoa::map_cocoa_keycode(45) == wf::KeyCode::N, "cocoa N");
  check(cocoa::map_cocoa_keycode(31) == wf::KeyCode::O, "cocoa O");
  check(cocoa::map_cocoa_keycode(35) == wf::KeyCode::P, "cocoa P");
  check(cocoa::map_cocoa_keycode(120) == wf::KeyCode::F2, "cocoa F2");
  check(cocoa::map_cocoa_keycode(118) == wf::KeyCode::F4, "cocoa F4");
  check(cocoa::map_cocoa_keycode(98) == wf::KeyCode::F7, "cocoa F7");

  // Window name -> context mapping.
  using C = s73::ShortcutContext;
  check(d93::context_for_window_name("Hierarchy") == C::Outliner,
        "hierarchy is outliner context");
  check(d93::context_for_window_name("Inspector") == C::Details,
        "inspector is details context");
  check(d93::context_for_window_name("Asset Browser") ==
            C::ContentBrowser,
        "asset browser is content context");
  check(d93::context_for_window_name("Viewport") == C::Viewport,
        "viewport context");
  check(d93::context_for_window_name(
            "Blueprint node graph###node_graph") == C::NodeGraph,
        "node graph context");
  check(d93::context_for_window_name(
            "Sequencer timeline###sequencer") == C::Sequencer,
        "sequencer context");
  check(d93::context_for_window_name("AICL") == C::Global,
        "unknown window is global context");
  check(d93::context_for_window_name("") == C::Global,
        "empty window is global context");

  const std::string described = d93::describe_dispatch93();
  check(contains(described, "shortcuts=29"), "describe count");
  check(contains(described, "executed=29"), "describe executed");
  check(contains(described, "no_backend_refused=0"),
        "describe refused");
  check(contains(described, "real_window=NOT_VERIFIED"),
        "describe caliber");
}

}  // namespace

int main() {
  test_caliber_and_paths();
  test_ini_startup_and_roundtrip();
  test_coverage_and_dispatch_all_29();
  test_reserved_conflict_and_gates();
  test_keycodes_and_contexts();
  std::printf(
      "editor93 checks=%d failures=%d "
      "real_window_gui=NOT_VERIFIED real_key_press=NOT_VERIFIED "
      "real_gpu=NOT_VERIFIED\n",
      g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
