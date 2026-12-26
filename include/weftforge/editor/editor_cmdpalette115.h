#pragma once

// Shuttleforge editor, 115th cut B group
// (2026-12-27): command palette mounted in
// EditorApp. The 114th cut shipped the palette
// data layer (catalog / fuzzy search / keyboard
// state machine / execution dispatch / headless
// body) and named the mounting step as its gap:
// Ctrl+Shift+P still opened the actions panel in
// EditorApp and Ctrl+P was an unregistered alias.
// This layer is that mounting step, shared by
// EditorApp and the headless evidence so the
// overlay the app draws and the frame the test
// renders are the same code:
//
//   1. Ctrl+P registered in the app shortcut
//      table. Ruling, following the 111th cut's
//      registry precedent (historical 65 panels
//      stay, app registry 66 on top): the
//      historical shortcuts73 default table stays
//      29 chords (its assertions and the
//      dispatch93/uegap records over it remain
//      true as scoped); the app table EditorApp
//      dispatches is default + command_palette_
//      alias on Ctrl+P (30), registered
//      transactionally by register_alias115 /
//      ensure_alias_in_settings115. Conflict
//      audit covers the default table (Ctrl+P
//      free, Ctrl+Shift+P held by
//      command_palette), a rebound table (Ctrl+P
//      held by another action: registration
//      refused by name with the holder, the
//      user's rebind wins and Ctrl+Shift+P still
//      toggles), and the reserved OS chords
//      (Ctrl+P / Ctrl+Shift+P are not reserved;
//      normalize_chord refuses the reserved set
//      by name). dispatch93 coverage carries the
//      alias row; validate_coverage93 treats it
//      as the sole named optional row so the
//      historical 29 table still validates.
//      Rebinding another action onto Ctrl+P while
//      the alias is registered is a named
//      conflict (settings110 check), never silent.
//      Both chords toggle the same overlay.
//   2. Overlay rendering: centered floating
//      window over the dock, search box (real
//      ImGui InputText, keyboard focus requested
//      on open), result rows with the selection
//      highlighted, kind tag + detail per row,
//      footer hints, refusal line. Copy follows
//      the settings language; zh titles and
//      chrome render through the UiContext CJK
//      atlas, whose merge set now includes the
//      authored palette zh codepoints
//      (i18n106::authored_palette_zh_copy106 via
//      editor_cjk112.h), closing the 114th cut's
//      named atlas gap.
//   3. Focus / input routing: while open, the
//      keyboard belongs to the palette --
//      Up/Down (wrap), Enter executes and closes,
//      a refused Enter/click stays open with the
//      refusal named and selection unchanged
//      (114 semantics), Escape / either toggle
//      chord closes, Backspace and typed text
//      edit the query, other chords are consumed
//      and never reach dispatch93. While closed,
//      routing is untouched dispatch93, whose
//      TextEdit rule keeps both toggle chords
//      from firing inside a text field (named
//      refusal, field keeps the key). Clicking a
//      result row executes it. Closing restores
//      the previous shortcut context (the mount
//      never writes it).
//
// Honest gaps: real window / real click / real
// key press / GPU upload are NOT_VERIFIED
// (injected ImGui IO + CPU rasterisation only);
// EditorApp::frame itself needs an RHI device,
// so the whole-window evidence mirrors the
// editor chrome around the real overlay code
// (the 111th cut pattern), it is not a captured
// EditorApp frame. A3 is not authorised and is
// not done here (a3_online_authorized=false);
// no AiPolicy is widened; no claim of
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
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_cmdpalette114.h"
#include "weftforge/editor/editor_dispatch93.h"
#include "weftforge/editor/editor_settings110.h"
#include "weftforge/editor/editor_settings111.h"
#include "weftforge/editor/editor_shortcuts73.h"

namespace wf::editor::cmdpalette115 {

namespace cp114 = cmdpalette114;

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kRealKeyPressVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kCtrlPRegisteredInAppTable = true;
inline constexpr bool kHistoricalDefaultTable29 = true;
inline constexpr bool kAuthoredZhInAtlas = true;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;

inline constexpr const char* kAliasActionId =
    cp114::kAliasActionId;
inline constexpr std::size_t kHistoricalChords = 29;
inline constexpr std::size_t kAppChords = 30;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("CmdPalette115:") + name + ":" + ctx;
}
}  // namespace detail

// ---- Chord audit + alias registration -------------
struct AliasAudit115 {
  std::string error;
  std::size_t table_size = 0;
  std::string primary_holder;  // Ctrl+Shift+P holder
  std::string alias_holder;    // Ctrl+P holder, "" = free
  bool alias_registered = false;  // alias action present
  bool alias_free = false;
  bool primary_is_palette = false;
  // Reserved OS chords refused by normalize_chord.
  int reserved_refused = 0;
  bool ok() const { return error.empty(); }
};

inline AliasAudit115 audit_chords115(
    const shortcuts73::ShortcutTable& table) {
  AliasAudit115 out;
  out.table_size = table.shortcuts.size();
  const std::string valid = shortcuts73::validate_table(table);
  if (!valid.empty()) {
    out.error = detail::err("ShortcutTableRefused", valid);
    return out;
  }
  const shortcuts73::LookupResult primary =
      shortcuts73::lookup_shortcut(
          table, cp114::kPrimaryChord,
          shortcuts73::ShortcutContext::Global);
  if (primary.found) out.primary_holder = primary.entry.action_id;
  out.primary_is_palette =
      out.primary_holder == cp114::kSelfActionId;
  const shortcuts73::LookupResult alias =
      shortcuts73::lookup_shortcut(
          table, cp114::kAliasChord,
          shortcuts73::ShortcutContext::Global);
  if (alias.found) out.alias_holder = alias.entry.action_id;
  out.alias_free = !alias.found;
  for (const shortcuts73::ShortcutEntry& entry : table.shortcuts)
    if (entry.action_id == kAliasActionId)
      out.alias_registered = true;
  // Reserved-chord proof: every reserved OS chord
  // is refused by name at normalisation, and
  // neither palette chord is among them.
  const char* reserved[] = {"Alt+F4", "Ctrl+Alt+Delete",
                            "Super+L", "Ctrl+Shift+Escape"};
  for (const char* chord : reserved)
    if (!shortcuts73::normalize_chord(chord).ok())
      ++out.reserved_refused;
  if (!shortcuts73::normalize_chord(cp114::kAliasChord).ok() ||
      !shortcuts73::normalize_chord(cp114::kPrimaryChord).ok())
    out.error = detail::err("PaletteChordReservedRefused",
                            "alias_or_primary_reserved");
  return out;
}

// Register Ctrl+P -> command_palette_alias in a
// table, transactionally. Already registered
// exactly so: "" (idempotent). Alias present on a
// different chord (user rebound it): named
// refusal, table untouched. Ctrl+P held by
// another action: named refusal with the holder,
// table untouched -- the rebind wins.
inline std::string register_alias115(
    shortcuts73::ShortcutTable* table) {
  if (table == nullptr)
    return detail::err("NullTarget", "register_alias115");
  const AliasAudit115 audit = audit_chords115(*table);
  if (!audit.ok()) return audit.error;
  for (const shortcuts73::ShortcutEntry& entry :
       table->shortcuts) {
    if (entry.action_id != kAliasActionId) continue;
    if (entry.chord == cp114::kAliasChord &&
        entry.context == shortcuts73::ShortcutContext::Global)
      return "";
    return detail::err(
        "AliasEntryMismatchRefused",
        std::string("action=") + kAliasActionId +
            " chord=" + entry.chord +
            " expected=" + cp114::kAliasChord);
  }
  if (!audit.alias_holder.empty())
    return detail::err(
        "AliasChordHeldRefused",
        std::string("chord=") + cp114::kAliasChord +
            " held_by=" + audit.alias_holder +
            " primary=" + cp114::kPrimaryChord +
            " primary_holder=" +
            (audit.primary_holder.empty()
                 ? std::string("none")
                 : audit.primary_holder));
  shortcuts73::ShortcutEntry entry;
  entry.action_id = kAliasActionId;
  entry.label = "Command palette (Ctrl+P alias)";
  entry.chord = cp114::kAliasChord;
  entry.context = shortcuts73::ShortcutContext::Global;
  entry.panel_id = "actions";
  const std::string error =
      shortcuts73::register_shortcut(table, entry);
  if (!error.empty())
    return detail::err("AliasRegisterRefused", error);
  return "";
}

// The app shortcut table: historical default (29)
// plus the Ctrl+P alias (30). Deterministic.
inline shortcuts73::ShortcutTable app_table115() {
  shortcuts73::ShortcutTable table =
      shortcuts73::default_table();
  const std::string error = register_alias115(&table);
  if (!error.empty()) {
    // Deterministic construction cannot refuse
    // (Ctrl+P is free in the default table, audited
    // by the tests); keep the historical table
    // rather than a half-registered one.
    return shortcuts73::default_table();
  }
  return table;
}

// Ensure the alias is registered in a settings
// model, transactionally: candidate first, whole
// settings + dispatch93 coverage + dispatchable
// main keys validated, then commit. Alias already
// present (any chord -- the user may have rebound
// it) is "" and untouched. Ctrl+P held by a
// rebound action refuses by name with the holder
// and the settings untouched.
inline std::string ensure_alias_in_settings115(
    settings110::EditorSettings110* settings,
    const registry73::PanelRegistry& registry =
        settings111::app_registry111()) {
  if (settings == nullptr)
    return detail::err("NullTarget",
                       "ensure_alias_in_settings115");
  for (const shortcuts73::ShortcutEntry& entry :
       settings->shortcuts.shortcuts)
    if (entry.action_id == kAliasActionId) return "";
  settings110::EditorSettings110 candidate = *settings;
  const std::string error =
      register_alias115(&candidate.shortcuts);
  if (!error.empty()) return error;
  const std::string valid =
      settings110::validate_settings110(candidate, registry);
  if (!valid.empty())
    return detail::err("SettingsRefused", valid);
  const dispatch93::CoverageReport93 coverage =
      dispatch93::validate_coverage93(candidate.shortcuts);
  if (!coverage.ok())
    return detail::err("CoverageRefused", coverage.error);
  const std::string dispatchable =
      settings111::validate_dispatchable111(candidate.shortcuts);
  if (!dispatchable.empty()) return dispatchable;
  *settings = std::move(candidate);
  return "";
}

// ---- Mount state ----------------------------------
struct RowRect115 {
  int index = -1;
  std::string command_id;
  float x0 = 0.0f;
  float y0 = 0.0f;
  float x1 = 0.0f;
  float y1 = 0.0f;
};

struct Mount115 {
  cp114::PaletteState114 state;
  cp114::Catalog114 catalog;
  bool catalog_valid = false;
  char query_buffer[256] = {};
  std::string synced_query;
  bool focus_search = false;
  std::string status;  // last refusal / executed line
  std::uint64_t open_count = 0;
  std::uint64_t close_count = 0;
  cp114::PaletteProbe114 probe;
  std::vector<RowRect115> rows;
  float overlay_x0 = 0.0f;
  float overlay_y0 = 0.0f;
  float overlay_x1 = 0.0f;
  float overlay_y1 = 0.0f;
  bool open() const { return state.open; }
};

struct RouteResult115 {
  std::string error;
  // opened/closed/moved/executed_closed/
  // refused_open/query/consumed/ignored_closed
  std::string action;
  cp114::ExecuteResult114 executed;
  bool ok() const { return error.empty(); }
};

namespace detail {
inline void sync_buffer115(Mount115* mount) {
  std::snprintf(mount->query_buffer,
                sizeof(mount->query_buffer), "%s",
                mount->state.query.c_str());
  mount->synced_query = mount->state.query;
}
}  // namespace detail

// Open: catalog rebuilt from the live settings
// (rebound chords, visibility, current markers),
// query cleared, search focus requested. A
// catalog refusal keeps the palette closed. The
// i18n table defaults to the 111 app table; the
// 117th cut passes the 67-panel app table so the
// undo history panel command carries its zh
// title (打开面板：撤销历史).
inline std::string open_mount115(
    Mount115* mount,
    const settings110::EditorSettings110& settings,
    const registry73::PanelRegistry& registry =
        settings111::app_registry111(),
    const i18n106::Table& table =
        settings111::app_i18n_table111()) {
  if (mount == nullptr)
    return detail::err("NullTarget", "open_mount115");
  cp114::Catalog114 catalog =
      cp114::build_catalog114(registry, settings, table);
  if (!catalog.ok()) {
    mount->status = catalog.error;
    return catalog.error;
  }
  const std::string error =
      cp114::open114(&mount->state, catalog);
  if (!error.empty()) {
    mount->status = error;
    return error;
  }
  mount->catalog = std::move(catalog);
  mount->catalog_valid = true;
  mount->focus_search = true;
  mount->status.clear();
  ++mount->open_count;
  detail::sync_buffer115(mount);
  return "";
}

inline std::string close_mount115(Mount115* mount) {
  if (mount == nullptr)
    return detail::err("NullTarget", "close_mount115");
  if (!mount->state.open) return "";
  const std::string error = cp114::close114(&mount->state);
  if (!error.empty()) return error;
  mount->focus_search = false;
  ++mount->close_count;
  detail::sync_buffer115(mount);
  return "";
}

inline RouteResult115 toggle_mount115(
    Mount115* mount,
    const settings110::EditorSettings110& settings,
    const registry73::PanelRegistry& registry =
        settings111::app_registry111(),
    const i18n106::Table& table =
        settings111::app_i18n_table111()) {
  RouteResult115 out;
  if (mount == nullptr) {
    out.error = detail::err("NullTarget", "toggle_mount115");
    return out;
  }
  if (mount->state.open) {
    out.error = close_mount115(mount);
    out.action = "closed";
    return out;
  }
  out.error = open_mount115(mount, settings, registry, table);
  out.action = out.error.empty() ? "opened" : "refused_closed";
  return out;
}

// Execute one hit row (Enter on the selection, or
// a row click): success closes, refusal stays
// open with selection and settings untouched
// (114 execute semantics).
inline RouteResult115 execute_row115(
    Mount115* mount, int index,
    cp114::Backends114* backends) {
  RouteResult115 out;
  if (mount == nullptr) {
    out.error = detail::err("NullTarget", "execute_row115");
    return out;
  }
  if (!mount->state.open) {
    out.error = detail::err("PaletteClosedRefused",
                            "execute_row115");
    out.action = "ignored_closed";
    return out;
  }
  if (index < 0 ||
      index >= static_cast<int>(mount->state.hits.size())) {
    out.error = detail::err(
        "RowIndexRefused",
        "index=" + std::to_string(index) +
            " hits=" +
            std::to_string(mount->state.hits.size()));
    out.action = "refused_open";
    mount->status = out.error;
    return out;
  }
  mount->state.selected = index;
  const cp114::ChordCheck114 chords =
      cp114::check_chords114(
          backends != nullptr && backends->settings != nullptr
              ? backends->settings->shortcuts
              : app_table115());
  const cp114::KeyResult114 key = cp114::key114(
      &mount->state, mount->catalog, chords,
      cp114::PaletteKey114::Enter, backends);
  out.error = key.error;
  out.action = key.action;
  out.executed = key.executed;
  if (key.ok()) {
    mount->status = "executed:" + key.executed.command_id +
                    ":" + key.executed.outcome;
    mount->focus_search = false;
    ++mount->close_count;
    detail::sync_buffer115(mount);
  } else {
    mount->status = key.error;
  }
  return out;
}

enum class MountKey115 {
  Up,
  Down,
  Enter,
  Escape,
  Backspace,
  Toggle,  // either palette chord, while open
  Other    // any other chord/key: consumed
};

// Keyboard routing while open. Closed: named
// ignored_closed and nothing is consumed (the
// caller dispatches normally). Open: every key
// is consumed by the palette.
inline RouteResult115 route_key115(
    Mount115* mount, MountKey115 key,
    cp114::Backends114* backends) {
  RouteResult115 out;
  if (mount == nullptr) {
    out.error = detail::err("NullTarget", "route_key115");
    return out;
  }
  if (!mount->state.open) {
    out.action = "ignored_closed";
    return out;
  }
  switch (key) {
    case MountKey115::Up:
    case MountKey115::Down: {
      out.error = cp114::move114(
          &mount->state, key == MountKey115::Down ? 1 : -1);
      out.action = out.error.empty() ? "moved" : "refused_open";
      if (!out.error.empty()) mount->status = out.error;
      return out;
    }
    case MountKey115::Enter:
      return execute_row115(mount, mount->state.selected,
                            backends);
    case MountKey115::Escape:
    case MountKey115::Toggle:
      out.error = close_mount115(mount);
      out.action = "closed";
      return out;
    case MountKey115::Backspace: {
      std::string query = mount->state.query;
      if (!query.empty()) {
        std::size_t cut = query.size() - 1;
        while (cut > 0 &&
               (static_cast<unsigned char>(query[cut]) &
                0xC0) == 0x80)
          --cut;
        query.erase(cut);
      }
      out.error =
          cp114::set_query114(&mount->state, mount->catalog,
                              query);
      out.action = out.error.empty() ? "query" : "refused_open";
      if (out.error.empty())
        detail::sync_buffer115(mount);
      else
        mount->status = out.error;
      return out;
    }
    case MountKey115::Other:
      out.action = "consumed";
      return out;
  }
  out.action = "consumed";
  return out;
}

// Typed text (UTF-8) appended to the query: the
// same set_query path the search InputText sync
// uses. Refused text (invalid UTF-8 / too long)
// leaves the query untouched.
inline RouteResult115 route_text115(Mount115* mount,
                                    const std::string& text) {
  RouteResult115 out;
  if (mount == nullptr) {
    out.error = detail::err("NullTarget", "route_text115");
    return out;
  }
  if (!mount->state.open) {
    out.action = "ignored_closed";
    return out;
  }
  out.error = cp114::set_query114(&mount->state, mount->catalog,
                                  mount->state.query + text);
  out.action = out.error.empty() ? "query" : "refused_open";
  if (out.error.empty())
    detail::sync_buffer115(mount);
  else
    mount->status = out.error;
  return out;
}

inline std::string describe115(
    const Mount115& mount,
    const settings110::EditorSettings110& settings) {
  const AliasAudit115 audit =
      audit_chords115(settings.shortcuts);
  return "CmdPalette115 mounted=true open=" +
         std::string(mount.state.open ? "true" : "false") +
         " commands=" +
         std::to_string(mount.catalog.commands.size()) +
         " hits=" + std::to_string(mount.state.hits.size()) +
         " selected=" + std::to_string(mount.state.selected) +
         " shortcuts=" + std::to_string(audit.table_size) +
         " primary=" + cp114::kPrimaryChord +
         " primary_holder=" +
         (audit.primary_holder.empty() ? std::string("none")
                                       : audit.primary_holder) +
         " alias=" + cp114::kAliasChord +
         " alias_holder=" +
         (audit.alias_holder.empty() ? std::string("none")
                                     : audit.alias_holder) +
         " alias_registered=" +
         (audit.alias_registered ? "true" : "false") +
         " authored_zh_in_atlas=true"
         " real_window=NOT_VERIFIED"
         " real_click=NOT_VERIFIED"
         " real_key=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED";
}

// ---- Overlay render -------------------------------
struct OverlayProbe115 {
  std::string error;
  cp114::PaletteProbe114 body;
  float x0 = 0.0f;
  float y0 = 0.0f;
  float x1 = 0.0f;
  float y1 = 0.0f;
  bool centered = false;
  bool search_focused = false;
  std::string clicked_command;
  bool ok() const { return error.empty(); }
};

// Centered floating overlay inside an
// already-begun ImGui frame. Search box is a
// real InputText bound to the mount buffer
// (edits route through set_query114; a refused
// edit restores the buffer and names the
// refusal). Row click executes the row. Draws
// nothing and returns "" while closed.
inline std::string render_overlay115(
    Mount115* mount,
    const settings110::EditorSettings110& settings,
    cp114::Backends114* backends, OverlayProbe115* probe,
    int max_rows = 14) {
  OverlayProbe115 local;
  OverlayProbe115& out = probe != nullptr ? *probe : local;
  out = OverlayProbe115();
  if (mount == nullptr) {
    out.error = detail::err("NullTarget", "render_overlay115");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_overlay115");
    return out.error;
  }
  mount->rows.clear();
  if (!mount->state.open) return "";
  if (!mount->catalog_valid || !mount->catalog.ok()) {
    out.error = detail::err("CatalogRefused",
                            mount->catalog.error);
    return out.error;
  }
  if (max_rows < 1 || max_rows > 64) {
    out.error = detail::err(
        "MaxRowsRefused",
        "max_rows=" + std::to_string(max_rows));
    return out.error;
  }
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  const float width =
      std::min(760.0f, display.x * 0.62f);
  const int shown_rows = std::min(
      max_rows, static_cast<int>(mount->state.hits.size()));
  const float height = std::min(
      display.y * 0.72f,
      150.0f + 22.0f * static_cast<float>(
                           std::max(shown_rows, 1)));
  const float x = (display.x - width) * 0.5f;
  const float y = display.y * 0.10f;
  ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(width, height),
                           ImGuiCond_Always);
  const ImGuiWindowFlags flags =
      ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
      ImGuiWindowFlags_NoCollapse |
      ImGuiWindowFlags_NoTitleBar |
      ImGuiWindowFlags_NoSavedSettings;
  const bool zh =
      settings.language.current == i18n106::Language::ZhCn;
  ImGui::Begin("CommandPalette###cmdpalette115", nullptr,
               flags);
  mount->overlay_x0 = ImGui::GetWindowPos().x;
  mount->overlay_y0 = ImGui::GetWindowPos().y;
  mount->overlay_x1 = mount->overlay_x0 + width;
  mount->overlay_y1 = mount->overlay_y0 + height;
  out.x0 = mount->overlay_x0;
  out.y0 = mount->overlay_y0;
  out.x1 = mount->overlay_x1;
  out.y1 = mount->overlay_y1;
  out.centered =
      std::abs((out.x0 + out.x1) * 0.5f - display.x * 0.5f) <
      1.0f;

  ImGui::TextUnformatted(zh ? "命令面板" : "Command Palette");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "%s / %s  %s=%d", cp114::kPrimaryChord,
      cp114::kAliasChord, zh ? "结果" : "hits",
      static_cast<int>(mount->state.total_matches));
  if (mount->state.query != mount->synced_query)
    detail::sync_buffer115(mount);
  if (mount->focus_search) {
    ImGui::SetKeyboardFocusHere();
    mount->focus_search = false;
  }
  ImGui::SetNextItemWidth(-1.0f);
  const bool edited = ImGui::InputTextWithHint(
      "##cmdpalette115_query",
      zh ? "输入命令搜索" : "Type a command...",
      mount->query_buffer, sizeof(mount->query_buffer));
  out.search_focused = ImGui::IsItemActive();
  out.body.search_x0 = ImGui::GetItemRectMin().x;
  out.body.search_y0 = ImGui::GetItemRectMin().y;
  out.body.search_x1 = ImGui::GetItemRectMax().x;
  out.body.search_y1 = ImGui::GetItemRectMax().y;
  if (edited) {
    const std::string error = cp114::set_query114(
        &mount->state, mount->catalog, mount->query_buffer);
    if (!error.empty()) {
      mount->status = error;
      detail::sync_buffer115(mount);
    } else {
      mount->synced_query = mount->state.query;
    }
  }
  ImGui::Separator();
  const int rows = std::min(
      max_rows, static_cast<int>(mount->state.hits.size()));
  int first = 0;
  if (mount->state.selected >= rows)
    first = mount->state.selected - rows + 1;
  int clicked = -1;
  for (int i = 0; i < rows; ++i) {
    const int index = first + i;
    const cp114::ScoredCommand114& hit =
        mount->state.hits[static_cast<std::size_t>(index)];
    const cp114::Command114* command =
        mount->catalog.find(hit.command_id);
    if (command == nullptr) continue;
    const std::string title =
        (zh && !command->title_zh.empty()) ? command->title_zh
                                           : command->title_en;
    const char* kind_tag =
        cp114::command_kind_name(command->kind);
    if (zh) {
      kind_tag = command->kind == cp114::CommandKind::Action
                     ? "动作"
                     : command->kind == cp114::CommandKind::Panel
                           ? "面板"
                           : "设置";
    }
    const std::string label =
        std::string("[") + kind_tag + "] " + title +
        "###cmdpalette115_" + std::to_string(index);
    const bool selected = index == mount->state.selected;
    if (ImGui::Selectable(label.c_str(), selected))
      clicked = index;
    RowRect115 rect;
    rect.index = index;
    rect.command_id = hit.command_id;
    rect.x0 = ImGui::GetItemRectMin().x;
    rect.y0 = ImGui::GetItemRectMin().y;
    rect.x1 = ImGui::GetItemRectMax().x;
    rect.y1 = ImGui::GetItemRectMax().y;
    mount->rows.push_back(rect);
    if (selected) {
      ++out.body.highlighted_rows;
      out.body.selected_row = index;
      out.body.selected_x0 = rect.x0;
      out.body.selected_y0 = rect.y0;
      out.body.selected_x1 = rect.x1;
      out.body.selected_y1 = rect.y1;
    }
    if (!command->detail.empty()) {
      ImGui::SameLine();
      const char* detail = command->detail.c_str();
      if (zh && command->detail == "current")
        detail = "当前";
      ImGui::TextDisabled("%s", detail);
    }
    ++out.body.rows_drawn;
  }
  if (mount->state.hits.empty())
    ImGui::TextDisabled(zh ? "无匹配命令"
                           : "no matching command");
  ImGui::Separator();
  ImGui::TextDisabled(
      zh ? "上下移动（循环）  回车运行  Esc 关闭"
         : "Up/Down move (wrap)  Enter run  Esc close");
  if (!mount->state.last_error.empty())
    ImGui::TextWrapped("%s %s", zh ? "已拒绝：" : "refused:",
                       mount->state.last_error.c_str());
  else if (!mount->status.empty())
    ImGui::TextWrapped("%s", mount->status.c_str());
  ImGui::End();
  mount->probe = out.body;
  if (clicked >= 0) {
    out.clicked_command =
        mount->state.hits[static_cast<std::size_t>(clicked)]
            .command_id;
    const RouteResult115 routed =
        execute_row115(mount, clicked, backends);
    if (!routed.ok() && routed.action != "refused_open")
      out.error = routed.error;
  }
  return out.error;
}

// ---- Whole-window evidence frame ------------------
struct WholeWindowProbe115 {
  std::string error;
  int menu_labels = 0;
  int panel_titles = 0;
  OverlayProbe115 overlay;
  bool ok() const { return error.empty(); }
};

// One whole-editor-window frame inside an
// already-begun ImGui frame (UiContext for zh):
// localized menu bar, left panel-title column,
// viewport + inspector windows, status bar, and
// the real palette overlay centered on top.
// Mirrors the editor chrome for evidence; not
// EditorApp::frame (needs an RHI device). Real
// window / click / key / GPU NOT_VERIFIED.
inline std::string render_whole_window115(
    Mount115* mount,
    const settings110::EditorSettings110& settings,
    const settings111::LocalizedCopy111& copy,
    cp114::Backends114* backends, WholeWindowProbe115* probe) {
  WholeWindowProbe115 local;
  WholeWindowProbe115& out = probe != nullptr ? *probe : local;
  out = WholeWindowProbe115();
  if (mount == nullptr) {
    out.error =
        detail::err("NullTarget", "render_whole_window115");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_whole_window115");
    return out.error;
  }
  if (!copy.ok()) {
    out.error = copy.error;
    return out.error;
  }
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  if (ImGui::BeginMainMenuBar()) {
    for (const char* key : settings111::kEvidenceMenuKeys) {
      const std::string label = copy.label(key);
      if (ImGui::BeginMenu(label.c_str())) ImGui::EndMenu();
      ++out.menu_labels;
    }
    ImGui::Separator();
    ImGui::TextDisabled("%s / %s", cp114::kPrimaryChord,
                        cp114::kAliasChord);
    ImGui::EndMainMenuBar();
  }
  const float menu_height = ImGui::GetFrameHeight();
  const float status_height = ImGui::GetFrameHeight();
  const float body_height =
      display.y - menu_height - status_height;
  const float left_width = 280.0f;
  const float right_width = 300.0f;
  const ImGuiWindowFlags panel_flags =
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoCollapse |
      ImGuiWindowFlags_NoSavedSettings;

  ImGui::SetNextWindowPos(ImVec2(0.0f, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(left_width, body_height),
                           ImGuiCond_Always);
  if (ImGui::Begin("Hierarchy###outliner_drag", nullptr,
                   panel_flags)) {
    for (const char* id : settings111::kEvidencePanelIds) {
      ImGui::TextUnformatted(copy.panel_title(id).c_str());
      ++out.panel_titles;
    }
  }
  ImGui::End();

  ImGui::SetNextWindowPos(ImVec2(left_width, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(display.x - left_width - right_width, body_height),
      ImGuiCond_Always);
  if (ImGui::Begin("Viewport###viewport_panel", nullptr,
                   panel_flags)) {
    ImGui::TextDisabled("Viewport");
    ImGui::Dummy(ImVec2(display.x - left_width - right_width -
                            32.0f,
                        body_height * 0.6f));
  }
  ImGui::End();

  ImGui::SetNextWindowPos(
      ImVec2(display.x - right_width, menu_height),
      ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(right_width, body_height),
                           ImGuiCond_Always);
  if (ImGui::Begin("Inspector###details_extract", nullptr,
                   panel_flags)) {
    ImGui::TextUnformatted(
        copy.panel_title("details_extract").c_str());
    ImGui::TextDisabled("theme=%s language=%s dpi_milli=%d",
                        theme108::theme_id_name(
                            settings.theme.current),
                        i18n106::language_tag(
                            settings.language.current),
                        settings.dpi_milli);
  }
  ImGui::End();

  ImGui::SetNextWindowPos(
      ImVec2(0.0f, display.y - status_height),
      ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(display.x, status_height),
                           ImGuiCond_Always);
  const ImGuiWindowFlags status_flags =
      panel_flags | ImGuiWindowFlags_NoTitleBar;
  if (ImGui::Begin("Status###status115", nullptr,
                   status_flags)) {
    ImGui::TextUnformatted(
        mount->status.empty() ? "Ready" : mount->status.c_str());
  }
  ImGui::End();

  out.error = render_overlay115(mount, settings, backends,
                                &out.overlay);
  return out.error;
}

}  // namespace wf::editor::cmdpalette115
