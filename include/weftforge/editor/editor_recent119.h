#pragma once

// Shuttleforge editor, 119th cut B group
// (2026-12-27): recent-list ini persistence host
// wiring. The 118th cut registered the recent
// files / project browser panel as the 68th
// app-registry panel and mounted it in EditorApp,
// but the list was session state only
// (persisted=false): the strict serializer was
// the format, the disk wiring was the named gap.
// This cut closes that gap following the sibling
// ini pattern of the layout (93rd), theme (109th)
// and settings (110th/111th) inis:
//
//   1. Fifth versioned sibling under the same
//      opt-in host directory (set_layout_ini_
//      config, enabled by the real-window host
//      with its work dir; headless/scripted runs
//      and tests stay deterministic and write no
//      file): shuttleforge_editor_recent.v1.ini,
//      same version gate (dispatch93::kIniVersion).
//      The file body is exactly the 118th cut's
//      strict line serialization (header
//      "shuttleforge-recent118 v1 capacity=<n>",
//      percent-escaped paths), so what lands on
//      disk is byte-for-byte what the 118 parser
//      accepts; no second format is invented.
//   2. Startup is the sibling four-state decision:
//      Disabled (host did not opt in, session list
//      only), SeedDefault (enabled, no file yet,
//      empty list), LoadExisting (enabled, file
//      parsed, list restored at init), RefusedNamed
//      (enabled but the directory / version / file
//      body refused by name). A malformed file --
//      bad header, version mismatch, carriage
//      returns, unknown kind/field, duplicate or
//      unnormalized path, over capacity -- is a
//      named refusal: the editor runs on an empty
//      session list, the refusal is named in the
//      status bar and recent_ini_status(), and the
//      file is preserved byte-identical, never
//      silently overwritten or seeded over. A read
//      error on an existing file is likewise a
//      refusal in EditorApp, never a seed.
//   3. Writes are prepared transactionally
//      (prepare_recent_save119 re-parses and
//      re-serializes its own text before it may
//      land) and only a clean seed/load startup
//      may write; disabled/refused startups never
//      produce a write. EditorApp writes through
//      fs::write_text_file_atomic (temp + rename)
//      right after open/create/save records a
//      project, after a pin toggle, and again at
//      shutdown, so a crash does not lose the
//      just-recorded entry and pin/missing marks
//      still fold back at close.
//   4. A project opened before init() (recorded
//      into the session list before the startup
//      decision ran) is merged over the restored
//      list transactionally at init instead of
//      being silently dropped; a merge refusal
//      keeps the restored list and names itself.
//
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame itself
// needs an RHI device, so the whole-window
// evidence mirrors the editor chrome around the
// real panel body (the 111th/115th/117th/118th
// cut pattern), it is not a captured EditorApp
// frame. Persistence is opt-in: with the host
// config disabled nothing is read or written and
// the panel footer says persisted=false. Missing
// entries are restored as marked, never
// auto-removed. Display paths stay desensitized
// (118th cut masking); fixture paths in
// tests/evidence are neutral placeholders and no
// owner physical location is printed. A3 is not
// authorised (a3_online_authorized=false); no
// claim of surpassing UE is made. Including this
// header needs the vendored ImGui include path;
// only .cpp files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <cstddef>
#include <optional>
#include <string>
#include <utility>

#include "imgui.h"
#include "weftforge/editor/editor_dispatch93.h"
#include "weftforge/editor/editor_recent118.h"

namespace wf::editor::recent119 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRegisteredAsPanel = true;
// Wired, but opt-in: the list reaches disk only
// on a clean seed/load startup under the host
// config; disabled/refused startups write nothing.
inline constexpr bool kRecentPersistenceWired = true;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("Recent119:") + name + ":" + ctx;
}
}  // namespace detail

// ---- Persistence: recent ini sibling --------------
// Fifth versioned sibling under the same opt-in
// directory as the layout / ImGui / theme /
// settings inis, same version gate
// (dispatch93::kIniVersion). The body is the 118
// strict serialization verbatim.
inline constexpr int kRecentIniVersion =
    dispatch93::kIniVersion;

inline std::string recent_ini_filename119(int version) {
  return "shuttleforge_editor_recent.v" +
         std::to_string(version) + ".ini";
}

struct RecentIniPath119 {
  std::string error;  // "" when usable
  std::string path;
  bool ok() const { return error.empty(); }
};

inline RecentIniPath119 recent_ini_path119(
    const std::string& directory,
    int version = kRecentIniVersion) {
  RecentIniPath119 out;
  if (version != kRecentIniVersion) {
    out.error = detail::err(
        "RecentIniVersionMismatch",
        "config_version=" + std::to_string(version) +
            ":expected=" +
            std::to_string(kRecentIniVersion));
    return out;
  }
  const std::string folded_directory =
      dispatch93::fold_ini_directory(directory);
  const std::string dir_error =
      dispatch93::validate_ini_directory(
          folded_directory);
  if (!dir_error.empty()) {
    out.error = detail::err("DirectoryRefused", dir_error);
    return out;
  }
  std::string dir = folded_directory;
  while (!dir.empty() && dir.back() == '/') dir.pop_back();
  const std::string prefix = dir.empty() ? "" : dir + "/";
  out.path = prefix + recent_ini_filename119(version);
  return out;
}

// Serialize the ini body. Refuses by name on an
// invalid list (the 118 validator); *out is left
// untouched on refusal.
inline std::string serialize_recent_ini119(
    const recent118::RecentList118& list, std::string* out) {
  if (out == nullptr)
    return detail::err("NullTarget",
                       "serialize_recent_ini119");
  std::string text;
  const std::string error =
      recent118::serialize_recent118(list, &text);
  if (!error.empty()) return error;
  *out = std::move(text);
  return "";
}

// Strict transactional parse of the ini body: no
// carriage returns, a foreign version header is
// named as a version mismatch (not lumped into a
// generic parse failure), everything else is the
// 118 parser's named refusals. A refused parse
// leaves *out untouched.
inline std::string parse_recent_ini119(
    const std::string& text,
    recent118::RecentList118* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "parse_recent_ini119");
  if (text.find('\r') != std::string::npos) {
    return detail::err("RecentIniInvalid",
                       "reason=carriage_return");
  }
  const std::size_t newline = text.find('\n');
  const std::string header = newline == std::string::npos
                                 ? text
                                 : text.substr(0, newline);
  const std::string version_prefix =
      "shuttleforge-recent118 v";
  if (header.compare(0, version_prefix.size(),
                     version_prefix) == 0 &&
      header.compare(0, version_prefix.size() + 2,
                     version_prefix + "1 ") != 0) {
    return detail::err(
        "RecentIniVersionMismatch",
        "header=" + header +
            ":expected=shuttleforge-recent118 v1");
  }
  recent118::RecentList118 parsed;
  const std::string error =
      recent118::parse_recent118(text, &parsed);
  if (!error.empty()) return error;
  *out = std::move(parsed);
  return "";
}

enum class RecentStartupDecision119 {
  Disabled,      // host did not enable persistence
  SeedDefault,   // enabled, no recent file yet
  LoadExisting,  // enabled, recent file parsed ok
  RefusedNamed,  // enabled, refused; file preserved
};

inline const char* recent_startup_decision_name119(
    RecentStartupDecision119 decision) {
  switch (decision) {
    case RecentStartupDecision119::Disabled:
      return "disabled";
    case RecentStartupDecision119::SeedDefault:
      return "seed_default";
    case RecentStartupDecision119::LoadExisting:
      return "load_existing";
    case RecentStartupDecision119::RefusedNamed:
      return "refused_named";
  }
  return "unknown";
}

struct RecentStartup119 {
  RecentStartupDecision119 decision =
      RecentStartupDecision119::Disabled;
  // Named status line for the status bar / probe.
  std::string status;
  std::string path;
  // List to run with: the restored list on
  // LoadExisting, empty otherwise. On
  // RefusedNamed the empty list is NOT silent --
  // the status names the refusal, the file is
  // preserved, and prepare_recent_save119
  // refuses, so the malformed file is never
  // overwritten.
  recent118::RecentList118 list;
  bool persistence_active() const {
    return decision ==
               RecentStartupDecision119::SeedDefault ||
           decision ==
               RecentStartupDecision119::LoadExisting;
  }
};

// Pure startup decision, mirroring
// theme109::decide_theme_startup /
// settings110::decide_settings_startup110. A read
// error on an existing file is the caller's to
// turn into a refusal (never seed over an
// unreadable file); EditorApp does that before
// calling this.
inline RecentStartup119 decide_recent_startup119(
    bool enabled, const std::string& directory,
    const std::optional<std::string>& existing_text) {
  RecentStartup119 out;
  if (!enabled) {
    out.decision = RecentStartupDecision119::Disabled;
    out.status =
        "RecentIniDisabled:host_not_enabled:recent=0";
    return out;
  }
  const RecentIniPath119 path = recent_ini_path119(directory);
  if (!path.ok()) {
    out.decision = RecentStartupDecision119::RefusedNamed;
    out.status = path.error +
                 ":recent_persistence_disabled"
                 ":file_preserved";
    return out;
  }
  out.path = path.path;
  if (!existing_text.has_value()) {
    out.decision = RecentStartupDecision119::SeedDefault;
    out.status = "RecentIniSeedDefault:path=" + path.path +
                 ":recent=0";
    return out;
  }
  recent118::RecentList118 parsed;
  const std::string error =
      parse_recent_ini119(*existing_text, &parsed);
  if (!error.empty()) {
    out.decision = RecentStartupDecision119::RefusedNamed;
    out.status = error +
                 ":recent_persistence_disabled"
                 ":file_preserved:path=" +
                 path.path;
    return out;
  }
  out.decision = RecentStartupDecision119::LoadExisting;
  out.list = parsed;
  out.status = "RecentIniLoaded:path=" + path.path +
               ":recent=" +
               std::to_string(parsed.entries.size()) +
               " pinned=" +
               std::to_string(
                   recent118::pinned_count118(parsed)) +
               " missing=" +
               std::to_string(
                   recent118::missing_count118(parsed));
  return out;
}

struct RecentSave119 {
  std::string error;  // "" when text may be written
  std::string path;
  std::string text;
  bool ok() const { return error.empty(); }
};

// Prepare a write (after a record / pin toggle,
// and at shutdown). Disabled/refused startups
// never produce a write (the preserved file stays
// byte-identical). The serialized text is
// re-parsed and re-serialized before it may be
// written, so what lands on disk is exactly what
// the next startup will accept.
inline RecentSave119 prepare_recent_save119(
    const RecentStartup119& startup,
    const recent118::RecentList118& list) {
  RecentSave119 out;
  if (!startup.persistence_active()) {
    out.error = detail::err(
        "RecentIniSaveRefused",
        std::string("decision=") +
            recent_startup_decision_name119(
                startup.decision) +
            ":no_silent_overwrite");
    return out;
  }
  std::string text;
  const std::string error =
      serialize_recent_ini119(list, &text);
  if (!error.empty()) {
    out.error = error;
    return out;
  }
  recent118::RecentList118 round_trip;
  const std::string parse_error =
      parse_recent_ini119(text, &round_trip);
  std::string reserialized;
  const std::string reserialize_error =
      parse_error.empty()
          ? serialize_recent_ini119(round_trip,
                                    &reserialized)
          : parse_error;
  if (!parse_error.empty() || !(round_trip == list) ||
      !reserialize_error.empty() ||
      reserialized != text) {
    out.error = detail::err("RecentIniSaveRefused",
                            "round_trip_failed:" +
                                parse_error);
    return out;
  }
  out.path = startup.path;
  out.text = std::move(text);
  return out;
}

// ---- Session merge at startup ---------------------
struct MergeResult119 {
  std::string error;
  std::size_t merged = 0;   // overlay entries folded in
  std::size_t evicted = 0;  // capacity evictions counted
  bool ok() const { return error.empty(); }
};

// Fold entries recorded before the startup
// decision ran (a project opened before init)
// over the restored list. Pins union, a fresh
// session record clears the missing mark for an
// entry the file also holds, and an overlay-only
// entry keeps its missing mark. Transactional:
// any refusal (e.g. every other entry pinned at
// capacity) leaves *base untouched and names
// itself; the restored capacity governs.
inline MergeResult119 merge_recent119(
    recent118::RecentList118* base,
    const recent118::RecentList118& overlay) {
  MergeResult119 out;
  if (base == nullptr) {
    out.error = detail::err("NullTarget", "merge_recent119");
    return out;
  }
  out.error = recent118::validate_recent118(*base);
  if (!out.error.empty()) return out;
  out.error = recent118::validate_recent118(overlay);
  if (!out.error.empty()) return out;
  recent118::RecentList118 next = *base;
  for (const recent118::RecentEntry118& entry :
       overlay.entries) {
    bool existed = false;
    bool was_pinned = false;
    for (const recent118::RecentEntry118& held :
         next.entries) {
      if (held.path == entry.path) {
        existed = true;
        was_pinned = held.pinned;
        break;
      }
    }
    const recent118::RecordResult118 recorded =
        recent118::record_recent118(
            &next, entry.path, entry.kind,
            entry.last_opened_unix);
    if (!recorded.ok()) {
      out.error = recorded.error;
      out.merged = 0;
      out.evicted = 0;
      return out;
    }
    out.evicted += recorded.evicted;
    const bool pinned = was_pinned || entry.pinned;
    if (pinned) {
      out.error =
          recent118::set_pinned118(&next, entry.path, true);
      if (!out.error.empty()) {
        out.merged = 0;
        out.evicted = 0;
        return out;
      }
    }
    if (!existed && entry.missing) {
      for (recent118::RecentEntry118& held : next.entries) {
        if (held.path == entry.path) held.missing = true;
      }
    }
    ++out.merged;
  }
  out.error = recent118::validate_recent118(next);
  if (!out.error.empty()) {
    out.merged = 0;
    out.evicted = 0;
    return out;
  }
  *base = std::move(next);
  return out;
}

// ---- Describe / panel copy ------------------------
// No ini path is printed here: the describe line
// lands in evidence, and the host directory is
// the owner's to keep private. The file name is
// the neutral sibling name.
inline std::string describe119(
    const recent118::RecentList118& list,
    const recent118::ProjectBrowser118& browser,
    const RecentStartup119& startup,
    const registry73::PanelRegistry& registry =
        recent118::app_registry118()) {
  return "Recent119 panels=" +
         std::to_string(registry.panels.size()) +
         " implemented=" +
         std::to_string(registry.panels.size() -
                        recent118::stub_remaining118(
                            registry)) +
         " stubs=" +
         std::to_string(
             recent118::stub_remaining118(registry)) +
         " recent=" + std::to_string(list.entries.size()) +
         " pinned=" +
         std::to_string(recent118::pinned_count118(list)) +
         " missing=" +
         std::to_string(recent118::missing_count118(list)) +
         " browser_files=" + std::to_string(browser.total()) +
         " scenes=" + std::to_string(browser.scene_count) +
         " scripts=" + std::to_string(browser.script_count) +
         " assets=" + std::to_string(browser.asset_count) +
         " marker=" +
         (browser.marker_found ? "found" : "not_found") +
         " registered=true mounted=true persisted=" +
         (startup.persistence_active() ? "true" : "false") +
         " decision=" +
         recent_startup_decision_name119(startup.decision) +
         " ini_file=" +
         recent_ini_filename119(kRecentIniVersion) +
         " real_window=NOT_VERIFIED"
         " real_click=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED"
         " a3_online_authorized=false";
}

inline std::string footer119(
    const RecentStartup119& startup) {
  return "panels=68 registered=true mounted=true "
         "persisted=" +
         std::string(startup.persistence_active() ? "true"
                                                  : "false") +
         " decision=" +
         recent_startup_decision_name119(startup.decision) +
         " real_window=NOT_VERIFIED";
}

// The 118 panel copy with the persistence footer
// of this cut (the 118 footer honestly said
// persisted=false for its session-only layer).
inline recent118::Copy118 copy119(
    i18n106::Language language,
    const RecentStartup119& startup) {
  recent118::Copy118 copy = recent118::copy118(language);
  copy.footer = footer119(startup);
  return copy;
}

// ---- Panel window ---------------------------------
// The window EditorApp submits when the panel is
// visible: the real 118 body over the restored
// list, with the 119 persistence footer.
inline std::string render_recent_window119(
    recent118::RecentList118* list,
    const recent118::ProjectBrowser118& browser,
    const std::string& localized_title,
    i18n106::Language language,
    const RecentStartup119& startup, bool* open,
    recent118::Probe118* probe) {
  if (list == nullptr)
    return detail::err("NullTarget",
                       "render_recent_window119");
  if (ImGui::GetCurrentContext() == nullptr)
    return detail::err("NoImGuiContextRefused",
                       "render_recent_window119");
  const std::string title =
      (localized_title.empty()
           ? std::string(recent118::kRecentPanelTitle)
           : localized_title) +
      "###recent_projects";
  std::string error;
  if (ImGui::Begin(title.c_str(), open,
                   ImGuiWindowFlags_NoCollapse)) {
    error = recent118::render_recent_body118(
        list, browser, copy119(language, startup), probe);
  } else if (probe != nullptr) {
    *probe = recent118::Probe118();
  }
  ImGui::End();
  return error;
}

// ---- Whole-window evidence frame ------------------
// One whole-editor-window frame inside an
// already-begun ImGui frame, mirroring the editor
// chrome for evidence; it is not EditorApp::frame
// (which needs an RHI device). Real window / real
// click / GPU NOT_VERIFIED.
inline std::string render_whole_window119(
    recent118::RecentList118* list,
    const recent118::ProjectBrowser118& browser,
    const settings110::EditorSettings110& settings,
    const settings111::LocalizedCopy111& copy,
    const RecentStartup119& startup,
    recent118::WholeWindowProbe118* probe,
    const registry73::PanelRegistry& registry =
        recent118::app_registry118()) {
  recent118::WholeWindowProbe118 local;
  recent118::WholeWindowProbe118& out =
      probe != nullptr ? *probe : local;
  out = recent118::WholeWindowProbe118();
  if (list == nullptr) {
    out.error = detail::err("NullTarget",
                            "render_whole_window119");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_whole_window119");
    return out.error;
  }
  if (!copy.ok()) {
    out.error = copy.error;
    return out.error;
  }
  const std::string valid =
      settings110::validate_settings110(settings, registry);
  if (!valid.empty()) {
    out.error = valid;
    return out.error;
  }
  const window75::ViewMenu view_menu =
      window75::build_view_menu(registry, settings.visibility);
  if (!view_menu.ok()) {
    out.error = view_menu.error;
    return out.error;
  }
  out.view_menu_items = view_menu.item_count;
  const window75::DockSeed seed =
      window75::build_dock_seed(registry, settings.visibility);
  if (!seed.ok()) {
    out.error = seed.error;
    return out.error;
  }
  out.dock_seed_entries = seed.entries.size();

  const ImVec2 display = ImGui::GetIO().DisplaySize;
  if (ImGui::BeginMainMenuBar()) {
    for (const char* key : recent118::kEvidenceMenuKeys118) {
      const std::string label = copy.label(key);
      const bool open = ImGui::BeginMenu(label.c_str());
      ++out.menu_labels;
      if (open) {
        ImGui::MenuItem("Panels", nullptr, false, false);
        ImGui::EndMenu();
      }
    }
    ImGui::Separator();
    ImGui::Text("Panels (%zu)", out.view_menu_items);
    ImGui::EndMainMenuBar();
  }
  const float menu_height = ImGui::GetFrameHeight();
  const float left_width = 320.0f;
  const float body_height = display.y - menu_height;

  ImGui::SetNextWindowPos(ImVec2(0.0f, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(left_width, body_height),
                           ImGuiCond_Always);
  const ImGuiWindowFlags panel_flags =
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoCollapse;
  if (ImGui::Begin("Panels###panels119", nullptr,
                   panel_flags)) {
    for (const char* id : recent118::kEvidencePanelIds118) {
      const std::string title = copy.panel_title(id);
      const bool is_recent =
          recent118::is_recent_panel118(id);
      ImGui::Text("%s%s", is_recent ? "> " : "  ",
                  title.c_str());
      ++out.panel_titles;
    }
    ImGui::Separator();
    ImGui::Text("panels=%zu stubs=%zu", out.view_menu_items,
                recent118::stub_remaining118(registry));
    ImGui::TextWrapped(
        "%s",
        describe119(*list, browser, startup, registry)
            .c_str());
  }
  ImGui::End();

  ImGui::SetNextWindowPos(ImVec2(left_width, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(display.x - left_width, body_height),
      ImGuiCond_Always);
  bool open = true;
  const std::string error = render_recent_window119(
      list, browser,
      copy.panel_title(recent118::kRecentPanelId),
      settings.language.current, startup, &open,
      &out.recent);
  if (!error.empty()) {
    out.error = error;
    return out.error;
  }
  return "";
}

}  // namespace wf::editor::recent119
