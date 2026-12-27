#pragma once

// Shuttleforge editor step 26 (seventy-seventh cut B
// group, 2026-12-26): second batch of real ImGui
// rendering for five registry panels that were
// data-layer stubs after the seventy-sixth cut. The
// five, by registry id (UE-style panel name in
// parentheses), each drawn from its existing data
// layer, never from invented rows:
//
//   node_graph (Blueprint)       -- blueprint56
//     NodeGraph canvas: node boxes at their canvas
//     positions, typed pins, bezier links (Int->Float
//     promotion marked), selection/drag/pan/zoom,
//     validation and execution order by name. AICL
//     script nodes show their path and uses_ai flag;
//     A3 stays unauthorized and no AiPolicy is widened.
//   material_graph (Material Editor) -- material56
//     MaterialEditorDoc canvas: node boxes, input
//     slots (name / expected components / required /
//     connected-from), output pin, links, params
//     summary, validate() refusal by name and, only
//     when valid, the CPU-reference PBR evaluation.
//   particle (Niagara System)    -- particles57
//     ParticlePanel: emitter parameter sliders edited
//     through set_params (refusals by name), colour
//     curve keys plus a sampled gradient, and the
//     deterministic software_preview frame projected
//     to the canvas (clamp disclosed, never a GPU
//     claim).
//   terrain_brush (Landscape)    -- terrain57
//     TerrainBrushDoc: brush mode/falloff/radius/
//     strength controls, height (or layer-weight)
//     preview heatmap from the real grid with the
//     brush footprint overlay, apply/undo/redo
//     through the document API with stroke reports.
//   anim_blueprint (Animation Blueprint) -- anim57
//     AnimBlueprint state machine: state boxes laid
//     out deterministically, transition arrows with
//     condition/priority/blend labels, entry/current/
//     blending/unreachable marking, parameter editing
//     and caller-driven advance through the API.
//
// Window titles stay the window75 titles
// ("Title###panel_id") so the docking seed tab
// assignment still lands; the UE-style name is the
// in-window heading. With these five, implemented
// panels are 10 (window75 + panels76) + 5 = 15 of 65
// and the remaining data-layer stubs are 50;
// stub_panels77 below is the stub set EditorApp still
// submits as labelled stubs. Empty documents draw
// their named empty state; nothing is fabricated to
// fill a canvas. Caliber: kRealWindowVerified stays
// false -- the VM has no DISPLAY, real-window GUI
// rendering is NOT_VERIFIED. What is verified
// headless (tests/test_editor77.cpp) is that each
// draw function submits real ImGui vertices/draw
// commands for real data-layer rows in a headless
// ImGui context. Header-only; the vendored ImGui is
// the docking branch (1.91.9b).

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_anim_blueprint57.h"
#include "weftforge/editor/editor_material_graph56.h"
#include "weftforge/editor/editor_node_graph56.h"
#include "weftforge/editor/editor_panels76.h"
#include "weftforge/editor/editor_particle140.h"
#include "weftforge/editor/editor_particle_panel57.h"
#include "weftforge/editor/editor_terrain_brush57.h"
#include "weftforge/editor/editor_terrainbrush139.h"
#include "weftforge/editor/editor_uv144.h"

namespace wf::editor::panels77 {

namespace reg = registry73;
namespace win = window75;

inline constexpr bool kRealWindowVerified = false;
// A3 (AICL online channel) is not authorized and no
// AiPolicy is widened by rendering the blueprint
// canvas; mirrors blueprint56's caliber flags.
inline constexpr bool kA3OnlineAuthorized =
    blueprint56::kA3OnlineAuthorized;
inline constexpr bool kAiPolicyWidened =
    blueprint56::kAiPolicyWidened;

// DrawResult / FrameStats are shared with panels76 so
// EditorApp handles both batches identically.
using DrawResult = panels76::DrawResult;
using FrameStats = panels76::FrameStats;
inline FrameStats collect_frame_stats() {
  return panels76::collect_frame_stats();
}

// ---- Rendered-panel registry -----------------------
struct RenderedPanel {
  const char* panel_id;
  const char* panel_name;  // UE-style name
  const char* data_header;
};

inline constexpr RenderedPanel kRenderedPanels[] = {
    {"node_graph", "Blueprint", "editor_node_graph56.h"},
    {"material_graph", "Material Editor",
     "editor_material_graph56.h"},
    {"particle", "Niagara System",
     "editor_particle_panel57.h"},
    {"terrain_brush", "Landscape",
     "editor_terrain_brush57.h"},
    {"anim_blueprint", "Animation Blueprint",
     "editor_anim_blueprint57.h"}};

inline constexpr std::size_t kRenderedCount =
    sizeof(kRenderedPanels) / sizeof(kRenderedPanels[0]);

// Implemented total after this batch: window75 five
// plus panels76 five plus these five.
inline constexpr std::size_t kImplementedTotal =
    panels76::kImplementedTotal + kRenderedCount;

inline const RenderedPanel* find_rendered(
    const std::string& panel_id) {
  for (const RenderedPanel& panel : kRenderedPanels)
    if (panel_id == panel.panel_id) return &panel;
  return nullptr;
}

inline bool is_rendered77(const std::string& panel_id) {
  return find_rendered(panel_id) != nullptr;
}

// True when the panel has a real window from any
// batch so far (window75, panels76 or this batch).
inline bool is_rendered_any(const std::string& panel_id) {
  return win::is_implemented(panel_id) ||
         panels76::is_rendered76(panel_id) ||
         is_rendered77(panel_id);
}

// "" when every rendered id exists in the registry
// and none collides with a window75/panels76 window
// (which would double-submit a panel).
inline std::string validate_rendered(
    const reg::PanelRegistry& registry) {
  const std::string registry_error =
      reg::validate_registry(registry);
  if (!registry_error.empty()) return registry_error;
  const std::string prior_error =
      panels76::validate_rendered(registry);
  if (!prior_error.empty()) return prior_error;
  for (const RenderedPanel& panel : kRenderedPanels) {
    if (reg::find_panel(registry, panel.panel_id) == nullptr)
      return std::string("Panels77UnknownPanelRefused:id=") +
             panel.panel_id;
    if (win::is_implemented(panel.panel_id) ||
        panels76::is_rendered76(panel.panel_id))
      return std::string("Panels77AlreadyImplemented:id=") +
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
// data-layer stubs (panels76 stub set minus the five
// rendered here), in registry sorted order.
inline std::vector<reg::PanelEntry> stub_panels77(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       panels76::stub_panels76(registry, visibility))
    if (!is_rendered77(entry.panel_id)) out.push_back(entry);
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
        is_rendered77(entry.panel_id))
      out.push_back(entry);
  return out;
}

inline std::string describe_panels77(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  return "EditorPanels77 panels=" +
         std::to_string(registry.panels.size()) +
         " implemented=" + std::to_string(kImplementedTotal) +
         " rendered77=" + std::to_string(kRenderedCount) +
         " stubs_remaining=" +
         std::to_string(stub_remaining_count(registry)) +
         " stubs_shown=" +
         std::to_string(
             stub_panels77(registry, visibility).size()) +
         " rendered_shown=" +
         std::to_string(
             rendered_visible(registry, visibility).size()) +
         " window_open=false"
         " real_window=NOT_VERIFIED";
}

namespace detail {

inline ImU32 pin_color(blueprint56::PinType type) {
  using blueprint56::PinType;
  switch (type) {
    case PinType::Exec: return IM_COL32(240, 240, 240, 255);
    case PinType::Bool: return IM_COL32(200, 80, 80, 255);
    case PinType::Int: return IM_COL32(90, 200, 160, 255);
    case PinType::Float: return IM_COL32(120, 220, 120, 255);
    case PinType::String: return IM_COL32(230, 140, 220, 255);
    case PinType::Vec3: return IM_COL32(240, 200, 90, 255);
    case PinType::Object: return IM_COL32(110, 160, 240, 255);
  }
  return IM_COL32(200, 200, 200, 255);
}

inline ImU32 node_header_color(blueprint56::NodeKind kind) {
  using blueprint56::NodeKind;
  switch (kind) {
    case NodeKind::Event: return IM_COL32(150, 60, 60, 255);
    case NodeKind::Function: return IM_COL32(60, 90, 150, 255);
    case NodeKind::Branch: return IM_COL32(70, 120, 90, 255);
    case NodeKind::VariableGet:
    case NodeKind::VariableSet:
      return IM_COL32(110, 90, 150, 255);
    case NodeKind::AiclScript:
      return IM_COL32(160, 110, 50, 255);
    case NodeKind::Return: return IM_COL32(90, 90, 100, 255);
  }
  return IM_COL32(70, 70, 80, 255);
}

// Canvas backdrop: fill plus a grid that follows the
// pan/zoom so dragging the background is visible.
inline void draw_canvas_backdrop(ImDrawList* draw,
                                 ImVec2 origin, ImVec2 size,
                                 float pan_x, float pan_y,
                                 float zoom) {
  draw->AddRectFilled(
      origin, ImVec2(origin.x + size.x, origin.y + size.y),
      IM_COL32(30, 32, 38, 255));
  const float step = 32.0f * zoom;
  if (step < 4.0f) return;
  float gx = std::fmod(pan_x, step);
  if (gx < 0.0f) gx += step;
  for (float x = origin.x + gx; x < origin.x + size.x;
       x += step)
    draw->AddLine(ImVec2(x, origin.y),
                  ImVec2(x, origin.y + size.y),
                  IM_COL32(44, 47, 56, 255));
  float gy = std::fmod(pan_y, step);
  if (gy < 0.0f) gy += step;
  for (float y = origin.y + gy; y < origin.y + size.y;
       y += step)
    draw->AddLine(ImVec2(origin.x, y),
                  ImVec2(origin.x + size.x, y),
                  IM_COL32(44, 47, 56, 255));
}

inline void draw_link_curve(ImDrawList* draw, ImVec2 from,
                            ImVec2 to, ImU32 color,
                            float thickness) {
  const float bend =
      std::max(40.0f, std::fabs(to.x - from.x) * 0.5f);
  draw->AddBezierCubic(from, ImVec2(from.x + bend, from.y),
                       ImVec2(to.x - bend, to.y), to, color,
                       thickness);
}

inline bool point_in_rect(ImVec2 point, ImVec2 min,
                          ImVec2 max) {
  return point.x >= min.x && point.x <= max.x &&
         point.y >= min.y && point.y <= max.y;
}

}  // namespace detail

// ---- Blueprint (node_graph) ------------------------
inline constexpr float kBlueprintNodeWidth = 190.0f;
inline constexpr float kBlueprintHeaderHeight = 26.0f;
inline constexpr float kBlueprintPinRowHeight = 18.0f;

inline std::size_t blueprint_pin_rows(
    const blueprint56::GraphNode& node,
    blueprint56::PinDirection direction) {
  std::size_t rows = 0;
  for (const blueprint56::Pin& pin : node.pins)
    if (pin.direction == direction) ++rows;
  return rows;
}

// Unzoomed node box size; an AICL script node gets an
// extra row for its script path / uses_ai flag.
inline ImVec2 blueprint_node_size(
    const blueprint56::GraphNode& node) {
  const std::size_t rows = std::max(
      std::size_t{1},
      std::max(blueprint_pin_rows(
                   node, blueprint56::PinDirection::Input),
               blueprint_pin_rows(
                   node, blueprint56::PinDirection::Output)));
  float height = kBlueprintHeaderHeight +
                 static_cast<float>(rows) *
                     kBlueprintPinRowHeight +
                 8.0f;
  if (node.kind == blueprint56::NodeKind::AiclScript)
    height += kBlueprintPinRowHeight;
  return ImVec2(kBlueprintNodeWidth, height);
}

// Unzoomed pin centre offset inside the node box, or
// (-1,-1) when the pin does not exist.
inline ImVec2 blueprint_pin_offset(
    const blueprint56::GraphNode& node,
    const std::string& pin_name) {
  std::size_t input_row = 0;
  std::size_t output_row = 0;
  for (const blueprint56::Pin& pin : node.pins) {
    const bool input =
        pin.direction == blueprint56::PinDirection::Input;
    const std::size_t row = input ? input_row++ : output_row++;
    if (pin.name != pin_name) continue;
    return ImVec2(
        input ? 0.0f : kBlueprintNodeWidth,
        kBlueprintHeaderHeight + 4.0f +
            (static_cast<float>(row) + 0.5f) *
                kBlueprintPinRowHeight);
  }
  return ImVec2(-1.0f, -1.0f);
}

struct BlueprintState {
  float pan_x = 16.0f;
  float pan_y = 16.0f;
  float zoom = 1.0f;
  std::uint64_t selected_node = 0;  // 0 = none
  std::uint64_t dragging_node = 0;
  float drag_offset_x = 0.0f;  // canvas units
  float drag_offset_y = 0.0f;
  bool panning = false;
  std::string last_error;
};

struct BlueprintResult {
  DrawResult draw;
  std::size_t links_shown = 0;
  std::size_t pins_shown = 0;
};

// Node canvas over blueprint56::NodeGraph. Click
// selects, dragging a node moves it through
// move_node, dragging empty canvas pans, the wheel
// zooms. An empty graph draws its empty state; no
// starter nodes are invented.
inline BlueprintResult draw_blueprint(
    const char* window_title, BlueprintState* state,
    blueprint56::NodeGraph* graph) {
  BlueprintResult result;
  if (state == nullptr || graph == nullptr) {
    result.draw.error = "Panels77NullRefused:blueprint";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Blueprint");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu nodes, %zu links, %zu entries, revision %llu)",
        graph->nodes().size(), graph->links().size(),
        graph->entry_points().size(),
        static_cast<unsigned long long>(graph->revision()));
    const std::string validation = graph->validate();
    if (validation.empty()) {
      const blueprint56::OrderResult order =
          graph->execution_order();
      std::string order_text = "Execution order:";
      for (std::uint64_t id : order.order)
        order_text += " " + std::to_string(id);
      if (order.order.empty()) order_text += " (empty)";
      ImGui::TextDisabled("%s", order_text.c_str());
    } else {
      ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                         "%s", validation.c_str());
    }
    ImGui::SetNextItemWidth(140.0f);
    ImGui::SliderFloat("Zoom", &state->zoom, 0.25f, 2.5f,
                       "%.2fx");
    ImGui::SameLine();
    if (ImGui::SmallButton("Reset View")) {
      state->pan_x = 16.0f;
      state->pan_y = 16.0f;
      state->zoom = 1.0f;
    }
    if (state->selected_node != 0 &&
        graph->find_node(state->selected_node) != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Delete Node")) {
        const blueprint56::RemoveResult removed =
            graph->remove_node(state->selected_node);
        state->last_error = removed.error;
        if (removed.ok()) state->selected_node = 0;
      }
    }
    if (!state->last_error.empty())
      ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                         "%s", state->last_error.c_str());

    if (ImGui::BeginChild(
            "##blueprint_canvas", ImVec2(0.0f, 250.0f), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      const ImVec2 size = ImGui::GetContentRegionAvail();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      detail::draw_canvas_backdrop(draw, origin, size,
                                   state->pan_x, state->pan_y,
                                   state->zoom);
      const auto node_min =
          [&](const blueprint56::GraphNode& node) {
            return ImVec2(
                origin.x + state->pan_x +
                    static_cast<float>(node.x) * state->zoom,
                origin.y + state->pan_y +
                    static_cast<float>(node.y) * state->zoom);
          };
      // Mouse: node drag / background pan / wheel zoom.
      if (ImGui::IsWindowHovered()) {
        const ImVec2 mouse = ImGui::GetMousePos();
        const float wheel = ImGui::GetIO().MouseWheel;
        if (wheel != 0.0f)
          state->zoom = std::clamp(
              state->zoom * (1.0f + wheel * 0.1f), 0.25f,
              2.5f);
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
          state->selected_node = 0;
          state->dragging_node = 0;
          state->panning = true;
          for (const blueprint56::GraphNode& node :
               graph->nodes()) {
            const ImVec2 min = node_min(node);
            const ImVec2 box = blueprint_node_size(node);
            const ImVec2 max(min.x + box.x * state->zoom,
                             min.y + box.y * state->zoom);
            if (!detail::point_in_rect(mouse, min, max))
              continue;
            state->selected_node = node.id;
            state->dragging_node = node.id;
            state->panning = false;
            state->drag_offset_x =
                (mouse.x - min.x) / state->zoom;
            state->drag_offset_y =
                (mouse.y - min.y) / state->zoom;
          }
        }
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
          if (state->dragging_node != 0) {
            const double nx =
                (mouse.x - origin.x - state->pan_x) /
                    state->zoom -
                state->drag_offset_x;
            const double ny =
                (mouse.y - origin.y - state->pan_y) /
                    state->zoom -
                state->drag_offset_y;
            state->last_error = graph->move_node(
                state->dragging_node, nx, ny);
          } else if (state->panning) {
            state->pan_x += ImGui::GetIO().MouseDelta.x;
            state->pan_y += ImGui::GetIO().MouseDelta.y;
          }
        }
        if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
          state->dragging_node = 0;
          state->panning = false;
        }
      }
      // Links under the nodes.
      const std::vector<std::uint64_t> entry_list =
          graph->entry_points();
      const std::set<std::uint64_t> entries(entry_list.begin(),
                                            entry_list.end());
      for (const blueprint56::Link& link : graph->links()) {
        const blueprint56::GraphNode* from =
            graph->find_node(link.from_node);
        const blueprint56::GraphNode* to =
            graph->find_node(link.to_node);
        if (from == nullptr || to == nullptr) continue;
        const ImVec2 from_off =
            blueprint_pin_offset(*from, link.from_pin);
        const ImVec2 to_off =
            blueprint_pin_offset(*to, link.to_pin);
        if (from_off.x < 0.0f || to_off.x < 0.0f) continue;
        const ImVec2 from_min = node_min(*from);
        const ImVec2 to_min = node_min(*to);
        const ImVec2 a(from_min.x + from_off.x * state->zoom,
                       from_min.y + from_off.y * state->zoom);
        const ImVec2 b(to_min.x + to_off.x * state->zoom,
                       to_min.y + to_off.y * state->zoom);
        const blueprint56::Pin* pin =
            from->find_pin(link.from_pin);
        const blueprint56::Pin* target =
            to->find_pin(link.to_pin);
        bool promoted = false;
        if (pin != nullptr && target != nullptr)
          blueprint56::pin_types_compatible(pin->type,
                                            target->type,
                                            &promoted);
        detail::draw_link_curve(
            draw, a, b,
            pin != nullptr
                ? detail::pin_color(pin->type)
                : IM_COL32(200, 200, 200, 255),
            pin != nullptr &&
                    pin->type == blueprint56::PinType::Exec
                ? 3.0f
                : 2.0f);
        if (promoted)
          draw->AddCircleFilled(
              ImVec2((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f),
              4.0f, IM_COL32(255, 210, 90, 255));
        ++result.links_shown;
      }
      // Node boxes.
      for (const blueprint56::GraphNode& node :
           graph->nodes()) {
        const ImVec2 min = node_min(node);
        const ImVec2 box = blueprint_node_size(node);
        const ImVec2 max(min.x + box.x * state->zoom,
                         min.y + box.y * state->zoom);
        draw->AddRectFilled(min, max,
                            IM_COL32(42, 45, 54, 255), 6.0f);
        draw->AddRectFilled(
            min,
            ImVec2(max.x,
                   min.y + kBlueprintHeaderHeight *
                               state->zoom),
            detail::node_header_color(node.kind), 6.0f);
        draw->AddRect(
            min, max,
            state->selected_node == node.id
                ? IM_COL32(255, 210, 90, 255)
                : IM_COL32(90, 95, 110, 255),
            6.0f, 0,
            state->selected_node == node.id ? 2.0f : 1.0f);
        char header[256];
        std::snprintf(header, sizeof(header), "%s  [%s]%s",
                      node.title.c_str(),
                      blueprint56::node_kind_name(node.kind),
                      entries.count(node.id) > 0 ? " entry"
                                                 : "");
        draw->AddText(ImVec2(min.x + 8.0f, min.y + 5.0f),
                      IM_COL32(240, 242, 248, 255), header);
        for (const blueprint56::Pin& pin : node.pins) {
          const ImVec2 off =
              blueprint_pin_offset(node, pin.name);
          const ImVec2 centre(min.x + off.x * state->zoom,
                              min.y + off.y * state->zoom);
          const bool connected =
              pin.direction ==
                      blueprint56::PinDirection::Input
                  ? graph->input_link(node.id, pin.name) !=
                        nullptr
                  : !graph->output_links(node.id, pin.name)
                         .empty();
          if (connected)
            draw->AddCircleFilled(
                centre, 5.0f, detail::pin_color(pin.type));
          else
            draw->AddCircle(centre, 5.0f,
                            detail::pin_color(pin.type), 0,
                            2.0f);
          char label[192];
          std::snprintf(label, sizeof(label), "%s (%s)",
                        pin.name.c_str(),
                        blueprint56::pin_type_name(pin.type));
          const ImVec2 text_size =
              ImGui::CalcTextSize(label);
          const bool input =
              pin.direction ==
              blueprint56::PinDirection::Input;
          draw->AddText(
              ImVec2(input ? centre.x + 10.0f
                           : centre.x - 10.0f - text_size.x,
                     centre.y - text_size.y * 0.5f),
              IM_COL32(215, 218, 226, 255), label);
          ++result.pins_shown;
        }
        if (node.kind == blueprint56::NodeKind::AiclScript) {
          char script[256];
          std::snprintf(script, sizeof(script), "%s%s",
                        node.script_path.c_str(),
                        node.script_uses_ai
                            ? " (uses AI: A3 unauthorized)"
                            : " (offline)");
          draw->AddText(
              ImVec2(min.x + 8.0f,
                     max.y - kBlueprintPinRowHeight),
              IM_COL32(240, 205, 150, 255), script);
        }
        ++result.draw.rows_shown;
      }
      if (graph->nodes().empty())
        draw->AddText(
            ImVec2(origin.x + 12.0f, origin.y + 12.0f),
            IM_COL32(160, 165, 178, 255),
            "No blueprint graph loaded (no nodes)");
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "AICL execution NOT_VERIFIED; A3 unauthorized; "
        "AiPolicy not widened");
    if (state->selected_node != 0) {
      const blueprint56::GraphNode* selected =
          graph->find_node(state->selected_node);
      if (selected != nullptr)
        ImGui::Text("Selected #%llu %s at (%.0f, %.0f), "
                    "%zu pins",
                    static_cast<unsigned long long>(
                        selected->id),
                    selected->title.c_str(), selected->x,
                    selected->y, selected->pins.size());
    }
  }
  ImGui::End();
  return result;
}

// ---- Material Editor (material_graph) --------------
inline constexpr float kMaterialNodeWidth = 210.0f;
inline constexpr float kMaterialHeaderHeight = 26.0f;
inline constexpr float kMaterialSlotRowHeight = 18.0f;

// One-line params summary shown inside the node box;
// only fields the node kind actually uses.
inline std::string material_param_summary(
    const material56::EditorMatNode& node) {
  char buffer[256];
  using material56::MatNodeKind;
  switch (node.kind) {
    case MatNodeKind::Constant:
      std::snprintf(
          buffer, sizeof(buffer), "%s (%.3g, %.3g, %.3g, %.3g)",
          wf::render::mat_type_name(node.params.const_type),
          static_cast<double>(node.params.const_value[0]),
          static_cast<double>(node.params.const_value[1]),
          static_cast<double>(node.params.const_value[2]),
          static_cast<double>(node.params.const_value[3]));
      return buffer;
    case MatNodeKind::TextureSample:
      std::snprintf(buffer, sizeof(buffer), "%s uv_scale=%.3g",
                    node.params.texture_name.c_str(),
                    static_cast<double>(node.params.uv_scale));
      return buffer;
    case MatNodeKind::Fresnel:
      std::snprintf(
          buffer, sizeof(buffer), "exponent=%.3g scale=%.3g",
          static_cast<double>(node.params.fresnel_exponent),
          static_cast<double>(node.params.fresnel_scale));
      return buffer;
    case MatNodeKind::NormalPerturb:
      std::snprintf(
          buffer, sizeof(buffer), "strength=%.3g",
          static_cast<double>(node.params.normal_strength));
      return buffer;
    default:
      return material56::mat_kind_name(node.kind);
  }
}

inline ImVec2 material_node_size(
    const material56::EditorMatNode& node) {
  const std::size_t slots =
      wf::render::mat_slot_count(node.kind);
  const float height =
      kMaterialHeaderHeight +
      static_cast<float>(std::max<std::size_t>(slots, 1)) *
          kMaterialSlotRowHeight +
      kMaterialSlotRowHeight + 8.0f;
  return ImVec2(kMaterialNodeWidth, height);
}

// Unzoomed input-slot centre offset, or (-1,-1) when
// the slot index is out of range for the node kind.
inline ImVec2 material_slot_offset(
    const material56::EditorMatNode& node, std::size_t slot) {
  if (slot >= wf::render::mat_slot_count(node.kind))
    return ImVec2(-1.0f, -1.0f);
  return ImVec2(0.0f,
                kMaterialHeaderHeight + 4.0f +
                    (static_cast<float>(slot) + 0.5f) *
                        kMaterialSlotRowHeight);
}

// Unzoomed output-pin centre offset; PbrOutput has no
// value output and reports (-1,-1).
inline ImVec2 material_output_offset(
    const material56::EditorMatNode& node) {
  if (node.kind == material56::MatNodeKind::PbrOutput)
    return ImVec2(-1.0f, -1.0f);
  return ImVec2(kMaterialNodeWidth,
                kMaterialHeaderHeight + 4.0f +
                    0.5f * kMaterialSlotRowHeight);
}

struct MaterialState {
  float pan_x = 16.0f;
  float pan_y = 16.0f;
  float zoom = 1.0f;
  std::uint32_t selected_node = 0;  // 0 = none
  std::uint32_t dragging_node = 0;
  float drag_offset_x = 0.0f;
  float drag_offset_y = 0.0f;
  bool panning = false;
  std::string last_error;
  // 144th cut: UV unwrap preview section state
  // (authored faces / seam marks / view settings),
  // drawn below the node canvas.
  uv144::State144 uv144 = uv144::make_default_state144();
};

struct MaterialResult {
  DrawResult draw;
  std::size_t links_shown = 0;
  std::size_t slots_shown = 0;
  bool valid = false;
  // 144th cut: UV unwrap preview section probe,
  // filled by draw_material_editor (section of
  // that panel, registry stays 68).
  uv144::Probe144 uv144_probe;
};

// Node canvas over material56::MaterialEditorDoc:
// input slots with expected components / required /
// connected-from, output pin with its static component
// count (promotion shown as such), links, params
// summary, validate() by name and the CPU PBR
// evaluation only when the document validates. An
// empty document draws its empty state plus the
// validate refusal; no default material is invented.
inline MaterialResult draw_material_editor(
    const char* window_title, MaterialState* state,
    material56::MaterialEditorDoc* doc) {
  MaterialResult result;
  if (state == nullptr || doc == nullptr) {
    result.draw.error = "Panels77NullRefused:material";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Material Editor");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu nodes, %zu links, output #%u, revision %llu)",
        doc->nodes().size(), doc->links().size(),
        doc->output_id(),
        static_cast<unsigned long long>(doc->revision()));
    const std::string validation = doc->validate();
    result.valid = validation.empty();
    if (result.valid) {
      const material56::MatEvalResult eval =
          doc->evaluate(material56::MatEvalContext{});
      if (eval.ok()) {
        ImGui::TextDisabled(
            "PBR (CPU reference): basecolor (%.3g, %.3g, "
            "%.3g) roughness %.3g metallic %.3g alpha %.3g",
            static_cast<double>(eval.pbr.basecolor.x),
            static_cast<double>(eval.pbr.basecolor.y),
            static_cast<double>(eval.pbr.basecolor.z),
            static_cast<double>(eval.pbr.roughness),
            static_cast<double>(eval.pbr.metallic),
            static_cast<double>(eval.pbr.alpha));
      } else {
        ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                           "%s", eval.error.c_str());
      }
    } else {
      ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.4f, 1.0f),
                         "%s", validation.c_str());
    }
    ImGui::SetNextItemWidth(140.0f);
    ImGui::SliderFloat("Zoom", &state->zoom, 0.25f, 2.5f,
                       "%.2fx");
    ImGui::SameLine();
    if (ImGui::SmallButton("Reset View")) {
      state->pan_x = 16.0f;
      state->pan_y = 16.0f;
      state->zoom = 1.0f;
    }
    if (state->selected_node != 0 &&
        doc->find_node(state->selected_node) != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Delete Node")) {
        const material56::MatRemoveResult removed =
            doc->remove_node(state->selected_node);
        state->last_error = removed.error;
        if (removed.ok()) state->selected_node = 0;
      }
    }
    if (!state->last_error.empty())
      ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                         "%s", state->last_error.c_str());

    if (ImGui::BeginChild(
            "##material_canvas", ImVec2(0.0f, 250.0f), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      const ImVec2 size = ImGui::GetContentRegionAvail();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      detail::draw_canvas_backdrop(draw, origin, size,
                                   state->pan_x, state->pan_y,
                                   state->zoom);
      const auto node_min =
          [&](const material56::EditorMatNode& node) {
            return ImVec2(
                origin.x + state->pan_x +
                    static_cast<float>(node.x) * state->zoom,
                origin.y + state->pan_y +
                    static_cast<float>(node.y) * state->zoom);
          };
      if (ImGui::IsWindowHovered()) {
        const ImVec2 mouse = ImGui::GetMousePos();
        const float wheel = ImGui::GetIO().MouseWheel;
        if (wheel != 0.0f)
          state->zoom = std::clamp(
              state->zoom * (1.0f + wheel * 0.1f), 0.25f,
              2.5f);
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
          state->selected_node = 0;
          state->dragging_node = 0;
          state->panning = true;
          for (const material56::EditorMatNode& node :
               doc->nodes()) {
            const ImVec2 min = node_min(node);
            const ImVec2 box = material_node_size(node);
            const ImVec2 max(min.x + box.x * state->zoom,
                             min.y + box.y * state->zoom);
            if (!detail::point_in_rect(mouse, min, max))
              continue;
            state->selected_node = node.id;
            state->dragging_node = node.id;
            state->panning = false;
            state->drag_offset_x =
                (mouse.x - min.x) / state->zoom;
            state->drag_offset_y =
                (mouse.y - min.y) / state->zoom;
          }
        }
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
          if (state->dragging_node != 0) {
            const double nx =
                (mouse.x - origin.x - state->pan_x) /
                    state->zoom -
                state->drag_offset_x;
            const double ny =
                (mouse.y - origin.y - state->pan_y) /
                    state->zoom -
                state->drag_offset_y;
            state->last_error =
                doc->move_node(state->dragging_node, nx, ny);
          } else if (state->panning) {
            state->pan_x += ImGui::GetIO().MouseDelta.x;
            state->pan_y += ImGui::GetIO().MouseDelta.y;
          }
        }
        if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
          state->dragging_node = 0;
          state->panning = false;
        }
      }
      for (const material56::EditorMatLink& link :
           doc->links()) {
        const material56::EditorMatNode* from =
            doc->find_node(link.from);
        const material56::EditorMatNode* to =
            doc->find_node(link.to);
        if (from == nullptr || to == nullptr) continue;
        const ImVec2 from_off = material_output_offset(*from);
        const ImVec2 to_off =
            material_slot_offset(*to, link.slot);
        if (from_off.x < 0.0f || to_off.x < 0.0f) continue;
        const ImVec2 from_min = node_min(*from);
        const ImVec2 to_min = node_min(*to);
        detail::draw_link_curve(
            draw,
            ImVec2(from_min.x + from_off.x * state->zoom,
                   from_min.y + from_off.y * state->zoom),
            ImVec2(to_min.x + to_off.x * state->zoom,
                   to_min.y + to_off.y * state->zoom),
            IM_COL32(150, 190, 240, 255), 2.0f);
        ++result.links_shown;
      }
      for (const material56::EditorMatNode& node :
           doc->nodes()) {
        const ImVec2 min = node_min(node);
        const ImVec2 box = material_node_size(node);
        const ImVec2 max(min.x + box.x * state->zoom,
                         min.y + box.y * state->zoom);
        const bool is_output =
            node.kind == material56::MatNodeKind::PbrOutput;
        draw->AddRectFilled(min, max,
                            IM_COL32(42, 45, 54, 255), 6.0f);
        draw->AddRectFilled(
            min,
            ImVec2(max.x,
                   min.y + kMaterialHeaderHeight *
                               state->zoom),
            is_output ? IM_COL32(150, 90, 60, 255)
                      : IM_COL32(60, 110, 130, 255),
            6.0f);
        draw->AddRect(
            min, max,
            state->selected_node == node.id
                ? IM_COL32(255, 210, 90, 255)
                : IM_COL32(90, 95, 110, 255),
            6.0f, 0,
            state->selected_node == node.id ? 2.0f : 1.0f);
        char header[256];
        std::snprintf(header, sizeof(header), "%s  [%s #%u]",
                      node.label.c_str(),
                      material56::mat_kind_name(node.kind),
                      node.id);
        draw->AddText(ImVec2(min.x + 8.0f, min.y + 5.0f),
                      IM_COL32(240, 242, 248, 255), header);
        for (const material56::SlotInfo& slot :
             doc->input_slots(node.id)) {
          const ImVec2 off =
              material_slot_offset(node, slot.index);
          const ImVec2 centre(min.x + off.x * state->zoom,
                              min.y + off.y * state->zoom);
          if (slot.connected_from != 0)
            draw->AddCircleFilled(
                centre, 5.0f, IM_COL32(150, 190, 240, 255));
          else
            draw->AddCircle(centre, 5.0f,
                            IM_COL32(150, 190, 240, 255), 0,
                            2.0f);
          char label[224];
          if (slot.connected_from != 0) {
            std::snprintf(
                label, sizeof(label), "%s%s <- #%u",
                slot.name.c_str(), slot.required ? "*" : "",
                slot.connected_from);
          } else if (slot.expected_components > 0) {
            std::snprintf(label, sizeof(label), "%s%s (vec%d)",
                          slot.name.c_str(),
                          slot.required ? "*" : "",
                          slot.expected_components);
          } else {
            std::snprintf(label, sizeof(label), "%s%s (any)",
                          slot.name.c_str(),
                          slot.required ? "*" : "");
          }
          draw->AddText(
              ImVec2(centre.x + 10.0f,
                     centre.y -
                         ImGui::CalcTextSize(label).y * 0.5f),
              slot.connected_from != 0
                  ? IM_COL32(215, 218, 226, 255)
                  : IM_COL32(160, 165, 178, 255),
              label);
          ++result.slots_shown;
        }
        const ImVec2 out_off = material_output_offset(node);
        if (out_off.x >= 0.0f) {
          const ImVec2 centre(min.x + out_off.x * state->zoom,
                              min.y + out_off.y * state->zoom);
          draw->AddCircleFilled(
              centre, 5.0f, IM_COL32(240, 200, 90, 255));
          const int components =
              material56::mat_static_output_components(
                  node.kind, node.params);
          char label[64];
          if (components > 0)
            std::snprintf(label, sizeof(label), "vec%d",
                          components);
          else
            std::snprintf(label, sizeof(label), "promoted");
          draw->AddText(
              ImVec2(centre.x - 10.0f -
                         ImGui::CalcTextSize(label).x,
                     centre.y -
                         ImGui::CalcTextSize(label).y * 0.5f),
              IM_COL32(240, 220, 170, 255), label);
        }
        const std::string summary =
            material_param_summary(node);
        draw->AddText(ImVec2(min.x + 8.0f,
                             max.y - kMaterialSlotRowHeight),
                      IM_COL32(180, 205, 220, 255),
                      summary.c_str());
        ++result.draw.rows_shown;
      }
      if (doc->nodes().empty())
        draw->AddText(
            ImVec2(origin.x + 12.0f, origin.y + 12.0f),
            IM_COL32(160, 165, 178, 255),
            "No material graph loaded (no nodes)");
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "* required slot; real GPU NOT_VERIFIED");
    // 144th cut: UV unwrap preview section
    // (islands / stretch / checker over authored
    // UV faces) inside this Material Editor panel;
    // not registered, registry stays 68.
    const uv144::SectionResult144 uv_section =
        uv144::render_section144(&state->uv144,
                                 &result.uv144_probe);
    if (!uv_section.error.empty() &&
        state->last_error.empty())
      state->last_error = uv_section.error;
    if (state->selected_node != 0) {
      const material56::EditorMatNode* selected =
          doc->find_node(state->selected_node);
      if (selected != nullptr)
        ImGui::Text("Selected #%u %s: %s", selected->id,
                    selected->label.c_str(),
                    material_param_summary(*selected).c_str());
    }
  }
  ImGui::End();
  return result;
}

// ---- Niagara System (particle) ---------------------
// Draw at most this many preview particles; the
// header still reports the full capped frame count.
inline constexpr std::size_t kMaxDrawnParticles = 1024;

struct ParticleState {
  // Legacy mirrors of the 140th-cut timeline
  // (preview_time_s = raw playhead, seed,
  // playing). External writes are adopted
  // through the validated timeline path at the
  // start of draw_particle_panel; the mirrors
  // are rewritten from the timeline each frame.
  double preview_time_s = 0.0;
  std::uint64_t seed = 1;
  bool playing = false;
  std::string last_error;
  // 140th cut: preview timeline section state
  // (section of this panel, registry stays 68).
  particle140::TimelineState140 timeline140;
};

struct ParticleResult {
  DrawResult draw;  // rows_shown = particles drawn
  std::size_t requested_count = 0;
  std::size_t particle_count = 0;  // after the data cap
  bool count_clamped = false;
  bool truncated = false;  // drawn < particle_count
  // 140th cut section result (post-edit sample)
  // and probe (timeline/hash readouts).
  particle140::SectionResult140 timeline140;
  particle140::Probe140 timeline140_probe;
};

// Emitter parameters edited through set_params
// (refusals by name, panel untouched), colour curve
// keys with a sampled gradient bar, and the
// deterministic software_preview frame projected
// x/y into the canvas. The preview is labelled
// software_preview and real GPU stays NOT_VERIFIED;
// a zero rate draws the empty state, not a fake plume.
inline ParticleResult draw_particle_panel(
    const char* window_title, ParticleState* state,
    particles57::ParticlePanel* panel) {
  ParticleResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels77NullRefused:particle";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    // 140th cut: adopt external writes to the
    // legacy mirrors through the validated
    // timeline path, then tick playback by the
    // frame delta (once stops at the duration,
    // loop wraps, pingpong reflects).
    particle140::TimelineState140& timeline =
        state->timeline140;
    if (state->seed != timeline.seed) {
      const std::string error =
          particle140::set_seed140(&timeline, state->seed);
      if (!error.empty()) state->last_error = error;
    }
    if (state->preview_time_s != timeline.raw_time_s) {
      std::string error;
      if (state->preview_time_s >= 0.0 &&
          state->preview_time_s <= timeline.duration_s)
        error = particle140::scrub_to140(
            &timeline, state->preview_time_s);
      else if (std::isfinite(state->preview_time_s) &&
               state->preview_time_s >= 0.0 &&
               state->preview_time_s <=
                   particle140::kMaxRawTimeS140) {
        particle140::TimelineState140 candidate = timeline;
        candidate.raw_time_s = state->preview_time_s;
        ++candidate.revision;
        error = particle140::validate_state140(candidate);
        if (error.empty()) timeline = candidate;
      } else {
        error = "Particle140RawTimeOutOfRange:raw_s=" +
                std::to_string(state->preview_time_s);
      }
      if (!error.empty()) state->last_error = error;
    }
    if (state->playing != timeline.playing) {
      const std::string error = particle140::set_playing140(
          &timeline, state->playing);
      if (!error.empty()) state->last_error = error;
    }
    if (timeline.playing) {
      const std::string error = particle140::tick140(
          &timeline,
          static_cast<double>(ImGui::GetIO().DeltaTime));
      if (!error.empty()) state->last_error = error;
    }
    ImGui::TextUnformatted("Niagara System");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(estimated alive %zu, revision %llu, "
        "software_preview)",
        panel->estimated_alive(),
        static_cast<unsigned long long>(panel->revision()));
    // Parameter sliders edit a copy; only a validated
    // copy replaces the panel params.
    particles57::EmitterParams params = panel->params();
    bool edited = false;
    const auto slider = [&edited](const char* label,
                                  double* value, double lo,
                                  double hi, const char* fmt) {
      float v = static_cast<float>(*value);
      ImGui::SetNextItemWidth(180.0f);
      if (ImGui::SliderFloat(label, &v,
                             static_cast<float>(lo),
                             static_cast<float>(hi), fmt)) {
        *value = static_cast<double>(v);
        edited = true;
      }
    };
    slider("Emission rate (/s)", &params.emission_rate, 0.0,
           particles57::kMaxEmissionRate, "%.0f");
    ImGui::SameLine();
    slider("Lifetime (s)", &params.lifetime_s,
           particles57::kMinLifetimeS,
           particles57::kMaxLifetimeS, "%.2f");
    slider("Speed", &params.speed, 0.0,
           particles57::kMaxSpeed, "%.2f");
    ImGui::SameLine();
    slider("Speed variance", &params.speed_variance, 0.0,
           1.0, "%.2f");
    slider("Size start", &params.size_start,
           particles57::kMinSize, particles57::kMaxSize,
           "%.3f");
    ImGui::SameLine();
    slider("Size end", &params.size_end,
           particles57::kMinSize, particles57::kMaxSize,
           "%.3f");
    slider("Gravity", &params.gravity,
           -particles57::kMaxGravity,
           particles57::kMaxGravity, "%.2f");
    ImGui::SameLine();
    slider("Spread (deg)", &params.spread_degrees, 0.0,
           180.0, "%.0f");
    if (edited)
      state->last_error = panel->set_params(params);
    if (!state->last_error.empty())
      ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                         "%s", state->last_error.c_str());
    // Colour curve: gradient sampled from the real
    // curve plus the key table.
    {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      const float width = ImGui::GetContentRegionAvail().x;
      const float height = ImGui::GetFrameHeight();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      constexpr int kSegments = 32;
      for (int i = 0; i < kSegments; ++i) {
        const double t =
            (static_cast<double>(i) + 0.5) / kSegments;
        const particles57::Rgba c = particles57::evaluate_color(
            panel->params().color_curve, t);
        draw->AddRectFilled(
            ImVec2(origin.x + width * static_cast<float>(i) /
                                  kSegments,
                   origin.y),
            ImVec2(origin.x +
                       width * static_cast<float>(i + 1) /
                           kSegments,
                   origin.y + height),
            IM_COL32(static_cast<int>(c.r * 255.0),
                     static_cast<int>(c.g * 255.0),
                     static_cast<int>(c.b * 255.0),
                     static_cast<int>(c.a * 255.0)));
      }
      draw->AddRect(origin,
                    ImVec2(origin.x + width, origin.y + height),
                    IM_COL32(90, 95, 110, 255));
      ImGui::Dummy(ImVec2(width, height));
    }
    for (const particles57::ColorKey& key :
         panel->params().color_curve)
      ImGui::TextDisabled(
          "colour key t=%.2f rgba (%.2f, %.2f, %.2f, %.2f)",
          key.t, key.r, key.g, key.b, key.a);
    // 140th cut: preview timeline section
    // (scrub / loop mode / seed) replacing the
    // old transport row. It returns the
    // post-edit deterministic sample; the
    // canvas below draws exactly that frame.
    result.timeline140 = particle140::render_section140(
        &state->timeline140, panel,
        &result.timeline140_probe);
    const particles57::PreviewFrame& preview =
        result.timeline140.sample.frame;
    result.requested_count = preview.requested_count;
    result.particle_count = preview.particle_count;
    result.count_clamped = preview.count_clamped;
    // Rewrite the legacy mirrors from the
    // timeline (raw playhead / seed / playing).
    state->preview_time_s = state->timeline140.raw_time_s;
    state->seed = state->timeline140.seed;
    state->playing = state->timeline140.playing;
    if (ImGui::BeginChild(
            "##particle_preview", ImVec2(0.0f, 220.0f), true,
            ImGuiWindowFlags_NoScrollbar)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      const ImVec2 size = ImGui::GetContentRegionAvail();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      draw->AddRectFilled(
          origin, ImVec2(origin.x + size.x, origin.y + size.y),
          IM_COL32(26, 28, 34, 255));
      // World extent from the emitter params so the
      // plume scale is honest, not auto-fitted per frame.
      const particles57::EmitterParams& p = panel->params();
      const double extent = std::max(
          1.0, p.speed * p.lifetime_s +
                   0.5 * std::fabs(p.gravity) * p.lifetime_s *
                       p.lifetime_s);
      const float scale = static_cast<float>(
          std::min(size.x, size.y) * 0.5 / extent);
      const ImVec2 emitter(origin.x + size.x * 0.5f,
                           origin.y + size.y * 0.75f);
      draw->AddLine(ImVec2(origin.x, emitter.y),
                    ImVec2(origin.x + size.x, emitter.y),
                    IM_COL32(60, 64, 76, 255));
      draw->AddLine(ImVec2(emitter.x, origin.y),
                    ImVec2(emitter.x, origin.y + size.y),
                    IM_COL32(60, 64, 76, 255));
      const std::size_t drawn = std::min(
          preview.particles.size(), kMaxDrawnParticles);
      result.truncated = drawn < preview.particles.size();
      for (std::size_t i = 0; i < drawn; ++i) {
        const particles57::PreviewParticle& particle =
            preview.particles[i];
        const ImVec2 centre(
            emitter.x +
                static_cast<float>(particle.x) * scale,
            emitter.y -
                static_cast<float>(particle.y) * scale);
        const float radius = std::clamp(
            static_cast<float>(particle.size) * scale, 1.0f,
            6.0f);
        draw->AddCircleFilled(
            centre, radius,
            IM_COL32(
                static_cast<int>(particle.color.r * 255.0),
                static_cast<int>(particle.color.g * 255.0),
                static_cast<int>(particle.color.b * 255.0),
                static_cast<int>(particle.color.a * 255.0)));
        ++result.draw.rows_shown;
      }
      draw->AddCircleFilled(emitter, 4.0f,
                            IM_COL32(255, 210, 90, 255));
      if (preview.particles.empty())
        draw->AddText(
            ImVec2(origin.x + 12.0f, origin.y + 12.0f),
            IM_COL32(160, 165, 178, 255),
            "No particles in preview (emission rate is 0)");
      else if (result.truncated) {
        char note[128];
        std::snprintf(note, sizeof(note),
                      "showing %zu of %zu particles", drawn,
                      preview.particles.size());
        draw->AddText(ImVec2(origin.x + 12.0f, origin.y + 12.0f),
                      IM_COL32(160, 165, 178, 255), note);
      }
    }
    ImGui::EndChild();
  }
  ImGui::End();
  return result;
}

// ---- Landscape (terrain_brush) ---------------------
struct TerrainState {
  terrain57::BrushSettings brush;
  double centre_x = 0.0;  // cell units
  double centre_y = 0.0;
  bool show_weight = false;  // false = height preview
  std::string last_error;
  std::string last_stroke;  // human-readable stroke report
  // 139th cut: brush falloff preview + strength
  // curve section state (section of this panel,
  // registry stays 68). The curve composes into
  // apply_terrain_brush through apply_stroke139.
  terrainbrush139::SectionState139 brush139;
};

struct TerrainResult {
  DrawResult draw;  // rows_shown = preview cells drawn
  double min_height = 0.0;
  double max_height = 0.0;
  std::size_t step = 1;  // preview downsample step
  // 139th cut section result (preview validity)
  // and probe (profile/prediction readouts).
  terrainbrush139::SectionResult139 brush139;
  terrainbrush139::Probe139 brush139_probe;
};

// The same calls the Apply/Undo/Redo buttons make, so
// headless tests drive the identical path.
inline terrain57::StrokeResult apply_terrain_brush(
    TerrainState* state, terrain57::TerrainBrushDoc* doc) {
  terrain57::StrokeResult stroke;
  if (state == nullptr || doc == nullptr) {
    stroke.error = "Panels77NullRefused:terrain_apply";
    return stroke;
  }
  // 139th cut: the strength curve (when enabled)
  // composes into the same stroke path; disabled
  // is the plain 57th-cut stroke.
  stroke = terrainbrush139::apply_stroke139(
      doc, state->centre_x, state->centre_y, state->brush,
      state->brush139.curve, state->brush139.curve_enabled);
  state->last_error = stroke.error;
  if (stroke.ok()) {
    if (state->brush139.curve_enabled)
      ++state->brush139.strokes_applied;
    char report[192];
    std::snprintf(
        report, sizeof(report),
        "stroke %s: %zu cells affected, %zu out of bounds, "
        "%zu height-clamped",
        terrain57::brush_mode_name(state->brush.mode),
        stroke.affected_cells, stroke.out_of_bounds_cells,
        stroke.height_clamped_cells);
    state->last_stroke = report;
  }
  return stroke;
}

inline terrain57::UndoResult undo_terrain_brush(
    TerrainState* state, terrain57::TerrainBrushDoc* doc) {
  terrain57::UndoResult undo;
  if (state == nullptr || doc == nullptr) {
    undo.error = "Panels77NullRefused:terrain_undo";
    return undo;
  }
  undo = doc->undo();
  state->last_error = undo.error;
  return undo;
}

inline terrain57::UndoResult redo_terrain_brush(
    TerrainState* state, terrain57::TerrainBrushDoc* doc) {
  terrain57::UndoResult redo;
  if (state == nullptr || doc == nullptr) {
    redo.error = "Panels77NullRefused:terrain_redo";
    return redo;
  }
  redo = doc->redo();
  state->last_error = redo.error;
  return redo;
}

namespace detail {
// Height colour ramp: deep blue -> green -> brown ->
// white over the normalised height t in [0,1].
inline ImU32 height_color(double t) {
  t = std::clamp(t, 0.0, 1.0);
  struct Stop {
    double t;
    int r, g, b;
  };
  constexpr Stop kStops[] = {{0.0, 40, 70, 140},
                             {0.35, 60, 140, 80},
                             {0.65, 150, 120, 70},
                             {1.0, 245, 245, 250}};
  for (std::size_t i = 1; i < 4; ++i) {
    if (t > kStops[i].t) continue;
    const double f = (t - kStops[i - 1].t) /
                     (kStops[i].t - kStops[i - 1].t);
    const auto mix = [f](int a, int b) {
      return static_cast<int>(a + (b - a) * f);
    };
    return IM_COL32(mix(kStops[i - 1].r, kStops[i].r),
                    mix(kStops[i - 1].g, kStops[i].g),
                    mix(kStops[i - 1].b, kStops[i].b), 255);
  }
  return IM_COL32(245, 245, 250, 255);
}
}  // namespace detail

// Brush controls plus a height/weight preview heatmap
// from the real grid (downsampled with the step
// disclosed), brush footprint overlay, click to place
// the centre, apply/undo/redo through the document
// API. An uninitialized document draws its empty
// state; no terrain is invented for it.
inline TerrainResult draw_terrain_brush(
    const char* window_title, TerrainState* state,
    terrain57::TerrainBrushDoc* doc) {
  TerrainResult result;
  if (state == nullptr || doc == nullptr) {
    result.draw.error = "Panels77NullRefused:terrain";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Landscape");
    ImGui::SameLine();
    if (doc->initialized())
      ImGui::TextDisabled(
          "(grid %zux%zu, %zu layers, undo %zu, redo %zu, "
          "revision %llu)",
          doc->width(), doc->height(), doc->layers(),
          doc->undo_depth(), doc->redo_depth(),
          static_cast<unsigned long long>(doc->revision()));
    else
      ImGui::TextDisabled("(no terrain grid initialized)");
    // Brush controls.
    const auto mode_combo = [&state]() {
      if (!ImGui::BeginCombo(
              "Mode",
              terrain57::brush_mode_name(state->brush.mode)))
        return;
      constexpr terrain57::BrushMode kModes[] = {
          terrain57::BrushMode::Raise,
          terrain57::BrushMode::Lower,
          terrain57::BrushMode::Smooth,
          terrain57::BrushMode::Flatten,
          terrain57::BrushMode::PaintWeight};
      for (terrain57::BrushMode mode : kModes)
        if (ImGui::Selectable(
                terrain57::brush_mode_name(mode),
                state->brush.mode == mode))
          state->brush.mode = mode;
      ImGui::EndCombo();
    };
    ImGui::SetNextItemWidth(150.0f);
    mode_combo();
    ImGui::SameLine();
    ImGui::SetNextItemWidth(150.0f);
    if (ImGui::BeginCombo(
            "Falloff",
            terrain57::falloff_name(state->brush.falloff))) {
      constexpr terrain57::FalloffCurve kCurves[] = {
          terrain57::FalloffCurve::Linear,
          terrain57::FalloffCurve::Smooth,
          terrain57::FalloffCurve::Constant};
      for (terrain57::FalloffCurve curve : kCurves)
        if (ImGui::Selectable(terrain57::falloff_name(curve),
                              state->brush.falloff == curve))
          state->brush.falloff = curve;
      ImGui::EndCombo();
    }
    float radius = static_cast<float>(state->brush.radius_cells);
    ImGui::SetNextItemWidth(180.0f);
    if (ImGui::SliderFloat(
            "Radius (cells)", &radius, 0.5f,
            static_cast<float>(terrain57::kMaxRadiusCells),
            "%.1f"))
      state->brush.radius_cells = radius;
    ImGui::SameLine();
    float strength = static_cast<float>(state->brush.strength);
    ImGui::SetNextItemWidth(180.0f);
    if (ImGui::SliderFloat(
            "Strength", &strength, 0.01f,
            static_cast<float>(terrain57::kMaxStrength),
            "%.2f"))
      state->brush.strength = strength;
    if (state->brush.mode == terrain57::BrushMode::Flatten) {
      float flatten =
          static_cast<float>(state->brush.flatten_height);
      ImGui::SetNextItemWidth(180.0f);
      if (ImGui::SliderFloat("Flatten height", &flatten,
                             -100.0f, 100.0f, "%.2f"))
        state->brush.flatten_height = flatten;
    }
    if (state->brush.mode ==
        terrain57::BrushMode::PaintWeight) {
      int layer = static_cast<int>(state->brush.target_layer);
      ImGui::SetNextItemWidth(180.0f);
      if (doc->layers() > 0 &&
          ImGui::SliderInt("Target layer", &layer, 0,
                           static_cast<int>(doc->layers()) - 1))
        state->brush.target_layer =
            static_cast<std::size_t>(std::max(layer, 0));
    }
    const std::string settings_error =
        terrain57::TerrainBrushDoc::validate_settings(
            state->brush, doc->layers());
    if (!settings_error.empty())
      ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                         "%s", settings_error.c_str());
    if (!doc->initialized()) {
      ImGui::TextDisabled(
          "No terrain grid initialized; brush settings "
          "above apply once a grid exists");
      // 139th cut section: curve editing and the
      // falloff preview work before a grid exists;
      // the stroke prediction stays unavailable.
      result.brush139 = terrainbrush139::render_section139(
          &state->brush139, state->brush, state->centre_x,
          state->centre_y, 0, 0, 0, &result.brush139_probe);
      ImGui::TextDisabled(
          "Real mouse / GPU terrain NOT_VERIFIED");
      ImGui::End();
      return result;
    }
    float centre_x = static_cast<float>(state->centre_x);
    float centre_y = static_cast<float>(state->centre_y);
    ImGui::SetNextItemWidth(180.0f);
    if (ImGui::SliderFloat(
            "Centre X", &centre_x, 0.0f,
            static_cast<float>(doc->width() - 1), "%.1f"))
      state->centre_x = centre_x;
    ImGui::SameLine();
    ImGui::SetNextItemWidth(180.0f);
    if (ImGui::SliderFloat(
            "Centre Y", &centre_y, 0.0f,
            static_cast<float>(doc->height() - 1), "%.1f"))
      state->centre_y = centre_y;
    if (ImGui::Button("Apply Stroke"))
      apply_terrain_brush(state, doc);
    ImGui::SameLine();
    if (ImGui::SmallButton("Undo"))
      undo_terrain_brush(state, doc);
    ImGui::SameLine();
    if (ImGui::SmallButton("Redo"))
      redo_terrain_brush(state, doc);
    ImGui::SameLine();
    ImGui::Checkbox("Weight preview", &state->show_weight);
    if (!state->last_stroke.empty())
      ImGui::TextDisabled("%s", state->last_stroke.c_str());
    if (!state->last_error.empty())
      ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                         "%s", state->last_error.c_str());
    // Real height range for the ramp and the report.
    double min_h = doc->height_at(0, 0);
    double max_h = min_h;
    for (std::size_t y = 0; y < doc->height(); ++y)
      for (std::size_t x = 0; x < doc->width(); ++x) {
        const double h = doc->height_at(x, y);
        min_h = std::min(min_h, h);
        max_h = std::max(max_h, h);
      }
    result.min_height = min_h;
    result.max_height = max_h;
    ImGui::TextDisabled(
        "Height range %.3g .. %.3g%s", min_h, max_h,
        state->show_weight ? " (showing target layer weight)"
                           : "");
    if (ImGui::BeginChild("##terrain_preview",
                          ImVec2(0.0f, 240.0f), true,
                          ImGuiWindowFlags_NoScrollbar)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      const ImVec2 size = ImGui::GetContentRegionAvail();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      // Downsample so at most ~96 cells per axis draw;
      // the step is reported, cells are real samples.
      const std::size_t step = std::max(
          std::size_t{1},
          std::max((doc->width() + 95) / 96,
                   (doc->height() + 95) / 96));
      result.step = step;
      const std::size_t cols = (doc->width() + step - 1) / step;
      const std::size_t rows =
          (doc->height() + step - 1) / step;
      const float cell_w = size.x / static_cast<float>(cols);
      const float cell_h = size.y / static_cast<float>(rows);
      const double span = max_h - min_h;
      for (std::size_t row = 0; row < rows; ++row) {
        for (std::size_t col = 0; col < cols; ++col) {
          const std::size_t x = col * step;
          const std::size_t y = row * step;
          ImU32 color;
          if (state->show_weight) {
            const double w = doc->weight_at(
                x, y,
                std::min(state->brush.target_layer,
                         doc->layers() - 1));
            const int v =
                static_cast<int>(std::clamp(w, 0.0, 1.0) *
                                 255.0);
            color = IM_COL32(v, v / 2, 255 - v, 255);
          } else {
            const double t =
                span > 0.0
                    ? (doc->height_at(x, y) - min_h) / span
                    : 0.5;
            color = detail::height_color(t);
          }
          draw->AddRectFilled(
              ImVec2(origin.x + col * cell_w,
                     origin.y + row * cell_h),
              ImVec2(origin.x + (col + 1) * cell_w + 1.0f,
                     origin.y + (row + 1) * cell_h + 1.0f),
              color);
          ++result.draw.rows_shown;
        }
      }
      // Brush footprint overlay at the centre.
      const float centre_px =
          origin.x + static_cast<float>(state->centre_x /
                                        doc->width()) *
                         size.x;
      const float centre_py =
          origin.y + static_cast<float>(state->centre_y /
                                        doc->height()) *
                         size.y;
      const float radius_px =
          static_cast<float>(state->brush.radius_cells /
                             doc->width()) *
          size.x;
      // 139th cut overlay: gradient rings + radius
      // ring + inner half-strength ring when the
      // preview builds; the plain footprint circle
      // stands when settings refuse by name above.
      terrainbrush139::BrushPreview139 preview139;
      const std::string preview139_error =
          terrainbrush139::build_preview139(
              state->brush, state->brush139.curve,
              state->brush139.curve_enabled, doc->layers(),
              &preview139);
      if (preview139_error.empty()) {
        const float radius_py =
            static_cast<float>(state->brush.radius_cells /
                               doc->height()) *
            size.y;
        terrainbrush139::draw_overlay139(
            draw, ImVec2(centre_px, centre_py), radius_px,
            preview139, state->brush139.show_gradient,
            state->brush139.ring_count, radius_py);
      } else {
        draw->AddCircle(ImVec2(centre_px, centre_py),
                        radius_px,
                        IM_COL32(255, 210, 90, 255), 0, 2.0f);
        draw->AddCircleFilled(ImVec2(centre_px, centre_py),
                              3.0f,
                              IM_COL32(255, 210, 90, 255));
      }
      if (step > 1) {
        char note[96];
        std::snprintf(note, sizeof(note),
                      "preview step %zu cells", step);
        draw->AddText(ImVec2(origin.x + 8.0f, origin.y + 8.0f),
                      IM_COL32(240, 242, 248, 255), note);
      }
      // Click places the brush centre.
      if (ImGui::IsWindowHovered() &&
          ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        const ImVec2 mouse = ImGui::GetMousePos();
        if (detail::point_in_rect(
                mouse, origin,
                ImVec2(origin.x + size.x, origin.y + size.y))) {
          state->centre_x = std::clamp(
              static_cast<double>(mouse.x - origin.x) /
                  size.x * static_cast<double>(doc->width()),
              0.0, static_cast<double>(doc->width() - 1));
          state->centre_y = std::clamp(
              static_cast<double>(mouse.y - origin.y) /
                  size.y * static_cast<double>(doc->height()),
              0.0, static_cast<double>(doc->height() - 1));
        }
      }
    }
    ImGui::EndChild();
    // 139th cut: brush falloff preview + strength
    // curve section inside this panel (not a new
    // panel; registry stays 68).
    result.brush139 = terrainbrush139::render_section139(
        &state->brush139, state->brush, state->centre_x,
        state->centre_y, doc->width(), doc->height(),
        doc->layers(), &result.brush139_probe);
    ImGui::TextDisabled("Real mouse / GPU terrain NOT_VERIFIED");
  }
  ImGui::End();
  return result;
}

// ---- Animation Blueprint (anim_blueprint) ----------
inline constexpr float kAnimStateWidth = 160.0f;
inline constexpr float kAnimStateHeight = 64.0f;

// Deterministic state-box layout: states sorted by id
// in a grid of at most three columns. The data layer
// stores no canvas positions, so this layout is a pure
// function of the sorted state ids.
inline ImVec2 anim_state_offset(std::size_t sorted_index) {
  const std::size_t col = sorted_index % 3;
  const std::size_t row = sorted_index / 3;
  return ImVec2(16.0f + static_cast<float>(col) *
                            (kAnimStateWidth + 70.0f),
                16.0f + static_cast<float>(row) *
                            (kAnimStateHeight + 56.0f));
}

struct AnimState77 {
  std::uint32_t selected_state = 0;       // 0 = none
  std::uint32_t selected_transition = 0;  // 0 = none
  bool playing = false;
  std::string last_error;
};

struct AnimResult {
  DrawResult draw;  // rows_shown = state boxes drawn
  std::size_t transitions_shown = 0;
  std::size_t parameters_shown = 0;
  std::size_t unreachable_shown = 0;
};

// State machine over anim57::AnimBlueprint: state
// boxes (entry/current/blending/unreachable marked,
// normalised clip weights), transition arrows labelled
// with condition, priority and blend duration,
// parameter editing through set_parameter, and
// advance/reset through the API (playing advances by
// the frame delta). An empty blueprint draws its
// empty state; no states are invented.
inline AnimResult draw_anim_blueprint(
    const char* window_title, AnimState77* state,
    anim57::AnimBlueprint* blueprint) {
  AnimResult result;
  if (state == nullptr || blueprint == nullptr) {
    result.draw.error = "Panels77NullRefused:anim_blueprint";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    if (state->playing && blueprint->entry_state() != 0) {
      const anim57::AdvanceResult advanced = blueprint->advance(
          static_cast<double>(ImGui::GetIO().DeltaTime));
      state->last_error = advanced.error;
    }
    ImGui::TextUnformatted("Animation Blueprint");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu states, %zu transitions, %zu parameters, "
        "revision %llu)",
        blueprint->states().size(),
        blueprint->transitions().size(),
        blueprint->parameters().size(),
        static_cast<unsigned long long>(blueprint->revision()));
    const anim57::AnimState* current =
        blueprint->find_state(blueprint->current_state());
    const anim57::AnimState* entry =
        blueprint->find_state(blueprint->entry_state());
    ImGui::TextDisabled(
        "Entry: %s   Current: %s%s",
        entry != nullptr ? entry->name.c_str() : "(not set)",
        current != nullptr ? current->name.c_str() : "(none)",
        blueprint->blending() ? " (blending)" : "");
    if (blueprint->blending()) {
      float progress =
          static_cast<float>(blueprint->blend_progress());
      ImGui::ProgressBar(progress, ImVec2(220.0f, 0.0f),
                         "blend");
    }
    const anim57::UnreachableReport unreachable =
        blueprint->unreachable_states();
    std::set<std::uint32_t> unreachable_ids;
    if (unreachable.ok()) {
      unreachable_ids.insert(unreachable.state_ids.begin(),
                             unreachable.state_ids.end());
      result.unreachable_shown = unreachable.state_ids.size();
      if (!unreachable.state_names.empty()) {
        std::string names = "Unreachable:";
        for (const std::string& name :
             unreachable.state_names)
          names += " " + name;
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.4f, 1.0f),
                           "%s", names.c_str());
      }
    } else if (!blueprint->states().empty()) {
      ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.4f, 1.0f),
                         "%s", unreachable.error.c_str());
    }
    if (ImGui::Button(state->playing ? "Pause" : "Play"))
      state->playing = !state->playing;
    ImGui::SameLine();
    if (ImGui::SmallButton("Step 0.1s")) {
      const anim57::AdvanceResult advanced =
          blueprint->advance(0.1);
      state->last_error = advanced.error;
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Reset"))
      state->last_error = blueprint->reset();
    if (!state->last_error.empty())
      ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                         "%s", state->last_error.c_str());
    // Parameters: edited through set_parameter so an
    // undeclared/non-finite value is refused by name.
    for (const auto& [name, value] : blueprint->parameters()) {
      double edited = value;
      ImGui::PushID(name.c_str());
      ImGui::SetNextItemWidth(180.0f);
      if (ImGui::InputDouble(name.c_str(), &edited, 0.1, 1.0,
                             "%.3f"))
        state->last_error =
            blueprint->set_parameter(name, edited);
      ImGui::PopID();
      ++result.parameters_shown;
    }
    // State canvas.
    std::vector<const anim57::AnimState*> sorted;
    for (const anim57::AnimState& s : blueprint->states())
      sorted.push_back(&s);
    std::sort(sorted.begin(), sorted.end(),
              [](const anim57::AnimState* a,
                 const anim57::AnimState* b) {
                return a->id < b->id;
              });
    const std::size_t canvas_rows =
        sorted.empty() ? 1 : (sorted.size() + 2) / 3;
    const float canvas_height =
        32.0f + static_cast<float>(canvas_rows) *
                    (kAnimStateHeight + 56.0f);
    if (ImGui::BeginChild(
            "##anim_canvas", ImVec2(0.0f, canvas_height), true,
            ImGuiWindowFlags_NoScrollbar)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      const ImVec2 size = ImGui::GetContentRegionAvail();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      detail::draw_canvas_backdrop(draw, origin, size, 0.0f,
                                   0.0f, 1.0f);
      std::map<std::uint32_t, ImVec2> centres;
      for (std::size_t i = 0; i < sorted.size(); ++i) {
        const ImVec2 off = anim_state_offset(i);
        centres[sorted[i]->id] =
            ImVec2(origin.x + off.x + kAnimStateWidth * 0.5f,
                   origin.y + off.y + kAnimStateHeight * 0.5f);
      }
      // Transition arrows under the state boxes.
      for (const anim57::AnimTransition& transition :
           blueprint->transitions()) {
        const auto from = centres.find(transition.from);
        const auto to = centres.find(transition.to);
        if (from == centres.end() || to == centres.end())
          continue;
        const bool selected =
            state->selected_transition == transition.id;
        const ImU32 color =
            selected ? IM_COL32(255, 210, 90, 255)
                     : IM_COL32(150, 190, 240, 255);
        draw->AddLine(from->second, to->second, color,
                      selected ? 3.0f : 2.0f);
        // Arrow head at the target box edge.
        const ImVec2 dir(to->second.x - from->second.x,
                         to->second.y - from->second.y);
        const float length =
            std::sqrt(dir.x * dir.x + dir.y * dir.y);
        if (length > 1.0f) {
          const ImVec2 unit(dir.x / length, dir.y / length);
          const ImVec2 tip(to->second.x - unit.x * 60.0f,
                           to->second.y - unit.y * 24.0f);
          const ImVec2 perp(-unit.y, unit.x);
          draw->AddTriangleFilled(
              tip,
              ImVec2(tip.x - unit.x * 12.0f + perp.x * 6.0f,
                     tip.y - unit.y * 12.0f + perp.y * 6.0f),
              ImVec2(tip.x - unit.x * 12.0f - perp.x * 6.0f,
                     tip.y - unit.y * 12.0f - perp.y * 6.0f),
              color);
        }
        char label[224];
        std::snprintf(
            label, sizeof(label), "%s %s %.3g (p%d, %.2fs)",
            transition.condition.parameter.c_str(),
            anim57::compare_op_name(transition.condition.op),
            transition.condition.threshold,
            transition.priority,
            transition.blend_duration_s);
        const ImVec2 mid((from->second.x + to->second.x) *
                             0.5f,
                         (from->second.y + to->second.y) *
                             0.5f);
        draw->AddText(
            ImVec2(mid.x -
                       ImGui::CalcTextSize(label).x * 0.5f,
                   mid.y - 18.0f),
            IM_COL32(200, 220, 245, 255), label);
        ++result.transitions_shown;
      }
      const std::map<std::uint32_t, double> weights =
          blueprint->current_state_weights();
      for (std::size_t i = 0; i < sorted.size(); ++i) {
        const anim57::AnimState& s = *sorted[i];
        const ImVec2 off = anim_state_offset(i);
        const ImVec2 min(origin.x + off.x, origin.y + off.y);
        const ImVec2 max(min.x + kAnimStateWidth,
                         min.y + kAnimStateHeight);
        const bool is_current =
            blueprint->current_state() == s.id;
        const bool is_entry =
            blueprint->entry_state() == s.id;
        const bool is_unreachable =
            unreachable_ids.count(s.id) > 0;
        draw->AddRectFilled(min, max,
                            IM_COL32(42, 45, 54, 255), 8.0f);
        draw->AddRect(
            min, max,
            state->selected_state == s.id
                ? IM_COL32(255, 210, 90, 255)
                : is_current
                      ? IM_COL32(120, 220, 160, 255)
                      : IM_COL32(90, 95, 110, 255),
            8.0f, 0,
            is_current || state->selected_state == s.id
                ? 2.0f
                : 1.0f);
        char title[224];
        std::snprintf(title, sizeof(title), "%s%s%s%s",
                      s.name.c_str(),
                      is_entry ? " [entry]" : "",
                      is_current ? " [current]" : "",
                      is_unreachable ? " [unreachable]" : "");
        draw->AddText(ImVec2(min.x + 8.0f, min.y + 6.0f),
                      is_unreachable
                          ? IM_COL32(240, 200, 120, 255)
                          : IM_COL32(240, 242, 248, 255),
                      title);
        const auto weight = weights.find(s.id);
        if (weight != weights.end()) {
          char weight_text[64];
          std::snprintf(weight_text, sizeof(weight_text),
                        "weight %.2f", weight->second);
          draw->AddText(ImVec2(min.x + 8.0f, min.y + 24.0f),
                        IM_COL32(150, 230, 180, 255),
                        weight_text);
        }
        std::string clips;
        for (const auto& [clip, clip_weight] :
             blueprint->state_clip_weights(s.id)) {
          char clip_text[128];
          std::snprintf(clip_text, sizeof(clip_text),
                        "%s %.2f  ", clip.c_str(),
                        clip_weight);
          clips += clip_text;
        }
        draw->AddText(ImVec2(min.x + 8.0f, min.y + 42.0f),
                      IM_COL32(180, 185, 198, 255),
                      clips.c_str());
        ++result.draw.rows_shown;
      }
      if (sorted.empty())
        draw->AddText(
            ImVec2(origin.x + 12.0f, origin.y + 12.0f),
            IM_COL32(160, 165, 178, 255),
            "No animation blueprint loaded (no states)");
      // Click selects a state box.
      if (ImGui::IsWindowHovered() &&
          ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        const ImVec2 mouse = ImGui::GetMousePos();
        state->selected_state = 0;
        for (std::size_t i = 0; i < sorted.size(); ++i) {
          const ImVec2 off = anim_state_offset(i);
          const ImVec2 min(origin.x + off.x, origin.y + off.y);
          const ImVec2 max(min.x + kAnimStateWidth,
                           min.y + kAnimStateHeight);
          if (detail::point_in_rect(mouse, min, max))
            state->selected_state = sorted[i]->id;
        }
      }
    }
    ImGui::EndChild();
    // Transition table: condition state is evaluated
    // against the live parameter values.
    if (!blueprint->transitions().empty() &&
        ImGui::BeginTable("##anim_transitions", 5,
                          ImGuiTableFlags_Borders |
                              ImGuiTableFlags_RowBg)) {
      ImGui::TableSetupColumn("From");
      ImGui::TableSetupColumn("To");
      ImGui::TableSetupColumn("Condition");
      ImGui::TableSetupColumn("Holds");
      ImGui::TableSetupColumn("Blend");
      ImGui::TableHeadersRow();
      for (const anim57::AnimTransition& transition :
           blueprint->transitions()) {
        const anim57::AnimState* from =
            blueprint->find_state(transition.from);
        const anim57::AnimState* to =
            blueprint->find_state(transition.to);
        const auto param = blueprint->parameters().find(
            transition.condition.parameter);
        const bool holds =
            param != blueprint->parameters().end() &&
            anim57::condition_holds(transition.condition,
                                    param->second);
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::PushID(static_cast<int>(transition.id));
        if (ImGui::Selectable(
                from != nullptr ? from->name.c_str() : "?",
                state->selected_transition == transition.id,
                ImGuiSelectableFlags_SpanAllColumns))
          state->selected_transition = transition.id;
        ImGui::PopID();
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(
            to != nullptr ? to->name.c_str() : "?");
        ImGui::TableSetColumnIndex(2);
        ImGui::Text("%s %s %.3g",
                    transition.condition.parameter.c_str(),
                    anim57::compare_op_name(
                        transition.condition.op),
                    transition.condition.threshold);
        ImGui::TableSetColumnIndex(3);
        ImGui::TextUnformatted(holds ? "yes" : "no");
        ImGui::TableSetColumnIndex(4);
        ImGui::Text("%.2fs (priority %d)",
                    transition.blend_duration_s,
                    transition.priority);
      }
      ImGui::EndTable();
    }
    ImGui::TextDisabled(
        "Real skeletal playback NOT_VERIFIED");
  }
  ImGui::End();
  return result;
}

}  // namespace wf::editor::panels77
