#pragma once

// Shuttleforge editor ninety-third cut B group
// (2026-12-26): real-window wiring for the two data
// layers that were previously report-only --
//
// 1. ini layout persistence (editor_layout_persist53.h,
//    fifty-third cut). EditorApp's real-window path
//    now sets io.IniFilename, but NOT to the layout53
//    file: Dear ImGui's own ini format ([Window][...]
//    sections) is incompatible with the versioned
//    layout53 text, and pointing both writers at one
//    file would let ImGui silently overwrite the
//    version header this gate exists to check. So
//    persistence uses two versioned sibling files:
//      shuttleforge_editor_layout.v1.ini  (layout53,
//        version-checked by parse_layout_ini on
//        startup, written by EditorApp on shutdown)
//      shuttleforge_editor_imgui.v1.ini   (ImGui's
//        own window/dock settings; io.IniFilename)
//    Startup decision (decide_ini_startup, pure):
//    disabled / seed-default (no file yet) /
//    load-existing (parse ok) / refused-by-name
//    (bad directory, bad version, corrupt file).
//    On refusal io.IniFilename stays nullptr and
//    neither file is written -- no silent overwrite,
//    no silent upgrade; the editor runs on the
//    seeded layout and the status bar names why.
//    Persistence is opt-in by the host
//    (EditorApp::set_layout_ini_config): the real
//    window host (apps/editor --x11/--win32/--cocoa)
//    enables it with its work dir; headless/scripted
//    runs and tests stay deterministic with
//    IniFilename=nullptr, exactly as before.
//
// 2. Shortcut dispatch (editor_shortcuts73.h,
//    seventy-third cut, 29-chord master table).
//    dispatch_shortcut93 resolves a real key event
//    (modifiers + main key) in a context through
//    the master table and routes it: executed by
//    the host (EditorApp action / panel toggle),
//    executed natively by ImGui (text select-all),
//    or refused by name where no real backend
//    exists. (Ninety-fourth cut B group: the eight
//    actions this cut refused -- save-as, play, stop,
//    import, add-node, keyframe, find, reset-details
//    -- gained real backends in editor_actions94.h
//    and are RealAction below; the NoBackendRefused
//    route remains for any future uncovered action.)
//    Reserved OS chords
//    (Alt+F4, Super+L, Ctrl+Alt+Delete,
//    Ctrl+Shift+Escape) and conflicting tables are
//    refused by name before any host call. The
//    coverage table below is checked against the
//    master table by validate_coverage93 so a chord
//    can never silently lose its dispatch.
//
// Caliber: header-only decision/routing layer, no
// ImGui/GPU/file IO (the caller owns files).
// Real-window GUI, real clicks and real key presses
// are NOT_VERIFIED (development VM has no DISPLAY).
// A3 stays unauthorized; no AiPolicy is widened.

#include <optional>
#include <string>
#include <vector>

#include "weftforge/editor/editor_layout_persist53.h"
#include "weftforge/editor/editor_shortcuts73.h"
#include "weftforge/platform/window.h"

namespace wf::editor::dispatch93 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealKeyPressVerified = false;

// ---------------------------------------------------------------------------
// ini layout persistence wiring
// ---------------------------------------------------------------------------

inline constexpr int kIniVersion = layout53::kLayoutIniVersion;

inline std::string layout_ini_filename(int version) {
  return "shuttleforge_editor_layout.v" +
         std::to_string(version) + ".ini";
}
inline std::string imgui_ini_filename(int version) {
  return "shuttleforge_editor_imgui.v" +
         std::to_string(version) + ".ini";
}

struct IniConfig93 {
  // Opt-in by the host; see header comment.
  bool enabled = false;
  // "" = current directory. Relative and absolute
  // directories are both allowed (the host owns the
  // choice); ".." components and control characters
  // are refused by name.
  std::string directory;
  int version = kIniVersion;
};

// Fold native Windows separators to the canonical
// forward-slash form. Host work dirs and
// temp_directory_path().string() are backslash form
// on Windows; every ini-path boundary folds first
// (Windows-host reverify7: theme109/settings110/
// layers135 refused the Windows temp dir outright,
// editor109/110/124/135 red). Folding precedes
// validation, so "..\\escape" still refuses as
// dotdot; validate_ini_directory itself stays
// strict for canonical-form callers.
inline std::string fold_ini_directory(
    const std::string& directory) {
  std::string folded = directory;
  for (char& c : folded)
    if (c == '\\') c = '/';
  return folded;
}

// "" when the directory may be used, else a named
// refusal. A trailing slash is accepted and
// normalised away by ini_paths93.
inline std::string validate_ini_directory(
    const std::string& directory) {
  for (char c : directory) {
    if (static_cast<unsigned char>(c) < 0x20)
      return "LayoutIniDirectoryInvalid:reason=control_char";
  }
  std::size_t pos = 0;
  while (pos <= directory.size()) {
    const std::size_t slash = directory.find('/', pos);
    const std::string part = directory.substr(
        pos, slash == std::string::npos ? std::string::npos
                                        : slash - pos);
    if (part == "..")
      return "LayoutIniDirectoryInvalid:reason=dotdot"
             ":directory=" +
             directory;
    if (slash == std::string::npos) break;
    pos = slash + 1;
  }
  if (directory.find('\\') != std::string::npos)
    return "LayoutIniDirectoryInvalid:reason=backslash"
           ":directory=" +
           directory;
  const std::string suffix = ".ini";
  if (directory.size() > suffix.size() &&
      directory.compare(directory.size() - suffix.size(),
                        suffix.size(), suffix) == 0)
    return "LayoutIniDirectoryInvalid:reason=looks_like_file"
           ":directory=" +
           directory;
  return "";
}

struct IniPaths93 {
  std::string error;  // "" when usable
  std::string layout_path;
  std::string imgui_path;
  bool ok() const { return error.empty(); }
};

inline IniPaths93 ini_paths93(const IniConfig93& cfg) {
  IniPaths93 out;
  if (cfg.version != kIniVersion) {
    out.error = "LayoutIniVersionMismatch:config_version=" +
                std::to_string(cfg.version) + ":expected=" +
                std::to_string(kIniVersion);
    return out;
  }
  // Fold native Windows separators to canonical
  // forward-slash form before validation (host work
  // dirs / temp_directory_path().string() are
  // backslash form on Windows; refusing them broke
  // ini persistence there, Windows-host probe6 editor93
  // exception). Folding first means "..\\escape"
  // still refuses as dotdot in validate_ini_directory,
  // which stays strict for canonical-form callers.
  const std::string folded_directory =
      fold_ini_directory(cfg.directory);
  out.error = validate_ini_directory(folded_directory);
  if (!out.error.empty()) return out;
  // Reuse the fifty-third cut's filename policy on
  // the versioned plain names.
  for (const std::string& name :
       {layout_ini_filename(cfg.version),
        imgui_ini_filename(cfg.version)}) {
    layout53::LayoutPersistConfig policy;
    policy.enabled = true;
    policy.filename = name;
    policy.version = cfg.version;
    out.error = layout53::validate_persist_config(policy);
    if (!out.error.empty()) return out;
  }
  std::string dir = folded_directory;
  while (!dir.empty() && dir.back() == '/') dir.pop_back();
  const std::string prefix = dir.empty() ? "" : dir + "/";
  out.layout_path = prefix + layout_ini_filename(cfg.version);
  out.imgui_path = prefix + imgui_ini_filename(cfg.version);
  return out;
}

// Seeded first-run layout: shuttleforge_current_layout
// with params set to the exact ratios EditorApp's
// pixel seed produces at the 1280x720 reference size
// (left 300px, right 340px of the remaining 980px,
// bottom 220px of the 672px dock height), so the
// file written on first shutdown re-applies to the
// same geometry instead of shifting once.
inline shell::DockLayout seeded_layout93() {
  shell::DockLayout layout = shell::shuttleforge_current_layout();
  layout.params.left_ratio = 300.0f / 1280.0f;
  layout.params.right_ratio = 340.0f / 980.0f;
  layout.params.bottom_ratio = 220.0f / 672.0f;
  layout.params.bottom_split = 0.72f;
  return layout;
}

enum class IniStartupDecision {
  Disabled,       // host did not enable persistence
  SeedDefault,    // enabled, no layout file yet
  LoadExisting,   // enabled, layout file parsed ok
  RefusedNamed,   // enabled, refused by name; files preserved
};

inline const char* ini_decision_name(IniStartupDecision d) {
  switch (d) {
    case IniStartupDecision::Disabled: return "disabled";
    case IniStartupDecision::SeedDefault: return "seed_default";
    case IniStartupDecision::LoadExisting: return "load_existing";
    case IniStartupDecision::RefusedNamed: return "refused_named";
  }
  return "unknown";
}

struct IniStartup93 {
  IniStartupDecision decision = IniStartupDecision::Disabled;
  // Named refusal / status line; "" only for a clean
  // load. Always set for Disabled/Seed/Refused so the
  // status bar can say which path was taken.
  std::string status;
  std::string layout_path;
  // What EditorApp hands ImGui as io.IniFilename.
  // Empty means nullptr: disabled, or refused (so
  // ImGui cannot overwrite its ini either).
  std::string imgui_ini_path;
  // Layout to apply (seed or loaded). Empty when
  // disabled/refused: caller keeps its own seed.
  std::optional<shell::DockLayout> layout;
  bool persistence_active() const {
    return decision == IniStartupDecision::SeedDefault ||
           decision == IniStartupDecision::LoadExisting;
  }
};

// Pure startup decision. `existing_layout_text` is
// the layout file's contents, or nullopt when the
// file does not exist. A read error is the caller's
// to turn into a refusal before calling this (never
// seed over an unreadable file).
inline IniStartup93 decide_ini_startup(
    const IniConfig93& cfg,
    const std::optional<std::string>& existing_layout_text) {
  IniStartup93 out;
  if (!cfg.enabled) {
    out.decision = IniStartupDecision::Disabled;
    out.status =
        "LayoutIniDisabled:host_not_enabled"
        ":ini_filename=nullptr";
    return out;
  }
  const IniPaths93 paths = ini_paths93(cfg);
  if (!paths.ok()) {
    out.decision = IniStartupDecision::RefusedNamed;
    out.status = paths.error +
                 ":ini_persistence_disabled:file_preserved";
    return out;
  }
  out.layout_path = paths.layout_path;
  if (!existing_layout_text.has_value()) {
    out.decision = IniStartupDecision::SeedDefault;
    out.status = "LayoutIniSeedDefault:path=" + paths.layout_path;
    out.imgui_ini_path = paths.imgui_path;
    out.layout = seeded_layout93();
    return out;
  }
  std::string error;
  std::optional<shell::DockLayout> parsed =
      layout53::parse_layout_ini(*existing_layout_text, &error);
  if (!parsed.has_value()) {
    // Version mismatch / corrupt / unknown panel:
    // refuse by name, keep both files untouched, do
    // not silently upgrade or overwrite.
    out.decision = IniStartupDecision::RefusedNamed;
    out.status = error +
                 ":ini_persistence_disabled:file_preserved";
    return out;
  }
  out.decision = IniStartupDecision::LoadExisting;
  out.status = "LayoutIniLoaded:path=" + paths.layout_path;
  out.imgui_ini_path = paths.imgui_path;
  out.layout = parsed;
  return out;
}

struct IniSave93 {
  std::string error;  // "" when the text may be written
  std::string path;
  std::string text;
  bool ok() const { return error.empty(); }
};

// Prepare the shutdown write. Refused/disabled
// startups never produce a write (the preserved
// file stays byte-identical). The serialized text
// is re-parsed and re-serialized before it may be
// written, so what lands on disk is exactly what
// the next startup will accept.
inline IniSave93 prepare_ini_save(
    const IniStartup93& startup,
    const shell::DockLayout& current_layout) {
  IniSave93 out;
  if (!startup.persistence_active()) {
    out.error = "LayoutIniSaveRefused:decision=" +
                std::string(ini_decision_name(startup.decision)) +
                ":no_silent_overwrite";
    return out;
  }
  out.path = startup.layout_path;
  out.text = layout53::serialize_layout_ini(current_layout);
  std::string error;
  const std::optional<shell::DockLayout> round_trip =
      layout53::parse_layout_ini(out.text, &error);
  if (!round_trip.has_value() ||
      layout53::serialize_layout_ini(*round_trip) != out.text) {
    out.error = "LayoutIniSaveRefused:round_trip_failed:" + error;
    out.text.clear();
    return out;
  }
  return out;
}

// ---------------------------------------------------------------------------
// Shortcut dispatch wiring
// ---------------------------------------------------------------------------

using ShortcutContext = shortcuts73::ShortcutContext;

enum class DispatchBackend {
  RealAction,        // host executes an editor action
  PanelAction,       // host opens/toggles a real panel
  NativeImGui,       // ImGui text field owns the chord
  NoBackendRefused,  // refused by name, status bar shows it
};

inline const char* backend_name(DispatchBackend b) {
  switch (b) {
    case DispatchBackend::RealAction: return "real_action";
    case DispatchBackend::PanelAction: return "panel_action";
    case DispatchBackend::NativeImGui: return "native_imgui";
    case DispatchBackend::NoBackendRefused:
      return "no_backend_refused";
  }
  return "unknown";
}

struct CoverageEntry93 {
  const char* action_id;
  DispatchBackend backend;
  const char* note;
};

// One entry per master-table action (29 historical
// + the 115th cut Ctrl+P alias + the 128th cut
// Ctrl+H / Ctrl+Shift+H pair + the 130th cut
// Ctrl+digit / Ctrl+Shift+digit camera-bookmark
// family = 50 rows). Notes
// name the executing backend (ninety-fourth cut B
// group: all execute -- real + panel + 1 native
// ImGui; no-backend refusals are state-dependent and
// named by the backends themselves).
inline constexpr CoverageEntry93 kCoverage93[] = {
    {"save_scene", DispatchBackend::RealAction,
     "EditorApp::save_project"},
    {"save_scene_as", DispatchBackend::RealAction,
     "actions94 save-as dialog data layer + atomic write; "
     "native dialog NOT_VERIFIED"},
    {"open_scene", DispatchBackend::RealAction,
     "menu action: reopen current project; no file dialog"},
    {"new_scene", DispatchBackend::RealAction,
     "menu action: new project when none is open"},
    {"undo", DispatchBackend::RealAction, "command stack undo"},
    {"redo", DispatchBackend::RealAction, "command stack redo"},
    {"redo_alt", DispatchBackend::RealAction,
     "command stack redo"},
    {"play_in_editor", DispatchBackend::RealAction,
     "actions94 PlayMode state machine + sequencer "
     "transport; PIE runtime NOT_VERIFIED"},
    {"stop_play", DispatchBackend::RealAction,
     "actions94 PlayMode stop + sequencer transport; "
     "PIE runtime NOT_VERIFIED"},
    {"command_palette", DispatchBackend::PanelAction,
     "toggles command palette overlay (115th cut)"},
    // One-hundred-fifteenth cut B group: Ctrl+P
    // alias registered in the app shortcut table
    // (editor_cmdpalette115.h) on top of the
    // historical 29-chord default table, the same
    // pattern as the 66th settings panel over the
    // historical 65. The alias entry is optional
    // in validate_coverage93: a table without it
    // (historical default, pre-115 persisted
    // settings) still validates; a table with it
    // must dispatch it here.
    {"command_palette_alias", DispatchBackend::PanelAction,
     "Ctrl+P alias toggles command palette overlay"},
    // One-hundred-twenty-eighth cut B group:
    // Ctrl+H / Ctrl+Shift+H registered in the app
    // shortcut table (editor_findreplace128.h) on
    // top of the historical 29 + Ctrl+P alias.
    // Both rows are optional in
    // validate_coverage93, like the alias row: a
    // table without them (historical default,
    // pre-128 persisted settings, a chord held by
    // a user rebind) still validates; a table with
    // them must dispatch them here.
    {"find_replace_global", DispatchBackend::PanelAction,
     "Ctrl+H toggles global find/replace overlay (128th cut)"},
    {"find_replace_global_alias",
     DispatchBackend::PanelAction,
     "Ctrl+Shift+H toggles global find/replace overlay"},
    // One-hundred-thirtieth cut B group:
    // Ctrl+1..9 / Ctrl+Shift+1..9 camera-bookmark
    // jump/save registered in the app shortcut
    // table (editor_camerabookmark130.h) on top of
    // the historical 29 + Ctrl+P alias + H pair.
    // All 18 rows are optional in
    // validate_coverage93, like the alias/H rows:
    // a table without them (historical default,
    // pre-130 persisted settings, a chord held by
    // a user rebind) still validates; a table with
    // them must dispatch them here.
    {"camera_bookmark_jump_1", DispatchBackend::RealAction,
     "Ctrl+1 jumps viewport camera to bookmark slot 1"},
    {"camera_bookmark_save_1", DispatchBackend::RealAction,
     "Ctrl+Shift+1 saves viewport camera bookmark slot 1"},
    {"camera_bookmark_jump_2", DispatchBackend::RealAction,
     "Ctrl+2 jumps viewport camera to bookmark slot 2"},
    {"camera_bookmark_save_2", DispatchBackend::RealAction,
     "Ctrl+Shift+2 saves viewport camera bookmark slot 2"},
    {"camera_bookmark_jump_3", DispatchBackend::RealAction,
     "Ctrl+3 jumps viewport camera to bookmark slot 3"},
    {"camera_bookmark_save_3", DispatchBackend::RealAction,
     "Ctrl+Shift+3 saves viewport camera bookmark slot 3"},
    {"camera_bookmark_jump_4", DispatchBackend::RealAction,
     "Ctrl+4 jumps viewport camera to bookmark slot 4"},
    {"camera_bookmark_save_4", DispatchBackend::RealAction,
     "Ctrl+Shift+4 saves viewport camera bookmark slot 4"},
    {"camera_bookmark_jump_5", DispatchBackend::RealAction,
     "Ctrl+5 jumps viewport camera to bookmark slot 5"},
    {"camera_bookmark_save_5", DispatchBackend::RealAction,
     "Ctrl+Shift+5 saves viewport camera bookmark slot 5"},
    {"camera_bookmark_jump_6", DispatchBackend::RealAction,
     "Ctrl+6 jumps viewport camera to bookmark slot 6"},
    {"camera_bookmark_save_6", DispatchBackend::RealAction,
     "Ctrl+Shift+6 saves viewport camera bookmark slot 6"},
    {"camera_bookmark_jump_7", DispatchBackend::RealAction,
     "Ctrl+7 jumps viewport camera to bookmark slot 7"},
    {"camera_bookmark_save_7", DispatchBackend::RealAction,
     "Ctrl+Shift+7 saves viewport camera bookmark slot 7"},
    {"camera_bookmark_jump_8", DispatchBackend::RealAction,
     "Ctrl+8 jumps viewport camera to bookmark slot 8"},
    {"camera_bookmark_save_8", DispatchBackend::RealAction,
     "Ctrl+Shift+8 saves viewport camera bookmark slot 8"},
    {"camera_bookmark_jump_9", DispatchBackend::RealAction,
     "Ctrl+9 jumps viewport camera to bookmark slot 9"},
    {"camera_bookmark_save_9", DispatchBackend::RealAction,
     "Ctrl+Shift+9 saves viewport camera bookmark slot 9"},
    {"toggle_console", DispatchBackend::PanelAction,
     "toggles console_log panel visibility"},
    {"gizmo_move", DispatchBackend::RealAction,
     "gizmo mode translate"},
    {"gizmo_rotate", DispatchBackend::RealAction,
     "gizmo mode rotate"},
    {"gizmo_scale", DispatchBackend::RealAction,
     "gizmo mode scale"},
    {"focus_selection", DispatchBackend::RealAction,
     "camera target to primary selection"},
    {"delete_actor", DispatchBackend::RealAction,
     "delete_selected via command stack"},
    {"duplicate_actor", DispatchBackend::RealAction,
     "copy object via create/transform/components commands"},
    {"select_all_actors", DispatchBackend::RealAction,
     "selection = all document objects"},
    {"rename_actor", DispatchBackend::RealAction,
     "enters hierarchy rename field"},
    {"delete_outliner", DispatchBackend::RealAction,
     "delete_selected via command stack"},
    {"search_content", DispatchBackend::PanelAction,
     "shows asset browser, focuses search field"},
    {"import_content", DispatchBackend::RealAction,
     "actions94 import55 queue session, failure isolation"},
    {"add_node", DispatchBackend::RealAction,
     "actions94 blueprint56 palette add, title validation"},
    {"compile_graph", DispatchBackend::RealAction,
     "graph validate + execution order; no codegen backend"},
    {"sequencer_play", DispatchBackend::RealAction,
     "sequencer panel play/pause toggle"},
    {"sequencer_keyframe", DispatchBackend::RealAction,
     "actions94 keyframe at playhead, curve-sampled value"},
    {"select_all_text", DispatchBackend::NativeImGui,
     "ImGui InputText owns Ctrl+A while editing"},
    {"find_in_text", DispatchBackend::RealAction,
     "actions94 Outliner/Content find session + locate"},
    {"reset_details", DispatchBackend::RealAction,
     "actions94 focused-field reset via command stack"},
};

inline const CoverageEntry93* coverage_for(
    const std::string& action_id) {
  for (const CoverageEntry93& entry : kCoverage93)
    if (action_id == entry.action_id) return &entry;
  return nullptr;
}

struct CoverageReport93 {
  std::string error;
  std::size_t total = 0;
  // 115th cut: the Ctrl+P alias row is present in
  // the validated table (app table 30) or absent
  // (historical default 29, still valid).
  bool alias_present = false;
  // 128th cut: how many of the two find/replace
  // rows are present (0 historical/pre-128, 1 a
  // chord held by a rebind, 2 app table 32).
  std::size_t findreplace_present = 0;
  // 130th cut: how many of the 18 camera-bookmark
  // rows are present (0 historical/pre-130, fewer
  // than 18 when chords are held by rebinds, 18
  // app table 50).
  std::size_t camera_bookmark_present = 0;
  std::size_t real_action = 0;
  std::size_t panel_action = 0;
  std::size_t native_imgui = 0;
  std::size_t no_backend_refused = 0;
  bool ok() const { return error.empty(); }
  std::size_t executed() const {
    return real_action + panel_action + native_imgui;
  }
};

// The coverage table must match the master table
// exactly: every action covered once, no extras.
// Named exceptions (115th/128th/130th cuts): the
// command_palette_alias, find_replace_global
// / find_replace_global_alias and
// camera_bookmark_jump_N / camera_bookmark_save_N
// coverage rows may be absent from the table
// (historical 29-chord default / pre-115 /
// pre-128 / pre-130 persisted settings / a chord
// held by a user rebind); every other extra or
// missing row still refuses.
inline CoverageReport93 validate_coverage93(
    const shortcuts73::ShortcutTable& table) {
  CoverageReport93 report;
  report.error = shortcuts73::validate_table(table);
  if (!report.error.empty()) return report;
  report.total = table.shortcuts.size();
  for (const shortcuts73::ShortcutEntry& entry :
       table.shortcuts) {
    const CoverageEntry93* coverage = coverage_for(entry.action_id);
    if (coverage == nullptr) {
      report.error = "ShortcutCoverageMissing:action=" +
                     entry.action_id + ":chord=" + entry.chord;
      return report;
    }
    switch (coverage->backend) {
      case DispatchBackend::RealAction: ++report.real_action; break;
      case DispatchBackend::PanelAction: ++report.panel_action; break;
      case DispatchBackend::NativeImGui: ++report.native_imgui; break;
      case DispatchBackend::NoBackendRefused:
        ++report.no_backend_refused;
        break;
    }
  }
  std::size_t coverage_count = 0;
  std::size_t optional_absent = 0;
  for (const CoverageEntry93& entry : kCoverage93) {
    ++coverage_count;
    bool in_table = false;
    for (const shortcuts73::ShortcutEntry& e : table.shortcuts)
      if (e.action_id == entry.action_id) in_table = true;
    const std::string action = entry.action_id;
    if (action == "command_palette_alias") {
      report.alias_present = in_table;
      if (!in_table) ++optional_absent;
      continue;  // named optional row
    }
    if (action == "find_replace_global" ||
        action == "find_replace_global_alias") {
      if (in_table) ++report.findreplace_present;
      else ++optional_absent;
      continue;  // named optional rows (128th cut)
    }
    if (action.rfind("camera_bookmark_jump_", 0) == 0 ||
        action.rfind("camera_bookmark_save_", 0) == 0) {
      if (in_table) ++report.camera_bookmark_present;
      else ++optional_absent;
      continue;  // named optional rows (130th cut)
    }
    if (!in_table) {
      report.error = "ShortcutCoverageExtra:action=" +
                     std::string(entry.action_id);
      return report;
    }
  }
  const std::size_t expected =
      coverage_count - optional_absent;
  if (expected != report.total) {
    report.error = "ShortcutCoverageCountMismatch:coverage=" +
                   std::to_string(coverage_count) + ":table=" +
                   std::to_string(report.total);
    return report;
  }
  return report;
}

enum class DispatchOutcome {
  Executed,        // host / native ImGui ran the action
  RefusedNamed,    // bound chord, refused by name
  ReservedRefused, // reserved OS chord, refused by name
  ConflictRefused, // table itself invalid/conflicting
  NotBound,        // no binding in this context
};

inline const char* outcome_name(DispatchOutcome o) {
  switch (o) {
    case DispatchOutcome::Executed: return "executed";
    case DispatchOutcome::RefusedNamed: return "refused_named";
    case DispatchOutcome::ReservedRefused:
      return "reserved_refused";
    case DispatchOutcome::ConflictRefused:
      return "conflict_refused";
    case DispatchOutcome::NotBound: return "not_bound";
  }
  return "unknown";
}

struct KeyEvent93 {
  bool ctrl = false;
  bool alt = false;
  bool shift = false;
  bool super = false;
  // Canonical main-key name ("S", "F2", "Delete", ...).
  std::string main_key;
  std::string chord() const {
    std::string out;
    if (ctrl) out += "Ctrl+";
    if (alt) out += "Alt+";
    if (shift) out += "Shift+";
    if (super) out += "Super+";
    out += main_key;
    return out;
  }
};

struct DispatchResult93 {
  DispatchOutcome outcome = DispatchOutcome::NotBound;
  std::string action_id;  // "" when not bound
  std::string chord;      // canonical chord, when known
  ShortcutContext context = ShortcutContext::Global;
  DispatchBackend backend = DispatchBackend::NoBackendRefused;
  // Status-bar line. Empty for NotBound so unbound
  // typing does not spam the status bar.
  std::string message;
  bool executed() const {
    return outcome == DispatchOutcome::Executed;
  }
};

// Host execution seam. EditorApp implements this;
// headless tests use a recording fake. Returning
// RefusedNamed is how state-dependent refusals
// (no project, empty selection, ...) surface.
struct ShortcutHost93 {
  virtual ~ShortcutHost93() = default;
  virtual DispatchResult93 execute_shortcut_action(
      const std::string& action_id) = 0;
};

// Resolve and route one key event. Reserved chords
// and invalid/conflicting tables are refused by
// name before the host is touched. In a text field
// only text-edit bindings (and Ctrl+S save, the
// pre-existing behaviour) dispatch; other global
// chords belong to the field (ImGui undo etc.).
inline DispatchResult93 dispatch_shortcut93(
    const shortcuts73::ShortcutTable& table,
    const KeyEvent93& event, ShortcutContext context,
    ShortcutHost93* host) {
  DispatchResult93 result;
  result.context = context;
  const std::string raw_chord = event.chord();
  const shortcuts73::ChordResult normalized =
      shortcuts73::normalize_chord(raw_chord);
  if (!normalized.ok()) {
    result.chord = raw_chord;
    result.outcome =
        normalized.error.rfind("ShortcutReservedChordRefused",
                               0) == 0
            ? DispatchOutcome::ReservedRefused
            : DispatchOutcome::RefusedNamed;
    result.message = normalized.error;
    return result;
  }
  result.chord = normalized.chord;
  const std::string table_error =
      shortcuts73::validate_table(table);
  if (!table_error.empty()) {
    result.outcome = DispatchOutcome::ConflictRefused;
    result.message = table_error;
    return result;
  }
  const shortcuts73::LookupResult lookup =
      shortcuts73::lookup_shortcut(table, normalized.chord,
                                   context);
  if (!lookup.ok()) {
    result.outcome = DispatchOutcome::ConflictRefused;
    result.message = lookup.error;
    return result;
  }
  if (!lookup.found) {
    result.outcome = DispatchOutcome::NotBound;
    return result;
  }
  result.action_id = lookup.entry.action_id;
  const CoverageEntry93* coverage =
      coverage_for(lookup.entry.action_id);
  if (coverage == nullptr) {
    result.outcome = DispatchOutcome::RefusedNamed;
    result.message = "ShortcutCoverageMissing:action=" +
                     lookup.entry.action_id;
    return result;
  }
  result.backend = coverage->backend;
  if (context == ShortcutContext::TextEdit &&
      lookup.entry.context == ShortcutContext::Global &&
      lookup.entry.action_id != "save_scene") {
    result.outcome = DispatchOutcome::RefusedNamed;
    result.message =
        "ShortcutTextEditOwnsKey:chord=" + normalized.chord +
        ":action=" + lookup.entry.action_id;
    return result;
  }
  if (coverage->backend == DispatchBackend::NoBackendRefused) {
    result.outcome = DispatchOutcome::RefusedNamed;
    result.message = "ShortcutNoBackendRefused:action=" +
                     lookup.entry.action_id + ":chord=" +
                     normalized.chord + ":" + coverage->note;
    return result;
  }
  if (coverage->backend == DispatchBackend::NativeImGui) {
    result.outcome = DispatchOutcome::Executed;
    result.message = "ShortcutExecutedNative:action=" +
                     lookup.entry.action_id + ":" + coverage->note;
    return result;
  }
  if (host == nullptr) {
    result.outcome = DispatchOutcome::RefusedNamed;
    result.message = "ShortcutHostNullRefused:action=" +
                     lookup.entry.action_id;
    return result;
  }
  DispatchResult93 hosted =
      host->execute_shortcut_action(lookup.entry.action_id);
  hosted.action_id = lookup.entry.action_id;
  hosted.chord = normalized.chord;
  hosted.context = context;
  hosted.backend = coverage->backend;
  if (hosted.message.empty())
    hosted.message =
        std::string(hosted.executed()
                        ? "ShortcutExecuted:action="
                        : "ShortcutRefused:action=") +
        lookup.entry.action_id + ":chord=" + normalized.chord;
  return hosted;
}

// Main-key name for a platform KeyCode, "" for
// modifiers/unknown (never a chord main key here).
inline const char* main_key_name(KeyCode key) {
  switch (key) {
    case KeyCode::Escape: return "Escape";
    case KeyCode::Space: return "Space";
    case KeyCode::W: return "W";
    case KeyCode::A: return "A";
    case KeyCode::S: return "S";
    case KeyCode::D: return "D";
    case KeyCode::Q: return "Q";
    case KeyCode::E: return "E";
    case KeyCode::R: return "R";
    case KeyCode::F: return "F";
    case KeyCode::ArrowUp: return "Up";
    case KeyCode::ArrowDown: return "Down";
    case KeyCode::ArrowLeft: return "Left";
    case KeyCode::ArrowRight: return "Right";
    case KeyCode::Digit0: return "0";
    case KeyCode::Digit1: return "1";
    case KeyCode::Digit2: return "2";
    case KeyCode::Digit3: return "3";
    case KeyCode::Digit4: return "4";
    case KeyCode::Digit5: return "5";
    case KeyCode::Digit6: return "6";
    case KeyCode::Digit7: return "7";
    case KeyCode::Digit8: return "8";
    case KeyCode::Digit9: return "9";
    case KeyCode::Z: return "Z";
    case KeyCode::Y: return "Y";
    case KeyCode::X: return "X";
    case KeyCode::C: return "C";
    case KeyCode::V: return "V";
    case KeyCode::Delete: return "Delete";
    case KeyCode::Backspace: return "Backspace";
    case KeyCode::Enter: return "Enter";
    case KeyCode::Tab: return "Tab";
    case KeyCode::I: return "I";
    case KeyCode::L: return "L";
    case KeyCode::N: return "N";
    case KeyCode::O: return "O";
    case KeyCode::P: return "P";
    case KeyCode::H: return "H";
    case KeyCode::F2: return "F2";
    case KeyCode::F4: return "F4";
    case KeyCode::F7: return "F7";
    case KeyCode::Unknown:
    case KeyCode::Control:
    case KeyCode::Shift:
    case KeyCode::Alt:
    case KeyCode::Super: return "";
  }
  return "";
}

// Every main key EditorApp polls for a pressed edge,
// in deterministic order.
inline constexpr KeyCode kDispatchMainKeys[] = {
    KeyCode::Escape, KeyCode::Space,  KeyCode::W,      KeyCode::A,
    KeyCode::S,      KeyCode::D,      KeyCode::Q,      KeyCode::E,
    KeyCode::R,      KeyCode::F,      KeyCode::Z,      KeyCode::Y,
    KeyCode::X,      KeyCode::C,      KeyCode::V,      KeyCode::I,
    KeyCode::L,      KeyCode::N,      KeyCode::O,      KeyCode::P,
    KeyCode::H,      KeyCode::Digit1, KeyCode::Digit2,
    KeyCode::Digit3, KeyCode::Digit4, KeyCode::Digit5,
    KeyCode::Digit6, KeyCode::Digit7, KeyCode::Digit8,
    KeyCode::Digit9,
    KeyCode::Delete, KeyCode::Enter,  KeyCode::Tab,    KeyCode::F2,
    KeyCode::F4,     KeyCode::F7,
};

// Shortcut context for a focused ImGui window name
// ("Hierarchy", "Blueprint node graph###node_graph",
// ...). Unknown windows are Global, so global chords
// still work and context chords simply do not bind.
inline ShortcutContext context_for_window_name(
    const std::string& window_name) {
  std::string name = window_name;
  const std::size_t hash = name.find("###");
  std::string panel_id;
  if (hash != std::string::npos) {
    panel_id = name.substr(hash + 3);
    name = name.substr(0, hash);
  }
  if (name == "Hierarchy" || panel_id == "outliner_drag" ||
      panel_id == "selection_details")
    return ShortcutContext::Outliner;
  if (name == "Inspector" || panel_id == "details_writeback" ||
      panel_id == "details_extract")
    return ShortcutContext::Details;
  if (name == "Asset Browser" || panel_id == "content_import" ||
      panel_id == "content_thumb")
    return ShortcutContext::ContentBrowser;
  if (name == "Viewport" || panel_id == "viewport_panel" ||
      panel_id == "viewport_scene" ||
      panel_id == "viewport_camera" ||
      panel_id == "multi_viewport")
    return ShortcutContext::Viewport;
  if (panel_id == "node_graph" || panel_id == "material_graph" ||
      panel_id == "anim_blueprint")
    return ShortcutContext::NodeGraph;
  if (panel_id == "sequencer") return ShortcutContext::Sequencer;
  return ShortcutContext::Global;
}

inline std::string describe_dispatch93() {
  const CoverageReport93 report =
      validate_coverage93(shortcuts73::default_table());
  return "Dispatch93 shortcuts=" + std::to_string(report.total) +
         " executed=" + std::to_string(report.executed()) +
         " real=" + std::to_string(report.real_action) +
         " panel=" + std::to_string(report.panel_action) +
         " native_imgui=" + std::to_string(report.native_imgui) +
         " no_backend_refused=" +
         std::to_string(report.no_backend_refused) +
         " ini_version=" + std::to_string(kIniVersion) +
         " real_window=NOT_VERIFIED"
         " real_key_press=NOT_VERIFIED";
}

}  // namespace wf::editor::dispatch93
