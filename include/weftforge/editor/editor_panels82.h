#pragma once

// Shuttleforge editor step 31 (eighty-second cut B
// group, 2026-12-26): seventh batch of real ImGui
// rendering for registry panels that were data-layer
// stubs after the eighty-first cut. The six panels,
// by registry id (panel name in parentheses), each
// drawn from its existing data layer, never from
// invented rows:
//
//   achievement (Achievements / Profile)
//     -- achievement69 AchievementPanel: definition
//     rows (condition, target, hidden, points, reward
//     and prerequisite references), profile-slot rows
//     with computed unlocked-share bars and sealed
//     checksums, per-slot progress rows with count /
//     target bars and unlock state. Edited through
//     add/remove definition, add/remove slot and
//     advance_progress (authored unlock timestamp,
//     zero by default, so an unlock without one is
//     refused by name); persisted=false and persist
//     is refused by name, real persistence / platform
//     achievements NOT_VERIFIED.
//   accessibility (Accessibility)
//     -- accessibility69 AccessibilityPanel: colour-
//     vision mode/strength, contrast target with
//     AA/AAA readout, UI/subtitle text scale with
//     effective-pixel preview, reduce-motion / flash
//     caps, subtitle switches, input-binding rows
//     with key/context editing. Cross-field controls
//     are bounded so authored settings cannot
//     contradict themselves; key conflicts are
//     refused by name. applied=false and apply is
//     refused by name, real accessibility application
//     NOT_VERIFIED.
//   mobile (Mobile Touch Layout) -- mobile70
//     MobilePanel: screen/orientation, safe-area
//     insets, notch, touch settings, touch-control
//     rows (kind, anchor, normalised rect, dp size,
//     opacity, deadzone/value, z-order) and a layout
//     canvas (screen, safe rect, notch, control
//     rects, joystick deadzone). Edited through
//     set_screen/insets/notch/touch and add/set/
//     remove control; applied=false and apply_layout
//     is refused by name, real device/touch
//     NOT_VERIFIED.
//   xr (XR Comfort / Display)    -- xr70 XrPanel:
//     comfort (vignette, locomotion, turning, seated
//     eye height), display (72/90/120 Hz gate, frame
//     time vs budget, render scale, IPD, FOV, per-eye
//     resolution, pixels-per-degree), foveation and
//     guardian settings, with a FOV/vignette/
//     foveation-ring preview canvas. Edited through
//     set_comfort/display/foveation/guardian;
//     applied=false and start_session is refused by
//     name, real headset/tracking NOT_VERIFIED.
//   cloud_save (Cloud Save)      -- cloudsave70
//     CloudSavePanel: quota and sync settings
//     (conflict policy, auto-sync interval,
//     encryption key reference -- a reference id,
//     never key material), slot rows (size, version,
//     timestamp, device, sync state, error code,
//     sealed checksum), quota bar, authored write
//     and sync-state-machine moves, conflict-
//     resolution preview. synced=false and sync_now
//     is refused by name, real network/cloud
//     NOT_VERIFIED.
//   telemetry (Telemetry / Crash) -- telemetry71
//     TelemetryPanel: consent switches (opt-in
//     defaults off, crash reports and anonymous id
//     each need the base opt-in), category rules
//     with sample-rate bars and retention, event
//     schema rows with property keys, crash-report
//     spec (screenshots refused by name, sensitive
//     property keys refused by kind only) and queue
//     budget. collected=false, uploaded=false, and
//     record_event / capture_crash / upload_reports
//     are refused by name, real collection/upload
//     NOT_VERIFIED.
//
// All six were verified against the registry and
// the panels76..81 rendered sets before this batch:
// none was already implemented, so implemented
// panels are 34 + 6 = 40 of 65 and the remaining
// data-layer stubs are 25; stub_panels82 below is
// the stub set EditorApp still submits as labelled
// stubs. Window titles stay the window75 titles
// ("Title###panel_id") so the docking seed tab
// assignment still lands; the panel name above is
// the in-window heading. Documents start empty or
// at their data layers' own defaults and draw their
// named empty states; nothing is fabricated to fill
// a panel (Add buttons author new rows with
// data-layer defaults on user action only). Two
// starting documents need a plain note: mobile,
// cloud_save and telemetry do NOT start from their
// data layers' default_panel() examples (authored
// controls / written slots / enabled categories and
// event schemas would be invented rows) -- mobile
// and cloud_save start with empty rows over default
// settings, and telemetry starts from
// empty_telemetry_document() below (all six category
// rules present but disabled at sample rate 0,
// consent off, crash spec disabled, no events),
// because a category-less telemetry panel does not
// validate at all. Caliber: kRealWindowVerified
// stays false -- the VM has no DISPLAY, real-window
// GUI rendering is NOT_VERIFIED, and real clicks are
// not verified either. What is verified headless
// (tests/test_editor82.cpp) is that each draw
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
#include "weftforge/editor/editor_accessibility69.h"
#include "weftforge/editor/editor_achievement151.h"
#include "weftforge/editor/editor_achievement69.h"
#include "weftforge/editor/editor_cloudsave70.h"
#include "weftforge/editor/editor_mobile70.h"
#include "weftforge/editor/editor_panels81.h"
#include "weftforge/editor/editor_telemetry71.h"
#include "weftforge/editor/editor_xr70.h"

namespace wf::editor::panels82 {

namespace reg = registry73;
namespace win = window75;

inline constexpr bool kRealWindowVerified = false;
// A3 (AICL online channel) is not authorized and no
// AiPolicy is widened by rendering these panels;
// mirrors panels81's caliber flags.
inline constexpr bool kA3OnlineAuthorized =
    panels81::kA3OnlineAuthorized;
inline constexpr bool kAiPolicyWidened =
    panels81::kAiPolicyWidened;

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
    {"achievement", "Achievements / Profile",
     "editor_achievement69.h"},
    {"accessibility", "Accessibility",
     "editor_accessibility69.h"},
    {"mobile", "Mobile Touch Layout",
     "editor_mobile70.h"},
    {"xr", "XR Comfort / Display", "editor_xr70.h"},
    {"cloud_save", "Cloud Save",
     "editor_cloudsave70.h"},
    {"telemetry", "Telemetry / Crash",
     "editor_telemetry71.h"}};

inline constexpr std::size_t kRenderedCount =
    sizeof(kRenderedPanels) / sizeof(kRenderedPanels[0]);

// Implemented total after this batch: panels81 total
// plus the six newly rendered stubs (none of the six
// was already implemented; validate_rendered checks
// that against every earlier batch).
inline constexpr std::size_t kImplementedTotal =
    panels81::kImplementedTotal + kRenderedCount;

inline const RenderedPanel* find_rendered(
    const std::string& panel_id) {
  for (const RenderedPanel& panel : kRenderedPanels)
    if (panel_id == panel.panel_id) return &panel;
  return nullptr;
}

inline bool is_rendered82(const std::string& panel_id) {
  return find_rendered(panel_id) != nullptr;
}

// True when the panel has a real window from any
// batch so far (window75, panels76..81 or this one).
inline bool is_rendered_any(const std::string& panel_id) {
  return panels81::is_rendered_any(panel_id) ||
         is_rendered82(panel_id);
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
      panels81::validate_rendered(registry);
  if (!prior_error.empty()) return prior_error;
  for (const RenderedPanel& panel : kRenderedPanels) {
    if (reg::find_panel(registry, panel.panel_id) == nullptr)
      return std::string("Panels82UnknownPanelRefused:id=") +
             panel.panel_id;
    if (panels81::is_rendered_any(panel.panel_id))
      return std::string("Panels82AlreadyImplemented:id=") +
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
// data-layer stubs (panels81 stub set minus the six
// rendered here), in registry sorted order.
inline std::vector<reg::PanelEntry> stub_panels82(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       panels81::stub_panels81(registry, visibility))
    if (!is_rendered82(entry.panel_id)) out.push_back(entry);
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
        is_rendered82(entry.panel_id))
      out.push_back(entry);
  return out;
}

inline std::string describe_panels82(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  return "EditorPanels82 panels=" +
         std::to_string(registry.panels.size()) +
         " implemented=" + std::to_string(kImplementedTotal) +
         " rendered82=" + std::to_string(kRenderedCount) +
         " stubs_remaining=" +
         std::to_string(stub_remaining_count(registry)) +
         " stubs_shown=" +
         std::to_string(
             stub_panels82(registry, visibility).size()) +
         " rendered_shown=" +
         std::to_string(
             rendered_visible(registry, visibility).size()) +
         " window_open=false"
         " real_window=NOT_VERIFIED";
}

// The telemetry starting document (see the header
// note): consent off, every category rule present
// but disabled at sample rate 0 with the data
// layer's default retention, crash spec disabled
// with its fields cleared, queue at defaults, no
// event schemas. Not telemetry71::default_panel(),
// whose enabled categories and authored events
// would be invented rows in a fresh editor.
inline telemetry71::TelemetryPanel
empty_telemetry_document() {
  telemetry71::TelemetryPanel panel;
  static const telemetry71::EventCategory kCategories[] = {
      telemetry71::EventCategory::Session,
      telemetry71::EventCategory::Gameplay,
      telemetry71::EventCategory::Performance,
      telemetry71::EventCategory::Editor,
      telemetry71::EventCategory::Error,
      telemetry71::EventCategory::Crash};
  for (telemetry71::EventCategory category : kCategories) {
    telemetry71::CategoryRule rule;
    rule.category = category;
    rule.enabled = false;
    rule.sample_rate = 0.0f;
    panel.categories.push_back(rule);
  }
  panel.crash.enabled = false;
  panel.crash.include_stack_trace = false;
  panel.crash.include_breadcrumbs = false;
  panel.crash.include_system_info = false;
  panel.crash.include_screenshots = false;
  panel.crash.max_breadcrumbs = 0;
  return panel;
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

// ---- Achievements / Profile (achievement) ----------
struct AchievementState {
  std::string selected_definition;  // empty = none
  std::string selected_slot;        // empty = none
  // Authored unlock timestamp for Advance Progress;
  // 0 by default, so an unlock without one is
  // refused by name rather than stamped invented.
  int unlock_timestamp_unix = 0;
  int next_id = 1;
  std::string last_error;
  // 151st cut: achievement / stat definition
  // section state (conditions, prerequisites,
  // progress evaluation), drawn below the
  // achievement69 editor.
  achievement151::State151 achievement151 =
      achievement151::make_default_state151();
};

struct AchievementResult {
  DrawResult draw;  // rows = definitions+slots+progress
  std::size_t definitions_shown = 0;
  std::size_t slots_shown = 0;
  std::size_t progress_shown = 0;
  std::size_t hidden_shown = 0;
  std::size_t unlocked_shown = 0;
  std::size_t slot_bars_shown = 0;
  bool persisted = false;  // nothing persists here
  std::string validation_error;
  // 151st cut: achievement / stat definition
  // section probe, filled by
  // draw_achievements_profile (section of that
  // panel, registry stays 68).
  achievement151::Probe151 achievement151_probe;
};

inline AchievementResult draw_achievements_profile(
    const char* window_title, AchievementState* state,
    achievement69::AchievementPanel* panel) {
  AchievementResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels82NullRefused:achievement";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Achievements / Profile");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu definitions, %zu profile slots; "
        "persisted=false, real persistence/platform "
        "NOT_VERIFIED)",
        panel->definitions.size(), panel->slots.size());
    result.validation_error =
        achievement69::validate_panel(*panel);
    result.persisted = panel->persisted;
    detail::error_line(result.validation_error);

    ImGui::Separator();
    ImGui::TextUnformatted("Definitions");
    if (panel->definitions.empty())
      ImGui::TextDisabled(
          "No achievement definitions in this panel "
          "(empty document; add one below, none is "
          "invented)");
    for (const achievement69::AchievementDef& def :
         panel->definitions) {
      ImGui::PushID(def.id.c_str());
      char label[640];
      std::snprintf(
          label, sizeof(label),
          "%s [%s] target %llu%s points %d reward %s "
          "prerequisite %s",
          def.id.c_str(),
          achievement69::condition_kind_name(def.condition),
          static_cast<unsigned long long>(def.target_count),
          def.hidden ? " hidden" : "", def.points,
          def.reward_ref.empty() ? "(none)"
                                 : def.reward_ref.c_str(),
          def.prerequisite_id.empty()
              ? "(none)"
              : def.prerequisite_id.c_str());
      if (ImGui::Selectable(
              label, state->selected_definition == def.id))
        state->selected_definition = def.id;
      if (def.hidden) ++result.hidden_shown;
      ++result.definitions_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    const auto add_definition = [&](bool hidden) {
      achievement69::AchievementDef def;
      def.id = detail::unique_id(
          hidden ? "hidden_achievement" : "achievement",
          &state->next_id, [&](const std::string& id) {
            return panel->find_definition(id) != nullptr;
          });
      def.target_count = 10;
      def.hidden = hidden;
      state->last_error =
          achievement69::add_definition(panel, def);
      if (state->last_error.empty())
        state->selected_definition = def.id;
    };
    if (ImGui::SmallButton("Add Definition"))
      add_definition(false);
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Hidden Definition"))
      add_definition(true);
    const achievement69::AchievementDef* selected_def =
        panel->find_definition(state->selected_definition);
    if (selected_def != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Definition")) {
        state->last_error = achievement69::remove_definition(
            panel, state->selected_definition);
        if (state->last_error.empty())
          state->selected_definition.clear();
        selected_def =
            panel->find_definition(state->selected_definition);
      }
    }
    if (selected_def != nullptr)
      ImGui::TextDisabled(
          "Selected definition: %s [%s] target %llu "
          "(definitions are authored via the data "
          "layer; no update API is invented here)",
          selected_def->id.c_str(),
          achievement69::condition_kind_name(
              selected_def->condition),
          static_cast<unsigned long long>(
              selected_def->target_count));

    ImGui::Separator();
    ImGui::TextUnformatted("Profile slots");
    if (panel->slots.empty())
      ImGui::TextDisabled(
          "No profile slots in this panel (empty "
          "document; add one below, none is invented)");
    for (const achievement69::ProfileSlot& slot :
         panel->slots) {
      ImGui::PushID(slot.id.c_str());
      const float percent =
          achievement69::progress_percent(*panel, slot);
      char label[640];
      std::snprintf(
          label, sizeof(label),
          "%s \"%s\" progress %zu entries, unlocked "
          "share %.3g%%, checksum %08x (sealed)",
          slot.id.c_str(), slot.display_name.c_str(),
          slot.progress.size(),
          static_cast<double>(percent), slot.checksum);
      if (ImGui::Selectable(label,
                            state->selected_slot == slot.id))
        state->selected_slot = slot.id;
      char bar_label[160];
      std::snprintf(bar_label, sizeof(bar_label),
                    "%s unlocked %.3g%%", slot.id.c_str(),
                    static_cast<double>(percent));
      ImGui::ProgressBar(detail::clamp01(percent / 100.0f),
                         ImVec2(320.0f, 0.0f), bar_label);
      ++result.slot_bars_shown;
      ++result.slots_shown;
      ++result.draw.rows_shown;
      if (slot.progress.empty())
        ImGui::TextDisabled(
            "  no progress entries in this slot yet");
      for (const achievement69::AchievementProgress& entry :
           slot.progress) {
        const achievement69::AchievementDef* def =
            panel->find_definition(entry.achievement_id);
        const std::uint64_t target =
            def != nullptr ? def->target_count : 0;
        ImGui::TextDisabled(
            "  %s %llu/%llu [%s] unlocked_at %lld",
            entry.achievement_id.c_str(),
            static_cast<unsigned long long>(
                entry.current_count),
            static_cast<unsigned long long>(target),
            achievement69::unlock_state_name(entry.state),
            static_cast<long long>(entry.unlocked_at_unix));
        char progress_label[160];
        std::snprintf(
            progress_label, sizeof(progress_label),
            "%s %llu/%llu", entry.achievement_id.c_str(),
            static_cast<unsigned long long>(
                entry.current_count),
            static_cast<unsigned long long>(target));
        ImGui::ProgressBar(
            target == 0
                ? 0.0f
                : detail::clamp01(
                      static_cast<float>(entry.current_count) /
                      static_cast<float>(target)),
            ImVec2(320.0f, 0.0f), progress_label);
        if (entry.state ==
            achievement69::UnlockState::Unlocked)
          ++result.unlocked_shown;
        ++result.progress_shown;
        ++result.draw.rows_shown;
      }
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Add Profile Slot")) {
      achievement69::ProfileSlot slot;
      slot.id = detail::unique_id(
          "profile", &state->next_id,
          [&](const std::string& id) {
            return panel->find_slot(id) != nullptr;
          });
      slot.display_name = slot.id;
      state->last_error = achievement69::add_slot(panel, slot);
      if (state->last_error.empty())
        state->selected_slot = slot.id;
    }
    if (panel->find_slot(state->selected_slot) != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Profile Slot")) {
        state->last_error = achievement69::remove_slot(
            panel, state->selected_slot);
        if (state->last_error.empty())
          state->selected_slot.clear();
      }
    }

    // Advance the selected definition in the selected
    // slot by one; the authored timestamp stays 0
    // until the user sets it, so reaching the target
    // without one is refused by name, document intact.
    ImGui::Separator();
    detail::slider_int("Unlock timestamp (unix, authored)",
                       &state->unlock_timestamp_unix, 0,
                       1000000000);
    if (ImGui::SmallButton("Advance Progress +1")) {
      if (state->selected_slot.empty() ||
          state->selected_definition.empty())
        state->last_error =
            "AchievementAdvanceRefused:no_slot_or_"
            "definition_selected:persisted=false";
      else
        state->last_error = achievement69::advance_progress(
            panel, state->selected_slot,
            state->selected_definition, 1,
            state->unlock_timestamp_unix);
    }
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(locked -> in_progress -> unlocked; unlocked "
        "is terminal)");

    const achievement69::AchievementReport report =
        achievement69::report_achievements(*panel);
    if (report.ok())
      ImGui::TextDisabled(
          "Report: %zu definitions (%zu hidden), %zu "
          "slots, %d total points; persisted=false "
          "(report only)",
          report.definition_count, report.hidden_count,
          report.slot_count, report.total_points);
    if (ImGui::SmallButton("Persist"))
      state->last_error = achievement69::persist(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(refused by name in the data layer)");
    // 151st cut: achievement / stat definition
    // section (stat threshold conditions, AND/OR,
    // prerequisites, progress evaluation) inside
    // this Achievements / Profile panel; not
    // registered, registry stays 68.
    const achievement151::SectionResult151
        definition_section =
            achievement151::render_section151(
                &state->achievement151,
                &result.achievement151_probe);
    if (!definition_section.error.empty() &&
        state->last_error.empty())
      state->last_error = definition_section.error;
    if (definition_section.error.empty() &&
        state->last_error.compare(0, 14,
                                  "Achievement151") == 0)
      state->last_error.clear();
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        achievement69::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- Accessibility (accessibility) -----------------
struct AccessibilityState {
  std::string selected_action;  // empty = none
  accessibility69::BindingContext selected_context =
      accessibility69::BindingContext::Gameplay;
  int next_id = 1;
  std::string last_error;
};

struct AccessibilityResult {
  DrawResult draw;  // rows = bindings
  std::size_t bindings_shown = 0;
  std::size_t preview_bars_shown = 0;
  bool contrast_aa_shown = false;
  bool contrast_aaa_shown = false;
  float effective_ui_font_px_shown = 0.0f;
  bool applied = false;  // nothing is applied here
  std::string validation_error;
};

inline AccessibilityResult draw_accessibility(
    const char* window_title, AccessibilityState* state,
    accessibility69::AccessibilityPanel* panel) {
  AccessibilityResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels82NullRefused:accessibility";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Accessibility");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu input bindings; applied=false, real "
        "accessibility/input NOT_VERIFIED)",
        panel->bindings.size());
    result.validation_error =
        accessibility69::validate_panel(*panel);
    result.applied = panel->applied;
    result.contrast_aa_shown =
        accessibility69::contrast_meets_aa(panel->settings);
    result.contrast_aaa_shown =
        accessibility69::contrast_meets_aaa(panel->settings);
    result.effective_ui_font_px_shown =
        accessibility69::effective_ui_font_px(panel->settings,
                                              16.0f);
    detail::error_line(result.validation_error);

    // Settings (data-layer defaults until edited).
    // Coupled controls are bounded/adjusted together
    // so an authored edit cannot contradict itself;
    // the data layer still refuses by name anything
    // that slips through, document intact.
    {
      accessibility69::AccessibilitySettings edit =
          panel->settings;
      bool edited = false;
      ImGui::TextDisabled(
          "Settings (data-layer defaults until edited):");
      static const char* const kModeNames[] = {
          "none", "protanopia", "deuteranopia",
          "tritanopia", "achromatopsia"};
      int mode_index = static_cast<int>(edit.color_vision_mode);
      if (detail::combo_index("Colour vision mode",
                              &mode_index, kModeNames, 5)) {
        edit.color_vision_mode =
            static_cast<accessibility69::ColorVisionMode>(
                mode_index);
        if (edit.color_vision_mode ==
            accessibility69::ColorVisionMode::None)
          edit.color_vision_strength = 0.0f;
        else if (edit.color_vision_strength <= 0.0f)
          edit.color_vision_strength = 0.5f;
        edited = true;
      }
      ImGui::SameLine();
      const bool mode_none =
          edit.color_vision_mode ==
          accessibility69::ColorVisionMode::None;
      edited |= detail::slider_float(
          "Colour vision strength",
          &edit.color_vision_strength, mode_none ? 0.0f : 0.01f,
          mode_none ? 0.0f : 1.0f, "%.3g");
      if (ImGui::Checkbox("High contrast", &edit.high_contrast)) {
        if (edit.high_contrast &&
            edit.contrast_ratio_target <
                accessibility69::kContrastAaFloor)
          edit.contrast_ratio_target =
              accessibility69::kContrastAaFloor;
        edited = true;
      }
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Contrast ratio target", &edit.contrast_ratio_target,
          edit.high_contrast
              ? accessibility69::kContrastAaFloor
              : accessibility69::kMinContrastRatio,
          accessibility69::kMaxContrastRatio, "%.3g");
      ImGui::SameLine();
      ImGui::TextDisabled("AA %s AAA %s",
                          result.contrast_aa_shown ? "met"
                                                   : "not met",
                          result.contrast_aaa_shown
                              ? "met"
                              : "not met");
      edited |= detail::slider_float(
          "UI text scale", &edit.ui_text_scale,
          accessibility69::kMinTextScale,
          accessibility69::kMaxTextScale, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Subtitle text scale", &edit.subtitle_text_scale,
          accessibility69::kMinTextScale,
          accessibility69::kMaxTextScale, "%.3g");
      ImGui::TextDisabled(
          "effective UI font %.3g px at a 16 px base "
          "(authored preview only)",
          static_cast<double>(
              result.effective_ui_font_px_shown));
      if (ImGui::Checkbox("Reduce motion", &edit.reduce_motion)) {
        if (edit.reduce_motion) {
          edit.motion_intensity =
              std::min(edit.motion_intensity,
                       accessibility69::
                           kReduceMotionIntensityCap);
          edit.screen_shake_scale = 0.0f;
        }
        edited = true;
      }
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Motion intensity", &edit.motion_intensity, 0.0f,
          edit.reduce_motion
              ? accessibility69::kReduceMotionIntensityCap
              : 1.0f,
          "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Screen shake scale", &edit.screen_shake_scale, 0.0f,
          edit.reduce_motion ? 0.0f : 1.0f, "%.3g");
      if (ImGui::Checkbox("Flash reduction",
                          &edit.flash_reduction)) {
        if (edit.flash_reduction)
          edit.flash_intensity =
              std::min(edit.flash_intensity,
                       accessibility69::
                           kFlashReductionIntensityCap);
        edited = true;
      }
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Flash intensity", &edit.flash_intensity, 0.0f,
          edit.flash_reduction
              ? accessibility69::kFlashReductionIntensityCap
              : 1.0f,
          "%.3g");
      if (ImGui::Checkbox("Subtitles enabled",
                          &edit.subtitles_enabled)) {
        edit.subtitle_background_opacity =
            edit.subtitles_enabled
                ? std::max(edit.subtitle_background_opacity,
                           accessibility69::
                               kMinSubtitleBackgroundOpacity)
                : 0.0f;
        edited = true;
      }
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Subtitle background opacity",
          &edit.subtitle_background_opacity,
          edit.subtitles_enabled
              ? accessibility69::kMinSubtitleBackgroundOpacity
              : 0.0f,
          edit.subtitles_enabled ? 1.0f : 0.0f, "%.3g");
      edited |= detail::slider_int(
          "Subtitle max lines", &edit.subtitle_max_lines, 1,
          accessibility69::kMaxSubtitleLines);
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Hold to toggle",
                                &edit.hold_to_toggle);
      if (edited)
        state->last_error =
            accessibility69::set_settings(panel, edit);
    }

    // Authored preview bars: contrast vs the 21:1
    // ceiling, text scales vs their cap, subtitle
    // backing opacity. Preview only, nothing applied.
    {
      const accessibility69::AccessibilitySettings& s =
          panel->settings;
      char bar_label[160];
      std::snprintf(bar_label, sizeof(bar_label),
                    "contrast %.3g:1 (AA %.3g, AAA %.3g)",
                    static_cast<double>(s.contrast_ratio_target),
                    static_cast<double>(
                        accessibility69::kContrastAaFloor),
                    static_cast<double>(
                        accessibility69::kContrastAaaFloor));
      ImGui::ProgressBar(
          detail::clamp01(s.contrast_ratio_target /
                          accessibility69::kMaxContrastRatio),
          ImVec2(320.0f, 0.0f), bar_label);
      std::snprintf(bar_label, sizeof(bar_label),
                    "UI text scale %.3g (%.3g px at 16 px "
                    "base)",
                    static_cast<double>(s.ui_text_scale),
                    static_cast<double>(
                        result.effective_ui_font_px_shown));
      ImGui::ProgressBar(
          detail::clamp01(s.ui_text_scale /
                          accessibility69::kMaxTextScale),
          ImVec2(320.0f, 0.0f), bar_label);
      std::snprintf(bar_label, sizeof(bar_label),
                    "subtitle background opacity %.3g%s",
                    static_cast<double>(
                        s.subtitle_background_opacity),
                    s.subtitles_enabled ? "" : " (subtitles off)");
      ImGui::ProgressBar(
          detail::clamp01(s.subtitle_background_opacity),
          ImVec2(320.0f, 0.0f), bar_label);
      result.preview_bars_shown = 3;
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Input bindings");
    if (panel->bindings.empty())
      ImGui::TextDisabled(
          "No input bindings in this panel (empty "
          "document; add one below, none is invented)");
    for (const accessibility69::InputBinding& binding :
         panel->bindings) {
      ImGui::PushID((binding.action_id + "@" +
                     accessibility69::binding_context_name(
                         binding.context))
                        .c_str());
      char label[512];
      std::snprintf(
          label, sizeof(label), "%s [%s] primary %s secondary %s",
          binding.action_id.c_str(),
          accessibility69::binding_context_name(binding.context),
          binding.primary_key.c_str(),
          binding.secondary_key.empty()
              ? "(none)"
              : binding.secondary_key.c_str());
      if (ImGui::Selectable(
              label, state->selected_action == binding.action_id &&
                         state->selected_context ==
                             binding.context)) {
        state->selected_action = binding.action_id;
        state->selected_context = binding.context;
      }
      ++result.bindings_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Add Binding")) {
      accessibility69::InputBinding binding;
      binding.action_id = detail::unique_id(
          "action", &state->next_id,
          [&](const std::string& id) {
            return panel->find_binding(
                       id, accessibility69::BindingContext::
                               Gameplay) != nullptr;
          });
      // A fresh authored key per binding, so the add
      // itself cannot collide; remapping onto an
      // existing key is refused by name below.
      binding.primary_key =
          "key_" + binding.action_id.substr(7);
      state->last_error =
          accessibility69::add_binding(panel, binding);
      if (state->last_error.empty()) {
        state->selected_action = binding.action_id;
        state->selected_context = binding.context;
      }
    }
    const accessibility69::InputBinding* selected =
        panel->find_binding(state->selected_action,
                            state->selected_context);
    if (selected != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Binding")) {
        state->last_error = accessibility69::remove_binding(
            panel, state->selected_action,
            state->selected_context);
        if (state->last_error.empty())
          state->selected_action.clear();
        selected = panel->find_binding(state->selected_action,
                                       state->selected_context);
      }
    }
    if (selected != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected binding: %s [%s]",
                  selected->action_id.c_str(),
                  accessibility69::binding_context_name(
                      selected->context));
      accessibility69::InputBinding edit = *selected;
      bool edited = false;
      static const char* const kKeys[] = {
          "key_w", "key_a", "key_s", "key_d", "key_e",
          "key_q", "key_r", "key_f", "space", "shift",
          "ctrl",  "tab",   "enter"};
      const auto key_index = [&](const std::string& key) {
        for (int i = 0; i < 13; ++i)
          if (key == kKeys[i]) return i;
        return -1;
      };
      int primary_index = key_index(edit.primary_key);
      if (primary_index < 0)
        ImGui::TextDisabled("primary key %s (authored)",
                            edit.primary_key.c_str());
      if (detail::combo_index("Primary key", &primary_index,
                              kKeys, 13)) {
        edit.primary_key = kKeys[primary_index];
        edited = true;
      }
      ImGui::SameLine();
      static const char* const kSecondaryKeys[] = {
          "(none)", "key_w", "key_a", "key_s", "key_d",
          "key_e",  "key_q", "key_r", "key_f", "space",
          "shift",  "ctrl",  "tab",   "enter"};
      int secondary_index = edit.secondary_key.empty()
                                ? 0
                                : key_index(edit.secondary_key) + 1;
      if (detail::combo_index("Secondary key",
                              &secondary_index, kSecondaryKeys,
                              14)) {
        edit.secondary_key = secondary_index == 0
                                 ? ""
                                 : kSecondaryKeys[secondary_index];
        edited = true;
      }
      ImGui::TextDisabled(
          "reserved keys (escape/f1/print_screen/pause) "
          "have no control here and are refused by name "
          "in the data layer; the same key in disjoint "
          "contexts is legal, global collides with all");
      if (edited)
        state->last_error =
            accessibility69::update_binding(panel, edit);
    }

    const accessibility69::AccessibilityReport report =
        accessibility69::report_accessibility(*panel);
    if (report.ok())
      ImGui::TextDisabled(
          "Report: colour vision %s, AA %s, AAA %s, "
          "%zu bindings, %zu key conflicts; "
          "applied=false (report only)",
          report.color_vision_mode.c_str(),
          report.contrast_meets_aa ? "met" : "not met",
          report.contrast_meets_aaa ? "met" : "not met",
          report.binding_count, report.key_conflicts);
    if (ImGui::SmallButton("Apply"))
      state->last_error = accessibility69::apply(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        accessibility69::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- Mobile Touch Layout (mobile) ------------------
struct MobileState {
  std::string selected_control;  // empty = none
  int next_id = 1;
  std::string last_error;
};

struct MobileResult {
  DrawResult draw;  // rows = touch controls
  std::size_t controls_shown = 0;
  std::size_t enabled_shown = 0;
  std::size_t joysticks_shown = 0;
  std::size_t canvas_controls_shown = 0;
  bool notch_avoided_shown = false;
  bool applied = false;  // nothing is applied here
  std::string validation_error;
};

inline MobileResult draw_mobile_touch_layout(
    const char* window_title, MobileState* state,
    mobile70::MobilePanel* panel) {
  MobileResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels82NullRefused:mobile";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Mobile Touch Layout");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu touch controls; applied=false, real "
        "device/touch NOT_VERIFIED)",
        panel->controls.size());
    result.validation_error = mobile70::validate_panel(*panel);
    result.applied = panel->applied;
    detail::error_line(result.validation_error);

    // Screen (data-layer defaults until edited);
    // width/height sliders keep the authored aspect
    // orientation, orientation contradictions are
    // refused by name, document intact.
    {
      mobile70::ScreenSettings edit = panel->screen;
      bool edited = false;
      ImGui::TextDisabled(
          "Screen (data-layer defaults until edited):");
      const bool landscape =
          mobile70::is_landscape(edit.current_orientation);
      edited |= detail::slider_int(
          "Screen width (px)", &edit.width_px,
          landscape ? edit.height_px + 1 : mobile70::kMinScreenPx,
          landscape ? mobile70::kMaxScreenPx
                    : edit.height_px - 1);
      ImGui::SameLine();
      edited |= detail::slider_int(
          "Screen height (px)", &edit.height_px,
          landscape ? mobile70::kMinScreenPx
                    : edit.width_px + 1,
          landscape ? edit.width_px - 1
                    : mobile70::kMaxScreenPx);
      edited |= detail::slider_int("DPI", &edit.dpi,
                                   mobile70::kMinDpi,
                                   mobile70::kMaxDpi);
      ImGui::SameLine();
      ImGui::TextDisabled("aspect %.3g %s",
                          static_cast<double>(
                              mobile70::aspect_ratio(edit)),
                          landscape ? "landscape" : "portrait");
      static const char* const kModeNames[] = {
          "portrait_only", "landscape_only", "auto_rotate"};
      int mode_index = static_cast<int>(edit.orientation_mode);
      if (detail::combo_index("Orientation mode", &mode_index,
                              kModeNames, 3)) {
        edit.orientation_mode =
            static_cast<mobile70::OrientationMode>(mode_index);
        edited = true;
      }
      ImGui::SameLine();
      static const char* const kOrientationNames[] = {
          "portrait", "portrait_upside_down", "landscape_left",
          "landscape_right"};
      int orientation_index =
          static_cast<int>(edit.current_orientation);
      if (detail::combo_index("Current orientation",
                              &orientation_index,
                              kOrientationNames, 4)) {
        edit.current_orientation =
            static_cast<mobile70::DeviceOrientation>(
                orientation_index);
        edited = true;
      }
      if (edited)
        state->last_error = mobile70::set_screen(panel, edit);
    }
    // Safe-area insets; the notch edge inset is
    // floored at depth+clearance while avoidance is
    // authored, so the pair cannot contradict.
    {
      mobile70::SafeInsets edit = panel->insets;
      bool edited = false;
      const float max_x = mobile70::kMaxInsetFraction *
                          static_cast<float>(panel->screen.width_px);
      const float max_y =
          mobile70::kMaxInsetFraction *
          static_cast<float>(panel->screen.height_px);
      const auto notch_floor = [&](mobile70::ScreenEdge edge) {
        return panel->notch.present && panel->notch.avoid &&
                       panel->notch.edge == edge
                   ? panel->notch.depth_px +
                         panel->notch.clearance_px
                   : 0.0f;
      };
      ImGui::TextDisabled("Safe-area insets (px):");
      edited |= detail::slider_float(
          "Inset left", &edit.left_px,
          notch_floor(mobile70::ScreenEdge::Left), max_x, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Inset right", &edit.right_px,
          notch_floor(mobile70::ScreenEdge::Right), max_x,
          "%.3g");
      edited |= detail::slider_float(
          "Inset top", &edit.top_px,
          notch_floor(mobile70::ScreenEdge::Top), max_y, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Inset bottom", &edit.bottom_px,
          notch_floor(mobile70::ScreenEdge::Bottom), max_y,
          "%.3g");
      if (edited)
        state->last_error = mobile70::set_insets(panel, edit);
    }
    // Notch; turning it off clears its geometry with
    // it, turning it on restores the data-layer
    // default geometry (refused by name if the inset
    // no longer covers depth+clearance).
    {
      mobile70::NotchSettings edit = panel->notch;
      bool edited = false;
      if (ImGui::Checkbox("Notch present", &edit.present)) {
        if (!edit.present) {
          edit.edge = mobile70::ScreenEdge::None;
          edit.width_px = 0.0f;
          edit.depth_px = 0.0f;
          edit.clearance_px = 0.0f;
          edit.avoid = false;
        } else {
          const mobile70::NotchSettings defaults;
          edit = defaults;
        }
        edited = true;
      }
      ImGui::SameLine();
      static const char* const kEdgeNames[] = {
          "none", "left", "top", "right", "bottom"};
      int edge_index = static_cast<int>(edit.edge);
      if (detail::combo_index("Notch edge", &edge_index,
                              kEdgeNames, 5)) {
        edit.edge = static_cast<mobile70::ScreenEdge>(edge_index);
        edited = true;
      }
      edited |= detail::slider_float(
          "Notch width (px)", &edit.width_px, 0.0f,
          static_cast<float>(std::max(panel->screen.width_px,
                                      panel->screen.height_px)),
          "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Notch depth (px)", &edit.depth_px, 0.0f,
          mobile70::kMaxNotchDepthPx, "%.3g");
      edited |= detail::slider_float(
          "Notch clearance (px)", &edit.clearance_px, 0.0f,
          mobile70::kMaxNotchClearancePx, "%.3g");
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Avoid notch", &edit.avoid);
      if (edited)
        state->last_error = mobile70::set_notch(panel, edit);
    }
    // Touch settings; haptic intensity follows the
    // haptics switch, dual-stick touch-point demand
    // is refused by name.
    {
      mobile70::TouchSettings edit = panel->touch;
      bool edited = false;
      ImGui::TextDisabled("Touch settings:");
      edited |= detail::slider_int(
          "Multi-touch points", &edit.multi_touch_points, 1,
          mobile70::kMaxTouchPoints);
      ImGui::SameLine();
      if (ImGui::Checkbox("Haptics enabled",
                          &edit.haptic_enabled)) {
        edit.haptic_intensity =
            edit.haptic_enabled
                ? std::max(edit.haptic_intensity, 0.5f)
                : 0.0f;
        edited = true;
      }
      edited |= detail::slider_float(
          "Haptic intensity", &edit.haptic_intensity,
          edit.haptic_enabled ? 0.05f : 0.0f,
          edit.haptic_enabled ? 1.0f : 0.0f, "%.3g");
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Palm rejection",
                                &edit.palm_rejection);
      if (edited)
        state->last_error = mobile70::set_touch(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Touch controls");
    if (panel->controls.empty())
      ImGui::TextDisabled(
          "No touch controls in this panel (empty "
          "document; add one below, none is invented)");
    for (const mobile70::TouchControl& control :
         panel->controls) {
      ImGui::PushID(control.id.c_str());
      char label[768];
      std::snprintf(
          label, sizeof(label),
          "%s [%s @ %s] x %.3g y %.3g w %.3g h %.3g "
          "(%.3g x %.3g dp) opacity %.3g deadzone %.3g "
          "value %.3g z %d %s",
          control.id.c_str(),
          mobile70::control_kind_name(control.kind),
          mobile70::anchor_name(control.anchor),
          static_cast<double>(control.x),
          static_cast<double>(control.y),
          static_cast<double>(control.width),
          static_cast<double>(control.height),
          static_cast<double>(
              mobile70::control_width_dp(*panel, control)),
          static_cast<double>(
              mobile70::control_height_dp(*panel, control)),
          static_cast<double>(control.opacity),
          static_cast<double>(control.deadzone),
          static_cast<double>(control.value), control.z_order,
          control.enabled ? "enabled" : "disabled");
      if (ImGui::Selectable(
              label, state->selected_control == control.id))
        state->selected_control = control.id;
      if (control.enabled) ++result.enabled_shown;
      if (control.kind == mobile70::ControlKind::VirtualJoystick)
        ++result.joysticks_shown;
      ++result.controls_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    // Add controls at authored candidate spots; each
    // candidate goes through add_control, so overlap
    // / safe-area / touch-target refusals are the
    // data layer's, named in last_error.
    const auto anchor_for = [](float cx, float cy) {
      const bool left = cx < 1.0f / 3.0f;
      const bool right = cx > 2.0f / 3.0f;
      const bool top = cy < 1.0f / 3.0f;
      const bool bottom = cy > 2.0f / 3.0f;
      if (top)
        return left ? mobile70::Anchor::TopLeft
                    : (right ? mobile70::Anchor::TopRight
                             : mobile70::Anchor::TopCenter);
      if (bottom)
        return left ? mobile70::Anchor::BottomLeft
                    : (right ? mobile70::Anchor::BottomRight
                             : mobile70::Anchor::BottomCenter);
      return left ? mobile70::Anchor::MiddleLeft
                  : (right ? mobile70::Anchor::MiddleRight
                           : mobile70::Anchor::Center);
    };
    const auto add_control_at =
        [&](mobile70::ControlKind kind, const char* prefix,
            float width, float height, float deadzone) {
          static const float kSpots[][2] = {
              {0.86f, 0.72f}, {0.76f, 0.72f}, {0.86f, 0.50f},
              {0.76f, 0.50f}, {0.06f, 0.58f}, {0.22f, 0.58f},
              {0.86f, 0.06f}, {0.45f, 0.72f}};
          const std::string id = detail::unique_id(
              prefix, &state->next_id,
              [&](const std::string& candidate) {
                return panel->find_control(candidate) != nullptr;
              });
          std::string error;
          for (const auto& spot : kSpots) {
            mobile70::TouchControl control;
            control.id = id;
            control.kind = kind;
            control.x = spot[0];
            control.y = spot[1];
            control.width = width;
            control.height = height;
            control.deadzone = deadzone;
            control.anchor = anchor_for(control.center_x(),
                                        control.center_y());
            error = mobile70::add_control(panel, control);
            if (error.empty()) {
              state->selected_control = id;
              break;
            }
          }
          state->last_error = error;
        };
    if (ImGui::SmallButton("Add Button"))
      add_control_at(mobile70::ControlKind::Button, "button",
                     0.08f, 0.16f, 0.0f);
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Joystick"))
      add_control_at(mobile70::ControlKind::VirtualJoystick,
                     "stick", 0.14f, 0.32f, 0.15f);
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Touchpad"))
      add_control_at(mobile70::ControlKind::Touchpad, "pad",
                     0.16f, 0.24f, 0.0f);
    const mobile70::TouchControl* selected =
        panel->find_control(state->selected_control);
    if (selected != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Control")) {
        state->last_error = mobile70::remove_control(
            panel, state->selected_control);
        if (state->last_error.empty())
          state->selected_control.clear();
        selected = panel->find_control(state->selected_control);
      }
    }
    if (selected != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected control: %s [%s @ %s]",
                  selected->id.c_str(),
                  mobile70::control_kind_name(selected->kind),
                  mobile70::anchor_name(selected->anchor));
      mobile70::TouchControl edit = *selected;
      bool edited = false;
      edited |= ImGui::Checkbox("Control enabled", &edit.enabled);
      ImGui::SameLine();
      edited |= detail::slider_float("Control x", &edit.x, 0.0f,
                                     1.0f - edit.width, "%.3g");
      edited |= detail::slider_float("Control y", &edit.y, 0.0f,
                                     1.0f - edit.height, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float("Control width", &edit.width,
                                     0.01f, 1.0f - edit.x, "%.3g");
      edited |= detail::slider_float(
          "Control height", &edit.height, 0.01f, 1.0f - edit.y,
          "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float("Control opacity",
                                     &edit.opacity, 0.0f, 1.0f,
                                     "%.3g");
      if (edit.kind == mobile70::ControlKind::VirtualJoystick) {
        edited |= detail::slider_float("Deadzone", &edit.deadzone,
                                       0.0f, 0.5f, "%.3g");
        ImGui::SameLine();
      }
      if (edit.kind == mobile70::ControlKind::Slider) {
        edited |= detail::slider_float("Slider value", &edit.value,
                                       0.0f, 1.0f, "%.3g");
        ImGui::SameLine();
      }
      if (edit.kind == mobile70::ControlKind::Toggle) {
        bool on = edit.value == 1.0f;
        if (ImGui::Checkbox("Toggle value", &on)) {
          edit.value = on ? 1.0f : 0.0f;
          edited = true;
        }
        ImGui::SameLine();
      }
      edited |= detail::slider_int("Z order", &edit.z_order, 0,
                                   100);
      ImGui::TextDisabled(
          "anchor follows the authored centre; moves "
          "that leave the safe area, overlap an enabled "
          "control or shrink below 44 dp are refused "
          "by name, document intact");
      if (edited) {
        edit.anchor = anchor_for(edit.center_x(), edit.center_y());
        state->last_error = mobile70::set_control(panel, edit);
      }
    }

    // Layout canvas: screen, safe rect, notch and the
    // authored control rects. Preview only.
    ImGui::Separator();
    ImGui::TextUnformatted(
        "Layout canvas (authored controls, preview only)");
    {
      const float width = 640.0f;
      const float height = 300.0f;
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      draw->AddRectFilled(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(26, 28, 34, 255));
      const mobile70::SafeRect safe = mobile70::safe_rect(*panel);
      draw->AddRect(
          ImVec2(origin.x + safe.x * width,
                 origin.y + safe.y * height),
          ImVec2(origin.x + (safe.x + safe.width) * width,
                 origin.y + (safe.y + safe.height) * height),
          IM_COL32(90, 190, 255, 255), 0.0f, 0, 2.0f);
      draw->AddText(ImVec2(origin.x + safe.x * width + 4.0f,
                           origin.y + safe.y * height + 2.0f),
                    IM_COL32(90, 190, 255, 255), "safe area");
      if (panel->notch.present) {
        const float depth_x = panel->notch.depth_px /
                              static_cast<float>(
                                  panel->screen.width_px) *
                              width;
        const float depth_y = panel->notch.depth_px /
                              static_cast<float>(
                                  panel->screen.height_px) *
                              height;
        const float along_x = panel->notch.width_px /
                              static_cast<float>(
                                  panel->screen.width_px) *
                              width;
        const float along_y = panel->notch.width_px /
                              static_cast<float>(
                                  panel->screen.height_px) *
                              height;
        ImVec2 notch_min = origin;
        ImVec2 notch_max = origin;
        switch (panel->notch.edge) {
          case mobile70::ScreenEdge::Left:
            notch_max = ImVec2(origin.x + depth_x,
                               origin.y + along_y);
            break;
          case mobile70::ScreenEdge::Right:
            notch_min = ImVec2(origin.x + width - depth_x,
                               origin.y);
            notch_max = ImVec2(origin.x + width,
                               origin.y + along_y);
            break;
          case mobile70::ScreenEdge::Top:
            notch_max = ImVec2(origin.x + along_x,
                               origin.y + depth_y);
            break;
          case mobile70::ScreenEdge::Bottom:
            notch_min = ImVec2(origin.x,
                               origin.y + height - depth_y);
            notch_max = ImVec2(origin.x + along_x,
                               origin.y + height);
            break;
          case mobile70::ScreenEdge::None:
            break;
        }
        if (panel->notch.edge != mobile70::ScreenEdge::None) {
          draw->AddRectFilled(notch_min, notch_max,
                              IM_COL32(10, 10, 12, 255));
          draw->AddText(ImVec2(notch_min.x + 2.0f,
                               notch_min.y + 2.0f),
                        IM_COL32(235, 120, 110, 255), "notch");
        }
      }
      static const ImU32 kKindColors[] = {
          IM_COL32(90, 160, 220, 200), IM_COL32(90, 200, 120, 200),
          IM_COL32(220, 180, 90, 200), IM_COL32(190, 120, 220, 200),
          IM_COL32(120, 220, 210, 200)};
      for (const mobile70::TouchControl& control :
           panel->controls) {
        const ImVec2 rect_min(origin.x + control.x * width,
                              origin.y + control.y * height);
        const ImVec2 rect_max(
            origin.x + (control.x + control.width) * width,
            origin.y + (control.y + control.height) * height);
        const ImU32 color =
            kKindColors[static_cast<int>(control.kind) % 5];
        draw->AddRectFilled(rect_min, rect_max, color);
        draw->AddRect(rect_min, rect_max,
                      IM_COL32(235, 240, 245, 255));
        if (control.kind ==
            mobile70::ControlKind::VirtualJoystick) {
          const ImVec2 centre(
              origin.x + control.center_x() * width,
              origin.y + control.center_y() * height);
          const float radius =
              std::min(control.width * width,
                       control.height * height) *
              0.5f;
          draw->AddCircle(centre, radius,
                          IM_COL32(20, 22, 26, 255), 0, 2.0f);
          draw->AddCircle(centre, radius * control.deadzone,
                          IM_COL32(235, 120, 110, 255), 0, 2.0f);
        }
        draw->AddText(ImVec2(rect_min.x + 3.0f, rect_min.y + 2.0f),
                      IM_COL32(20, 22, 26, 255),
                      control.id.c_str());
        ++result.canvas_controls_shown;
      }
      ImGui::Dummy(ImVec2(width, height));
    }

    const mobile70::MobileReport report =
        mobile70::report_mobile(*panel);
    if (report.ok()) {
      result.notch_avoided_shown = report.notch_avoided;
      ImGui::TextDisabled(
          "Report: %s aspect %.3g, safe rect %.3g,%.3g "
          "%.3gx%.3g, notch avoided %s, %zu controls "
          "(%zu enabled, %zu joysticks, %zu overlap "
          "pairs); applied=false (report only)",
          report.landscape ? "landscape" : "portrait",
          static_cast<double>(report.aspect_ratio),
          static_cast<double>(report.safe.x),
          static_cast<double>(report.safe.y),
          static_cast<double>(report.safe.width),
          static_cast<double>(report.safe.height),
          report.notch_avoided ? "true" : "false",
          report.control_count, report.enabled_count,
          report.joystick_count, report.overlap_pairs);
    }
    if (ImGui::SmallButton("Apply Layout"))
      state->last_error = mobile70::apply_layout(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        mobile70::describe_panel(*panel).c_str());
  }
  ImGui::End();
  return result;
}

// ---- XR Comfort / Display (xr) ---------------------
struct XrState {
  std::string last_error;
};

struct XrResult {
  DrawResult draw;  // rows = setting groups shown
  std::size_t groups_shown = 0;
  std::size_t canvas_rings_shown = 0;
  float frame_budget_ms_shown = 0.0f;
  float frame_headroom_ms_shown = 0.0f;
  float pixels_per_degree_shown = 0.0f;
  bool applied = false;  // nothing is applied here
  std::string validation_error;
};

inline XrResult draw_xr_comfort_display(
    const char* window_title, XrState* state,
    xr70::XrPanel* panel) {
  XrResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels82NullRefused:xr";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("XR Comfort / Display");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%d Hz, frame %.3g/%.3g ms; applied=false, "
        "real headset/tracking NOT_VERIFIED)",
        panel->display.refresh_hz,
        static_cast<double>(panel->display.frame_time_ms),
        static_cast<double>(
            xr70::frame_budget_ms(panel->display)));
    result.validation_error = xr70::validate_panel(*panel);
    result.applied = panel->applied;
    result.frame_budget_ms_shown =
        xr70::frame_budget_ms(panel->display);
    result.frame_headroom_ms_shown =
        xr70::frame_headroom_ms(panel->display);
    result.pixels_per_degree_shown =
        xr70::pixels_per_degree(panel->display);
    detail::error_line(result.validation_error);

    // Comfort (data-layer defaults until edited);
    // coupled params follow their mode switches.
    {
      xr70::ComfortSettings edit = panel->comfort;
      bool edited = false;
      ImGui::TextDisabled(
          "Comfort (data-layer defaults until edited):");
      static const char* const kVignetteNames[] = {
          "off", "on_move", "always"};
      int vignette_index = static_cast<int>(edit.vignette_mode);
      if (detail::combo_index("Vignette mode", &vignette_index,
                              kVignetteNames, 3)) {
        edit.vignette_mode =
            static_cast<xr70::VignetteMode>(vignette_index);
        if (edit.vignette_mode == xr70::VignetteMode::Off) {
          edit.vignette_strength = 0.0f;
          edit.vignette_inner_radius = 0.0f;
        } else if (edit.vignette_strength <= 0.0f) {
          edit.vignette_strength = 0.6f;
          edit.vignette_inner_radius = 0.55f;
        }
        edited = true;
      }
      ImGui::SameLine();
      const bool vignette_off =
          edit.vignette_mode == xr70::VignetteMode::Off;
      edited |= detail::slider_float(
          "Vignette strength", &edit.vignette_strength,
          vignette_off ? 0.0f : 0.05f, vignette_off ? 0.0f : 1.0f,
          "%.3g");
      edited |= detail::slider_float(
          "Vignette inner radius", &edit.vignette_inner_radius,
          vignette_off ? 0.0f : 0.2f, vignette_off ? 0.0f : 0.95f,
          "%.3g");
      ImGui::SameLine();
      static const char* const kLocomotionNames[] = {
          "teleport", "smooth", "room_scale_only"};
      int locomotion_index = static_cast<int>(edit.locomotion);
      if (detail::combo_index("Locomotion", &locomotion_index,
                              kLocomotionNames, 3)) {
        edit.locomotion =
            static_cast<xr70::LocomotionMode>(locomotion_index);
        edit.smooth_speed_mps =
            edit.locomotion == xr70::LocomotionMode::Smooth
                ? std::max(edit.smooth_speed_mps, 2.0f)
                : 0.0f;
        edited = true;
      }
      edited |= detail::slider_float(
          "Smooth speed (m/s)", &edit.smooth_speed_mps,
          edit.locomotion == xr70::LocomotionMode::Smooth
              ? 0.1f
              : 0.0f,
          edit.locomotion == xr70::LocomotionMode::Smooth
              ? xr70::kMaxSmoothSpeedMps
              : 0.0f,
          "%.3g");
      ImGui::SameLine();
      static const char* const kTurnNames[] = {"none", "snap",
                                               "smooth"};
      int turn_index = static_cast<int>(edit.turn_mode);
      if (detail::combo_index("Turn mode", &turn_index,
                              kTurnNames, 3)) {
        edit.turn_mode =
            static_cast<xr70::TurnMode>(turn_index);
        if (edit.turn_mode == xr70::TurnMode::Snap) {
          if (edit.snap_angle_deg <= 0.0f)
            edit.snap_angle_deg = 30.0f;
          edit.smooth_turn_deg_per_sec = 0.0f;
        } else if (edit.turn_mode == xr70::TurnMode::Smooth) {
          edit.snap_angle_deg = 0.0f;
          edit.smooth_turn_deg_per_sec =
              std::max(edit.smooth_turn_deg_per_sec, 90.0f);
        } else {
          edit.snap_angle_deg = 0.0f;
          edit.smooth_turn_deg_per_sec = 0.0f;
        }
        edited = true;
      }
      static const float kSnapAngles[] = {15.0f, 30.0f, 45.0f,
                                          90.0f};
      static const char* const kSnapNames[] = {"15", "30", "45",
                                               "90"};
      int snap_index = 1;
      for (int i = 0; i < 4; ++i)
        if (kSnapAngles[i] == edit.snap_angle_deg) snap_index = i;
      if (detail::combo_index("Snap angle (deg)", &snap_index,
                              kSnapNames, 4)) {
        edit.snap_angle_deg = kSnapAngles[snap_index];
        edited = true;
      }
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Smooth turn (deg/s)", &edit.smooth_turn_deg_per_sec,
          edit.turn_mode == xr70::TurnMode::Smooth ? 15.0f : 0.0f,
          edit.turn_mode == xr70::TurnMode::Smooth
              ? xr70::kMaxSmoothTurnDegPerSec
              : 0.0f,
          "%.3g");
      if (ImGui::Checkbox("Seated", &edit.seated)) {
        if (edit.seated)
          edit.eye_height_m = std::min(edit.eye_height_m, 1.5f);
        edited = true;
      }
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Eye height (m)", &edit.eye_height_m, 0.5f,
          edit.seated ? 1.5f : 2.2f, "%.3g");
      ImGui::TextDisabled(
          "seated with room-scale locomotion is refused "
          "by name, document intact");
      if (edited)
        state->last_error = xr70::set_comfort(panel, edit);
      ++result.groups_shown;
      ++result.draw.rows_shown;
    }
    // Display; the refresh gate is a combo over the
    // supported rates only, frame time is bounded by
    // the budget, FOV is floored by the foveation
    // outer radius.
    {
      xr70::DisplaySettings edit = panel->display;
      bool edited = false;
      ImGui::TextDisabled("Display:");
      static const char* const kRefreshNames[] = {"72", "90",
                                                  "120"};
      int refresh_index = 1;
      for (int i = 0; i < 3; ++i)
        if (xr70::kSupportedRefreshHz[i] == edit.refresh_hz)
          refresh_index = i;
      if (detail::combo_index("Refresh rate (Hz)",
                              &refresh_index, kRefreshNames, 3)) {
        edit.refresh_hz = xr70::kSupportedRefreshHz[refresh_index];
        edit.frame_time_ms =
            std::min(edit.frame_time_ms,
                     xr70::frame_budget_ms(edit));
        edited = true;
      }
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Frame time (ms)", &edit.frame_time_ms, 0.1f,
          xr70::frame_budget_ms(edit), "%.3g");
      char bar_label[160];
      std::snprintf(
          bar_label, sizeof(bar_label),
          "frame %.3g / %.3g ms budget, headroom %.3g ms",
          static_cast<double>(edit.frame_time_ms),
          static_cast<double>(result.frame_budget_ms_shown),
          static_cast<double>(result.frame_headroom_ms_shown));
      ImGui::ProgressBar(
          result.frame_budget_ms_shown <= 0.0f
              ? 0.0f
              : detail::clamp01(edit.frame_time_ms /
                                result.frame_budget_ms_shown),
          ImVec2(320.0f, 0.0f), bar_label);
      edited |= detail::slider_float(
          "Render scale", &edit.render_scale,
          xr70::kMinRenderScale, xr70::kMaxRenderScale, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float("IPD (mm)", &edit.ipd_mm,
                                     xr70::kMinIpdMm,
                                     xr70::kMaxIpdMm, "%.3g");
      const float fov_floor =
          panel->foveation.level == xr70::FoveatedLevel::Off
              ? xr70::kMinFovDeg
              : std::max(xr70::kMinFovDeg,
                         panel->foveation.outer_radius_deg *
                             2.0f);
      edited |= detail::slider_float("FOV (deg)", &edit.fov_deg,
                                     fov_floor, xr70::kMaxFovDeg,
                                     "%.3g");
      ImGui::SameLine();
      ImGui::TextDisabled("%.3g px/deg, %llu eye pixels",
                          static_cast<double>(
                              result.pixels_per_degree_shown),
                          static_cast<unsigned long long>(
                              xr70::total_eye_pixels(edit)));
      edited |= detail::slider_int(
          "Per-eye width (px)", &edit.per_eye_width_px,
          xr70::kMinEyePx, xr70::kMaxEyePx);
      ImGui::SameLine();
      edited |= detail::slider_int(
          "Per-eye height (px)", &edit.per_eye_height_px,
          xr70::kMinEyePx, xr70::kMaxEyePx);
      edited |= ImGui::Checkbox("Reprojection allowed",
                                &edit.reprojection_allowed);
      if (edited)
        state->last_error = xr70::set_display(panel, edit);
      ++result.groups_shown;
      ++result.draw.rows_shown;
    }
    // Foveation; radii stay ordered inside half the
    // FOV, density is capped by level.
    {
      xr70::FoveationSettings edit = panel->foveation;
      bool edited = false;
      const auto density_cap = [](xr70::FoveatedLevel level) {
        return level == xr70::FoveatedLevel::Low
                   ? 0.75f
                   : (level == xr70::FoveatedLevel::Medium
                          ? 0.5f
                          : 0.3f);
      };
      ImGui::TextDisabled("Foveation:");
      static const char* const kLevelNames[] = {
          "off", "low", "medium", "high"};
      int level_index = static_cast<int>(edit.level);
      if (detail::combo_index("Foveated level", &level_index,
                              kLevelNames, 4)) {
        edit.level =
            static_cast<xr70::FoveatedLevel>(level_index);
        if (edit.level == xr70::FoveatedLevel::Off) {
          edit.inner_radius_deg = 0.0f;
          edit.outer_radius_deg = 0.0f;
          edit.peripheral_density = 0.0f;
          edit.eye_tracked = false;
        } else {
          if (edit.inner_radius_deg <= 0.0f) {
            edit.inner_radius_deg = 12.0f;
            edit.outer_radius_deg = 32.0f;
            edit.eye_tracked = true;
          }
          edit.peripheral_density =
              std::clamp(edit.peripheral_density <= 0.0f
                             ? 0.35f
                             : edit.peripheral_density,
                         0.05f, density_cap(edit.level));
        }
        edited = true;
      }
      ImGui::SameLine();
      const bool foveation_off =
          edit.level == xr70::FoveatedLevel::Off;
      const float half_fov = panel->display.fov_deg * 0.5f;
      edited |= detail::slider_float(
          "Inner radius (deg)", &edit.inner_radius_deg,
          foveation_off ? 0.0f : 1.0f,
          foveation_off ? 0.0f
                        : std::max(1.0f,
                                   edit.outer_radius_deg - 1.0f),
          "%.3g");
      edited |= detail::slider_float(
          "Outer radius (deg)", &edit.outer_radius_deg,
          foveation_off ? 0.0f : edit.inner_radius_deg + 1.0f,
          foveation_off ? 0.0f : half_fov, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Peripheral density", &edit.peripheral_density,
          foveation_off ? 0.0f : 0.05f,
          foveation_off ? 0.0f : density_cap(edit.level), "%.3g");
      edited |= ImGui::Checkbox("Eye tracked", &edit.eye_tracked);
      if (edited)
        state->last_error = xr70::set_foveation(panel, edit);
      ++result.groups_shown;
      ++result.draw.rows_shown;
    }
    // Guardian; params follow the switch, warning
    // stays inside the radius.
    {
      xr70::GuardianSettings edit = panel->guardian;
      bool edited = false;
      ImGui::TextDisabled("Guardian:");
      if (ImGui::Checkbox("Guardian enabled", &edit.enabled)) {
        if (!edit.enabled) {
          edit.radius_m = 0.0f;
          edit.warning_distance_m = 0.0f;
        } else {
          edit.radius_m = 1.8f;
          edit.warning_distance_m = 0.3f;
        }
        edited = true;
      }
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Guardian radius (m)", &edit.radius_m,
          edit.enabled ? xr70::kMinGuardianRadiusM : 0.0f,
          edit.enabled ? xr70::kMaxGuardianRadiusM : 0.0f, "%.3g");
      edited |= detail::slider_float(
          "Warning distance (m)", &edit.warning_distance_m,
          edit.enabled ? 0.05f : 0.0f,
          edit.enabled
              ? std::max(0.05f, edit.radius_m - 0.01f)
              : 0.0f,
          "%.3g");
      if (edited)
        state->last_error = xr70::set_guardian(panel, edit);
      ++result.groups_shown;
      ++result.draw.rows_shown;
    }

    // Preview canvas: FOV disc, vignette inner
    // radius, foveation rings scaled by degrees.
    // Preview only, no headset is opened.
    ImGui::Separator();
    ImGui::TextUnformatted(
        "FOV canvas (authored radii, preview only)");
    {
      const float size = 300.0f;
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      const ImVec2 centre(origin.x + size * 0.5f,
                          origin.y + size * 0.5f);
      ImDrawList* draw = ImGui::GetWindowDrawList();
      draw->AddRectFilled(
          origin, ImVec2(origin.x + size, origin.y + size),
          IM_COL32(26, 28, 34, 255));
      const float half_fov =
          std::max(1.0f, panel->display.fov_deg * 0.5f);
      const float px_per_deg = (size * 0.5f - 8.0f) / half_fov;
      draw->AddCircleFilled(centre, half_fov * px_per_deg,
                            IM_COL32(40, 52, 68, 255));
      draw->AddCircle(centre, half_fov * px_per_deg,
                      IM_COL32(235, 240, 245, 255), 0, 2.0f);
      draw->AddText(ImVec2(origin.x + 6.0f, origin.y + 4.0f),
                    IM_COL32(235, 240, 245, 255), "fov");
      ++result.canvas_rings_shown;
      if (panel->comfort.vignette_mode !=
          xr70::VignetteMode::Off) {
        const float radius = panel->comfort.vignette_inner_radius *
                             half_fov * px_per_deg;
        draw->AddCircle(centre, radius,
                        IM_COL32(235, 120, 110, 255), 0, 2.0f);
        draw->AddText(
            ImVec2(centre.x + radius * 0.72f,
                   centre.y - radius * 0.72f),
            IM_COL32(235, 120, 110, 255), "vignette");
        ++result.canvas_rings_shown;
      }
      if (panel->foveation.level != xr70::FoveatedLevel::Off) {
        draw->AddCircle(
            centre,
            panel->foveation.outer_radius_deg * px_per_deg,
            IM_COL32(90, 190, 255, 255), 0, 2.0f);
        draw->AddText(
            ImVec2(centre.x +
                       panel->foveation.outer_radius_deg *
                           px_per_deg * 0.72f,
                   centre.y +
                       panel->foveation.outer_radius_deg *
                           px_per_deg * 0.72f),
            IM_COL32(90, 190, 255, 255), "foveation outer");
        draw->AddCircle(
            centre,
            panel->foveation.inner_radius_deg * px_per_deg,
            IM_COL32(90, 220, 140, 255), 0, 2.0f);
        draw->AddText(
            ImVec2(centre.x +
                       panel->foveation.inner_radius_deg *
                           px_per_deg * 0.72f,
                   centre.y -
                       panel->foveation.inner_radius_deg *
                           px_per_deg * 0.72f),
            IM_COL32(90, 220, 140, 255), "inner");
        result.canvas_rings_shown += 2;
      }
      draw->AddCircleFilled(centre, 3.0f,
                            IM_COL32(235, 240, 245, 255));
      ImGui::Dummy(ImVec2(size, size));
    }

    const xr70::XrReport report = xr70::report_xr(*panel);
    if (report.ok())
      ImGui::TextDisabled(
          "Report: %d Hz, budget %.3g ms, headroom "
          "%.3g ms, IPD %.3g mm, %.3g px/deg, %llu eye "
          "pixels, vignette %s, foveation %s; "
          "applied=false (report only)",
          report.refresh_hz,
          static_cast<double>(report.frame_budget_ms),
          static_cast<double>(report.frame_headroom_ms),
          static_cast<double>(report.ipd_mm),
          static_cast<double>(report.pixels_per_degree),
          static_cast<unsigned long long>(
              report.total_eye_pixels),
          report.vignette_active ? "active" : "off",
          report.foveation_active ? "active" : "off");
    if (ImGui::SmallButton("Start Session"))
      state->last_error = xr70::start_session(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        xr70::describe_panel(*panel).c_str());
  }
  ImGui::End();
  return result;
}

// ---- Cloud Save (cloud_save) -----------------------
struct CloudSaveState {
  std::string selected_slot;  // empty = none
  // Authored local-write fields; the timestamp stays
  // 0 until set, so a write without one is refused
  // by name rather than stamped invented.
  float write_size_mib = 1.0f;
  int write_timestamp_unix = 0;
  // Authored conflict-preview versions.
  int conflict_local_version = 1;
  int conflict_remote_version = 1;
  int next_id = 1;
  std::string last_error;
};

struct CloudSaveResult {
  DrawResult draw;  // rows = slots
  std::size_t slots_shown = 0;
  std::size_t written_shown = 0;
  std::size_t pending_shown = 0;
  std::size_t conflict_shown = 0;
  float quota_used_percent_shown = 0.0f;
  std::string resolution_shown;
  bool synced = false;  // nothing syncs here
  std::string validation_error;
};

inline CloudSaveResult draw_cloud_save(
    const char* window_title, CloudSaveState* state,
    cloudsave70::CloudSavePanel* panel) {
  CloudSaveResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels82NullRefused:cloud_save";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Cloud Save");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu slots, quota %.3g%% used; synced=false, "
        "real network/cloud NOT_VERIFIED)",
        panel->slots.size(),
        static_cast<double>(
            cloudsave70::quota_used_percent(*panel)));
    result.validation_error =
        cloudsave70::validate_panel(*panel);
    result.synced = panel->synced;
    result.quota_used_percent_shown =
        cloudsave70::quota_used_percent(*panel);
    detail::error_line(result.validation_error);

    // Quota (data-layer defaults until edited);
    // sliders are floored at authored usage so quota
    // cannot undercut written slots.
    {
      cloudsave70::QuotaSettings edit = panel->quota;
      bool edited = false;
      ImGui::TextDisabled(
          "Quota (data-layer defaults until edited):");
      float quota_mib =
          static_cast<float>(edit.quota_bytes) / 1048576.0f;
      const float quota_floor = std::max(
          static_cast<float>(edit.max_slot_bytes) / 1048576.0f,
          static_cast<float>(
              cloudsave70::quota_used_bytes(*panel)) /
              1048576.0f);
      if (detail::slider_float("Quota (MiB)", &quota_mib,
                               std::max(quota_floor, 0.0625f),
                               1048576.0f, "%.3g")) {
        edit.quota_bytes = static_cast<std::uint64_t>(
            quota_mib * 1048576.0f);
        edited = true;
      }
      ImGui::SameLine();
      float max_slot_mib =
          static_cast<float>(edit.max_slot_bytes) / 1048576.0f;
      std::uint64_t largest_slot = 0;
      for (const cloudsave70::SaveSlot& slot : panel->slots)
        largest_slot = std::max(largest_slot, slot.size_bytes);
      if (detail::slider_float(
              "Max slot size (MiB)", &max_slot_mib,
              std::max(0.0625f, static_cast<float>(largest_slot) /
                                    1048576.0f),
              static_cast<float>(edit.quota_bytes) / 1048576.0f,
              "%.3g")) {
        edit.max_slot_bytes = static_cast<std::uint64_t>(
            max_slot_mib * 1048576.0f);
        edited = true;
      }
      edited |= detail::slider_int(
          "Max slots", &edit.max_slots,
          std::max(1, static_cast<int>(panel->slots.size())),
          static_cast<int>(cloudsave70::kMaxSlots));
      ImGui::SameLine();
      edited |= detail::slider_int(
          "Retention versions", &edit.retention_versions, 1,
          cloudsave70::kMaxRetentionVersions);
      char bar_label[192];
      std::snprintf(
          bar_label, sizeof(bar_label),
          "quota used %llu / %llu bytes (%.3g%%), free %llu",
          static_cast<unsigned long long>(
              cloudsave70::quota_used_bytes(*panel)),
          static_cast<unsigned long long>(panel->quota.quota_bytes),
          static_cast<double>(result.quota_used_percent_shown),
          static_cast<unsigned long long>(
              cloudsave70::quota_free_bytes(*panel)));
      ImGui::ProgressBar(
          detail::clamp01(result.quota_used_percent_shown /
                          100.0f),
          ImVec2(320.0f, 0.0f), bar_label);
      if (edited)
        state->last_error = cloudsave70::set_quota(panel, edit);
    }
    // Sync settings; interval and key reference follow
    // their switches. The key reference is an authored
    // reference id only, never key material.
    {
      cloudsave70::SyncSettings edit = panel->sync;
      bool edited = false;
      ImGui::TextDisabled("Sync settings:");
      static const char* const kPolicyNames[] = {
          "last_write_wins", "keep_local", "keep_remote",
          "manual", "merge"};
      int policy_index = static_cast<int>(edit.policy);
      if (detail::combo_index("Conflict policy", &policy_index,
                              kPolicyNames, 5)) {
        edit.policy =
            static_cast<cloudsave70::ConflictPolicy>(policy_index);
        edited = true;
      }
      ImGui::SameLine();
      if (ImGui::Checkbox("Auto-sync", &edit.auto_sync)) {
        edit.sync_interval_sec =
            edit.auto_sync
                ? std::max(edit.sync_interval_sec,
                           cloudsave70::kMinSyncIntervalSec)
                : 0;
        if (edit.auto_sync && edit.sync_interval_sec == 0)
          edit.sync_interval_sec = 300;
        edited = true;
      }
      edited |= detail::slider_int(
          "Sync interval (s)", &edit.sync_interval_sec,
          edit.auto_sync ? cloudsave70::kMinSyncIntervalSec : 0,
          edit.auto_sync ? cloudsave70::kMaxSyncIntervalSec : 0);
      ImGui::SameLine();
      if (ImGui::Checkbox("Encryption enabled",
                          &edit.encryption_enabled)) {
        edit.key_ref =
            edit.encryption_enabled ? "key_ref_1" : "";
        edited = true;
      }
      ImGui::TextDisabled(
          "key reference: %s (reference id only, never "
          "key material)",
          edit.key_ref.empty() ? "(none)" : edit.key_ref.c_str());
      if (edited)
        state->last_error = cloudsave70::set_sync(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Save slots");
    if (panel->slots.empty())
      ImGui::TextDisabled(
          "No cloud save slots in this panel (empty "
          "document; add one below, none is invented)");
    for (const cloudsave70::SaveSlot& slot : panel->slots) {
      ImGui::PushID(slot.id.c_str());
      char label[768];
      std::snprintf(
          label, sizeof(label),
          "%s \"%s\" %s size %llu bytes version %llu "
          "updated %lld device %s state %s%s checksum "
          "%08x (sealed)",
          slot.id.c_str(), slot.display_name.c_str(),
          slot.empty() ? "empty" : "written",
          static_cast<unsigned long long>(slot.size_bytes),
          static_cast<unsigned long long>(slot.version),
          static_cast<long long>(slot.updated_at_unix),
          slot.device_id.empty() ? "(none)"
                                 : slot.device_id.c_str(),
          cloudsave70::sync_state_name(slot.state),
          slot.error_code.empty()
              ? ""
              : (std::string(" error ") + slot.error_code)
                    .c_str(),
          slot.checksum);
      if (ImGui::Selectable(label,
                            state->selected_slot == slot.id))
        state->selected_slot = slot.id;
      if (!slot.empty()) ++result.written_shown;
      if (slot.state == cloudsave70::SyncState::PendingUpload ||
          slot.state == cloudsave70::SyncState::PendingDownload)
        ++result.pending_shown;
      if (slot.state == cloudsave70::SyncState::Conflict)
        ++result.conflict_shown;
      ++result.slots_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Add Empty Slot")) {
      cloudsave70::SaveSlot slot;
      slot.id = detail::unique_id(
          "slot", &state->next_id,
          [&](const std::string& id) {
            return panel->find_slot(id) != nullptr;
          });
      slot.display_name = slot.id;
      cloudsave70::seal_slot(&slot);
      state->last_error = cloudsave70::add_slot(panel, slot);
      if (state->last_error.empty())
        state->selected_slot = slot.id;
    }
    const cloudsave70::SaveSlot* selected =
        panel->find_slot(state->selected_slot);
    if (selected != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Slot")) {
        state->last_error = cloudsave70::remove_slot(
            panel, state->selected_slot);
        if (state->last_error.empty())
          state->selected_slot.clear();
        selected = panel->find_slot(state->selected_slot);
      }
    }
    if (selected != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected slot: %s [%s]", selected->id.c_str(),
                  cloudsave70::sync_state_name(selected->state));
      detail::slider_float("Write size (MiB, authored)",
                           &state->write_size_mib, 0.0625f,
                           static_cast<float>(
                               panel->quota.max_slot_bytes) /
                               1048576.0f,
                           "%.3g");
      ImGui::SameLine();
      detail::slider_int("Write timestamp (unix, authored)",
                         &state->write_timestamp_unix, 0,
                         1000000000);
      if (ImGui::SmallButton("Write Slot (local authored)"))
        state->last_error = cloudsave70::write_slot(
            panel, state->selected_slot,
            static_cast<std::uint64_t>(state->write_size_mib *
                                       1048576.0f),
            state->write_timestamp_unix, "device_local");
      ImGui::SameLine();
      ImGui::TextDisabled(
          "(version bumps, lands in pending_upload; "
          "synced=false)");
      // Sync state machine moves; illegal transitions
      // and conflict under an automatic policy are
      // refused by name, document intact.
      ImGui::TextDisabled("Advance sync state:");
      const auto advance = [&](const char* label,
                               cloudsave70::SyncState to,
                               const char* error_code) {
        if (ImGui::SmallButton(label))
          state->last_error = cloudsave70::advance_state(
              panel, state->selected_slot, to, error_code);
        ImGui::SameLine();
      };
      advance("To Idle", cloudsave70::SyncState::Idle, "");
      advance("To Pending Upload",
              cloudsave70::SyncState::PendingUpload, "");
      advance("To Pending Download",
              cloudsave70::SyncState::PendingDownload, "");
      advance("To Syncing", cloudsave70::SyncState::Syncing, "");
      advance("To Conflict", cloudsave70::SyncState::Conflict,
              "");
      advance("To Error", cloudsave70::SyncState::Error,
              "sync_error");
      if (ImGui::SmallButton("To Offline"))
        state->last_error = cloudsave70::advance_state(
            panel, state->selected_slot,
            cloudsave70::SyncState::Offline, "");
    }

    // Conflict-resolution preview over authored
    // versions (same timestamp/device both sides, so
    // the version/policy rule is what shows).
    ImGui::Separator();
    detail::slider_int("Conflict local version (authored)",
                       &state->conflict_local_version, 0, 100);
    ImGui::SameLine();
    detail::slider_int("Conflict remote version (authored)",
                       &state->conflict_remote_version, 0, 100);
    {
      cloudsave70::ConflictInput input;
      input.local_version =
          static_cast<std::uint64_t>(state->conflict_local_version);
      input.remote_version = static_cast<std::uint64_t>(
          state->conflict_remote_version);
      input.local_device_id = "device_local";
      input.remote_device_id = "device_local";
      const cloudsave70::Resolution resolution =
          cloudsave70::resolve_conflict(panel->sync.policy, input);
      result.resolution_shown =
          cloudsave70::resolution_name(resolution);
      ImGui::TextDisabled(
          "resolution preview under %s: %s (pure "
          "function, nothing is synced)",
          cloudsave70::conflict_policy_name(panel->sync.policy),
          result.resolution_shown.c_str());
    }

    const cloudsave70::CloudSaveReport report =
        cloudsave70::report_cloudsave(*panel);
    if (report.ok())
      ImGui::TextDisabled(
          "Report: %zu slots (%zu written, %zu pending, "
          "%zu conflict), used %llu bytes (%.3g%%), "
          "free %llu; synced=false (report only)",
          report.slot_count, report.written_count,
          report.pending_count, report.conflict_count,
          static_cast<unsigned long long>(report.used_bytes),
          static_cast<double>(report.used_percent),
          static_cast<unsigned long long>(report.free_bytes));
    if (ImGui::SmallButton("Sync Now"))
      state->last_error = cloudsave70::sync_now(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        cloudsave70::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- Telemetry / Crash (telemetry) -----------------
struct TelemetryState {
  telemetry71::EventCategory selected_category =
      telemetry71::EventCategory::Session;
  std::string selected_event;  // empty = none
  int next_id = 1;
  std::string last_error;
};

struct TelemetryResult {
  DrawResult draw;  // rows = categories + events
  std::size_t categories_shown = 0;
  std::size_t enabled_categories_shown = 0;
  std::size_t effective_categories_shown = 0;
  std::size_t events_shown = 0;
  std::size_t sample_bars_shown = 0;
  bool opt_in_shown = false;
  bool collected = false;  // nothing is collected here
  bool uploaded = false;   // nothing is uploaded here
  std::string validation_error;
};

inline TelemetryResult draw_telemetry_crash(
    const char* window_title, TelemetryState* state,
    telemetry71::TelemetryPanel* panel) {
  TelemetryResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels82NullRefused:telemetry";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Telemetry / Crash");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu categories, %zu event schemas; "
        "collected=false, uploaded=false, real "
        "collection/upload NOT_VERIFIED)",
        panel->categories.size(), panel->events.size());
    result.validation_error =
        telemetry71::validate_panel(*panel);
    result.collected = panel->collected;
    result.uploaded = panel->uploaded;
    result.opt_in_shown = panel->consent.opt_in;
    detail::error_line(result.validation_error);

    // Consent is opt-in and defaults off; turning the
    // base opt-in off clears the dependent switches
    // with it, turning a dependent switch on without
    // its prerequisites is refused by name.
    {
      telemetry71::ConsentSettings edit = panel->consent;
      bool edited = false;
      ImGui::TextDisabled(
          "Consent (opt-in, defaults off; authoring "
          "policy only):");
      if (ImGui::Checkbox("Opt in", &edit.opt_in)) {
        if (!edit.opt_in) {
          edit.crash_reports_opt_in = false;
          edit.share_anonymous_id = false;
        }
        edited = true;
      }
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Crash reports opt in",
                                &edit.crash_reports_opt_in);
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Share anonymous id",
                                &edit.share_anonymous_id);
      if (edited)
        state->last_error = telemetry71::set_consent(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Event categories");
    if (panel->categories.empty())
      ImGui::TextDisabled(
          "No category rules in this panel (a "
          "category-less panel does not validate; add "
          "one below, none is invented)");
    for (const telemetry71::CategoryRule& rule :
         panel->categories) {
      ImGui::PushID(telemetry71::event_category_name(rule.category));
      char label[512];
      std::snprintf(
          label, sizeof(label),
          "%s %s sample rate %.3g retention %d days",
          telemetry71::event_category_name(rule.category),
          rule.enabled ? "enabled" : "disabled",
          static_cast<double>(rule.sample_rate),
          rule.retention_days);
      if (ImGui::Selectable(
              label, state->selected_category == rule.category))
        state->selected_category = rule.category;
      char bar_label[160];
      std::snprintf(bar_label, sizeof(bar_label),
                    "%s sample %.3g%s",
                    telemetry71::event_category_name(rule.category),
                    static_cast<double>(rule.sample_rate),
                    rule.enabled && !panel->consent.opt_in
                        ? " (not effective: opt_in=false)"
                        : "");
      ImGui::ProgressBar(detail::clamp01(rule.sample_rate),
                         ImVec2(320.0f, 0.0f), bar_label);
      ++result.sample_bars_shown;
      if (rule.enabled) {
        ++result.enabled_categories_shown;
        if (panel->consent.opt_in)
          ++result.effective_categories_shown;
      }
      ++result.categories_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    // Missing categories can be authored back as
    // disabled rules; present ones are edited below.
    {
      static const telemetry71::EventCategory kCategories[] = {
          telemetry71::EventCategory::Session,
          telemetry71::EventCategory::Gameplay,
          telemetry71::EventCategory::Performance,
          telemetry71::EventCategory::Editor,
          telemetry71::EventCategory::Error,
          telemetry71::EventCategory::Crash};
      bool any_missing = false;
      for (telemetry71::EventCategory category : kCategories) {
        if (panel->find_category(category) != nullptr) continue;
        any_missing = true;
        char button[96];
        std::snprintf(button, sizeof(button), "Add %s Category",
                      telemetry71::event_category_name(category));
        if (ImGui::SmallButton(button)) {
          telemetry71::CategoryRule rule;
          rule.category = category;
          state->last_error =
              telemetry71::set_category(panel, rule);
          if (state->last_error.empty())
            state->selected_category = category;
        }
        ImGui::SameLine();
      }
      if (any_missing) ImGui::NewLine();
    }
    const telemetry71::CategoryRule* selected_rule =
        panel->find_category(state->selected_category);
    if (selected_rule != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected category: %s",
                  telemetry71::event_category_name(
                      selected_rule->category));
      telemetry71::CategoryRule edit = *selected_rule;
      bool edited = false;
      if (ImGui::Checkbox("Category enabled", &edit.enabled)) {
        edit.sample_rate =
            edit.enabled
                ? (edit.category ==
                           telemetry71::EventCategory::Crash
                       ? 1.0f
                       : std::max(edit.sample_rate, 0.1f))
                : 0.0f;
        edited = true;
      }
      ImGui::SameLine();
      const bool crash_category =
          edit.category == telemetry71::EventCategory::Crash;
      edited |= detail::slider_float(
          "Sample rate", &edit.sample_rate,
          !edit.enabled ? 0.0f : (crash_category ? 1.0f : 0.01f),
          !edit.enabled ? 0.0f : 1.0f, "%.3g");
      edited |= detail::slider_int(
          "Retention (days)", &edit.retention_days,
          telemetry71::kMinRetentionDays,
          telemetry71::kMaxRetentionDays);
      ImGui::TextDisabled(
          "crash samples at rate 1 or not at all; "
          "disabling a category with event schemas or "
          "the crash spec is refused by name");
      if (edited)
        state->last_error = telemetry71::set_category(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Event schemas");
    if (panel->events.empty())
      ImGui::TextDisabled(
          "No event schemas in this panel (empty "
          "document; add one below, none is invented)");
    for (const telemetry71::EventSchema& event : panel->events) {
      ImGui::PushID(event.event_id.c_str());
      std::string keys;
      for (const std::string& key : event.property_keys) {
        if (!keys.empty()) keys += ",";
        keys += key;
      }
      char label[768];
      std::snprintf(label, sizeof(label), "%s [%s] keys %s",
                    event.event_id.c_str(),
                    telemetry71::event_category_name(
                        event.category),
                    keys.empty() ? "(none)" : keys.c_str());
      if (ImGui::Selectable(
              label, state->selected_event == event.event_id))
        state->selected_event = event.event_id;
      ++result.events_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Add Event Schema")) {
      // Authored under the first enabled category; with
      // none enabled the data layer refuses by name.
      telemetry71::EventSchema event;
      event.event_id = detail::unique_id(
          "event", &state->next_id,
          [&](const std::string& id) {
            return panel->find_event(id) != nullptr;
          });
      event.category = telemetry71::EventCategory::Gameplay;
      for (const telemetry71::CategoryRule& rule :
           panel->categories)
        if (rule.enabled) {
          event.category = rule.category;
          break;
        }
      event.property_keys = {"duration_sec"};
      state->last_error = telemetry71::add_event(panel, event);
      if (state->last_error.empty())
        state->selected_event = event.event_id;
    }
    if (panel->find_event(state->selected_event) != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Event Schema")) {
        state->last_error = telemetry71::remove_event(
            panel, state->selected_event);
        if (state->last_error.empty())
          state->selected_event.clear();
      }
    }
    ImGui::TextDisabled(
        "sensitive property keys (password/token/"
        "secret/key and friends) are refused by kind "
        "only at authoring time; nothing is stored");

    // Crash-report spec; screenshots have a control
    // only so the named refusal is reachable, the
    // document never stores one.
    {
      telemetry71::CrashReportSpec edit = panel->crash;
      bool edited = false;
      ImGui::Separator();
      ImGui::TextUnformatted("Crash report spec");
      if (ImGui::Checkbox("Crash reports enabled",
                          &edit.enabled)) {
        if (edit.enabled) {
          edit.include_stack_trace = true;
          edit.include_breadcrumbs = true;
          edit.include_system_info = true;
          if (edit.max_breadcrumbs == 0)
            edit.max_breadcrumbs = 50;
        } else {
          edit.include_stack_trace = false;
          edit.include_breadcrumbs = false;
          edit.include_system_info = false;
          edit.max_breadcrumbs = 0;
        }
        edited = true;
      }
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Include stack trace",
                                &edit.include_stack_trace);
      ImGui::SameLine();
      if (ImGui::Checkbox("Include breadcrumbs",
                          &edit.include_breadcrumbs)) {
        edit.max_breadcrumbs =
            edit.include_breadcrumbs
                ? std::max(edit.max_breadcrumbs, 50)
                : 0;
        edited = true;
      }
      edited |= ImGui::Checkbox("Include system info",
                                &edit.include_system_info);
      ImGui::SameLine();
      edited |= ImGui::Checkbox(
          "Include screenshots (refused)",
          &edit.include_screenshots);
      edited |= detail::slider_int(
          "Max breadcrumbs", &edit.max_breadcrumbs,
          edit.include_breadcrumbs ? 1 : 0,
          edit.include_breadcrumbs
              ? telemetry71::kMaxBreadcrumbs
              : 0);
      ImGui::SameLine();
      edited |= detail::slider_int(
          "Max stack frames", &edit.max_stack_frames, 1,
          telemetry71::kMaxStackFrames);
      if (edited)
        state->last_error =
            telemetry71::set_crash_spec(panel, edit);
    }
    // Queue budget (data-layer defaults until edited).
    {
      telemetry71::QueueSettings edit = panel->queue;
      bool edited = false;
      ImGui::TextDisabled("Queue budget:");
      edited |= detail::slider_int("Max queued events",
                                   &edit.max_events, 1, 100000);
      ImGui::SameLine();
      edited |= detail::slider_int("Max event bytes",
                                   &edit.max_event_bytes, 256,
                                   65536);
      edited |= detail::slider_int("Flush interval (s)",
                                   &edit.flush_interval_sec, 5,
                                   3600);
      if (edited)
        state->last_error = telemetry71::set_queue(panel, edit);
    }

    const telemetry71::TelemetryReport report =
        telemetry71::report_telemetry(*panel);
    if (report.ok())
      ImGui::TextDisabled(
          "Report: opt_in=%s, %zu categories (%zu "
          "enabled, %zu effective), %zu events, max "
          "retention %d days, crash spec %s; "
          "collected=false uploaded=false (report only)",
          report.opt_in ? "true" : "false",
          report.category_count, report.enabled_category_count,
          report.effective_category_count, report.event_count,
          report.max_retention_days,
          report.crash_enabled ? "enabled" : "disabled");
    if (ImGui::SmallButton("Record Event"))
      state->last_error =
          state->selected_event.empty()
              ? std::string(
                    "TelemetryCollectionRefused:no_event_"
                    "selected:collected=false:uploaded=false")
              : telemetry71::record_event(*panel,
                                          state->selected_event);
    ImGui::SameLine();
    if (ImGui::SmallButton("Capture Crash")) {
      telemetry71::CrashReportDraft draft;
      draft.crash_id = "crash_draft";
      draft.build_version = "authored";
      draft.exception_kind = "authored_draft";
      state->last_error =
          telemetry71::capture_crash(*panel, draft);
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Upload Reports"))
      state->last_error = telemetry71::upload_reports(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(all refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        telemetry71::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

}  // namespace wf::editor::panels82
