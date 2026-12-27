#pragma once

// Shuttleforge editor step 25 (seventy-sixth cut B
// group, 2026-12-26): first batch of real ImGui
// rendering for five registry panels that were
// data-layer stubs in the seventy-fifth cut. The
// five, by registry id (UE-style panel name in
// parentheses), each drawn from its existing data
// layer, never from invented rows:
//
//   selection_details (Outliner)  -- shell outliner
//     rows over panels::outliner_from_document nodes
//     (editor_panels_data.h) with the selection54
//     selection state shown and click-to-select.
//   details_writeback (Details)   -- selection54
//     DetailsRefresh rows (single / multi <mixed> /
//     stale refusals by name) plus the editor
//     command stack undo/redo availability.
//   content_import (Content Browser) -- shell
//     browse_content over panels::content_merged
//     entries: breadcrumb, subfolders, kind filter,
//     search, registered state.
//   console_log (Console)         -- console58
//     ConsoleLog ring: level/search filter, coloured
//     rows, dropped/rejected counts, clear.
//   sequencer (Sequencer)         -- sequencer56
//     SequencerPanel: transport (play/pause/stop/
//     seek/loop/rate through the panel API), track
//     rows with mute/lock, clip bars, key/event
//     markers and the playhead line drawn with the
//     window draw list.
//
// Window titles stay the window75 titles
// ("Title###panel_id") so the docking seed tab
// assignment still lands; the UE-style name is the
// in-window heading. With these five, implemented
// panels are 5 (window75) + 5 = 10 of 65 and the
// remaining data-layer stubs are 55; stub_panels76
// below is the stub set EditorApp still submits as
// labelled stubs. Caliber: kRealWindowVerified
// stays false -- the VM has no DISPLAY, real-window
// GUI rendering is NOT_VERIFIED. What is verified
// headless (tests/test_editor76.cpp) is that each
// draw function submits real ImGui vertices/draw
// commands for real data-layer rows in a headless
// ImGui context. A3 is not authorized and no
// AiPolicy is widened here. Header-only; the
// vendored ImGui is the docking branch (1.91.9b).

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_assetextract138.h"
#include "weftforge/editor/editor_assetrefs137.h"
#include "weftforge/editor/editor_console_log58.h"
#include "weftforge/editor/editor_curve141.h"
#include "weftforge/editor/editor_curvebind142.h"
#include "weftforge/editor/editor_selection_details54.h"
#include "weftforge/editor/editor_sequencer_panel56.h"
#include "weftforge/editor/editor_shell.h"
#include "weftforge/editor/editor_window75.h"

namespace wf::editor::panels76 {

namespace reg = registry73;
namespace win = window75;

inline constexpr bool kRealWindowVerified = false;

// ---- Rendered-panel registry -----------------------
struct RenderedPanel {
  const char* panel_id;
  const char* panel_name;  // UE-style name
  const char* data_header;
};

inline constexpr RenderedPanel kRenderedPanels[] = {
    {"selection_details", "Outliner",
     "editor_selection_details54.h"},
    {"details_writeback", "Details",
     "editor_details_writeback55.h"},
    {"content_import", "Content Browser",
     "editor_content_import55.h"},
    {"console_log", "Console", "editor_console_log58.h"},
    {"sequencer", "Sequencer",
     "editor_sequencer_panel56.h"}};

inline constexpr std::size_t kRenderedCount =
    sizeof(kRenderedPanels) / sizeof(kRenderedPanels[0]);

// Implemented total after this batch: the five
// window75 windows plus these five.
inline constexpr std::size_t kImplementedTotal =
    win::kImplementedCount + kRenderedCount;

inline const RenderedPanel* find_rendered(
    const std::string& panel_id) {
  for (const RenderedPanel& panel : kRenderedPanels)
    if (panel_id == panel.panel_id) return &panel;
  return nullptr;
}

inline bool is_rendered76(const std::string& panel_id) {
  return find_rendered(panel_id) != nullptr;
}

// "" when every rendered id exists in the registry
// and none collides with a window75 implemented
// window (which would double-submit a panel).
inline std::string validate_rendered(
    const reg::PanelRegistry& registry) {
  const std::string registry_error =
      reg::validate_registry(registry);
  if (!registry_error.empty()) return registry_error;
  for (const RenderedPanel& panel : kRenderedPanels) {
    if (reg::find_panel(registry, panel.panel_id) == nullptr)
      return std::string("Panels76UnknownPanelRefused:id=") +
             panel.panel_id;
    if (win::is_implemented(panel.panel_id))
      return std::string("Panels76AlreadyImplemented:id=") +
             panel.panel_id;
  }
  return "";
}

// Data-layer stubs remaining after this batch:
// registry panels with no real window at all.
inline std::size_t stub_remaining_count(
    const reg::PanelRegistry& registry) {
  if (registry.panels.size() <= kImplementedTotal) return 0;
  return registry.panels.size() - kImplementedTotal;
}

// Visible panels EditorApp still submits as labelled
// data-layer stubs (window75 stub set minus the five
// rendered here), in registry sorted order.
inline std::vector<reg::PanelEntry> stub_panels76(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       win::stub_panels(registry, visibility))
    if (!is_rendered76(entry.panel_id)) out.push_back(entry);
  return out;
}

// Visible panels drawn by this header, registry
// sorted order.
inline std::vector<reg::PanelEntry> rendered_visible(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       reg::sorted_panels(registry))
    if (win::is_visible(visibility, entry.panel_id) &&
        is_rendered76(entry.panel_id))
      out.push_back(entry);
  return out;
}

inline std::string describe_panels76(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  return "EditorPanels76 panels=" +
         std::to_string(registry.panels.size()) +
         " implemented=" + std::to_string(kImplementedTotal) +
         " rendered76=" + std::to_string(kRenderedCount) +
         " stubs_remaining=" +
         std::to_string(stub_remaining_count(registry)) +
         " stubs_shown=" +
         std::to_string(
             stub_panels76(registry, visibility).size()) +
         " rendered_shown=" +
         std::to_string(
             rendered_visible(registry, visibility).size()) +
         " window_open=false"
         " real_window=NOT_VERIFIED";
}

// ---- Draw result -----------------------------------
// open=false means the user closed the window this
// frame (caller hides the panel). visible=false
// means Begin returned false (collapsed/clipped):
// nothing was drawn and rows_shown stays 0.
struct DrawResult {
  bool open = true;
  bool visible = false;
  std::size_t rows_shown = 0;
  std::string error;
  // 141st cut: curve editor section probe, filled
  // by draw_sequencer (section of that panel,
  // registry stays 68).
  curve141::Probe141 curve141_probe;
  // 142nd cut: curve channel binding section
  // probe, filled by draw_sequencer (section of
  // that panel, registry stays 68).
  curvebind142::Probe142 curvebind142_probe;
};

// ---- Outliner (selection_details) ------------------
struct OutlinerState {
  char filter[64] = {};
  std::set<std::uint64_t> expanded;
  bool expand_initialized = false;
};

struct OutlinerResult {
  DrawResult draw;
  std::uint64_t clicked_id = 0;  // 0 = no click
};

// Tree over shell::build_outliner_rows: filter keeps
// matches plus ancestors, hidden/locked are marked,
// the selection54 selection is highlighted and a row
// click reports the node id for the caller to apply
// through its own selection path.
inline OutlinerResult draw_outliner(
    const char* window_title, OutlinerState* state,
    const std::vector<shell::OutlinerNode>& nodes,
    const std::set<std::uint64_t>& selection) {
  OutlinerResult result;
  if (state == nullptr) {
    result.draw.error = "Panels76NullRefused:outliner_state";
    return result;
  }
  if (!state->expand_initialized) {
    for (const shell::OutlinerNode& node : nodes)
      if (node.parent != 0) state->expanded.insert(node.parent);
    state->expand_initialized = true;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Outliner");
    ImGui::SameLine();
    ImGui::TextDisabled("(%zu objects, %zu selected)",
                        nodes.size(), selection.size());
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint("##outliner_filter", "Filter...",
                             state->filter,
                             sizeof(state->filter));
    if (ImGui::SmallButton("Expand All")) {
      for (const shell::OutlinerNode& node : nodes)
        state->expanded.insert(node.id);
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Collapse All"))
      state->expanded.clear();
    ImGui::Separator();
    const std::vector<shell::OutlinerRow> rows =
        shell::build_outliner_rows(nodes, state->expanded,
                                   selection, state->filter);
    std::map<std::uint64_t, const shell::OutlinerNode*> by_id;
    for (const shell::OutlinerNode& node : nodes)
      by_id[node.id] = &node;
    if (ImGui::BeginChild("##outliner_rows")) {
      for (const shell::OutlinerRow& row : rows) {
        const auto it = by_id.find(row.id);
        if (it == by_id.end()) continue;
        const shell::OutlinerNode& node = *it->second;
        ImGui::PushID(static_cast<int>(row.id & 0x7fffffffu));
        ImGui::Indent(static_cast<float>(row.depth) *
                      ImGui::GetTreeNodeToLabelSpacing());
        char label[256];
        std::snprintf(
            label, sizeof(label), "%s  [%s]%s%s",
            node.name.c_str(), node.kind.c_str(),
            node.hidden ? " (hidden)" : "",
            node.locked ? " (locked)" : "");
        ImGuiTreeNodeFlags flags =
            ImGuiTreeNodeFlags_OpenOnArrow |
            ImGuiTreeNodeFlags_SpanAvailWidth;
        if (!row.has_children)
          flags |= ImGuiTreeNodeFlags_Leaf |
                   ImGuiTreeNodeFlags_NoTreePushOnOpen;
        if (row.selected) flags |= ImGuiTreeNodeFlags_Selected;
        ImGui::SetNextItemOpen(row.expanded,
                               ImGuiCond_Always);
        const bool node_open =
            ImGui::TreeNodeEx(label, flags);
        if (ImGui::IsItemClicked() &&
            !ImGui::IsItemToggledOpen())
          result.clicked_id = row.id;
        if (row.has_children) {
          if (node_open)
            state->expanded.insert(row.id);
          else
            state->expanded.erase(row.id);
          if (node_open) ImGui::TreePop();
        }
        ImGui::Unindent(static_cast<float>(row.depth) *
                        ImGui::GetTreeNodeToLabelSpacing());
        ImGui::PopID();
        ++result.draw.rows_shown;
      }
      if (rows.empty())
        ImGui::TextDisabled(nodes.empty()
                                ? "No objects in document"
                                : "No objects match filter");
    }
    ImGui::EndChild();
  }
  ImGui::End();
  return result;
}

// ---- Details (details_writeback) -------------------
// Rows come from selection54::SelectionDetailsLink: a
// stale/mixed state is shown by name, never as fresh
// rows. Editing itself stays on the Inspector /
// writeback55 path; this panel is the read view with
// the command stack undo/redo availability beside it.
inline DrawResult draw_details(
    const char* window_title,
    const selection54::DetailsRefresh& refresh,
    bool can_undo, bool can_redo) {
  DrawResult result;
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.open = open;
  result.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Details");
    ImGui::SameLine();
    ImGui::TextDisabled("(undo %s / redo %s)",
                        can_undo ? "available" : "empty",
                        can_redo ? "available" : "empty");
    ImGui::Separator();
    if (!refresh.ok()) {
      ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                         "%s", refresh.error.c_str());
      ImGui::TextDisabled(
          "Rows withheld until the selection is refreshed");
    } else if (refresh.selected_count == 0) {
      ImGui::TextDisabled("Nothing selected");
    } else {
      ImGui::Text("%s", refresh.primary_name.c_str());
      ImGui::SameLine();
      ImGui::TextDisabled("(%zu selected%s)",
                          refresh.selected_count,
                          refresh.mixed_values
                              ? ", mixed values read-only"
                              : "");
      if (ImGui::BeginTable("##details_rows", 3,
                            ImGuiTableFlags_Borders |
                                ImGuiTableFlags_RowBg |
                                ImGuiTableFlags_ScrollY)) {
        ImGui::TableSetupColumn("Category");
        ImGui::TableSetupColumn("Field");
        ImGui::TableSetupColumn("Value");
        ImGui::TableHeadersRow();
        for (const shell::PropertyRow& row : refresh.rows) {
          ImGui::TableNextRow();
          ImGui::TableSetColumnIndex(0);
          ImGui::TextUnformatted(row.category.c_str());
          ImGui::TableSetColumnIndex(1);
          ImGui::TextUnformatted(row.name.c_str());
          ImGui::TableSetColumnIndex(2);
          if (row.value == selection54::kMixedValue)
            ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.4f, 1.0f),
                               "%s", row.value.c_str());
          else
            ImGui::TextUnformatted(row.value.c_str());
          if (!row.editable) {
            ImGui::SameLine();
            ImGui::TextDisabled("(read-only)");
          }
          ++result.rows_shown;
        }
        ImGui::EndTable();
      }
    }
  }
  ImGui::End();
  return result;
}

// ---- Content Browser (content_import) --------------
struct ContentState {
  char search[128] = {};
  std::string folder;   // "" = project root
  int kind_filter = 0;  // 0 = all, else AssetKind2 + 1
  // 137th cut: asset reference graph section
  // state (section of this panel, registry
  // stays 68). EditorApp syncs the node set
  // from the manifest each frame; edges are
  // recorded through the assetrefs137 API.
  assetrefs137::SectionState137 asset_refs;
  // 138th cut: asset edge extraction section
  // state (section of this panel, registry
  // stays 68). EditorApp extracts reference
  // edges from manifest material/scene/prefab
  // text files into the 137 graph on scan.
  assetextract138::SectionState138 asset_extract;
};

struct ContentResult {
  DrawResult draw;
  std::string clicked_path;  // "" = no click
  assetrefs137::SectionResult137 asset_refs;
  assetextract138::SectionResult138 asset_extract;
};

inline const char* content_kind_label(int kind_filter) {
  switch (kind_filter) {
    case 0: return "All kinds";
    case 1: return "Mesh";
    case 2: return "Material";
    case 3: return "Texture";
    case 4: return "Script";
    case 5: return "Scene";
    case 6: return "Audio";
    case 7: return "Other";
    default: return "?";
  }
}

// Breadcrumb + subfolder navigation over
// shell::content_folders, entries from
// shell::browse_content (folder-scoped unless a
// search is typed, kind filter, name sort). A row
// click reports the path; importing stays on the
// Asset Browser / import55 path.
inline ContentResult draw_content_browser(
    const char* window_title, ContentState* state,
    const std::vector<shell::ContentEntry>& entries) {
  ContentResult result;
  if (state == nullptr) {
    result.draw.error = "Panels76NullRefused:content_state";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    std::size_t registered = 0;
    for (const shell::ContentEntry& entry : entries)
      if (entry.registered) ++registered;
    ImGui::TextUnformatted("Content Browser");
    ImGui::SameLine();
    ImGui::TextDisabled("(%zu entries, %zu registered)",
                        entries.size(), registered);
    // Breadcrumb: root plus each ancestor folder.
    const std::vector<std::string> crumbs =
        shell::breadcrumb(state->folder);
    for (std::size_t i = 0; i < crumbs.size(); ++i) {
      if (i > 0) {
        ImGui::SameLine();
        ImGui::TextDisabled("/");
        ImGui::SameLine();
      }
      const std::string& crumb = crumbs[i];
      const char* label =
          crumb.empty()
              ? "Content"
              : crumb.c_str() +
                    (crumb.rfind('/') == std::string::npos
                         ? 0
                         : crumb.rfind('/') + 1);
      ImGui::PushID(static_cast<int>(i));
      if (ImGui::SmallButton(label)) state->folder = crumb;
      ImGui::PopID();
    }
    ImGui::SetNextItemWidth(-160.0f);
    ImGui::InputTextWithHint("##content_search", "Search...",
                             state->search,
                             sizeof(state->search));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(150.0f);
    if (ImGui::BeginCombo(
            "##content_kind",
            content_kind_label(state->kind_filter))) {
      for (int kind = 0; kind <= 7; ++kind) {
        if (ImGui::Selectable(content_kind_label(kind),
                              state->kind_filter == kind))
          state->kind_filter = kind;
      }
      ImGui::EndCombo();
    }
    ImGui::Separator();
    // Subfolders of the current folder (direct children
    // only), hidden while searching like UE.
    if (state->search[0] == '\0') {
      for (const std::string& folder :
           shell::content_folders(entries)) {
        if (folder.empty() || folder == state->folder)
          continue;
        if (shell::parent_folder(folder) != state->folder)
          continue;
        const std::size_t slash = folder.rfind('/');
        const char* leaf =
            folder.c_str() +
            (slash == std::string::npos ? 0 : slash + 1);
        char label[256];
        std::snprintf(label, sizeof(label), "[folder] %s",
                      leaf);
        if (ImGui::Selectable(label)) state->folder = folder;
        ++result.draw.rows_shown;
      }
    }
    std::optional<shell::AssetKind2> kind;
    if (state->kind_filter > 0)
      kind = static_cast<shell::AssetKind2>(
          state->kind_filter - 1);
    const std::vector<shell::ContentEntry> shown =
        shell::browse_content(entries, state->folder,
                              state->search, kind);
    if (ImGui::BeginTable("##content_rows", 4,
                          ImGuiTableFlags_Borders |
                              ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_ScrollY)) {
      ImGui::TableSetupColumn("Path");
      ImGui::TableSetupColumn("Kind");
      ImGui::TableSetupColumn("Size");
      ImGui::TableSetupColumn("Registered");
      ImGui::TableHeadersRow();
      for (const shell::ContentEntry& entry : shown) {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::PushID(entry.path.c_str());
        if (ImGui::Selectable(entry.path.c_str()))
          result.clicked_path = entry.path;
        ImGui::PopID();
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(
            shell::asset_kind_name(entry.kind));
        ImGui::TableSetColumnIndex(2);
        ImGui::Text("%llu B",
                    static_cast<unsigned long long>(
                        entry.size_bytes));
        ImGui::TableSetColumnIndex(3);
        ImGui::TextUnformatted(entry.registered ? "yes"
                                                : "no");
        ++result.draw.rows_shown;
      }
      ImGui::EndTable();
    }
    if (shown.empty())
      ImGui::TextDisabled(entries.empty()
                              ? "No content scanned yet"
                              : "Nothing in this folder/filter");
    // 137th cut: asset reference graph section
    // inside this panel (not a new panel).
    result.asset_refs =
        assetrefs137::render_section137(&state->asset_refs);
    // 138th cut: asset edge extraction section
    // inside this panel (not a new panel).
    result.asset_extract =
        assetextract138::render_section138(
            &state->asset_extract);
  }
  ImGui::End();
  return result;
}

// ---- Console (console_log) -------------------------
struct ConsoleState {
  char search[128] = {};
  int min_level = 0;  // LogLevel ordinal
  bool autoscroll = true;
};

inline ImVec4 console_level_color(LogLevel level) {
  switch (level) {
    case LogLevel::Trace: return ImVec4(0.55f, 0.55f, 0.55f, 1);
    case LogLevel::Debug: return ImVec4(0.65f, 0.75f, 0.9f, 1);
    case LogLevel::Info: return ImVec4(0.9f, 0.9f, 0.9f, 1);
    case LogLevel::Warn: return ImVec4(1.0f, 0.8f, 0.4f, 1);
    case LogLevel::Error: return ImVec4(1.0f, 0.45f, 0.4f, 1);
    case LogLevel::Fatal: return ImVec4(1.0f, 0.3f, 0.6f, 1);
  }
  return ImVec4(1, 1, 1, 1);
}

// Filtered view of the console58 ring. Entries were
// screened for sensitive markers on push, so drawing
// them cannot leak one; dropped/rejected counts stay
// visible. Clear empties the ring through its API.
inline DrawResult draw_console(const char* window_title,
                               ConsoleState* state,
                               console58::ConsoleLog* log) {
  DrawResult result;
  if (state == nullptr || log == nullptr) {
    result.error = "Panels76NullRefused:console";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.open = open;
  result.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Console");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu entries, %llu dropped, %llu rejected)",
        log->size(),
        static_cast<unsigned long long>(log->dropped_count()),
        static_cast<unsigned long long>(
            log->rejected_count()));
    ImGui::SetNextItemWidth(110.0f);
    if (ImGui::BeginCombo(
            "##console_level",
            console58::level_name(
                static_cast<LogLevel>(state->min_level)))) {
      for (int level = 0; level <= 5; ++level) {
        if (ImGui::Selectable(
                console58::level_name(
                    static_cast<LogLevel>(level)),
                state->min_level == level))
          state->min_level = level;
      }
      ImGui::EndCombo();
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-220.0f);
    ImGui::InputTextWithHint("##console_search", "Search...",
                             state->search,
                             sizeof(state->search));
    ImGui::SameLine();
    ImGui::Checkbox("Auto-scroll", &state->autoscroll);
    ImGui::SameLine();
    if (ImGui::SmallButton("Clear")) log->clear();
    ImGui::Separator();
    console58::ConsoleFilter filter;
    filter.min_level =
        static_cast<LogLevel>(state->min_level);
    filter.search = state->search;
    const std::vector<console58::LogEntry> rows =
        log->query(filter);
    // Draw at most the newest 1000 filtered rows; the
    // header count above stays the full filtered size.
    const std::size_t first =
        rows.size() > 1000 ? rows.size() - 1000 : 0;
    if (first > 0)
      ImGui::TextDisabled("(showing newest %zu of %zu)",
                          rows.size() - first, rows.size());
    if (ImGui::BeginChild("##console_rows")) {
      for (std::size_t i = first; i < rows.size(); ++i) {
        const console58::LogEntry& entry = rows[i];
        ImGui::TextColored(console_level_color(entry.level),
                           "[%s]", console58::level_name(
                                       entry.level));
        ImGui::SameLine();
        ImGui::Text("[%s] %s", entry.category.c_str(),
                    entry.message.c_str());
        ++result.rows_shown;
      }
      if (rows.empty())
        ImGui::TextDisabled(log->size() == 0
                                ? "No log entries yet"
                                : "No entries match filter");
      if (state->autoscroll &&
          ImGui::GetScrollY() >=
              ImGui::GetScrollMaxY() - 1.0f)
        ImGui::SetScrollHereY(1.0f);
    }
    ImGui::EndChild();
  }
  ImGui::End();
  return result;
}

// ---- Sequencer (sequencer) -------------------------
struct SequencerState {
  std::uint64_t selected_clip = 0;
  std::string last_error;
  // 141st cut: animation curve editor section
  // state (keys / tangents / easing presets),
  // drawn below the track rows.
  curve141::CurveState141 curve141 =
      curve141::make_default_state141();
  // 142nd cut: curve channel binding section
  // state (named curve library + clip channel
  // bindings), drawn below the curve editor.
  curvebind142::BindState142 curvebind142 =
      curvebind142::make_default_bind_state142();
};

// Transport through the sequencer56 API (refusals by
// name in last_error, shown in-window), then one row
// per track: mute/lock checkboxes, clip bars scaled
// to the duration, key markers (clip-local key time
// offset by clip start) and event spans, and the
// playhead line across every track row. No sequence
// is invented: an empty panel draws its empty state.
inline DrawResult draw_sequencer(const char* window_title,
                                 SequencerState* state,
                                 sequencer56::SequencerPanel* panel) {
  DrawResult result;
  if (state == nullptr || panel == nullptr) {
    result.error = "Panels76NullRefused:sequencer";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.open = open;
  result.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Sequencer");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu tracks, %zu clips, %.2fs @ %.0f fps)",
        panel->tracks().size(), panel->clips().size(),
        panel->duration_s(), panel->fps());
    if (ImGui::Button(panel->playing() ? "Pause" : "Play")) {
      state->last_error =
          panel->playing() ? panel->pause() : panel->play();
    }
    ImGui::SameLine();
    if (ImGui::Button("Stop"))
      state->last_error = panel->stop();
    ImGui::SameLine();
    bool loop = panel->loop();
    if (ImGui::Checkbox("Loop", &loop))
      state->last_error = panel->set_loop(loop);
    ImGui::SameLine();
    float rate = static_cast<float>(panel->rate());
    ImGui::SetNextItemWidth(120.0f);
    if (ImGui::SliderFloat("Rate", &rate, -8.0f, 8.0f,
                           "%.2fx")) {
      if (rate == 0.0f) rate = 0.25f;
      state->last_error = panel->set_rate(rate);
    }
    float playhead = static_cast<float>(panel->playhead_s());
    ImGui::SetNextItemWidth(-140.0f);
    if (ImGui::SliderFloat(
            "##sequencer_playhead", &playhead, 0.0f,
            static_cast<float>(panel->duration_s()),
            "%.2fs")) {
      const sequencer56::SeekResult seek =
          panel->seek(playhead);
      state->last_error = seek.error;
    }
    ImGui::SameLine();
    ImGui::Text("frame %lld / %lld",
                static_cast<long long>(panel->playhead_frame()),
                static_cast<long long>(std::llround(
                    panel->duration_s() * panel->fps())));
    if (panel->has_range())
      ImGui::TextDisabled("Work range %.2fs .. %.2fs",
                          panel->range_in_s(),
                          panel->range_out_s());
    if (!state->last_error.empty())
      ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                         "%s", state->last_error.c_str());
    ImGui::Separator();
    if (panel->tracks().empty()) {
      ImGui::TextDisabled(
          "No sequence loaded (no tracks); transport "
          "still drives the panel playhead");
    }
    const double duration =
        panel->duration_s() > 0.0 ? panel->duration_s() : 1.0;
    for (const sequencer56::PanelTrack& track :
         panel->tracks()) {
      ImGui::PushID(static_cast<int>(track.id & 0x7fffffffu));
      ImGui::Text("%s [%s]", track.name.c_str(),
                  sequencer56::track_kind_name(track.kind));
      ImGui::SameLine();
      bool muted = track.muted;
      if (ImGui::Checkbox("Mute", &muted))
        state->last_error =
            panel->set_track_muted(track.id, muted);
      ImGui::SameLine();
      bool locked = track.locked;
      if (ImGui::Checkbox("Lock", &locked))
        state->last_error =
            panel->set_track_locked(track.id, locked);
      // Timeline strip for this track.
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      const float width = ImGui::GetContentRegionAvail().x;
      const float height = ImGui::GetFrameHeight() * 1.4f;
      ImDrawList* draw = ImGui::GetWindowDrawList();
      draw->AddRectFilled(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(38, 40, 48, 255));
      const auto x_at = [&](double t) {
        return origin.x +
               width * static_cast<float>(
                           std::clamp(t / duration, 0.0, 1.0));
      };
      for (const sequencer56::PanelClip& clip :
           panel->clips()) {
        if (clip.track_id != track.id) continue;
        const float x0 = x_at(clip.clip.start_s);
        const float x1 = x_at(clip.clip.end_s);
        const bool selected =
            state->selected_clip == clip.id;
        draw->AddRectFilled(
            ImVec2(x0, origin.y + 2.0f),
            ImVec2(std::max(x1, x0 + 2.0f),
                   origin.y + height - 2.0f),
            track.muted ? IM_COL32(90, 90, 100, 255)
                        : IM_COL32(70, 110, 170, 255));
        if (selected)
          draw->AddRect(
              ImVec2(x0, origin.y + 2.0f),
              ImVec2(std::max(x1, x0 + 2.0f),
                     origin.y + height - 2.0f),
              IM_COL32(255, 210, 90, 255));
        if (x1 - x0 > 48.0f)
          draw->AddText(ImVec2(x0 + 4.0f, origin.y + 4.0f),
                        IM_COL32(235, 238, 245, 255),
                        clip.clip.name.c_str());
        for (const auto& [channel, keys] :
             clip.clip.channels) {
          (void)channel;
          for (const sequencer56::SeqKey& key : keys)
            draw->AddCircleFilled(
                ImVec2(x_at(clip.clip.start_s + key.t),
                       origin.y + height - 6.0f),
                3.0f, IM_COL32(255, 210, 90, 255));
        }
        for (const sequencer56::SeqEvent& event :
             clip.clip.events) {
          const float ex0 =
              x_at(clip.clip.start_s + event.t);
          const float ex1 = x_at(clip.clip.start_s + event.t +
                                 event.duration_s);
          draw->AddRectFilled(
              ImVec2(ex0, origin.y + height - 10.0f),
              ImVec2(std::max(ex1, ex0 + 2.0f),
                     origin.y + height - 3.0f),
              IM_COL32(120, 220, 160, 255));
        }
        ++result.rows_shown;
      }
      const float playhead_x = x_at(panel->playhead_s());
      draw->AddLine(ImVec2(playhead_x, origin.y),
                    ImVec2(playhead_x, origin.y + height),
                    IM_COL32(255, 90, 90, 255), 2.0f);
      ImGui::Dummy(ImVec2(width, height));
      ImGui::PopID();
    }
    // 141st cut: curve editor section (keyframe
    // tangents / weighted bezier handles / easing
    // presets) inside this Sequencer panel; not
    // registered, registry stays 68.
    const curve141::SectionResult141 curve_section =
        curve141::render_section141(
            &state->curve141, panel->playhead_s(),
            &result.curve141_probe);
    if (!curve_section.error.empty() &&
        state->last_error.empty())
      state->last_error = curve_section.error;
    // 142nd cut: curve channel binding section
    // (clip channel -> named curve141 curve,
    // playhead evaluation through curve141,
    // dangling references as named rows) inside
    // this Sequencer panel; not registered,
    // registry stays 68.
    const curvebind142::SectionResult142 bind_section =
        curvebind142::render_section142(
            &state->curvebind142, &state->curve141, panel,
            &result.curvebind142_probe);
    if (!bind_section.error.empty() &&
        state->last_error.empty())
      state->last_error = bind_section.error;
  }
  ImGui::End();
  return result;
}

// ---- Headless frame statistics ---------------------
// Vertex / index / draw-command counts of the last
// ImGui::Render() in the current context, so a
// headless frame can assert a panel really submitted
// geometry (not merely that Begin/End ran).
struct FrameStats {
  std::size_t draw_lists = 0;
  std::size_t draw_commands = 0;
  std::size_t vertices = 0;
  std::size_t indices = 0;
  bool window_open = false;
};

inline FrameStats collect_frame_stats() {
  FrameStats stats;
  const ImDrawData* data = ImGui::GetDrawData();
  if (data == nullptr) return stats;
  stats.draw_lists =
      static_cast<std::size_t>(data->CmdListsCount);
  stats.vertices =
      static_cast<std::size_t>(data->TotalVtxCount);
  stats.indices =
      static_cast<std::size_t>(data->TotalIdxCount);
  for (int i = 0; i < data->CmdListsCount; ++i)
    stats.draw_commands += static_cast<std::size_t>(
        data->CmdLists[i]->CmdBuffer.Size);
  return stats;
}

}  // namespace wf::editor::panels76
