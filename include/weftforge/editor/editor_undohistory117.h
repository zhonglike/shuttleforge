#pragma once

// Shuttleforge editor, 117th cut B group
// (2026-12-27): undo history panel registered as
// the 67th app-registry panel and mounted in
// EditorApp. The 116th cut shipped the data layer
// (editor_undohistory116.h: entry list / cursor /
// save point / retained branches / transactional
// jump-to) and named this mounting cut as its next
// step, following the 111th cut's settings
// precedent (historical registry stays, app
// registry grows on top):
//
//   1. Registry 66 -> 67. The historical
//      registry73 default stays the 65 panels of
//      cuts 51-72 and settings111's app registry
//      stays the 66 of the 111th cut (their
//      assertions, and the panels76-86 / whole87
//      batch records over them, remain true as
//      scoped); the app registry below registers
//      undo_history (cut 117, Tools) on top of the
//      66 through registry73::register_panel, so
//      EditorApp's registry, View menu, docking
//      seed and settings visibility all count 67.
//      The panel is hidden by default (the
//      window75 default visible set is unchanged)
//      and renders for real through the 116 body,
//      so labelled stubs stay 0 of 67.
//      registry73::kLastCut moves 111 -> 117 so
//      the entry validates.
//   2. i18n 112 -> 113 entries, 67 panel titles.
//      panel.undo_history ("Undo History" /
//      撤销历史) joins the app table; the table
//      still validates 1:1 against the app
//      registry (i18n106::validate_against_
//      sources is registry-size generic). The zh
//      body copy authored here merges into the
//      UiContext CJK atlas through
//      i18n106::authored_undohistory_zh_copy106
//      (editor_cjk112.h app_codepoints112), the
//      same route the palette copy took in the
//      115th cut; test_editor117 asserts every
//      drawn zh codepoint is in the merge set.
//   3. Command palette source grows with the
//      registry: the catalog over the 67-panel
//      registry carries panel:undo_history
//      (open/focus = set visible, zh
//      打开面板：撤销历史) for 112 commands over
//      the 114th cut's 111. EditorApp passes this
//      registry + table to the 115 mount.
//   4. EditorApp's live command timeline is the
//      116 model: execute() routes real Commands
//      through execute_command116 over the real
//      EditorDocument, undo/redo/jump-to are the
//      transactional 116 operations, the save
//      point and dirty state are the model's, and
//      a new edit after undo retains the redo
//      suffix as a marked branch instead of
//      clearing it. The shell History window and
//      the registry panel draw the same body over
//      the same model. Delete-selection groups
//      into one TransactionCommand entry.
//
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame itself
// needs an RHI device, so the whole-window
// evidence below mirrors the editor chrome around
// the real panel body (the 111th/115th cut
// pattern), it is not a captured EditorApp frame.
// Retained branches are not re-appliable and not
// persisted to disk; history capacity is a named
// refusal, not eviction. A3 is not authorised
// (a3_online_authorized=false); no claim of
// surpassing UE is made. Including this header
// needs the vendored ImGui include path; only
// .cpp files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_cmdpalette114.h"
#include "weftforge/editor/editor_i18n106.h"
#include "weftforge/editor/editor_registry73.h"
#include "weftforge/editor/editor_settings110.h"
#include "weftforge/editor/editor_settings111.h"
#include "weftforge/editor/editor_undohistory116.h"
#include "weftforge/editor/editor_window75.h"

namespace wf::editor::undohistory117 {

namespace uh116 = undohistory116;

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRegisteredAsPanel = true;
inline constexpr bool kBranchRetained = true;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;

inline constexpr const char* kUndoHistoryPanelId =
    uh116::kCandidatePanelId;  // "undo_history"
inline constexpr const char* kUndoHistoryPanelTitle =
    "Undo History";
inline constexpr const char* kUndoHistoryPanelTitleZh =
    "撤销历史";
inline constexpr std::size_t kHistoricalPanelCount = 65;
inline constexpr std::size_t kSettingsPanelCount = 66;
inline constexpr std::size_t kAppPanelCount = 67;
// EditorApp timeline capacity: far above the 116
// default so ordinary sessions never hit it; the
// refusal stays named, never eviction.
inline constexpr std::size_t kAppHistoryCapacity = 65536;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("UndoHistory117:") + name + ":" + ctx;
}
}  // namespace detail

// ---- App registry (67 panels) ---------------------
inline registry73::PanelEntry undo_history_panel_entry117() {
  registry73::PanelEntry entry;
  entry.panel_id = kUndoHistoryPanelId;
  entry.title = kUndoHistoryPanelTitle;
  entry.category = registry73::PanelCategory::Tools;
  entry.introduced_cut = 117;
  entry.header_file = "editor_undohistory117.h";
  entry.keywords =
      "undo redo history branch jump save point";
  return entry;
}

// The registry EditorApp runs: the 66-panel app
// registry of the 111th cut plus the undo history
// panel, registered through the transactional
// register_panel.
inline registry73::PanelRegistry app_registry117() {
  registry73::PanelRegistry registry =
      settings111::app_registry111();
  const std::string error = registry73::register_panel(
      &registry, undo_history_panel_entry117());
  if (!error.empty()) {
    // Deterministic construction cannot refuse;
    // keep the 66-panel registry rather than a
    // half-registered one if it ever does. The
    // count assertions in the tests name this.
    return settings111::app_registry111();
  }
  return registry;
}

inline bool is_undo_history_panel117(
    const std::string& panel_id) {
  return panel_id == kUndoHistoryPanelId;
}

// True when the panel has a real window: the 111
// rendered set (panels76-86 + window75 five +
// settings, 66 panels) plus the undo history
// panel rendered by this layer. Over the 67-panel
// app registry that is every panel, so labelled
// stubs stay 0.
inline bool is_rendered117(const std::string& panel_id) {
  return settings111::is_rendered111(panel_id) ||
         is_undo_history_panel117(panel_id);
}

inline std::size_t stub_remaining117(
    const registry73::PanelRegistry& registry) {
  std::size_t stubs = 0;
  for (const registry73::PanelEntry& entry : registry.panels)
    if (!is_rendered117(entry.panel_id)) ++stubs;
  return stubs;
}

// ---- App i18n table (113 entries) -----------------
inline i18n106::Table app_i18n_table117() {
  i18n106::Table table = settings111::app_i18n_table111();
  i18n106::Entry entry;
  entry.key = "panel.undo_history";
  entry.kind = i18n106::EntryKind::Panel;
  entry.en = kUndoHistoryPanelTitle;
  entry.zh = kUndoHistoryPanelTitleZh;
  table.entries.push_back(std::move(entry));
  return table;
}

// ---- Command palette catalog over 67 panels -------
inline cmdpalette114::Catalog114 catalog117(
    const settings110::EditorSettings110& settings) {
  return cmdpalette114::build_catalog114(
      app_registry117(), settings, app_i18n_table117());
}

inline cmdpalette114::Catalog114 default_catalog117() {
  return catalog117(settings111::default_app_settings111());
}

// ---- Localized panel copy -------------------------
// English copy is the 116 default with the current
// footer; zh copy is authored here and listed in
// i18n106::authored_undohistory_zh_copy106 for the
// CJK atlas merge (title/button glyphs already in
// the table set are covered by the same check).
inline uh116::Copy116 copy117(i18n106::Language language) {
  uh116::Copy116 copy;
  copy.footer =
      "panels=67 registered=true mounted=true "
      "real_window=NOT_VERIFIED";
  if (language != i18n106::Language::ZhCn) return copy;
  copy.header = kUndoHistoryPanelTitleZh;
  copy.undo_button = "撤销";
  copy.redo_button = "重做";
  copy.unsaved = "未保存的修改";
  copy.saved = "已保存";
  copy.initial_state = "(初始状态)";
  copy.saved_mark = "  --- 已保存 ---";
  copy.redo_mark = "  (重做)";
  copy.no_edits = "(暂无编辑)";
  copy.save_superseded = "(保存点已被分支取代)";
  copy.retained_header =
      "保留的分支 (%zu 个, %zu 条, 不可跳转)";
  copy.branch_mark = "分支";
  copy.retained_mark = "(保留)";
  copy.status_prefix = "状态: ";
  return copy;
}

// Every zh string this layer draws, for the atlas
// coverage check in the tests.
inline std::vector<std::string> drawn_zh_copy117() {
  const uh116::Copy116 copy = copy117(i18n106::Language::ZhCn);
  std::vector<std::string> out;
  out.push_back(kUndoHistoryPanelTitleZh);
  out.push_back(copy.header);
  out.push_back(copy.undo_button);
  out.push_back(copy.redo_button);
  out.push_back(copy.unsaved);
  out.push_back(copy.saved);
  out.push_back(copy.initial_state);
  out.push_back(copy.saved_mark);
  out.push_back(copy.redo_mark);
  out.push_back(copy.no_edits);
  out.push_back(copy.save_superseded);
  out.push_back(copy.retained_header);
  out.push_back(copy.branch_mark);
  out.push_back(copy.retained_mark);
  out.push_back(copy.status_prefix);
  return out;
}

inline std::string describe117(
    const uh116::History116& history,
    const registry73::PanelRegistry& registry =
        app_registry117()) {
  const uh116::View116 view = history.view();
  return "UndoHistory117 panels=" +
         std::to_string(registry.panels.size()) +
         " implemented=" +
         std::to_string(registry.panels.size() -
                        stub_remaining117(registry)) +
         " stubs=" +
         std::to_string(stub_remaining117(registry)) +
         " cursor=" + std::to_string(view.cursor) +
         " total=" + std::to_string(view.total) +
         " undo=" + std::to_string(view.undo_count) +
         " redo=" + std::to_string(view.redo_count) +
         " branches=" + std::to_string(view.branch_count) +
         " retained=" + std::to_string(view.retained_count) +
         " dirty=" + (view.dirty ? "true" : "false") +
         " save_superseded=" +
         (view.save_superseded ? "true" : "false") +
         " registered=true mounted=true"
         " real_window=NOT_VERIFIED"
         " real_click=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED"
         " a3_online_authorized=false";
}

// ---- Panel window (docked form) -------------------
// The window EditorApp submits when the undo
// history panel is visible: localized title over
// the stable ###undo_history id (dock seed matches
// the id), body from the 116 layer in the settings
// language. *open is the window close button; the
// caller folds a close back into visibility.
inline std::string render_history_window117(
    uh116::History116* history, uh116::Probe116* probe,
    const std::string& localized_title,
    i18n106::Language language, bool* open) {
  if (history == nullptr)
    return detail::err("NullTarget",
                       "render_history_window117");
  if (ImGui::GetCurrentContext() == nullptr)
    return detail::err("NoImGuiContextRefused",
                       "render_history_window117");
  const std::string title =
      (localized_title.empty()
           ? std::string(kUndoHistoryPanelTitle)
           : localized_title) +
      "###undo_history";
  std::string error;
  if (ImGui::Begin(title.c_str(), open,
                   ImGuiWindowFlags_NoCollapse)) {
    error = uh116::render_history_body116(history, probe,
                                          copy117(language));
  } else if (probe != nullptr) {
    *probe = uh116::Probe116();
  }
  ImGui::End();
  return error;
}

// ---- Whole-window evidence frame ------------------
// Panel titles drawn in the evidence frame's left
// column, in draw order (the new panel last).
inline constexpr const char* kEvidencePanelIds117[] = {
    "outliner_drag", "details_extract", "viewport_panel",
    "content_thumb", "script_vm",       "settings",
    "undo_history"};
inline constexpr const char* kEvidenceMenuKeys117[] = {
    "menu.file", "menu.edit", "menu.view"};

struct WholeWindowProbe117 {
  std::string error;
  int menu_labels = 0;
  int panel_titles = 0;
  std::size_t view_menu_items = 0;
  std::size_t dock_seed_entries = 0;
  uh116::Probe116 history;
  bool ok() const { return error.empty(); }
};

// One whole-editor-window frame inside an
// already-begun ImGui frame: localized menu bar
// (File / Edit / View + Panels count), left column
// of localized panel titles, and the undo history
// panel open on the right with its real body over
// the given timeline. This mirrors the editor
// chrome for evidence; it is not EditorApp::frame
// (which needs an RHI device). The caller applies
// the theme style and creates the context on the
// UiContext CJK atlas, so zh labels draw as real
// glyphs. Real window / real click / GPU
// NOT_VERIFIED.
inline std::string render_whole_window117(
    uh116::History116* history,
    const settings110::EditorSettings110& settings,
    const settings111::LocalizedCopy111& copy,
    WholeWindowProbe117* probe,
    const registry73::PanelRegistry& registry =
        app_registry117()) {
  WholeWindowProbe117 local;
  WholeWindowProbe117& out = probe != nullptr ? *probe : local;
  out = WholeWindowProbe117();
  if (history == nullptr) {
    out.error = detail::err("NullTarget",
                            "render_whole_window117");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_whole_window117");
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
    for (const char* key : kEvidenceMenuKeys117) {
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
  const float left_width = 300.0f;
  const float body_height = display.y - menu_height;

  ImGui::SetNextWindowPos(ImVec2(0.0f, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(left_width, body_height),
                           ImGuiCond_Always);
  const ImGuiWindowFlags panel_flags =
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoCollapse;
  if (ImGui::Begin("Panels###panels117", nullptr,
                   panel_flags)) {
    for (const char* id : kEvidencePanelIds117) {
      const std::string title = copy.panel_title(id);
      const bool is_undo = is_undo_history_panel117(id);
      ImGui::Text("%s%s", is_undo ? "> " : "  ",
                  title.c_str());
      ++out.panel_titles;
    }
    ImGui::Separator();
    ImGui::Text("panels=%zu stubs=%zu", out.view_menu_items,
                stub_remaining117(registry));
    ImGui::TextWrapped("%s",
                       describe117(*history, registry).c_str());
  }
  ImGui::End();

  ImGui::SetNextWindowPos(
      ImVec2(left_width, menu_height), ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(display.x - left_width, body_height),
      ImGuiCond_Always);
  bool open = true;
  const std::string error = render_history_window117(
      history, &out.history,
      copy.panel_title(kUndoHistoryPanelId),
      settings.language.current, &open);
  if (!error.empty()) {
    out.error = error;
    return out.error;
  }
  return "";
}

}  // namespace wf::editor::undohistory117
