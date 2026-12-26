#pragma once

// Shuttleforge editor step 34 (eighty-seventh cut B
// group, 2026-12-26): whole-window integration
// evidence over the finished 65-panel registry
// (implemented 65/65, stubs 0 after panels76-86).
// Three wirings that were still data-layer only:
//
//   1. Default-layout core panel combination drawn
//      as one full headless ImGui frame in the UE
//      arrangement (menu bar / toolbar on top,
//      Viewport centre, Outliner + Details right
//      column, Content Browser + AICL + Console
//      bottom row, status bar), reusing the exact
//      draw functions EditorApp dispatches to
//      (panels76 draw_outliner / draw_details /
//      draw_content_browser / draw_console,
//      panels81 draw_script_vm_section inside the
//      AICL window as in EditorApp::build_aicl_panel,
//      panels86 draw_viewport_scene_wiring for the
//      centre viewport) at rects solved by
//      editor_shell::ue_default_layout +
//      solve_layout. The frame is software-
//      rasterized from ImDrawData (vertex colour x
//      font-atlas alpha, per-command clip rect,
//      alpha blend over the editor clear colour) so
//      PNG evidence exists without a display.
//   2. Shortcut dispatch wiring: the 29-entry
//      shortcuts73 table resolved by chord+context
//      into the actions54 action registry and
//      executed through its registered callbacks.
//      Reserved OS chords (Alt+F4, Ctrl+Alt+Delete,
//      Super+L, Ctrl+Shift+Escape) and chord
//      conflicts are refused by name.
//   3. Panel visibility persistence over all 65
//      registry panels: deterministic serialize /
//      strict transactional parse round-trip, the
//      default visible set identical to window75.
//
// Caliber, in plain fields: kRealWindowVerified
// stays false -- the VM has no DISPLAY, real-window
// GUI rendering is NOT_VERIFIED and the PNG is a
// headless software raster of ImGui draw data, not
// a real-machine screenshot. dispatched=true means
// only that a registered data-layer callback ran;
// os_global_hotkey=false and real_key_listening=
// false, nothing here hooks OS keys. The centre
// viewport is the viewport53 wiring panel
// (software_vulkan_llvmpipe label, real GPU
// NOT_VERIFIED), not EditorApp's device-backed
// viewport image. A3 stays unauthorized and no
// AiPolicy is widened. Header-only.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_actions54.h"
#include "weftforge/editor/editor_panels86.h"
#include "weftforge/editor/editor_shell.h"
#include "weftforge/editor/editor_shortcuts73.h"
#include "weftforge/editor/editor_window75.h"

namespace wf::editor::whole87 {

namespace reg = registry73;
namespace win = window75;

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kA3OnlineAuthorized =
    panels86::kA3OnlineAuthorized;
inline constexpr bool kAiPolicyWidened =
    panels86::kAiPolicyWidened;
inline constexpr std::size_t kExpectedPanels = 65;
inline constexpr std::size_t kImplementedTotal =
    panels86::kImplementedTotal;
inline constexpr std::size_t kStubRemaining = 0;
inline constexpr std::size_t kExpectedShortcuts = 29;

// ---- Registry in place -----------------------------
// The 65-panel registry assertion the whole-window
// frame stands on: 65 panels, every panel rendered
// for real exactly once across window75 +
// panels76-86, no stub left.
inline std::string validate_registry87(
    const reg::PanelRegistry& registry) {
  const std::string error = reg::validate_registry(registry);
  if (!error.empty()) return error;
  if (registry.panels.size() != kExpectedPanels)
    return "Whole87RegistryCountRefused:panels=" +
           std::to_string(registry.panels.size()) +
           ":expected=" + std::to_string(kExpectedPanels);
  const std::string rendered_error =
      panels86::validate_rendered(registry);
  if (!rendered_error.empty()) return rendered_error;
  if (kImplementedTotal != kExpectedPanels ||
      panels86::stub_remaining_count(registry) != 0)
    return "Whole87StubRemainingRefused:implemented=" +
           std::to_string(kImplementedTotal) +
           ":stubs=" +
           std::to_string(
               panels86::stub_remaining_count(registry));
  for (const reg::PanelEntry& entry : registry.panels) {
    if (!panels86::is_rendered_any(entry.panel_id) ||
        panels86::rendered_claim_count(entry.panel_id) != 1)
      return "Whole87PanelClaimRefused:id=" + entry.panel_id +
             ":claims=" +
             std::to_string(
                 panels86::rendered_claim_count(entry.panel_id));
  }
  return "";
}

// ---- Core panel combination ------------------------
// Registry ids the default-layout whole-window frame
// submits, in draw order. Each maps to the same
// draw call EditorApp's dispatch makes for it.
struct CorePanel {
  const char* panel_id;
  const char* slot;  // UE arrangement slot
};
inline constexpr CorePanel kCorePanels[] = {
    {"viewport_scene", "center"},
    {"selection_details", "right_top"},     // Outliner
    {"details_writeback", "right_bottom"},  // Details
    {"content_import", "bottom_left"},      // Content Browser
    {"script_vm", "bottom_middle"},         // AICL
    {"console_log", "bottom_right"},        // Console
};
inline constexpr std::size_t kCorePanelCount =
    sizeof(kCorePanels) / sizeof(kCorePanels[0]);

inline bool is_core_panel(const std::string& panel_id) {
  for (const CorePanel& panel : kCorePanels)
    if (panel_id == panel.panel_id) return true;
  return false;
}

// Visibility state of the evidence frame: exactly
// the core combination. (The window75 default
// visible set is a different, separately persisted
// state; see serialize_panel_visibility below.)
inline win::PanelVisibility core_visibility() {
  win::PanelVisibility visibility;
  for (const CorePanel& panel : kCorePanels)
    visibility.visible_ids.push_back(panel.panel_id);
  std::sort(visibility.visible_ids.begin(),
            visibility.visible_ids.end());
  visibility.window_open = false;
  return visibility;
}

// ---- Whole-window layout ---------------------------
// Rects from editor_shell::ue_default_layout solved
// by solve_layout; the bottom row (Content Browser
// + AICL in the shell model) is subdivided into
// Content Browser / AICL / Console (44/28/28)
// inside the solved bottom-row union.
struct WholeLayout {
  std::string error;
  float width = 0.0f;
  float height = 0.0f;
  shell::Rect menu;
  shell::Rect toolbar;
  shell::Rect viewport;
  shell::Rect outliner;
  shell::Rect details;
  shell::Rect content;
  shell::Rect aicl;
  shell::Rect console;
  shell::Rect status;
  bool window_open = false;
  bool ok() const { return error.empty(); }
};

inline WholeLayout solve_whole_layout(float width, float height) {
  WholeLayout layout;
  layout.width = width;
  layout.height = height;
  const shell::DockLayout dock = shell::ue_default_layout();
  // Zone contract of the UE arrangement, asserted
  // against the shell model rather than assumed.
  const auto zone_is = [&dock](shell::PanelId id,
                               shell::DockZone zone) {
    const shell::PanelDesc* desc = dock.find(id);
    return desc != nullptr && desc->visible &&
           desc->zone == zone;
  };
  if (!zone_is(shell::PanelId::MenuBar, shell::DockZone::Top) ||
      !zone_is(shell::PanelId::Toolbar, shell::DockZone::Top) ||
      !zone_is(shell::PanelId::Viewport,
               shell::DockZone::Center) ||
      !zone_is(shell::PanelId::Outliner,
               shell::DockZone::Right) ||
      !zone_is(shell::PanelId::Details,
               shell::DockZone::Right) ||
      !zone_is(shell::PanelId::ContentBrowser,
               shell::DockZone::Bottom) ||
      !zone_is(shell::PanelId::AiclPanel,
               shell::DockZone::Bottom) ||
      !zone_is(shell::PanelId::StatusBar,
               shell::DockZone::Bottom)) {
    layout.error = "Whole87LayoutZoneRefused:ue_default_layout";
    return layout;
  }
  const shell::LayoutResult solved =
      shell::solve_layout(dock, width, height);
  if (!solved.ok()) {
    layout.error = "Whole87LayoutSolveRefused:";
    for (std::size_t i = 0; i < solved.errors.size(); ++i) {
      if (i > 0) layout.error += ",";
      layout.error += solved.errors[i];
    }
    return layout;
  }
  const auto rect_of = [&solved](shell::PanelId id) {
    const auto it = solved.rects.find(id);
    return it == solved.rects.end() ? shell::Rect{} : it->second;
  };
  layout.menu = rect_of(shell::PanelId::MenuBar);
  layout.toolbar = rect_of(shell::PanelId::Toolbar);
  layout.viewport = rect_of(shell::PanelId::Viewport);
  layout.outliner = rect_of(shell::PanelId::Outliner);
  layout.details = rect_of(shell::PanelId::Details);
  layout.status = rect_of(shell::PanelId::StatusBar);
  const shell::Rect bottom_content =
      rect_of(shell::PanelId::ContentBrowser);
  const shell::Rect bottom_aicl =
      rect_of(shell::PanelId::AiclPanel);
  const float bottom_x =
      std::min(bottom_content.x, bottom_aicl.x);
  const float bottom_right =
      std::max(bottom_content.right(), bottom_aicl.right());
  const float bottom_w = bottom_right - bottom_x;
  const float bottom_y = bottom_content.y;
  const float bottom_h = bottom_content.h;
  layout.content = {bottom_x, bottom_y, bottom_w * 0.44f,
                    bottom_h};
  layout.aicl = {bottom_x + bottom_w * 0.44f, bottom_y,
                 bottom_w * 0.28f, bottom_h};
  layout.console = {bottom_x + bottom_w * 0.72f, bottom_y,
                    bottom_w * 0.28f, bottom_h};
  // No two placed rects overlap and all sit inside
  // the window; the viewport is the largest panel.
  const shell::Rect rects[] = {layout.menu,     layout.toolbar,
                               layout.viewport, layout.outliner,
                               layout.details,  layout.content,
                               layout.aicl,     layout.console,
                               layout.status};
  for (const shell::Rect& rect : rects) {
    if (rect.w <= 0.0f || rect.h <= 0.0f || rect.x < 0.0f ||
        rect.y < 0.0f || rect.right() > width + 0.5f ||
        rect.bottom() > height + 0.5f) {
      layout.error = "Whole87LayoutRectRefused:outside_window";
      return layout;
    }
  }
  for (std::size_t i = 0; i < sizeof(rects) / sizeof(rects[0]);
       ++i)
    for (std::size_t j = i + 1;
         j < sizeof(rects) / sizeof(rects[0]); ++j)
      if (rects[i].overlaps(rects[j])) {
        layout.error = "Whole87LayoutRectRefused:overlap";
        return layout;
      }
  if (layout.viewport.area() <= layout.outliner.area() ||
      layout.viewport.area() <= layout.content.area()) {
    layout.error = "Whole87LayoutRectRefused:viewport_not_largest";
    return layout;
  }
  return layout;
}

// ---- Whole-window frame state ----------------------
struct WholeWindowState {
  reg::PanelRegistry registry = reg::default_registry();
  win::PanelVisibility visibility = core_visibility();
  float width = 1600.0f;
  float height = 900.0f;
  // Panel documents start empty / at data-layer
  // defaults, exactly as in EditorApp dispatch;
  // nothing is invented for the evidence frame. The
  // viewport wiring is authored by the caller when
  // it wants descriptor rows (labelled authored).
  panels86::ViewportSceneState viewport_scene;
  panels76::OutlinerState outliner;
  selection54::DetailsRefresh details_refresh;
  panels76::ContentState content;
  panels81::ScriptVmState script_vm;
  scriptvm67::ScriptVmPanel script_vm_panel;
  panels76::ConsoleState console;
  console58::ConsoleLog console_log;
  // Toolbar actions (actions54 builtins, unbound:
  // a headless frame clicks nothing).
  actions54::ActionRegistry toolbar_actions;
  actions54::ActionContext action_context;
  bool toolbar_registered = false;
};

struct WholeWindowResult {
  std::string error;
  WholeLayout layout;
  std::vector<std::string> shown_ids;
  std::size_t menu_categories = 0;
  std::size_t menu_items = 0;
  std::size_t toolbar_buttons = 0;
  std::size_t outliner_rows = 0;
  std::size_t details_rows = 0;
  std::size_t content_rows = 0;
  std::size_t console_rows = 0;
  std::size_t script_rows = 0;
  std::size_t viewport_rows = 0;
  bool viewport_wiring_valid = false;
  bool real_gpu_presented = false;
  bool window_open = false;
  bool ok() const { return error.empty(); }
};

namespace detail {
inline void place_window(const shell::Rect& rect) {
  ImGui::SetNextWindowPos(ImVec2(rect.x, rect.y),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(rect.w, rect.h),
                           ImGuiCond_Always);
}
inline std::string title_for(const reg::PanelRegistry& registry,
                             const char* panel_id) {
  const reg::PanelEntry* entry =
      reg::find_panel(registry, panel_id);
  return entry != nullptr ? win::window_title(*entry)
                          : std::string(panel_id);
}
}  // namespace detail

// Submit one whole-window frame. Caller owns the
// ImGui context and calls NewFrame/Render around
// this. A visible non-core panel is refused by
// name before anything is drawn: this frame submits
// the core combination only, so shown-vs-visible
// can be asserted exactly.
inline WholeWindowResult draw_whole_window(
    WholeWindowState* state) {
  WholeWindowResult result;
  if (state == nullptr) {
    result.error = "Whole87NullRefused:whole_window_state";
    return result;
  }
  result.error = validate_registry87(state->registry);
  if (!result.error.empty()) return result;
  result.error =
      win::validate_visibility(state->registry,
                               state->visibility);
  if (!result.error.empty()) return result;
  for (const std::string& id : state->visibility.visible_ids) {
    if (!is_core_panel(id)) {
      result.error =
          "Whole87NonCorePanelRefused:id=" + id +
          ":whole_window_submits_core_combination_only";
      return result;
    }
  }
  result.layout =
      solve_whole_layout(state->width, state->height);
  if (!result.layout.ok()) {
    result.error = result.layout.error;
    return result;
  }
  if (!state->toolbar_registered) {
    const std::string error =
        actions54::register_builtin_actions(
            state->toolbar_actions);
    if (!error.empty()) {
      result.error = error;
      return result;
    }
    state->toolbar_registered = true;
  }
  const WholeLayout& layout = result.layout;
  const auto visible = [&state](const char* panel_id) {
    return win::is_visible(state->visibility, panel_id);
  };

  // Menu bar: View menu model over the 65-panel
  // registry (window75), same model EditorApp
  // builds its View menu from.
  const win::ViewMenu menu = win::build_view_menu(
      state->registry, state->visibility);
  if (!menu.ok()) {
    result.error = menu.error;
    return result;
  }
  result.menu_categories = menu.categories.size();
  result.menu_items = menu.item_count;
  if (ImGui::BeginMainMenuBar()) {
    const char* menus[] = {"File", "Edit", "View",
                           "Play", "Window", "Help"};
    for (const char* name : menus) {
      if (ImGui::BeginMenu(name)) ImGui::EndMenu();
    }
    ImGui::SameLine();
    ImGui::TextDisabled(
        "Shuttleforge Editor -- headless evidence frame "
        "(real window NOT_VERIFIED)");
    ImGui::EndMainMenuBar();
  }

  // Toolbar: actions54 toolbar buttons with
  // enablement from the caller action context.
  detail::place_window(layout.toolbar);
  const ImGuiWindowFlags chrome_flags =
      ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
      ImGuiWindowFlags_NoScrollbar |
      ImGuiWindowFlags_NoSavedSettings;
  if (ImGui::Begin("##whole87_toolbar", nullptr, chrome_flags)) {
    bool first = true;
    for (const actions54::ActionDesc* action :
         state->toolbar_actions.toolbar_actions()) {
      if (!first) ImGui::SameLine();
      first = false;
      const bool enabled = actions54::enable_condition_met(
          action->enable, state->action_context);
      ImGui::BeginDisabled(!enabled);
      (void)ImGui::Button(action->label.c_str());
      ImGui::EndDisabled();
      ++result.toolbar_buttons;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("gizmo: move (W) rotate (E) scale (R)");
  }
  ImGui::End();

  // Centre viewport: panels86 wiring panel, the
  // same draw EditorApp dispatches for
  // viewport_scene.
  if (visible("viewport_scene")) {
    detail::place_window(layout.viewport);
    const panels86::ViewportSceneResult viewport =
        panels86::draw_viewport_scene_wiring(
            detail::title_for(state->registry, "viewport_scene")
                .c_str(),
            &state->viewport_scene);
    if (viewport.draw.visible) {
      result.shown_ids.push_back("viewport_scene");
      result.viewport_rows = viewport.draw.rows_shown;
      result.viewport_wiring_valid = viewport.wiring_valid;
      result.real_gpu_presented = viewport.real_gpu_presented;
    }
  }
  // Right column: Outliner over Details.
  if (visible("selection_details")) {
    detail::place_window(layout.outliner);
    const std::vector<shell::OutlinerNode> nodes;
    const std::set<std::uint64_t> selection;
    const panels76::OutlinerResult outliner =
        panels76::draw_outliner(
            detail::title_for(state->registry,
                              "selection_details")
                .c_str(),
            &state->outliner, nodes, selection);
    if (outliner.draw.visible) {
      result.shown_ids.push_back("selection_details");
      result.outliner_rows = outliner.draw.rows_shown;
    }
  }
  if (visible("details_writeback")) {
    detail::place_window(layout.details);
    const panels76::DrawResult details =
        panels76::draw_details(
            detail::title_for(state->registry,
                              "details_writeback")
                .c_str(),
            state->details_refresh, false, false);
    if (details.visible) {
      result.shown_ids.push_back("details_writeback");
      result.details_rows = details.rows_shown;
    }
  }
  // Bottom row: Content Browser + AICL + Console.
  if (visible("content_import")) {
    detail::place_window(layout.content);
    const std::vector<shell::ContentEntry> entries;
    const panels76::ContentResult content =
        panels76::draw_content_browser(
            detail::title_for(state->registry, "content_import")
                .c_str(),
            &state->content, entries);
    if (content.draw.visible) {
      result.shown_ids.push_back("content_import");
      result.content_rows = content.draw.rows_shown;
    }
  }
  if (visible("script_vm")) {
    detail::place_window(layout.aicl);
    bool open = true;
    const bool aicl_visible = ImGui::Begin(
        detail::title_for(state->registry, "script_vm").c_str(),
        &open, ImGuiWindowFlags_NoCollapse);
    if (aicl_visible) {
      ImGui::TextUnformatted("AICL");
      ImGui::TextDisabled(
          "Online AI: A3 not authorized (offline)");
      ImGui::Separator();
      const panels81::ScriptVmResult script =
          panels81::draw_script_vm_section(
              &state->script_vm, &state->script_vm_panel);
      result.script_rows = script.scripts_shown;
      result.shown_ids.push_back("script_vm");
    }
    ImGui::End();
  }
  if (visible("console_log")) {
    detail::place_window(layout.console);
    const panels76::DrawResult console =
        panels76::draw_console(
            detail::title_for(state->registry, "console_log")
                .c_str(),
            &state->console, &state->console_log);
    if (console.visible) {
      result.shown_ids.push_back("console_log");
      result.console_rows = console.rows_shown;
    }
  }

  // Status bar.
  detail::place_window(layout.status);
  if (ImGui::Begin("##whole87_status", nullptr, chrome_flags)) {
    ImGui::Text(
        "panels 65/65 implemented, stubs 0 | shown %zu/%zu | "
        "carrier 0/4 template 0/7 READY NONE | real GPU "
        "NOT_VERIFIED | real window NOT_VERIFIED",
        result.shown_ids.size(),
        state->visibility.visible_ids.size());
  }
  ImGui::End();
  return result;
}

// ---- Software rasterizer ---------------------------
// Rasterize ImDrawData into RGBA8 over the editor
// clear colour: per-command clip rect, vertex
// colour modulated by font-atlas alpha (bilinear),
// src-over alpha blend. This is a CPU raster of
// ImGui draw data, labelled as such wherever the
// image is used; it is not a GPU present and not a
// real-window screenshot.
struct RasterResult {
  std::string error;
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::vector<std::uint8_t> rgba;
  std::size_t vertices = 0;
  std::size_t indices = 0;
  std::size_t draw_commands = 0;
  std::size_t draw_lists = 0;
  bool window_open = false;
  bool ok() const { return error.empty(); }
};

inline RasterResult rasterize_draw_data(
    const ImDrawData* data, const std::uint8_t* atlas_rgba,
    int atlas_width, int atlas_height, std::uint32_t width,
    std::uint32_t height) {
  RasterResult result;
  result.width = width;
  result.height = height;
  if (data == nullptr) {
    result.error = "Whole87RasterNullRefused:draw_data=null";
    return result;
  }
  if (atlas_rgba == nullptr || atlas_width <= 0 ||
      atlas_height <= 0) {
    result.error = "Whole87RasterNullRefused:font_atlas";
    return result;
  }
  if (width == 0 || height == 0) {
    result.error = "Whole87RasterEmptyRefused:width=" +
                   std::to_string(width) +
                   ":height=" + std::to_string(height);
    return result;
  }
  result.vertices =
      static_cast<std::size_t>(data->TotalVtxCount);
  result.indices =
      static_cast<std::size_t>(data->TotalIdxCount);
  result.draw_lists =
      static_cast<std::size_t>(data->CmdListsCount);
  result.rgba.assign(
      static_cast<std::size_t>(width) * height * 4, 255);
  for (std::size_t i = 0; i + 3 < result.rgba.size(); i += 4) {
    result.rgba[i] = win::kClearR;
    result.rgba[i + 1] = win::kClearG;
    result.rgba[i + 2] = win::kClearB;
    result.rgba[i + 3] = 255;
  }
  const auto sample_alpha = [&](float u, float v) {
    const float x = std::clamp(
        u * static_cast<float>(atlas_width) - 0.5f, 0.0f,
        static_cast<float>(atlas_width - 1));
    const float y = std::clamp(
        v * static_cast<float>(atlas_height) - 0.5f, 0.0f,
        static_cast<float>(atlas_height - 1));
    const int x0 = static_cast<int>(x);
    const int y0 = static_cast<int>(y);
    const int x1 = std::min(x0 + 1, atlas_width - 1);
    const int y1 = std::min(y0 + 1, atlas_height - 1);
    const float fx = x - static_cast<float>(x0);
    const float fy = y - static_cast<float>(y0);
    const auto alpha = [&](int px, int py) {
      return atlas_rgba[(static_cast<std::size_t>(py) *
                             static_cast<std::size_t>(
                                 atlas_width) +
                         static_cast<std::size_t>(px)) *
                            4 +
                        3] /
             255.0f;
    };
    return (alpha(x0, y0) * (1.0f - fx) + alpha(x1, y0) * fx) *
               (1.0f - fy) +
           (alpha(x0, y1) * (1.0f - fx) + alpha(x1, y1) * fx) *
               fy;
  };
  for (int n = 0; n < data->CmdListsCount; ++n) {
    const ImDrawList* list = data->CmdLists[n];
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
      ++result.draw_commands;
      if (cmd.UserCallback != nullptr) continue;
      const int clip_x0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.x)));
      const int clip_y0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.y)));
      const int clip_x1 = std::min(
          static_cast<int>(width),
          static_cast<int>(std::ceil(cmd.ClipRect.z)));
      const int clip_y1 = std::min(
          static_cast<int>(height),
          static_cast<int>(std::ceil(cmd.ClipRect.w)));
      for (unsigned int i = 0; i + 2 < cmd.ElemCount; i += 3) {
        const ImDrawVert* v[3];
        for (int k = 0; k < 3; ++k)
          v[k] = &list->VtxBuffer
                      [list->IdxBuffer[cmd.IdxOffset + i +
                                       static_cast<unsigned>(
                                           k)] +
                       cmd.VtxOffset];
        const float min_x =
            std::min({v[0]->pos.x, v[1]->pos.x, v[2]->pos.x});
        const float max_x =
            std::max({v[0]->pos.x, v[1]->pos.x, v[2]->pos.x});
        const float min_y =
            std::min({v[0]->pos.y, v[1]->pos.y, v[2]->pos.y});
        const float max_y =
            std::max({v[0]->pos.y, v[1]->pos.y, v[2]->pos.y});
        const int x_begin = std::max(
            clip_x0, static_cast<int>(std::floor(min_x)));
        const int x_end = std::min(
            clip_x1, static_cast<int>(std::ceil(max_x)));
        const int y_begin = std::max(
            clip_y0, static_cast<int>(std::floor(min_y)));
        const int y_end = std::min(
            clip_y1, static_cast<int>(std::ceil(max_y)));
        const float denom =
            (v[1]->pos.y - v[2]->pos.y) *
                (v[0]->pos.x - v[2]->pos.x) +
            (v[2]->pos.x - v[1]->pos.x) *
                (v[0]->pos.y - v[2]->pos.y);
        if (std::fabs(denom) < 1e-9f) continue;
        for (int y = y_begin; y < y_end; ++y) {
          for (int x = x_begin; x < x_end; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float w0 =
                ((v[1]->pos.y - v[2]->pos.y) * (px - v[2]->pos.x) +
                 (v[2]->pos.x - v[1]->pos.x) *
                     (py - v[2]->pos.y)) /
                denom;
            const float w1 =
                ((v[2]->pos.y - v[0]->pos.y) * (px - v[2]->pos.x) +
                 (v[0]->pos.x - v[2]->pos.x) *
                     (py - v[2]->pos.y)) /
                denom;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            const float u = w0 * v[0]->uv.x + w1 * v[1]->uv.x +
                            w2 * v[2]->uv.x;
            const float vv = w0 * v[0]->uv.y +
                             w1 * v[1]->uv.y + w2 * v[2]->uv.y;
            float red = 0.0f, green = 0.0f, blue = 0.0f,
                  alpha = 0.0f;
            const float weights[3] = {w0, w1, w2};
            for (int k = 0; k < 3; ++k) {
              const ImU32 col = v[k]->col;
              red += weights[k] *
                     static_cast<float>(col & 0xffu) / 255.0f;
              green += weights[k] *
                       static_cast<float>((col >> 8) & 0xffu) /
                       255.0f;
              blue += weights[k] *
                      static_cast<float>((col >> 16) & 0xffu) /
                      255.0f;
              alpha += weights[k] *
                       static_cast<float>((col >> 24) & 0xffu) /
                       255.0f;
            }
            const float src_alpha = alpha * sample_alpha(u, vv);
            if (src_alpha <= 0.0f) continue;
            std::uint8_t* pixel =
                &result.rgba[(static_cast<std::size_t>(y) *
                                  width +
                              static_cast<std::size_t>(x)) *
                             4];
            const float dst[3] = {pixel[0] / 255.0f,
                                  pixel[1] / 255.0f,
                                  pixel[2] / 255.0f};
            const float src[3] = {red, green, blue};
            for (int c = 0; c < 3; ++c) {
              const float blended =
                  src[c] * src_alpha +
                  dst[c] * (1.0f - src_alpha);
              pixel[c] = static_cast<std::uint8_t>(
                  std::clamp(blended, 0.0f, 1.0f) * 255.0f +
                  0.5f);
            }
            pixel[3] = 255;
          }
        }
      }
    }
  }
  return result;
}

// ---- Shortcut dispatch wiring ----------------------
// shortcuts73 owns chords+contexts (including the
// same chord in different non-global contexts, which
// actions54's context-blind duplicate-shortcut rule
// cannot express, so registry descriptors carry no
// shortcut field); actions54 owns callbacks and
// enablement. Dispatch resolves chord+context in
// the table, then executes the registered action.
inline actions54::EnableWhen enable_when_for(
    const std::string& action_id) {
  using E = actions54::EnableWhen;
  if (action_id == "save_scene" || action_id == "save_scene_as")
    return E::DocumentDirty;
  if (action_id == "undo" || action_id == "redo" ||
      action_id == "redo_alt" || action_id == "open_scene" ||
      action_id == "new_scene")
    return E::HasDocument;
  if (action_id == "delete_actor" ||
      action_id == "delete_outliner")
    return E::SelectionUnlocked;
  if (action_id == "duplicate_actor" ||
      action_id == "select_all_actors" ||
      action_id == "rename_actor" ||
      action_id == "focus_selection")
    return E::HasSelection;
  return E::Always;
}

struct ShortcutDispatch {
  shortcuts73::ShortcutTable table;
  actions54::ActionRegistry actions;
  std::size_t dispatched_count = 0;
  std::string last_action;
  // Caliber: data-layer callback dispatch only.
  bool os_global_hotkey = false;
  bool real_key_listening = false;
};

// Register every table entry as an (unbound) action.
// Transactional: on any refusal the target is left
// untouched. Conflicts and reserved chords are
// refused by shortcuts73 validation; duplicate
// action ids by actions54.
inline std::string build_shortcut_dispatch(
    const shortcuts73::ShortcutTable& table,
    ShortcutDispatch* dispatch) {
  if (dispatch == nullptr)
    return "Whole87NullRefused:shortcut_dispatch";
  const std::string error = shortcuts73::validate_table(table);
  if (!error.empty()) return error;
  ShortcutDispatch candidate;
  candidate.table = table;
  for (const shortcuts73::ShortcutEntry& entry :
       table.shortcuts) {
    actions54::ActionDesc desc;
    desc.id = entry.action_id;
    desc.label = entry.label;
    desc.menu_path = entry.panel_id + "/" + entry.label;
    desc.shortcut = "";  // chord owned by shortcuts73
    desc.enable = enable_when_for(entry.action_id);
    desc.in_toolbar = false;
    const std::string register_error =
        candidate.actions.register_action(std::move(desc));
    if (!register_error.empty()) return register_error;
  }
  *dispatch = std::move(candidate);
  return "";
}

inline std::string default_shortcut_dispatch(
    ShortcutDispatch* dispatch) {
  return build_shortcut_dispatch(shortcuts73::default_table(),
                                 dispatch);
}

inline std::string bind_shortcut_action(
    ShortcutDispatch* dispatch, const std::string& action_id,
    actions54::ActionFn fn) {
  if (dispatch == nullptr)
    return "Whole87NullRefused:shortcut_dispatch";
  return dispatch->actions.bind(action_id, std::move(fn));
}

struct DispatchResult {
  std::string error;
  std::string action_id;
  std::string chord;  // canonical
  std::string context;
  // True only when the registered callback ran and
  // returned success. Never an OS hotkey claim.
  bool dispatched = false;
  bool os_global_hotkey = false;
  bool real_key_listening = false;
  bool ok() const { return error.empty(); }
};

inline DispatchResult dispatch_shortcut87(
    ShortcutDispatch* dispatch, const std::string& raw_chord,
    shortcuts73::ShortcutContext context,
    const actions54::ActionContext& action_context) {
  DispatchResult result;
  result.context = shortcuts73::context_name(context);
  if (dispatch == nullptr) {
    result.error = "Whole87NullRefused:shortcut_dispatch";
    return result;
  }
  // Reserved chords and malformed chords refuse by
  // name here (ShortcutReservedChordRefused etc.).
  const shortcuts73::ChordResult normalized =
      shortcuts73::normalize_chord(raw_chord);
  if (!normalized.ok()) {
    result.error = normalized.error;
    return result;
  }
  result.chord = normalized.chord;
  const shortcuts73::LookupResult lookup =
      shortcuts73::lookup_shortcut(dispatch->table, raw_chord,
                                   context);
  if (!lookup.ok()) {
    result.error = lookup.error;
    return result;
  }
  if (!lookup.found) {
    result.error = "Whole87ShortcutUnboundRefused:chord=" +
                   normalized.chord +
                   ":context=" + result.context;
    return result;
  }
  result.action_id = lookup.entry.action_id;
  const std::string execute_error =
      dispatch->actions.execute(result.action_id,
                                action_context);
  if (!execute_error.empty()) {
    // Disabled / unbound / callback error: named,
    // dispatched stays false, count untouched.
    result.error = execute_error;
    return result;
  }
  result.dispatched = true;
  ++dispatch->dispatched_count;
  dispatch->last_action = result.action_id;
  return result;
}

// ---- Panel visibility persistence (65 panels) ------
// Deterministic line format naming every registry
// panel exactly once, in registry sorted order:
//   whole87-panel-visibility v1
//   window_open=false
//   count=65
//   panel id=<panel_id> visible=0|1
// Parse is strict (header, window_open, count,
// unknown / duplicate / missing id, visible value,
// trailing lines all refused by name) and
// transactional: on refusal the target is untouched
// (no half-applied visibility).
struct VisibilitySerializeResult {
  std::string error;
  std::string text;
  bool window_open = false;
  bool ok() const { return error.empty(); }
};

inline VisibilitySerializeResult serialize_panel_visibility(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  VisibilitySerializeResult result;
  result.error = validate_registry87(registry);
  if (!result.error.empty()) return result;
  result.error = win::validate_visibility(registry, visibility);
  if (!result.error.empty()) return result;
  result.text += "whole87-panel-visibility v1\n";
  result.text += "window_open=false\n";
  result.text +=
      "count=" + std::to_string(registry.panels.size()) + "\n";
  for (const reg::PanelEntry& entry :
       reg::sorted_panels(registry)) {
    result.text += "panel id=" + entry.panel_id +
                   " visible=" +
                   (win::is_visible(visibility, entry.panel_id)
                        ? "1"
                        : "0") +
                   "\n";
  }
  return result;
}

inline std::string parse_panel_visibility(
    const reg::PanelRegistry& registry,
    const std::string& text, win::PanelVisibility* visibility) {
  const auto fail = [](const std::string& reason) {
    return "Whole87VisibilityParseInvalid:reason=" + reason;
  };
  if (visibility == nullptr) return fail("null_target");
  const std::string registry_error =
      validate_registry87(registry);
  if (!registry_error.empty()) return registry_error;
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t end = text.find('\n', start);
    if (end == std::string::npos) {
      lines.push_back(text.substr(start));
      break;
    }
    lines.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  if (lines.size() < 3 ||
      lines[0] != "whole87-panel-visibility v1")
    return fail("header");
  if (lines[1] != "window_open=false")
    return fail("window_open");
  if (lines[2] !=
      "count=" + std::to_string(registry.panels.size()))
    return fail("count");
  if (lines.size() != 3 + registry.panels.size())
    return fail(lines.size() > 3 + registry.panels.size()
                    ? "trailing_lines"
                    : "truncated");
  std::vector<std::string> seen;
  win::PanelVisibility candidate;
  for (std::size_t i = 3; i < lines.size(); ++i) {
    const std::string& line = lines[i];
    const std::string prefix = "panel id=";
    if (line.compare(0, prefix.size(), prefix) != 0)
      return fail("panel_line:line=" + std::to_string(i + 1));
    const std::size_t space = line.find(' ', prefix.size());
    if (space == std::string::npos)
      return fail("panel_line:line=" + std::to_string(i + 1));
    const std::string id =
        line.substr(prefix.size(), space - prefix.size());
    const std::string value = line.substr(space + 1);
    if (value != "visible=0" && value != "visible=1")
      return fail("visible_value:id=" + id);
    if (reg::find_panel(registry, id) == nullptr)
      return fail("unknown_panel:id=" + id);
    if (std::find(seen.begin(), seen.end(), id) != seen.end())
      return fail("duplicate_panel:id=" + id);
    seen.push_back(id);
    if (value == "visible=1")
      candidate.visible_ids.push_back(id);
  }
  if (seen.size() != registry.panels.size())
    return fail("missing_panel:seen=" +
                std::to_string(seen.size()));
  std::sort(candidate.visible_ids.begin(),
            candidate.visible_ids.end());
  candidate.window_open = false;
  const std::string error =
      win::validate_visibility(registry, candidate);
  if (!error.empty()) return fail("validation:" + error);
  *visibility = candidate;
  return "";
}

inline std::string describe_whole87(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  return "EditorWhole87 panels=" +
         std::to_string(registry.panels.size()) +
         " implemented=" + std::to_string(kImplementedTotal) +
         " stubs=" + std::to_string(kStubRemaining) +
         " core=" + std::to_string(kCorePanelCount) +
         " visible=" +
         std::to_string(win::visible_count(visibility)) +
         " shortcuts=" + std::to_string(kExpectedShortcuts) +
         " window_open=false"
         " os_global_hotkey=false"
         " real_window=NOT_VERIFIED";
}

}  // namespace wf::editor::whole87
