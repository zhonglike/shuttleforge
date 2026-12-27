#pragma once

// Shuttleforge editor step 27 (seventy-eighth cut B
// group, 2026-12-26): third batch of real ImGui
// rendering for five registry panels that were
// data-layer stubs after the seventy-seventh cut.
// The five, by registry id (panel name in
// parentheses), each drawn from its existing data
// layer, never from invented rows:
//
//   lighting (Lighting)          -- lighting59
//     LightingPanel: light rows (kind, colour swatch,
//     intensity, cast-shadow, direction/position/range/
//     cone by kind), selected-light sliders, shadow
//     settings (resolution/cascades/lambda/biases/
//     filter) and the cascade split preview bar.
//     lighting59 has no transactional setter, so every
//     edit validates a candidate panel with
//     validate_panel and only a valid candidate
//     replaces the document; refusals are named.
//   physics (Physics)            -- physics60
//     PhysicsPanel: collider rows (kind, dimensions,
//     trigger, layer/mask, friction/restitution,
//     analytic volume) and rigid-body rows (mass,
//     kinematic, damping, gravity scale, CCD, sleep,
//     frozen axes), edited through the transactional
//     update_collider/update_body/add/remove APIs.
//     simulated=false: no physics simulation runs.
//   audio (Audio)                -- audio60
//     AudioPanel: mixer bus tree (depth indent, volume
//     dB slider, mute/solo, effect slots, effective
//     gain/audibility), spatial source rows (route,
//     attenuation model, min/max distance, priority,
//     HRTF) with the attenuation curve at a preview
//     distance, voice-cap selection preview. Edited
//     through update_bus/update_source and friends;
//     audio device output stays NOT_VERIFIED.
//   input (Input Mapping)        -- input60
//     InputMap: action rows (button/axis, deadzone,
//     sensitivity, invert), binding rows (key, scale,
//     shared), key conflicts by name, axis shaping
//     curve from apply_axis, deterministic save text
//     line count. Edited through update_action/
//     add_binding/remove/rebind; real input devices
//     stay NOT_VERIFIED.
//   weather (Weather)            -- weather64
//     WeatherPanel: current settings sliders, state
//     combo, preset rows with apply/remove/save, and
//     the deterministic transition preview to the
//     selected preset. Multi-field state changes go
//     through a draft: each edit tries set_current,
//     a refusal is named and the draft is kept (the
//     panel untouched) until the draft validates, so
//     clear -> rain is reachable without inventing
//     values. applied_to_scene=false everywhere and
//     apply_to_scene is refused by name, as in the
//     data layer.
//
// Window titles stay the window75 titles
// ("Title###panel_id") so the docking seed tab
// assignment still lands; the panel name above is
// the in-window heading. With these five, implemented
// panels are 15 (window75 + panels76 + panels77) + 5
// = 20 of 65 and the remaining data-layer stubs are
// 45; stub_panels78 below is the stub set EditorApp
// still submits as labelled stubs. Empty documents
// draw their named empty state; nothing is fabricated
// to fill a panel (lighting/weather documents start
// at their data layer's own defaults, disclosed in
// the window). Caliber: kRealWindowVerified stays
// false -- the VM has no DISPLAY, real-window GUI
// rendering is NOT_VERIFIED, and real clicks are not
// verified either. What is verified headless
// (tests/test_editor78.cpp) is that each draw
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
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_audio60.h"
#include "weftforge/editor/editor_collision147.h"
#include "weftforge/editor/editor_input60.h"
#include "weftforge/editor/editor_input148.h"
#include "weftforge/editor/editor_lightbake145.h"
#include "weftforge/editor/editor_mixer149.h"
#include "weftforge/editor/editor_lighting59.h"
#include "weftforge/editor/editor_panels77.h"
#include "weftforge/editor/editor_physics60.h"
#include "weftforge/editor/editor_weather162.h"
#include "weftforge/editor/editor_weather64.h"

namespace wf::editor::panels78 {

namespace reg = registry73;
namespace win = window75;

inline constexpr bool kRealWindowVerified = false;
// A3 (AICL online channel) is not authorized and no
// AiPolicy is widened by rendering these panels;
// mirrors panels77's caliber flags.
inline constexpr bool kA3OnlineAuthorized =
    panels77::kA3OnlineAuthorized;
inline constexpr bool kAiPolicyWidened =
    panels77::kAiPolicyWidened;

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
    {"lighting", "Lighting", "editor_lighting59.h"},
    {"physics", "Physics", "editor_physics60.h"},
    {"audio", "Audio", "editor_audio60.h"},
    {"input", "Input Mapping", "editor_input60.h"},
    {"weather", "Weather", "editor_weather64.h"}};

inline constexpr std::size_t kRenderedCount =
    sizeof(kRenderedPanels) / sizeof(kRenderedPanels[0]);

// Implemented total after this batch: window75 five
// plus panels76 five plus panels77 five plus these.
inline constexpr std::size_t kImplementedTotal =
    panels77::kImplementedTotal + kRenderedCount;

inline const RenderedPanel* find_rendered(
    const std::string& panel_id) {
  for (const RenderedPanel& panel : kRenderedPanels)
    if (panel_id == panel.panel_id) return &panel;
  return nullptr;
}

inline bool is_rendered78(const std::string& panel_id) {
  return find_rendered(panel_id) != nullptr;
}

// True when the panel has a real window from any
// batch so far (window75, panels76, panels77 or
// this batch).
inline bool is_rendered_any(const std::string& panel_id) {
  return panels77::is_rendered_any(panel_id) ||
         is_rendered78(panel_id);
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
      panels77::validate_rendered(registry);
  if (!prior_error.empty()) return prior_error;
  for (const RenderedPanel& panel : kRenderedPanels) {
    if (reg::find_panel(registry, panel.panel_id) == nullptr)
      return std::string("Panels78UnknownPanelRefused:id=") +
             panel.panel_id;
    if (panels77::is_rendered_any(panel.panel_id))
      return std::string("Panels78AlreadyImplemented:id=") +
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
// data-layer stubs (panels77 stub set minus the five
// rendered here), in registry sorted order.
inline std::vector<reg::PanelEntry> stub_panels78(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       panels77::stub_panels77(registry, visibility))
    if (!is_rendered78(entry.panel_id)) out.push_back(entry);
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
        is_rendered78(entry.panel_id))
      out.push_back(entry);
  return out;
}

inline std::string describe_panels78(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  return "EditorPanels78 panels=" +
         std::to_string(registry.panels.size()) +
         " implemented=" + std::to_string(kImplementedTotal) +
         " rendered78=" + std::to_string(kRenderedCount) +
         " stubs_remaining=" +
         std::to_string(stub_remaining_count(registry)) +
         " stubs_shown=" +
         std::to_string(
             stub_panels78(registry, visibility).size()) +
         " rendered_shown=" +
         std::to_string(
             rendered_visible(registry, visibility).size()) +
         " window_open=false"
         " real_window=NOT_VERIFIED";
}

namespace detail {

// Slider over a double field; true when the user
// moved it (the caller then runs the data-layer
// setter/validation on the edited copy).
inline bool slider_double(const char* label, double* value,
                          double lo, double hi,
                          const char* fmt) {
  float v = static_cast<float>(*value);
  ImGui::SetNextItemWidth(180.0f);
  if (ImGui::SliderFloat(label, &v, static_cast<float>(lo),
                         static_cast<float>(hi), fmt)) {
    *value = static_cast<double>(v);
    return true;
  }
  return false;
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

}  // namespace detail

// ---- Lighting (lighting) ---------------------------
struct LightingState {
  std::string selected_id;  // empty = none
  float cascade_near = 0.1f;
  float cascade_far = 200.0f;
  int next_id = 1;
  std::string last_error;
  // 145th cut: lightmap density / bake preview
  // section state (authored atlas pages / object
  // rows / simulated preview job), drawn below
  // the cascade split preview.
  lightbake145::State145 lightbake145 =
      lightbake145::make_default_state145();
};

struct LightingResult {
  DrawResult draw;  // rows_shown = lights drawn
  std::size_t casters_shown = 0;
  std::size_t cascade_splits_shown = 0;
  std::string validation_error;
  // 145th cut: lightmap density / bake preview
  // section probe, filled by draw_lighting
  // (section of that panel, registry stays 68).
  lightbake145::Probe145 lightbake145_probe;
};

// lighting59 has no transactional setter: validate a
// candidate panel and only then replace the document.
// A refusal is named and the panel is untouched.
inline std::string apply_lighting_candidate(
    LightingState* state, lighting59::LightingPanel* panel,
    const lighting59::LightingPanel& candidate) {
  if (state == nullptr || panel == nullptr)
    return "Panels78NullRefused:lighting_apply";
  const std::string error = lighting59::validate_panel(candidate);
  state->last_error = error;
  if (error.empty()) *panel = candidate;
  return error;
}

inline LightingResult draw_lighting(
    const char* window_title, LightingState* state,
    lighting59::LightingPanel* panel) {
  LightingResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels78NullRefused:lighting";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    std::size_t casters = 0;
    for (const lighting59::Light& light : panel->lights)
      if (light.cast_shadow) ++casters;
    ImGui::TextUnformatted("Lighting");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu lights, %zu shadow casters; shadow_render "
        "NOT_VERIFIED, real GPU NOT_VERIFIED)",
        panel->lights.size(), casters);
    result.validation_error = lighting59::validate_panel(*panel);
    detail::error_line(result.validation_error);

    // Light rows; a click selects for the sliders below.
    if (panel->lights.empty())
      ImGui::TextDisabled(
          "No lights in this panel (empty document; add "
          "one below, none is invented)");
    for (const lighting59::Light& light : panel->lights) {
      ImGui::PushID(light.id.c_str());
      const ImVec2 swatch = ImGui::GetCursorScreenPos();
      const float h = ImGui::GetTextLineHeight();
      const auto channel = [](double v) {
        return static_cast<int>(
            std::clamp(v, 0.0, 1.0) * 255.0);
      };
      ImGui::GetWindowDrawList()->AddRectFilled(
          swatch, ImVec2(swatch.x + h, swatch.y + h),
          IM_COL32(channel(light.color.r),
                   channel(light.color.g),
                   channel(light.color.b), 255));
      ImGui::Dummy(ImVec2(h + 4.0f, h));
      ImGui::SameLine();
      char label[256];
      std::snprintf(
          label, sizeof(label),
          "%s [%s] intensity %.3g%s", light.id.c_str(),
          lighting59::light_kind_name(light.kind),
          light.intensity,
          light.cast_shadow ? " cast_shadow" : "");
      if (ImGui::Selectable(label,
                            state->selected_id == light.id))
        state->selected_id = light.id;
      // Kind-specific fields, from the data layer only.
      if (light.kind == lighting59::LightKind::Directional ||
          light.kind == lighting59::LightKind::Spot) {
        double dir[3] = {0.0, 0.0, 0.0};
        if (lighting59::normalized_direction(light, dir))
          ImGui::TextDisabled(
              "  direction (%.2f, %.2f, %.2f) normalized",
              dir[0], dir[1], dir[2]);
        else
          ImGui::TextDisabled("  direction invalid (zero?)");
      }
      if (light.kind == lighting59::LightKind::Point ||
          light.kind == lighting59::LightKind::Spot)
        ImGui::TextDisabled(
            "  position (%.2f, %.2f, %.2f) range %.3g m, "
            "intensity at 1 m %.3g (inverse-square estimate)",
            light.position[0], light.position[1],
            light.position[2], light.range,
            lighting59::estimate_point_intensity(light, 1.0));
      if (light.kind == lighting59::LightKind::Spot)
        ImGui::TextDisabled(
            "  cone inner %.1f deg outer %.1f deg, penumbra "
            "fraction %.2f",
            light.inner_cone_deg, light.outer_cone_deg,
            lighting59::spot_penumbra_fraction(light));
      if (light.cast_shadow) ++result.casters_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }

    // Add / remove through candidate validation (caps
    // and duplicate ids refuse by name).
    const auto add_light = [&](lighting59::LightKind kind,
                               const char* prefix) {
      lighting59::LightingPanel candidate = *panel;
      lighting59::Light light;
      light.id = detail::unique_id(
          prefix, &state->next_id, [&](const std::string& id) {
            return panel->find(id) != nullptr;
          });
      light.kind = kind;
      candidate.lights.push_back(light);
      if (apply_lighting_candidate(state, panel, candidate)
              .empty())
        state->selected_id = light.id;
    };
    if (ImGui::SmallButton("Add Directional"))
      add_light(lighting59::LightKind::Directional,
                "directional");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Point"))
      add_light(lighting59::LightKind::Point, "point");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Spot"))
      add_light(lighting59::LightKind::Spot, "spot");
    const lighting59::Light* selected =
        panel->find(state->selected_id);
    if (selected != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Selected")) {
        lighting59::LightingPanel candidate = *panel;
        candidate.lights.erase(
            std::remove_if(candidate.lights.begin(),
                           candidate.lights.end(),
                           [&](const lighting59::Light& l) {
                             return l.id == state->selected_id;
                           }),
            candidate.lights.end());
        if (apply_lighting_candidate(state, panel, candidate)
                .empty())
          state->selected_id.clear();
        selected = panel->find(state->selected_id);
      }
    }

    // Selected-light sliders edit a candidate copy.
    if (selected != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected: %s [%s]", selected->id.c_str(),
                  lighting59::light_kind_name(selected->kind));
      lighting59::LightingPanel candidate = *panel;
      lighting59::Light* edit = nullptr;
      for (lighting59::Light& light : candidate.lights)
        if (light.id == state->selected_id) edit = &light;
      bool edited = false;
      if (edit != nullptr) {
        edited |= detail::slider_double(
            "Intensity", &edit->intensity, 0.0, 1000.0,
            "%.3g");
        ImGui::SameLine();
        edited |= ImGui::Checkbox("Cast shadow",
                                  &edit->cast_shadow);
        float rgb[3] = {static_cast<float>(edit->color.r),
                        static_cast<float>(edit->color.g),
                        static_cast<float>(edit->color.b)};
        ImGui::SetNextItemWidth(220.0f);
        if (ImGui::ColorEdit3("Colour (HDR)", rgb,
                              ImGuiColorEditFlags_HDR |
                                  ImGuiColorEditFlags_Float)) {
          edit->color.r = rgb[0];
          edit->color.g = rgb[1];
          edit->color.b = rgb[2];
          edited = true;
        }
        if (edit->kind == lighting59::LightKind::Point ||
            edit->kind == lighting59::LightKind::Spot)
          edited |= detail::slider_double(
              "Range (m)", &edit->range, 0.1, 500.0, "%.3g");
        if (edit->kind == lighting59::LightKind::Spot) {
          // Inner bounded by outer and vice versa, so
          // the pair can never deadlock on validation.
          edited |= detail::slider_double(
              "Inner cone (deg)", &edit->inner_cone_deg, 0.0,
              edit->outer_cone_deg, "%.1f");
          edited |= detail::slider_double(
              "Outer cone (deg)", &edit->outer_cone_deg,
              std::max(0.1, edit->inner_cone_deg),
              lighting59::kMaxSpotOuterDeg, "%.1f");
        }
      }
      if (edited)
        (void)apply_lighting_candidate(state, panel, candidate);
    }

    // Panel-wide: ambient, exposure, shadow settings.
    ImGui::Separator();
    ImGui::TextUnformatted("Ambient / exposure / shadows");
    {
      lighting59::LightingPanel candidate = *panel;
      bool edited = false;
      edited |= detail::slider_double(
          "Ambient intensity", &candidate.ambient_intensity,
          0.0, 10.0, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_double(
          "Exposure", &candidate.exposure, 0.01,
          lighting59::kMaxExposure, "%.3g");
      edited |= ImGui::Checkbox("Shadows enabled",
                                &candidate.shadow.enabled);
      ImGui::SameLine();
      int resolution =
          static_cast<int>(candidate.shadow.resolution);
      const char* resolutions[] = {"256", "512", "1024",
                                   "2048", "4096", "8192"};
      int resolution_index = 3;
      for (int i = 0; i < 6; ++i)
        if (resolution == (256 << i)) resolution_index = i;
      ImGui::SetNextItemWidth(120.0f);
      if (ImGui::Combo("Shadow resolution",
                       &resolution_index, resolutions, 6)) {
        candidate.shadow.resolution =
            static_cast<std::uint32_t>(256 << resolution_index);
        edited = true;
      }
      int cascades =
          static_cast<int>(candidate.shadow.cascade_count);
      if (detail::slider_int("Cascades", &cascades, 1,
                             static_cast<int>(
                                 lighting59::kMaxCascades))) {
        candidate.shadow.cascade_count =
            static_cast<std::uint32_t>(cascades);
        edited = true;
      }
      ImGui::SameLine();
      edited |= detail::slider_double(
          "Cascade lambda", &candidate.shadow.cascade_lambda,
          0.0, 1.0, "%.2f");
      edited |= detail::slider_double(
          "Shadow max distance (m)",
          &candidate.shadow.max_distance, 1.0, 2000.0, "%.3g");
      ImGui::SameLine();
      int filter = static_cast<int>(candidate.shadow.filter);
      const char* filters[] = {"none", "pcf", "pcss"};
      ImGui::SetNextItemWidth(120.0f);
      if (ImGui::Combo("Shadow filter", &filter, filters, 3)) {
        candidate.shadow.filter =
            static_cast<lighting59::ShadowFilter>(filter);
        edited = true;
      }
      edited |= detail::slider_double(
          "Depth bias", &candidate.shadow.depth_bias, 0.0,
          lighting59::kMaxDepthBias, "%.5f");
      ImGui::SameLine();
      edited |= detail::slider_double(
          "Normal bias (m)", &candidate.shadow.normal_bias,
          0.0, lighting59::kMaxNormalBias, "%.3f");
      edited |= detail::slider_double(
          "Slope bias", &candidate.shadow.slope_bias, 0.0,
          lighting59::kMaxSlopeBias, "%.2f");
      if (edited)
        (void)apply_lighting_candidate(state, panel, candidate);
    }

    // Cascade split preview: segment widths linear in
    // distance over [near, far], splits from the data
    // layer; a refused range is named, not hidden.
    ImGui::SetNextItemWidth(140.0f);
    ImGui::SliderFloat("Cascade near", &state->cascade_near,
                       0.01f, 10.0f, "%.2f m");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(140.0f);
    ImGui::SliderFloat("Cascade far", &state->cascade_far,
                       1.0f, 2000.0f, "%.0f m");
    const lighting59::CascadeSplits splits =
        lighting59::compute_cascade_splits(
            panel->shadow, state->cascade_near,
            state->cascade_far);
    if (!splits.ok()) {
      detail::error_line(splits.error);
    } else {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      const float width = ImGui::GetContentRegionAvail().x;
      const float height = ImGui::GetFrameHeight();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const double near_plane = state->cascade_near;
      const double far_plane = splits.splits.back();
      double previous = near_plane;
      const ImU32 shades[] = {IM_COL32(90, 140, 220, 255),
                              IM_COL32(70, 170, 160, 255),
                              IM_COL32(120, 190, 90, 255),
                              IM_COL32(220, 180, 80, 255)};
      for (std::size_t i = 0; i < splits.splits.size(); ++i) {
        const float x0 = origin.x + width * static_cast<float>(
            (previous - near_plane) / (far_plane - near_plane));
        const float x1 = origin.x + width * static_cast<float>(
            (splits.splits[i] - near_plane) /
            (far_plane - near_plane));
        draw->AddRectFilled(
            ImVec2(x0, origin.y), ImVec2(x1, origin.y + height),
            shades[i % 4]);
        char note[64];
        std::snprintf(note, sizeof(note), "%.3g m",
                      splits.splits[i]);
        draw->AddText(ImVec2(x0 + 4.0f, origin.y + 2.0f),
                      IM_COL32(20, 22, 28, 255), note);
        previous = splits.splits[i];
        ++result.cascade_splits_shown;
      }
      draw->AddRect(origin,
                    ImVec2(origin.x + width, origin.y + height),
                    IM_COL32(90, 95, 110, 255));
      ImGui::Dummy(ImVec2(width, height));
      ImGui::TextDisabled(
          "Cascade splits (uniform/log blend, lambda %.2f); "
          "preview only, no shadow map is rendered",
          panel->shadow.cascade_lambda);
    }
    // 145th cut: lightmap density / bake preview
    // section (authored atlas pages / density rows
    // / simulated preview job) inside this Lighting
    // panel; not registered, registry stays 68.
    const lightbake145::SectionResult145 bake_section =
        lightbake145::render_section145(
            &state->lightbake145,
            &result.lightbake145_probe);
    if (!bake_section.error.empty() &&
        state->last_error.empty())
      state->last_error = bake_section.error;
    if (bake_section.error.empty() &&
        state->last_error.compare(0, 12, "Lightbake145") ==
            0)
      state->last_error.clear();
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        lighting59::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- Physics (physics) -----------------------------
struct PhysicsState {
  std::string selected_collider;  // empty = none
  std::string selected_body;      // empty = none
  int next_id = 1;
  std::string last_error;
  // 147th cut: collision matrix section state
  // (named layers / symmetric matrix / entity
  // assignment rows), drawn below the rigid-body
  // editor.
  collision147::State147 collision147 =
      collision147::make_default_state147();
};

struct PhysicsResult {
  DrawResult draw;  // rows_shown = colliders + bodies
  std::size_t colliders_shown = 0;
  std::size_t bodies_shown = 0;
  std::size_t triggers_shown = 0;
  bool simulated = false;  // no simulation runs here
  std::string validation_error;
  // 147th cut: collision matrix section probe,
  // filled by draw_physics (section of that
  // panel, registry stays 68).
  collision147::Probe147 collision147_probe;
};

inline PhysicsResult draw_physics(
    const char* window_title, PhysicsState* state,
    physics60::PhysicsPanel* panel) {
  PhysicsResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels78NullRefused:physics";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Physics");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu colliders, %zu rigid bodies; simulated=false, "
        "physics_simulation NOT_VERIFIED)",
        panel->colliders.size(), panel->bodies.size());
    result.validation_error = physics60::validate_panel(*panel);
    detail::error_line(result.validation_error);

    ImGui::TextUnformatted("Colliders");
    if (panel->colliders.empty())
      ImGui::TextDisabled(
          "No colliders in this panel (empty document; "
          "none is invented)");
    for (const physics60::Collider& collider :
         panel->colliders) {
      ImGui::PushID(collider.id.c_str());
      char label[320];
      const double volume = physics60::collider_volume(collider);
      std::snprintf(
          label, sizeof(label),
          "%s [%s]%s layer %u mask 0x%08x friction %.2f/%.2f "
          "restitution %.2f",
          collider.id.c_str(),
          physics60::collider_kind_name(collider.kind),
          collider.is_trigger ? " trigger" : "",
          collider.layer, collider.collision_mask,
          collider.static_friction, collider.dynamic_friction,
          collider.restitution);
      if (ImGui::Selectable(
              label, state->selected_collider == collider.id))
        state->selected_collider = collider.id;
      switch (collider.kind) {
        case physics60::ColliderKind::Box:
          ImGui::TextDisabled(
              "  half extents (%.3g, %.3g, %.3g) m, volume "
              "%.3g m3",
              collider.half_extents[0],
              collider.half_extents[1],
              collider.half_extents[2], volume);
          break;
        case physics60::ColliderKind::Sphere:
          ImGui::TextDisabled("  radius %.3g m, volume %.3g m3",
                              collider.radius, volume);
          break;
        case physics60::ColliderKind::Capsule:
          ImGui::TextDisabled(
              "  radius %.3g m height %.3g m, volume %.3g m3",
              collider.radius, collider.height, volume);
          break;
        case physics60::ColliderKind::Mesh:
          ImGui::TextDisabled(
              "  mesh asset %s, volume unknown (needs the "
              "real mesh)",
              collider.mesh_asset_id.c_str());
          break;
      }
      if (collider.is_trigger) ++result.triggers_shown;
      ++result.colliders_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }

    if (ImGui::SmallButton("Add Box Collider")) {
      physics60::Collider collider;
      collider.id = detail::unique_id(
          "collider", &state->next_id,
          [&](const std::string& id) {
            return panel->find_collider(id) != nullptr;
          });
      state->last_error =
          physics60::add_collider(panel, collider);
      if (state->last_error.empty())
        state->selected_collider = collider.id;
    }
    const physics60::Collider* selected_collider =
        panel->find_collider(state->selected_collider);
    if (selected_collider != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Collider")) {
        state->last_error = physics60::remove_collider(
            panel, state->selected_collider);
        if (state->last_error.empty())
          state->selected_collider.clear();
        selected_collider =
            panel->find_collider(state->selected_collider);
      }
    }

    // Selected-collider sliders through update_collider
    // (transactional; refusals named, document intact).
    if (selected_collider != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected collider: %s [%s]",
                  selected_collider->id.c_str(),
                  physics60::collider_kind_name(
                      selected_collider->kind));
      physics60::Collider edit = *selected_collider;
      bool edited = false;
      if (edit.kind == physics60::ColliderKind::Box) {
        const char* axes[3] = {"Half extent X (m)",
                               "Half extent Y (m)",
                               "Half extent Z (m)"};
        for (int i = 0; i < 3; ++i) {
          edited |= detail::slider_double(
              axes[i], &edit.half_extents[i], 0.01, 100.0,
              "%.3g");
          if (i < 2) ImGui::SameLine();
        }
      }
      if (edit.kind == physics60::ColliderKind::Sphere ||
          edit.kind == physics60::ColliderKind::Capsule)
        edited |= detail::slider_double("Radius (m)",
                                        &edit.radius, 0.01,
                                        100.0, "%.3g");
      if (edit.kind == physics60::ColliderKind::Capsule) {
        ImGui::SameLine();
        // Height bounded below by the diameter so the
        // pair cannot deadlock on validation.
        edited |= detail::slider_double(
            "Height (m)", &edit.height, 2.0 * edit.radius,
            200.0, "%.3g");
      }
      edited |= ImGui::Checkbox("Trigger", &edit.is_trigger);
      ImGui::SameLine();
      int layer = static_cast<int>(edit.layer);
      if (detail::slider_int(
              "Layer", &layer, 0,
              static_cast<int>(physics60::kMaxLayers) - 1)) {
        edit.layer = static_cast<std::uint32_t>(layer);
        edited = true;
      }
      edited |= detail::slider_double(
          "Static friction", &edit.static_friction, 0.0,
          physics60::kMaxFriction, "%.2f");
      ImGui::SameLine();
      edited |= detail::slider_double(
          "Dynamic friction", &edit.dynamic_friction, 0.0,
          physics60::kMaxFriction, "%.2f");
      edited |= detail::slider_double(
          "Restitution", &edit.restitution, 0.0,
          physics60::kMaxRestitution, "%.2f");
      if (edited)
        state->last_error =
            physics60::update_collider(panel, edit);
      // Layer interaction of the selection vs the rest,
      // symmetric rule from the data layer.
      const physics60::Collider* current =
          panel->find_collider(state->selected_collider);
      if (current != nullptr && panel->colliders.size() > 1) {
        std::string interacts = "Layers collide with:";
        bool any = false;
        for (const physics60::Collider& other :
             panel->colliders) {
          if (other.id == current->id) continue;
          if (physics60::layers_collide(*current, other)) {
            interacts += " " + other.id;
            any = true;
          }
        }
        if (!any) interacts += " (none)";
        ImGui::TextDisabled("%s", interacts.c_str());
      }
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Rigid bodies");
    if (panel->bodies.empty())
      ImGui::TextDisabled(
          "No rigid bodies in this panel (empty document; "
          "none is invented)");
    for (const physics60::RigidBody& body : panel->bodies) {
      ImGui::PushID(body.id.c_str());
      char label[320];
      std::snprintf(
          label, sizeof(label),
          "%s drives %s mass %.3g kg%s gravity %.2f ccd %s "
          "frozen axes %u",
          body.id.c_str(), body.collider_id.c_str(), body.mass,
          body.kinematic ? " kinematic" : "",
          body.gravity_scale,
          physics60::ccd_mode_name(body.ccd),
          physics60::frozen_axis_count(body));
      if (ImGui::Selectable(label,
                            state->selected_body == body.id))
        state->selected_body = body.id;
      ImGui::TextDisabled(
          "  damping linear %.2f angular %.2f, sleep "
          "%.3g / %.3g",
          body.linear_damping, body.angular_damping,
          body.sleep_threshold, body.angular_sleep_threshold);
      ++result.bodies_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }

    if (selected_collider != nullptr) {
      if (ImGui::SmallButton("Add Body For Selected Collider")) {
        physics60::RigidBody body;
        body.id = detail::unique_id(
            "body", &state->next_id,
            [&](const std::string& id) {
              return panel->find_body(id) != nullptr;
            });
        body.collider_id = state->selected_collider;
        state->last_error = physics60::add_body(panel, body);
        if (state->last_error.empty())
          state->selected_body = body.id;
      }
    }
    const physics60::RigidBody* selected_body =
        panel->find_body(state->selected_body);
    if (selected_body != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Body")) {
        state->last_error =
            physics60::remove_body(panel, state->selected_body);
        if (state->last_error.empty())
          state->selected_body.clear();
        selected_body = panel->find_body(state->selected_body);
      }
    }
    if (selected_body != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected body: %s (drives %s)",
                  selected_body->id.c_str(),
                  selected_body->collider_id.c_str());
      physics60::RigidBody edit = *selected_body;
      bool edited = false;
      // Mass spans six decades; a numeric field plus
      // named validation beats a useless linear slider.
      ImGui::SetNextItemWidth(180.0f);
      if (ImGui::InputDouble("Mass (kg)", &edit.mass, 0.0, 0.0,
                             "%.3g"))
        edited = true;
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Kinematic", &edit.kinematic);
      edited |= detail::slider_double(
          "Gravity scale", &edit.gravity_scale,
          physics60::kMinGravityScale,
          physics60::kMaxGravityScale, "%.2f");
      ImGui::SameLine();
      int ccd = static_cast<int>(edit.ccd);
      const char* ccd_modes[] = {"none", "discrete",
                                 "speculative", "continuous"};
      ImGui::SetNextItemWidth(150.0f);
      if (ImGui::Combo("CCD", &ccd, ccd_modes, 4)) {
        edit.ccd = static_cast<physics60::CcdMode>(ccd);
        edited = true;
      }
      edited |= detail::slider_double(
          "Linear damping", &edit.linear_damping, 0.0,
          physics60::kMaxDamping, "%.2f");
      ImGui::SameLine();
      edited |= detail::slider_double(
          "Angular damping", &edit.angular_damping, 0.0,
          physics60::kMaxDamping, "%.2f");
      edited |= detail::slider_double(
          "Sleep threshold", &edit.sleep_threshold, 0.0,
          physics60::kMaxSleepThreshold, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_double(
          "Angular sleep threshold",
          &edit.angular_sleep_threshold, 0.0,
          physics60::kMaxSleepThreshold, "%.3g");
      ImGui::TextUnformatted("Frozen axes:");
      const char* axis_names[6] = {"Pos X", "Pos Y", "Pos Z",
                                   "Rot X", "Rot Y", "Rot Z"};
      for (int i = 0; i < 6; ++i) {
        bool frozen = physics60::axis_frozen(
            edit, 1u << static_cast<unsigned>(i));
        if (ImGui::Checkbox(axis_names[i], &frozen)) {
          if (frozen)
            edit.constraint_mask |=
                1u << static_cast<unsigned>(i);
          else
            edit.constraint_mask &=
                ~(1u << static_cast<unsigned>(i));
          edited = true;
        }
        if (i < 5) ImGui::SameLine();
      }
      if (edited)
        state->last_error = physics60::update_body(panel, edit);
    }
    // 147th cut: collision matrix section (named
    // layers / symmetric matrix / entity
    // assignment rows) inside this Physics panel;
    // not registered, registry stays 68.
    const collision147::SectionResult147 matrix_section =
        collision147::render_section147(
            &state->collision147,
            &result.collision147_probe);
    if (!matrix_section.error.empty() &&
        state->last_error.empty())
      state->last_error = matrix_section.error;
    if (matrix_section.error.empty() &&
        state->last_error.compare(0, 12, "Collision147") ==
            0)
      state->last_error.clear();
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        physics60::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- Audio (audio) ---------------------------------
struct AudioState {
  std::string selected_bus;     // empty = none
  std::string selected_source;  // empty = none
  float preview_distance = 10.0f;
  int next_id = 1;
  std::string last_error;
  // 149th cut: mixer bus / ducking section state
  // (bus kinds / gain / mute / solo, ducking rules,
  // meter maths), drawn below the audio60 editor.
  mixer149::State149 mixer149 =
      mixer149::make_default_state149();
};

struct AudioResult {
  DrawResult draw;  // rows_shown = buses + sources
  std::size_t buses_shown = 0;
  std::size_t sources_shown = 0;
  std::size_t effects_shown = 0;
  std::size_t kept_voices = 0;
  std::size_t culled_voices = 0;
  std::string validation_error;
  // 149th cut: mixer section probe, filled by
  // draw_audio (section of that panel, registry
  // stays 68).
  mixer149::Probe149 mixer149_probe;
};

inline AudioResult draw_audio(const char* window_title,
                              AudioState* state,
                              audio60::AudioPanel* panel) {
  AudioResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels78NullRefused:audio";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Audio");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu buses, %zu sources, max %u voices; no "
        "playback, audio_device NOT_VERIFIED)",
        panel->buses.size(), panel->sources.size(),
        panel->max_voices);
    result.validation_error = audio60::validate_panel(*panel);
    detail::error_line(result.validation_error);

    // Panel-wide settings through candidate validation.
    {
      audio60::AudioPanel candidate = *panel;
      bool edited = false;
      int voices = static_cast<int>(candidate.max_voices);
      if (detail::slider_int(
              "Max voices", &voices, 1,
              static_cast<int>(audio60::kMaxVoicesCap))) {
        candidate.max_voices =
            static_cast<std::uint32_t>(voices);
        edited = true;
      }
      ImGui::SameLine();
      edited |= ImGui::Checkbox("HRTF enabled",
                                &candidate.hrtf_enabled);
      if (edited) {
        const std::string error =
            audio60::validate_panel(candidate);
        state->last_error = error;
        if (error.empty()) *panel = candidate;
      }
    }

    ImGui::TextUnformatted("Mixer buses");
    if (panel->buses.empty())
      ImGui::TextDisabled(
          "No mixer buses in this panel (empty document; "
          "add the master bus below, none is invented)");
    for (const audio60::MixerBus& bus : panel->buses) {
      ImGui::PushID(bus.id.c_str());
      const int depth = audio60::bus_depth(*panel, bus.id);
      const audio60::EffectiveGain gain =
          audio60::effective_gain(*panel, bus.id);
      char label[320];
      std::snprintf(
          label, sizeof(label),
          "%s%s volume %.1f dB%s%s effects %zu, effective "
          "%.1f dB %s",
          bus.parent_id.empty() ? "master " : "", bus.id.c_str(),
          bus.volume_db, bus.muted ? " muted" : "",
          bus.solo ? " solo" : "", bus.effects.size(),
          gain.gain_db, gain.audible ? "audible" : "inaudible");
      if (depth > 0) ImGui::Indent(depth * 16.0f);
      if (ImGui::Selectable(label,
                            state->selected_bus == bus.id))
        state->selected_bus = bus.id;
      if (depth > 0) ImGui::Unindent(depth * 16.0f);
      if (!bus.parent_id.empty())
        ImGui::TextDisabled("  parent %s, depth %d, linear "
                            "gain %.3g",
                            bus.parent_id.c_str(), depth,
                            audio60::db_to_linear(bus.volume_db));
      for (std::size_t i = 0; i < bus.effects.size(); ++i) {
        const audio60::EffectSlot& slot = bus.effects[i];
        ImGui::TextDisabled("  effect %zu %s%s wet %.2f", i,
                            audio60::effect_kind_name(slot.kind),
                            slot.enabled ? "" : " disabled",
                            slot.wet_mix);
        ++result.effects_shown;
      }
      ++result.buses_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }

    if (ImGui::SmallButton(panel->buses.empty()
                               ? "Add Master Bus"
                               : "Add Bus Under Selected")) {
      audio60::MixerBus bus;
      bus.id = detail::unique_id(
          panel->buses.empty() ? "master" : "bus",
          &state->next_id, [&](const std::string& id) {
            return panel->find_bus(id) != nullptr;
          });
      if (!panel->buses.empty()) {
        // Parent: the selection, else the root.
        bus.parent_id = state->selected_bus;
        if (panel->find_bus(bus.parent_id) == nullptr)
          for (const audio60::MixerBus& entry : panel->buses)
            if (entry.parent_id.empty())
              bus.parent_id = entry.id;
      }
      state->last_error = audio60::add_bus(panel, bus);
      if (state->last_error.empty())
        state->selected_bus = bus.id;
    }
    const audio60::MixerBus* selected_bus =
        panel->find_bus(state->selected_bus);
    if (selected_bus != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Bus")) {
        state->last_error =
            audio60::remove_bus(panel, state->selected_bus);
        if (state->last_error.empty())
          state->selected_bus.clear();
        selected_bus = panel->find_bus(state->selected_bus);
      }
    }
    if (selected_bus != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected bus: %s", selected_bus->id.c_str());
      audio60::MixerBus edit = *selected_bus;
      bool edited = false;
      edited |= detail::slider_double(
          "Volume (dB)", &edit.volume_db, audio60::kMinVolumeDb,
          audio60::kMaxVolumeDb, "%.1f");
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Muted", &edit.muted);
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Solo", &edit.solo);
      for (std::size_t i = 0; i < edit.effects.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        char wet_label[96];
        std::snprintf(wet_label, sizeof(wet_label), "%s wet",
                      audio60::effect_kind_name(
                          edit.effects[i].kind));
        edited |= detail::slider_double(
            wet_label, &edit.effects[i].wet_mix, 0.0, 1.0,
            "%.2f");
        ImGui::SameLine();
        edited |= ImGui::Checkbox("Enabled",
                                  &edit.effects[i].enabled);
        ImGui::PopID();
      }
      if (ImGui::SmallButton("Add Reverb Slot")) {
        edit.effects.push_back(audio60::EffectSlot{});
        edited = true;
      }
      if (edited)
        state->last_error = audio60::update_bus(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Spatial sources");
    if (panel->sources.empty())
      ImGui::TextDisabled(
          "No spatial sources in this panel (empty "
          "document; none is invented)");
    for (const audio60::SpatialSource& source :
         panel->sources) {
      ImGui::PushID(source.id.c_str());
      char label[320];
      std::snprintf(
          label, sizeof(label),
          "%s -> %s [%s] %.3g..%.3g m priority %u volume "
          "%.1f dB%s",
          source.id.c_str(), source.bus_id.c_str(),
          audio60::attenuation_model_name(source.attenuation),
          source.min_distance, source.max_distance,
          source.priority, source.volume_db,
          source.hrtf ? " hrtf" : "");
      if (ImGui::Selectable(
              label, state->selected_source == source.id))
        state->selected_source = source.id;
      ImGui::TextDisabled(
          "  attenuation gain at %.3g m: %.3f (preview, no "
          "device output)",
          static_cast<double>(state->preview_distance),
          audio60::attenuation_gain(
              source,
              static_cast<double>(state->preview_distance)));
      ++result.sources_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    ImGui::SetNextItemWidth(180.0f);
    ImGui::SliderFloat("Preview distance (m)",
                       &state->preview_distance, 0.0f, 200.0f,
                       "%.1f");

    if (!panel->buses.empty() &&
        ImGui::SmallButton("Add Source")) {
      audio60::SpatialSource source;
      source.id = detail::unique_id(
          "source", &state->next_id,
          [&](const std::string& id) {
            return panel->find_source(id) != nullptr;
          });
      source.bus_id = state->selected_bus;
      if (panel->find_bus(source.bus_id) == nullptr)
        source.bus_id = panel->buses.front().id;
      state->last_error = audio60::add_source(panel, source);
      if (state->last_error.empty())
        state->selected_source = source.id;
    }
    const audio60::SpatialSource* selected_source =
        panel->find_source(state->selected_source);
    if (selected_source != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Source")) {
        state->last_error = audio60::remove_source(
            panel, state->selected_source);
        if (state->last_error.empty())
          state->selected_source.clear();
        selected_source =
            panel->find_source(state->selected_source);
      }
    }
    if (selected_source != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected source: %s -> %s",
                  selected_source->id.c_str(),
                  selected_source->bus_id.c_str());
      audio60::SpatialSource edit = *selected_source;
      bool edited = false;
      int model = static_cast<int>(edit.attenuation);
      const char* models[] = {"none", "linear", "inverse",
                              "exponential"};
      ImGui::SetNextItemWidth(150.0f);
      if (ImGui::Combo("Attenuation", &model, models, 4)) {
        edit.attenuation =
            static_cast<audio60::AttenuationModel>(model);
        edited = true;
      }
      ImGui::SameLine();
      edited |= ImGui::Checkbox("HRTF", &edit.hrtf);
      // Min bounded by max and vice versa (no deadlock).
      edited |= detail::slider_double(
          "Min distance (m)", &edit.min_distance, 0.1,
          std::max(0.1, edit.max_distance - 0.1), "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_double(
          "Max distance (m)", &edit.max_distance,
          edit.min_distance + 0.1, 1000.0, "%.3g");
      int priority = static_cast<int>(edit.priority);
      if (detail::slider_int(
              "Priority", &priority, 0,
              static_cast<int>(audio60::kMaxPriority))) {
        edit.priority = static_cast<std::uint32_t>(priority);
        edited = true;
      }
      ImGui::SameLine();
      edited |= detail::slider_double(
          "Source volume (dB)", &edit.volume_db,
          audio60::kMinVolumeDb, audio60::kMaxVolumeDb, "%.1f");
      if (edited)
        state->last_error = audio60::update_source(panel, edit);

      // Attenuation curve of the selection, sampled
      // from the data layer over [0, max_distance].
      const audio60::SpatialSource* current =
          panel->find_source(state->selected_source);
      if (current != nullptr) {
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const float width =
            std::min(ImGui::GetContentRegionAvail().x, 420.0f);
        const float height = 80.0f;
        ImDrawList* draw = ImGui::GetWindowDrawList();
        draw->AddRectFilled(
            origin, ImVec2(origin.x + width, origin.y + height),
            IM_COL32(26, 28, 34, 255));
        constexpr int kSamples = 48;
        ImVec2 previous_point;
        for (int i = 0; i <= kSamples; ++i) {
          const double distance = current->max_distance *
                                  static_cast<double>(i) /
                                  kSamples;
          const double gain =
              audio60::attenuation_gain(*current, distance);
          const ImVec2 point(
              origin.x + width * static_cast<float>(i) /
                             kSamples,
              origin.y + height -
                  static_cast<float>(std::clamp(gain, 0.0, 1.0)) *
                      (height - 8.0f) -
                  4.0f);
          if (i > 0)
            draw->AddLine(previous_point, point,
                          IM_COL32(120, 200, 240, 255), 1.5f);
          previous_point = point;
        }
        // Preview-distance marker on the same axes.
        const float marker_x =
            origin.x + width * std::clamp(
                state->preview_distance /
                    static_cast<float>(current->max_distance),
                0.0f, 1.0f);
        draw->AddLine(ImVec2(marker_x, origin.y),
                      ImVec2(marker_x, origin.y + height),
                      IM_COL32(240, 200, 90, 255));
        draw->AddRect(
            origin, ImVec2(origin.x + width, origin.y + height),
            IM_COL32(90, 95, 110, 255));
        ImGui::Dummy(ImVec2(width, height));
        ImGui::TextDisabled(
            "Attenuation gain vs distance 0..%.3g m (%s); "
            "marker = preview distance",
            current->max_distance,
            audio60::attenuation_model_name(
                current->attenuation));
      }
    }

    // Voice stealing preview over every source.
    if (!panel->sources.empty()) {
      std::vector<std::string> candidates;
      for (const audio60::SpatialSource& source :
           panel->sources)
        candidates.push_back(source.id);
      const audio60::VoiceSelection selection =
          audio60::select_voices(*panel, candidates);
      if (!selection.ok()) {
        detail::error_line(selection.error);
      } else {
        result.kept_voices = selection.kept.size();
        result.culled_voices = selection.culled.size();
        std::string line = "Voice preview (cap " +
                           std::to_string(panel->max_voices) +
                           "): kept";
        for (const std::string& id : selection.kept)
          line += " " + id;
        line += "; culled";
        if (selection.culled.empty()) line += " (none)";
        for (const std::string& id : selection.culled)
          line += " " + id;
        ImGui::TextWrapped("%s", line.c_str());
      }
    }
    // 149th cut: mixer bus / ducking section (bus
    // kinds, gain / mute / solo, ducking rules with
    // attack / hold / release, meter maths) inside
    // this Audio panel; not registered, registry
    // stays 68.
    const mixer149::SectionResult149 mixer_section =
        mixer149::render_section149(
            &state->mixer149, &result.mixer149_probe);
    if (!mixer_section.error.empty() &&
        state->last_error.empty())
      state->last_error = mixer_section.error;
    if (mixer_section.error.empty() &&
        state->last_error.compare(0, 8, "Mixer149") == 0)
      state->last_error.clear();
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        audio60::describe_panel(*panel).c_str());
  }
  ImGui::End();
  return result;
}

// ---- Input Mapping (input) -------------------------
struct InputState {
  std::string selected_action;  // empty = none
  float raw_axis = 0.5f;        // shaping preview input
  char key_buffer[64] = "KeyF"; // new binding key token
  int next_id = 1;
  std::string last_error;
  // 148th cut: input action / axis conflict map
  // section state (contexts / actions / bindings /
  // named conflicts), drawn below the input60
  // editor.
  input148::State148 input148 =
      input148::make_default_state148();
};

struct InputResult {
  DrawResult draw;  // rows_shown = actions + bindings
  std::size_t actions_shown = 0;
  std::size_t bindings_shown = 0;
  std::size_t conflicts_shown = 0;
  std::string validation_error;
  // 148th cut: conflict map section probe, filled
  // by draw_input_mapping (section of that panel,
  // registry stays 68).
  input148::Probe148 input148_probe;
};

inline InputResult draw_input_mapping(
    const char* window_title, InputState* state,
    input60::InputMap* map) {
  InputResult result;
  if (state == nullptr || map == nullptr) {
    result.draw.error = "Panels78NullRefused:input";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Input Mapping");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu actions, %zu bindings; real_input "
        "NOT_VERIFIED, no device is polled)",
        map->actions.size(), map->bindings.size());
    result.validation_error = input60::validate_map(*map);
    detail::error_line(result.validation_error);
    // Conflicts are listed even on an invalid map
    // (validate_map refuses them, so a map built only
    // through the API shows none).
    for (const input60::KeyConflict& conflict :
         input60::find_conflicts(*map)) {
      ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                         "%s",
                         input60::conflict_error(conflict)
                             .c_str());
      ++result.conflicts_shown;
    }

    if (map->actions.empty())
      ImGui::TextDisabled(
          "No actions in this input map (empty document; "
          "none is invented)");
    for (const input60::InputAction& action : map->actions) {
      ImGui::PushID(action.id.c_str());
      const std::vector<input60::KeyBinding> bindings =
          map->bindings_for(action.id);
      char label[320];
      std::snprintf(
          label, sizeof(label),
          "%s [%s] deadzone %.2f sensitivity %.2f%s, %zu "
          "bindings",
          action.id.c_str(),
          input60::action_kind_name(action.kind),
          action.deadzone, action.sensitivity,
          action.invert ? " inverted" : "", bindings.size());
      if (ImGui::Selectable(label,
                            state->selected_action == action.id))
        state->selected_action = action.id;
      if (bindings.empty())
        ImGui::TextDisabled("  (no bindings)");
      for (const input60::KeyBinding& binding : bindings) {
        ImGui::TextDisabled("  %s scale %.3g%s",
                            binding.key.c_str(), binding.scale,
                            binding.allow_shared ? " shared"
                                                 : "");
        ++result.bindings_shown;
        ++result.draw.rows_shown;
      }
      ++result.actions_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }

    if (ImGui::SmallButton("Add Button Action")) {
      input60::InputAction action;
      action.id = detail::unique_id(
          "action", &state->next_id,
          [&](const std::string& id) {
            return map->find_action(id) != nullptr;
          });
      action.kind = input60::ActionKind::Button;
      state->last_error = input60::add_action(map, action);
      if (state->last_error.empty())
        state->selected_action = action.id;
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Axis Action")) {
      input60::InputAction action;
      action.id = detail::unique_id(
          "axis", &state->next_id,
          [&](const std::string& id) {
            return map->find_action(id) != nullptr;
          });
      action.kind = input60::ActionKind::Axis;
      state->last_error = input60::add_action(map, action);
      if (state->last_error.empty())
        state->selected_action = action.id;
    }
    const input60::InputAction* selected =
        map->find_action(state->selected_action);
    if (selected != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Action")) {
        state->last_error =
            input60::remove_action(map, state->selected_action);
        if (state->last_error.empty())
          state->selected_action.clear();
        selected = map->find_action(state->selected_action);
      }
    }

    if (selected != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected action: %s [%s]",
                  selected->id.c_str(),
                  input60::action_kind_name(selected->kind));
      input60::InputAction edit = *selected;
      bool edited = false;
      edited |= detail::slider_double(
          "Deadzone", &edit.deadzone, 0.0,
          input60::kMaxDeadzone, "%.2f");
      ImGui::SameLine();
      edited |= detail::slider_double(
          "Sensitivity", &edit.sensitivity, 0.01,
          input60::kMaxSensitivity, "%.2f");
      edited |= ImGui::Checkbox("Invert", &edit.invert);
      if (edited)
        state->last_error = input60::update_action(map, edit);

      // Binding editor for the selection: add by key
      // token (conflicts refuse by name), remove rows.
      ImGui::SetNextItemWidth(160.0f);
      ImGui::InputText("Key token", state->key_buffer,
                       sizeof(state->key_buffer));
      ImGui::SameLine();
      if (ImGui::SmallButton("Add Binding")) {
        input60::KeyBinding binding;
        binding.action_id = state->selected_action;
        binding.key = state->key_buffer;
        state->last_error = input60::add_binding(map, binding);
      }
      for (const input60::KeyBinding& binding :
           map->bindings_for(state->selected_action)) {
        ImGui::PushID(binding.key.c_str());
        ImGui::TextDisabled("binding %s scale %.3g%s",
                            binding.key.c_str(), binding.scale,
                            binding.allow_shared ? " shared"
                                                 : "");
        ImGui::SameLine();
        if (ImGui::SmallButton("Remove Binding"))
          state->last_error = input60::remove_binding(
              map, state->selected_action, binding.key);
        ImGui::PopID();
      }

      // Axis shaping preview from apply_axis; a button
      // action has no shaped value (NaN in the data
      // layer), disclosed instead of a fake zero.
      const input60::InputAction* current =
          map->find_action(state->selected_action);
      if (current != nullptr &&
          current->kind == input60::ActionKind::Axis) {
        ImGui::SetNextItemWidth(180.0f);
        ImGui::SliderFloat("Raw axis", &state->raw_axis, -1.0f,
                           1.0f, "%.2f");
        ImGui::SameLine();
        ImGui::TextDisabled(
            "shaped %.3f (deadzone %.2f, sensitivity %.2f%s)",
            input60::apply_axis(*current, state->raw_axis),
            current->deadzone, current->sensitivity,
            current->invert ? ", inverted" : "");
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const float width =
            std::min(ImGui::GetContentRegionAvail().x, 420.0f);
        const float height = 90.0f;
        ImDrawList* draw = ImGui::GetWindowDrawList();
        draw->AddRectFilled(
            origin, ImVec2(origin.x + width, origin.y + height),
            IM_COL32(26, 28, 34, 255));
        draw->AddLine(
            ImVec2(origin.x, origin.y + height * 0.5f),
            ImVec2(origin.x + width, origin.y + height * 0.5f),
            IM_COL32(60, 64, 76, 255));
        draw->AddLine(
            ImVec2(origin.x + width * 0.5f, origin.y),
            ImVec2(origin.x + width * 0.5f, origin.y + height),
            IM_COL32(60, 64, 76, 255));
        constexpr int kSamples = 48;
        ImVec2 previous_point;
        for (int i = 0; i <= kSamples; ++i) {
          const double raw =
              -1.0 + 2.0 * static_cast<double>(i) / kSamples;
          const double shaped =
              input60::apply_axis(*current, raw);
          const ImVec2 point(
              origin.x + width * static_cast<float>(i) /
                             kSamples,
              origin.y + height * 0.5f -
                  static_cast<float>(
                      std::clamp(shaped, -1.0, 1.0)) *
                      (height * 0.5f - 4.0f));
          if (i > 0)
            draw->AddLine(previous_point, point,
                          IM_COL32(150, 220, 150, 255), 1.5f);
          previous_point = point;
        }
        const float marker_x =
            origin.x + width * (state->raw_axis + 1.0f) * 0.5f;
        draw->AddLine(ImVec2(marker_x, origin.y),
                      ImVec2(marker_x, origin.y + height),
                      IM_COL32(240, 200, 90, 255));
        draw->AddRect(
            origin, ImVec2(origin.x + width, origin.y + height),
            IM_COL32(90, 95, 110, 255));
        ImGui::Dummy(ImVec2(width, height));
        ImGui::TextDisabled(
            "Shaped output vs raw input -1..1; marker = raw "
            "axis preview");
      } else if (current != nullptr) {
        ImGui::TextDisabled(
            "Button action: no axis shaping preview "
            "(apply_axis is axis-only)");
      }
    }

    // Deterministic save form, counted not dumped.
    const input60::SaveResult saved = input60::save_to_text(*map);
    if (!saved.ok()) {
      detail::error_line(saved.error);
    } else {
      std::size_t lines = 0;
      for (char c : saved.text)
        if (c == '\n') ++lines;
      ImGui::TextDisabled(
          "Save form: %zu lines, %zu bytes (version %u, "
          "round-trips exactly; not written to disk here)",
          lines, saved.text.size(), input60::kCurrentVersion);
    }
    // 148th cut: input action / axis conflict map
    // section (contexts / devices / modifiers /
    // axis direction / named conflicts) inside this
    // Input Mapping panel; not registered, registry
    // stays 68.
    const input148::SectionResult148 conflict_section =
        input148::render_section148(
            &state->input148, &result.input148_probe);
    if (!conflict_section.error.empty() &&
        state->last_error.empty())
      state->last_error = conflict_section.error;
    if (conflict_section.error.empty() &&
        state->last_error.compare(0, 8, "Input148") == 0)
      state->last_error.clear();
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        input60::describe_map(*map).c_str());
  }
  ImGui::End();
  return result;
}

// ---- Weather (weather) -----------------------------
struct WeatherState78 {
  // Draft settings the sliders edit. Each edit tries
  // set_current; a refusal keeps the draft (panel
  // untouched) so multi-field transitions such as
  // clear -> rain (needs precipitation > 0) stay
  // reachable field by field.
  weather64::WeatherSettings draft;
  bool draft_initialized = false;
  bool draft_dirty = false;
  std::string selected_preset;  // empty = none
  float transition_t = 0.5f;
  char preset_id_buffer[64] = "preset_1";
  std::string last_error;
  // 162nd cut: weather preset / day-night curve
  // section state (preset definitions, 24h curve
  // keys, preset transitions data layer), drawn
  // below the weather64 settings / presets /
  // transition preview. No new panel exists in
  // the registry.
  weather162::State162 weather162 =
      weather162::make_default_state162();
};

struct WeatherResult {
  DrawResult draw;  // rows_shown = presets drawn
  std::size_t presets_shown = 0;
  bool applied_to_scene = false;  // data-layer caliber
  bool draft_valid = true;
  std::string validation_error;
  // 162nd cut: weather preset / day-night curve
  // section probe, filled by draw_weather (section
  // of that panel, registry stays 68).
  weather162::Probe162 weather162_probe;
};

// Try to commit the draft through set_current. On
// refusal the named error is kept and the panel is
// untouched; the draft stays dirty for the next edit.
inline std::string apply_weather_draft(
    WeatherState78* state, weather64::WeatherPanel* panel) {
  if (state == nullptr || panel == nullptr)
    return "Panels78NullRefused:weather_apply";
  const std::string error =
      weather64::set_current(panel, state->draft);
  state->last_error = error;
  if (error.empty()) state->draft_dirty = false;
  return error;
}

inline WeatherResult draw_weather(
    const char* window_title, WeatherState78* state,
    weather64::WeatherPanel* panel) {
  WeatherResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels78NullRefused:weather";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    // Sync the draft from the panel unless the user is
    // mid-transition with a refused (dirty) draft.
    if (!state->draft_initialized ||
        (!state->draft_dirty &&
         !(state->draft == panel->current))) {
      state->draft = panel->current;
      state->draft_initialized = true;
      state->draft_dirty = false;
    }
    const weather64::WeatherSettings& current = panel->current;
    ImGui::TextUnformatted("Weather");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(state %s, period %s, %zu presets; "
        "applied_to_scene=false, real scene weather "
        "NOT_VERIFIED)",
        weather64::weather_state_name(current.state),
        weather64::day_period_name(
            weather64::day_period(current.time_of_day_hours)),
        panel->presets.size());
    result.validation_error = weather64::validate_panel(*panel);
    detail::error_line(result.validation_error);
    result.applied_to_scene = panel->applied_to_scene;

    // Compass dial: wind direction arrow (toward) and
    // sun azimuth marker, both from current settings.
    {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      const float size = 110.0f;
      const ImVec2 centre(origin.x + size * 0.5f,
                          origin.y + size * 0.5f);
      const float radius = size * 0.5f - 6.0f;
      ImDrawList* draw = ImGui::GetWindowDrawList();
      draw->AddCircleFilled(centre, radius,
                            IM_COL32(26, 28, 34, 255));
      draw->AddCircle(centre, radius,
                      IM_COL32(90, 95, 110, 255));
      const auto compass = [&](float degrees, float length) {
        const double radians =
            static_cast<double>(degrees) * 3.141592653589793 /
            180.0;
        return ImVec2(
            centre.x + length * static_cast<float>(
                           std::sin(radians)),
            centre.y - length * static_cast<float>(
                           std::cos(radians)));
      };
      draw->AddText(ImVec2(centre.x - 3.0f, origin.y),
                    IM_COL32(160, 165, 178, 255), "N");
      draw->AddLine(centre,
                    compass(current.wind_direction_deg, radius),
                    IM_COL32(120, 200, 240, 255), 2.0f);
      draw->AddCircleFilled(
          compass(current.sun_azimuth_deg, radius * 0.8f), 5.0f,
          IM_COL32(255, 210, 90, 255));
      draw->AddCircleFilled(centre, 3.0f,
                            IM_COL32(220, 225, 235, 255));
      ImGui::Dummy(ImVec2(size, size));
      ImGui::SameLine();
      ImGui::BeginGroup();
      ImGui::TextDisabled(
          "wind %.3g m/s toward %.0f deg (blue arrow)",
          static_cast<double>(current.wind_speed_mps),
          static_cast<double>(current.wind_direction_deg));
      ImGui::TextDisabled(
          "sun elevation %.0f deg azimuth %.0f deg (yellow)",
          static_cast<double>(current.sun_elevation_deg),
          static_cast<double>(current.sun_azimuth_deg));
      ImGui::TextDisabled(
          "time %.2f h (%s), temperature %.3g C, humidity "
          "%.0f%%",
          static_cast<double>(current.time_of_day_hours),
          weather64::day_period_name(
              weather64::day_period(current.time_of_day_hours)),
          static_cast<double>(current.temperature_c),
          static_cast<double>(current.humidity_percent));
      ImGui::ProgressBar(current.cloud_cover, ImVec2(180.0f, 0.0f),
                         "cloud cover");
      ImGui::ProgressBar(current.fog_density, ImVec2(180.0f, 0.0f),
                         "fog density");
      ImGui::EndGroup();
    }

    // Draft sliders: every edit tries set_current.
    ImGui::Separator();
    ImGui::TextUnformatted("Current settings (draft edits)");
    weather64::WeatherSettings& draft = state->draft;
    bool edited = false;
    int weather_state = static_cast<int>(draft.state);
    const char* states[] = {"clear", "cloudy", "rain",
                            "snow",  "fog",    "storm"};
    ImGui::SetNextItemWidth(150.0f);
    if (ImGui::Combo("State", &weather_state, states, 6)) {
      draft.state =
          static_cast<weather64::WeatherState>(weather_state);
      edited = true;
    }
    ImGui::SameLine();
    ImGui::TextDisabled(
        "authored: %s%s",
        weather64::weather_state_name(current.state),
        state->draft_dirty ? " (draft not yet valid)" : "");
    const auto slider = [&edited](const char* label,
                                  float* value, float lo,
                                  float hi, const char* fmt) {
      ImGui::SetNextItemWidth(180.0f);
      if (ImGui::SliderFloat(label, value, lo, hi, fmt))
        edited = true;
    };
    slider("Precipitation (mm/h)", &draft.precipitation_mm_h,
           0.0f, weather64::kMaxPrecipitationMmH, "%.3g");
    ImGui::SameLine();
    slider("Wind speed (m/s)", &draft.wind_speed_mps, 0.0f,
           weather64::kMaxWindSpeedMps, "%.3g");
    slider("Wind direction (deg)", &draft.wind_direction_deg,
           0.0f, 359.9f, "%.0f");
    ImGui::SameLine();
    slider("Fog density", &draft.fog_density, 0.0f, 1.0f,
           "%.2f");
    slider("Temperature (C)", &draft.temperature_c,
           weather64::kMinTemperatureC,
           weather64::kMaxTemperatureC, "%.3g");
    ImGui::SameLine();
    slider("Humidity (%)", &draft.humidity_percent, 0.0f,
           100.0f, "%.0f");
    slider("Cloud cover", &draft.cloud_cover, 0.0f, 1.0f,
           "%.2f");
    ImGui::SameLine();
    slider("Time of day (h)", &draft.time_of_day_hours, 0.0f,
           23.99f, "%.2f");
    slider("Sun elevation (deg)", &draft.sun_elevation_deg,
           -90.0f, 90.0f, "%.0f");
    ImGui::SameLine();
    slider("Sun azimuth (deg)", &draft.sun_azimuth_deg, 0.0f,
           359.9f, "%.0f");
    slider("Transition (s)", &draft.transition_seconds, 0.0f,
           weather64::kMaxTransitionSeconds, "%.3g");
    if (edited) {
      state->draft_dirty = true;
      (void)apply_weather_draft(state, panel);
    }
    result.draft_valid =
        weather64::validate_settings(state->draft).empty();
    if (state->draft_dirty) {
      ImGui::TextColored(
          ImVec4(1.0f, 0.75f, 0.4f, 1.0f),
          "Draft not applied (panel unchanged): %s",
          weather64::validate_settings(state->draft).c_str());
      ImGui::SameLine();
      if (ImGui::SmallButton("Reset Draft")) {
        state->draft = panel->current;
        state->draft_dirty = false;
        state->last_error.clear();
      }
    }

    // Presets.
    ImGui::Separator();
    ImGui::TextUnformatted("Presets");
    if (panel->presets.empty())
      ImGui::TextDisabled(
          "No weather presets saved (empty list; none is "
          "invented)");
    for (const weather64::WeatherPreset& preset :
         panel->presets) {
      ImGui::PushID(preset.id.c_str());
      char label[320];
      std::snprintf(
          label, sizeof(label),
          "%s [%s] precipitation %.3g mm/h wind %.3g m/s "
          "temperature %.3g C time %.2f h",
          preset.id.c_str(),
          weather64::weather_state_name(preset.settings.state),
          static_cast<double>(
              preset.settings.precipitation_mm_h),
          static_cast<double>(preset.settings.wind_speed_mps),
          static_cast<double>(preset.settings.temperature_c),
          static_cast<double>(
              preset.settings.time_of_day_hours));
      if (ImGui::Selectable(
              label, state->selected_preset == preset.id))
        state->selected_preset = preset.id;
      ++result.presets_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    ImGui::SetNextItemWidth(160.0f);
    ImGui::InputText("Preset id", state->preset_id_buffer,
                     sizeof(state->preset_id_buffer));
    ImGui::SameLine();
    if (ImGui::SmallButton("Save Current As Preset")) {
      weather64::WeatherPreset preset;
      preset.id = state->preset_id_buffer;
      preset.settings = panel->current;
      state->last_error = weather64::save_preset(panel, preset);
      if (state->last_error.empty())
        state->selected_preset = preset.id;
    }
    const weather64::WeatherPreset* selected_preset =
        panel->find_preset(state->selected_preset);
    if (selected_preset != nullptr) {
      if (ImGui::SmallButton("Apply Preset")) {
        state->last_error = weather64::apply_preset(
            panel, state->selected_preset);
        if (state->last_error.empty()) {
          state->draft = panel->current;
          state->draft_dirty = false;
        }
      }
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Preset")) {
        state->last_error = weather64::remove_preset(
            panel, state->selected_preset);
        if (state->last_error.empty())
          state->selected_preset.clear();
        selected_preset =
            panel->find_preset(state->selected_preset);
      }
    }

    // Transition preview current -> selected preset.
    if (selected_preset != nullptr) {
      ImGui::SetNextItemWidth(180.0f);
      ImGui::SliderFloat("Transition t", &state->transition_t,
                         0.0f, 1.0f, "%.2f");
      const weather64::TransitionPreview preview =
          weather64::preview_transition(
              panel->current, selected_preset->settings,
              state->transition_t);
      if (!preview.ok()) {
        detail::error_line(preview.error);
      } else {
        const weather64::WeatherSettings& s = preview.sampled;
        ImGui::TextDisabled(
            "preview t=%.2f: state %s precipitation %.3g "
            "mm/h wind %.3g m/s toward %.0f deg fog %.2f "
            "temperature %.3g C time %.2f h; "
            "applied_to_scene=%s (preview only)",
            static_cast<double>(preview.t),
            weather64::weather_state_name(s.state),
            static_cast<double>(s.precipitation_mm_h),
            static_cast<double>(s.wind_speed_mps),
            static_cast<double>(s.wind_direction_deg),
            static_cast<double>(s.fog_density),
            static_cast<double>(s.temperature_c),
            static_cast<double>(s.time_of_day_hours),
            preview.applied_to_scene ? "true" : "false");
      }
    } else {
      ImGui::TextDisabled(
          "Select a preset for the transition preview");
    }

    // 162nd cut: weather preset / day-night curve
    // section (preset definitions, 24h curve keys,
    // preset transitions, named diagnostics) inside
    // this Weather panel below the weather64
    // settings / presets / transition preview; not
    // registered, registry stays 68.
    const weather162::SectionResult162 weather_section =
        weather162::render_section162(
            &state->weather162, &result.weather162_probe);
    if (!weather_section.error.empty() &&
        state->last_error.empty())
      state->last_error = weather_section.error;
    if (weather_section.error.empty() &&
        state->last_error.compare(0, 10, "Weather162") == 0)
      state->last_error.clear();

    if (ImGui::SmallButton("Apply To Scene"))
      state->last_error = weather64::apply_to_scene(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        weather64::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

}  // namespace wf::editor::panels78
