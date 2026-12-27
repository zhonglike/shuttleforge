#pragma once

// Shuttleforge editor step 29 (eightieth cut B
// group, 2026-12-26): fifth batch of real ImGui
// rendering for five registry panels that were
// data-layer stubs after the seventy-ninth cut.
// The five, by registry id (panel name in
// parentheses), each drawn from its existing data
// layer, never from invented rows:
//
//   character_skeleton (Character Skeleton)
//     -- character66 CharacterPanel: bone rows
//     (kind, parent, depth, length vs kind cap,
//     rest offset, joint limits / rest angle),
//     skin-vertex rows with influence weights, IK
//     chain rows, hierarchy tree canvas. Edited
//     through add/update/remove for bones, skin
//     vertices and IK chains; posed=false and pose
//     is refused by name, real skeleton playback
//     NOT_VERIFIED.
//   cloth (Cloth / Rope)         -- cloth66
//     ClothPanel: settings sliders (kind, gravity,
//     solver, damping, thickness, friction,
//     self-collision, wind), particle rows
//     (position, mass, pinned, degree), constraint
//     rows (rest vs authored distance, stiffness),
//     anchor rows, XY particle/constraint canvas.
//     Edited through set_settings and add/update/
//     remove for particles, constraints, anchors;
//     simulated=false and simulate is refused by
//     name, real cloth simulation NOT_VERIFIED.
//   destruction (Destruction)    -- destruction66
//     DestructionPanel: settings sliders (debris
//     cap, lifetime, gravity scale, chain
//     reaction), fragment rows (material, parent,
//     depth, volume, mass, density vs material
//     band), connection rows (strength, break
//     impulse, weakest marked), trigger rows,
//     hierarchy canvas with connection lines.
//     Edited through set_settings and add/update/
//     remove for fragments, connections, triggers;
//     fractured=false and fracture is refused by
//     name, real destruction simulation
//     NOT_VERIFIED.
//   streaming (World Streaming)  -- streaming67
//     StreamingPanel: settings sliders (chunk
//     size, load radius, hysteresis, resident
//     budgets, loads per frame), chunk rows (grid
//     cell, kind, memory, priority, pinned, centre
//     distance from the viewer), HLOD level rows
//     (distance band, detail ratio, merge group),
//     resident estimate for the viewer position,
//     top-down chunk-grid map with load/unload
//     radius circles. Edited through set_settings
//     and add/update/remove for chunks and HLOD
//     levels; streamed=false and stream is refused
//     by name, real streaming NOT_VERIFIED.
//   pcg (PCG Scatter)            -- pcg67 PcgPanel:
//     settings sliders (seed, area, instance cap),
//     rule rows (asset, kind, density vs kind cap
//     and spacing capacity, scale/slope ranges,
//     weight, candidates), exclusion-zone rows,
//     deterministic scatter preview counts per rule
//     (candidates / accepted / excluded / spacing
//     rejected; counts only, no instance points are
//     drawn or spawned), area canvas with exclusion
//     zones. Edited through set_settings and
//     add/update/remove for rules and zones;
//     generated=false and generate is refused by
//     name, real PCG generation NOT_VERIFIED.
//
// Window titles stay the window75 titles
// ("Title###panel_id") so the docking seed tab
// assignment still lands; the panel name above is
// the in-window heading. With these five, implemented
// panels are 25 (window75 + panels76 + panels77 +
// panels78 + panels79) + 5 = 30 of 65 and the
// remaining data-layer stubs are 35; stub_panels80
// below is the stub set EditorApp still submits as
// labelled stubs. Documents start empty (cloth /
// destruction / streaming / pcg settings at their
// data layers' own defaults, disclosed in the
// window) and draw their named empty states; nothing
// is fabricated to fill a panel (Add buttons author
// new rows with data-layer defaults on user action
// only). Caliber: kRealWindowVerified stays false
// -- the VM has no DISPLAY, real-window GUI
// rendering is NOT_VERIFIED, and real clicks are not
// verified either. What is verified headless
// (tests/test_editor80.cpp) is that each draw
// function submits real ImGui vertices/draw commands
// for real data-layer rows in a headless ImGui
// context. A3 stays unauthorized; no AiPolicy is
// widened. Header-only; the vendored ImGui is the
// docking branch (1.91.9b).

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_character66.h"
#include "weftforge/editor/editor_cloth66.h"
#include "weftforge/editor/editor_destruction66.h"
#include "weftforge/editor/editor_panels79.h"
#include "weftforge/editor/editor_pcg67.h"
#include "weftforge/editor/editor_skinweight143.h"
#include "weftforge/editor/editor_streaming67.h"

namespace wf::editor::panels80 {

namespace reg = registry73;
namespace win = window75;

inline constexpr bool kRealWindowVerified = false;
// A3 (AICL online channel) is not authorized and no
// AiPolicy is widened by rendering these panels;
// mirrors panels79's caliber flags.
inline constexpr bool kA3OnlineAuthorized =
    panels79::kA3OnlineAuthorized;
inline constexpr bool kAiPolicyWidened =
    panels79::kAiPolicyWidened;

// DrawResult / FrameStats are shared with panels76 so
// EditorApp handles every batch identically.
using DrawResult = panels76::DrawResult;
using FrameStats = panels76::FrameStats;
inline FrameStats collect_frame_stats() {
  return panels76::collect_frame_stats();
}

// ---- Rendered-panel registry -----------------------
struct RenderedPanel {
  const char* panel_id;
  const char* panel_name;
  const char* data_header;
};

inline constexpr RenderedPanel kRenderedPanels[] = {
    {"character_skeleton", "Character Skeleton",
     "editor_character66.h"},
    {"cloth", "Cloth / Rope", "editor_cloth66.h"},
    {"destruction", "Destruction",
     "editor_destruction66.h"},
    {"streaming", "World Streaming",
     "editor_streaming67.h"},
    {"pcg", "PCG Scatter", "editor_pcg67.h"}};

inline constexpr std::size_t kRenderedCount =
    sizeof(kRenderedPanels) / sizeof(kRenderedPanels[0]);

// Implemented total after this batch: window75 five
// plus panels76/77/78/79 twenty plus these five.
inline constexpr std::size_t kImplementedTotal =
    panels79::kImplementedTotal + kRenderedCount;

inline const RenderedPanel* find_rendered(
    const std::string& panel_id) {
  for (const RenderedPanel& panel : kRenderedPanels)
    if (panel_id == panel.panel_id) return &panel;
  return nullptr;
}

inline bool is_rendered80(const std::string& panel_id) {
  return find_rendered(panel_id) != nullptr;
}

// True when the panel has a real window from any
// batch so far (window75, panels76, panels77,
// panels78, panels79 or this batch).
inline bool is_rendered_any(const std::string& panel_id) {
  return panels79::is_rendered_any(panel_id) ||
         is_rendered80(panel_id);
}

// "" when every rendered id exists in the registry
// and none collides with an earlier batch's window
// (which would double-submit a panel).
inline std::string validate_rendered(
    const reg::PanelRegistry& registry) {
  const std::string registry_error =
      reg::validate_registry(registry);
  if (!registry_error.empty()) return registry_error;
  const std::string prior_error =
      panels79::validate_rendered(registry);
  if (!prior_error.empty()) return prior_error;
  for (const RenderedPanel& panel : kRenderedPanels) {
    if (reg::find_panel(registry, panel.panel_id) == nullptr)
      return std::string("Panels80UnknownPanelRefused:id=") +
             panel.panel_id;
    if (panels79::is_rendered_any(panel.panel_id))
      return std::string("Panels80AlreadyImplemented:id=") +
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
// data-layer stubs (panels79 stub set minus the five
// rendered here), in registry sorted order.
inline std::vector<reg::PanelEntry> stub_panels80(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       panels79::stub_panels79(registry, visibility))
    if (!is_rendered80(entry.panel_id)) out.push_back(entry);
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
        is_rendered80(entry.panel_id))
      out.push_back(entry);
  return out;
}

inline std::string describe_panels80(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  return "EditorPanels80 panels=" +
         std::to_string(registry.panels.size()) +
         " implemented=" + std::to_string(kImplementedTotal) +
         " rendered80=" + std::to_string(kRenderedCount) +
         " stubs_remaining=" +
         std::to_string(stub_remaining_count(registry)) +
         " stubs_shown=" +
         std::to_string(
             stub_panels80(registry, visibility).size()) +
         " rendered_shown=" +
         std::to_string(
             rendered_visible(registry, visibility).size()) +
         " window_open=false"
         " real_window=NOT_VERIFIED";
}

namespace detail {

inline bool slider_float(const char* label, float* value,
                         float lo, float hi,
                         const char* fmt) {
  ImGui::SetNextItemWidth(180.0f);
  return ImGui::SliderFloat(label, value, lo, hi, fmt);
}

inline bool slider_int(const char* label, int* value, int lo,
                       int hi) {
  ImGui::SetNextItemWidth(180.0f);
  return ImGui::SliderInt(label, value, lo, hi);
}

inline void error_line(const std::string& error) {
  if (!error.empty())
    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f), "%s",
                       error.c_str());
}

// First "<prefix>_<n>" id (n from *next) the exists
// predicate does not know; *next advances past it.
template <typename Exists>
std::string unique_id(const char* prefix, int* next,
                      Exists&& exists) {
  for (;;) {
    const std::string id =
        std::string(prefix) + "_" + std::to_string(*next);
    ++(*next);
    if (!exists(id)) return id;
  }
}

// Hierarchy canvas shared by the character skeleton
// and destruction fragments: one box per authored
// node, x by depth, y by leaf order (internal nodes
// centred over their children), parent lines, plus
// optional extra edges (destruction connections) in
// orange. Authored nodes only; returns nodes drawn.
struct TreeNode {
  std::string id;
  std::string parent_id;  // empty = root
  std::string caption;    // second line in the box
};

inline std::size_t draw_tree_canvas(
    const std::vector<TreeNode>& nodes,
    const std::vector<std::pair<std::string, std::string>>&
        extra_edges) {
  if (nodes.empty()) return 0;
  const std::size_t count = nodes.size();
  std::vector<int> parent(count, -1);
  std::vector<std::vector<std::size_t>> children(count);
  std::vector<std::size_t> roots;
  for (std::size_t i = 0; i < count; ++i) {
    if (nodes[i].parent_id.empty()) {
      roots.push_back(i);
      continue;
    }
    for (std::size_t j = 0; j < count; ++j)
      if (nodes[j].id == nodes[i].parent_id) {
        parent[i] = static_cast<int>(j);
        children[j].push_back(i);
        break;
      }
    if (parent[i] < 0) roots.push_back(i);
  }
  std::vector<int> depth(count, 0);
  std::vector<float> slot(count, 0.0f);
  float next_slot = 0.0f;
  int max_depth = 0;
  // Iterative DFS in authored order; a node is placed
  // after its children so parents centre over them.
  std::vector<std::pair<std::size_t, bool>> stack;
  for (std::size_t r = roots.size(); r-- > 0;)
    stack.emplace_back(roots[r], false);
  std::vector<char> seen(count, 0);
  while (!stack.empty()) {
    const auto [index, expanded] = stack.back();
    stack.pop_back();
    if (expanded) {
      if (children[index].empty()) {
        slot[index] = next_slot;
        next_slot += 1.0f;
      } else {
        float sum = 0.0f;
        for (std::size_t child : children[index])
          sum += slot[child];
        slot[index] =
            sum / static_cast<float>(children[index].size());
      }
      continue;
    }
    if (seen[index]) continue;
    seen[index] = 1;
    depth[index] = parent[index] < 0
                       ? 0
                       : depth[static_cast<std::size_t>(
                                 parent[index])] +
                             1;
    max_depth = std::max(max_depth, depth[index]);
    stack.emplace_back(index, true);
    for (std::size_t c = children[index].size(); c-- > 0;)
      stack.emplace_back(children[index][c], false);
  }
  const float cell_w = 132.0f;
  const float cell_h = 40.0f;
  const float width = (max_depth + 1) * cell_w;
  const float height =
      std::max(1.0f, next_slot) * cell_h + 8.0f;
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  ImDrawList* draw = ImGui::GetWindowDrawList();
  draw->AddRectFilled(
      origin, ImVec2(origin.x + width, origin.y + height),
      IM_COL32(26, 28, 34, 255));
  const auto centre = [&](std::size_t index) {
    return ImVec2(origin.x + depth[index] * cell_w +
                      cell_w * 0.5f,
                  origin.y + 4.0f + slot[index] * cell_h +
                      cell_h * 0.5f);
  };
  const auto index_of = [&](const std::string& id) {
    for (std::size_t i = 0; i < count; ++i)
      if (nodes[i].id == id) return static_cast<int>(i);
    return -1;
  };
  for (const auto& edge : extra_edges) {
    const int a = index_of(edge.first);
    const int b = index_of(edge.second);
    if (a < 0 || b < 0) continue;
    draw->AddLine(centre(static_cast<std::size_t>(a)),
                  centre(static_cast<std::size_t>(b)),
                  IM_COL32(240, 160, 80, 255), 1.5f);
  }
  for (std::size_t i = 0; i < count; ++i)
    if (parent[i] >= 0)
      draw->AddLine(
          centre(static_cast<std::size_t>(parent[i])),
          centre(i), IM_COL32(120, 200, 240, 255), 1.5f);
  for (std::size_t i = 0; i < count; ++i) {
    const ImVec2 c = centre(i);
    const ImVec2 lo(c.x - cell_w * 0.44f, c.y - cell_h * 0.4f);
    const ImVec2 hi(c.x + cell_w * 0.44f, c.y + cell_h * 0.4f);
    const bool is_root = parent[i] < 0;
    draw->AddRectFilled(lo, hi,
                        is_root ? IM_COL32(70, 60, 90, 255)
                                : IM_COL32(45, 58, 78, 255));
    draw->AddRect(lo, hi,
                  is_root ? IM_COL32(255, 210, 90, 255)
                          : IM_COL32(120, 130, 150, 255),
                  0.0f, 0, is_root ? 2.0f : 1.0f);
    draw->AddText(ImVec2(lo.x + 5.0f, lo.y + 3.0f),
                  IM_COL32(225, 230, 240, 255),
                  nodes[i].id.c_str());
    if (!nodes[i].caption.empty())
      draw->AddText(ImVec2(lo.x + 5.0f, lo.y + 18.0f),
                    IM_COL32(160, 165, 178, 255),
                    nodes[i].caption.c_str());
  }
  ImGui::Dummy(ImVec2(width, height));
  return count;
}

}  // namespace detail

// ---- Character Skeleton (character_skeleton) -------
struct CharacterState {
  std::string selected_bone;    // empty = none
  std::string selected_vertex;  // empty = none
  std::string selected_chain;   // empty = none
  int next_id = 1;
  std::string last_error;
  // 143rd cut: skin-weight painting section state
  // (paint vertices / locked bones / brush), drawn
  // below the IK chains.
  skinweight143::State143 skinweight143 =
      skinweight143::make_default_state143();
};

struct CharacterResult {
  DrawResult draw;  // rows = bones + vertices + chains
  std::size_t bones_shown = 0;
  std::size_t skin_vertices_shown = 0;
  std::size_t influences_shown = 0;
  std::size_t ik_chains_shown = 0;
  int max_depth_shown = 0;
  bool posed = false;  // nothing is posed here
  std::string validation_error;
  // 143rd cut: skin-weight painting section probe,
  // filled by draw_character_skeleton (section of
  // that panel, registry stays 68).
  skinweight143::Probe143 skinweight143_probe;
};

inline CharacterResult draw_character_skeleton(
    const char* window_title, CharacterState* state,
    character66::CharacterPanel* panel) {
  CharacterResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels80NullRefused:character_skeleton";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Character Skeleton");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu bones, %zu skin vertices, %zu IK chains; "
        "posed=false, real skeleton playback "
        "NOT_VERIFIED)",
        panel->bones.size(), panel->skin_vertices.size(),
        panel->ik_chains.size());
    result.validation_error =
        character66::validate_panel(*panel);
    result.posed = panel->posed;
    detail::error_line(result.validation_error);

    ImGui::TextUnformatted("Bones");
    if (panel->bones.empty())
      ImGui::TextDisabled(
          "No bones in this panel (empty document; add "
          "a root bone below, none is invented)");
    for (const character66::Bone& bone : panel->bones) {
      ImGui::PushID(bone.id.c_str());
      const int depth =
          character66::bone_depth(*panel, bone.id);
      char label[384];
      std::snprintf(
          label, sizeof(label),
          "%s [%s] parent %s depth %d length %.3g/%.3g m "
          "offset (%.3g, %.3g, %.3g)",
          bone.id.c_str(),
          character66::bone_kind_name(bone.kind),
          bone.parent_id.empty() ? "(root)"
                                 : bone.parent_id.c_str(),
          depth, static_cast<double>(bone.length_m),
          static_cast<double>(
              character66::length_cap_m(bone.kind)),
          static_cast<double>(bone.offset_x_m),
          static_cast<double>(bone.offset_y_m),
          static_cast<double>(bone.offset_z_m));
      if (ImGui::Selectable(label,
                            state->selected_bone == bone.id))
        state->selected_bone = bone.id;
      ImGui::TextDisabled(
          "  joint limits %.3g..%.3g deg, rest angle "
          "%.3g deg",
          static_cast<double>(bone.limit_min_deg),
          static_cast<double>(bone.limit_max_deg),
          static_cast<double>(bone.rest_angle_deg));
      result.max_depth_shown =
          std::max(result.max_depth_shown, depth);
      ++result.bones_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }

    if (panel->bones.empty()) {
      if (ImGui::SmallButton("Add Root Bone")) {
        character66::Bone bone;
        bone.id = detail::unique_id(
            "root", &state->next_id,
            [&](const std::string& id) {
              return panel->find_bone(id) != nullptr;
            });
        bone.kind = character66::BoneKind::Root;
        bone.length_m = 0.3f;
        bone.offset_y_m = 0.0f;
        state->last_error =
            character66::add_bone(panel, bone);
        if (state->last_error.empty())
          state->selected_bone = bone.id;
      }
    } else {
      const auto add_child =
          [&](character66::BoneKind kind, const char* prefix,
              float length_m) {
            const character66::Bone* parent =
                panel->find_bone(state->selected_bone);
            if (parent == nullptr)
              parent = &panel->bones.front();
            character66::Bone bone;
            bone.id = detail::unique_id(
                prefix, &state->next_id,
                [&](const std::string& id) {
                  return panel->find_bone(id) != nullptr;
                });
            bone.parent_id = parent->id;
            bone.kind = kind;
            bone.length_m = length_m;
            state->last_error =
                character66::add_bone(panel, bone);
            if (state->last_error.empty())
              state->selected_bone = bone.id;
          };
      if (ImGui::SmallButton("Add Spine Bone"))
        add_child(character66::BoneKind::Spine, "spine",
                  0.3f);
      ImGui::SameLine();
      if (ImGui::SmallButton("Add Limb Bone"))
        add_child(character66::BoneKind::Limb, "limb", 0.4f);
      ImGui::SameLine();
      if (ImGui::SmallButton("Add Head Bone"))
        add_child(character66::BoneKind::Head, "head", 0.25f);
      ImGui::SameLine();
      if (ImGui::SmallButton("Add Finger Bone"))
        add_child(character66::BoneKind::Finger, "finger",
                  0.08f);
      ImGui::TextDisabled(
          "(child bones are authored under the selected "
          "bone, or the first bone when none is selected)");
    }
    const character66::Bone* selected_bone =
        panel->find_bone(state->selected_bone);
    if (selected_bone != nullptr) {
      if (ImGui::SmallButton("Remove Selected Bone")) {
        state->last_error = character66::remove_bone(
            panel, state->selected_bone);
        if (state->last_error.empty())
          state->selected_bone.clear();
        selected_bone =
            panel->find_bone(state->selected_bone);
      }
    }
    if (selected_bone != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected bone: %s [%s]",
                  selected_bone->id.c_str(),
                  character66::bone_kind_name(
                      selected_bone->kind));
      character66::Bone edit = *selected_bone;
      bool edited = false;
      // Length bounded by the kind cap; limits/rest
      // bounded against each other so the triple
      // cannot deadlock on validation.
      edited |= detail::slider_float(
          "Length (m)", &edit.length_m, 0.01f,
          character66::length_cap_m(edit.kind), "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Offset X (m)", &edit.offset_x_m,
          -character66::kMaxOffsetM,
          character66::kMaxOffsetM, "%.3g");
      edited |= detail::slider_float(
          "Offset Y (m)", &edit.offset_y_m,
          -character66::kMaxOffsetM,
          character66::kMaxOffsetM, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Offset Z (m)", &edit.offset_z_m,
          -character66::kMaxOffsetM,
          character66::kMaxOffsetM, "%.3g");
      edited |= detail::slider_float(
          "Limit min (deg)", &edit.limit_min_deg, -180.0f,
          std::min(edit.limit_max_deg - 1.0f,
                   edit.rest_angle_deg),
          "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Limit max (deg)", &edit.limit_max_deg,
          std::max(edit.limit_min_deg + 1.0f,
                   edit.rest_angle_deg),
          180.0f, "%.3g");
      edited |= detail::slider_float(
          "Rest angle (deg)", &edit.rest_angle_deg,
          edit.limit_min_deg, edit.limit_max_deg, "%.3g");
      if (edited)
        state->last_error =
            character66::update_bone(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Skin vertices");
    if (panel->skin_vertices.empty())
      ImGui::TextDisabled(
          "No skin vertices in this panel (empty "
          "document; none is invented)");
    for (const character66::SkinVertex& vertex :
         panel->skin_vertices) {
      ImGui::PushID(vertex.id.c_str());
      std::string influences;
      for (const character66::SkinInfluence& influence :
           vertex.influences) {
        char part[128];
        std::snprintf(part, sizeof(part), "%s%s:%.3g",
                      influences.empty() ? "" : " ",
                      influence.bone_id.c_str(),
                      static_cast<double>(influence.weight));
        influences += part;
      }
      char label[384];
      std::snprintf(label, sizeof(label),
                    "%s influences %zu [%s] weight sum %.3g",
                    vertex.id.c_str(),
                    vertex.influences.size(),
                    influences.c_str(),
                    static_cast<double>(
                        character66::skin_weight_sum(vertex)));
      if (ImGui::Selectable(
              label, state->selected_vertex == vertex.id))
        state->selected_vertex = vertex.id;
      result.influences_shown += vertex.influences.size();
      ++result.skin_vertices_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (!panel->bones.empty() &&
        ImGui::SmallButton("Add Skin Vertex")) {
      character66::SkinVertex vertex;
      vertex.id = detail::unique_id(
          "vertex", &state->next_id,
          [&](const std::string& id) {
            return panel->find_skin_vertex(id) != nullptr;
          });
      const character66::Bone* bone =
          panel->find_bone(state->selected_bone);
      if (bone == nullptr) bone = &panel->bones.front();
      vertex.influences.push_back({bone->id, 1.0f});
      state->last_error =
          character66::add_skin_vertex(panel, vertex);
      if (state->last_error.empty())
        state->selected_vertex = vertex.id;
    }
    const character66::SkinVertex* selected_vertex =
        panel->find_skin_vertex(state->selected_vertex);
    if (selected_vertex != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Skin Vertex")) {
        state->last_error = character66::remove_skin_vertex(
            panel, state->selected_vertex);
        if (state->last_error.empty())
          state->selected_vertex.clear();
        selected_vertex =
            panel->find_skin_vertex(state->selected_vertex);
      }
    }
    if (selected_vertex != nullptr &&
        selected_vertex->influences.size() >= 2) {
      // First-influence weight slider; the remaining
      // weights rescale so the sum stays normalised.
      character66::SkinVertex edit = *selected_vertex;
      float first = edit.influences.front().weight;
      char weight_label[160];
      std::snprintf(weight_label, sizeof(weight_label),
                    "%s weight (others rescale)",
                    edit.influences.front().bone_id.c_str());
      if (detail::slider_float(weight_label, &first, 0.01f,
                               0.99f, "%.3g")) {
        double rest = 0.0;
        for (std::size_t i = 1; i < edit.influences.size();
             ++i)
          rest += edit.influences[i].weight;
        if (rest > 0.0) {
          const double scale =
              (1.0 - static_cast<double>(first)) / rest;
          edit.influences.front().weight = first;
          for (std::size_t i = 1; i < edit.influences.size();
               ++i)
            edit.influences[i].weight = static_cast<float>(
                edit.influences[i].weight * scale);
          state->last_error =
              character66::update_skin_vertex(panel, edit);
        }
      }
    }

    ImGui::Separator();
    ImGui::TextUnformatted("IK chains");
    if (panel->ik_chains.empty())
      ImGui::TextDisabled(
          "No IK chains in this panel (empty document; "
          "none is invented)");
    for (const character66::IkChain& chain :
         panel->ik_chains) {
      ImGui::PushID(chain.id.c_str());
      char label[384];
      std::snprintf(
          label, sizeof(label),
          "%s %s -> %s iterations %d tolerance %.3g m "
          "weight %.3g %s",
          chain.id.c_str(), chain.root_bone_id.c_str(),
          chain.end_bone_id.c_str(), chain.iterations,
          static_cast<double>(chain.tolerance_m),
          static_cast<double>(chain.weight),
          chain.enabled ? "enabled" : "disabled");
      if (ImGui::Selectable(label,
                            state->selected_chain == chain.id))
        state->selected_chain = chain.id;
      ++result.ik_chains_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    // Author a chain from the root bone to the
    // selected bone when the selection descends from
    // the root (the data layer refuses by name
    // otherwise, e.g. a duplicate pair).
    const character66::Bone* root_bone = nullptr;
    for (const character66::Bone& bone : panel->bones)
      if (bone.parent_id.empty()) root_bone = &bone;
    if (root_bone != nullptr && selected_bone != nullptr &&
        selected_bone->id != root_bone->id &&
        ImGui::SmallButton("Add IK Chain Root To Selected")) {
      character66::IkChain chain;
      chain.id = detail::unique_id(
          "ik", &state->next_id, [&](const std::string& id) {
            return panel->find_ik_chain(id) != nullptr;
          });
      chain.root_bone_id = root_bone->id;
      chain.end_bone_id = selected_bone->id;
      state->last_error =
          character66::add_ik_chain(panel, chain);
      if (state->last_error.empty())
        state->selected_chain = chain.id;
    }
    const character66::IkChain* selected_chain =
        panel->find_ik_chain(state->selected_chain);
    if (selected_chain != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove IK Chain")) {
        state->last_error = character66::remove_ik_chain(
            panel, state->selected_chain);
        if (state->last_error.empty())
          state->selected_chain.clear();
        selected_chain =
            panel->find_ik_chain(state->selected_chain);
      }
    }
    if (selected_chain != nullptr) {
      character66::IkChain edit = *selected_chain;
      bool edited = false;
      edited |= detail::slider_int("IK iterations",
                                   &edit.iterations, 1, 64);
      ImGui::SameLine();
      edited |= detail::slider_float(
          "IK tolerance (m)", &edit.tolerance_m, 0.0001f,
          0.1f, "%.3g");
      edited |= detail::slider_float(
          "IK weight", &edit.weight,
          edit.enabled ? 0.01f : 0.0f, 1.0f, "%.3g");
      ImGui::SameLine();
      edited |= ImGui::Checkbox("IK enabled", &edit.enabled);
      if (edited)
        state->last_error =
            character66::update_ik_chain(panel, edit);
    }

    // 143rd cut: skin-weight painting section
    // (brush add/subtract/smooth/replace over paint
    // vertices, locked bones, load/apply against
    // the skin vertices above) inside this
    // Character Skeleton panel; not registered,
    // registry stays 68.
    const skinweight143::SectionResult143 paint_section =
        skinweight143::render_section143(
            &state->skinweight143, panel,
            &result.skinweight143_probe);
    if (!paint_section.error.empty() &&
        state->last_error.empty())
      state->last_error = paint_section.error;

    // Hierarchy canvas (authored bones only).
    if (!panel->bones.empty()) {
      std::vector<detail::TreeNode> nodes;
      for (const character66::Bone& bone : panel->bones) {
        char caption[96];
        std::snprintf(caption, sizeof(caption), "%s %.3g m",
                      character66::bone_kind_name(bone.kind),
                      static_cast<double>(bone.length_m));
        nodes.push_back({bone.id, bone.parent_id, caption});
      }
      detail::draw_tree_canvas(nodes, {});
      ImGui::TextDisabled(
          "Bone hierarchy (yellow = root, lines = "
          "parent links; posed=false)");
    }
    const character66::CharacterReport report =
        character66::report_character(*panel);
    if (!report.ok()) {
      detail::error_line(report.error);
    } else {
      ImGui::TextDisabled(
          "Report: root %s, max depth %d, leaves %zu, "
          "influences %zu; posed=false (report only)",
          report.root_bone_id.empty()
              ? "(none)"
              : report.root_bone_id.c_str(),
          report.max_depth, report.leaf_count,
          report.total_influences);
    }
    if (ImGui::SmallButton("Pose"))
      state->last_error = character66::pose(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled("(refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        character66::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- Cloth / Rope (cloth) --------------------------
struct ClothState {
  std::string selected_particle;    // empty = none
  std::string selected_constraint;  // empty = none
  std::string selected_anchor;      // empty = none
  std::string link_a;  // first constraint endpoint
  int next_id = 1;
  std::string last_error;
};

struct ClothResult {
  DrawResult draw;  // rows = particles+constraints+anchors
  std::size_t particles_shown = 0;
  std::size_t constraints_shown = 0;
  std::size_t anchors_shown = 0;
  std::size_t pinned_shown = 0;
  bool simulated = false;  // no simulation runs here
  std::string validation_error;
};

inline ClothResult draw_cloth(const char* window_title,
                              ClothState* state,
                              cloth66::ClothPanel* panel) {
  ClothResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels80NullRefused:cloth";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Cloth / Rope");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%s, %zu particles, %zu constraints, %zu "
        "anchors; simulated=false, real cloth "
        "simulation NOT_VERIFIED)",
        cloth66::cloth_kind_name(panel->settings.kind),
        panel->particles.size(), panel->constraints.size(),
        panel->anchors.size());
    result.validation_error = cloth66::validate_panel(*panel);
    result.simulated = panel->simulated;
    detail::error_line(result.validation_error);

    // Settings (data-layer defaults until edited).
    {
      cloth66::ClothSettings edit = panel->settings;
      bool edited = false;
      ImGui::TextDisabled("Settings (data-layer defaults "
                          "until edited):");
      if (ImGui::SmallButton("Kind: Cloth")) {
        edit.kind = cloth66::ClothKind::Cloth;
        edited = true;
      }
      ImGui::SameLine();
      if (ImGui::SmallButton("Kind: Rope")) {
        edit.kind = cloth66::ClothKind::Rope;
        edited = true;
      }
      ImGui::SameLine();
      ImGui::TextDisabled("current kind %s",
                          cloth66::cloth_kind_name(edit.kind));
      edited |= detail::slider_float(
          "Gravity (m/s2)", &edit.gravity_mps2, -30.0f, 0.0f,
          "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_int("Solver iterations",
                                   &edit.iterations, 1, 64);
      edited |= detail::slider_int("Solver substeps",
                                   &edit.substeps, 1, 16);
      ImGui::SameLine();
      edited |= detail::slider_float("Damping", &edit.damping,
                                     0.0f, 0.99f, "%.3g");
      // Thickness floor lifts while self-collision is
      // on, so the pair cannot deadlock.
      edited |= detail::slider_float(
          "Thickness (m)", &edit.thickness_m,
          edit.self_collision
              ? cloth66::kMinSelfCollisionThicknessM
              : 0.0001f,
          0.1f, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float("Friction",
                                     &edit.friction, 0.0f,
                                     1.0f, "%.3g");
      edited |=
          ImGui::Checkbox("Self collision",
                          &edit.self_collision);
      // Wind: speed floor lifts while gustiness is
      // authored, direction stays a unit axis.
      edited |= detail::slider_float(
          "Wind speed (m/s)", &edit.wind.speed_mps,
          edit.wind.gustiness > 0.0f ? 0.1f : 0.0f,
          cloth66::kMaxWindSpeedMps, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Wind gustiness", &edit.wind.gustiness, 0.0f,
          edit.wind.speed_mps > 0.0f ? 1.0f : 0.0f, "%.3g");
      edited |= detail::slider_float(
          "Wind turbulence", &edit.wind.turbulence, 0.0f,
          1.0f, "%.3g");
      ImGui::SameLine();
      ImGui::TextDisabled(
          "wind direction (%.3g, %.3g, %.3g) unit",
          static_cast<double>(edit.wind.direction_x),
          static_cast<double>(edit.wind.direction_y),
          static_cast<double>(edit.wind.direction_z));
      const auto set_direction = [&](float x, float y,
                                     float z) {
        edit.wind.direction_x = x;
        edit.wind.direction_y = y;
        edit.wind.direction_z = z;
        edited = true;
      };
      if (ImGui::SmallButton("Wind +X"))
        set_direction(1.0f, 0.0f, 0.0f);
      ImGui::SameLine();
      if (ImGui::SmallButton("Wind -X"))
        set_direction(-1.0f, 0.0f, 0.0f);
      ImGui::SameLine();
      if (ImGui::SmallButton("Wind +Y"))
        set_direction(0.0f, 1.0f, 0.0f);
      ImGui::SameLine();
      if (ImGui::SmallButton("Wind +Z"))
        set_direction(0.0f, 0.0f, 1.0f);
      if (edited)
        state->last_error =
            cloth66::set_settings(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Particles");
    if (panel->particles.empty())
      ImGui::TextDisabled(
          "No particles in this panel (empty document; "
          "add one below, none is invented)");
    for (const cloth66::Particle& particle :
         panel->particles) {
      ImGui::PushID(particle.id.c_str());
      char label[320];
      std::snprintf(
          label, sizeof(label),
          "%s (%.3g, %.3g, %.3g) mass %.3g kg %s degree "
          "%zu%s",
          particle.id.c_str(),
          static_cast<double>(particle.x_m),
          static_cast<double>(particle.y_m),
          static_cast<double>(particle.z_m),
          static_cast<double>(particle.mass_kg),
          particle.pinned ? "pinned" : "free",
          cloth66::particle_degree(*panel, particle.id),
          state->link_a == particle.id ? " [link A]" : "");
      if (ImGui::Selectable(
              label, state->selected_particle == particle.id))
        state->selected_particle = particle.id;
      if (particle.pinned) ++result.pinned_shown;
      ++result.particles_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Add Particle")) {
      cloth66::Particle particle;
      particle.id = detail::unique_id(
          "particle", &state->next_id,
          [&](const std::string& id) {
            return panel->find_particle(id) != nullptr;
          });
      // Authored along +X so new particles never start
      // coincident with an existing constraint pair.
      particle.x_m =
          0.25f * static_cast<float>(panel->particles.size());
      particle.pinned = panel->particles.empty();
      state->last_error =
          cloth66::add_particle(panel, particle);
      if (state->last_error.empty())
        state->selected_particle = particle.id;
    }
    const cloth66::Particle* selected_particle =
        panel->find_particle(state->selected_particle);
    if (selected_particle != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Particle")) {
        state->last_error = cloth66::remove_particle(
            panel, state->selected_particle);
        if (state->last_error.empty()) {
          if (state->link_a == state->selected_particle)
            state->link_a.clear();
          state->selected_particle.clear();
        }
        selected_particle =
            panel->find_particle(state->selected_particle);
      }
      ImGui::SameLine();
      if (ImGui::SmallButton("Set Link A"))
        state->link_a = state->selected_particle;
      if (!state->link_a.empty() &&
          state->link_a != state->selected_particle) {
        ImGui::SameLine();
        if (ImGui::SmallButton("Add Constraint A-B")) {
          const cloth66::Particle* a =
              panel->find_particle(state->link_a);
          if (a != nullptr) {
            cloth66::Constraint constraint;
            constraint.id = detail::unique_id(
                "constraint", &state->next_id,
                [&](const std::string& id) {
                  return panel->find_constraint(id) != nullptr;
                });
            constraint.a_id = a->id;
            constraint.b_id = selected_particle->id;
            constraint.rest_length_m =
                cloth66::particle_distance_m(
                    *a, *selected_particle);
            state->last_error =
                cloth66::add_constraint(panel, constraint);
            if (state->last_error.empty())
              state->selected_constraint = constraint.id;
          }
        }
      }
      if (selected_particle->pinned) {
        ImGui::SameLine();
        if (ImGui::SmallButton("Add Anchor On Selected")) {
          cloth66::Anchor anchor;
          anchor.id = detail::unique_id(
              "anchor", &state->next_id,
              [&](const std::string& id) {
                return panel->find_anchor(id) != nullptr;
              });
          anchor.particle_id = selected_particle->id;
          anchor.x_m = selected_particle->x_m;
          anchor.y_m = selected_particle->y_m;
          anchor.z_m = selected_particle->z_m;
          state->last_error =
              cloth66::add_anchor(panel, anchor);
          if (state->last_error.empty())
            state->selected_anchor = anchor.id;
        }
      }
    }
    if (selected_particle != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected particle: %s",
                  selected_particle->id.c_str());
      cloth66::Particle edit = *selected_particle;
      bool edited = false;
      // Moving a constrained/anchored particle can
      // break rest-length or anchor-radius agreement;
      // the data layer refuses by name and the panel
      // (and slider) stays as authored.
      edited |= detail::slider_float("Particle X (m)",
                                     &edit.x_m, -100.0f,
                                     100.0f, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float("Particle Y (m)",
                                     &edit.y_m, -100.0f,
                                     100.0f, "%.3g");
      edited |= detail::slider_float("Particle Z (m)",
                                     &edit.z_m, -100.0f,
                                     100.0f, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Particle mass (kg)", &edit.mass_kg, 0.001f,
          cloth66::kMaxMassKg, "%.3g");
      edited |= ImGui::Checkbox("Pinned", &edit.pinned);
      if (edited)
        state->last_error =
            cloth66::update_particle(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Constraints");
    if (panel->constraints.empty())
      ImGui::TextDisabled(
          "No constraints in this panel (empty "
          "document; none is invented)");
    for (const cloth66::Constraint& constraint :
         panel->constraints) {
      ImGui::PushID(constraint.id.c_str());
      const cloth66::Particle* a =
          panel->find_particle(constraint.a_id);
      const cloth66::Particle* b =
          panel->find_particle(constraint.b_id);
      const float authored =
          (a != nullptr && b != nullptr)
              ? cloth66::particle_distance_m(*a, *b)
              : 0.0f;
      char label[384];
      std::snprintf(
          label, sizeof(label),
          "%s %s-%s rest %.3g m authored %.3g m "
          "stiffness %.3g damping %.3g",
          constraint.id.c_str(), constraint.a_id.c_str(),
          constraint.b_id.c_str(),
          static_cast<double>(constraint.rest_length_m),
          static_cast<double>(authored),
          static_cast<double>(constraint.stiffness),
          static_cast<double>(constraint.damping));
      if (ImGui::Selectable(
              label,
              state->selected_constraint == constraint.id))
        state->selected_constraint = constraint.id;
      ++result.constraints_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    const cloth66::Constraint* selected_constraint =
        panel->find_constraint(state->selected_constraint);
    if (selected_constraint != nullptr) {
      if (ImGui::SmallButton("Remove Constraint")) {
        state->last_error = cloth66::remove_constraint(
            panel, state->selected_constraint);
        if (state->last_error.empty())
          state->selected_constraint.clear();
        selected_constraint =
            panel->find_constraint(state->selected_constraint);
      }
    }
    if (selected_constraint != nullptr) {
      cloth66::Constraint edit = *selected_constraint;
      bool edited = false;
      const cloth66::Particle* a =
          panel->find_particle(edit.a_id);
      const cloth66::Particle* b =
          panel->find_particle(edit.b_id);
      if (a != nullptr && b != nullptr) {
        const float authored =
            cloth66::particle_distance_m(*a, *b);
        edited |= detail::slider_float(
            "Rest length (m)", &edit.rest_length_m,
            authored * 0.5f,
            std::min(cloth66::kMaxRestLengthM,
                     authored * 2.0f),
            "%.3g");
        ImGui::SameLine();
      }
      edited |= detail::slider_float(
          "Constraint stiffness", &edit.stiffness, 0.01f,
          1.0f, "%.3g");
      edited |= detail::slider_float(
          "Constraint damping", &edit.damping, 0.0f, 1.0f,
          "%.3g");
      if (edited)
        state->last_error =
            cloth66::update_constraint(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Anchors");
    if (panel->anchors.empty())
      ImGui::TextDisabled(
          "No anchors in this panel (empty document; "
          "none is invented)");
    for (const cloth66::Anchor& anchor : panel->anchors) {
      ImGui::PushID(anchor.id.c_str());
      char label[384];
      std::snprintf(
          label, sizeof(label),
          "%s -> %s centre (%.3g, %.3g, %.3g) radius "
          "%.3g m strength %.3g",
          anchor.id.c_str(), anchor.particle_id.c_str(),
          static_cast<double>(anchor.x_m),
          static_cast<double>(anchor.y_m),
          static_cast<double>(anchor.z_m),
          static_cast<double>(anchor.radius_m),
          static_cast<double>(anchor.strength));
      if (ImGui::Selectable(
              label, state->selected_anchor == anchor.id))
        state->selected_anchor = anchor.id;
      ++result.anchors_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    const cloth66::Anchor* selected_anchor =
        panel->find_anchor(state->selected_anchor);
    if (selected_anchor != nullptr) {
      if (ImGui::SmallButton("Remove Anchor")) {
        state->last_error = cloth66::remove_anchor(
            panel, state->selected_anchor);
        if (state->last_error.empty())
          state->selected_anchor.clear();
        selected_anchor =
            panel->find_anchor(state->selected_anchor);
      }
    }
    if (selected_anchor != nullptr) {
      cloth66::Anchor edit = *selected_anchor;
      bool edited = false;
      const cloth66::Particle* particle =
          panel->find_particle(edit.particle_id);
      float distance = 0.0f;
      if (particle != nullptr) {
        const float dx = particle->x_m - edit.x_m;
        const float dy = particle->y_m - edit.y_m;
        const float dz = particle->z_m - edit.z_m;
        distance = std::sqrt(dx * dx + dy * dy + dz * dz);
      }
      edited |= detail::slider_float(
          "Anchor radius (m)", &edit.radius_m,
          std::max(0.001f, distance),
          cloth66::kMaxAnchorRadiusM, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Anchor strength", &edit.strength, 0.01f, 1.0f,
          "%.3g");
      if (edited)
        state->last_error =
            cloth66::update_anchor(panel, edit);
    }

    // XY canvas of authored particles/constraints
    // (pinned yellow, anchors orange rings).
    if (!panel->particles.empty()) {
      float min_x = panel->particles.front().x_m;
      float max_x = min_x;
      float min_y = panel->particles.front().y_m;
      float max_y = min_y;
      for (const cloth66::Particle& particle :
           panel->particles) {
        min_x = std::min(min_x, particle.x_m);
        max_x = std::max(max_x, particle.x_m);
        min_y = std::min(min_y, particle.y_m);
        max_y = std::max(max_y, particle.y_m);
      }
      const float span_x = std::max(0.5f, max_x - min_x);
      const float span_y = std::max(0.5f, max_y - min_y);
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      const float width =
          std::min(ImGui::GetContentRegionAvail().x, 420.0f);
      const float height = 220.0f;
      ImDrawList* draw = ImGui::GetWindowDrawList();
      draw->AddRectFilled(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(26, 28, 34, 255));
      const auto project = [&](float x_m, float y_m) {
        return ImVec2(
            origin.x + 16.0f +
                (x_m - min_x) / span_x * (width - 32.0f),
            origin.y + height - 16.0f -
                (y_m - min_y) / span_y * (height - 32.0f));
      };
      for (const cloth66::Constraint& constraint :
           panel->constraints) {
        const cloth66::Particle* a =
            panel->find_particle(constraint.a_id);
        const cloth66::Particle* b =
            panel->find_particle(constraint.b_id);
        if (a == nullptr || b == nullptr) continue;
        draw->AddLine(project(a->x_m, a->y_m),
                      project(b->x_m, b->y_m),
                      IM_COL32(120, 200, 240, 255), 1.5f);
      }
      for (const cloth66::Anchor& anchor : panel->anchors) {
        const ImVec2 centre = project(anchor.x_m, anchor.y_m);
        draw->AddCircle(centre, 11.0f,
                        IM_COL32(240, 160, 80, 255), 0, 1.5f);
      }
      for (const cloth66::Particle& particle :
           panel->particles) {
        const ImVec2 point = project(particle.x_m,
                                     particle.y_m);
        draw->AddCircleFilled(
            point, 5.0f,
            particle.pinned ? IM_COL32(255, 210, 90, 255)
                            : IM_COL32(120, 200, 240, 255));
        draw->AddText(ImVec2(point.x + 7.0f, point.y - 6.0f),
                      IM_COL32(200, 205, 218, 255),
                      particle.id.c_str());
      }
      draw->AddRect(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(90, 95, 110, 255));
      ImGui::Dummy(ImVec2(width, height));
      ImGui::TextDisabled(
          "Particles XY (yellow = pinned, orange ring = "
          "anchor; simulated=false)");
    }
    const cloth66::ClothReport report =
        cloth66::report_cloth(*panel);
    if (!report.ok()) {
      detail::error_line(report.error);
    } else {
      ImGui::TextDisabled(
          "Report: pinned %zu, total mass %.3g kg, total "
          "rest length %.3g m, average stiffness %.3g, "
          "wind %.3g m/s; simulated=false (report only)",
          report.pinned_count, report.total_mass_kg,
          report.total_rest_length_m,
          static_cast<double>(report.average_stiffness),
          static_cast<double>(report.wind_speed_mps));
    }
    if (ImGui::SmallButton("Simulate"))
      state->last_error = cloth66::simulate(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled("(refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        cloth66::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- Destruction (destruction) ---------------------
struct DestructionState {
  std::string selected_fragment;    // empty = none
  std::string selected_connection;  // empty = none
  std::string selected_trigger;     // empty = none
  std::string link_a;  // first connection endpoint
  int next_id = 1;
  std::string last_error;
};

struct DestructionResult {
  DrawResult draw;  // rows = fragments+connections+triggers
  std::size_t fragments_shown = 0;
  std::size_t connections_shown = 0;
  std::size_t triggers_shown = 0;
  std::size_t roots_shown = 0;
  std::string weakest_connection_id;
  float weakest_strength_n = 0.0f;
  bool fractured = false;  // nothing fractures here
  std::string validation_error;
};

// A new root fragment of the given material with
// data-layer volume and a band-centred mass, so it
// validates as authored.
inline destruction66::Fragment default_fragment(
    const std::string& id, destruction66::Material material) {
  destruction66::Fragment fragment;
  fragment.id = id;
  fragment.material = material;
  float lo = 0.0f, hi = 0.0f;
  destruction66::density_band_kg_m3(material, &lo, &hi);
  fragment.mass_kg = 0.5f * (lo + hi) * fragment.volume_m3;
  return fragment;
}

inline DestructionResult draw_destruction(
    const char* window_title, DestructionState* state,
    destruction66::DestructionPanel* panel) {
  DestructionResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels80NullRefused:destruction";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Destruction");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu fragments, %zu connections, %zu triggers; "
        "fractured=false, real destruction simulation "
        "NOT_VERIFIED)",
        panel->fragments.size(), panel->connections.size(),
        panel->triggers.size());
    result.validation_error =
        destruction66::validate_panel(*panel);
    result.fractured = panel->fractured;
    detail::error_line(result.validation_error);
    const destruction66::DestructionReport report =
        destruction66::report_destruction(*panel);
    result.weakest_connection_id =
        report.weakest_connection_id;
    result.weakest_strength_n = report.weakest_strength_n;

    // Settings (data-layer defaults until edited).
    {
      destruction66::DestructionSettings edit =
          panel->settings;
      bool edited = false;
      ImGui::TextDisabled("Settings (data-layer defaults "
                          "until edited):");
      // Debris cap floor is the authored fragment
      // count, so the slider cannot author an
      // over-cap panel.
      edited |= detail::slider_int(
          "Max debris count", &edit.max_debris_count,
          std::max(1, static_cast<int>(panel->fragments.size())),
          static_cast<int>(destruction66::kMaxFragments));
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Debris lifetime (s)", &edit.debris_lifetime_s,
          0.1f, 300.0f, "%.3g");
      edited |= detail::slider_float(
          "Gravity scale", &edit.gravity_scale, 0.0f, 4.0f,
          "%.3g");
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Chain reaction",
                                &edit.chain_reaction);
      if (edited)
        state->last_error =
            destruction66::set_settings(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Fragments");
    if (panel->fragments.empty())
      ImGui::TextDisabled(
          "No fragments in this panel (empty document; "
          "add one below, none is invented)");
    for (const destruction66::Fragment& fragment :
         panel->fragments) {
      ImGui::PushID(fragment.id.c_str());
      float band_lo = 0.0f, band_hi = 0.0f;
      destruction66::density_band_kg_m3(fragment.material,
                                        &band_lo, &band_hi);
      char label[384];
      std::snprintf(
          label, sizeof(label),
          "%s [%s] parent %s depth %d volume %.3g m3 "
          "mass %.3g kg density %.3g (band %.3g..%.3g) "
          "kg/m3%s",
          fragment.id.c_str(),
          destruction66::material_name(fragment.material),
          fragment.parent_id.empty()
              ? "(root)"
              : fragment.parent_id.c_str(),
          destruction66::fragment_depth(*panel, fragment.id),
          static_cast<double>(fragment.volume_m3),
          static_cast<double>(fragment.mass_kg),
          static_cast<double>(
              destruction66::fragment_density_kg_m3(
                  fragment)),
          static_cast<double>(band_lo),
          static_cast<double>(band_hi),
          state->link_a == fragment.id ? " [link A]" : "");
      if (ImGui::Selectable(
              label,
              state->selected_fragment == fragment.id))
        state->selected_fragment = fragment.id;
      if (fragment.parent_id.empty()) ++result.roots_shown;
      ++result.fragments_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    const auto add_root =
        [&](destruction66::Material material,
            const char* prefix) {
          const std::string id = detail::unique_id(
              prefix, &state->next_id,
              [&](const std::string& candidate) {
                return panel->find_fragment(candidate) !=
                       nullptr;
              });
          state->last_error = destruction66::add_fragment(
              panel, default_fragment(id, material));
          if (state->last_error.empty())
            state->selected_fragment = id;
        };
    if (ImGui::SmallButton("Add Wood"))
      add_root(destruction66::Material::Wood, "wood");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Stone"))
      add_root(destruction66::Material::Stone, "stone");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Metal"))
      add_root(destruction66::Material::Metal, "metal");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Glass"))
      add_root(destruction66::Material::Glass, "glass");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Concrete"))
      add_root(destruction66::Material::Concrete,
               "concrete");
    const destruction66::Fragment* selected_fragment =
        panel->find_fragment(state->selected_fragment);
    if (selected_fragment != nullptr) {
      if (ImGui::SmallButton("Add Child Fragment")) {
        destruction66::Fragment child = default_fragment(
            detail::unique_id(
                "fragment", &state->next_id,
                [&](const std::string& id) {
                  return panel->find_fragment(id) != nullptr;
                }),
            selected_fragment->material);
        child.parent_id = selected_fragment->id;
        state->last_error =
            destruction66::add_fragment(panel, child);
        if (state->last_error.empty())
          state->selected_fragment = child.id;
        selected_fragment =
            panel->find_fragment(state->selected_fragment);
      }
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Fragment")) {
        state->last_error = destruction66::remove_fragment(
            panel, state->selected_fragment);
        if (state->last_error.empty()) {
          if (state->link_a == state->selected_fragment)
            state->link_a.clear();
          state->selected_fragment.clear();
        }
        selected_fragment =
            panel->find_fragment(state->selected_fragment);
      }
      if (selected_fragment != nullptr) {
        ImGui::SameLine();
        if (ImGui::SmallButton("Set Link A"))
          state->link_a = state->selected_fragment;
        if (!state->link_a.empty() &&
            state->link_a != state->selected_fragment) {
          ImGui::SameLine();
          if (ImGui::SmallButton("Add Connection A-B")) {
            destruction66::Connection connection;
            connection.id = detail::unique_id(
                "connection", &state->next_id,
                [&](const std::string& id) {
                  return panel->find_connection(id) != nullptr;
                });
            connection.a_id = state->link_a;
            connection.b_id = state->selected_fragment;
            state->last_error =
                destruction66::add_connection(panel,
                                              connection);
            if (state->last_error.empty())
              state->selected_connection = connection.id;
          }
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Add Trigger On Selected")) {
          // Threshold authored reachable: under the
          // weakest touching break impulse, and not a
          // duplicate threshold on this fragment.
          float threshold = 100.0f;
          for (const destruction66::Connection& connection :
               panel->connections)
            if (connection.a_id == selected_fragment->id ||
                connection.b_id == selected_fragment->id)
              threshold = std::min(
                  threshold, connection.break_impulse_ns);
          for (int guard = 0; guard < 16; ++guard) {
            bool duplicate = false;
            for (const destruction66::Trigger& trigger :
                 panel->triggers)
              if (trigger.fragment_id ==
                      selected_fragment->id &&
                  trigger.threshold_impulse_ns == threshold)
                duplicate = true;
            if (!duplicate) break;
            threshold *= 0.5f;
          }
          destruction66::Trigger trigger;
          trigger.id = detail::unique_id(
              "trigger", &state->next_id,
              [&](const std::string& id) {
                return panel->find_trigger(id) != nullptr;
              });
          trigger.fragment_id = selected_fragment->id;
          trigger.threshold_impulse_ns = threshold;
          state->last_error =
              destruction66::add_trigger(panel, trigger);
          if (state->last_error.empty())
            state->selected_trigger = trigger.id;
        }
      }
    }
    if (selected_fragment != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected fragment: %s [%s]",
                  selected_fragment->id.c_str(),
                  destruction66::material_name(
                      selected_fragment->material));
      destruction66::Fragment edit = *selected_fragment;
      bool edited = false;
      // Volume/mass bounded against each other through
      // the material density band, so the pair cannot
      // deadlock on validation.
      float band_lo = 0.0f, band_hi = 0.0f;
      destruction66::density_band_kg_m3(edit.material,
                                        &band_lo, &band_hi);
      edited |= detail::slider_float(
          "Volume (m3)", &edit.volume_m3,
          edit.mass_kg / band_hi,
          std::min(destruction66::kMaxVolumeM3,
                   edit.mass_kg / band_lo),
          "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Mass (kg)", &edit.mass_kg,
          band_lo * edit.volume_m3,
          std::min(destruction66::kMaxMassKg,
                   band_hi * edit.volume_m3),
          "%.3g");
      if (edited)
        state->last_error =
            destruction66::update_fragment(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Connections");
    if (panel->connections.empty())
      ImGui::TextDisabled(
          "No connections in this panel (empty "
          "document; none is invented)");
    for (const destruction66::Connection& connection :
         panel->connections) {
      ImGui::PushID(connection.id.c_str());
      char label[384];
      std::snprintf(
          label, sizeof(label),
          "%s %s-%s strength %.3g N break impulse %.3g "
          "N s%s",
          connection.id.c_str(), connection.a_id.c_str(),
          connection.b_id.c_str(),
          static_cast<double>(connection.strength_n),
          static_cast<double>(connection.break_impulse_ns),
          connection.id == report.weakest_connection_id
              ? " [weakest]"
              : "");
      if (ImGui::Selectable(
              label,
              state->selected_connection == connection.id))
        state->selected_connection = connection.id;
      ++result.connections_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    const destruction66::Connection* selected_connection =
        panel->find_connection(state->selected_connection);
    if (selected_connection != nullptr) {
      if (ImGui::SmallButton("Remove Connection")) {
        state->last_error =
            destruction66::remove_connection(
                panel, state->selected_connection);
        if (state->last_error.empty())
          state->selected_connection.clear();
        selected_connection = panel->find_connection(
            state->selected_connection);
      }
    }
    if (selected_connection != nullptr) {
      destruction66::Connection edit = *selected_connection;
      bool edited = false;
      // Break-impulse floor is the largest trigger
      // threshold on either endpoint, so lowering it
      // cannot strand a trigger unreachable.
      float threshold_floor = 0.001f;
      for (const destruction66::Trigger& trigger :
           panel->triggers)
        if (trigger.fragment_id == edit.a_id ||
            trigger.fragment_id == edit.b_id)
          threshold_floor = std::max(
              threshold_floor, trigger.threshold_impulse_ns);
      edited |= detail::slider_float(
          "Strength (N)", &edit.strength_n, 1.0f,
          destruction66::kMaxStrengthN, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Break impulse (N s)", &edit.break_impulse_ns,
          threshold_floor, destruction66::kMaxImpulseNs,
          "%.3g");
      if (edited)
        state->last_error =
            destruction66::update_connection(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Triggers");
    if (panel->triggers.empty())
      ImGui::TextDisabled(
          "No triggers in this panel (empty document; "
          "none is invented)");
    for (const destruction66::Trigger& trigger :
         panel->triggers) {
      ImGui::PushID(trigger.id.c_str());
      char label[384];
      std::snprintf(
          label, sizeof(label),
          "%s -> %s threshold %.3g N s damage x%.3g %s",
          trigger.id.c_str(), trigger.fragment_id.c_str(),
          static_cast<double>(trigger.threshold_impulse_ns),
          static_cast<double>(trigger.damage_multiplier),
          trigger.enabled ? "enabled" : "disabled");
      if (ImGui::Selectable(
              label, state->selected_trigger == trigger.id))
        state->selected_trigger = trigger.id;
      ++result.triggers_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    const destruction66::Trigger* selected_trigger =
        panel->find_trigger(state->selected_trigger);
    if (selected_trigger != nullptr) {
      if (ImGui::SmallButton("Remove Trigger")) {
        state->last_error = destruction66::remove_trigger(
            panel, state->selected_trigger);
        if (state->last_error.empty())
          state->selected_trigger.clear();
        selected_trigger =
            panel->find_trigger(state->selected_trigger);
      }
    }
    if (selected_trigger != nullptr) {
      destruction66::Trigger edit = *selected_trigger;
      bool edited = false;
      // Threshold cap is the weakest break impulse
      // touching the fragment (reachable rule).
      float threshold_cap = destruction66::kMaxImpulseNs;
      for (const destruction66::Connection& connection :
           panel->connections)
        if (connection.a_id == edit.fragment_id ||
            connection.b_id == edit.fragment_id)
          threshold_cap = std::min(
              threshold_cap, connection.break_impulse_ns);
      edited |= detail::slider_float(
          "Threshold impulse (N s)",
          &edit.threshold_impulse_ns, 0.001f, threshold_cap,
          "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Damage multiplier", &edit.damage_multiplier,
          edit.enabled ? 0.01f : 0.0f,
          destruction66::kMaxDamageMultiplier, "%.3g");
      edited |=
          ImGui::Checkbox("Trigger enabled", &edit.enabled);
      if (edited)
        state->last_error =
            destruction66::update_trigger(panel, edit);
    }

    // Hierarchy canvas with connection lines
    // (authored fragments/connections only).
    if (!panel->fragments.empty()) {
      std::vector<detail::TreeNode> nodes;
      for (const destruction66::Fragment& fragment :
           panel->fragments) {
        char caption[96];
        std::snprintf(
            caption, sizeof(caption), "%s %.3g kg",
            destruction66::material_name(fragment.material),
            static_cast<double>(fragment.mass_kg));
        nodes.push_back(
            {fragment.id, fragment.parent_id, caption});
      }
      std::vector<std::pair<std::string, std::string>> edges;
      for (const destruction66::Connection& connection :
           panel->connections)
        edges.emplace_back(connection.a_id, connection.b_id);
      detail::draw_tree_canvas(nodes, edges);
      ImGui::TextDisabled(
          "Fragment hierarchy (yellow = root, blue = "
          "parent, orange = connection; "
          "fractured=false)");
    }
    if (!report.ok()) {
      detail::error_line(report.error);
    } else {
      ImGui::TextDisabled(
          "Report: roots %zu, leaves %zu, max depth %d, "
          "total mass %.3g kg, total volume %.3g m3, "
          "weakest connection %s (%.3g N), debris cap "
          "%d; fractured=false (report only)",
          report.root_count, report.leaf_count,
          report.max_depth, report.total_mass_kg,
          report.total_volume_m3,
          report.weakest_connection_id.empty()
              ? "(none)"
              : report.weakest_connection_id.c_str(),
          static_cast<double>(report.weakest_strength_n),
          report.max_debris_count);
    }
    if (ImGui::SmallButton("Fracture"))
      state->last_error = destruction66::fracture(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled("(refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        destruction66::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- World Streaming (streaming) -------------------
struct StreamingState {
  std::string selected_chunk;  // empty = none
  std::string selected_hlod;   // empty = none
  float viewer_x_m = 0.0f;
  float viewer_z_m = 0.0f;
  bool keep_hysteresis_band = false;
  int next_id = 1;
  std::string last_error;
};

struct StreamingResult {
  DrawResult draw;  // rows = chunks + HLOD levels
  std::size_t chunks_shown = 0;
  std::size_t hlod_levels_shown = 0;
  std::size_t pinned_shown = 0;
  std::size_t resident_estimate_chunks = 0;
  std::uint64_t resident_estimate_bytes = 0;
  bool estimate_ok = false;
  bool streamed = false;  // nothing streams here
  std::string validation_error;
};

inline StreamingResult draw_streaming(
    const char* window_title, StreamingState* state,
    streaming67::StreamingPanel* panel) {
  StreamingResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels80NullRefused:streaming";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("World Streaming");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu chunks, %zu HLOD levels; streamed=false, "
        "real streaming NOT_VERIFIED)",
        panel->chunks.size(), panel->hlod_levels.size());
    result.validation_error =
        streaming67::validate_panel(*panel);
    result.streamed = panel->streamed;
    detail::error_line(result.validation_error);

    // Settings (data-layer defaults until edited).
    // Chunk size / load radius / hysteresis bounded
    // against each other and the radius cap; resident
    // budgets floored at the pinned totals, so the
    // sliders cannot author a refused panel.
    {
      streaming67::StreamingSettings edit = panel->settings;
      bool edited = false;
      ImGui::TextDisabled("Settings (data-layer defaults "
                          "until edited):");
      edited |= detail::slider_float(
          "Chunk size (m)", &edit.chunk_size_m, 1.0f,
          std::min(streaming67::kMaxChunkSizeM,
                   edit.load_radius_m),
          "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Load radius (m)", &edit.load_radius_m,
          std::max(edit.chunk_size_m, edit.hysteresis_m),
          streaming67::kMaxRadiusM - edit.hysteresis_m,
          "%.3g");
      edited |= detail::slider_float(
          "Hysteresis (m)", &edit.hysteresis_m, 1.0f,
          std::min(edit.load_radius_m,
                   streaming67::kMaxRadiusM -
                       edit.load_radius_m),
          "%.3g");
      ImGui::SameLine();
      ImGui::TextDisabled(
          "unload radius %.3g m",
          static_cast<double>(
              streaming67::unload_radius_m(edit)));
      int max_chunks =
          static_cast<int>(edit.max_resident_chunks);
      if (detail::slider_int(
              "Max resident chunks", &max_chunks,
              std::max(1, static_cast<int>(
                              streaming67::pinned_chunk_count(
                                  *panel))),
              static_cast<int>(
                  streaming67::kMaxResidentChunksCap))) {
        edit.max_resident_chunks =
            static_cast<std::size_t>(max_chunks);
        edited = true;
      }
      ImGui::SameLine();
      float max_mib = static_cast<float>(
          static_cast<double>(edit.max_resident_bytes) /
          1048576.0);
      const float pinned_mib = static_cast<float>(
          static_cast<double>(streaming67::pinned_bytes(
              *panel)) /
          1048576.0);
      if (detail::slider_float(
              "Max resident (MiB)", &max_mib,
              std::max(0.001f, pinned_mib),
              static_cast<float>(
                  static_cast<double>(
                      streaming67::kMaxResidentBytesCap) /
                  1048576.0),
              "%.3g")) {
        edit.max_resident_bytes = static_cast<std::uint64_t>(
            static_cast<double>(max_mib) * 1048576.0);
        if (edit.max_resident_bytes < 1)
          edit.max_resident_bytes = 1;
        edited = true;
      }
      edited |= detail::slider_int(
          "Max loads per frame", &edit.max_loads_per_frame,
          1, streaming67::kMaxLoadsPerFrameCap);
      if (edited)
        state->last_error =
            streaming67::set_settings(panel, edit);
    }

    // Viewer position + resident estimate (estimate
    // only; over-budget is named, never truncated).
    detail::slider_float("Viewer X (m)", &state->viewer_x_m,
                         -5000.0f, 5000.0f, "%.3g");
    ImGui::SameLine();
    detail::slider_float("Viewer Z (m)", &state->viewer_z_m,
                         -5000.0f, 5000.0f, "%.3g");
    ImGui::Checkbox("Keep hysteresis band",
                    &state->keep_hysteresis_band);
    const streaming67::ResidentEstimate estimate =
        streaming67::estimate_resident(
            *panel, state->viewer_x_m, state->viewer_z_m,
            state->keep_hysteresis_band);
    result.resident_estimate_chunks = estimate.resident_chunks;
    result.resident_estimate_bytes = estimate.resident_bytes;
    result.estimate_ok = estimate.ok();
    if (!estimate.ok()) {
      detail::error_line(estimate.error);
    } else {
      ImGui::TextDisabled(
          "Resident estimate: %zu chunks, %.3g MiB "
          "(budget %zu chunks, %.3g MiB), pinned %zu, "
          "radius %.3g m; streamed=false (estimate "
          "only)",
          estimate.resident_chunks,
          static_cast<double>(estimate.resident_bytes) /
              1048576.0,
          panel->settings.max_resident_chunks,
          static_cast<double>(
              panel->settings.max_resident_bytes) /
              1048576.0,
          estimate.pinned_chunks,
          static_cast<double>(estimate.radius_m));
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Chunks");
    if (panel->chunks.empty())
      ImGui::TextDisabled(
          "No chunks in this panel (empty document; add "
          "one below, none is invented)");
    for (const streaming67::Chunk& chunk : panel->chunks) {
      ImGui::PushID(chunk.id.c_str());
      float centre_x = 0.0f, centre_z = 0.0f;
      streaming67::chunk_center_m(*panel, chunk, &centre_x,
                                  &centre_z);
      const float distance = streaming67::chunk_distance_m(
          *panel, chunk, state->viewer_x_m,
          state->viewer_z_m);
      const char* residency =
          chunk.pinned
              ? "pinned-resident"
              : distance <= panel->settings.load_radius_m
                    ? "in load radius"
                    : distance <= streaming67::unload_radius_m(
                                      panel->settings)
                          ? "in hysteresis band"
                          : "outside";
      char label[384];
      std::snprintf(
          label, sizeof(label),
          "%s [%s] cell (%d, %d) centre (%.3g, %.3g) "
          "distance %.3g m %s memory %.3g MiB priority "
          "%d%s",
          chunk.id.c_str(),
          streaming67::chunk_kind_name(chunk.kind),
          chunk.grid_x, chunk.grid_z,
          static_cast<double>(centre_x),
          static_cast<double>(centre_z),
          static_cast<double>(distance), residency,
          static_cast<double>(chunk.memory_bytes) /
              1048576.0,
          chunk.priority, chunk.pinned ? " pinned" : "");
      if (ImGui::Selectable(label,
                            state->selected_chunk == chunk.id))
        state->selected_chunk = chunk.id;
      if (chunk.pinned) ++result.pinned_shown;
      ++result.chunks_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    const auto add_chunk = [&](streaming67::ChunkKind kind,
                               const char* prefix) {
      streaming67::Chunk chunk;
      chunk.id = detail::unique_id(
          prefix, &state->next_id,
          [&](const std::string& id) {
            return panel->find_chunk(id) != nullptr;
          });
      chunk.kind = kind;
      // First free grid cell in row-major order from
      // the origin, so the new chunk never duplicates
      // a cell as authored.
      bool placed = false;
      for (int z = 0; z <= streaming67::kMaxGridCoord &&
                      !placed;
           ++z)
        for (int x = 0; x <= streaming67::kMaxGridCoord;
             ++x)
          if (panel->find_chunk_at(x, z) == nullptr) {
            chunk.grid_x = x;
            chunk.grid_z = z;
            placed = true;
            break;
          }
      state->last_error =
          streaming67::add_chunk(panel, chunk);
      if (state->last_error.empty())
        state->selected_chunk = chunk.id;
    };
    if (ImGui::SmallButton("Add Terrain Chunk"))
      add_chunk(streaming67::ChunkKind::Terrain, "terrain");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add City Chunk"))
      add_chunk(streaming67::ChunkKind::City, "city");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Interior Chunk"))
      add_chunk(streaming67::ChunkKind::Interior,
                "interior");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Vegetation Chunk"))
      add_chunk(streaming67::ChunkKind::Vegetation,
                "vegetation");
    const streaming67::Chunk* selected_chunk =
        panel->find_chunk(state->selected_chunk);
    if (selected_chunk != nullptr) {
      if (ImGui::SmallButton("Remove Chunk")) {
        state->last_error = streaming67::remove_chunk(
            panel, state->selected_chunk);
        if (state->last_error.empty())
          state->selected_chunk.clear();
        selected_chunk =
            panel->find_chunk(state->selected_chunk);
      }
    }
    if (selected_chunk != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected chunk: %s [%s]",
                  selected_chunk->id.c_str(),
                  streaming67::chunk_kind_name(
                      selected_chunk->kind));
      streaming67::Chunk edit = *selected_chunk;
      bool edited = false;
      // Moving onto an occupied cell is refused by
      // name; the panel (and slider) stays authored.
      edited |= detail::slider_int(
          "Grid X", &edit.grid_x, -streaming67::kMaxGridCoord,
          streaming67::kMaxGridCoord);
      ImGui::SameLine();
      edited |= detail::slider_int(
          "Grid Z", &edit.grid_z, -streaming67::kMaxGridCoord,
          streaming67::kMaxGridCoord);
      edited |= detail::slider_int("Priority", &edit.priority,
                                   0,
                                   streaming67::kMaxPriority);
      ImGui::SameLine();
      float memory_mib = static_cast<float>(
          static_cast<double>(edit.memory_bytes) / 1048576.0);
      if (detail::slider_float(
              "Memory (MiB)", &memory_mib, 0.001f,
              static_cast<float>(
                  static_cast<double>(
                      streaming67::kMaxChunkBytes) /
                  1048576.0),
              "%.3g")) {
        edit.memory_bytes = static_cast<std::uint64_t>(
            static_cast<double>(memory_mib) * 1048576.0);
        if (edit.memory_bytes < 1) edit.memory_bytes = 1;
        edited = true;
      }
      edited |= ImGui::Checkbox("Pinned", &edit.pinned);
      if (edited)
        state->last_error =
            streaming67::update_chunk(panel, edit);
      const float distance = streaming67::chunk_distance_m(
          *panel, *selected_chunk, state->viewer_x_m,
          state->viewer_z_m);
      const streaming67::HlodLevel* hlod =
          streaming67::classify_hlod(*panel, distance);
      ImGui::TextDisabled(
          "Selected chunk distance %.3g m, HLOD class %s "
          "(lookup only, nothing merged)",
          static_cast<double>(distance),
          hlod != nullptr ? hlod->id.c_str()
                          : "(no band contains it)");
    }

    ImGui::Separator();
    ImGui::TextUnformatted("HLOD levels");
    if (panel->hlod_levels.empty())
      ImGui::TextDisabled(
          "No HLOD levels in this panel (empty "
          "document; none is invented)");
    for (const streaming67::HlodLevel& level :
         panel->hlod_levels) {
      ImGui::PushID(level.id.c_str());
      char label[384];
      std::snprintf(
          label, sizeof(label),
          "%s level %d band %.3g..%.3g m detail ratio "
          "%.3g merge group %d chunks",
          level.id.c_str(), level.level,
          static_cast<double>(level.min_distance_m),
          static_cast<double>(level.max_distance_m),
          static_cast<double>(level.detail_ratio),
          level.merge_group_chunks);
      if (ImGui::Selectable(label,
                            state->selected_hlod == level.id))
        state->selected_hlod = level.id;
      ++result.hlod_levels_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Add HLOD Level")) {
      // Next level authored monotonic as authored:
      // band after the previous, detail halved, merge
      // group doubled (level 0 keeps merge 1).
      streaming67::HlodLevel level;
      level.id = detail::unique_id(
          "hlod", &state->next_id,
          [&](const std::string& id) {
            return panel->find_hlod_level(id) != nullptr;
          });
      level.level =
          static_cast<int>(panel->hlod_levels.size());
      if (!panel->hlod_levels.empty()) {
        const streaming67::HlodLevel& prev =
            panel->hlod_levels.back();
        level.min_distance_m = prev.max_distance_m;
        level.max_distance_m = prev.max_distance_m + 256.0f;
        level.detail_ratio = prev.detail_ratio * 0.5f;
        level.merge_group_chunks = std::min(
            streaming67::kMaxMergeGroupChunks,
            prev.merge_group_chunks * 2);
      }
      state->last_error =
          streaming67::add_hlod_level(panel, level);
      if (state->last_error.empty())
        state->selected_hlod = level.id;
    }
    const streaming67::HlodLevel* selected_hlod =
        panel->find_hlod_level(state->selected_hlod);
    if (selected_hlod != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove HLOD Level")) {
        // Only the last level may go; removing an
        // earlier one is refused by name.
        state->last_error = streaming67::remove_hlod_level(
            panel, state->selected_hlod);
        if (state->last_error.empty())
          state->selected_hlod.clear();
        selected_hlod =
            panel->find_hlod_level(state->selected_hlod);
      }
    }
    if (selected_hlod != nullptr) {
      streaming67::HlodLevel edit = *selected_hlod;
      bool edited = false;
      const std::size_t index = static_cast<std::size_t>(
          selected_hlod - panel->hlod_levels.data());
      const streaming67::HlodLevel* prev =
          index > 0 ? &panel->hlod_levels[index - 1] : nullptr;
      const streaming67::HlodLevel* next =
          index + 1 < panel->hlod_levels.size()
              ? &panel->hlod_levels[index + 1]
              : nullptr;
      // Band/detail/merge bounded against neighbours
      // so monotonicity cannot deadlock.
      if (edit.level == 0) {
        ImGui::TextDisabled(
            "Min distance 0 m, merge group 1 (base level "
            "by rule)");
      } else {
        edited |= detail::slider_float(
            "Min distance (m)", &edit.min_distance_m,
            prev != nullptr ? prev->max_distance_m : 0.0f,
            edit.max_distance_m - 1.0f, "%.3g");
        ImGui::SameLine();
      }
      edited |= detail::slider_float(
          "Max distance (m)", &edit.max_distance_m,
          edit.min_distance_m + 1.0f,
          next != nullptr ? next->min_distance_m
                          : streaming67::kMaxRadiusM,
          "%.3g");
      edited |= detail::slider_float(
          "Detail ratio", &edit.detail_ratio,
          next != nullptr ? next->detail_ratio + 0.001f
                          : 0.001f,
          prev != nullptr ? prev->detail_ratio - 0.001f
                          : 1.0f,
          "%.3g");
      if (edit.level != 0) {
        ImGui::SameLine();
        edited |= detail::slider_int(
            "Merge group chunks", &edit.merge_group_chunks,
            prev != nullptr ? prev->merge_group_chunks : 1,
            next != nullptr ? next->merge_group_chunks
                            : streaming67::kMaxMergeGroupChunks);
      }
      if (edited)
        state->last_error =
            streaming67::update_hlod_level(panel, edit);
    }

    // Top-down chunk-grid map with viewer load/unload
    // radius circles (authored chunks only).
    if (!panel->chunks.empty()) {
      const float chunk_size = panel->settings.chunk_size_m;
      float min_x = state->viewer_x_m -
                    streaming67::unload_radius_m(
                        panel->settings);
      float max_x = state->viewer_x_m +
                    streaming67::unload_radius_m(
                        panel->settings);
      float min_z = state->viewer_z_m -
                    streaming67::unload_radius_m(
                        panel->settings);
      float max_z = state->viewer_z_m +
                    streaming67::unload_radius_m(
                        panel->settings);
      for (const streaming67::Chunk& chunk : panel->chunks) {
        min_x = std::min(
            min_x, static_cast<float>(chunk.grid_x) *
                       chunk_size);
        max_x = std::max(
            max_x, (static_cast<float>(chunk.grid_x) + 1.0f) *
                       chunk_size);
        min_z = std::min(
            min_z, static_cast<float>(chunk.grid_z) *
                       chunk_size);
        max_z = std::max(
            max_z, (static_cast<float>(chunk.grid_z) + 1.0f) *
                       chunk_size);
      }
      const float span =
          std::max({max_x - min_x, max_z - min_z, 1.0f});
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      const float side =
          std::min(ImGui::GetContentRegionAvail().x, 360.0f);
      ImDrawList* draw = ImGui::GetWindowDrawList();
      draw->AddRectFilled(origin,
                          ImVec2(origin.x + side,
                                 origin.y + side),
                          IM_COL32(26, 28, 34, 255));
      const auto project = [&](float x_m, float z_m) {
        return ImVec2(origin.x + (x_m - min_x) / span * side,
                      origin.y + side -
                          (z_m - min_z) / span * side);
      };
      const float scale = side / span;
      const ImVec2 viewer = project(state->viewer_x_m,
                                    state->viewer_z_m);
      draw->AddCircle(
          viewer,
          streaming67::unload_radius_m(panel->settings) *
              scale,
          IM_COL32(90, 95, 110, 255), 0, 1.5f);
      draw->AddCircle(viewer,
                      panel->settings.load_radius_m * scale,
                      IM_COL32(120, 200, 240, 255), 0, 1.5f);
      for (const streaming67::Chunk& chunk : panel->chunks) {
        const ImVec2 lo = project(
            static_cast<float>(chunk.grid_x) * chunk_size,
            (static_cast<float>(chunk.grid_z) + 1.0f) *
                chunk_size);
        const ImVec2 hi = project(
            (static_cast<float>(chunk.grid_x) + 1.0f) *
                chunk_size,
            static_cast<float>(chunk.grid_z) * chunk_size);
        const float distance = streaming67::chunk_distance_m(
            *panel, chunk, state->viewer_x_m,
            state->viewer_z_m);
        const ImU32 fill =
            chunk.pinned
                ? IM_COL32(120, 95, 40, 255)
                : distance <= panel->settings.load_radius_m
                      ? IM_COL32(45, 90, 70, 255)
                      : IM_COL32(45, 58, 78, 255);
        draw->AddRectFilled(lo, hi, fill);
        draw->AddRect(lo, hi, IM_COL32(120, 130, 150, 255));
        draw->AddText(ImVec2(lo.x + 3.0f, lo.y + 3.0f),
                      IM_COL32(225, 230, 240, 255),
                      chunk.id.c_str());
      }
      draw->AddCircleFilled(viewer, 4.0f,
                            IM_COL32(255, 210, 90, 255));
      draw->AddRect(origin,
                    ImVec2(origin.x + side, origin.y + side),
                    IM_COL32(90, 95, 110, 255));
      ImGui::Dummy(ImVec2(side, side));
      ImGui::TextDisabled(
          "Chunk grid top-down (yellow dot = viewer, "
          "blue circle = load radius, grey = unload, "
          "brown = pinned, green = in load radius; "
          "streamed=false)");
    }
    const streaming67::StreamingReport report =
        streaming67::report_streaming(*panel);
    if (!report.ok()) {
      detail::error_line(report.error);
    } else {
      ImGui::TextDisabled(
          "Report: pinned %zu, total %.3g MiB, pinned "
          "%.3g MiB, load radius %.3g m, unload %.3g m, "
          "HLOD max distance %.3g m; streamed=false "
          "(report only)",
          report.pinned_count,
          static_cast<double>(report.total_bytes) / 1048576.0,
          static_cast<double>(report.pinned_total_bytes) /
              1048576.0,
          static_cast<double>(report.load_radius_m),
          static_cast<double>(report.unload_radius_m),
          static_cast<double>(report.hlod_max_distance_m));
    }
    if (ImGui::SmallButton("Stream"))
      state->last_error = streaming67::stream(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled("(refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        streaming67::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- PCG Scatter (pcg) -----------------------------
struct PcgState {
  std::string selected_rule;  // empty = none
  std::string selected_zone;  // empty = none
  int next_id = 1;
  std::string last_error;
};

struct PcgResult {
  DrawResult draw;  // rows = rules + exclusion zones
  std::size_t rules_shown = 0;
  std::size_t zones_shown = 0;
  std::uint64_t preview_candidates = 0;
  std::uint64_t preview_instances = 0;
  bool preview_ok = false;
  bool generated = false;  // nothing generates here
  std::string validation_error;
};

// Frame-cost guard for the deterministic preview:
// the data layer refuses over its candidate cap by
// name, but its spacing check is quadratic in
// accepted points, so the panel only runs the
// preview at or under this candidate count and says
// so by name above it (counts only either way).
inline constexpr std::uint64_t kPreviewFrameCandidateCap =
    200000;

inline PcgResult draw_pcg(const char* window_title,
                          PcgState* state,
                          pcg67::PcgPanel* panel) {
  PcgResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels80NullRefused:pcg";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("PCG Scatter");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu rules, %zu exclusion zones; "
        "generated=false, real PCG generation "
        "NOT_VERIFIED)",
        panel->rules.size(), panel->exclusion_zones.size());
    result.validation_error = pcg67::validate_panel(*panel);
    result.generated = panel->generated;
    detail::error_line(result.validation_error);

    // Settings (data-layer defaults until edited).
    // Area floors keep authored zone centres inside.
    {
      pcg67::PcgSettings edit = panel->settings;
      bool edited = false;
      ImGui::TextDisabled("Settings (data-layer defaults "
                          "until edited):");
      int seed = static_cast<int>(std::min<std::uint64_t>(
          edit.seed, 999999));
      if (detail::slider_int("Seed", &seed, 1, 999999)) {
        edit.seed = static_cast<std::uint64_t>(seed);
        edited = true;
      }
      ImGui::SameLine();
      float width_floor = 1.0f;
      float depth_floor = 1.0f;
      for (const pcg67::ExclusionZone& zone :
           panel->exclusion_zones) {
        width_floor = std::max(
            width_floor, std::fabs(zone.center_x_m) * 2.0f);
        depth_floor = std::max(
            depth_floor, std::fabs(zone.center_z_m) * 2.0f);
      }
      edited |= detail::slider_float(
          "Area width (m)", &edit.area_width_m, width_floor,
          pcg67::kMaxAreaM, "%.3g");
      edited |= detail::slider_float(
          "Area depth (m)", &edit.area_depth_m, depth_floor,
          pcg67::kMaxAreaM, "%.3g");
      ImGui::SameLine();
      int max_instances =
          static_cast<int>(std::min<std::uint64_t>(
              edit.max_instances, pcg67::kMaxInstancesCap));
      if (detail::slider_int(
              "Max instances", &max_instances, 1,
              static_cast<int>(pcg67::kMaxInstancesCap))) {
        edit.max_instances =
            static_cast<std::uint64_t>(max_instances);
        edited = true;
      }
      ImGui::TextDisabled("scatter area %.3g m2, seed %llu",
                          pcg67::area_m2(edit),
                          static_cast<unsigned long long>(
                              edit.seed));
      if (edited)
        state->last_error = pcg67::set_settings(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Rules");
    if (panel->rules.empty())
      ImGui::TextDisabled(
          "No rules in this panel (empty document; add "
          "one below, none is invented)");
    for (const pcg67::Rule& rule : panel->rules) {
      ImGui::PushID(rule.id.c_str());
      const double packable =
          1.0 / (static_cast<double>(rule.min_spacing_m) *
                 static_cast<double>(rule.min_spacing_m));
      char label[448];
      std::snprintf(
          label, sizeof(label),
          "%s [%s] asset %s density %.3g/m2 (kind cap "
          "%.3g, packable %.3g) spacing %.3g m scale "
          "%.3g..%.3g slope %.3g..%.3g deg weight %.3g "
          "%s candidates %llu",
          rule.id.c_str(), pcg67::rule_kind_name(rule.kind),
          rule.asset_id.c_str(),
          static_cast<double>(rule.density_per_m2),
          static_cast<double>(
              pcg67::density_cap_per_m2(rule.kind)),
          packable,
          static_cast<double>(rule.min_spacing_m),
          static_cast<double>(rule.scale_min),
          static_cast<double>(rule.scale_max),
          static_cast<double>(rule.slope_min_deg),
          static_cast<double>(rule.slope_max_deg),
          static_cast<double>(rule.weight),
          rule.enabled ? "enabled" : "disabled",
          static_cast<unsigned long long>(
              pcg67::rule_candidates(*panel, rule)));
      if (ImGui::Selectable(label,
                            state->selected_rule == rule.id))
        state->selected_rule = rule.id;
      ++result.rules_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    const auto add_rule = [&](pcg67::RuleKind kind,
                              const char* prefix) {
      pcg67::Rule rule;
      rule.id = detail::unique_id(
          prefix, &state->next_id,
          [&](const std::string& id) {
            return panel->find_rule(id) != nullptr;
          });
      // Unique asset per authored rule, so the
      // duplicate asset+kind rule cannot trip as
      // authored.
      rule.asset_id = detail::unique_id(
          "asset", &state->next_id,
          [&](const std::string& id) {
            for (const pcg67::Rule& entry : panel->rules)
              if (entry.asset_id == id) return true;
            return false;
          });
      rule.kind = kind;
      state->last_error = pcg67::add_rule(panel, rule);
      if (state->last_error.empty())
        state->selected_rule = rule.id;
    };
    if (ImGui::SmallButton("Add Scatter Rule"))
      add_rule(pcg67::RuleKind::Scatter, "scatter");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Cluster Rule"))
      add_rule(pcg67::RuleKind::Cluster, "cluster");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Path Rule"))
      add_rule(pcg67::RuleKind::Path, "path");
    const pcg67::Rule* selected_rule =
        panel->find_rule(state->selected_rule);
    if (selected_rule != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Rule")) {
        state->last_error =
            pcg67::remove_rule(panel, state->selected_rule);
        if (state->last_error.empty())
          state->selected_rule.clear();
        selected_rule = panel->find_rule(state->selected_rule);
      }
    }
    if (selected_rule != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected rule: %s [%s] asset %s",
                  selected_rule->id.c_str(),
                  pcg67::rule_kind_name(selected_rule->kind),
                  selected_rule->asset_id.c_str());
      pcg67::Rule edit = *selected_rule;
      bool edited = false;
      // Density/spacing bounded against the kind cap
      // and the packing bound in both directions;
      // scale/slope ranges bounded against each other.
      const float packable = static_cast<float>(
          1.0 / (static_cast<double>(edit.min_spacing_m) *
                 static_cast<double>(edit.min_spacing_m)));
      edited |= detail::slider_float(
          "Density (/m2)", &edit.density_per_m2, 0.0001f,
          std::min(pcg67::density_cap_per_m2(edit.kind),
                   packable),
          "%.3g");
      ImGui::SameLine();
      const float spacing_floor = static_cast<float>(
          1.0 / std::sqrt(
                    static_cast<double>(edit.density_per_m2)));
      edited |= detail::slider_float(
          "Min spacing (m)", &edit.min_spacing_m,
          spacing_floor, pcg67::kMaxSpacingM, "%.3g");
      edited |= detail::slider_float(
          "Scale min", &edit.scale_min, 0.01f, edit.scale_max,
          "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Scale max", &edit.scale_max, edit.scale_min,
          pcg67::kMaxScale, "%.3g");
      edited |= detail::slider_float(
          "Slope min (deg)", &edit.slope_min_deg, 0.0f,
          edit.slope_max_deg, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Slope max (deg)", &edit.slope_max_deg,
          edit.slope_min_deg, 90.0f, "%.3g");
      edited |= detail::slider_float(
          "Weight", &edit.weight, edit.enabled ? 0.01f : 0.0f,
          1.0f, "%.3g");
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Rule enabled", &edit.enabled);
      if (edited)
        state->last_error = pcg67::update_rule(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Exclusion zones");
    if (panel->exclusion_zones.empty())
      ImGui::TextDisabled(
          "No exclusion zones in this panel (empty "
          "document; none is invented)");
    for (const pcg67::ExclusionZone& zone :
         panel->exclusion_zones) {
      ImGui::PushID(zone.id.c_str());
      char label[384];
      if (zone.shape == pcg67::ZoneShape::Circle) {
        std::snprintf(
            label, sizeof(label),
            "%s [circle] centre (%.3g, %.3g) radius %.3g m",
            zone.id.c_str(),
            static_cast<double>(zone.center_x_m),
            static_cast<double>(zone.center_z_m),
            static_cast<double>(zone.radius_m));
      } else {
        std::snprintf(
            label, sizeof(label),
            "%s [box] centre (%.3g, %.3g) half extents "
            "%.3g x %.3g m",
            zone.id.c_str(),
            static_cast<double>(zone.center_x_m),
            static_cast<double>(zone.center_z_m),
            static_cast<double>(zone.half_width_m),
            static_cast<double>(zone.half_depth_m));
      }
      if (ImGui::Selectable(label,
                            state->selected_zone == zone.id))
        state->selected_zone = zone.id;
      ++result.zones_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Add Circle Zone")) {
      pcg67::ExclusionZone zone;
      zone.id = detail::unique_id(
          "zone", &state->next_id,
          [&](const std::string& id) {
            return panel->find_exclusion_zone(id) != nullptr;
          });
      state->last_error =
          pcg67::add_exclusion_zone(panel, zone);
      if (state->last_error.empty())
        state->selected_zone = zone.id;
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Box Zone")) {
      pcg67::ExclusionZone zone;
      zone.id = detail::unique_id(
          "zone", &state->next_id,
          [&](const std::string& id) {
            return panel->find_exclusion_zone(id) != nullptr;
          });
      zone.shape = pcg67::ZoneShape::Box;
      zone.radius_m = 0.0f;
      zone.half_width_m = 5.0f;
      zone.half_depth_m = 5.0f;
      state->last_error =
          pcg67::add_exclusion_zone(panel, zone);
      if (state->last_error.empty())
        state->selected_zone = zone.id;
    }
    const pcg67::ExclusionZone* selected_zone =
        panel->find_exclusion_zone(state->selected_zone);
    if (selected_zone != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Zone")) {
        state->last_error = pcg67::remove_exclusion_zone(
            panel, state->selected_zone);
        if (state->last_error.empty())
          state->selected_zone.clear();
        selected_zone =
            panel->find_exclusion_zone(state->selected_zone);
      }
    }
    if (selected_zone != nullptr) {
      pcg67::ExclusionZone edit = *selected_zone;
      bool edited = false;
      edited |= detail::slider_float(
          "Zone centre X (m)", &edit.center_x_m,
          -panel->settings.area_width_m * 0.5f,
          panel->settings.area_width_m * 0.5f, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Zone centre Z (m)", &edit.center_z_m,
          -panel->settings.area_depth_m * 0.5f,
          panel->settings.area_depth_m * 0.5f, "%.3g");
      if (edit.shape == pcg67::ZoneShape::Circle) {
        edited |= detail::slider_float(
            "Zone radius (m)", &edit.radius_m, 0.1f,
            pcg67::kMaxAreaM, "%.3g");
      } else {
        edited |= detail::slider_float(
            "Zone half width (m)", &edit.half_width_m, 0.1f,
            pcg67::kMaxAreaM, "%.3g");
        ImGui::SameLine();
        edited |= detail::slider_float(
            "Zone half depth (m)", &edit.half_depth_m, 0.1f,
            pcg67::kMaxAreaM, "%.3g");
      }
      if (edited)
        state->last_error =
            pcg67::update_exclusion_zone(panel, edit);
    }

    // Deterministic scatter preview: counts only.
    // No instance point is drawn or spawned; the
    // canvas below shows the authored area and zones.
    ImGui::Separator();
    ImGui::TextUnformatted("Scatter preview (counts only)");
    std::uint64_t total_candidates = 0;
    for (const pcg67::Rule& rule : panel->rules)
      total_candidates += pcg67::rule_candidates(*panel, rule);
    result.preview_candidates = total_candidates;
    if (panel->rules.empty()) {
      ImGui::TextDisabled(
          "No rules to preview (empty document; preview "
          "counts nothing, generated=false)");
      result.preview_ok = result.validation_error.empty();
    } else if (total_candidates >
               kPreviewFrameCandidateCap) {
      detail::error_line(
          "Panels80PreviewTooLargeForFrame:"
          "total_candidates=" +
          std::to_string(total_candidates) + ":ui_cap=" +
          std::to_string(kPreviewFrameCandidateCap) +
          ":generated=false (data-layer preview not run "
          "this frame, nothing truncated)");
    } else {
      const pcg67::PreviewResult preview =
          pcg67::preview_scatter(*panel);
      result.preview_candidates = preview.total_candidates;
      result.preview_instances = preview.total_instances;
      result.preview_ok = preview.ok();
      for (const pcg67::RulePreview& rule_preview :
           preview.rules)
        ImGui::TextDisabled(
            "  %s candidates %llu accepted %llu excluded "
            "%llu spacing-rejected %llu",
            rule_preview.rule_id.c_str(),
            static_cast<unsigned long long>(
                rule_preview.candidates),
            static_cast<unsigned long long>(
                rule_preview.accepted),
            static_cast<unsigned long long>(
                rule_preview.excluded),
            static_cast<unsigned long long>(
                rule_preview.spacing_rejected));
      if (!preview.ok()) {
        detail::error_line(preview.error);
      } else {
        ImGui::TextDisabled(
            "Preview total: %llu candidates, %llu "
            "instances (cap %llu), seed %llu; "
            "generated=false (preview counts only)",
            static_cast<unsigned long long>(
                preview.total_candidates),
            static_cast<unsigned long long>(
                preview.total_instances),
            static_cast<unsigned long long>(
                panel->settings.max_instances),
            static_cast<unsigned long long>(preview.seed));
      }
    }

    // Area canvas with authored exclusion zones.
    {
      const float half_w = panel->settings.area_width_m * 0.5f;
      const float half_d = panel->settings.area_depth_m * 0.5f;
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      const float width =
          std::min(ImGui::GetContentRegionAvail().x, 420.0f);
      const float height = 240.0f;
      ImDrawList* draw = ImGui::GetWindowDrawList();
      draw->AddRectFilled(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(26, 34, 28, 255));
      const auto project = [&](float x_m, float z_m) {
        return ImVec2(
            origin.x + (x_m + half_w) /
                           std::max(1.0f, half_w * 2.0f) *
                           width,
            origin.y + height -
                (z_m + half_d) / std::max(1.0f, half_d * 2.0f) *
                    height);
      };
      const float scale_x =
          width / std::max(1.0f, half_w * 2.0f);
      const float scale_z =
          height / std::max(1.0f, half_d * 2.0f);
      for (const pcg67::ExclusionZone& zone :
           panel->exclusion_zones) {
        const ImVec2 centre =
            project(zone.center_x_m, zone.center_z_m);
        if (zone.shape == pcg67::ZoneShape::Circle) {
          draw->AddCircleFilled(
              centre, zone.radius_m * scale_x,
              IM_COL32(90, 45, 45, 255));
          draw->AddCircle(centre, zone.radius_m * scale_x,
                          IM_COL32(240, 120, 120, 255), 0,
                          1.5f);
        } else {
          const ImVec2 lo(centre.x -
                              zone.half_width_m * scale_x,
                          centre.y -
                              zone.half_depth_m * scale_z);
          const ImVec2 hi(centre.x +
                              zone.half_width_m * scale_x,
                          centre.y +
                              zone.half_depth_m * scale_z);
          draw->AddRectFilled(lo, hi,
                              IM_COL32(90, 45, 45, 255));
          draw->AddRect(lo, hi, IM_COL32(240, 120, 120, 255),
                        0.0f, 0, 1.5f);
        }
        draw->AddText(ImVec2(centre.x + 4.0f, centre.y - 6.0f),
                      IM_COL32(225, 230, 240, 255),
                      zone.id.c_str());
      }
      draw->AddRect(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(90, 110, 95, 255));
      ImGui::Dummy(ImVec2(width, height));
      ImGui::TextDisabled(
          "Scatter area %.3g x %.3g m with exclusion "
          "zones (red); preview instance points are not "
          "drawn (counts only, generated=false)",
          static_cast<double>(panel->settings.area_width_m),
          static_cast<double>(panel->settings.area_depth_m));
    }
    const pcg67::PcgReport report = pcg67::report_pcg(*panel);
    if (!report.ok()) {
      detail::error_line(report.error);
    } else {
      ImGui::TextDisabled(
          "Report: enabled rules %zu/%zu, exclusion zones "
          "%zu, seed %llu, candidates %llu, instance cap "
          "%llu; generated=false (report only)",
          report.enabled_rule_count, report.rule_count,
          report.exclusion_zone_count,
          static_cast<unsigned long long>(report.seed),
          static_cast<unsigned long long>(
              report.total_candidates),
          static_cast<unsigned long long>(
              report.max_instances));
    }
    if (ImGui::SmallButton("Generate"))
      state->last_error = pcg67::generate(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled("(refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        pcg67::describe_panel(*panel).c_str());
  }
  ImGui::End();
  return result;
}

}  // namespace wf::editor::panels80
