#pragma once

// Shuttleforge editor, 128th cut B group
// (2026-12-27): global find/replace overlay
// mounted in EditorApp. The 127th cut shipped
// the data layer (three-source corpus, search,
// transactional replace plan, one History116
// entry over a host corpus, overlay card) and
// named the mounting step as its gap: no live
// document / script file / asset manifest was
// searched or renamed, the chord was only
// dry-run checked, and the card's text fields
// discarded their edits. This layer is that
// mounting step, shared by EditorApp and the
// headless evidence so the overlay the app
// draws and the frame the test renders are the
// same code:
//
//   1. Chords: Ctrl+H (find_replace_global) and
//      Ctrl+Shift+H (find_replace_global_alias),
//      audited free in the historical
//      shortcuts73 default table (29, untouched)
//      and in the 115th cut app table (30, Ctrl+P
//      alias); the app table EditorApp dispatches
//      is now 32. Registration follows the
//      111th/115th precedent (app table appended
//      on top of the historical table, never
//      rewriting it): register_chords128 /
//      ensure_chords_in_settings128 are
//      transactional per chord -- a chord held
//      by a user rebind refuses by name with the
//      holder, that rebind wins, and the other
//      chord still registers and toggles.
//      dispatch93 coverage carries both rows as
//      named optional rows (like the Ctrl+P
//      alias), so historical 29 / pre-128 30
//      tables still validate. Ctrl+Shift+F, the
//      127th cut's dry-run chord, is audited
//      here too and stays unregistered: Ctrl+F
//      keeps its per-context actions and the H
//      pair is the replace convention. KeyCode::H
//      is appended to the platform key set (X11 /
//      Win32 / Cocoa maps + ImGui key) so the
//      chords can actually be received; existing
//      ordinals are unchanged.
//   2. Real corpus (collect_corpus128): scene
//      entity names from the live EditorDocument
//      (traversal order, locked flag), script
//      contents read from the real project files
//      the asset scan finds under assets/
//      (.aicl/.aijs, the shell Script kind), and
//      asset names from the live AssetManifest
//      (file name of each record's relative
//      path). Corpus ids are index+1 with side
//      maps back to the 128-bit ObjectId /
//      AssetId. Honest source rules, counted in
//      the card's corpus line: a script already
//      registered in the manifest is read-only
//      (asset identity is content-addressed, so
//      rewriting its content would change its id
//      and strand document references; reimport
//      is a named gap, not done silently), a
//      script file without owner-write permission
//      is read-only, an oversize / invalid-UTF-8
//      / unreadable script is skipped by name in
//      the notes instead of refusing the whole
//      search, and a manifest asset whose file is
//      missing on disk is read-only (it cannot be
//      renamed). No project open: entities only,
//      named in the notes.
//   3. Transactional replace over the real
//      sources (replace_all128): the corpus is
//      recollected before planning, the 127 plan
//      validates whole (locked / read-only hit,
//      empty or overlong name, asset-name
//      collision, identical, no matches) plus a
//      host validator (resulting asset name must
//      stay a plain file name, its target path
//      must not already exist on disk), and the
//      whole batch lands as ONE History116 entry
//      on the app's live timeline. Its apply /
//      revert re-check every precondition against
//      the real document / files / manifest
//      before mutating anything (entity still
//      named as expected and unlocked, script
//      file content byte-identical to the
//      snapshot, manifest path as expected,
//      rename target still absent), mutate
//      scripts (atomic write) then assets (file
//      rename + manifest update_path, identity
//      preserved) then entities (document
//      rename), and roll completed steps back in
//      reverse on any mid-batch failure, named.
//      Undo therefore restores names, script
//      bytes and asset paths together; an undo
//      after outside edits refuses by name with
//      the timeline rolled back (116 semantics),
//      never clobbering. A refused plan pushes
//      no history entry and touches nothing.
//      The document / manifest pointers must
//      outlive the history entry (the 116
//      adapter rule; EditorApp members and the
//      per-tab stash swap keep them valid).
//   4. Overlay + focus / input routing: the card
//      is drawn last in EditorApp::frame, above
//      the dock, status bar, toasts and palette.
//      Query / replacement are real ImGui
//      InputText fields bound to mount buffers
//      (edits route through the 127 state
//      machine; a refused edit restores the
//      buffer and names the refusal), keyboard
//      focus is requested on the query field at
//      open, checkboxes and buttons perform
//      through the same transactions, a row click
//      selects and Enter / double-click reports
//      the jump to the host (entity: select in
//      the hierarchy; asset: select in the asset
//      browser; script: browser search seeded
//      with the file name). While open the
//      keyboard belongs to the overlay: Escape /
//      either toggle chord closes, Up/Down wrap,
//      Enter jumps, typed text and Backspace
//      belong to the focused field, and every
//      other chord is consumed and never reaches
//      dispatch93 (Ctrl+S does not save and
//      Ctrl+Z does not undo underneath it).
//      While closed, routing is untouched
//      dispatch93, whose TextEdit rule keeps both
//      toggle chords from firing inside a text
//      field. Closing restores normal dispatch;
//      the stored shortcut context is never
//      written here. The corpus refreshes when
//      the document revision or active tab moves
//      under the open card, and before every
//      replace, so the preview never plans on a
//      stale snapshot.
//   5. Registration verdict: a transient overlay
//      card is chrome, not a panel (the toast120
//      / palette115 precedent) -- NOT registered;
//      the app registry stays at 68 panels, the
//      View menu / dock seed / settings
//      visibility rows stay 68, the i18n app
//      table stays 114 entries and the palette
//      catalog is unchanged. CJK ripple, counted
//      honestly: the card reuses the 127th cut's
//      bilingual copy verbatim (composed only
//      from glyphs already in the merged atlas
//      set) and adds no new zh strings -- the
//      corpus / refusal lines are ASCII named
//      codes in both languages -- so no
//      authored-copy list is added to i18n106,
//      editor_cjk112.h is untouched and the merge
//      count stays 359. Drawn-zh coverage is
//      asserted in test_editor128 exactly as in
//      the ripple cuts.
//
// Honest gaps: real window / real click / real
// key press / GPU upload NOT_VERIFIED (injected
// ImGui IO + CPU rasterisation only);
// EditorApp::frame needs an RHI device, so the
// whole-window evidence mirrors the editor
// chrome around the real overlay card (the
// 115th/127th cut pattern), it is not a captured
// EditorApp frame. Registered-script content
// replace (content-addressed reimport) and a
// script text-editor jump target do not exist
// yet and are named above, not faked. Caller
// -supplied zh names / script text outside the
// authored copy set are not guaranteed atlas
// glyphs. A3 is not authorised
// (a3_online_authorized=false); no claim of
// surpassing UE is made. Including this header
// needs the vendored ImGui include path; only
// .cpp files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "imgui.h"
// BringWindowToDisplayFront: same display-order
// guard as the 127th cut overlay.
#include "imgui_internal.h"
#include "weftforge/core/filesystem.h"
#include "weftforge/editor/asset_library.h"
#include "weftforge/editor/document.h"
#include "weftforge/editor/document_io.h"
#include "weftforge/editor/editor_cmdpalette115.h"
#include "weftforge/editor/editor_findreplace127.h"
#include "weftforge/editor/editor_shell.h"

namespace wf::editor::findreplace128 {

namespace fr = findreplace127;

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kRealKeyPressVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kEditorAppMounted = true;
// Overlay, not a panel: no registry entry, the
// app panel count stays 68 (header note 5).
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr std::size_t kAppPanelCount128 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
// Both H chords registered in the app table
// (historical 29 untouched, app 30 -> 32).
inline constexpr bool kChordsRegisteredInAppTable = true;
inline constexpr bool kHistoricalDefaultTable29 = true;
inline constexpr const char* kChord128 = "Ctrl+H";
inline constexpr const char* kAliasChord128 =
    "Ctrl+Shift+H";
inline constexpr const char* kActionId128 =
    "find_replace_global";
inline constexpr const char* kAliasActionId128 =
    "find_replace_global_alias";
inline constexpr std::size_t kHistoricalChords128 = 29;
inline constexpr std::size_t kAppChords128 = 32;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("FindReplace128:") + name + ":" + ctx;
}
}  // namespace detail

// ---- Chord audit + registration -------------------
struct ChordAudit128 {
  std::string error;
  std::size_t table_size = 0;
  std::string primary_holder;  // Ctrl+H, "" = free
  std::string alias_holder;    // Ctrl+Shift+H
  // Ctrl+Shift+F (127 dry-run chord): audited,
  // stays unregistered (header note 1).
  std::string shift_f_holder;
  bool primary_registered = false;
  bool alias_registered = false;
  bool primary_free = false;
  bool alias_free = false;
  int reserved_refused = 0;
  bool ok() const { return error.empty(); }
};

inline ChordAudit128 audit_chords128(
    const shortcuts73::ShortcutTable& table) {
  ChordAudit128 out;
  out.table_size = table.shortcuts.size();
  const std::string valid =
      shortcuts73::validate_table(table);
  if (!valid.empty()) {
    out.error = detail::err("ShortcutTableRefused", valid);
    return out;
  }
  const auto holder = [&table](const char* chord) {
    const shortcuts73::LookupResult lookup =
        shortcuts73::lookup_shortcut(
            table, chord,
            shortcuts73::ShortcutContext::Global);
    return lookup.found ? lookup.entry.action_id
                        : std::string();
  };
  out.primary_holder = holder(kChord128);
  out.alias_holder = holder(kAliasChord128);
  out.shift_f_holder = holder(fr::kChord127);
  out.primary_free = out.primary_holder.empty();
  out.alias_free = out.alias_holder.empty();
  for (const shortcuts73::ShortcutEntry& entry :
       table.shortcuts) {
    if (entry.action_id == kActionId128)
      out.primary_registered = true;
    if (entry.action_id == kAliasActionId128)
      out.alias_registered = true;
  }
  const char* reserved[] = {"Alt+F4", "Ctrl+Alt+Delete",
                            "Super+L",
                            "Ctrl+Shift+Escape"};
  for (const char* chord : reserved)
    if (!shortcuts73::normalize_chord(chord).ok())
      ++out.reserved_refused;
  if (!shortcuts73::normalize_chord(kChord128).ok() ||
      !shortcuts73::normalize_chord(kAliasChord128).ok())
    out.error = detail::err("ChordReservedRefused",
                            "ctrl_h_or_ctrl_shift_h");
  return out;
}

namespace detail {
// Register one chord transactionally. Already
// registered exactly so: "". Action present on
// a different chord (user rebound it): named
// refusal, untouched. Chord held by another
// action: named refusal with the holder,
// untouched -- the rebind wins.
inline std::string register_one128(
    shortcuts73::ShortcutTable* table,
    const char* action_id, const char* label,
    const char* chord) {
  for (const shortcuts73::ShortcutEntry& entry :
       table->shortcuts) {
    if (entry.action_id != action_id) continue;
    if (entry.chord == chord &&
        entry.context ==
            shortcuts73::ShortcutContext::Global)
      return "";
    return err("ChordEntryMismatchRefused",
               std::string("action=") + action_id +
                   " chord=" + entry.chord +
                   " expected=" + chord);
  }
  const shortcuts73::LookupResult lookup =
      shortcuts73::lookup_shortcut(
          *table, chord,
          shortcuts73::ShortcutContext::Global);
  if (lookup.found)
    return err("ChordHeldRefused",
               std::string("chord=") + chord +
                   " held_by=" + lookup.entry.action_id);
  shortcuts73::ShortcutEntry entry;
  entry.action_id = action_id;
  entry.label = label;
  entry.chord = chord;
  entry.context = shortcuts73::ShortcutContext::Global;
  entry.panel_id = "shell";
  const std::string error =
      shortcuts73::register_shortcut(table, entry);
  if (!error.empty())
    return err("ChordRegisterRefused", error);
  return "";
}
}  // namespace detail

// Register both H chords, each transactionally:
// a held chord refuses by name and the other
// still registers. Returns "" when both stand,
// else the named refusal(s) joined. A table that
// is invalid on entry is refused whole,
// untouched.
inline std::string register_chords128(
    shortcuts73::ShortcutTable* table) {
  if (table == nullptr)
    return detail::err("NullTarget",
                       "register_chords128");
  const ChordAudit128 audit = audit_chords128(*table);
  if (!audit.ok()) return audit.error;
  std::string refusals;
  const auto note = [&refusals](const std::string& one) {
    if (one.empty()) return;
    if (!refusals.empty()) refusals += " | ";
    refusals += one;
  };
  note(detail::register_one128(
      table, kActionId128,
      "Find and replace (global)", kChord128));
  note(detail::register_one128(
      table, kAliasActionId128,
      "Find and replace (global, Ctrl+Shift+H)",
      kAliasChord128));
  return refusals;
}

// The app shortcut table: historical default
// (29) + Ctrl+P alias (30) + both H chords (32).
// Deterministic.
inline shortcuts73::ShortcutTable app_table128() {
  shortcuts73::ShortcutTable table =
      cmdpalette115::app_table115();
  const std::string error = register_chords128(&table);
  if (!error.empty()) {
    // Deterministic construction cannot refuse
    // (both H chords are free in the app table,
    // audited by the tests); keep the 115 table
    // rather than a half-registered one.
    return cmdpalette115::app_table115();
  }
  return table;
}

// Ensure both chords are registered in a
// settings model: candidate first, whole
// settings + dispatch93 coverage + dispatchable
// main keys validated, then commit. A chord
// already present (any chord -- the user may
// have rebound the action) is left untouched; a
// chord held by a rebound action refuses by
// name with the holder, that chord stays
// unregistered, and the other chord still
// commits (the returned refusal names what did
// not register). A validation refusal commits
// nothing.
inline std::string ensure_chords_in_settings128(
    settings110::EditorSettings110* settings,
    const registry73::PanelRegistry& registry =
        recent118::app_registry118()) {
  if (settings == nullptr)
    return detail::err("NullTarget",
                       "ensure_chords_in_settings128");
  const ChordAudit128 audit =
      audit_chords128(settings->shortcuts);
  if (!audit.ok()) return audit.error;
  if (audit.primary_registered && audit.alias_registered)
    return "";
  settings110::EditorSettings110 candidate = *settings;
  const std::string refusals =
      register_chords128(&candidate.shortcuts);
  const std::string valid =
      settings110::validate_settings110(candidate,
                                        registry);
  if (!valid.empty())
    return detail::err("SettingsRefused", valid);
  const dispatch93::CoverageReport93 coverage =
      dispatch93::validate_coverage93(candidate.shortcuts);
  if (!coverage.ok())
    return detail::err("CoverageRefused", coverage.error);
  const std::string dispatchable =
      settings111::validate_dispatchable111(
          candidate.shortcuts);
  if (!dispatchable.empty()) return dispatchable;
  *settings = std::move(candidate);
  return refusals;
}

// ---- Real corpus collection -----------------------
struct CollectNotes128 {
  bool has_project = false;
  std::size_t entities = 0;
  std::size_t scripts = 0;
  std::size_t assets = 0;
  // Scripts not in the corpus, "path:reason"
  // (read_failed / too_large / invalid_utf8).
  std::vector<std::string> skipped_scripts;
  // In the corpus but read-only, by reason.
  std::size_t registered_scripts_readonly = 0;
  std::size_t unwritable_scripts_readonly = 0;
  std::size_t missing_assets_readonly = 0;
  std::string describe() const {
    return "corpus entities=" + std::to_string(entities) +
           " scripts=" + std::to_string(scripts) +
           " assets=" + std::to_string(assets) +
           " project=" + (has_project ? "open" : "none") +
           " skipped_scripts=" +
           std::to_string(skipped_scripts.size()) +
           " registered_scripts_readonly=" +
           std::to_string(registered_scripts_readonly) +
           " unwritable_scripts_readonly=" +
           std::to_string(unwritable_scripts_readonly) +
           " missing_assets_readonly=" +
           std::to_string(missing_assets_readonly);
  }
};

struct CollectResult128 {
  std::string error;
  fr::Corpus127 corpus;
  // Corpus entity/asset index -> real 128-bit id.
  std::vector<ObjectId> entity_ids;
  std::vector<AssetId> asset_ids;
  CollectNotes128 notes;
  bool ok() const { return error.empty(); }
};

// Collect the corpus from the real sources
// (header note 2). A scan failure refuses by
// name with no corpus; per-script problems skip
// by name in the notes.
inline CollectResult128 collect_corpus128(
    const EditorDocument& document,
    const AssetManifest& manifest,
    const std::string& project_root, bool has_project) {
  CollectResult128 out;
  out.notes.has_project = has_project;
  for (const ObjectId id : document.traversal_order()) {
    const SceneObject* object = document.find(id);
    if (object == nullptr) continue;
    fr::Entity127 entity;
    entity.id = out.corpus.entities.size() + 1;
    entity.name = object->name;
    entity.locked = object->locked;
    out.corpus.entities.push_back(std::move(entity));
    out.entity_ids.push_back(id);
  }
  out.notes.entities = out.corpus.entities.size();
  if (!has_project) return out;
  const Result<std::vector<AssetFileInfo>> scanned =
      scan_project_assets(project_root, manifest);
  if (!scanned.ok()) {
    out.error = detail::err(
        "CollectScanRefused",
        scanned.error().message);
    out.corpus = fr::Corpus127();
    out.entity_ids.clear();
    return out;
  }
  for (const AssetFileInfo& info : scanned.value()) {
    if (shell::classify_asset(info.relative_path) !=
        shell::AssetKind2::Script)
      continue;
    const std::string full =
        fs::join_path(project_root, info.relative_path);
    const Result<std::string> text =
        fs::read_text_file(full);
    if (!text.ok()) {
      out.notes.skipped_scripts.push_back(
          info.relative_path + ":read_failed");
      continue;
    }
    if (text.value().size() > fr::kMaxScriptBytes127) {
      out.notes.skipped_scripts.push_back(
          info.relative_path + ":too_large");
      continue;
    }
    std::vector<std::uint32_t> cps;
    if (!i18n106::decode_utf8(text.value(), &cps)
             .empty()) {
      out.notes.skipped_scripts.push_back(
          info.relative_path + ":invalid_utf8");
      continue;
    }
    fr::Script127 script;
    script.path = info.relative_path;
    script.content = text.value();
    // Registered in the manifest: content-addressed
    // identity, read-only here (header note 2).
    if (info.registered) {
      script.read_only = true;
      ++out.notes.registered_scripts_readonly;
    } else {
      std::error_code ec;
      const std::filesystem::perms perms =
          std::filesystem::status(full, ec).permissions();
      if (!ec &&
          (perms & std::filesystem::perms::owner_write) ==
              std::filesystem::perms::none) {
        script.read_only = true;
        ++out.notes.unwritable_scripts_readonly;
      }
    }
    out.corpus.scripts.push_back(std::move(script));
  }
  out.notes.scripts = out.corpus.scripts.size();
  for (const auto& pair : manifest.records()) {
    const AssetRecord& record = pair.second;
    fr::Asset127 asset;
    asset.id = out.corpus.assets.size() + 1;
    asset.name = fs::file_name(record.relative_path);
    asset.path = record.relative_path;
    asset.read_only = !fs::file_exists(
        fs::join_path(project_root, record.relative_path));
    if (asset.read_only)
      ++out.notes.missing_assets_readonly;
    out.corpus.assets.push_back(std::move(asset));
    out.asset_ids.push_back(record.id);
  }
  out.notes.assets = out.corpus.assets.size();
  return out;
}

// ---- Mount state ----------------------------------
struct Mount128 {
  fr::State127 state;
  fr::Corpus127 corpus;
  std::vector<ObjectId> entity_ids;
  std::vector<AssetId> asset_ids;
  CollectNotes128 notes;
  char query_buffer[512] = {};
  char replace_buffer[512] = {};
  std::string synced_query;
  std::string synced_replacement;
  bool focus_query = false;
  std::string status;  // last refusal / outcome line
  std::uint64_t open_count = 0;
  std::uint64_t close_count = 0;
  bool open() const { return state.open; }
};

namespace detail {
inline void sync_buffers128(Mount128* mount) {
  std::snprintf(mount->query_buffer,
                sizeof(mount->query_buffer), "%s",
                mount->state.query.c_str());
  std::snprintf(mount->replace_buffer,
                sizeof(mount->replace_buffer), "%s",
                mount->state.replacement.c_str());
  mount->synced_query = mount->state.query;
  mount->synced_replacement = mount->state.replacement;
}
inline std::string refuse_mount128(
    Mount128* mount, const std::string& error) {
  if (mount != nullptr) {
    mount->state.refusals_total += 1;
    mount->state.last_error = error;
    mount->state.last_status = error;
    mount->status = error;
  }
  return error;
}
}  // namespace detail

// Open over a fresh collection. A collection
// refusal keeps the overlay closed, named. The
// 127 open still opens the card when the corpus
// itself is invalid (the refusal shows in the
// card, preview empty).
inline std::string open_mount128(
    Mount128* mount, CollectResult128 collected) {
  if (mount == nullptr)
    return detail::err("NullTarget", "open_mount128");
  if (!collected.ok()) {
    mount->status = collected.error;
    return collected.error;
  }
  mount->corpus = std::move(collected.corpus);
  mount->entity_ids = std::move(collected.entity_ids);
  mount->asset_ids = std::move(collected.asset_ids);
  mount->notes = std::move(collected.notes);
  const std::string error =
      fr::open127(&mount->state, mount->corpus);
  mount->focus_query = true;
  mount->status = error;
  ++mount->open_count;
  detail::sync_buffers128(mount);
  return error;
}

inline std::string close_mount128(Mount128* mount) {
  if (mount == nullptr)
    return detail::err("NullTarget", "close_mount128");
  if (!mount->state.open) return "";
  const std::string error = fr::close127(&mount->state);
  mount->focus_query = false;
  ++mount->close_count;
  detail::sync_buffers128(mount);
  return error;
}

// Swap in a fresh collection under the standing
// query / replacement / options and re-search;
// the selection clamps into the new hit list.
inline std::string refresh_mount128(
    Mount128* mount, CollectResult128 collected) {
  if (mount == nullptr)
    return detail::err("NullTarget",
                       "refresh_mount128");
  if (!collected.ok()) {
    mount->status = collected.error;
    return collected.error;
  }
  const int selected = mount->state.selected;
  mount->corpus = std::move(collected.corpus);
  mount->entity_ids = std::move(collected.entity_ids);
  mount->asset_ids = std::move(collected.asset_ids);
  mount->notes = std::move(collected.notes);
  std::string error;
  if (mount->state.open) {
    error = fr::set_query127(&mount->state, mount->corpus,
                             mount->state.query);
    if (!mount->state.hits.empty() && selected > 0)
      mount->state.selected = std::min(
          selected,
          static_cast<int>(mount->state.hits.size()) - 1);
  }
  mount->status = error;
  detail::sync_buffers128(mount);
  return error;
}

inline std::string set_query128(Mount128* mount,
                                const std::string& query) {
  if (mount == nullptr)
    return detail::err("NullTarget", "set_query128");
  const std::string error =
      fr::set_query127(&mount->state, mount->corpus, query);
  mount->status = error;
  detail::sync_buffers128(mount);
  return error;
}

inline std::string set_replacement128(
    Mount128* mount, const std::string& replacement) {
  if (mount == nullptr)
    return detail::err("NullTarget",
                       "set_replacement128");
  const std::string error = fr::set_replacement127(
      &mount->state, mount->corpus, replacement);
  mount->status = error;
  detail::sync_buffers128(mount);
  return error;
}

inline std::string set_options128(
    Mount128* mount, const fr::Options127& options) {
  if (mount == nullptr)
    return detail::err("NullTarget", "set_options128");
  const std::string error = fr::set_options127(
      &mount->state, mount->corpus, options);
  mount->status = error;
  detail::sync_buffers128(mount);
  return error;
}

// Host callbacks the mount cannot perform
// itself: jump-to-hit focus and replace-all
// (EditorApp supplies both over the live app;
// the headless test supplies them over a real
// document / project directory). Both return ""
// or a named refusal; a refusal keeps the
// overlay open.
struct Host128 {
  std::function<std::string(const fr::Hit127&,
                            const Mount128&)>
      jump;
  std::function<std::string()> replace_all;
};

enum class MountKey128 {
  Up,
  Down,
  Enter,
  Escape,
  Toggle,     // either H chord, while open
  Backspace,  // the focused field owns it
  Other       // any other chord/key: consumed
};

struct RouteResult128 {
  std::string error;
  // opened/closed/moved/jump/refused_open/
  // consumed/ignored_closed
  std::string action;
  bool has_hit = false;
  fr::Hit127 hit;
  bool ok() const { return error.empty(); }
};

// Keyboard routing while open. Closed: named
// ignored_closed and nothing is consumed (the
// caller dispatches normally). Open: every key
// is consumed by the overlay.
inline RouteResult128 route_key128(Mount128* mount,
                                   MountKey128 key,
                                   const Host128& host) {
  RouteResult128 out;
  if (mount == nullptr) {
    out.error = detail::err("NullTarget", "route_key128");
    return out;
  }
  if (!mount->state.open) {
    out.action = "ignored_closed";
    return out;
  }
  switch (key) {
    case MountKey128::Escape:
    case MountKey128::Toggle:
      out.error = close_mount128(mount);
      out.action = "closed";
      return out;
    case MountKey128::Up:
    case MountKey128::Down: {
      out.error = fr::move127(
          &mount->state, key == MountKey128::Down ? 1 : -1);
      out.action = out.error.empty() ? "moved"
                                     : "refused_open";
      mount->status = out.error;
      return out;
    }
    case MountKey128::Enter: {
      const int selected = mount->state.selected;
      if (selected < 0 ||
          selected >=
              static_cast<int>(mount->state.hits.size())) {
        out.error = detail::refuse_mount128(
            mount,
            detail::err("NoSelectionRefused",
                        "reason=enter_without_hits"));
        out.action = "refused_open";
        return out;
      }
      out.has_hit = true;
      out.hit = mount->state.hits[static_cast<std::size_t>(
          selected)];
      if (host.jump) {
        out.error = host.jump(out.hit, *mount);
        if (!out.error.empty()) {
          detail::refuse_mount128(mount, out.error);
          out.action = "refused_open";
          return out;
        }
      }
      out.action = "jump";
      mount->status =
          "jump:" +
          std::string(fr::source_name127(out.hit.source)) +
          ":" + out.hit.item_label;
      return out;
    }
    case MountKey128::Backspace:
    case MountKey128::Other:
      out.action = "consumed";
      return out;
  }
  out.action = "consumed";
  return out;
}

// ---- Transactional replace over real sources ------
struct Txn128 {
  std::string project_root;
  bool has_project = false;
  struct EntityEdit {
    ObjectId id;
    std::string before;
    std::string after;
  };
  struct ScriptEdit {
    std::string path;  // project-relative
    std::string before;
    std::string after;
  };
  struct AssetEdit {
    AssetId id;
    std::string before_path;  // project-relative
    std::string after_path;
  };
  std::vector<EntityEdit> entities;
  std::vector<ScriptEdit> scripts;
  std::vector<AssetEdit> assets;
  std::size_t occurrences = 0;
};

namespace detail {
inline bool plain_file_name128(const std::string& name) {
  return !name.empty() && name != "." && name != ".." &&
         name.find('/') == std::string::npos &&
         name.find('\\') == std::string::npos;
}
inline std::string parent_dir128(const std::string& path) {
  const std::size_t slash = path.rfind('/');
  return slash == std::string::npos
             ? std::string()
             : path.substr(0, slash);
}
}  // namespace detail

// Host validator for the 127 plan: a resulting
// asset name must stay a plain file name and
// its target path must not already exist on
// disk (a rename onto a standing file would
// destroy it; the 127 name-collision check only
// sees manifest names).
inline fr::Validator127 validator128(
    const fr::Corpus127& before,
    const std::string& project_root, bool has_project) {
  return [before, project_root, has_project](
             const fr::Corpus127& candidate)
             -> std::string {
    for (std::size_t i = 0; i < candidate.assets.size() &&
                            i < before.assets.size();
         ++i) {
      const std::string& name = candidate.assets[i].name;
      if (name == before.assets[i].name) continue;
      if (!detail::plain_file_name128(name))
        return detail::err(
            "AssetNameNotPlainFileRefused",
            "name=" + name +
                " path=" + before.assets[i].path);
      if (!has_project)
        return detail::err(
            "AssetRenameNoProjectRefused",
            "path=" + before.assets[i].path);
      const std::string dir =
          detail::parent_dir128(before.assets[i].path);
      const std::string target =
          dir.empty() ? name : dir + "/" + name;
      if (fs::file_exists(
              fs::join_path(project_root, target)))
        return detail::err("AssetTargetExistsRefused",
                           "target=" + target);
    }
    return "";
  };
}

struct BuildTxnResult128 {
  std::string error;
  Txn128 txn;
  bool ok() const { return error.empty(); }
};

inline BuildTxnResult128 build_txn128(
    const fr::Plan127& plan, const Mount128& mount,
    const std::string& project_root, bool has_project) {
  BuildTxnResult128 out;
  out.txn.project_root = project_root;
  out.txn.has_project = has_project;
  out.txn.occurrences = plan.total_occurrences;
  for (const fr::ItemEdit127& edit : plan.edits) {
    switch (edit.source) {
      case fr::Source127::Entity: {
        if (edit.item_index >= mount.entity_ids.size()) {
          out.error = detail::err(
              "EntityIndexRefused",
              "index=" + std::to_string(edit.item_index));
          return out;
        }
        Txn128::EntityEdit one;
        one.id = mount.entity_ids[edit.item_index];
        one.before = edit.before_text;
        one.after = edit.after_text;
        out.txn.entities.push_back(std::move(one));
        break;
      }
      case fr::Source127::Script: {
        Txn128::ScriptEdit one;
        one.path = edit.item_label;
        one.before = edit.before_text;
        one.after = edit.after_text;
        out.txn.scripts.push_back(std::move(one));
        break;
      }
      case fr::Source127::Asset: {
        if (edit.item_index >= mount.asset_ids.size() ||
            edit.item_index >= mount.corpus.assets.size()) {
          out.error = detail::err(
              "AssetIndexRefused",
              "index=" + std::to_string(edit.item_index));
          return out;
        }
        const std::string& before_path =
            mount.corpus.assets[edit.item_index].path;
        if (!detail::plain_file_name128(edit.after_text)) {
          out.error = detail::err(
              "AssetNameNotPlainFileRefused",
              "name=" + edit.after_text +
                  " path=" + before_path);
          return out;
        }
        const std::string dir =
            detail::parent_dir128(before_path);
        Txn128::AssetEdit one;
        one.id = mount.asset_ids[edit.item_index];
        one.before_path = before_path;
        one.after_path =
            dir.empty() ? edit.after_text
                        : dir + "/" + edit.after_text;
        out.txn.assets.push_back(std::move(one));
        break;
      }
    }
  }
  return out;
}

namespace detail {
struct Op128 {
  int kind = 0;  // 0 entity, 1 script, 2 asset
  ObjectId object_id;
  AssetId asset_id;
  std::string from_text;
  std::string to_text;
  std::string from_path;
  std::string to_path;
  std::string describe() const {
    if (kind == 0)
      return "entity id=" + object_id.to_string() +
             " name=" + from_text;
    if (kind == 1) return "script path=" + from_path;
    return "asset id=" + asset_id.to_string() +
           " path=" + from_path;
  }
};

inline std::vector<Op128> ops128(const Txn128& txn,
                                 bool forward) {
  std::vector<Op128> ops;
  const auto entity_op = [&forward](
                             const Txn128::EntityEdit& e) {
    Op128 op;
    op.kind = 0;
    op.object_id = e.id;
    op.from_text = forward ? e.before : e.after;
    op.to_text = forward ? e.after : e.before;
    return op;
  };
  const auto script_op = [&forward](
                             const Txn128::ScriptEdit& e) {
    Op128 op;
    op.kind = 1;
    op.from_path = e.path;
    op.to_path = e.path;
    op.from_text = forward ? e.before : e.after;
    op.to_text = forward ? e.after : e.before;
    return op;
  };
  const auto asset_op = [&forward](
                            const Txn128::AssetEdit& e) {
    Op128 op;
    op.kind = 2;
    op.asset_id = e.id;
    op.from_path = forward ? e.before_path : e.after_path;
    op.to_path = forward ? e.after_path : e.before_path;
    return op;
  };
  if (forward) {
    for (const auto& e : txn.scripts)
      ops.push_back(script_op(e));
    for (const auto& e : txn.assets)
      ops.push_back(asset_op(e));
    for (const auto& e : txn.entities)
      ops.push_back(entity_op(e));
  } else {
    for (const auto& e : txn.entities)
      ops.push_back(entity_op(e));
    for (const auto& e : txn.assets)
      ops.push_back(asset_op(e));
    for (const auto& e : txn.scripts)
      ops.push_back(script_op(e));
  }
  return ops;
}

inline std::string check_op128(const Op128& op,
                               const Txn128& txn,
                               const EditorDocument& doc,
                               const AssetManifest& manifest) {
  if (op.kind == 0) {
    const SceneObject* object = doc.find(op.object_id);
    if (object == nullptr)
      return err("StaleEntityRefused",
                 op.describe() + " reason=missing");
    if (object->locked)
      return err("StaleEntityRefused",
                 op.describe() + " reason=locked");
    if (object->name != op.from_text)
      return err("StaleEntityRefused",
                 op.describe() +
                     " current_name=" + object->name);
    return "";
  }
  if (!txn.has_project)
    return err("NoProjectRefused", op.describe());
  if (op.kind == 1) {
    const Result<std::string> text = fs::read_text_file(
        fs::join_path(txn.project_root, op.from_path));
    if (!text.ok())
      return err("StaleScriptRefused",
                 op.describe() + " reason=read_failed:" +
                     text.error().message);
    if (text.value() != op.from_text)
      return err("StaleScriptRefused",
                 op.describe() +
                     " reason=content_changed bytes=" +
                     std::to_string(text.value().size()) +
                     " expected=" +
                     std::to_string(op.from_text.size()));
    return "";
  }
  const AssetRecord* record = manifest.find(op.asset_id);
  if (record == nullptr)
    return err("StaleAssetRefused",
               op.describe() + " reason=not_in_manifest");
  if (record->relative_path != op.from_path)
    return err("StaleAssetRefused",
               op.describe() + " current_path=" +
                   record->relative_path);
  if (!fs::file_exists(
          fs::join_path(txn.project_root, op.from_path)))
    return err("StaleAssetRefused",
               op.describe() + " reason=file_missing");
  if (fs::file_exists(
          fs::join_path(txn.project_root, op.to_path)))
    return err("AssetTargetExistsRefused",
               "target=" + op.to_path);
  const std::string dir = parent_dir128(op.to_path);
  if (!dir.empty() &&
      !fs::directory_exists(
          fs::join_path(txn.project_root, dir)))
    return err("StaleAssetRefused",
               op.describe() +
                   " reason=target_dir_missing dir=" + dir);
  return "";
}

inline std::string mutate_op128(const Op128& op,
                                const Txn128& txn,
                                EditorDocument* doc,
                                AssetManifest* manifest) {
  if (op.kind == 0) {
    const Status status = doc->rename(op.object_id,
                                      op.to_text);
    if (!status.ok())
      return err("EntityRenameFailed",
                 op.describe() + ":" +
                     status.error().message);
    return "";
  }
  if (op.kind == 1) {
    const Status status = fs::write_text_file_atomic(
        fs::join_path(txn.project_root, op.to_path),
        op.to_text);
    if (!status.ok())
      return err("ScriptWriteFailed",
                 op.describe() + ":" +
                     status.error().message);
    return "";
  }
  const std::string from_full =
      fs::join_path(txn.project_root, op.from_path);
  const std::string to_full =
      fs::join_path(txn.project_root, op.to_path);
  if (const Status status = fs::rename_file(from_full,
                                            to_full);
      !status.ok())
    return err("AssetRenameFailed",
               op.describe() + " target=" + op.to_path +
                   ":" + status.error().message);
  if (const Status status = manifest->update_path(
          txn.project_root, op.asset_id, op.to_path);
      !status.ok()) {
    // Manifest refused: put the file back so the
    // pair never splits, and name both outcomes.
    const Status back = fs::rename_file(to_full, from_full);
    return err("AssetManifestUpdateFailed",
               op.describe() + " target=" + op.to_path +
                   ":" + status.error().message +
                   " file_restored=" +
                   (back.ok() ? "true" : "false"));
  }
  return "";
}

inline Op128 inverse_op128(const Op128& op) {
  Op128 inverse = op;
  std::swap(inverse.from_text, inverse.to_text);
  std::swap(inverse.from_path, inverse.to_path);
  return inverse;
}
}  // namespace detail

// Land (forward) or revert one whole batch:
// every precondition re-checked before anything
// mutates; a mid-batch failure rolls completed
// steps back in reverse, named. on_mutated runs
// only after a fully landed direction.
inline std::string apply_txn128(
    const Txn128& txn, EditorDocument* document,
    AssetManifest* manifest, bool forward,
    const std::function<void()>& on_mutated) {
  if (document == nullptr || manifest == nullptr)
    return detail::err(
        "NullTarget",
        std::string("apply_txn128 document=") +
            (document != nullptr ? "set" : "null") +
            " manifest=" +
            (manifest != nullptr ? "set" : "null"));
  const std::vector<detail::Op128> ops =
      detail::ops128(txn, forward);
  for (const detail::Op128& op : ops) {
    const std::string error =
        detail::check_op128(op, txn, *document, *manifest);
    if (!error.empty()) return error;
  }
  std::size_t done = 0;
  std::string failure;
  for (const detail::Op128& op : ops) {
    failure = detail::mutate_op128(op, txn, document,
                                   manifest);
    if (!failure.empty()) break;
    ++done;
  }
  if (failure.empty()) {
    if (on_mutated) on_mutated();
    return "";
  }
  std::string rollback_failure;
  while (done > 0) {
    --done;
    const std::string error = detail::mutate_op128(
        detail::inverse_op128(ops[done]), txn, document,
        manifest);
    if (!error.empty() && rollback_failure.empty())
      rollback_failure = error;
  }
  if (rollback_failure.empty())
    return detail::err("ApplyFailedRolledBack",
                       failure + " direction=" +
                           (forward ? "apply" : "revert"));
  return detail::err("ApplyRollbackFailedPartial",
                     failure + " rollback=" +
                         rollback_failure + " direction=" +
                         (forward ? "apply" : "revert"));
}

// Replace-all from the mount over the real
// sources as ONE History116 entry (header note
// 3). The corpus is recollected first, so the
// plan never lands on a stale snapshot; on
// success the preview refreshes over the new
// corpus. A refusal names itself in the card,
// touches nothing, pushes no entry, and the
// overlay stays open. document / manifest must
// outlive the history entry.
inline fr::ReplaceResult127 replace_all128(
    Mount128* mount, EditorDocument* document,
    AssetManifest* manifest,
    const std::string& project_root, bool has_project,
    undohistory116::History116* history,
    const std::function<void()>& on_mutated) {
  fr::ReplaceResult127 out;
  if (mount == nullptr || document == nullptr ||
      manifest == nullptr || history == nullptr) {
    out.error = detail::err(
        "NullTarget",
        std::string("replace_all128 mount=") +
            (mount != nullptr ? "set" : "null") +
            " document=" +
            (document != nullptr ? "set" : "null") +
            " manifest=" +
            (manifest != nullptr ? "set" : "null") +
            " history=" +
            (history != nullptr ? "set" : "null"));
    return out;
  }
  if (!mount->state.open) {
    out.error = detail::refuse_mount128(
        mount, detail::err("OverlayClosedRefused",
                           "replace_all128"));
    return out;
  }
  if (mount->state.query.empty()) {
    out.error = detail::refuse_mount128(
        mount, detail::err("QueryEmptyRefused",
                           "replace_all128"));
    return out;
  }
  const std::string refresh_error = refresh_mount128(
      mount, collect_corpus128(*document, *manifest,
                               project_root, has_project));
  if (!refresh_error.empty()) {
    out.error =
        detail::refuse_mount128(mount, refresh_error);
    return out;
  }
  const fr::Plan127 plan = fr::plan_replace127(
      mount->corpus, mount->state.query,
      mount->state.replacement, mount->state.options,
      validator128(mount->corpus, project_root,
                   has_project));
  out.total_occurrences = plan.total_occurrences;
  out.entity_occurrences = plan.entity_occurrences;
  out.script_occurrences = plan.script_occurrences;
  out.asset_occurrences = plan.asset_occurrences;
  out.items_changed = plan.edits.size();
  if (!plan.ok()) {
    out.error = detail::refuse_mount128(mount, plan.error);
    return out;
  }
  const BuildTxnResult128 built = build_txn128(
      plan, *mount, project_root, has_project);
  if (!built.ok()) {
    out.error =
        detail::refuse_mount128(mount, built.error);
    return out;
  }
  const std::shared_ptr<Txn128> txn =
      std::make_shared<Txn128>(built.txn);
  std::string label = "Find/replace: " +
                      mount->state.query + " -> " +
                      mount->state.replacement;
  if (label.size() > undohistory116::kMaxLabelLength116)
    label.resize(undohistory116::kMaxLabelLength116);
  const std::string detail_text =
      "occurrences=" +
      std::to_string(plan.total_occurrences) +
      " entities=" +
      std::to_string(plan.entity_occurrences) +
      " scripts=" +
      std::to_string(plan.script_occurrences) +
      " assets=" + std::to_string(plan.asset_occurrences);
  const undohistory116::Result116 executed =
      history->execute(
          label, detail_text,
          [txn, document, manifest, on_mutated]() {
            return apply_txn128(*txn, document, manifest,
                                true, on_mutated);
          },
          [txn, document, manifest, on_mutated]() {
            return apply_txn128(*txn, document, manifest,
                                false, on_mutated);
          });
  if (!executed.ok()) {
    out.error = detail::refuse_mount128(
        mount, detail::err("HistoryRefused",
                           executed.error));
    (void)refresh_mount128(
        mount, collect_corpus128(*document, *manifest,
                                 project_root,
                                 has_project));
    return out;
  }
  mount->state.replaces_total += 1;
  mount->state.replaced_occurrences +=
      plan.total_occurrences;
  (void)refresh_mount128(
      mount, collect_corpus128(*document, *manifest,
                               project_root, has_project));
  mount->state.last_status =
      "replaced:" +
      std::to_string(plan.total_occurrences) +
      " items:" + std::to_string(plan.edits.size());
  mount->status = mount->state.last_status;
  return out;
}

// ---- Bilingual copy -------------------------------
// The 127th cut's copy verbatim (header note 5):
// no new zh strings, CJK merge unchanged.
inline fr::Copy127 copy128(i18n106::Language language) {
  return fr::copy127(language);
}
inline std::vector<std::string> drawn_zh_copy128() {
  return fr::drawn_zh_copy127();
}

inline std::string describe128(
    const Mount128& mount,
    const shortcuts73::ShortcutTable& table,
    const registry73::PanelRegistry& registry =
        recent118::app_registry118()) {
  const ChordAudit128 audit = audit_chords128(table);
  return "FindReplace128 panels=" +
         std::to_string(registry.panels.size()) +
         " registered=false overlay=true mounted=true"
         " chord=" +
         std::string(kChord128) + " alias=" +
         kAliasChord128 + " shortcuts=" +
         std::to_string(audit.table_size) +
         " primary_holder=" +
         (audit.primary_holder.empty()
              ? std::string("none")
              : audit.primary_holder) +
         " alias_holder=" +
         (audit.alias_holder.empty()
              ? std::string("none")
              : audit.alias_holder) +
         " open=" + (mount.state.open ? "true" : "false") +
         " hits=" + std::to_string(mount.state.total) +
         " shown=" +
         std::to_string(mount.state.hits.size()) +
         " selected=" +
         std::to_string(mount.state.selected) +
         " replaces=" +
         std::to_string(mount.state.replaces_total) +
         " replaced_occurrences=" +
         std::to_string(mount.state.replaced_occurrences) +
         " " + mount.notes.describe() +
         " wrap=true"
         " real_window=NOT_VERIFIED"
         " real_click=NOT_VERIFIED"
         " real_key=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED"
         " a3_online_authorized=false";
}

// ---- Overlay rendering ----------------------------
struct Probe128 {
  std::string error;
  fr::Probe127 body;
  bool query_focused = false;
  bool replace_focused = false;
  // "replace_all" / "close" / "jump" when a click
  // performed it this frame, else "".
  std::string clicked_action;
  bool ok() const { return error.empty(); }
};

namespace detail {
inline ImVec4 token_color128(const theme108::Theme& theme,
                             theme108::Token token,
                             theme108::Color fallback) {
  return theme108::to_imvec4(
      theme.color_or(token, fallback));
}
inline ImGuiWindowFlags overlay_flags128() {
  return ImGuiWindowFlags_NoTitleBar |
         ImGuiWindowFlags_NoResize |
         ImGuiWindowFlags_NoMove |
         ImGuiWindowFlags_NoScrollbar |
         ImGuiWindowFlags_NoSavedSettings;
}
inline void begin_idle128(const char* name) {
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos(
      ImVec2(display.x - 32.0f, display.y - 32.0f),
      ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(32.0f, 32.0f),
                           ImGuiCond_Always);
  ImGui::Begin(name, nullptr,
               overlay_flags128() |
                   ImGuiWindowFlags_NoInputs |
                   ImGuiWindowFlags_NoBackground);
  ImGui::End();
}
inline std::string hit_row_text128(const fr::Hit127& hit,
                                   const fr::Copy127& copy) {
  std::string text = "[" + copy.source_tag(hit.source) +
                     "] " + hit.item_label;
  if (hit.source == fr::Source127::Script)
    text += ":" + std::to_string(hit.line) + ":" +
            std::to_string(hit.column_cp);
  else
    text += " @" + std::to_string(hit.column_cp);
  if (hit.locked) text += " (" + copy.locked_tag + ")";
  text += "  " + hit.context + "  ->  " +
          hit.context_after;
  return text;
}
}  // namespace detail

// Draw the centred overlay card inside an
// already-begun frame and perform its clicks
// through the mount transactions / host
// callbacks. Closed draws no card and is not an
// error, but still Begins the idle window
// (display-order guard). Real window / click /
// key / GPU NOT_VERIFIED.
inline std::string render_overlay128(
    Mount128* mount, const theme108::Theme& theme,
    i18n106::Language language, const Host128& host,
    Probe128* probe) {
  Probe128 local;
  Probe128& out = probe != nullptr ? *probe : local;
  out = Probe128();
  if (mount == nullptr) {
    out.error =
        detail::err("NullTarget", "render_overlay128");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_overlay128");
    return out.error;
  }
  out.error = theme108::validate_theme(theme);
  if (!out.error.empty()) {
    detail::begin_idle128("###findreplace128");
    return out.error;
  }
  if (!mount->state.open) {
    detail::begin_idle128("###findreplace128");
    return "";
  }
  fr::State127& state = mount->state;
  const fr::Copy127 copy = copy128(language);
  fr::Probe127& body = out.body;
  body.title = copy.title;
  body.counts_label =
      copy.results_label + ": " +
      std::to_string(state.total) + " (" +
      copy.tag_entity + " " +
      std::to_string(state.entity_total) + " / " +
      copy.tag_script + " " +
      std::to_string(state.script_total) + " / " +
      copy.tag_asset + " " +
      std::to_string(state.asset_total) + ")" +
      (state.truncated ? " +" : "");

  const ImVec2 display = ImGui::GetIO().DisplaySize;
  const float width =
      std::min(fr::kCardWidth127,
               std::max(420.0f, display.x - 32.0f));
  const int drawn_rows = std::max(
      1, std::min(fr::kMaxRowsDrawn127,
                  static_cast<int>(state.hits.size())));
  const float wanted_height =
      258.0f + static_cast<float>(drawn_rows) * 20.0f +
      (state.last_error.empty() ? 0.0f : 36.0f);
  const float height = std::min(
      wanted_height, std::max(340.0f, display.y - 96.0f));
  const float x = (display.x - width) * 0.5f;
  const float y = std::max(32.0f, display.y * 0.08f);
  body.x0 = x;
  body.y0 = y;
  body.x1 = x + width;
  body.y1 = y + height;
  const ImVec4 card_bg = detail::token_color128(
      theme, theme108::Token::PanelAlt,
      theme108::gray(28));
  const ImVec4 card_edge = detail::token_color128(
      theme, theme108::Token::BorderStrong,
      theme108::gray(74));
  const ImVec4 text_color = detail::token_color128(
      theme, theme108::Token::Text, theme108::gray(242));
  const ImVec4 secondary = detail::token_color128(
      theme, theme108::Token::TextSecondary,
      theme108::gray(184));
  const ImVec4 warning = detail::token_color128(
      theme, theme108::Token::Warning,
      theme108::gray(184));
  const ImVec4 selection = detail::token_color128(
      theme, theme108::Token::Selection,
      theme108::gray(58));
  const ImVec4 selection_text = detail::token_color128(
      theme, theme108::Token::SelectionText,
      theme108::gray(242));

  ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(width, height),
                           ImGuiCond_Always);
  ImGui::PushStyleColor(ImGuiCol_WindowBg, card_bg);
  ImGui::PushStyleColor(ImGuiCol_Border, card_edge);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
  if (ImGui::Begin("###findreplace128", nullptr,
                   detail::overlay_flags128())) {
    if (ImGuiWindow* window =
            ImGui::FindWindowByName("###findreplace128");
        window != nullptr)
      ImGui::BringWindowToDisplayFront(window);

    ImGui::PushStyleColor(ImGuiCol_Text, text_color);
    ImGui::TextUnformatted(copy.title.c_str());
    ImGui::PopStyleColor();
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text, secondary);
    ImGui::Text("%s / %s  %s", kChord128, kAliasChord128,
                body.counts_label.c_str());
    ImGui::PopStyleColor();

    if (state.query != mount->synced_query ||
        state.replacement != mount->synced_replacement)
      detail::sync_buffers128(mount);
    ImGui::TextUnformatted(copy.find_label.c_str());
    ImGui::SameLine();
    if (mount->focus_query) {
      ImGui::SetKeyboardFocusHere();
      mount->focus_query = false;
    }
    ImGui::SetNextItemWidth(-1.0f);
    const bool query_edited = ImGui::InputTextWithHint(
        "##findreplace128_query", copy.find_hint.c_str(),
        mount->query_buffer, sizeof(mount->query_buffer));
    out.query_focused = ImGui::IsItemActive();
    body.query_x0 = ImGui::GetItemRectMin().x;
    body.query_y0 = ImGui::GetItemRectMin().y;
    body.query_x1 = ImGui::GetItemRectMax().x;
    body.query_y1 = ImGui::GetItemRectMax().y;
    if (query_edited) {
      const std::string error =
          set_query128(mount, mount->query_buffer);
      if (!error.empty())
        detail::sync_buffers128(mount);
    }
    ImGui::TextUnformatted(copy.replace_label.c_str());
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-1.0f);
    const bool replace_edited = ImGui::InputTextWithHint(
        "##findreplace128_replace",
        copy.replace_hint.c_str(), mount->replace_buffer,
        sizeof(mount->replace_buffer));
    out.replace_focused = ImGui::IsItemActive();
    body.replace_x0 = ImGui::GetItemRectMin().x;
    body.replace_y0 = ImGui::GetItemRectMin().y;
    body.replace_x1 = ImGui::GetItemRectMax().x;
    body.replace_y1 = ImGui::GetItemRectMax().y;
    if (replace_edited) {
      const std::string error = set_replacement128(
          mount, mount->replace_buffer);
      if (!error.empty())
        detail::sync_buffers128(mount);
    }

    const auto option_toggle = [mount](
                                   bool fr::Options127::*field) {
      fr::Options127 options = mount->state.options;
      (options.*field) = !(options.*field);
      (void)set_options128(mount, options);
    };
    bool case_value = state.options.case_sensitive;
    if (ImGui::Checkbox(copy.match_case.c_str(),
                        &case_value)) {
      body.case_clicked = true;
      option_toggle(&fr::Options127::case_sensitive);
    }
    body.case_x0 = ImGui::GetItemRectMin().x;
    body.case_y0 = ImGui::GetItemRectMin().y;
    body.case_x1 = ImGui::GetItemRectMax().x;
    body.case_y1 = ImGui::GetItemRectMax().y;
    ImGui::SameLine();
    bool whole_value = state.options.whole_word;
    if (ImGui::Checkbox(copy.whole_word.c_str(),
                        &whole_value)) {
      body.whole_clicked = true;
      option_toggle(&fr::Options127::whole_word);
    }
    body.whole_x0 = ImGui::GetItemRectMin().x;
    body.whole_y0 = ImGui::GetItemRectMin().y;
    body.whole_x1 = ImGui::GetItemRectMax().x;
    body.whole_y1 = ImGui::GetItemRectMax().y;
    ImGui::SameLine();
    bool entities_value = state.options.include_entities;
    if (ImGui::Checkbox(copy.source_entities.c_str(),
                        &entities_value)) {
      body.entities_clicked = true;
      option_toggle(&fr::Options127::include_entities);
    }
    ImGui::SameLine();
    bool scripts_value = state.options.include_scripts;
    if (ImGui::Checkbox(copy.source_scripts.c_str(),
                        &scripts_value)) {
      body.scripts_clicked = true;
      option_toggle(&fr::Options127::include_scripts);
    }
    ImGui::SameLine();
    bool assets_value = state.options.include_assets;
    if (ImGui::Checkbox(copy.source_assets.c_str(),
                        &assets_value)) {
      body.assets_clicked = true;
      option_toggle(&fr::Options127::include_assets);
    }

    ImGui::Separator();
    ImGui::PushStyleColor(ImGuiCol_Text, secondary);
    ImGui::Text("%s  %s", copy.preview_label.c_str(),
                body.counts_label.c_str());
    ImGui::PopStyleColor();
    const int rows = std::min(
        fr::kMaxRowsDrawn127,
        static_cast<int>(state.hits.size()));
    int first = 0;
    if (state.selected >= rows && rows > 0)
      first = state.selected - rows + 1;
    for (int i = 0; i < rows; ++i) {
      const int index = first + i;
      const fr::Hit127& hit =
          state.hits[static_cast<std::size_t>(index)];
      const std::string text =
          detail::hit_row_text128(hit, copy);
      const std::string label =
          text + "###findreplace128_" +
          std::to_string(index);
      const bool selected = index == state.selected;
      if (selected) {
        ImGui::PushStyleColor(ImGuiCol_Header, selection);
        ImGui::PushStyleColor(ImGuiCol_Text,
                              selection_text);
      }
      if (ImGui::Selectable(label.c_str(), selected) &&
          state.open) {
        state.selected = index;
        body.clicked_row = index;
        if (ImGui::IsMouseDoubleClicked(0) && host.jump) {
          const std::string error = host.jump(hit, *mount);
          if (!error.empty())
            detail::refuse_mount128(mount, error);
          else
            out.clicked_action = "jump";
        }
      }
      if (selected) ImGui::PopStyleColor(2);
      fr::RowRect127 rect;
      rect.index = index;
      rect.x0 = ImGui::GetItemRectMin().x;
      rect.y0 = ImGui::GetItemRectMin().y;
      rect.x1 = ImGui::GetItemRectMax().x;
      rect.y1 = ImGui::GetItemRectMax().y;
      rect.selected = selected;
      rect.text = text;
      if (selected) {
        ++body.highlighted_rows;
        body.selected_row = index;
      }
      body.rows.push_back(std::move(rect));
      ++body.rows_drawn;
    }
    if (state.hits.empty()) {
      ImGui::PushStyleColor(ImGuiCol_Text, secondary);
      ImGui::TextUnformatted(copy.no_results.c_str());
      ImGui::PopStyleColor();
    }
    ImGui::Separator();
    if (ImGui::Button(copy.replace_all.c_str())) {
      body.replace_all_clicked = true;
      if (host.replace_all) {
        const std::string error = host.replace_all();
        if (error.empty())
          out.clicked_action = "replace_all";
      } else {
        detail::refuse_mount128(
            mount, detail::err("NoHostRefused",
                               "replace_all"));
      }
    }
    body.replace_all_x0 = ImGui::GetItemRectMin().x;
    body.replace_all_y0 = ImGui::GetItemRectMin().y;
    body.replace_all_x1 = ImGui::GetItemRectMax().x;
    body.replace_all_y1 = ImGui::GetItemRectMax().y;
    ImGui::SameLine();
    if (ImGui::Button(copy.close_label.c_str())) {
      body.close_clicked = true;
      (void)close_mount128(mount);
      out.clicked_action = "close";
    }
    body.close_x0 = ImGui::GetItemRectMin().x;
    body.close_y0 = ImGui::GetItemRectMin().y;
    body.close_x1 = ImGui::GetItemRectMax().x;
    body.close_y1 = ImGui::GetItemRectMax().y;
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text, secondary);
    ImGui::TextUnformatted(copy.footer.c_str());
    ImGui::PopStyleColor();
    ImGui::PushStyleColor(ImGuiCol_Text, secondary);
    ImGui::TextWrapped("%s",
                       mount->notes.describe().c_str());
    ImGui::PopStyleColor();
    if (!state.last_error.empty()) {
      ImGui::PushStyleColor(ImGuiCol_Text, warning);
      ImGui::TextWrapped("%s%s",
                         copy.refused_prefix.c_str(),
                         state.last_error.c_str());
      ImGui::PopStyleColor();
    }
    body.drawn = true;
  }
  ImGui::End();
  ImGui::PopStyleVar();
  ImGui::PopStyleColor(2);
  return out.error;
}

// ---- Whole-window evidence frame ------------------
// One whole-editor-window frame inside an
// already-begun ImGui frame, mirroring the editor
// chrome for evidence; it is not EditorApp::frame
// (which needs an RHI device). Menu bar, panels /
// viewport, status bar, and the real overlay card
// last. Real window / click / key / GPU
// NOT_VERIFIED.
struct WholeWindowProbe128 {
  std::string error;
  int menu_labels = 0;
  int panel_titles = 0;
  std::size_t view_menu_items = 0;
  std::size_t dock_seed_entries = 0;
  Probe128 overlay;
  bool ok() const { return error.empty(); }
};

inline std::string render_whole_window128(
    Mount128* mount,
    const settings110::EditorSettings110& settings,
    const settings111::LocalizedCopy111& copy,
    const theme108::Theme& theme, const Host128& host,
    WholeWindowProbe128* probe,
    const registry73::PanelRegistry& registry =
        recent118::app_registry118()) {
  WholeWindowProbe128 local;
  WholeWindowProbe128& out =
      probe != nullptr ? *probe : local;
  out = WholeWindowProbe128();
  if (mount == nullptr) {
    out.error = detail::err("NullTarget",
                            "render_whole_window128");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_whole_window128");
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
      window75::build_view_menu(registry,
                                settings.visibility);
  if (!view_menu.ok()) {
    out.error = view_menu.error;
    return out.error;
  }
  out.view_menu_items = view_menu.item_count;
  const window75::DockSeed seed =
      window75::build_dock_seed(registry,
                                settings.visibility);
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
  const float status_height = 24.0f;
  const float body_height =
      display.y - menu_height - status_height;
  const ImGuiWindowFlags panel_flags =
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoCollapse;

  ImGui::SetNextWindowPos(ImVec2(0.0f, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(left_width, body_height),
                           ImGuiCond_Always);
  if (ImGui::Begin("Panels###panels128", nullptr,
                   panel_flags)) {
    for (const char* id : recent118::kEvidencePanelIds118) {
      ImGui::Text("  %s", copy.panel_title(id).c_str());
      ++out.panel_titles;
    }
    ImGui::Separator();
    ImGui::Text("panels=%zu stubs=%zu", out.view_menu_items,
                recent118::stub_remaining118(registry));
    ImGui::TextWrapped(
        "%s",
        describe128(*mount, settings.shortcuts, registry)
            .c_str());
  }
  ImGui::End();

  ImGui::SetNextWindowPos(ImVec2(left_width, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(display.x - left_width, body_height),
      ImGuiCond_Always);
  if (ImGui::Begin("Viewport###viewport128", nullptr,
                   panel_flags)) {
    const fr::Copy127 overlay_copy =
        copy128(settings.language.current);
    ImGui::TextWrapped("%s", overlay_copy.title.c_str());
    ImGui::TextWrapped("%s / %s %s", kChord128,
                       kAliasChord128,
                       mount->state.open ? "open"
                                         : "closed");
    ImGui::TextWrapped(
        "%s",
        describe128(*mount, settings.shortcuts, registry)
            .c_str());
  }
  ImGui::End();

  ImGui::SetNextWindowPos(
      ImVec2(0.0f, display.y - status_height),
      ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(display.x, status_height),
                           ImGuiCond_Always);
  const ImGuiWindowFlags status_flags =
      panel_flags | ImGuiWindowFlags_NoTitleBar |
      ImGuiWindowFlags_NoScrollbar;
  if (ImGui::Begin("StatusBar###status128", nullptr,
                   status_flags)) {
    ImGui::Text("FindReplace hits=%zu replaced=%llu "
                "Theme: %s",
                mount->state.total,
                static_cast<unsigned long long>(
                    mount->state.replaced_occurrences),
                theme.name.c_str());
  }
  ImGui::End();

  out.error = render_overlay128(
      mount, theme, settings.language.current, host,
      &out.overlay);
  return out.error;
}

}  // namespace wf::editor::findreplace128
