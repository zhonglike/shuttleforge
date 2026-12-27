#pragma once

// Shuttleforge editor step 33 (eighty-fourth cut B
// group, 2026-12-26): ninth batch of real ImGui
// rendering for registry panels that were data-layer
// stubs after the eighty-third cut. The seven panels
// are the first seven of the remaining stub set in
// registry sorted order (panels83::stub_panels83,
// category name then cut then id), each drawn from
// its existing data layer, never from invented rows:
//
//   ai_assist (AI Assistant) -- ai62 offline intent
//     parser: scene-object catalog rows fed by the
//     caller, a text input parsed through
//     parse_intent into intent/step rows, named
//     clarification or refusal states, confirmation
//     recorded as data only. executed=false and
//     a3_online_authorized=false in plain fields;
//     execute_plan and request_online_assist are
//     refused by name (AiOnlineDenied), no network
//     call of any kind, A3 stays unauthorized.
//   navmesh (Navmesh Bake) -- navmesh63
//     NavmeshPanel: bake params, area rows (cost
//     bars, flag editing), off-mesh link rows and
//     the make_bake_plan readiness estimate (cells /
//     voxels / walkable areas). Edited through
//     set_params/add_area/update_area/remove_area/
//     add_link/update_link/remove_link (removing an
//     area a link uses is refused by name);
//     registered=false, baked=false and
//     execute_bake is refused by name, real baking
//     NOT_VERIFIED.
//   prefab (Prefab) -- prefab59 PrefabLibrary:
//     definition rows, node/property rows, expanded
//     tree rows (nested prefabs inlined) and
//     instance override rows. The library has no
//     iteration accessor, so PrefabDocument below
//     keeps the authored id index beside it and
//     every edit goes through add/remove/
//     make_instance/set_override/revert_all (cycle
//     and in-use removals refused by name).
//     instantiated=false; instantiating into the
//     scene is refused by name in this layer, scene
//     instantiation NOT_VERIFIED.
//   shell (Editor Shell Layout) -- shell DockLayout
//     starting at shuttleforge_current_layout (the
//     layout model EditorApp seeds from): panel
//     rows with zone/visible editing (MenuBar and
//     StatusBar zone moves refused by name), layout
//     params, the solve_layout rect preview with
//     named solver errors and the serialize_layout
//     text. applied=false; applying this document
//     to the real dock space is refused by name.
//   panels_data (Panel Data Adapters) --
//     editor_panels_data adapter outputs fed by the
//     caller (document outliner nodes, merged
//     content entries, AICL console rows): outliner
//     rows through shell::build_outliner_rows,
//     content rows with folders and size bars, AICL
//     rows with status/version. Adapters bind data,
//     they execute nothing: executed=false,
//     a3_online_authorized=false, script execution
//     and online authorization refused by name.
//   layout_persist (Layout Persistence) --
//     layout53 LayoutPersistConfig over a shell
//     DockLayout: enable policy, ini filename
//     editing validated transactionally (a bad name
//     is refused by name and never stored), the
//     ini_filename_for_imgui result, the
//     serialize_layout_ini text and its strict
//     parse_layout_ini round-trip. written=false,
//     loaded=false; reading/writing the ini file is
//     refused by name in this layer (the caller
//     owns file IO), persistence NOT_VERIFIED.
//   actions (Menu Toolbar Actions) -- actions54
//     ActionRegistry starting empty (the builtin
//     descriptors are registered only on explicit
//     user action and stay unbound): action rows
//     with menu path, shortcut, enable condition
//     against the caller-supplied ActionContext,
//     toolbar flag and bound state. Executing an
//     unknown/disabled/unbound action is refused by
//     name by the data layer; binding a callback
//     here is refused by name, executed=false.
//
// All seven were verified against the registry and
// the panels76..83 rendered sets before this batch:
// none was already implemented, so implemented
// panels are 46 + 7 = 53 of 65 and the remaining
// data-layer stubs are 12; stub_panels84 below is
// the stub set EditorApp still submits as labelled
// stubs. Window titles stay the window75 titles
// ("Title###panel_id") so the docking seed tab
// assignment still lands; the panel name above is
// the in-window heading. Documents start empty or
// at their data layer's own defaults (navmesh
// params, shell/layout current layout, layout
// persist config) and draw their named empty
// states; nothing is fabricated to fill a panel
// (Add/Register buttons author rows with data-layer
// defaults on user action only). Caliber:
// kRealWindowVerified stays false -- the VM has no
// DISPLAY, real-window GUI rendering is
// NOT_VERIFIED, and real clicks are not verified
// either. What is verified headless
// (tests/test_editor84.cpp) is that each draw
// function submits real ImGui vertices/draw
// commands for real data-layer rows in a headless
// ImGui context. A3 stays unauthorized; no
// AiPolicy is widened. Header-only; the vendored
// ImGui is the docking branch (1.91.9b).

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_actions54.h"
#include "weftforge/editor/editor_ai_assist62.h"
#include "weftforge/editor/editor_layout_persist53.h"
#include "weftforge/editor/editor_navbake146.h"
#include "weftforge/editor/editor_navmesh63.h"
#include "weftforge/editor/editor_panels83.h"
#include "weftforge/editor/editor_panels_data.h"
#include "weftforge/editor/editor_prefab136.h"
#include "weftforge/editor/editor_prefab59.h"
#include "weftforge/editor/editor_shell.h"

namespace wf::editor::panels84 {

namespace reg = registry73;
namespace win = window75;

inline constexpr bool kRealWindowVerified = false;
// A3 (AICL online channel) is not authorized and no
// AiPolicy is widened by rendering these panels;
// mirrors panels83's caliber flags.
inline constexpr bool kA3OnlineAuthorized =
    panels83::kA3OnlineAuthorized;
inline constexpr bool kAiPolicyWidened =
    panels83::kAiPolicyWidened;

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
    {"ai_assist", "AI Assistant",
     "editor_ai_assist62.h"},
    {"navmesh", "Navmesh Bake", "editor_navmesh63.h"},
    {"prefab", "Prefab", "editor_prefab59.h"},
    {"shell", "Editor Shell Layout", "editor_shell.h"},
    {"panels_data", "Panel Data Adapters",
     "editor_panels_data.h"},
    {"layout_persist", "Layout Persistence",
     "editor_layout_persist53.h"},
    {"actions", "Menu Toolbar Actions",
     "editor_actions54.h"}};

inline constexpr std::size_t kRenderedCount =
    sizeof(kRenderedPanels) / sizeof(kRenderedPanels[0]);

// Implemented total after this batch: panels83 total
// plus the seven newly rendered stubs (none of the
// seven was already implemented; validate_rendered
// checks that against every earlier batch).
inline constexpr std::size_t kImplementedTotal =
    panels83::kImplementedTotal + kRenderedCount;

inline const RenderedPanel* find_rendered(
    const std::string& panel_id) {
  for (const RenderedPanel& panel : kRenderedPanels)
    if (panel_id == panel.panel_id) return &panel;
  return nullptr;
}

inline bool is_rendered84(const std::string& panel_id) {
  return find_rendered(panel_id) != nullptr;
}

// True when the panel has a real window from any
// batch so far (window75, panels76..83 or this one).
inline bool is_rendered_any(const std::string& panel_id) {
  return panels83::is_rendered_any(panel_id) ||
         is_rendered84(panel_id);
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
      panels83::validate_rendered(registry);
  if (!prior_error.empty()) return prior_error;
  for (const RenderedPanel& panel : kRenderedPanels) {
    if (reg::find_panel(registry, panel.panel_id) == nullptr)
      return std::string("Panels84UnknownPanelRefused:id=") +
             panel.panel_id;
    if (panels83::is_rendered_any(panel.panel_id))
      return std::string("Panels84AlreadyImplemented:id=") +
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
// data-layer stubs (panels83 stub set minus the seven
// rendered here), in registry sorted order.
inline std::vector<reg::PanelEntry> stub_panels84(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       panels83::stub_panels83(registry, visibility))
    if (!is_rendered84(entry.panel_id)) out.push_back(entry);
  return out;
}

// Visible panels drawn by this header as new windows,
// registry sorted order.
inline std::vector<reg::PanelEntry> rendered_visible(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       reg::sorted_panels(registry))
    if (win::is_visible(visibility, entry.panel_id) &&
        is_rendered84(entry.panel_id))
      out.push_back(entry);
  return out;
}

inline std::string describe_panels84(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  return "EditorPanels84 panels=" +
         std::to_string(registry.panels.size()) +
         " implemented=" + std::to_string(kImplementedTotal) +
         " rendered84=" + std::to_string(kRenderedCount) +
         " stubs_remaining=" +
         std::to_string(stub_remaining_count(registry)) +
         " stubs_shown=" +
         std::to_string(
             stub_panels84(registry, visibility).size()) +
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

// Enum combo over a name table; returns true and
// writes *index when the user picks another entry.
inline bool combo_index(const char* label, int* index,
                        const char* const* names, int count) {
  ImGui::SetNextItemWidth(180.0f);
  return ImGui::Combo(label, index, names, count);
}

inline float clamp01(float value) {
  return std::clamp(value, 0.0f, 1.0f);
}

inline bool text_input(const char* label, char* buffer,
                       std::size_t capacity) {
  ImGui::SetNextItemWidth(220.0f);
  return ImGui::InputText(
      label, buffer, capacity,
      ImGuiInputTextFlags_EnterReturnsTrue);
}

inline void copy_to_buffer(char* buffer, std::size_t capacity,
                           const std::string& value) {
  std::snprintf(buffer, capacity, "%s", value.c_str());
}

inline std::vector<std::string> split_lines(
    const std::string& text) {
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
  return lines;
}

}  // namespace detail

// ---- AI Assistant (ai_assist) ----------------------
// View state plus the parsed plan. The config stays
// at its defaults (a3_online_authorized=false,
// online_requested=false); there is no control that
// flips either, because the data layer refuses both
// by name always.
struct AiAssistState {
  char input[512] = {};
  ai62::IntentPlan plan;
  bool has_plan = false;
  bool confirmed = false;  // recorded as data only
  std::string last_error;
};

struct AiAssistResult {
  DrawResult draw;  // rows = catalog + step rows
  std::size_t catalog_rows = 0;
  std::size_t intents_shown = 0;
  std::size_t steps_shown = 0;
  bool needs_clarification = false;
  bool confirmed_shown = false;
  bool executed = false;  // nothing is executed here
  bool a3_online_authorized = false;
  std::string plan_error;
};

// Parse user text through the offline data layer.
// The plan (or its named clarification/refusal) is
// stored for drawing; confirmation resets, because a
// new plan was never confirmed. Returns the plan
// error ("" for a plan or a clarification).
inline std::string parse_ai_assist_input(
    AiAssistState* state,
    const std::vector<ai62::SceneObjectRef>& catalog,
    const std::string& text) {
  if (state == nullptr)
    return "Panels84NullRefused:ai_assist_parse";
  state->plan = ai62::parse_intent(text, catalog);
  state->has_plan = true;
  state->confirmed = false;
  return state->plan.error;
}

// Record the user's confirmation decision as data
// through confirm_plan. Confirming executes nothing.
inline std::string confirm_ai_assist_plan(
    AiAssistState* state) {
  if (state == nullptr)
    return "Panels84NullRefused:ai_assist_confirm";
  if (!state->has_plan)
    return "AiAssistPlanEmpty:no_plan_parsed"
           ":executed=false";
  const ai62::ConfirmationResult result =
      ai62::confirm_plan(state->plan, true);
  if (!result.ok()) return result.error;
  state->confirmed = result.confirmed;
  return "";
}

inline AiAssistResult draw_ai_assistant(
    const char* window_title, AiAssistState* state,
    const std::vector<ai62::SceneObjectRef>& catalog) {
  AiAssistResult result;
  if (state == nullptr) {
    result.draw.error = "Panels84NullRefused:ai_assist";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("AI Assistant");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(offline keyword parser; executed=false, "
        "a3_online_authorized=false, real online "
        "assist NOT_VERIFIED)");
    result.plan_error = state->plan.error;
    result.needs_clarification =
        state->has_plan && state->plan.needs_clarification;
    result.confirmed_shown = state->confirmed;
    result.executed = state->plan.executed;
    result.a3_online_authorized =
        state->plan.a3_online_authorized;

    ImGui::Separator();
    ImGui::TextUnformatted("Scene object catalog");
    if (catalog.empty())
      ImGui::TextDisabled(
          "No scene objects in the catalog (empty "
          "document; name resolution has nothing to "
          "resolve against, nothing is invented)");
    for (const ai62::SceneObjectRef& object : catalog) {
      ImGui::PushID(object.id.c_str());
      char label[512];
      std::snprintf(label, sizeof(label), "%s [%s] id=%s",
                    object.name.c_str(), object.type.c_str(),
                    object.id.c_str());
      ImGui::Selectable(label, false);
      ++result.catalog_rows;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Scene edit request (offline)");
    const bool submitted = detail::text_input(
        "Request", state->input, sizeof(state->input));
    ImGui::SameLine();
    if (ImGui::SmallButton("Parse Offline") || submitted)
      state->last_error = parse_ai_assist_input(
          state, catalog, state->input);
    if (!state->has_plan) {
      ImGui::TextDisabled(
          "No plan parsed yet (AiIntentEmptyInput: "
          "type a request and parse it offline)");
    } else if (!state->plan.error.empty()) {
      detail::error_line(state->plan.error);
    } else if (state->plan.needs_clarification) {
      ImGui::TextColored(
          ImVec4(1.0f, 0.8f, 0.4f, 1.0f),
          "Clarification needed: %s",
          state->plan.clarification_code.c_str());
      ImGui::TextWrapped(
          "%s", state->plan.clarification_question.c_str());
      ImGui::TextDisabled(
          "(no partial plan is produced; nothing is "
          "guessed)");
    } else {
      const std::vector<std::string> steps =
          ai62::plan_steps(state->plan);
      for (const std::string& step : steps) {
        ImGui::TextUnformatted(step.c_str());
        ++result.steps_shown;
        ++result.draw.rows_shown;
      }
      result.intents_shown = state->plan.intents.size();
      ImGui::TextDisabled(
          "%zu intent(s), requires_confirmation=true, "
          "confirmed=%s, executed=false",
          state->plan.intents.size(),
          state->confirmed ? "true" : "false");
    }
    if (ImGui::SmallButton("Confirm Plan"))
      state->last_error = confirm_ai_assist_plan(state);
    ImGui::SameLine();
    if (ImGui::SmallButton("Execute Plan"))
      state->last_error =
          ai62::execute_plan(state->plan);
    ImGui::SameLine();
    if (ImGui::SmallButton("Request Online Assist"))
      state->last_error = ai62::request_online_assist();
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(execute and online are refused by name; "
        "confirmation is data only)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled(
        "%s", ai62::describe_plan(state->plan).c_str());
  }
  ImGui::End();
  return result;
}

// ---- Navmesh Bake (navmesh) ------------------------
struct NavmeshState {
  std::string selected_area;  // empty = none (id)
  std::string selected_link;  // empty = none (id)
  int next_id = 1;
  std::string last_error;
  // 146th cut: navmesh bake preview section state
  // (authored area types / agents / regions /
  // simulated preview job), drawn below the bake
  // plan.
  navbake146::State146 navbake146 =
      navbake146::make_default_state146();
};

struct NavmeshResult {
  DrawResult draw;  // rows = area + link rows
  std::size_t areas_shown = 0;
  std::size_t links_shown = 0;
  std::size_t bars_shown = 0;
  std::size_t walkable_areas = 0;
  std::uint64_t estimated_voxels = 0;
  bool registered = false;  // a plan is not a bake
  bool baked = false;
  std::string plan_error;
  // 146th cut: navmesh bake preview section probe,
  // filled by draw_navmesh_bake (section of that
  // panel, registry stays 68).
  navbake146::Probe146 navbake146_probe;
};

// Author one area with data-layer defaults on
// explicit user action only.
inline std::string author_navmesh_area(
    navmesh63::NavmeshPanel* panel, int* next_id,
    std::string* authored_id = nullptr) {
  if (panel == nullptr || next_id == nullptr)
    return "Panels84NullRefused:navmesh_area";
  navmesh63::Area area;
  area.id = detail::unique_id(
      "authored_area", next_id, [&](const std::string& id) {
        return panel->find_area(id) != nullptr;
      });
  area.area_id =
      static_cast<std::uint32_t>(panel->areas.size() + 1);
  const std::string error = navmesh63::add_area(panel, area);
  if (error.empty() && authored_id != nullptr)
    *authored_id = area.id;
  return error;
}

// Author one off-mesh link between the first and
// last authored areas. With no areas there is
// nothing to link and the refusal is named, never
// a dangling link invented to fill the panel.
inline std::string author_navmesh_link(
    navmesh63::NavmeshPanel* panel, int* next_id,
    std::string* authored_id = nullptr) {
  if (panel == nullptr || next_id == nullptr)
    return "Panels84NullRefused:navmesh_link";
  if (panel->areas.empty())
    return "NavLinkNoAreas:areas=0:baked=false";
  navmesh63::OffMeshLink link;
  link.id = detail::unique_id(
      "authored_link", next_id, [&](const std::string& id) {
        return panel->find_link(id) != nullptr;
      });
  link.start = {0.0f, 0.0f, 0.0f};
  link.end = {1.0f, 0.0f, 0.0f};
  link.start_area_id = panel->areas.front().id;
  link.end_area_id = panel->areas.back().id;
  const std::string error = navmesh63::add_link(panel, link);
  if (error.empty() && authored_id != nullptr)
    *authored_id = link.id;
  return error;
}

inline NavmeshResult draw_navmesh_bake(
    const char* window_title, NavmeshState* state,
    navmesh63::NavmeshPanel* panel) {
  NavmeshResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels84NullRefused:navmesh";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Navmesh Bake");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu areas, %zu links; registered=false, "
        "baked=false, real bake NOT_VERIFIED)",
        panel->areas.size(), panel->links.size());
    detail::error_line(navmesh63::validate_panel(*panel));

    // Bake params; illegal values are refused by
    // name through set_params, document intact.
    {
      navmesh63::BakeParams edit = panel->params;
      bool edited = false;
      edited |= detail::slider_float(
          "Cell size (m)", &edit.cell_size, 0.01f, 2.0f,
          "%.2f");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Cell height (m)", &edit.cell_height, 0.01f,
          2.0f, "%.2f");
      edited |= detail::slider_float(
          "Agent radius (m)", &edit.agent_radius, 0.0f,
          5.0f, "%.2f");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Agent height (m)", &edit.agent_height, 0.1f,
          5.0f, "%.2f");
      edited |= detail::slider_float(
          "Max slope (deg)", &edit.agent_max_slope_deg,
          0.0f, 89.0f, "%.0f");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Max step height (m)",
          &edit.agent_max_step_height, 0.0f, 2.0f, "%.2f");
      edited |= detail::slider_float(
          "Bounds min x", &edit.bounds_min.x, -200.0f,
          200.0f, "%.0f");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Bounds max x", &edit.bounds_max.x, -200.0f,
          200.0f, "%.0f");
      edited |= detail::slider_float(
          "Bounds min z", &edit.bounds_min.z, -200.0f,
          200.0f, "%.0f");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Bounds max z", &edit.bounds_max.z, -200.0f,
          200.0f, "%.0f");
      edited |= detail::slider_float(
          "Bounds max y", &edit.bounds_max.y, 0.0f,
          100.0f, "%.0f");
      if (edited)
        state->last_error =
            navmesh63::set_params(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Areas");
    if (panel->areas.empty())
      ImGui::TextDisabled(
          "No areas authored (NavBakeNoAreas: the "
          "bake plan refuses by name until an area "
          "exists; none is invented)");
    float max_cost = 1.0f;
    for (const navmesh63::Area& area : panel->areas)
      max_cost = std::max(max_cost, area.cost);
    for (const navmesh63::Area& area : panel->areas) {
      ImGui::PushID(area.id.c_str());
      char label[512];
      std::snprintf(
          label, sizeof(label),
          "%s area_id=%u cost=%.2f flags=0x%x",
          area.id.c_str(), area.area_id,
          static_cast<double>(area.cost), area.flags);
      if (ImGui::Selectable(
              label, state->selected_area == area.id))
        state->selected_area = area.id;
      char bar_label[192];
      std::snprintf(bar_label, sizeof(bar_label),
                    "%s cost %.2f", area.id.c_str(),
                    static_cast<double>(area.cost));
      ImGui::ProgressBar(
          detail::clamp01(area.cost / max_cost),
          ImVec2(320.0f, 0.0f), bar_label);
      ++result.bars_shown;
      ++result.areas_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Add Area")) {
      std::string authored;
      state->last_error = author_navmesh_area(
          panel, &state->next_id, &authored);
      if (state->last_error.empty())
        state->selected_area = authored;
    }
    if (!state->selected_area.empty()) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Area")) {
        state->last_error = navmesh63::remove_area(
            panel, state->selected_area);
        if (state->last_error.empty())
          state->selected_area.clear();
      }
      const navmesh63::Area* selected =
          panel->find_area(state->selected_area);
      if (selected != nullptr) {
        navmesh63::Area edit = *selected;
        bool edited = false;
        int area_id = static_cast<int>(edit.area_id);
        if (detail::slider_int("Area id", &area_id, 1,
                               63)) {
          edit.area_id =
              static_cast<std::uint32_t>(area_id);
          edited = true;
        }
        ImGui::SameLine();
        edited |= detail::slider_float(
            "Traversal cost", &edit.cost, 1.0f, 10.0f,
            "%.2f");
        const auto flag_box = [&](const char* label,
                                  std::uint32_t bit) {
          bool on = (edit.flags & bit) != 0;
          if (ImGui::Checkbox(label, &on)) {
            edit.flags =
                on ? (edit.flags | bit)
                   : (edit.flags & ~bit);
            edited = true;
          }
          ImGui::SameLine();
        };
        flag_box("Walkable", navmesh63::AreaFlagWalkable);
        flag_box("Swim", navmesh63::AreaFlagSwim);
        flag_box("Door", navmesh63::AreaFlagDoor);
        flag_box("Jump", navmesh63::AreaFlagJump);
        bool disabled =
            (edit.flags & navmesh63::AreaFlagDisabled) != 0;
        if (ImGui::Checkbox("Disabled", &disabled)) {
          edit.flags =
              disabled
                  ? (edit.flags | navmesh63::AreaFlagDisabled)
                  : (edit.flags &
                     ~navmesh63::AreaFlagDisabled);
          edited = true;
        }
        if (edited)
          state->last_error =
              navmesh63::update_area(panel, edit);
      }
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Off-mesh links");
    if (panel->links.empty())
      ImGui::TextDisabled(
          "No off-mesh links authored (empty "
          "document; no link is invented)");
    for (const navmesh63::OffMeshLink& link : panel->links) {
      ImGui::PushID(link.id.c_str());
      char label[768];
      std::snprintf(
          label, sizeof(label),
          "%s %s -> %s %s radius=%.2f length=%.2f",
          link.id.c_str(), link.start_area_id.c_str(),
          link.end_area_id.c_str(),
          link.bidirectional ? "bidirectional"
                             : "one-way",
          static_cast<double>(link.radius),
          std::sqrt(
              static_cast<double>(
                  (link.end.x - link.start.x) *
                      (link.end.x - link.start.x) +
                  (link.end.y - link.start.y) *
                      (link.end.y - link.start.y) +
                  (link.end.z - link.start.z) *
                      (link.end.z - link.start.z))));
      if (ImGui::Selectable(
              label, state->selected_link == link.id))
        state->selected_link = link.id;
      ++result.links_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Add Link")) {
      std::string authored;
      state->last_error = author_navmesh_link(
          panel, &state->next_id, &authored);
      if (state->last_error.empty())
        state->selected_link = authored;
    }
    if (!state->selected_link.empty()) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Link")) {
        state->last_error = navmesh63::remove_link(
            panel, state->selected_link);
        if (state->last_error.empty())
          state->selected_link.clear();
      }
      const navmesh63::OffMeshLink* selected =
          panel->find_link(state->selected_link);
      if (selected != nullptr) {
        navmesh63::OffMeshLink edit = *selected;
        bool edited = false;
        edited |= ImGui::Checkbox("Bidirectional",
                                  &edit.bidirectional);
        ImGui::SameLine();
        edited |= detail::slider_float(
            "Link radius (m)", &edit.radius, 0.0f, 5.0f,
            "%.2f");
        if (edited)
          state->last_error =
              navmesh63::update_link(panel, edit);
      }
    }

    const navmesh63::BakePlan plan =
        navmesh63::make_bake_plan(*panel);
    result.plan_error = plan.error;
    result.walkable_areas = plan.walkable_areas;
    result.estimated_voxels = plan.estimated_voxels;
    result.registered = plan.registered;
    result.baked = plan.baked;
    ImGui::Separator();
    if (plan.ok())
      ImGui::TextDisabled(
          "Bake plan (readiness only): cells "
          "%llu x %llu x %llu, estimated voxels %llu, "
          "walkable areas %zu, links %zu "
          "(bidirectional %zu); registered=false, "
          "baked=false",
          static_cast<unsigned long long>(plan.cells_x),
          static_cast<unsigned long long>(plan.cells_y),
          static_cast<unsigned long long>(plan.cells_z),
          static_cast<unsigned long long>(
              plan.estimated_voxels),
          plan.walkable_areas, plan.link_count,
          plan.bidirectional_links);
    else
      detail::error_line(plan.error);
    if (ImGui::SmallButton("Execute Bake"))
      state->last_error = navmesh63::execute_bake(plan);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(refused by name in the data layer)");
    // 146th cut: navmesh bake preview section
    // (authored area types / agents / coverage rows
    // / simulated preview job) inside this Navmesh
    // Bake panel; not registered, registry stays
    // 68.
    const navbake146::SectionResult146 bake_section =
        navbake146::render_section146(
            &state->navbake146,
            &result.navbake146_probe);
    if (!bake_section.error.empty() &&
        state->last_error.empty())
      state->last_error = bake_section.error;
    if (bake_section.error.empty() &&
        state->last_error.compare(0, 10, "Navbake146") ==
            0)
      state->last_error.clear();
    detail::error_line(state->last_error);
    ImGui::TextDisabled(
        "%s", navmesh63::describe_panel(*panel).c_str());
  }
  ImGui::End();
  return result;
}

// ---- Prefab (prefab) -------------------------------
// PrefabLibrary exposes find/size/revision but no
// iteration, so the document keeps the authored id
// index beside the library; ids and library size
// must agree or the mismatch is named in the window
// (rows are never invented to paper over it).
struct PrefabDocument {
  prefab59::PrefabLibrary library;
  std::vector<std::string> ids;  // authored index
  std::vector<prefab59::PrefabInstance> instances;
  bool instantiated = false;  // plain caliber
};

struct PrefabState {
  std::string selected_prefab;    // empty = none (id)
  std::string selected_instance;  // empty = none (id)
  int next_id = 1;
  std::string last_error;
  // 136th cut: override-diff section state
  // (section of this panel, registry stays 68).
  prefab136::SectionState136 override_diff;
};

struct PrefabResult {
  DrawResult draw;  // rows = prefab + expanded rows
  std::size_t prefabs_shown = 0;
  std::size_t nodes_shown = 0;
  std::size_t expanded_shown = 0;
  std::size_t instances_shown = 0;
  std::size_t overrides_shown = 0;
  bool instantiated = false;
  std::string validation_error;
};

inline std::string prefab_document_error(
    const PrefabDocument& document) {
  if (document.ids.size() != document.library.size())
    return "PrefabDocumentIndexMismatch:ids=" +
           std::to_string(document.ids.size()) +
           ":library=" +
           std::to_string(document.library.size()) +
           ":instantiated=false";
  for (const std::string& id : document.ids)
    if (document.library.find(id) == nullptr)
      return "PrefabDocumentIndexDangling:id=" + id +
             ":instantiated=false";
  return "";
}

// Register a definition through the library and the
// authored index together; on refusal neither moves.
inline std::string add_prefab_to_document(
    PrefabDocument* document, prefab59::PrefabDef def) {
  if (document == nullptr)
    return "Panels84NullRefused:prefab_add";
  const std::string id = def.id;
  const std::string error =
      document->library.add(std::move(def));
  if (!error.empty()) return error;
  document->ids.push_back(id);
  return "";
}

// Remove through the library (in-use nesting is
// refused by name there); the index follows only on
// success. Instances of a removed prefab stay as
// records whose resolve() then refuses by name.
inline std::string remove_prefab_from_document(
    PrefabDocument* document, const std::string& id) {
  if (document == nullptr)
    return "Panels84NullRefused:prefab_remove";
  const std::string error = document->library.remove(id);
  if (!error.empty()) return error;
  document->ids.erase(
      std::remove(document->ids.begin(), document->ids.end(),
                  id),
      document->ids.end());
  return "";
}

// Author one prefab on explicit user action only: a
// root with number/bool/text properties and one
// child. When a prefab already exists the new root
// nests the most recent one, so expansion and the
// in-use removal refusal are real data paths, not
// decoration. Authored placeholder values only.
inline std::string author_prefab(
    PrefabDocument* document, int* next_id,
    std::string* authored_id = nullptr) {
  if (document == nullptr || next_id == nullptr)
    return "Panels84NullRefused:prefab_author";
  prefab59::PrefabDef def;
  def.id = detail::unique_id(
      "authored_prefab", next_id,
      [&](const std::string& id) {
        return document->library.find(id) != nullptr;
      });
  prefab59::PrefabNode root;
  root.name = "root";
  if (!document->ids.empty())
    root.nested_prefab = document->ids.back();
  root.properties["scale"] = prefab59::PropValue::num(1.0);
  root.properties["visible"] =
      prefab59::PropValue::flag(true);
  root.properties["label"] =
      prefab59::PropValue::str("authored");
  prefab59::PrefabNode child;
  // Unique per authored prefab: a nesting host child
  // and the nested child must not land on the same
  // expanded path (PrefabExpandedPathDuplicate).
  child.name =
      "child_" + def.id.substr(def.id.rfind('_') + 1);
  child.parent = "root";
  child.properties["offset"] =
      prefab59::PropValue::num(0.5);
  def.nodes = {root, child};
  const std::string id = def.id;
  const std::string error =
      add_prefab_to_document(document, std::move(def));
  if (error.empty() && authored_id != nullptr)
    *authored_id = id;
  return error;
}

// Author one instance record of a prefab that
// expands cleanly (make_instance checks).
inline std::string author_prefab_instance(
    PrefabDocument* document, int* next_id,
    const std::string& prefab_id,
    std::string* authored_id = nullptr) {
  if (document == nullptr || next_id == nullptr)
    return "Panels84NullRefused:prefab_instance";
  if (prefab_id.empty())
    return "PrefabInstanceNoPrefab:prefab_id="
           ":instantiated=false";
  prefab59::PrefabInstance instance;
  const std::string instance_id = detail::unique_id(
      "authored_instance", next_id,
      [&](const std::string& id) {
        for (const prefab59::PrefabInstance& existing :
             document->instances)
          if (existing.instance_id == id) return true;
        return false;
      });
  const std::string error = document->library.make_instance(
      instance_id, prefab_id, &instance);
  if (!error.empty()) return error;
  document->instances.push_back(instance);
  if (authored_id != nullptr) *authored_id = instance_id;
  return "";
}

// Override the first number property of the first
// expanded node of an instance, one step above its
// current resolved value, through set_override
// (kind/path/property checks stay in the data
// layer). No number property is a named refusal.
inline std::string override_first_number(
    PrefabDocument* document,
    const std::string& instance_id) {
  if (document == nullptr)
    return "Panels84NullRefused:prefab_override";
  prefab59::PrefabInstance* instance = nullptr;
  for (prefab59::PrefabInstance& candidate :
       document->instances)
    if (candidate.instance_id == instance_id)
      instance = &candidate;
  if (instance == nullptr)
    return "PrefabInstanceUnknown:id=" + instance_id +
           ":instantiated=false";
  const prefab59::ExpandResult resolved =
      document->library.resolve(*instance);
  if (!resolved.ok()) return resolved.error;
  for (const prefab59::ExpandedNode& node : resolved.nodes)
    for (const auto& [property, value] : node.properties)
      if (value.kind == prefab59::PropValue::Kind::Number)
        return document->library.set_override(
            instance, node.path, property,
            prefab59::PropValue::num(value.number + 1.0));
  return "PrefabOverrideNoNumberProperty:instance=" +
         instance_id + ":instantiated=false";
}

// Instantiating into the scene is outside prefab59
// and is refused by name in this layer, document
// intact, instantiated=false either way.
inline std::string refuse_instantiate_prefab(
    const PrefabDocument& document,
    const std::string& prefab_id) {
  const std::string error = prefab_document_error(document);
  if (!error.empty()) return error;
  return "PrefabInstantiateRefused:id=" + prefab_id +
         ":instantiated=false"
         ":scene_instantiation=NOT_VERIFIED";
}

inline std::string prop_value_text(
    const prefab59::PropValue& value) {
  switch (value.kind) {
    case prefab59::PropValue::Kind::Number: {
      char buf[64];
      std::snprintf(buf, sizeof(buf), "%.4g",
                    value.number);
      return buf;
    }
    case prefab59::PropValue::Kind::Bool:
      return value.boolean ? "true" : "false";
    case prefab59::PropValue::Kind::Text:
      return value.text;
  }
  return "?";
}

inline PrefabResult draw_prefab(
    const char* window_title, PrefabState* state,
    PrefabDocument* document) {
  PrefabResult result;
  if (state == nullptr || document == nullptr) {
    result.draw.error = "Panels84NullRefused:prefab";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Prefab");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu prefabs, %zu instances; "
        "instantiated=false, scene instantiation "
        "NOT_VERIFIED)",
        document->library.size(),
        document->instances.size());
    result.validation_error =
        prefab_document_error(*document);
    result.instantiated = document->instantiated;
    detail::error_line(result.validation_error);

    ImGui::Separator();
    ImGui::TextUnformatted("Prefab library");
    if (document->ids.empty())
      ImGui::TextDisabled(
          "No prefabs authored (empty document; no "
          "definition is invented -- author one "
          "below)");
    for (const std::string& id : document->ids) {
      const prefab59::PrefabDef* def =
          document->library.find(id);
      if (def == nullptr) continue;
      ImGui::PushID(id.c_str());
      std::size_t nested = 0;
      for (const prefab59::PrefabNode& node : def->nodes)
        if (!node.nested_prefab.empty()) ++nested;
      char label[512];
      std::snprintf(label, sizeof(label),
                    "%s nodes=%zu nested=%zu root=%s",
                    id.c_str(), def->nodes.size(), nested,
                    def->root() ? def->root()->name.c_str()
                                : "(none)");
      if (ImGui::Selectable(
              label, state->selected_prefab == id))
        state->selected_prefab = id;
      ++result.prefabs_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Author Prefab")) {
      std::string authored;
      state->last_error = author_prefab(
          document, &state->next_id, &authored);
      if (state->last_error.empty())
        state->selected_prefab = authored;
    }
    if (!state->selected_prefab.empty()) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Prefab")) {
        state->last_error = remove_prefab_from_document(
            document, state->selected_prefab);
        if (state->last_error.empty())
          state->selected_prefab.clear();
      }
      ImGui::SameLine();
      if (ImGui::SmallButton("Instantiate In Scene"))
        state->last_error = refuse_instantiate_prefab(
            *document, state->selected_prefab);
    }

    const prefab59::PrefabDef* selected =
        state->selected_prefab.empty()
            ? nullptr
            : document->library.find(
                  state->selected_prefab);
    if (selected != nullptr) {
      ImGui::Separator();
      ImGui::TextDisabled("Nodes of %s",
                          selected->id.c_str());
      for (const prefab59::PrefabNode& node :
           selected->nodes) {
        ImGui::Text(
            "  %s parent=%s nested=%s properties=%zu",
            node.name.c_str(),
            node.parent.empty() ? "(root)"
                                : node.parent.c_str(),
            node.nested_prefab.empty()
                ? "(none)"
                : node.nested_prefab.c_str(),
            node.properties.size());
        ++result.nodes_shown;
        for (const auto& [property, value] :
             node.properties)
          ImGui::TextDisabled(
              "    %s [%s] = %s", property.c_str(),
              prefab59::prop_kind_name(value.kind),
              prop_value_text(value).c_str());
      }
      const prefab59::ExpandResult expanded =
          document->library.expand(selected->id);
      ImGui::TextDisabled("Expanded tree of %s",
                          selected->id.c_str());
      if (!expanded.ok()) {
        detail::error_line(expanded.error);
      } else {
        for (const prefab59::ExpandedNode& node :
             expanded.nodes) {
          ImGui::Text(
              "  %s depth=%zu source=%s/%s "
              "properties=%zu",
              node.path.c_str(), node.depth,
              node.source_prefab.c_str(),
              node.source_node.c_str(),
              node.properties.size());
          ++result.expanded_shown;
          ++result.draw.rows_shown;
        }
      }
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Instances");
    if (document->instances.empty())
      ImGui::TextDisabled(
          "No instances authored (empty document; "
          "an instance is a record, not a scene "
          "object)");
    for (const prefab59::PrefabInstance& instance :
         document->instances) {
      ImGui::PushID(instance.instance_id.c_str());
      char label[512];
      std::snprintf(label, sizeof(label),
                    "%s of %s overrides=%zu",
                    instance.instance_id.c_str(),
                    instance.prefab_id.c_str(),
                    instance.override_count());
      if (ImGui::Selectable(
              label,
              state->selected_instance ==
                  instance.instance_id))
        state->selected_instance = instance.instance_id;
      ++result.instances_shown;
      for (const auto& [path, props] : instance.overrides)
        for (const auto& [property, value] : props) {
          ImGui::TextDisabled(
              "  override %s.%s [%s] = %s", path.c_str(),
              property.c_str(),
              prefab59::prop_kind_name(value.kind),
              prop_value_text(value).c_str());
          ++result.overrides_shown;
        }
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Author Instance")) {
      std::string authored;
      state->last_error = author_prefab_instance(
          document, &state->next_id,
          state->selected_prefab, &authored);
      if (state->last_error.empty())
        state->selected_instance = authored;
    }
    if (!state->selected_instance.empty()) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Override First Number +1"))
        state->last_error = override_first_number(
            document, state->selected_instance);
      ImGui::SameLine();
      if (ImGui::SmallButton("Revert All Overrides")) {
        for (prefab59::PrefabInstance& instance :
             document->instances)
          if (instance.instance_id ==
              state->selected_instance)
            (void)document->library.revert_all(&instance);
      }
    }
    detail::error_line(state->last_error);
    // 136th cut: instance override diff section
    // (base vs override rows, per-field and
    // whole-instance revert transactions) under
    // the selected instance. A section of this
    // panel, not a registered panel: registry
    // stays 68, real window NOT_VERIFIED.
    if (!state->selected_instance.empty()) {
      for (prefab59::PrefabInstance& instance :
           document->instances)
        if (instance.instance_id ==
            state->selected_instance)
          (void)prefab136::render_section136(
              document->library, &instance,
              &state->override_diff);
    }
    ImGui::TextDisabled(
        "%s",
        prefab59::describe_library(document->library)
            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- Editor Shell Layout (shell) -------------------
struct ShellState {
  float preview_width = 1280.0f;
  float preview_height = 800.0f;
  std::string last_error;
};

struct ShellResult {
  DrawResult draw;  // rows = panel desc rows
  std::size_t panels_shown = 0;
  std::size_t visible_shown = 0;
  std::size_t rects_shown = 0;
  std::size_t bars_shown = 0;
  std::size_t solver_errors = 0;
  bool applied = false;  // model only, never re-docked
  std::string validation_error;
};

// Move one panel to a zone through the data layer;
// MenuBar/StatusBar (and unknown panels) refuse by
// name here, layout intact.
inline std::string move_shell_panel(
    shell::DockLayout* layout, shell::PanelId id,
    shell::DockZone zone) {
  if (layout == nullptr)
    return "Panels84NullRefused:shell_move";
  if (layout->find(id) == nullptr)
    return std::string("ShellPanelUnknown:panel=") +
           shell::panel_name(id) + ":applied=false";
  if (!layout->move_panel(id, zone))
    return std::string("ShellPanelZoneFixed:panel=") +
           shell::panel_name(id) +
           ":zone=" + shell::dock_zone_name(zone) +
           ":applied=false";
  return "";
}

// Transactional layout-params edit: bar heights
// must be positive and ratios/splits inside (0,1),
// the same ranges layout53's ini parser enforces.
inline std::string set_shell_params(
    shell::DockLayout* layout,
    const shell::LayoutParams& params) {
  if (layout == nullptr)
    return "Panels84NullRefused:shell_params";
  const auto bad = [](const char* field, float value) {
    return std::string("ShellLayoutParamInvalid:field=") +
           field + ":value=" + std::to_string(value) +
           ":applied=false";
  };
  if (!std::isfinite(params.menu_h) || params.menu_h <= 0.0f)
    return bad("menu_h", params.menu_h);
  if (!std::isfinite(params.toolbar_h) ||
      params.toolbar_h <= 0.0f)
    return bad("toolbar_h", params.toolbar_h);
  if (!std::isfinite(params.status_h) ||
      params.status_h <= 0.0f)
    return bad("status_h", params.status_h);
  const struct {
    const char* field;
    float value;
  } ratios[] = {{"left_ratio", params.left_ratio},
                {"right_ratio", params.right_ratio},
                {"bottom_ratio", params.bottom_ratio},
                {"right_split", params.right_split},
                {"bottom_split", params.bottom_split}};
  for (const auto& ratio : ratios)
    if (!std::isfinite(ratio.value) ||
        !(ratio.value > 0.0f && ratio.value < 1.0f))
      return bad(ratio.field, ratio.value);
  layout->params = params;
  return "";
}

// Applying this document to the real dock space is
// outside the shell model and is refused by name,
// layout intact, applied=false either way.
inline std::string refuse_apply_shell_layout(
    const shell::DockLayout& layout) {
  return "ShellLayoutApplyRefused:panels=" +
         std::to_string(layout.panels.size()) +
         ":applied=false:real_window=NOT_VERIFIED";
}

inline ShellResult draw_shell_layout(
    const char* window_title, ShellState* state,
    shell::DockLayout* layout) {
  ShellResult result;
  if (state == nullptr || layout == nullptr) {
    result.draw.error = "Panels84NullRefused:shell";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Editor Shell Layout");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu shell panels; applied=false, real "
        "window NOT_VERIFIED, ImGui %s)",
        layout->panels.size(),
        shell::kImGuiVendoredVersion);
    if (layout->panels.empty())
      ImGui::TextDisabled(
          "No shell panels in this layout (empty "
          "document; the solver places nothing)");

    static const char* const kZoneNames[] = {
        "Top", "Left", "Right",
        "Bottom", "Center", "Floating"};
    for (const shell::PanelDesc& desc : layout->panels) {
      ImGui::PushID(shell::panel_name(desc.id));
      char label[512];
      std::snprintf(label, sizeof(label),
                    "%s [%s] min %.0fx%.0f",
                    shell::panel_name(desc.id),
                    shell::dock_zone_name(desc.zone),
                    static_cast<double>(desc.min_w),
                    static_cast<double>(desc.min_h));
      ImGui::Selectable(label, desc.visible);
      ImGui::SameLine();
      bool shown = desc.visible;
      if (ImGui::Checkbox("Visible", &shown)) {
        if (!layout->set_visible(desc.id, shown))
          state->last_error =
              std::string("ShellPanelUnknown:panel=") +
              shell::panel_name(desc.id) +
              ":applied=false";
      }
      ImGui::SameLine();
      int zone_index = static_cast<int>(desc.zone);
      if (detail::combo_index("Zone", &zone_index,
                              kZoneNames, 6))
        state->last_error = move_shell_panel(
            layout, desc.id,
            static_cast<shell::DockZone>(zone_index));
      ++result.panels_shown;
      if (desc.visible) ++result.visible_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Layout params");
    {
      shell::LayoutParams edit = layout->params;
      bool edited = false;
      edited |= detail::slider_float(
          "Menu height", &edit.menu_h, 1.0f, 80.0f,
          "%.0f");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Toolbar height", &edit.toolbar_h, 1.0f, 80.0f,
          "%.0f");
      edited |= detail::slider_float(
          "Status height", &edit.status_h, 1.0f, 80.0f,
          "%.0f");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Left ratio", &edit.left_ratio, 0.05f, 0.6f,
          "%.2f");
      edited |= detail::slider_float(
          "Right ratio", &edit.right_ratio, 0.05f, 0.6f,
          "%.2f");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Bottom ratio", &edit.bottom_ratio, 0.05f,
          0.6f, "%.2f");
      edited |= detail::slider_float(
          "Right split", &edit.right_split, 0.05f, 0.95f,
          "%.2f");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Bottom split", &edit.bottom_split, 0.05f,
          0.95f, "%.2f");
      if (edited)
        state->last_error =
            set_shell_params(layout, edit);
    }
    if (ImGui::SmallButton("Reset To Current Layout"))
      *layout = shell::shuttleforge_current_layout();
    ImGui::SameLine();
    if (ImGui::SmallButton("Reset To UE Default Layout"))
      *layout = shell::ue_default_layout();
    ImGui::SameLine();
    if (ImGui::SmallButton("Apply Layout"))
      state->last_error =
          refuse_apply_shell_layout(*layout);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(apply is refused by name; this is the "
        "layout model, not the dock space)");

    ImGui::Separator();
    ImGui::TextUnformatted("Solver preview");
    detail::slider_float("Preview width",
                         &state->preview_width, 320.0f,
                         2560.0f, "%.0f");
    ImGui::SameLine();
    detail::slider_float("Preview height",
                         &state->preview_height, 240.0f,
                         1600.0f, "%.0f");
    const shell::LayoutResult solved = shell::solve_layout(
        *layout, state->preview_width,
        state->preview_height);
    result.solver_errors = solved.errors.size();
    for (const std::string& error : solved.errors)
      detail::error_line("solve_layout: " + error);
    const float canvas_w = 480.0f;
    const float canvas_h = 270.0f;
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRect(
        origin,
        ImVec2(origin.x + canvas_w, origin.y + canvas_h),
        IM_COL32(120, 120, 130, 255));
    const float scale_x =
        state->preview_width > 0.0f
            ? canvas_w / state->preview_width
            : 0.0f;
    const float scale_y =
        state->preview_height > 0.0f
            ? canvas_h / state->preview_height
            : 0.0f;
    for (const auto& [id, rect] : solved.rects) {
      const ImVec2 min(origin.x + rect.x * scale_x,
                       origin.y + rect.y * scale_y);
      const ImVec2 max(
          origin.x + rect.right() * scale_x,
          origin.y + rect.bottom() * scale_y);
      draw_list->AddRect(min, max,
                         IM_COL32(90, 160, 220, 255));
      draw_list->AddText(
          ImVec2(min.x + 3.0f, min.y + 2.0f),
          IM_COL32(220, 225, 235, 255),
          shell::panel_name(id));
      ++result.bars_shown;
    }
    ImGui::Dummy(ImVec2(canvas_w, canvas_h));
    const float window_area = state->preview_width *
                              state->preview_height;
    for (const auto& [id, rect] : solved.rects) {
      char label[512];
      std::snprintf(label, sizeof(label),
                    "%s rect %.0f,%.0f %.0fx%.0f",
                    shell::panel_name(id),
                    static_cast<double>(rect.x),
                    static_cast<double>(rect.y),
                    static_cast<double>(rect.w),
                    static_cast<double>(rect.h));
      ImGui::TextUnformatted(label);
      ImGui::ProgressBar(
          window_area > 0.0f
              ? detail::clamp01(rect.area() / window_area)
              : 0.0f,
          ImVec2(320.0f, 0.0f), label);
      ++result.rects_shown;
    }
    const std::vector<std::string> lines =
        detail::split_lines(shell::serialize_layout(*layout));
    ImGui::TextDisabled(
        "Serialized layout: %zu lines (text model "
        "only, nothing written)",
        lines.size());
    detail::error_line(state->last_error);
  }
  ImGui::End();
  return result;
}

// ---- Panel Data Adapters (panels_data) -------------
// Adapter outputs fed by the caller every frame
// (EditorApp: document outliner nodes, merged
// content entries, AICL console rows when a console
// is attached). This panel renders the binding; it
// owns no document and executes nothing.
struct PanelsDataInput {
  std::vector<shell::OutlinerNode> outliner_nodes;
  std::vector<shell::ContentEntry> content_entries;
  std::vector<panels::AiclPanelRow> aicl_rows;
  bool aicl_console_attached = false;
};

struct PanelsDataState {
  char outliner_filter[64] = {};
  char content_search[64] = {};
  bool show_all_content = true;
  std::string last_error;
};

struct PanelsDataResult {
  DrawResult draw;  // rows = all adapter rows shown
  std::size_t outliner_rows = 0;
  std::size_t content_rows = 0;
  std::size_t content_folders = 0;
  std::size_t aicl_rows = 0;
  std::size_t bars_shown = 0;
  bool executed = false;  // adapters execute nothing
  bool a3_online_authorized = false;
};

// Script execution is outside the adapter layer and
// is refused by name, input intact, executed=false.
inline std::string refuse_execute_adapter_script(
    const std::string& script_path) {
  return "PanelsDataExecuteRefused:script=" + script_path +
         ":executed=false"
         ":a3_online_authorized=false";
}

inline PanelsDataResult draw_panels_data(
    const char* window_title, PanelsDataState* state,
    const PanelsDataInput& input) {
  PanelsDataResult result;
  if (state == nullptr) {
    result.draw.error = "Panels84NullRefused:panels_data";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Panel Data Adapters");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(document/content/AICL bindings; "
        "executed=false, a3_online_authorized=false)");

    ImGui::Separator();
    ImGui::TextUnformatted(
        "Document -> Outliner (outliner_from_document)");
    detail::text_input("Outliner filter",
                       state->outliner_filter,
                       sizeof(state->outliner_filter));
    if (input.outliner_nodes.empty())
      ImGui::TextDisabled(
          "No document objects bound (empty "
          "document; no node is invented)");
    {
      std::map<std::uint64_t, const shell::OutlinerNode*>
          by_id;
      std::set<std::uint64_t> expanded;
      for (const shell::OutlinerNode& node :
           input.outliner_nodes) {
        by_id[node.id] = &node;
        expanded.insert(node.id);
      }
      const std::vector<shell::OutlinerRow> rows =
          shell::build_outliner_rows(
              input.outliner_nodes, expanded, {},
              state->outliner_filter);
      for (const shell::OutlinerRow& row : rows) {
        const auto found = by_id.find(row.id);
        if (found == by_id.end()) continue;
        const shell::OutlinerNode& node = *found->second;
        char label[768];
        std::snprintf(
            label, sizeof(label), "%*s%s [%s]%s%s",
            row.depth * 2, "", node.name.c_str(),
            node.kind.c_str(),
            node.hidden ? " hidden" : "",
            node.locked ? " locked" : "");
        ImGui::Selectable(label, row.selected);
        ++result.outliner_rows;
        ++result.draw.rows_shown;
      }
      if (!input.outliner_nodes.empty() && rows.empty())
        ImGui::TextDisabled(
            "Outliner filter matches no document "
            "object (filter kept, rows not invented)");
    }

    ImGui::Separator();
    ImGui::TextUnformatted(
        "Scan + manifest -> Content Browser "
        "(content_merged)");
    detail::text_input("Content search",
                       state->content_search,
                       sizeof(state->content_search));
    ImGui::SameLine();
    ImGui::Checkbox("Show all folders",
                    &state->show_all_content);
    const std::vector<std::string> folders =
        shell::content_folders(input.content_entries);
    result.content_folders = folders.size();
    ImGui::TextDisabled("%zu folder(s) over %zu entries",
                        folders.size(),
                        input.content_entries.size());
    if (input.content_entries.empty())
      ImGui::TextDisabled(
          "No content entries bound (empty scan and "
          "manifest; no entry is invented)");
    std::vector<shell::ContentEntry> shown;
    if (state->content_search[0] != '\0' ||
        !state->show_all_content) {
      shown = shell::browse_content(
          input.content_entries, "",
          state->content_search);
    } else {
      shown = input.content_entries;
      std::sort(shown.begin(), shown.end(),
                [](const shell::ContentEntry& a,
                   const shell::ContentEntry& b) {
                  return a.path < b.path;
                });
    }
    std::uint64_t max_size = 0;
    for (const shell::ContentEntry& entry : shown)
      max_size = std::max(max_size, entry.size_bytes);
    for (const shell::ContentEntry& entry : shown) {
      ImGui::PushID(entry.path.c_str());
      char label[1024];
      std::snprintf(
          label, sizeof(label), "%s [%s] %llu bytes %s",
          entry.path.c_str(),
          shell::asset_kind_name(entry.kind),
          static_cast<unsigned long long>(
              entry.size_bytes),
          entry.registered ? "registered"
                           : "not imported");
      ImGui::Selectable(label, false);
      char bar_label[256];
      std::snprintf(
          bar_label, sizeof(bar_label), "%s %llu bytes",
          entry.path.c_str(),
          static_cast<unsigned long long>(
              entry.size_bytes));
      ImGui::ProgressBar(
          max_size == 0
              ? 0.0f
              : detail::clamp01(
                    static_cast<float>(entry.size_bytes) /
                    static_cast<float>(max_size)),
          ImVec2(320.0f, 0.0f), bar_label);
      ++result.bars_shown;
      ++result.content_rows;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (!input.content_entries.empty() && shown.empty())
      ImGui::TextDisabled(
          "Content search/folder matches no entry "
          "(search kept, rows not invented)");

    ImGui::Separator();
    ImGui::TextUnformatted(
        "AICL console -> AICL panel "
        "(aicl_rows_from_console)");
    if (!input.aicl_console_attached)
      ImGui::TextDisabled(
          "No AICL console attached (adapter input "
          "empty; no script row is invented)");
    else if (input.aicl_rows.empty())
      ImGui::TextDisabled(
          "AICL console attached with no script rows "
          "(empty registry)");
    for (const panels::AiclPanelRow& row : input.aicl_rows) {
      ImGui::PushID(row.name.c_str());
      char label[1024];
      std::snprintf(
          label, sizeof(label),
          "%s [%s] version=%llu healthy=%s outcome=%s",
          row.name.c_str(),
          shell::aicl_status_name(row.status),
          static_cast<unsigned long long>(row.version),
          row.healthy ? "true" : "false",
          row.outcome.empty() ? "(none)"
                              : row.outcome.c_str());
      ImGui::Selectable(label, false);
      if (!row.message.empty())
        ImGui::TextDisabled("  %s", row.message.c_str());
      ++result.aicl_rows;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Execute Script"))
      state->last_error = refuse_execute_adapter_script(
          input.aicl_rows.empty()
              ? std::string("(none)")
              : input.aicl_rows.front().script_path);
    ImGui::SameLine();
    if (ImGui::SmallButton("Authorize Online"))
      state->last_error =
          shell::AiclPanelModel{}.authorize_online() +
          ":a3_online_authorized=false";
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(both refused by name; adapters bind data, "
        "they run nothing)");
    detail::error_line(state->last_error);
  }
  ImGui::End();
  return result;
}

// ---- Layout Persistence (layout_persist) -----------
// Config policy over a shell layout document. The
// config default (enabled, plain ini filename) is
// the data layer's policy, not a claim that
// EditorApp applied it: written=false, loaded=false
// and file IO is refused by name in this layer.
struct LayoutPersistDocument {
  layout53::LayoutPersistConfig config;
  shell::DockLayout layout =
      shell::shuttleforge_current_layout();
  bool written = false;  // plain caliber
  bool loaded = false;
};

struct LayoutPersistState {
  char filename_buffer[128] = {};
  bool filename_initialized = false;
  std::string last_error;
};

struct LayoutPersistResult {
  DrawResult draw;  // rows = ini text lines
  std::size_t ini_lines_shown = 0;
  std::size_t panels_shown = 0;
  bool roundtrip_ok = false;
  bool enabled_shown = false;
  bool written = false;
  bool loaded = false;
  std::string validation_error;
};

// Transactional filename edit: a name the data
// layer refuses (path escape, non-ini, empty) is
// named and never stored.
inline std::string set_layout_persist_filename(
    LayoutPersistDocument* document,
    const std::string& filename) {
  if (document == nullptr)
    return "Panels84NullRefused:layout_filename";
  layout53::LayoutPersistConfig candidate = document->config;
  candidate.filename = filename;
  const std::string error =
      layout53::validate_persist_config(candidate);
  if (!error.empty()) return error;
  document->config = candidate;
  return "";
}

inline std::string set_layout_persist_enabled(
    LayoutPersistDocument* document, bool enabled) {
  if (document == nullptr)
    return "Panels84NullRefused:layout_enabled";
  layout53::LayoutPersistConfig candidate = document->config;
  candidate.enabled = enabled;
  const std::string error =
      layout53::validate_persist_config(candidate);
  if (!error.empty()) return error;
  document->config = candidate;
  return "";
}

// Reading/writing the ini file is the caller's job
// (layout53 has no file IO) and is refused by name
// here, document intact, written/loaded false.
inline std::string refuse_write_layout_ini(
    const LayoutPersistDocument& document) {
  const std::string error =
      layout53::validate_persist_config(document.config);
  if (!error.empty()) return error;
  return "LayoutIniWriteRefused:filename=" +
         document.config.filename +
         ":written=false:persistence=NOT_VERIFIED";
}

inline std::string refuse_load_layout_ini(
    const LayoutPersistDocument& document) {
  const std::string error =
      layout53::validate_persist_config(document.config);
  if (!error.empty()) return error;
  return "LayoutIniLoadRefused:filename=" +
         document.config.filename +
         ":loaded=false:persistence=NOT_VERIFIED";
}

inline LayoutPersistResult draw_layout_persistence(
    const char* window_title, LayoutPersistState* state,
    LayoutPersistDocument* document) {
  LayoutPersistResult result;
  if (state == nullptr || document == nullptr) {
    result.draw.error =
        "Panels84NullRefused:layout_persist";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    if (!state->filename_initialized) {
      detail::copy_to_buffer(state->filename_buffer,
                             sizeof(state->filename_buffer),
                             document->config.filename);
      state->filename_initialized = true;
    }
    ImGui::TextUnformatted("Layout Persistence");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(ini v%d policy; written=false, "
        "loaded=false, persistence NOT_VERIFIED)",
        document->config.version);
    result.validation_error =
        layout53::validate_persist_config(document->config);
    result.enabled_shown = document->config.enabled;
    result.written = document->written;
    result.loaded = document->loaded;
    result.panels_shown = document->layout.panels.size();
    detail::error_line(result.validation_error);

    bool enabled = document->config.enabled;
    if (ImGui::Checkbox("Persistence enabled (policy)",
                        &enabled))
      state->last_error =
          set_layout_persist_enabled(document, enabled);
    if (!document->config.enabled)
      ImGui::TextDisabled(
          "Persistence disabled by policy "
          "(ini_filename_for_imgui is empty; ImGui "
          "ini persistence stays off)");
    const bool filename_submitted = detail::text_input(
        "Ini filename", state->filename_buffer,
        sizeof(state->filename_buffer));
    ImGui::SameLine();
    if (ImGui::SmallButton("Apply Filename") ||
        filename_submitted) {
      state->last_error = set_layout_persist_filename(
          document, state->filename_buffer);
      if (!state->last_error.empty())
        detail::copy_to_buffer(
            state->filename_buffer,
            sizeof(state->filename_buffer),
            document->config.filename);
    }
    std::string ini_error;
    const std::optional<std::string> ini_filename =
        layout53::ini_filename_for_imgui(document->config,
                                         &ini_error);
    ImGui::TextDisabled(
        "ini_filename_for_imgui: %s",
        !ini_error.empty()
            ? ini_error.c_str()
            : (ini_filename && !ini_filename->empty()
                   ? ini_filename->c_str()
                   : "(empty: disabled)"));
    ImGui::TextDisabled(
        "Layout document: %zu shell panels (model "
        "only, not the live dock space)",
        document->layout.panels.size());
    if (document->layout.panels.empty())
      ImGui::TextDisabled(
          "No shell panels in the layout document "
          "(empty document; the ini text carries "
          "params only and its parse refuses by "
          "name)");

    const std::string ini_text =
        layout53::serialize_layout_ini(document->layout);
    const std::vector<std::string> lines =
        detail::split_lines(ini_text);
    ImGui::Separator();
    ImGui::TextUnformatted("Serialized ini (preview)");
    if (ImGui::BeginChild("layout_ini_preview",
                          ImVec2(0.0f, 180.0f), true)) {
      for (const std::string& line : lines) {
        ImGui::TextUnformatted(line.c_str());
        ++result.ini_lines_shown;
        ++result.draw.rows_shown;
      }
    }
    ImGui::EndChild();
    std::string parse_error;
    const std::optional<shell::DockLayout> parsed =
        layout53::parse_layout_ini(ini_text, &parse_error);
    result.roundtrip_ok = parsed.has_value();
    if (parsed)
      ImGui::TextDisabled(
          "parse_layout_ini round-trip: ok, %zu "
          "panels (strict parse, in memory only)",
          parsed->panels.size());
    else
      detail::error_line(
          "parse_layout_ini round-trip refused: " +
          parse_error);
    if (ImGui::SmallButton("Write Ini File"))
      state->last_error =
          refuse_write_layout_ini(*document);
    ImGui::SameLine();
    if (ImGui::SmallButton("Load Ini File"))
      state->last_error =
          refuse_load_layout_ini(*document);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(both refused by name; the caller owns "
        "file IO)");
    detail::error_line(state->last_error);
  }
  ImGui::End();
  return result;
}

// ---- Menu Toolbar Actions (actions) ----------------
struct ActionsState {
  std::string selected_action;  // empty = none (id)
  int next_id = 1;
  std::string last_error;
};

struct ActionsResult {
  DrawResult draw;  // rows = action rows
  std::size_t actions_shown = 0;
  std::size_t toolbar_shown = 0;
  std::size_t enabled_shown = 0;
  std::size_t bound_shown = 0;
  bool executed = false;  // nothing executes here
  std::string validation_error;
};

// Author one unbound action with data-layer-shaped
// defaults on explicit user action only.
inline std::string author_action(
    actions54::ActionRegistry* registry, int* next_id,
    std::string* authored_id = nullptr) {
  if (registry == nullptr || next_id == nullptr)
    return "Panels84NullRefused:action_author";
  actions54::ActionDesc desc;
  desc.id = detail::unique_id(
      "authored_action", next_id,
      [&](const std::string& id) {
        return registry->find(id) != nullptr;
      });
  desc.label = "Authored Action " +
               desc.id.substr(desc.id.rfind('_') + 1);
  desc.menu_path = "Authored/" + desc.label;
  desc.enable = actions54::EnableWhen::Always;
  desc.in_toolbar = false;
  const std::string id = desc.id;
  const std::string error =
      registry->register_action(std::move(desc));
  if (error.empty() && authored_id != nullptr)
    *authored_id = id;
  return error;
}

// Binding an execute callback here would fake an
// execution surface the app never wired, so it is
// refused by name; actions stay unbound and
// execute() refuses by name in the data layer.
inline std::string refuse_bind_action(
    const actions54::ActionRegistry& registry,
    const std::string& id) {
  const actions54::ActionDesc* desc = registry.find(id);
  if (desc == nullptr)
    return "ActionUnknown:id=" + id + ":executed=false";
  return "ActionBindRefused:id=" + id +
         ":bound=" + (desc->run ? "true" : "false") +
         ":executed=false:real_window=NOT_VERIFIED";
}

inline ActionsResult draw_menu_toolbar_actions(
    const char* window_title, ActionsState* state,
    actions54::ActionRegistry* registry,
    const actions54::ActionContext& context) {
  ActionsResult result;
  if (state == nullptr || registry == nullptr) {
    result.draw.error = "Panels84NullRefused:actions";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Menu Toolbar Actions");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu registered, %zu toolbar; "
        "executed=false, real window NOT_VERIFIED)",
        registry->size(),
        registry->toolbar_actions().size());
    ImGui::TextDisabled(
        "Context: play=%s has_document=%s "
        "has_selection=%s selection_locked=%s "
        "document_dirty=%s",
        shell::play_mode_name(context.play),
        context.has_document ? "true" : "false",
        context.has_selection ? "true" : "false",
        context.selection_locked ? "true" : "false",
        context.document_dirty ? "true" : "false");

    ImGui::Separator();
    if (registry->actions().empty())
      ImGui::TextDisabled(
          "No actions registered (empty document; "
          "the builtin descriptors are not "
          "pre-registered -- register them below)");
    for (const actions54::ActionDesc& desc :
         registry->actions()) {
      ImGui::PushID(desc.id.c_str());
      const bool enabled =
          registry->is_enabled(desc.id, context);
      const bool bound = static_cast<bool>(desc.run);
      char label[1024];
      std::snprintf(
          label, sizeof(label),
          "%s [%s] shortcut=%s enable=%s enabled=%s "
          "toolbar=%s bound=%s",
          desc.label.c_str(), desc.menu_path.c_str(),
          desc.shortcut.empty() ? "(none)"
                                : desc.shortcut.c_str(),
          actions54::enable_when_name(desc.enable),
          enabled ? "true" : "false",
          desc.in_toolbar ? "true" : "false",
          bound ? "true" : "false");
      if (ImGui::Selectable(
              label, state->selected_action == desc.id))
        state->selected_action = desc.id;
      ++result.actions_shown;
      if (desc.in_toolbar) ++result.toolbar_shown;
      if (enabled) ++result.enabled_shown;
      if (bound) ++result.bound_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Register Builtin Actions"))
      state->last_error =
          actions54::register_builtin_actions(*registry);
    ImGui::SameLine();
    if (ImGui::SmallButton("Author Action")) {
      std::string authored;
      state->last_error =
          author_action(registry, &state->next_id,
                        &authored);
      if (state->last_error.empty())
        state->selected_action = authored;
    }
    if (!state->selected_action.empty()) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Execute Action"))
        state->last_error = registry->execute(
            state->selected_action, context);
      ImGui::SameLine();
      if (ImGui::SmallButton("Bind Action"))
        state->last_error = refuse_bind_action(
            *registry, state->selected_action);
    }
    ImGui::TextDisabled(
        "(execute of an unbound/disabled action and "
        "binding here are refused by name)");
    detail::error_line(state->last_error);
  }
  ImGui::End();
  return result;
}

}  // namespace wf::editor::panels84
