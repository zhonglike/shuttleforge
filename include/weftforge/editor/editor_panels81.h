#pragma once

// Shuttleforge editor step 30 (eighty-first cut B
// group, 2026-12-26): sixth batch of real ImGui
// rendering for registry panels that were data-layer
// stubs after the eightieth cut, plus the script VM
// data layer drawn inside its already-implemented
// window. The five data layers, by registry id
// (panel name in parentheses), each drawn from its
// existing data layer, never from invented rows:
//
//   script_vm (Script VM)        -- scriptvm67
//     ScriptVmPanel: settings budget bars, script
//     rows (path, language and source format --
//     .aicl/.aijs are the one AICL format -- entry
//     point, enabled, instruction/memory budgets,
//     timeout, allowlisted builtins). Edited through
//     set_settings and add/update/remove; executed=
//     false, execute and request_online are refused
//     by name, a3_online_authorized=false always.
//     NOTE on counting: script_vm already had a real
//     window since window75 (the "AICL" window, one
//     of the implemented five), so it was NOT one of
//     the 35 remaining stubs. This batch draws the
//     scriptvm67 document as a section of that AICL
//     window (draw_script_vm_section) and does not
//     count it again.
//   terrain (Terrain Erosion)    -- terrain68
//     TerrainPanel: terrain/erosion settings sliders
//     (size, heightmap resolution, elevation range,
//     sea level, droplet budget), river rows (source
//     to mouth, meander, cross-section, flow
//     velocity vs cap), biome-band rows (kind,
//     elevation/moisture/temperature bands, blend),
//     elevation canvas with biome bands, sea line
//     and river drops, classify-by-elevation
//     preview. Edited through set_settings /
//     set_erosion and add/update/remove for rivers
//     and biomes; applied=false and apply is refused
//     by name, real terrain NOT_VERIFIED.
//   water (Water Bodies)         -- water68
//     WaterPanel: settings sliders (sea level,
//     gravity, waves/refraction/foam switches), body
//     rows (kind, surface/bottom, area, flow, wave
//     amplitude/length/speed/period/steepness vs
//     expected, transparency/opacity, refractive
//     index, absorption transmittance, foam),
//     side-profile canvas with authored wave preview
//     for the selected body. Edited through
//     set_settings and add/update/remove;
//     simulated=false and simulate is refused by
//     name, real water NOT_VERIFIED.
//   postfx (Post Processing)     -- postfx68
//     PostFxPanel: settings sliders (render size,
//     bloom threshold/intensity/radius/scatter/tint,
//     tonemap mode, exposure EV with multiplier,
//     gamma, white point, vignette), preset rows
//     with active-preset selection, EV / bloom-
//     threshold bars and vignette preview frame.
//     Edited through set_settings, add/update/remove
//     preset and set_active_preset; applied=false
//     and apply is refused by name, real postfx
//     NOT_VERIFIED.
//   text_font (Font Text)        -- text69 TextPanel:
//     font/layout sliders (family, fallback, size,
//     weight, italic/variable, line height, spacing,
//     align/wrap/overflow, line cap), required and
//     coverage glyph-range rows, coverage-gap rows
//     (CJK gap named, never hidden), codepoint-axis
//     coverage canvas. Edited through set_font /
//     set_layout and add/remove ranges; applied=
//     false and render_text is refused by name, real
//     font/text rendering NOT_VERIFIED.
//
// Window titles stay the window75 titles
// ("Title###panel_id", "AICL" for script_vm) so the
// docking seed tab assignment still lands; the panel
// name above is the in-window heading. With the four
// newly rendered stubs, implemented panels are 30
// (window75 + panels76..80) + 4 = 34 of 65 and the
// remaining data-layer stubs are 31; stub_panels81
// below is the stub set EditorApp still submits as
// labelled stubs. (A 30 -> 35 count would double-
// count script_vm; see the note above.) Documents
// start empty (script/terrain/water/postfx settings
// at their data layers' own defaults, text at
// text69::default_panel with its named CJK gap,
// disclosed in the window) and draw their named
// empty states; nothing is fabricated to fill a
// panel (Add buttons author new rows with data-layer
// defaults on user action only). Caliber:
// kRealWindowVerified stays false -- the VM has no
// DISPLAY, real-window GUI rendering is
// NOT_VERIFIED, and real clicks are not verified
// either. What is verified headless
// (tests/test_editor81.cpp) is that each draw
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
#include "weftforge/editor/editor_panels80.h"
#include "weftforge/editor/editor_postfx68.h"
#include "weftforge/editor/editor_scriptvm67.h"
#include "weftforge/editor/editor_terrain68.h"
#include "weftforge/editor/editor_text69.h"
#include "weftforge/editor/editor_water166.h"
#include "weftforge/editor/editor_water68.h"

namespace wf::editor::panels81 {

namespace reg = registry73;
namespace win = window75;

inline constexpr bool kRealWindowVerified = false;
// A3 (AICL online channel) is not authorized and no
// AiPolicy is widened by rendering these panels;
// mirrors panels80's caliber flags.
inline constexpr bool kA3OnlineAuthorized =
    panels80::kA3OnlineAuthorized;
inline constexpr bool kAiPolicyWidened =
    panels80::kAiPolicyWidened;

// DrawResult / FrameStats are shared with panels76 so
// EditorApp handles every batch identically.
using DrawResult = panels76::DrawResult;
using FrameStats = panels76::FrameStats;
inline FrameStats collect_frame_stats() {
  return panels76::collect_frame_stats();
}

// ---- Rendered-panel registry -----------------------
// Only the four panels that were stubs after the
// eightieth cut are listed here; script_vm is drawn
// by this header too but was already implemented
// (window75 "AICL") and is not counted again.
struct RenderedPanel {
  const char* panel_id;
  const char* panel_name;
  const char* data_header;
};

inline constexpr RenderedPanel kRenderedPanels[] = {
    {"terrain", "Terrain Erosion",
     "editor_terrain68.h"},
    {"water", "Water Bodies", "editor_water68.h"},
    {"postfx", "Post Processing",
     "editor_postfx68.h"},
    {"text_font", "Font Text", "editor_text69.h"}};

inline constexpr std::size_t kRenderedCount =
    sizeof(kRenderedPanels) / sizeof(kRenderedPanels[0]);

// The already-implemented panel whose data layer this
// batch also draws (inside its AICL window).
inline constexpr RenderedPanel kScriptVmPanel = {
    "script_vm", "Script VM", "editor_scriptvm67.h"};

// Implemented total after this batch: panels80 total
// plus the four newly rendered stubs.
inline constexpr std::size_t kImplementedTotal =
    panels80::kImplementedTotal + kRenderedCount;

inline const RenderedPanel* find_rendered(
    const std::string& panel_id) {
  for (const RenderedPanel& panel : kRenderedPanels)
    if (panel_id == panel.panel_id) return &panel;
  return nullptr;
}

inline bool is_rendered81(const std::string& panel_id) {
  return find_rendered(panel_id) != nullptr;
}

// True when this header draws the panel's data layer
// (the four new windows plus the script_vm section).
inline bool is_drawn81(const std::string& panel_id) {
  return is_rendered81(panel_id) ||
         panel_id == kScriptVmPanel.panel_id;
}

// True when the panel has a real window from any
// batch so far (window75, panels76..80 or this one).
inline bool is_rendered_any(const std::string& panel_id) {
  return panels80::is_rendered_any(panel_id) ||
         is_rendered81(panel_id);
}

// "" when every rendered id exists in the registry,
// none of the four collides with an earlier batch's
// window (which would double-submit a panel), and
// script_vm really is the earlier AICL window this
// batch's counting relies on.
inline std::string validate_rendered(
    const reg::PanelRegistry& registry) {
  const std::string registry_error =
      reg::validate_registry(registry);
  if (!registry_error.empty()) return registry_error;
  const std::string prior_error =
      panels80::validate_rendered(registry);
  if (!prior_error.empty()) return prior_error;
  for (const RenderedPanel& panel : kRenderedPanels) {
    if (reg::find_panel(registry, panel.panel_id) == nullptr)
      return std::string("Panels81UnknownPanelRefused:id=") +
             panel.panel_id;
    if (panels80::is_rendered_any(panel.panel_id))
      return std::string("Panels81AlreadyImplemented:id=") +
             panel.panel_id;
  }
  if (reg::find_panel(registry, kScriptVmPanel.panel_id) ==
      nullptr)
    return std::string("Panels81UnknownPanelRefused:id=") +
           kScriptVmPanel.panel_id;
  if (!panels80::is_rendered_any(kScriptVmPanel.panel_id))
    return std::string(
               "Panels81ScriptVmNotAlreadyImplemented:id=") +
           kScriptVmPanel.panel_id;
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
// data-layer stubs (panels80 stub set minus the four
// rendered here), in registry sorted order.
inline std::vector<reg::PanelEntry> stub_panels81(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       panels80::stub_panels80(registry, visibility))
    if (!is_rendered81(entry.panel_id)) out.push_back(entry);
  return out;
}

// Visible panels drawn by this header as new windows,
// registry sorted order (script_vm's section rides
// the AICL window and is not listed here).
inline std::vector<reg::PanelEntry> rendered_visible(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       reg::sorted_panels(registry))
    if (win::is_visible(visibility, entry.panel_id) &&
        is_rendered81(entry.panel_id))
      out.push_back(entry);
  return out;
}

inline std::string describe_panels81(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  return "EditorPanels81 panels=" +
         std::to_string(registry.panels.size()) +
         " implemented=" + std::to_string(kImplementedTotal) +
         " rendered81=" + std::to_string(kRenderedCount) +
         " script_vm_section=true"
         " stubs_remaining=" +
         std::to_string(stub_remaining_count(registry)) +
         " stubs_shown=" +
         std::to_string(
             stub_panels81(registry, visibility).size()) +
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

}  // namespace detail

// ---- Script VM (script_vm, inside the AICL window) -
struct ScriptVmState {
  std::string selected_script;  // empty = none
  int next_id = 1;
  std::string last_error;
};

struct ScriptVmResult {
  DrawResult draw;  // rows = scripts
  std::size_t scripts_shown = 0;
  std::size_t enabled_shown = 0;
  std::size_t builtins_shown = 0;
  std::size_t aicl_format_shown = 0;
  bool executed = false;  // nothing executes here
  bool a3_online_authorized = false;
  std::string validation_error;
};

// The scriptvm67 document as a section of the
// already-implemented AICL window (no Begin/End of
// its own, so EditorApp can embed it). Rows are the
// authored scripts only; an empty document draws its
// named empty state.
inline ScriptVmResult draw_script_vm_section(
    ScriptVmState* state, scriptvm67::ScriptVmPanel* panel) {
  ScriptVmResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels81NullRefused:script_vm";
    return result;
  }
  result.draw.visible = true;
  result.draw.open = true;
  ImGui::TextUnformatted("Script VM");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(%zu scripts; executed=false, "
      "a3_online_authorized=false, real script "
      "execution NOT_VERIFIED)",
      panel->scripts.size());
  ImGui::TextDisabled(
      ".aicl and .aijs are the one AICL format under "
      "two extensions, never two dialects");
  result.validation_error = scriptvm67::validate_panel(*panel);
  result.executed = panel->executed;
  result.a3_online_authorized = panel->a3_online_authorized;
  detail::error_line(result.validation_error);

  // Panel budget totals (data-layer defaults until
  // edited), floored at the enabled scripts' sums so
  // the sliders cannot undercut authored budgets.
  {
    scriptvm67::ScriptSettings edit = panel->settings;
    bool edited = false;
    const scriptvm67::ScriptVmReport report =
        scriptvm67::report_scriptvm(*panel);
    ImGui::TextDisabled(
        "Settings (data-layer defaults until edited):");
    float total_instructions_m =
        static_cast<float>(edit.max_total_instructions) /
        1000000.0f;
    const float instructions_floor =
        std::max(0.001f,
                 static_cast<float>(
                     report.enabled_instruction_budget) /
                     1000000.0f);
    if (detail::slider_float(
            "Max total instructions (M)",
            &total_instructions_m, instructions_floor,
            static_cast<float>(
                scriptvm67::kMaxTotalInstructionsCap) /
                1000000.0f,
            "%.3g")) {
      edit.max_total_instructions =
          static_cast<std::uint64_t>(
              total_instructions_m * 1000000.0f);
      edited = true;
    }
    ImGui::SameLine();
    float total_memory_mib =
        static_cast<float>(edit.max_total_memory_bytes) /
        1048576.0f;
    const float memory_floor =
        std::max(0.0625f,
                 static_cast<float>(
                     report.enabled_memory_budget_bytes) /
                     1048576.0f);
    if (detail::slider_float(
            "Max total memory (MiB)", &total_memory_mib,
            memory_floor,
            static_cast<float>(
                scriptvm67::kMaxTotalMemoryBytesCap) /
                1048576.0f,
            "%.3g")) {
      edit.max_total_memory_bytes =
          static_cast<std::uint64_t>(total_memory_mib *
                                     1048576.0f);
      edited = true;
    }
    char bar_label[160];
    std::snprintf(
        bar_label, sizeof(bar_label),
        "enabled instructions %llu / %llu",
        static_cast<unsigned long long>(
            report.enabled_instruction_budget),
        static_cast<unsigned long long>(
            panel->settings.max_total_instructions));
    ImGui::ProgressBar(
        panel->settings.max_total_instructions == 0
            ? 0.0f
            : detail::clamp01(
                  static_cast<float>(
                      report.enabled_instruction_budget) /
                  static_cast<float>(
                      panel->settings
                          .max_total_instructions)),
        ImVec2(320.0f, 0.0f), bar_label);
    std::snprintf(
        bar_label, sizeof(bar_label),
        "enabled memory %llu / %llu bytes",
        static_cast<unsigned long long>(
            report.enabled_memory_budget_bytes),
        static_cast<unsigned long long>(
            panel->settings.max_total_memory_bytes));
    ImGui::ProgressBar(
        panel->settings.max_total_memory_bytes == 0
            ? 0.0f
            : detail::clamp01(
                  static_cast<float>(
                      report.enabled_memory_budget_bytes) /
                  static_cast<float>(
                      panel->settings.max_total_memory_bytes)),
        ImVec2(320.0f, 0.0f), bar_label);
    if (edited)
      state->last_error =
          scriptvm67::set_settings(panel, edit);
  }

  ImGui::Separator();
  ImGui::TextUnformatted("Scripts");
  if (panel->scripts.empty())
    ImGui::TextDisabled(
        "No scripts in this panel (empty document; add "
        "one below, none is invented)");
  for (const scriptvm67::ScriptEntry& script :
       panel->scripts) {
    ImGui::PushID(script.id.c_str());
    char label[640];
    std::snprintf(
        label, sizeof(label),
        "%s [%s, format %s] %s entry %s %s "
        "instructions %llu memory %llu bytes "
        "timeout %d ms builtins %zu",
        script.id.c_str(),
        scriptvm67::language_name(script.language),
        scriptvm67::format_name(script.language),
        script.path.c_str(), script.entry_point.c_str(),
        script.enabled ? "enabled" : "disabled",
        static_cast<unsigned long long>(
            script.instruction_budget),
        static_cast<unsigned long long>(
            script.memory_budget_bytes),
        script.timeout_ms, script.builtins.size());
    if (ImGui::Selectable(
            label, state->selected_script == script.id))
      state->selected_script = script.id;
    if (!script.builtins.empty()) {
      std::string builtins = "  builtins:";
      for (const std::string& builtin : script.builtins)
        builtins += " " + builtin;
      ImGui::TextDisabled("%s", builtins.c_str());
    }
    if (script.enabled) ++result.enabled_shown;
    result.builtins_shown += script.builtins.size();
    if (std::string(scriptvm67::format_name(
            script.language)) == "aicl")
      ++result.aicl_format_shown;
    ++result.scripts_shown;
    ++result.draw.rows_shown;
    ImGui::PopID();
  }
  const auto add_script =
      [&](scriptvm67::Language language, const char* prefix) {
        scriptvm67::ScriptEntry script;
        script.id = detail::unique_id(
            prefix, &state->next_id,
            [&](const std::string& id) {
              return panel->find_script(id) != nullptr;
            });
        script.language = language;
        script.path = "scripts/" + script.id +
                      scriptvm67::language_extension(language);
        script.builtins = {"log"};
        state->last_error =
            scriptvm67::add_script(panel, script);
        if (state->last_error.empty())
          state->selected_script = script.id;
      };
  if (ImGui::SmallButton("Add AICL Script"))
    add_script(scriptvm67::Language::Aicl, "script");
  ImGui::SameLine();
  if (ImGui::SmallButton("Add AIJS Script"))
    add_script(scriptvm67::Language::Aijs, "script");
  ImGui::SameLine();
  if (ImGui::SmallButton("Add WFScript Script"))
    add_script(scriptvm67::Language::WfScript, "script");
  const scriptvm67::ScriptEntry* selected =
      panel->find_script(state->selected_script);
  if (selected != nullptr) {
    ImGui::SameLine();
    if (ImGui::SmallButton("Remove Script")) {
      state->last_error = scriptvm67::remove_script(
          panel, state->selected_script);
      if (state->last_error.empty())
        state->selected_script.clear();
      selected = panel->find_script(state->selected_script);
    }
  }
  if (selected != nullptr) {
    ImGui::Separator();
    ImGui::Text("Selected script: %s [%s, format %s] %s",
                selected->id.c_str(),
                scriptvm67::language_name(selected->language),
                scriptvm67::format_name(selected->language),
                selected->path.c_str());
    scriptvm67::ScriptEntry edit = *selected;
    bool edited = false;
    edited |= ImGui::Checkbox("Script enabled", &edit.enabled);
    ImGui::SameLine();
    edited |= detail::slider_int("Timeout (ms)",
                                 &edit.timeout_ms, 1,
                                 scriptvm67::kMaxTimeoutMsCap);
    float instructions_m =
        static_cast<float>(edit.instruction_budget) /
        1000000.0f;
    if (detail::slider_float(
            "Instruction budget (M)", &instructions_m,
            0.001f,
            static_cast<float>(
                scriptvm67::kMaxInstructionBudgetCap) /
                1000000.0f,
            "%.3g")) {
      edit.instruction_budget =
          static_cast<std::uint64_t>(instructions_m *
                                     1000000.0f);
      edited = true;
    }
    ImGui::SameLine();
    float memory_mib =
        static_cast<float>(edit.memory_budget_bytes) /
        1048576.0f;
    if (detail::slider_float(
            "Memory budget (MiB)", &memory_mib, 0.0625f,
            static_cast<float>(
                scriptvm67::kMaxMemoryBudgetBytesCap) /
                1048576.0f,
            "%.3g")) {
      edit.memory_budget_bytes =
          static_cast<std::uint64_t>(memory_mib *
                                     1048576.0f);
      edited = true;
    }
    // Allowlisted builtin toggles (a safe subset;
    // dangerous/unknown names have no control here
    // and are refused by name in the data layer).
    static const char* const kToggleBuiltins[] = {
        "log",      "print",        "clamp",
        "random_seeded", "entity_position", "input_axis"};
    ImGui::TextDisabled("Builtins (allowlisted):");
    for (const char* builtin : kToggleBuiltins) {
      bool present =
          std::find(edit.builtins.begin(), edit.builtins.end(),
                    builtin) != edit.builtins.end();
      ImGui::SameLine();
      if (ImGui::Checkbox(builtin, &present)) {
        if (present) {
          edit.builtins.emplace_back(builtin);
        } else {
          edit.builtins.erase(
              std::remove(edit.builtins.begin(),
                          edit.builtins.end(), builtin),
              edit.builtins.end());
        }
        edited = true;
      }
    }
    ImGui::TextDisabled(
        "requests_online=false (asking to go online "
        "is refused by name; A3 not authorized)");
    if (edited)
      state->last_error =
          scriptvm67::update_script(panel, edit);
  }

  const scriptvm67::ScriptVmReport report =
      scriptvm67::report_scriptvm(*panel);
  if (report.ok())
    ImGui::TextDisabled(
        "Report: %zu scripts, %zu enabled, %zu AICL "
        "format, %zu wfscript, max timeout %d ms; "
        "executed=false a3_online_authorized=false "
        "(report only)",
        report.script_count, report.enabled_count,
        report.aicl_format_count,
        report.wfscript_format_count, report.max_timeout_ms);
  if (ImGui::SmallButton("Execute"))
    state->last_error =
        state->selected_script.empty()
            ? scriptvm67::execute(*panel)
            : scriptvm67::execute(*panel,
                                  state->selected_script);
  ImGui::SameLine();
  if (ImGui::SmallButton("Request Online"))
    state->last_error =
        state->selected_script.empty()
            ? std::string(
                  "ScriptOnlineRefused:no_script_selected"
                  ":a3_online_authorized=false"
                  ":executed=false")
            : scriptvm67::request_online(
                  *panel, state->selected_script);
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(both refused by name in the data layer)");
  detail::error_line(state->last_error);
  ImGui::TextDisabled("%s",
                      scriptvm67::describe_panel(*panel)
                          .c_str());
  return result;
}

// Standalone window form (headless tests); EditorApp
// embeds the section in the AICL window instead, so
// the panel is never double-submitted.
inline ScriptVmResult draw_script_vm(
    const char* window_title, ScriptVmState* state,
    scriptvm67::ScriptVmPanel* panel) {
  ScriptVmResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels81NullRefused:script_vm";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  if (visible) result = draw_script_vm_section(state, panel);
  result.draw.open = open;
  result.draw.visible = visible;
  ImGui::End();
  return result;
}

// ---- Terrain Erosion (terrain) ---------------------
struct TerrainState {
  std::string selected_river;  // empty = none
  std::string selected_biome;  // empty = none
  float classify_elevation_m = 50.0f;
  int next_id = 1;
  std::string last_error;
};

struct TerrainResult {
  DrawResult draw;  // rows = rivers + biome bands
  std::size_t rivers_shown = 0;
  std::size_t biomes_shown = 0;
  std::size_t canvas_bands_shown = 0;
  bool applied = false;  // nothing is applied here
  std::string validation_error;
};

inline TerrainResult draw_terrain_erosion(
    const char* window_title, TerrainState* state,
    terrain68::TerrainPanel* panel) {
  TerrainResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels81NullRefused:terrain";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Terrain Erosion");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu rivers, %zu biome bands; applied=false, "
        "real terrain NOT_VERIFIED)",
        panel->rivers.size(), panel->biomes.size());
    result.validation_error =
        terrain68::validate_panel(*panel);
    result.applied = panel->applied;
    detail::error_line(result.validation_error);

    // Terrain settings (data-layer defaults until
    // edited); elevation sliders bounded against each
    // other and the sea level so the triple cannot
    // deadlock on validation.
    {
      terrain68::TerrainSettings edit = panel->settings;
      bool edited = false;
      ImGui::TextDisabled(
          "Terrain settings (data-layer defaults until "
          "edited):");
      const float cells = static_cast<float>(
          std::max(1, edit.heightmap_resolution - 1));
      edited |= detail::slider_float(
          "Terrain size (m)", &edit.terrain_size_m,
          cells * terrain68::kMinCellSizeM,
          std::min(terrain68::kMaxTerrainSizeM,
                   cells * terrain68::kMaxCellSizeM),
          "%.3g");
      ImGui::SameLine();
      static const int kResolutions[] = {33,   65,   129,
                                         257,  513,  1025,
                                         2049, 4097, 8193};
      static const char* const kResolutionNames[] = {
          "33", "65", "129", "257", "513",
          "1025", "2049", "4097", "8193"};
      int resolution_index = 5;
      for (int i = 0; i < 9; ++i)
        if (kResolutions[i] == edit.heightmap_resolution)
          resolution_index = i;
      if (detail::combo_index("Heightmap resolution",
                              &resolution_index,
                              kResolutionNames, 9)) {
        edit.heightmap_resolution =
            kResolutions[resolution_index];
        edited = true;
      }
      edited |= detail::slider_float(
          "Min elevation (m)", &edit.min_elevation_m,
          terrain68::kMinElevationM,
          std::min(edit.sea_level_m,
                   edit.max_elevation_m - 1.0f),
          "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Max elevation (m)", &edit.max_elevation_m,
          std::max(edit.sea_level_m,
                   edit.min_elevation_m + 1.0f),
          terrain68::kMaxElevationM, "%.3g");
      edited |= detail::slider_float(
          "Sea level (m)", &edit.sea_level_m,
          edit.min_elevation_m, edit.max_elevation_m,
          "%.3g");
      ImGui::SameLine();
      ImGui::TextDisabled("cell %.3g m",
                          static_cast<double>(
                              terrain68::cell_size_m(edit)));
      if (edited)
        state->last_error =
            terrain68::set_settings(panel, edit);
    }
    // Erosion settings; deposition/erosion rates
    // bounded against each other (sum <= 1), droplet
    // sliders bounded by the operations cap.
    {
      terrain68::ErosionSettings edit = panel->erosion;
      bool edited = false;
      ImGui::TextDisabled("Erosion settings:");
      edited |= ImGui::Checkbox("Erosion enabled",
                                &edit.enabled);
      ImGui::SameLine();
      const int iterations_cap = static_cast<int>(
          std::min<std::uint64_t>(
              terrain68::kMaxErosionIterations,
              terrain68::kMaxDropletOperations /
                  static_cast<std::uint64_t>(std::max(
                      1, edit.droplet_lifetime_steps))));
      edited |= detail::slider_int("Iterations",
                                   &edit.iterations, 1,
                                   iterations_cap);
      const int lifetime_cap = static_cast<int>(
          std::min<std::uint64_t>(
              terrain68::kMaxDropletLifetime,
              terrain68::kMaxDropletOperations /
                  static_cast<std::uint64_t>(
                      std::max(1, edit.iterations))));
      edited |= detail::slider_int(
          "Droplet lifetime (steps)",
          &edit.droplet_lifetime_steps, 1, lifetime_cap);
      ImGui::SameLine();
      edited |= detail::slider_float("Rain amount",
                                     &edit.rain_amount,
                                     0.01f, 100.0f, "%.3g");
      const float evaporation_cap =
          edit.droplet_lifetime_steps > 0
              ? std::min(0.99f, 0.99f / static_cast<float>(
                                            edit.droplet_lifetime_steps))
              : 0.99f;
      edited |= detail::slider_float(
          "Evaporation rate", &edit.evaporation_rate, 0.0f,
          evaporation_cap, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Sediment capacity", &edit.sediment_capacity,
          0.01f, 1000.0f, "%.3g");
      edited |= detail::slider_float(
          "Deposition rate", &edit.deposition_rate, 0.0f,
          1.0f - edit.erosion_rate, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Erosion rate", &edit.erosion_rate, 0.0f,
          1.0f - edit.deposition_rate, "%.3g");
      edited |= detail::slider_float("Inertia", &edit.inertia,
                                     0.0f, 1.0f, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float("Min slope",
                                     &edit.min_slope, 0.0f,
                                     10.0f, "%.3g");
      edited |= detail::slider_float(
          "Gravity (m/s2)", &edit.gravity_mps2, 0.01f,
          100.0f, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_int(
          "Brush radius (cells)", &edit.brush_radius_cells,
          0,
          std::min(terrain68::kMaxBrushRadiusCells,
                   (panel->settings.heightmap_resolution - 1) /
                       2));
      int seed = static_cast<int>(
          std::min<std::uint64_t>(edit.seed, 999999));
      if (detail::slider_int("Seed", &seed, 1, 999999)) {
        edit.seed = static_cast<std::uint64_t>(seed);
        edited = true;
      }
      ImGui::SameLine();
      ImGui::TextDisabled(
          "droplet operations %llu / %llu",
          static_cast<unsigned long long>(
              terrain68::droplet_operations(edit)),
          static_cast<unsigned long long>(
              terrain68::kMaxDropletOperations));
      if (edited)
        state->last_error =
            terrain68::set_erosion(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Rivers");
    if (panel->rivers.empty())
      ImGui::TextDisabled(
          "No rivers in this panel (empty document; add "
          "one below, none is invented)");
    for (const terrain68::RiverPath& river : panel->rivers) {
      ImGui::PushID(river.id.c_str());
      char label[640];
      std::snprintf(
          label, sizeof(label),
          "%s source %.3g m mouth %.3g m length %.3g m "
          "(straight %.3g, meander %.3g) width %.3g m "
          "depth %.3g m flow %.3g m3/s velocity %.3g/"
          "%.3g m/s points %d",
          river.id.c_str(),
          static_cast<double>(river.source_elevation_m),
          static_cast<double>(river.mouth_elevation_m),
          static_cast<double>(river.length_m),
          static_cast<double>(river.straight_distance_m),
          static_cast<double>(river.meander_factor),
          static_cast<double>(river.width_m),
          static_cast<double>(river.depth_m),
          static_cast<double>(river.flow_rate_m3s),
          static_cast<double>(
              terrain68::flow_velocity_mps(river)),
          static_cast<double>(
              terrain68::kMaxRiverVelocityMps),
          river.point_count);
      if (ImGui::Selectable(label,
                            state->selected_river == river.id))
        state->selected_river = river.id;
      ++result.rivers_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Add River")) {
      terrain68::RiverPath river;
      river.id = detail::unique_id(
          "river", &state->next_id,
          [&](const std::string& id) {
            return panel->find_river(id) != nullptr;
          });
      state->last_error =
          terrain68::add_river(panel, river);
      if (state->last_error.empty())
        state->selected_river = river.id;
    }
    const terrain68::RiverPath* selected_river =
        panel->find_river(state->selected_river);
    if (selected_river != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove River")) {
        state->last_error = terrain68::remove_river(
            panel, state->selected_river);
        if (state->last_error.empty())
          state->selected_river.clear();
        selected_river =
            panel->find_river(state->selected_river);
      }
    }
    if (selected_river != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected river: %s",
                  selected_river->id.c_str());
      terrain68::RiverPath edit = *selected_river;
      bool edited = false;
      edited |= detail::slider_float(
          "Source elevation (m)", &edit.source_elevation_m,
          edit.mouth_elevation_m,
          panel->settings.max_elevation_m, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Mouth elevation (m)", &edit.mouth_elevation_m,
          panel->settings.min_elevation_m,
          edit.source_elevation_m, "%.3g");
      edited |= detail::slider_float(
          "Width (m)", &edit.width_m, edit.depth_m, 1000.0f,
          "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Depth (m)", &edit.depth_m, 0.01f, edit.width_m,
          "%.3g");
      // Flow bounded by the velocity cap over the
      // authored cross-section.
      edited |= detail::slider_float(
          "Flow rate (m3/s)", &edit.flow_rate_m3s, 0.0f,
          terrain68::kMaxRiverVelocityMps * edit.width_m *
              edit.depth_m,
          "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_int("Point count",
                                   &edit.point_count, 2,
                                   100000);
      ImGui::TextDisabled(
          "length %.3g m, straight %.3g m, meander "
          "%.3g (authored; edit via data layer)",
          static_cast<double>(edit.length_m),
          static_cast<double>(edit.straight_distance_m),
          static_cast<double>(edit.meander_factor));
      if (edited)
        state->last_error =
            terrain68::update_river(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Biome bands");
    if (panel->biomes.empty())
      ImGui::TextDisabled(
          "No biome bands in this panel (empty document; "
          "add one below, none is invented)");
    for (const terrain68::BiomeBand& band : panel->biomes) {
      ImGui::PushID(band.id.c_str());
      char label[640];
      std::snprintf(
          label, sizeof(label),
          "%s [%s] elevation %.3g..%.3g m moisture "
          "%.3g..%.3g temperature %.3g..%.3g C blend "
          "%.3g m",
          band.id.c_str(),
          terrain68::biome_kind_name(band.kind),
          static_cast<double>(band.min_elevation_m),
          static_cast<double>(band.max_elevation_m),
          static_cast<double>(band.min_moisture),
          static_cast<double>(band.max_moisture),
          static_cast<double>(band.min_temperature_c),
          static_cast<double>(band.max_temperature_c),
          static_cast<double>(band.blend_width_m));
      if (ImGui::Selectable(label,
                            state->selected_biome == band.id))
        state->selected_biome = band.id;
      ++result.biomes_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    // New bands stack above the highest authored band
    // so the sorted/non-overlapping rule holds as
    // authored; the data layer refuses by name when
    // the terrain elevation range has no room.
    const auto add_biome = [&](terrain68::BiomeKind kind,
                               const char* prefix) {
      terrain68::BiomeBand band;
      band.id = detail::unique_id(
          prefix, &state->next_id,
          [&](const std::string& id) {
            return panel->find_biome(id) != nullptr;
          });
      band.kind = kind;
      float floor_m = panel->settings.min_elevation_m;
      for (const terrain68::BiomeBand& entry : panel->biomes)
        floor_m = std::max(floor_m, entry.max_elevation_m);
      band.min_elevation_m = floor_m;
      band.max_elevation_m = floor_m + 100.0f;
      if (kind == terrain68::BiomeKind::Snow) {
        band.min_temperature_c = -20.0f;
        band.max_temperature_c = 0.0f;
      }
      if (kind == terrain68::BiomeKind::Desert) {
        band.min_moisture = 0.0f;
        band.max_moisture = 0.2f;
        band.min_temperature_c = 20.0f;
        band.max_temperature_c = 45.0f;
      }
      if (kind == terrain68::BiomeKind::Wetland) {
        band.min_moisture = 0.6f;
        band.max_moisture = 1.0f;
      }
      state->last_error =
          terrain68::add_biome(panel, band);
      if (state->last_error.empty())
        state->selected_biome = band.id;
    };
    if (ImGui::SmallButton("Add Grassland Band"))
      add_biome(terrain68::BiomeKind::Grassland,
                "grassland");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Forest Band"))
      add_biome(terrain68::BiomeKind::Forest, "forest");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Desert Band"))
      add_biome(terrain68::BiomeKind::Desert, "desert");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Snow Band"))
      add_biome(terrain68::BiomeKind::Snow, "snow");
    const terrain68::BiomeBand* selected_biome =
        panel->find_biome(state->selected_biome);
    if (selected_biome != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Biome Band")) {
        state->last_error = terrain68::remove_biome(
            panel, state->selected_biome);
        if (state->last_error.empty())
          state->selected_biome.clear();
        selected_biome =
            panel->find_biome(state->selected_biome);
      }
    }
    if (selected_biome != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected biome band: %s [%s]",
                  selected_biome->id.c_str(),
                  terrain68::biome_kind_name(
                      selected_biome->kind));
      terrain68::BiomeBand edit = *selected_biome;
      bool edited = false;
      edited |= detail::slider_float(
          "Band min elevation (m)", &edit.min_elevation_m,
          panel->settings.min_elevation_m,
          edit.max_elevation_m - 1.0f, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Band max elevation (m)", &edit.max_elevation_m,
          edit.min_elevation_m + 1.0f,
          panel->settings.max_elevation_m, "%.3g");
      edited |= detail::slider_float(
          "Min moisture", &edit.min_moisture, 0.0f,
          edit.max_moisture, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Max moisture", &edit.max_moisture,
          edit.min_moisture, 1.0f, "%.3g");
      edited |= detail::slider_float(
          "Min temperature (C)", &edit.min_temperature_c,
          -60.0f, edit.max_temperature_c, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Max temperature (C)", &edit.max_temperature_c,
          edit.min_temperature_c, 60.0f, "%.3g");
      edited |= detail::slider_float(
          "Blend width (m)", &edit.blend_width_m, 0.0f,
          edit.max_elevation_m - edit.min_elevation_m,
          "%.3g");
      if (edited)
        state->last_error =
            terrain68::update_biome(panel, edit);
    }

    // Elevation canvas: authored biome bands across
    // the terrain elevation span, sea line, river
    // source-to-mouth drops. Preview only.
    ImGui::Separator();
    ImGui::TextUnformatted(
        "Elevation canvas (authored bands/rivers, "
        "preview only)");
    {
      const float width = 640.0f;
      const float height = 140.0f;
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      draw->AddRectFilled(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(26, 28, 34, 255));
      const float lo = panel->settings.min_elevation_m;
      const float hi = panel->settings.max_elevation_m;
      const float span = std::max(1.0f, hi - lo);
      const auto y_of = [&](float elevation_m) {
        return origin.y + height -
               (elevation_m - lo) / span * height;
      };
      static const ImU32 kBandColors[] = {
          IM_COL32(40, 80, 140, 255),  IM_COL32(210, 190, 130, 255),
          IM_COL32(90, 160, 80, 255),  IM_COL32(40, 110, 60, 255),
          IM_COL32(220, 180, 90, 255), IM_COL32(90, 150, 140, 255),
          IM_COL32(130, 120, 115, 255), IM_COL32(235, 240, 245, 255)};
      for (const terrain68::BiomeBand& band : panel->biomes) {
        const float y_top = y_of(band.max_elevation_m);
        const float y_bottom = y_of(band.min_elevation_m);
        draw->AddRectFilled(
            ImVec2(origin.x + 60.0f, y_top),
            ImVec2(origin.x + width - 10.0f, y_bottom),
            kBandColors[static_cast<int>(band.kind) & 7]);
        draw->AddText(ImVec2(origin.x + 64.0f, y_top + 2.0f),
                      IM_COL32(20, 22, 26, 255),
                      band.id.c_str());
        ++result.canvas_bands_shown;
      }
      const float sea_y = y_of(panel->settings.sea_level_m);
      draw->AddLine(ImVec2(origin.x + 60.0f, sea_y),
                    ImVec2(origin.x + width - 10.0f, sea_y),
                    IM_COL32(90, 190, 255, 255), 2.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, sea_y - 7.0f),
                    IM_COL32(90, 190, 255, 255), "sea");
      float river_x = origin.x + 90.0f;
      for (const terrain68::RiverPath& river :
           panel->rivers) {
        draw->AddLine(
            ImVec2(river_x, y_of(river.source_elevation_m)),
            ImVec2(river_x + 60.0f,
                   y_of(river.mouth_elevation_m)),
            IM_COL32(120, 220, 255, 255), 2.0f);
        river_x += 80.0f;
        if (river_x > origin.x + width - 90.0f)
          river_x = origin.x + 90.0f;
      }
      ImGui::Dummy(ImVec2(width, height));
    }
    detail::slider_float(
        "Classify elevation (m)",
        &state->classify_elevation_m,
        panel->settings.min_elevation_m,
        panel->settings.max_elevation_m, "%.3g");
    const terrain68::BiomeBand* classified =
        terrain68::classify_biome(
            *panel, state->classify_elevation_m);
    ImGui::SameLine();
    if (classified != nullptr)
      ImGui::TextDisabled("-> %s [%s]", classified->id.c_str(),
                          terrain68::biome_kind_name(
                              classified->kind));
    else
      ImGui::TextDisabled(
          "-> (no authored band covers this elevation)");

    const terrain68::TerrainReport report =
        terrain68::report_terrain(*panel);
    if (report.ok())
      ImGui::TextDisabled(
          "Report: %zu rivers (total %.3g m, max "
          "velocity %.3g m/s), %zu biomes (coverage "
          "%.3g m), cell %.3g m, span %.3g m, droplet "
          "operations %llu; applied=false (report only)",
          report.river_count,
          static_cast<double>(report.total_river_length_m),
          static_cast<double>(report.max_flow_velocity_mps),
          report.biome_count,
          static_cast<double>(
              report.biome_elevation_coverage_m),
          static_cast<double>(report.cell_size_m),
          static_cast<double>(report.elevation_span_m),
          static_cast<unsigned long long>(
              report.droplet_operations));
    if (ImGui::SmallButton("Apply"))
      state->last_error = terrain68::apply(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        terrain68::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- Water Bodies (water) --------------------------
struct WaterState {
  std::string selected_body;  // empty = none
  int next_id = 1;
  std::string last_error;
  // 166th cut: water-body definition section state
  // (body category definitions, reach / tributary
  // table, flow-balance data layer), drawn below
  // the water68 rows / canvas / report. No new
  // panel exists in the registry.
  water166::State166 water166 =
      water166::make_default_state166();
};

struct WaterResult {
  DrawResult draw;  // rows = bodies
  std::size_t bodies_shown = 0;
  std::size_t ocean_shown = 0;
  std::size_t canvas_bodies_shown = 0;
  bool simulated = false;  // nothing simulates here
  std::string validation_error;
  // 166th cut: water-body definition section
  // probe, filled by draw_water_bodies (section of
  // that panel, registry stays 68).
  water166::Probe166 water166_probe;
};

inline WaterResult draw_water_bodies(
    const char* window_title, WaterState* state,
    water68::WaterPanel* panel) {
  WaterResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels81NullRefused:water";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Water Bodies");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu bodies; simulated=false, real water "
        "NOT_VERIFIED)",
        panel->bodies.size());
    result.validation_error = water68::validate_panel(*panel);
    result.simulated = panel->simulated;
    detail::error_line(result.validation_error);

    // Settings (data-layer defaults until edited).
    // Switches that would contradict authored bodies
    // are refused by name, document intact.
    {
      water68::WaterSettings edit = panel->settings;
      bool edited = false;
      ImGui::TextDisabled(
          "Settings (data-layer defaults until edited):");
      edited |= detail::slider_float(
          "Sea level (m)", &edit.sea_level_m,
          water68::kMinSurfaceHeightM,
          water68::kMaxSurfaceHeightM, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Gravity (m/s2)", &edit.gravity_mps2, 0.01f,
          100.0f, "%.3g");
      edited |= ImGui::Checkbox("Waves enabled",
                                &edit.waves_enabled);
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Refraction enabled",
                                &edit.refraction_enabled);
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Foam enabled",
                                &edit.foam_enabled);
      if (edited)
        state->last_error = water68::set_settings(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Bodies");
    if (panel->bodies.empty())
      ImGui::TextDisabled(
          "No water bodies in this panel (empty "
          "document; add one below, none is invented)");
    for (const water68::WaterBody& body : panel->bodies) {
      ImGui::PushID(body.id.c_str());
      char label[768];
      std::snprintf(
          label, sizeof(label),
          "%s [%s] surface %.3g m bottom %.3g m depth "
          "%.3g m area %.3g m2 flow %.3g m/s at %.3g "
          "deg wave amp %.3g m length %.3g m speed "
          "%.3g m/s period %.3g s steepness %.3g "
          "(expected %.3g)",
          body.id.c_str(), water68::water_kind_name(body.kind),
          static_cast<double>(body.surface_height_m),
          static_cast<double>(
              water68::bottom_elevation_m(body)),
          static_cast<double>(body.depth_m),
          static_cast<double>(body.area_m2),
          static_cast<double>(body.flow_speed_mps),
          static_cast<double>(body.flow_direction_deg),
          static_cast<double>(body.wave_amplitude_m),
          static_cast<double>(body.wave_length_m),
          static_cast<double>(body.wave_speed_mps),
          static_cast<double>(water68::wave_period_s(body)),
          static_cast<double>(body.wave_steepness),
          static_cast<double>(
              water68::expected_steepness(body)));
      if (ImGui::Selectable(label,
                            state->selected_body == body.id))
        state->selected_body = body.id;
      ImGui::TextDisabled(
          "  transparency %.3g opacity %.3g refractive "
          "index %.3g refraction %.3g fresnel %.3g "
          "absorption %.3g/m transmittance %.3g foam "
          "threshold %.3g dispersion %.3g m/s",
          static_cast<double>(body.transparency),
          static_cast<double>(body.opacity),
          static_cast<double>(body.refractive_index),
          static_cast<double>(body.refraction_strength),
          static_cast<double>(body.fresnel_power),
          static_cast<double>(body.absorption_per_m),
          static_cast<double>(water68::transmittance(body)),
          static_cast<double>(body.foam_threshold),
          static_cast<double>(water68::dispersion_speed_mps(
              panel->settings, body)));
      if (body.kind == water68::WaterKind::Ocean)
        ++result.ocean_shown;
      ++result.bodies_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    const auto add_body = [&](water68::WaterKind kind,
                              const char* prefix) {
      water68::WaterBody body;
      body.id = detail::unique_id(
          prefix, &state->next_id,
          [&](const std::string& id) {
            return panel->find_body(id) != nullptr;
          });
      body.kind = kind;
      if (kind == water68::WaterKind::Ocean) {
        body.surface_height_m = panel->settings.sea_level_m;
        body.depth_m = 100.0f;
        body.area_m2 = 1000000.0f;
        // Deep water: authored transparency must stay
        // under the Beer-Lambert limit at this depth.
        body.absorption_per_m = 0.002f;
      }
      if (kind == water68::WaterKind::River) {
        body.flow_speed_mps = 2.0f;
        body.depth_m = 5.0f;
      }
      if (kind == water68::WaterKind::Pond) {
        body.flow_speed_mps = 0.05f;
        body.depth_m = 3.0f;
      }
      if (kind == water68::WaterKind::Pool) {
        body.flow_speed_mps = 0.0f;
        body.wave_amplitude_m = 0.02f;
        body.wave_steepness =
            water68::expected_steepness(body);
        body.depth_m = 2.0f;
      }
      state->last_error = water68::add_body(panel, body);
      if (state->last_error.empty())
        state->selected_body = body.id;
    };
    if (ImGui::SmallButton("Add Lake"))
      add_body(water68::WaterKind::Lake, "lake");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Ocean"))
      add_body(water68::WaterKind::Ocean, "ocean");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add River"))
      add_body(water68::WaterKind::River, "river");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Pond"))
      add_body(water68::WaterKind::Pond, "pond");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Pool"))
      add_body(water68::WaterKind::Pool, "pool");
    const water68::WaterBody* selected =
        panel->find_body(state->selected_body);
    if (selected != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Body")) {
        state->last_error = water68::remove_body(
            panel, state->selected_body);
        if (state->last_error.empty())
          state->selected_body.clear();
        selected = panel->find_body(state->selected_body);
      }
    }
    if (selected != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected body: %s [%s]",
                  selected->id.c_str(),
                  water68::water_kind_name(selected->kind));
      water68::WaterBody edit = *selected;
      bool edited = false;
      edited |= detail::slider_float(
          "Surface height (m)", &edit.surface_height_m,
          water68::kMinSurfaceHeightM,
          water68::kMaxSurfaceHeightM, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Depth (m)", &edit.depth_m, 0.01f,
          water68::kMaxDepthM, "%.3g");
      edited |= detail::slider_float(
          "Area (m2)", &edit.area_m2, 0.01f, 1.0e9f, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Flow speed (m/s)", &edit.flow_speed_mps, 0.0f,
          water68::kMaxFlowSpeedMps, "%.3g");
      edited |= detail::slider_float(
          "Flow direction (deg)", &edit.flow_direction_deg,
          0.0f, 359.0f, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Wave amplitude (m)", &edit.wave_amplitude_m,
          0.0f, water68::kMaxWaveAmplitudeM, "%.3g");
      edited |= detail::slider_float(
          "Wave length (m)", &edit.wave_length_m, 0.01f,
          water68::kMaxWaveLengthM, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Wave speed (m/s)", &edit.wave_speed_mps, 0.0f,
          water68::kMaxWaveSpeedMps, "%.3g");
      // Transparency/opacity are complementary in the
      // data layer; keep them summing to one here.
      if (detail::slider_float("Transparency",
                               &edit.transparency, 0.0f,
                               1.0f, "%.3g")) {
        edit.opacity = 1.0f - edit.transparency;
        edited = true;
      }
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Refractive index", &edit.refractive_index, 1.0f,
          3.0f, "%.3g");
      edited |= detail::slider_float(
          "Refraction strength", &edit.refraction_strength,
          0.0f, 1.0f, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Fresnel power", &edit.fresnel_power, 0.01f,
          20.0f, "%.3g");
      edited |= detail::slider_float(
          "Absorption (/m)", &edit.absorption_per_m, 0.0f,
          10.0f, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Foam threshold", &edit.foam_threshold, 0.0f,
          1.0f, "%.3g");
      ImGui::TextDisabled(
          "steepness %.3g (expected %.3g from authored "
          "amplitude/length; edit via data layer)",
          static_cast<double>(edit.wave_steepness),
          static_cast<double>(
              water68::expected_steepness(edit)));
      if (edited)
        state->last_error = water68::update_body(panel, edit);
    }

    // Side-profile canvas: authored surface/bottom
    // per body, sea line, and the selected body's
    // authored wave as a sine preview. Preview only;
    // nothing is simulated.
    ImGui::Separator();
    ImGui::TextUnformatted(
        "Side profile (authored bodies, preview only)");
    {
      const float width = 640.0f;
      const float height = 150.0f;
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      draw->AddRectFilled(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(26, 28, 34, 255));
      float lo = panel->settings.sea_level_m;
      float hi = panel->settings.sea_level_m;
      for (const water68::WaterBody& body : panel->bodies) {
        lo = std::min(lo, water68::bottom_elevation_m(body));
        hi = std::max(hi, body.surface_height_m +
                              body.wave_amplitude_m);
      }
      if (hi - lo < 1.0f) hi = lo + 1.0f;
      const auto y_of = [&](float elevation_m) {
        return origin.y + height -
               (elevation_m - lo) / (hi - lo) * height;
      };
      const float sea_y = y_of(panel->settings.sea_level_m);
      draw->AddLine(ImVec2(origin.x + 50.0f, sea_y),
                    ImVec2(origin.x + width - 10.0f, sea_y),
                    IM_COL32(90, 190, 255, 255), 1.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, sea_y - 7.0f),
                    IM_COL32(90, 190, 255, 255), "sea");
      const float slot =
          panel->bodies.empty()
              ? width - 70.0f
              : (width - 70.0f) /
                    static_cast<float>(panel->bodies.size());
      for (std::size_t i = 0; i < panel->bodies.size();
           ++i) {
        const water68::WaterBody& body = panel->bodies[i];
        const float x0 = origin.x + 50.0f +
                         slot * static_cast<float>(i) + 4.0f;
        const float x1 = x0 + slot - 8.0f;
        const float y_surface = y_of(body.surface_height_m);
        const float y_bottom =
            y_of(water68::bottom_elevation_m(body));
        const bool is_selected =
            state->selected_body == body.id;
        draw->AddRectFilled(
            ImVec2(x0, y_surface), ImVec2(x1, y_bottom),
            is_selected ? IM_COL32(40, 110, 170, 255)
                        : IM_COL32(35, 80, 130, 255));
        draw->AddRect(
            ImVec2(x0, y_surface), ImVec2(x1, y_bottom),
            is_selected ? IM_COL32(255, 210, 90, 255)
                        : IM_COL32(120, 190, 240, 255),
            0.0f, 0, is_selected ? 2.0f : 1.0f);
        draw->AddText(ImVec2(x0 + 3.0f, y_surface + 3.0f),
                      IM_COL32(225, 240, 250, 255),
                      body.id.c_str());
        if (is_selected && body.wave_amplitude_m > 0.0f &&
            body.wave_length_m > 0.0f) {
          // Authored wave preview: amplitude/length as
          // authored, scaled to the profile.
          ImVec2 previous(x0, y_surface);
          for (int step = 1; step <= 64; ++step) {
            const float t =
                static_cast<float>(step) / 64.0f;
            const float phase =
                t * (x1 - x0) / body.wave_length_m * 10.0f;
            const float y =
                y_of(body.surface_height_m +
                     body.wave_amplitude_m *
                         std::sin(phase * 2.0f *
                                  water68::kPi / 10.0f));
            const ImVec2 point(x0 + t * (x1 - x0), y);
            draw->AddLine(previous, point,
                          IM_COL32(160, 230, 255, 255), 1.5f);
            previous = point;
          }
        }
        ++result.canvas_bodies_shown;
      }
      ImGui::Dummy(ImVec2(width, height));
    }

    const water68::WaterReport report =
        water68::report_water(*panel);
    if (report.ok())
      ImGui::TextDisabled(
          "Report: %zu bodies (%zu ocean), total area "
          "%.3g m2, max wave amplitude %.3g m, max flow "
          "%.3g m/s, mean transparency %.3g; "
          "simulated=false (report only)",
          report.body_count, report.ocean_count,
          static_cast<double>(report.total_area_m2),
          static_cast<double>(report.max_wave_amplitude_m),
          static_cast<double>(report.max_flow_speed_mps),
          static_cast<double>(report.mean_transparency));
    if (ImGui::SmallButton("Simulate"))
      state->last_error = water68::simulate(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(refused by name in the data layer)");
    // 166th cut: water-body definition section
    // (body category definitions, reach / tributary
    // table, named diagnostics) inside this Water
    // Bodies panel; not registered, registry stays
    // 68.
    const water166::SectionResult166 water_section =
        water166::render_section166(&state->water166,
                                    &result.water166_probe);
    if (!water_section.error.empty() &&
        state->last_error.empty())
      state->last_error = water_section.error;
    if (water_section.error.empty() &&
        state->last_error.compare(0, 8, "Water166") == 0)
      state->last_error.clear();
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        water68::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- Post Processing (postfx) ----------------------
struct PostFxState {
  std::string selected_preset;  // empty = none
  int next_id = 1;
  std::string last_error;
};

struct PostFxResult {
  DrawResult draw;  // rows = presets
  std::size_t presets_shown = 0;
  bool has_active_preset = false;
  float exposure_multiplier_shown = 1.0f;
  bool applied = false;  // nothing is applied here
  std::string validation_error;
};

namespace detail {
// Shared settings editor for the panel settings and
// a selected preset's settings. Returns true when a
// control changed the candidate; the caller commits
// through the transactional data-layer API, so a
// refused edit (double gamma, bloom radius over half
// frame, ...) leaves the document intact and is
// named in last_error.
inline bool edit_postfx_settings(
    postfx68::PostFxSettings* edit) {
  bool edited = false;
  edited |= slider_int("Render width (px)",
                       &edit->render_width_px,
                       postfx68::kMinRenderPx,
                       postfx68::kMaxRenderPx);
  ImGui::SameLine();
  edited |= slider_int("Render height (px)",
                       &edit->render_height_px,
                       postfx68::kMinRenderPx,
                       postfx68::kMaxRenderPx);
  edited |= ImGui::Checkbox("Bloom enabled",
                            &edit->bloom_enabled);
  ImGui::SameLine();
  edited |= slider_float("Bloom threshold",
                         &edit->bloom_threshold, 0.0f,
                         postfx68::kMaxBloomThreshold,
                         "%.3g");
  edited |= slider_float("Bloom intensity",
                         &edit->bloom_intensity, 0.0f,
                         postfx68::kMaxBloomIntensity,
                         "%.3g");
  ImGui::SameLine();
  edited |= slider_float("Bloom radius (px)",
                         &edit->bloom_radius_px, 0.0f,
                         postfx68::kMaxBloomRadiusPx,
                         "%.3g");
  edited |= slider_float("Bloom scatter",
                         &edit->bloom_scatter, 0.0f, 1.0f,
                         "%.3g");
  ImGui::SameLine();
  float tint[3] = {edit->bloom_tint_r, edit->bloom_tint_g,
                   edit->bloom_tint_b};
  ImGui::SetNextItemWidth(180.0f);
  if (ImGui::ColorEdit3("Bloom tint", tint)) {
    edit->bloom_tint_r = tint[0];
    edit->bloom_tint_g = tint[1];
    edit->bloom_tint_b = tint[2];
    edited = true;
  }
  static const char* const kTonemapNames[] = {
      "none", "reinhard", "aces",
      "agx",  "neutral",  "hable"};
  int tonemap_index = static_cast<int>(edit->tonemap_mode);
  if (combo_index("Tonemap mode", &tonemap_index,
                  kTonemapNames, 6)) {
    edit->tonemap_mode =
        static_cast<postfx68::TonemapMode>(tonemap_index);
    edited = true;
  }
  ImGui::SameLine();
  edited |= slider_float("Exposure (EV)", &edit->exposure_ev,
                         postfx68::kMinExposureEv,
                         postfx68::kMaxExposureEv, "%.3g");
  edited |= slider_float("Gamma", &edit->gamma,
                         postfx68::kMinGamma,
                         postfx68::kMaxGamma, "%.3g");
  ImGui::SameLine();
  edited |= slider_float("White point", &edit->white_point,
                         0.01f, postfx68::kMaxWhitePoint,
                         "%.3g");
  edited |= ImGui::Checkbox("Vignette enabled",
                            &edit->vignette_enabled);
  ImGui::SameLine();
  edited |= slider_float("Vignette intensity",
                         &edit->vignette_intensity, 0.0f,
                         1.0f, "%.3g");
  edited |= slider_float("Vignette smoothness",
                         &edit->vignette_smoothness, 0.0f,
                         1.0f, "%.3g");
  ImGui::SameLine();
  edited |= slider_float("Vignette roundness",
                         &edit->vignette_roundness, 0.0f,
                         1.0f, "%.3g");
  edited |= slider_float(
      "Vignette center X", &edit->vignette_center_x,
      0.5f - postfx68::kMaxVignetteCentreOffset,
      0.5f + postfx68::kMaxVignetteCentreOffset, "%.3g");
  ImGui::SameLine();
  edited |= slider_float(
      "Vignette center Y", &edit->vignette_center_y,
      0.5f - postfx68::kMaxVignetteCentreOffset,
      0.5f + postfx68::kMaxVignetteCentreOffset, "%.3g");
  ImGui::TextDisabled(
      "exposure multiplier %.3g, bloom scene threshold "
      "%.3g, tonemap %s%s",
      static_cast<double>(
          postfx68::exposure_multiplier(*edit)),
      static_cast<double>(
          postfx68::bloom_scene_threshold(*edit)),
      postfx68::tonemap_mode_name(edit->tonemap_mode),
      postfx68::tonemap_includes_display_transform(
          edit->tonemap_mode)
          ? " (includes display transform; gamma must "
            "stay 1)"
          : "");
  return edited;
}
}  // namespace detail

inline PostFxResult draw_post_processing(
    const char* window_title, PostFxState* state,
    postfx68::PostFxPanel* panel) {
  PostFxResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels81NullRefused:postfx";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Post Processing");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu presets, active %s; applied=false, real "
        "postfx NOT_VERIFIED)",
        panel->presets.size(),
        panel->active_preset_id.empty()
            ? "(none)"
            : panel->active_preset_id.c_str());
    result.validation_error =
        postfx68::validate_panel(*panel);
    result.applied = panel->applied;
    result.has_active_preset =
        !panel->active_preset_id.empty();
    result.exposure_multiplier_shown =
        postfx68::exposure_multiplier(
            postfx68::effective_settings(*panel));
    detail::error_line(result.validation_error);

    // Panel settings (data-layer defaults until
    // edited). When a preset is active the effective
    // settings are the preset's, said in plain text.
    ImGui::TextDisabled(
        "Panel settings (data-layer defaults until "
        "edited)%s:",
        result.has_active_preset
            ? "; a preset is active, so effective "
              "settings come from it"
            : "");
    {
      postfx68::PostFxSettings edit = panel->settings;
      if (detail::edit_postfx_settings(&edit))
        state->last_error =
            postfx68::set_settings(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Presets");
    if (panel->presets.empty())
      ImGui::TextDisabled(
          "No presets in this panel (empty document; "
          "add one below, none is invented)");
    for (const postfx68::PostFxPreset& preset :
         panel->presets) {
      ImGui::PushID(preset.id.c_str());
      const postfx68::PostFxSettings& s = preset.settings;
      char label[640];
      std::snprintf(
          label, sizeof(label),
          "%s%s %dx%d tonemap %s exposure %.3g EV "
          "(x%.3g) gamma %.3g white %.3g bloom %s "
          "threshold %.3g intensity %.3g vignette %s "
          "%.3g",
          preset.id.c_str(),
          panel->active_preset_id == preset.id
              ? " [active]"
              : "",
          s.render_width_px, s.render_height_px,
          postfx68::tonemap_mode_name(s.tonemap_mode),
          static_cast<double>(s.exposure_ev),
          static_cast<double>(
              postfx68::exposure_multiplier(s)),
          static_cast<double>(s.gamma),
          static_cast<double>(s.white_point),
          s.bloom_enabled ? "on" : "off",
          static_cast<double>(s.bloom_threshold),
          static_cast<double>(s.bloom_intensity),
          s.vignette_enabled ? "on" : "off",
          static_cast<double>(s.vignette_intensity));
      if (ImGui::Selectable(
              label, state->selected_preset == preset.id))
        state->selected_preset = preset.id;
      ++result.presets_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Add Preset From Panel Settings")) {
      postfx68::PostFxPreset preset;
      preset.id = detail::unique_id(
          "preset", &state->next_id,
          [&](const std::string& id) {
            return panel->find_preset(id) != nullptr;
          });
      preset.settings = panel->settings;
      state->last_error =
          postfx68::add_preset(panel, preset);
      if (state->last_error.empty())
        state->selected_preset = preset.id;
    }
    const postfx68::PostFxPreset* selected =
        panel->find_preset(state->selected_preset);
    if (selected != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Set Active Preset"))
        state->last_error = postfx68::set_active_preset(
            panel, state->selected_preset);
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Preset")) {
        state->last_error = postfx68::remove_preset(
            panel, state->selected_preset);
        if (state->last_error.empty())
          state->selected_preset.clear();
        selected =
            panel->find_preset(state->selected_preset);
      }
    }
    if (!panel->active_preset_id.empty()) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Clear Active Preset"))
        state->last_error =
            postfx68::set_active_preset(panel, "");
    }
    if (selected != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected preset: %s%s", selected->id.c_str(),
                  panel->active_preset_id == selected->id
                      ? " [active]"
                      : "");
      postfx68::PostFxPreset edit = *selected;
      if (detail::edit_postfx_settings(&edit.settings))
        state->last_error =
            postfx68::update_preset(panel, edit);
    }

    // EV / bloom bars and vignette preview frame from
    // the effective settings. Preview only; no frame
    // is post-processed here.
    ImGui::Separator();
    ImGui::TextUnformatted(
        "Effective settings preview (preview only)");
    {
      const postfx68::PostFxSettings& s =
          postfx68::effective_settings(*panel);
      char bar_label[192];
      std::snprintf(bar_label, sizeof(bar_label),
                    "exposure %.3g EV (x%.3g)",
                    static_cast<double>(s.exposure_ev),
                    static_cast<double>(
                        postfx68::exposure_multiplier(s)));
      ImGui::ProgressBar(
          detail::clamp01(
              (s.exposure_ev - postfx68::kMinExposureEv) /
              (postfx68::kMaxExposureEv -
               postfx68::kMinExposureEv)),
          ImVec2(320.0f, 0.0f), bar_label);
      std::snprintf(
          bar_label, sizeof(bar_label),
          "bloom threshold %.3g / white point %.3g "
          "(scene %.3g)",
          static_cast<double>(s.bloom_threshold),
          static_cast<double>(s.white_point),
          static_cast<double>(
              postfx68::bloom_scene_threshold(s)));
      ImGui::ProgressBar(
          s.white_point <= 0.0f
              ? 0.0f
              : detail::clamp01(s.bloom_threshold /
                                s.white_point),
          ImVec2(320.0f, 0.0f), bar_label);
      const float width = 320.0f;
      const float height = 180.0f;
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      draw->AddRectFilled(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(70, 76, 88, 255));
      if (s.vignette_enabled) {
        const ImVec2 centre(
            origin.x + s.vignette_center_x * width,
            origin.y + s.vignette_center_y * height);
        for (int ring = 5; ring >= 1; --ring) {
          const float t =
              static_cast<float>(ring) / 5.0f;
          const float rx =
              width * 0.5f *
              (1.0f - s.vignette_intensity * 0.5f * t);
          const float ry =
              height * 0.5f *
              (1.0f - s.vignette_intensity * 0.5f * t);
          draw->AddRect(
              ImVec2(centre.x - rx, centre.y - ry),
              ImVec2(centre.x + rx, centre.y + ry),
              IM_COL32(10, 10, 14, 255), 0.0f, 0,
              6.0f * s.vignette_smoothness + 1.0f);
        }
        draw->AddCircleFilled(centre, 3.0f,
                              IM_COL32(255, 210, 90, 255));
      }
      draw->AddText(
          ImVec2(origin.x + 6.0f, origin.y + 6.0f),
          IM_COL32(225, 230, 240, 255),
          s.vignette_enabled
              ? "vignette preview (authored centre/"
                "intensity)"
              : "vignette disabled");
      ImGui::Dummy(ImVec2(width, height));
    }

    const postfx68::PostFxReport report =
        postfx68::report_postfx(*panel);
    if (report.ok())
      ImGui::TextDisabled(
          "Report: %zu presets, active %s, tonemap %s, "
          "exposure multiplier %.3g, bloom scene "
          "threshold %.3g, bloom %s, vignette %s; "
          "applied=false (report only)",
          report.preset_count,
          report.has_active_preset ? "yes" : "no",
          report.tonemap_mode.c_str(),
          static_cast<double>(report.exposure_multiplier),
          static_cast<double>(report.bloom_scene_threshold),
          report.bloom_enabled ? "on" : "off",
          report.vignette_enabled ? "on" : "off");
    if (ImGui::SmallButton("Apply"))
      state->last_error = postfx68::apply(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        postfx68::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- Font Text (text_font) -------------------------
struct TextState {
  std::string selected_required;  // empty = none
  std::string selected_coverage;  // empty = none
  char family_buffer[128] = {};
  char fallback_buffer[128] = {};
  bool buffers_seeded = false;
  int next_id = 1;
  std::string last_error;
};

struct TextResult {
  DrawResult draw;  // rows = required + coverage ranges
  std::size_t required_shown = 0;
  std::size_t coverage_shown = 0;
  std::size_t gaps_shown = 0;
  bool cjk_gap_shown = false;
  float coverage_percent_shown = 0.0f;
  bool applied = false;  // nothing is applied here
  std::string validation_error;
};

inline TextResult draw_font_text(
    const char* window_title, TextState* state,
    text69::TextPanel* panel) {
  TextResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels81NullRefused:text_font";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Font Text");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu required, %zu coverage ranges; "
        "applied=false, real font/text rendering "
        "NOT_VERIFIED)",
        panel->required_ranges.size(),
        panel->coverage_ranges.size());
    result.validation_error = text69::validate_panel(*panel);
    result.applied = panel->applied;
    detail::error_line(result.validation_error);
    if (!state->buffers_seeded) {
      std::snprintf(state->family_buffer,
                    sizeof(state->family_buffer), "%s",
                    panel->font.family.c_str());
      std::snprintf(state->fallback_buffer,
                    sizeof(state->fallback_buffer), "%s",
                    panel->font.fallback_family.c_str());
      state->buffers_seeded = true;
    }

    // Font settings (data-layer defaults until
    // edited; family names are authored text, no font
    // is loaded or probed here).
    {
      text69::FontSettings edit = panel->font;
      bool edited = false;
      ImGui::TextDisabled(
          "Font settings (data-layer defaults until "
          "edited; no font is loaded here):");
      ImGui::SetNextItemWidth(180.0f);
      if (ImGui::InputText("Family", state->family_buffer,
                           sizeof(state->family_buffer),
                           ImGuiInputTextFlags_EnterReturnsTrue)) {
        edit.family = state->family_buffer;
        edited = true;
      }
      ImGui::SameLine();
      ImGui::SetNextItemWidth(180.0f);
      if (ImGui::InputText(
              "Fallback family", state->fallback_buffer,
              sizeof(state->fallback_buffer),
              ImGuiInputTextFlags_EnterReturnsTrue)) {
        edit.fallback_family = state->fallback_buffer;
        edited = true;
      }
      edited |= detail::slider_float(
          "Size (px)", &edit.size_px, text69::kMinFontSizePx,
          text69::kMaxFontSizePx, "%.3g");
      ImGui::SameLine();
      // Static weights step by 100 unless variable;
      // the slider steps accordingly.
      int weight = edit.weight;
      ImGui::SetNextItemWidth(180.0f);
      if (ImGui::SliderInt("Weight", &weight,
                           text69::kMinWeight,
                           text69::kMaxWeight)) {
        if (!edit.variable_font)
          weight = ((weight + 50) / 100) * 100;
        edit.weight = std::clamp(weight, text69::kMinWeight,
                                 text69::kMaxWeight);
        edited = true;
      }
      edited |= ImGui::Checkbox("Variable font",
                                &edit.variable_font);
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Italic", &edit.italic);
      ImGui::SameLine();
      ImGui::TextDisabled("%s, line height %.3g px",
                          text69::is_bold(edit) ? "bold"
                                                : "not bold",
                          static_cast<double>(
                              text69::line_height_px(edit)));
      edited |= detail::slider_float(
          "Line height ratio", &edit.line_height_ratio,
          text69::kMinLineHeightRatio,
          text69::kMaxLineHeightRatio, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Letter spacing (em)", &edit.letter_spacing_em,
          text69::kMinLetterSpacingEm,
          text69::kMaxLetterSpacingEm, "%.3g");
      edited |= detail::slider_float(
          "Word spacing (em)", &edit.word_spacing_em,
          text69::kMinWordSpacingEm,
          text69::kMaxWordSpacingEm, "%.3g");
      if (edited) {
        state->last_error = text69::set_font(panel, edit);
        if (!state->last_error.empty()) {
          // Refused by name: reseed the text buffers
          // from the untouched document.
          std::snprintf(state->family_buffer,
                        sizeof(state->family_buffer), "%s",
                        panel->font.family.c_str());
          std::snprintf(state->fallback_buffer,
                        sizeof(state->fallback_buffer), "%s",
                        panel->font.fallback_family.c_str());
        }
      }
    }
    // Layout settings; contradictory combinations
    // (justify without wrap, ellipsis without a line
    // cap, ...) are refused by name, document intact.
    {
      text69::LayoutSettings edit = panel->layout;
      bool edited = false;
      ImGui::TextDisabled("Layout settings:");
      static const char* const kAlignNames[] = {
          "left", "center", "right", "justify"};
      int align_index = static_cast<int>(edit.align);
      if (detail::combo_index("Align", &align_index,
                              kAlignNames, 4)) {
        edit.align =
            static_cast<text69::TextAlign>(align_index);
        edited = true;
      }
      ImGui::SameLine();
      static const char* const kVerticalNames[] = {
          "top", "middle", "bottom"};
      int vertical_index =
          static_cast<int>(edit.vertical_align);
      if (detail::combo_index("Vertical align",
                              &vertical_index,
                              kVerticalNames, 3)) {
        edit.vertical_align =
            static_cast<text69::VerticalAlign>(
                vertical_index);
        edited = true;
      }
      static const char* const kWrapNames[] = {
          "none", "word", "character", "word_break"};
      int wrap_index = static_cast<int>(edit.wrap);
      if (detail::combo_index("Wrap", &wrap_index,
                              kWrapNames, 4)) {
        edit.wrap = static_cast<text69::WrapMode>(wrap_index);
        edited = true;
      }
      ImGui::SameLine();
      static const char* const kOverflowNames[] = {
          "clip", "ellipsis", "scroll", "shrink_to_fit"};
      int overflow_index = static_cast<int>(edit.overflow);
      if (detail::combo_index("Overflow", &overflow_index,
                              kOverflowNames, 4)) {
        edit.overflow =
            static_cast<text69::OverflowMode>(overflow_index);
        edited = true;
      }
      edited |= detail::slider_int(
          "Max lines (0 = no cap)", &edit.max_lines, 0,
          text69::kMaxLinesCap);
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Min size (px)", &edit.min_size_px,
          text69::kMinFontSizePx, text69::kMaxFontSizePx,
          "%.3g");
      edited |= ImGui::Checkbox("Hyphenation",
                                &edit.hyphenation);
      ImGui::SameLine();
      edited |= ImGui::Checkbox(
          "Require full coverage",
          &edit.require_full_coverage);
      if (edited)
        state->last_error = text69::set_layout(panel, edit);
    }

    const auto draw_ranges =
        [&](const char* heading,
            const std::vector<text69::GlyphRange>& ranges,
            std::string* selected, std::size_t* shown) {
          ImGui::Separator();
          ImGui::TextUnformatted(heading);
          if (ranges.empty())
            ImGui::TextDisabled(
                "No ranges in this list (empty; add one "
                "below, none is invented)");
          for (const text69::GlyphRange& range : ranges) {
            ImGui::PushID(range.id.c_str());
            char label[384];
            std::snprintf(
                label, sizeof(label),
                "%s U+%04X..U+%04X (%llu codepoints)%s",
                range.id.c_str(), range.first_codepoint,
                range.last_codepoint,
                static_cast<unsigned long long>(
                    range.span()),
                (range.first_codepoint <= text69::kCjkLast &&
                 range.last_codepoint >= text69::kCjkFirst)
                    ? " [overlaps CJK Unified]"
                    : "");
            if (ImGui::Selectable(label,
                                  *selected == range.id))
              *selected = range.id;
            ++(*shown);
            ++result.draw.rows_shown;
            ImGui::PopID();
          }
        };
    draw_ranges("Required glyph ranges",
                panel->required_ranges,
                &state->selected_required,
                &result.required_shown);
    // New ranges append above the highest authored
    // codepoint so the sorted/non-overlapping rule
    // holds as authored.
    const auto next_range =
        [&](const std::vector<text69::GlyphRange>& ranges,
            const char* prefix) {
          text69::GlyphRange range;
          range.id = detail::unique_id(
              prefix, &state->next_id,
              [&](const std::string& id) {
                return panel->find_required(id) != nullptr ||
                       panel->find_coverage(id) != nullptr;
              });
          std::uint32_t floor_cp = 0x20;
          for (const text69::GlyphRange& entry : ranges)
            floor_cp =
                std::max(floor_cp, entry.last_codepoint + 1);
          range.first_codepoint = floor_cp;
          range.last_codepoint = floor_cp + 0x5F;
          return range;
        };
    if (ImGui::SmallButton("Add Required Range")) {
      const text69::GlyphRange range =
          next_range(panel->required_ranges, "required");
      state->last_error =
          text69::add_required_range(panel, range);
      if (state->last_error.empty())
        state->selected_required = range.id;
    }
    if (panel->find_required(state->selected_required) !=
        nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Required Range")) {
        state->last_error = text69::remove_required_range(
            panel, state->selected_required);
        if (state->last_error.empty())
          state->selected_required.clear();
      }
    }
    draw_ranges("Coverage glyph ranges",
                panel->coverage_ranges,
                &state->selected_coverage,
                &result.coverage_shown);
    if (ImGui::SmallButton("Add Coverage Range")) {
      const text69::GlyphRange range =
          next_range(panel->coverage_ranges, "coverage");
      state->last_error =
          text69::add_coverage_range(panel, range);
      if (state->last_error.empty())
        state->selected_coverage = range.id;
    }
    if (panel->find_coverage(state->selected_coverage) !=
        nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Coverage Range")) {
        state->last_error = text69::remove_coverage_range(
            panel, state->selected_coverage);
        if (state->last_error.empty())
          state->selected_coverage.clear();
      }
    }

    // Coverage gaps, named in plain sight (the
    // default document's CJK gap included).
    ImGui::Separator();
    ImGui::TextUnformatted("Coverage gaps");
    const std::vector<text69::CoverageGap> gaps =
        text69::coverage_gaps(*panel);
    if (gaps.empty())
      ImGui::TextDisabled(
          "No coverage gaps (authored coverage covers "
          "every required range; authored claim, not a "
          "font probe)");
    for (const text69::CoverageGap& gap : gaps) {
      ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.3f, 1.0f),
                         "%s", gap.name().c_str());
      if (gap.cjk) result.cjk_gap_shown = true;
      ++result.gaps_shown;
    }
    result.coverage_percent_shown =
        text69::coverage_percent(*panel);
    char bar_label[128];
    std::snprintf(bar_label, sizeof(bar_label),
                  "coverage %.3g%% of required codepoints",
                  static_cast<double>(
                      result.coverage_percent_shown));
    ImGui::ProgressBar(
        detail::clamp01(result.coverage_percent_shown /
                        100.0f),
        ImVec2(320.0f, 0.0f), bar_label);

    // Codepoint-axis canvas: required (top) and
    // coverage (bottom) segments over the authored
    // span. Preview only.
    ImGui::TextUnformatted(
        "Codepoint axis (required top, coverage "
        "bottom; preview only)");
    {
      const float width = 640.0f;
      const float height = 64.0f;
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      draw->AddRectFilled(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(26, 28, 34, 255));
      std::uint32_t lo = 0x20;
      std::uint32_t hi = 0x7E;
      for (const text69::GlyphRange& range :
           panel->required_ranges) {
        lo = std::min(lo, range.first_codepoint);
        hi = std::max(hi, range.last_codepoint);
      }
      for (const text69::GlyphRange& range :
           panel->coverage_ranges) {
        lo = std::min(lo, range.first_codepoint);
        hi = std::max(hi, range.last_codepoint);
      }
      const float span =
          static_cast<float>(std::max<std::uint32_t>(1, hi - lo));
      const auto x_of = [&](std::uint32_t cp) {
        return origin.x + 10.0f +
               static_cast<float>(cp - lo) / span *
                   (width - 20.0f);
      };
      for (const text69::GlyphRange& range :
           panel->required_ranges) {
        draw->AddRectFilled(
            ImVec2(x_of(range.first_codepoint),
                   origin.y + 8.0f),
            ImVec2(std::max(x_of(range.last_codepoint),
                            x_of(range.first_codepoint) + 2.0f),
                   origin.y + 26.0f),
            IM_COL32(240, 180, 80, 255));
        draw->AddText(
            ImVec2(x_of(range.first_codepoint),
                   origin.y + 10.0f),
            IM_COL32(20, 22, 26, 255), range.id.c_str());
      }
      for (const text69::GlyphRange& range :
           panel->coverage_ranges) {
        draw->AddRectFilled(
            ImVec2(x_of(range.first_codepoint),
                   origin.y + 36.0f),
            ImVec2(std::max(x_of(range.last_codepoint),
                            x_of(range.first_codepoint) + 2.0f),
                   origin.y + 54.0f),
            IM_COL32(90, 200, 140, 255));
        draw->AddText(
            ImVec2(x_of(range.first_codepoint),
                   origin.y + 38.0f),
            IM_COL32(20, 22, 26, 255), range.id.c_str());
      }
      ImGui::Dummy(ImVec2(width, height));
    }

    const text69::TextReport report =
        text69::report_text(*panel);
    if (report.ok())
      ImGui::TextDisabled(
          "Report: family %s size %.3g px line height "
          "%.3g px %s, %zu required, %zu coverage, %zu "
          "gaps (CJK gap %s), coverage %.3g%%; "
          "applied=false (report only)",
          report.family.c_str(),
          static_cast<double>(report.size_px),
          static_cast<double>(report.line_height_px),
          report.bold ? "bold" : "not bold",
          report.required_count, report.coverage_count,
          report.gaps.size(), report.cjk_gap ? "yes" : "no",
          static_cast<double>(report.coverage_percent));
    if (ImGui::SmallButton("Render Text"))
      state->last_error =
          text69::render_text(*panel, "sample");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        text69::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

}  // namespace wf::editor::panels81
