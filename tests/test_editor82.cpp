// Eighty-second cut B group: editor step 31 seventh
// batch of real ImGui panel rendering
// (editor_panels82) -- Achievements / Profile,
// Accessibility, Mobile Touch Layout, XR Comfort /
// Display, Cloud Save and Telemetry / Crash drawn
// from their data layers (achievement69,
// accessibility69, mobile70, xr70, cloudsave70,
// telemetry71) in a headless ImGui context: each
// panel submits real vertices/draw commands for real
// rows, edits through the data APIs change what is
// drawn, refusals are named and leave documents
// untouched, empty/default documents draw their
// named empty states, and the stub count drops from
// 31 to 25 (implemented 34 -> 40 of 65; none of the
// six was already implemented, checked against every
// earlier batch). Honest caliber kept: achievement
// persisted=false, accessibility/mobile/xr
// applied=false, cloud synced=false, telemetry
// collected=false uploaded=false with consent opt-in
// defaulting off. A3 stays unauthorized and no
// AiPolicy is widened. Shown-vs-visible assertion
// via window75. Own main, single TU. The VM has no
// DISPLAY: real-window GUI rendering and real clicks
// NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party/imgui
//   -O0 -Wall -Wextra -Wpedantic tests/test_editor82.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
//   src/editor/id.cpp -o ~/.cache/wf82/t82editor
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_panels82.h"

namespace {
int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool contains(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}
bool near(double a, double b) {
  return std::fabs(a - b) < 1e-4;
}

namespace reg = wf::editor::registry73;
namespace win = wf::editor::window75;
namespace p76 = wf::editor::panels76;
namespace p77 = wf::editor::panels77;
namespace p78 = wf::editor::panels78;
namespace p79 = wf::editor::panels79;
namespace p80 = wf::editor::panels80;
namespace p81 = wf::editor::panels81;
namespace p82 = wf::editor::panels82;
namespace ach69 = wf::editor::achievement69;
namespace acc69 = wf::editor::accessibility69;
namespace mob70 = wf::editor::mobile70;
namespace xr70 = wf::editor::xr70;
namespace clo70 = wf::editor::cloudsave70;
namespace tel71 = wf::editor::telemetry71;

template <typename Draw>
p82::FrameStats frame(Draw&& draw) {
  ImGuiIO& io = ImGui::GetIO();
  io.DeltaTime = 1.0f / 60.0f;
  ImGui::NewFrame();
  ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(760.0f, 640.0f),
                           ImGuiCond_Always);
  draw();
  ImGui::Render();
  return p82::collect_frame_stats();
}

std::string title_of(const reg::PanelRegistry& registry,
                     const char* panel_id) {
  const reg::PanelEntry* entry =
      reg::find_panel(registry, panel_id);
  return entry ? win::window_title(*entry) : "";
}

void test_registry_counts() {
  const reg::PanelRegistry registry =
      reg::default_registry();
  check(!p82::kRealWindowVerified,
        "panels82 caliber flag false");
  check(!p82::kA3OnlineAuthorized && !p82::kAiPolicyWidened,
        "A3 unauthorized, AiPolicy not widened");
  check(p82::kRenderedCount == 6,
        "six newly rendered stub panels");
  check(p76::kImplementedTotal == 10 &&
            p77::kImplementedTotal == 15 &&
            p78::kImplementedTotal == 20 &&
            p79::kImplementedTotal == 25 &&
            p80::kImplementedTotal == 30 &&
            p81::kImplementedTotal == 34,
        "earlier batch totals unchanged");
  check(p82::kImplementedTotal == 40,
        "implemented total 34+6=40");
  check(registry.panels.size() == 65, "registry 65 panels");
  check(p82::validate_rendered(registry).empty(),
        "rendered ids exist, no earlier-batch collision");
  check(p82::stub_remaining_count(registry) == 25,
        "stub remaining 65-40=25");
  check(p81::stub_remaining_count(registry) == 31,
        "panels81 stub count still 31 on its own caliber");
  const char* expected_ids[6] = {"achievement", "accessibility",
                                 "mobile",      "xr",
                                 "cloud_save",  "telemetry"};
  const char* expected_names[6] = {
      "Achievements / Profile", "Accessibility",
      "Mobile Touch Layout",    "XR Comfort / Display",
      "Cloud Save",             "Telemetry / Crash"};
  for (int i = 0; i < 6; ++i) {
    check(std::strcmp(p82::kRenderedPanels[i].panel_id,
                      expected_ids[i]) == 0,
          "rendered panel id matches registry batch");
    check(std::strcmp(p82::kRenderedPanels[i].panel_name,
                      expected_names[i]) == 0,
          "panel name");
    check(p82::is_rendered82(expected_ids[i]),
          "rendered id recognised");
    check(!p81::is_rendered_any(expected_ids[i]),
          "rendered id was a stub before this batch");
    const reg::PanelEntry* entry =
        reg::find_panel(registry, expected_ids[i]);
    check(entry != nullptr &&
              std::strcmp(entry->header_file.c_str(),
                          p82::kRenderedPanels[i]
                              .data_header) == 0,
          "data header matches registry entry");
    check(contains(title_of(registry, expected_ids[i]),
                   (std::string("###") + expected_ids[i])
                       .c_str()),
          "window title keeps dock-seed panel id");
  }
  check(!p82::is_rendered82("profiler") &&
            !p82::is_rendered_any("profiler") &&
            !p82::is_rendered_any("hot_reload") &&
            !p82::is_rendered_any("mod") &&
            !p82::is_rendered_any("adnl"),
        "profiler/hot_reload/mod/adnl still stubs");
  check(p82::is_rendered_any("outliner_drag") &&
            p82::is_rendered_any("script_vm") &&
            p82::is_rendered_any("terrain") &&
            p82::is_rendered_any("achievement") &&
            p82::is_rendered_any("telemetry"),
        "rendered-any spans all batches");

  win::PanelVisibility visibility =
      win::default_visibility();
  check(p82::rendered_visible(registry, visibility).empty(),
        "default visible renders none of the six");
  check(p82::stub_panels82(registry, visibility).empty(),
        "default visible shows no stubs");
  for (const p82::RenderedPanel& panel :
       p82::kRenderedPanels)
    check(win::set_visible(registry, &visibility,
                           panel.panel_id, true)
              .empty(),
          "open rendered panel");
  check(win::set_visible(registry, &visibility, "profiler",
                         true)
            .empty(),
        "open profiler stub");
  check(win::visible_count(visibility) == 12,
        "visible 5+6+1=12");
  check(p81::stub_panels81(registry, visibility).size() == 7,
        "panels81 stub set counts six plus profiler");
  check(p82::stub_panels82(registry, visibility).size() == 1,
        "panels82 stub set drops to profiler only");
  check(p82::stub_panels82(registry, visibility)[0]
                .panel_id == "profiler",
        "remaining shown stub is profiler");
  check(p82::rendered_visible(registry, visibility).size() ==
            6,
        "six rendered panels visible");
  const std::string description =
      p82::describe_panels82(registry, visibility);
  check(contains(description, "panels=65") &&
            contains(description, "implemented=40") &&
            contains(description, "rendered82=6") &&
            contains(description, "stubs_remaining=25") &&
            contains(description, "stubs_shown=1") &&
            contains(description, "rendered_shown=6") &&
            contains(description, "window_open=false") &&
            contains(description, "real_window=NOT_VERIFIED"),
        "describe line plain caliber");
  const win::VisibilityCheck shown = win::check_shown_panels(
      registry, visibility, visibility.visible_ids);
  check(shown.ok() && shown.expected_visible == 12 &&
            shown.shown == 12,
        "shown equals visible");
}

ach69::AchievementPanel sample_achievement() {
  ach69::AchievementPanel panel;
  ach69::AchievementDef first;
  first.id = "first_steps";
  first.target_count = 10;
  first.points = 10;
  first.reward_ref = "badge_first";
  check(ach69::add_definition(&panel, first).empty(),
        "add first_steps definition");
  ach69::AchievementDef secret;
  secret.id = "secret";
  secret.hidden = true;
  check(ach69::add_definition(&panel, secret).empty(),
        "add hidden definition");
  ach69::AchievementDef veteran;
  veteran.id = "veteran";
  veteran.target_count = 5;
  veteran.prerequisite_id = "first_steps";
  check(ach69::add_definition(&panel, veteran).empty(),
        "add prerequisite definition");
  ach69::ProfileSlot slot;
  slot.id = "profile_a";
  slot.display_name = "Profile A";
  check(ach69::add_slot(&panel, slot).empty(),
        "add profile slot");
  check(ach69::advance_progress(&panel, "profile_a",
                                "first_steps", 3, 0)
            .empty(),
        "advance first_steps in progress");
  check(ach69::advance_progress(&panel, "profile_a", "secret",
                                1, 1766707200)
            .empty(),
        "unlock secret with authored timestamp");
  return panel;
}

void test_achievement(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "achievement");
  ach69::AchievementPanel panel = sample_achievement();
  p82::AchievementState state;
  state.selected_definition = "first_steps";
  state.selected_slot = "profile_a";
  p82::AchievementResult result;
  const p82::FrameStats stats = frame([&] {
    result = p82::draw_achievements_profile(title.c_str(),
                                            &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "achievement window visible");
  check(result.definitions_shown == 3 &&
            result.slots_shown == 1 &&
            result.progress_shown == 2 &&
            result.draw.rows_shown == 6,
        "definition, slot and progress rows");
  check(result.hidden_shown == 1 && result.unlocked_shown == 1 &&
            result.slot_bars_shown == 1,
        "hidden, unlocked and slot bar counted");
  check(!result.persisted, "persisted=false caliber");
  check(result.validation_error.empty(),
        "achievement validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "achievement submits geometry");
  const ach69::AchievementReport report =
      ach69::report_achievements(panel);
  check(report.ok() && report.definition_count == 3 &&
            report.hidden_count == 1 &&
            report.slot_count == 1 &&
            report.total_points == 10 && !report.persisted &&
            report.slot_percents.size() == 1 &&
            near(report.slot_percents[0], 100.0 / 3.0),
        "achievement report from data layer");

  check(ach69::advance_progress(&panel, "profile_a",
                                "first_steps", 1, 0)
                .empty() &&
            panel.find_slot("profile_a")
                    ->find_progress("first_steps")
                    ->current_count == 4,
        "valid progress edit applies");
  const ach69::AchievementPanel before = panel;
  check(contains(ach69::add_definition(&panel,
                                       panel.definitions[0]),
                 "AchievementIdDuplicate") &&
            panel == before,
        "duplicate definition refused by name, intact");
  ach69::AchievementDef points_only;
  points_only.id = "points_only";
  points_only.points = 50;
  check(contains(ach69::add_definition(&panel, points_only),
                 "AchievementPointsWithoutReward") &&
            panel == before,
        "points without reward refused by name, intact");
  check(contains(ach69::advance_progress(&panel, "profile_a",
                                         "veteran", 1, 0),
                 "AchievementProgressBehindPrerequisite") &&
            panel == before,
        "progress behind prerequisite refused by name");
  check(contains(ach69::advance_progress(&panel, "profile_a",
                                         "first_steps", 100, 0),
                 "AchievementProgressOverTarget") &&
            panel == before,
        "progress over target refused by name");
  check(contains(ach69::advance_progress(
                     &panel, "profile_a", "secret", 1, 1766707200),
                 "AchievementAdvanceAfterUnlock") &&
            panel == before,
        "advance after unlock refused, unlocked terminal");
  check(contains(ach69::persist(panel),
                 "AchievementPersistRefused") &&
            contains(ach69::persist(panel), "persisted=false"),
        "persist refused by name");
  frame([&] {
    result = p82::draw_achievements_profile(title.c_str(),
                                            &state, &panel);
  });
  check(result.draw.rows_shown == 6,
        "rows unchanged after refusals");

  ach69::ProfileSlot extra;
  extra.id = "profile_b";
  extra.display_name = "Profile B";
  check(ach69::add_slot(&panel, extra).empty(),
        "add second profile slot");
  frame([&] {
    result = p82::draw_achievements_profile(title.c_str(),
                                            &state, &panel);
  });
  check(result.slots_shown == 2 && result.slot_bars_shown == 2,
        "two slots after add");

  ach69::AchievementPanel empty;
  const p82::FrameStats empty_stats = frame([&] {
    result = p82::draw_achievements_profile(title.c_str(),
                                            &state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            empty_stats.vertices > 100,
        "empty achievement draws named empty states");
  p82::AchievementResult null_result =
      p82::draw_achievements_profile(title.c_str(), nullptr,
                                     &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "achievement null state refused by name");
}

acc69::AccessibilityPanel sample_accessibility() {
  acc69::AccessibilityPanel panel;
  acc69::AccessibilitySettings settings;
  settings.color_vision_mode =
      acc69::ColorVisionMode::Deuteranopia;
  settings.color_vision_strength = 0.8f;
  settings.high_contrast = true;
  settings.contrast_ratio_target = 7.0f;
  settings.ui_text_scale = 1.25f;
  settings.subtitle_text_scale = 1.5f;
  settings.reduce_motion = true;
  settings.motion_intensity = 0.2f;
  settings.screen_shake_scale = 0.0f;
  settings.flash_reduction = true;
  settings.flash_intensity = 0.2f;
  settings.subtitles_enabled = true;
  settings.subtitle_background_opacity = 0.8f;
  settings.subtitle_max_lines = 3;
  check(acc69::set_settings(&panel, settings).empty(),
        "set accessibility settings");
  acc69::InputBinding jump;
  jump.action_id = "jump";
  jump.primary_key = "space";
  check(acc69::add_binding(&panel, jump).empty(),
        "add jump binding");
  acc69::InputBinding confirm;
  confirm.action_id = "confirm";
  confirm.primary_key = "space";
  confirm.context = acc69::BindingContext::Menu;
  check(acc69::add_binding(&panel, confirm).empty(),
        "same key in disjoint menu context is legal");
  acc69::InputBinding forward;
  forward.action_id = "move_forward";
  forward.primary_key = "key_w";
  forward.secondary_key = "key_up";
  check(acc69::add_binding(&panel, forward).empty(),
        "add move_forward binding");
  return panel;
}

void test_accessibility(const reg::PanelRegistry& registry) {
  const std::string title =
      title_of(registry, "accessibility");
  acc69::AccessibilityPanel panel = sample_accessibility();
  p82::AccessibilityState state;
  state.selected_action = "jump";
  p82::AccessibilityResult result;
  const p82::FrameStats stats = frame([&] {
    result =
        p82::draw_accessibility(title.c_str(), &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "accessibility window visible");
  check(result.bindings_shown == 3 &&
            result.draw.rows_shown == 3,
        "binding rows");
  check(result.preview_bars_shown == 3 &&
            result.contrast_aa_shown &&
            result.contrast_aaa_shown &&
            near(result.effective_ui_font_px_shown, 20.0),
        "contrast AA/AAA and effective font preview");
  check(!result.applied, "applied=false caliber");
  check(result.validation_error.empty(),
        "accessibility validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "accessibility submits geometry");
  const acc69::AccessibilityReport report =
      acc69::report_accessibility(panel);
  check(report.ok() &&
            report.color_vision_mode == "deuteranopia" &&
            report.contrast_meets_aa &&
            report.contrast_meets_aaa &&
            report.binding_count == 3 &&
            report.key_conflicts == 0 && !report.applied,
        "accessibility report from data layer");

  acc69::AccessibilitySettings edit = panel.settings;
  edit.ui_text_scale = 1.5f;
  check(acc69::set_settings(&panel, edit).empty() &&
            near(acc69::effective_ui_font_px(panel.settings,
                                             16.0f),
                 24.0),
        "valid settings edit applies");
  const acc69::AccessibilityPanel before = panel;
  acc69::InputBinding conflict;
  conflict.action_id = "dodge";
  conflict.primary_key = "space";
  check(contains(acc69::add_binding(&panel, conflict),
                 "AccessibilityBindingKeyConflict") &&
            panel == before,
        "key conflict refused by name, panel intact");
  acc69::InputBinding reserved;
  reserved.action_id = "pause_game";
  reserved.primary_key = "escape";
  check(contains(acc69::add_binding(&panel, reserved),
                 "AccessibilityBindingKeyReserved") &&
            panel == before,
        "reserved key refused by name");
  acc69::AccessibilitySettings shake = panel.settings;
  shake.screen_shake_scale = 0.5f;
  check(contains(acc69::set_settings(&panel, shake),
                 "AccessibilityReduceMotionWithScreenShake") &&
            panel == before,
        "reduce-motion with shake refused by name");
  check(contains(acc69::apply(panel),
                 "AccessibilityApplyRefused") &&
            contains(acc69::apply(panel), "applied=false"),
        "apply refused by name");
  frame([&] {
    result =
        p82::draw_accessibility(title.c_str(), &state, &panel);
  });
  check(result.draw.rows_shown == 3,
        "rows unchanged after refusals");

  acc69::InputBinding extra;
  extra.action_id = "interact";
  extra.primary_key = "key_e";
  check(acc69::add_binding(&panel, extra).empty(),
        "add fourth binding");
  frame([&] {
    result =
        p82::draw_accessibility(title.c_str(), &state, &panel);
  });
  check(result.bindings_shown == 4, "four bindings after add");

  acc69::AccessibilityPanel empty;
  const p82::FrameStats empty_stats = frame([&] {
    result =
        p82::draw_accessibility(title.c_str(), &state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            result.contrast_aa_shown &&
            !result.contrast_aaa_shown &&
            empty_stats.vertices > 100,
        "empty accessibility draws named empty state with "
        "default settings (AA met, AAA not)");
  p82::AccessibilityResult null_result =
      p82::draw_accessibility(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "accessibility null state refused by name");
}

void test_mobile(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "mobile");
  mob70::MobilePanel panel = mob70::default_panel();
  p82::MobileState state;
  state.selected_control = "move_stick";
  p82::MobileResult result;
  const p82::FrameStats stats = frame([&] {
    result = p82::draw_mobile_touch_layout(title.c_str(),
                                           &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "mobile window visible");
  check(result.controls_shown == 4 &&
            result.draw.rows_shown == 4 &&
            result.enabled_shown == 4 &&
            result.joysticks_shown == 1,
        "touch control rows");
  check(result.canvas_controls_shown == 4 &&
            result.notch_avoided_shown,
        "layout canvas controls and notch avoided");
  check(!result.applied, "applied=false caliber");
  check(result.validation_error.empty(),
        "mobile validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "mobile submits geometry");
  const mob70::MobileReport report =
      mob70::report_mobile(panel);
  check(report.ok() && report.landscape &&
            report.control_count == 4 &&
            report.joystick_count == 1 &&
            report.overlap_pairs == 0 && !report.applied,
        "mobile report from data layer");

  mob70::TouchSettings touch = panel.touch;
  touch.multi_touch_points = 6;
  check(mob70::set_touch(&panel, touch).empty() &&
            panel.touch.multi_touch_points == 6,
        "valid touch edit applies");
  const mob70::MobilePanel before = panel;
  mob70::TouchControl overlap = *panel.find_control("jump_button");
  overlap.id = "overlap_button";
  check(contains(mob70::add_control(&panel, overlap),
                 "MobileControlOverlap") &&
            panel == before,
        "overlapping control refused by name, intact");
  mob70::TouchControl outside;
  outside.id = "outside_button";
  outside.x = 0.0f;
  outside.y = 0.0f;
  outside.anchor = mob70::Anchor::TopLeft;
  check(contains(mob70::add_control(&panel, outside),
                 "MobileControlOutsideSafeArea") &&
            panel == before,
        "control outside safe area refused by name");
  mob70::SafeInsets insets = panel.insets;
  insets.left_px = 10.0f;
  check(contains(mob70::set_insets(&panel, insets),
                 "MobileNotchNotAvoided") &&
            panel == before,
        "inset below notch depth+clearance refused");
  check(contains(mob70::apply_layout(panel),
                 "MobileApplyRefused") &&
            contains(mob70::apply_layout(panel),
                     "applied=false"),
        "apply_layout refused by name");
  frame([&] {
    result = p82::draw_mobile_touch_layout(title.c_str(),
                                           &state, &panel);
  });
  check(result.draw.rows_shown == 4,
        "rows unchanged after refusals");

  mob70::TouchControl extra;
  extra.id = "map_button";
  extra.x = 0.06f;
  extra.y = 0.06f;
  extra.anchor = mob70::Anchor::TopLeft;
  check(mob70::add_control(&panel, extra).empty(),
        "add fifth control");
  frame([&] {
    result = p82::draw_mobile_touch_layout(title.c_str(),
                                           &state, &panel);
  });
  check(result.controls_shown == 5 &&
            result.canvas_controls_shown == 5,
        "five controls after add");

  mob70::MobilePanel empty;
  const p82::FrameStats empty_stats = frame([&] {
    result = p82::draw_mobile_touch_layout(title.c_str(),
                                           &state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            result.canvas_controls_shown == 0 &&
            result.validation_error.empty() &&
            empty_stats.vertices > 100,
        "empty mobile draws named empty state over "
        "default settings");
  p82::MobileResult null_result =
      p82::draw_mobile_touch_layout(title.c_str(), nullptr,
                                    &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "mobile null state refused by name");
}

void test_xr(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "xr");
  xr70::XrPanel panel;
  p82::XrState state;
  p82::XrResult result;
  const p82::FrameStats stats = frame([&] {
    result =
        p82::draw_xr_comfort_display(title.c_str(), &state,
                                     &panel);
  });
  check(result.draw.visible && result.draw.open,
        "xr window visible");
  check(result.groups_shown == 4 &&
            result.draw.rows_shown == 4,
        "comfort/display/foveation/guardian groups");
  check(result.canvas_rings_shown == 4,
        "fov, vignette and foveation rings on canvas");
  check(near(result.frame_budget_ms_shown, 1000.0 / 90.0) &&
            near(result.frame_headroom_ms_shown,
                 1000.0 / 90.0 - 9.0) &&
            near(result.pixels_per_degree_shown, 18.32),
        "frame budget, headroom and pixels per degree");
  check(!result.applied, "applied=false caliber");
  check(result.validation_error.empty(),
        "xr validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "xr submits geometry");
  const xr70::XrReport report = xr70::report_xr(panel);
  check(report.ok() && report.refresh_hz == 90 &&
            report.vignette_active &&
            report.foveation_active && !report.applied,
        "xr report from data layer");

  const xr70::XrPanel before = panel;
  xr70::DisplaySettings bad_refresh = panel.display;
  bad_refresh.refresh_hz = 60;
  check(contains(xr70::set_display(&panel, bad_refresh),
                 "XrRefreshRateNotSupported") &&
            panel == before,
        "unsupported refresh refused by name, intact");
  xr70::DisplaySettings over_budget = panel.display;
  over_budget.frame_time_ms = 20.0f;
  check(contains(xr70::set_display(&panel, over_budget),
                 "XrFrameBudgetExceeded") &&
            panel == before,
        "frame time over budget refused by name");
  xr70::ComfortSettings seated = panel.comfort;
  seated.seated = true;
  seated.eye_height_m = 1.4f;
  seated.locomotion = xr70::LocomotionMode::RoomScaleOnly;
  check(contains(xr70::set_comfort(&panel, seated),
                 "XrSeatedWithRoomScaleLocomotion") &&
            panel == before,
        "seated room-scale refused by name");
  xr70::ComfortSettings snap = panel.comfort;
  snap.snap_angle_deg = 20.0f;
  check(contains(xr70::set_comfort(&panel, snap),
                 "XrSnapAngleNotAllowed") &&
            panel == before,
        "snap angle outside allowed set refused");
  check(contains(xr70::start_session(panel),
                 "XrSessionRefused") &&
            contains(xr70::start_session(panel),
                     "applied=false"),
        "start_session refused by name");
  frame([&] {
    result =
        p82::draw_xr_comfort_display(title.c_str(), &state,
                                     &panel);
  });
  check(result.draw.rows_shown == 4 &&
            result.canvas_rings_shown == 4,
        "groups and rings unchanged after refusals");

  xr70::DisplaySettings display = panel.display;
  display.refresh_hz = 120;
  display.frame_time_ms = 8.0f;
  check(xr70::set_display(&panel, display).empty() &&
            panel.display.refresh_hz == 120,
        "valid display edit applies");
  frame([&] {
    result =
        p82::draw_xr_comfort_display(title.c_str(), &state,
                                     &panel);
  });
  check(near(result.frame_budget_ms_shown, 1000.0 / 120.0),
        "budget follows authored refresh rate");

  xr70::XrPanel bare;
  xr70::ComfortSettings comfort = bare.comfort;
  comfort.vignette_mode = xr70::VignetteMode::Off;
  comfort.vignette_strength = 0.0f;
  comfort.vignette_inner_radius = 0.0f;
  check(xr70::set_comfort(&bare, comfort).empty(),
        "vignette off with cleared params");
  xr70::FoveationSettings foveation = bare.foveation;
  foveation.level = xr70::FoveatedLevel::Off;
  foveation.inner_radius_deg = 0.0f;
  foveation.outer_radius_deg = 0.0f;
  foveation.peripheral_density = 0.0f;
  foveation.eye_tracked = false;
  check(xr70::set_foveation(&bare, foveation).empty(),
        "foveation off with cleared params");
  const p82::FrameStats bare_stats = frame([&] {
    result =
        p82::draw_xr_comfort_display(title.c_str(), &state,
                                     &bare);
  });
  check(result.canvas_rings_shown == 1 &&
            bare_stats.vertices > 100,
        "vignette/foveation off draws fov ring only");
  p82::XrResult null_result =
      p82::draw_xr_comfort_display(title.c_str(), nullptr,
                                   &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "xr null state refused by name");
}

clo70::CloudSavePanel sample_cloud() {
  clo70::CloudSavePanel panel;
  clo70::SaveSlot main_slot;
  main_slot.id = "slot_main";
  main_slot.display_name = "Main save";
  clo70::seal_slot(&main_slot);
  check(clo70::add_slot(&panel, main_slot).empty(),
        "add main slot");
  check(clo70::write_slot(&panel, "slot_main", 2097152,
                          1766707200, "device_a")
            .empty(),
        "write main slot pending upload");
  clo70::SaveSlot empty_slot;
  empty_slot.id = "slot_empty";
  empty_slot.display_name = "Empty slot";
  clo70::seal_slot(&empty_slot);
  check(clo70::add_slot(&panel, empty_slot).empty(),
        "add empty slot");
  clo70::SaveSlot remote;
  remote.id = "slot_remote";
  remote.display_name = "Remote save";
  clo70::seal_slot(&remote);
  check(clo70::add_slot(&panel, remote).empty(),
        "add remote slot");
  check(clo70::write_slot(&panel, "slot_remote", 1048576,
                          1766707200, "device_b")
            .empty(),
        "write remote slot");
  check(clo70::advance_state(&panel, "slot_remote",
                             clo70::SyncState::Syncing, "")
            .empty(),
        "remote slot syncing");
  check(clo70::advance_state(&panel, "slot_remote",
                             clo70::SyncState::Idle, "")
            .empty(),
        "remote slot back to idle");
  return panel;
}

void test_cloud(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "cloud_save");
  clo70::CloudSavePanel panel = sample_cloud();
  p82::CloudSaveState state;
  state.selected_slot = "slot_main";
  p82::CloudSaveResult result;
  const p82::FrameStats stats = frame([&] {
    result = p82::draw_cloud_save(title.c_str(), &state,
                                  &panel);
  });
  check(result.draw.visible && result.draw.open,
        "cloud save window visible");
  check(result.slots_shown == 3 &&
            result.draw.rows_shown == 3 &&
            result.written_shown == 2 &&
            result.pending_shown == 1 &&
            result.conflict_shown == 0,
        "slot rows with written/pending counts");
  check(near(result.quota_used_percent_shown,
             100.0 * 3145728.0 / 104857600.0),
        "quota used percent from authored slots");
  check(result.resolution_shown == "no_conflict",
        "conflict preview no_conflict at equal versions");
  check(!result.synced, "synced=false caliber");
  check(result.validation_error.empty(),
        "cloud save validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "cloud save submits geometry");
  const clo70::CloudSaveReport report =
      clo70::report_cloudsave(panel);
  check(report.ok() && report.slot_count == 3 &&
            report.written_count == 2 &&
            report.pending_count == 1 &&
            report.used_bytes == 3145728 && !report.synced,
        "cloud save report from data layer");

  const clo70::CloudSavePanel before = panel;
  check(contains(clo70::add_slot(&panel, panel.slots[0]),
                 "CloudSaveSlotIdDuplicate") &&
            panel == before,
        "duplicate slot refused by name, intact");
  check(contains(clo70::advance_state(
                     &panel, "slot_remote",
                     clo70::SyncState::Syncing, ""),
                 "CloudSaveTransitionIllegal") &&
            panel == before,
        "idle to syncing refused by name");
  check(contains(clo70::write_slot(&panel, "slot_empty", 0,
                                   1766707200, "device_a"),
                 "CloudSaveWriteEmpty") &&
            panel == before,
        "empty write refused by name");
  clo70::SyncSettings sync = panel.sync;
  sync.encryption_enabled = true;
  sync.key_ref.clear();
  check(contains(clo70::set_sync(&panel, sync),
                 "CloudSaveEncryptionWithoutKeyRef") &&
            panel == before,
        "encryption without key reference refused");
  check(contains(clo70::sync_now(panel),
                 "CloudSaveSyncRefused") &&
            contains(clo70::sync_now(panel), "synced=false"),
        "sync_now refused by name");
  frame([&] {
    result = p82::draw_cloud_save(title.c_str(), &state,
                                  &panel);
  });
  check(result.draw.rows_shown == 3 &&
            result.pending_shown == 1,
        "rows unchanged after refusals");

  check(clo70::advance_state(&panel, "slot_main",
                             clo70::SyncState::Syncing, "")
                .empty(),
        "valid state advance applies");
  frame([&] {
    result = p82::draw_cloud_save(title.c_str(), &state,
                                  &panel);
  });
  check(result.pending_shown == 0,
        "pending count follows authored state move");

  clo70::SaveSlot extra;
  extra.id = "slot_extra";
  extra.display_name = "Extra slot";
  clo70::seal_slot(&extra);
  check(clo70::add_slot(&panel, extra).empty(),
        "add fourth slot");
  frame([&] {
    result = p82::draw_cloud_save(title.c_str(), &state,
                                  &panel);
  });
  check(result.slots_shown == 4, "four slots after add");

  clo70::CloudSavePanel empty;
  const p82::FrameStats empty_stats = frame([&] {
    result = p82::draw_cloud_save(title.c_str(), &state,
                                  &empty);
  });
  check(result.draw.rows_shown == 0 &&
            near(result.quota_used_percent_shown, 0.0) &&
            empty_stats.vertices > 100,
        "empty cloud save draws named empty state over "
        "default quota/sync settings");
  p82::CloudSaveResult null_result =
      p82::draw_cloud_save(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "cloud save null state refused by name");
}

tel71::TelemetryPanel sample_telemetry() {
  tel71::TelemetryPanel panel =
      p82::empty_telemetry_document();
  const auto enable = [&panel](tel71::EventCategory category,
                               float sample_rate, int retention) {
    tel71::CategoryRule rule;
    rule.category = category;
    rule.enabled = true;
    rule.sample_rate = sample_rate;
    rule.retention_days = retention;
    check(tel71::set_category(&panel, rule).empty(),
          "enable telemetry category");
  };
  enable(tel71::EventCategory::Session, 0.1f, 90);
  enable(tel71::EventCategory::Gameplay, 0.05f, 90);
  enable(tel71::EventCategory::Crash, 1.0f, 180);
  tel71::CrashReportSpec crash;
  check(tel71::set_crash_spec(&panel, crash).empty(),
        "enable crash spec over crash category");
  tel71::ConsentSettings consent;
  consent.opt_in = true;
  consent.crash_reports_opt_in = true;
  check(tel71::set_consent(&panel, consent).empty(),
        "author consent opt-in");
  tel71::EventSchema finished;
  finished.event_id = "level_finished";
  finished.category = tel71::EventCategory::Gameplay;
  finished.property_keys = {"duration_sec", "level_id", "won"};
  check(tel71::add_event(&panel, finished).empty(),
        "add level_finished schema");
  tel71::EventSchema started;
  started.event_id = "session_started";
  started.category = tel71::EventCategory::Session;
  started.property_keys = {"build_channel", "platform_kind"};
  check(tel71::add_event(&panel, started).empty(),
        "add session_started schema");
  return panel;
}

void test_telemetry(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "telemetry");
  tel71::TelemetryPanel panel = sample_telemetry();
  p82::TelemetryState state;
  state.selected_category = tel71::EventCategory::Gameplay;
  state.selected_event = "level_finished";
  p82::TelemetryResult result;
  const p82::FrameStats stats = frame([&] {
    result =
        p82::draw_telemetry_crash(title.c_str(), &state,
                                  &panel);
  });
  check(result.draw.visible && result.draw.open,
        "telemetry window visible");
  check(result.categories_shown == 6 &&
            result.events_shown == 2 &&
            result.draw.rows_shown == 8,
        "category and event rows");
  check(result.enabled_categories_shown == 3 &&
            result.effective_categories_shown == 3 &&
            result.sample_bars_shown == 6 &&
            result.opt_in_shown,
        "enabled/effective categories and sample bars");
  check(!result.collected && !result.uploaded,
        "collected=false uploaded=false caliber");
  check(result.validation_error.empty(),
        "telemetry validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "telemetry submits geometry");
  const tel71::TelemetryReport report =
      tel71::report_telemetry(panel);
  check(report.ok() && report.opt_in &&
            report.category_count == 6 &&
            report.enabled_category_count == 3 &&
            report.effective_category_count == 3 &&
            report.event_count == 2 &&
            report.max_retention_days == 180 &&
            report.crash_enabled && !report.collected &&
            !report.uploaded,
        "telemetry report from data layer");

  tel71::QueueSettings queue = panel.queue;
  queue.max_events = 2000;
  check(tel71::set_queue(&panel, queue).empty() &&
            panel.queue.max_events == 2000,
        "valid queue edit applies");
  const tel71::TelemetryPanel before = panel;
  tel71::EventSchema sensitive;
  sensitive.event_id = "sensitive_event";
  sensitive.category = tel71::EventCategory::Gameplay;
  sensitive.property_keys = {"api_key"};
  const std::string sensitive_error =
      tel71::add_event(&panel, sensitive);
  check(contains(sensitive_error,
                 "TelemetrySensitiveKeyRefused") &&
            !contains(sensitive_error, "api_key") &&
            panel == before,
        "sensitive key refused by kind only, never echoed");
  tel71::CategoryRule crash_rule =
      *panel.find_category(tel71::EventCategory::Crash);
  crash_rule.sample_rate = 0.5f;
  check(contains(tel71::set_category(&panel, crash_rule),
                 "TelemetryCrashSampleRateNotFull") &&
            panel == before,
        "crash sampling below full refused by name");
  tel71::CrashReportSpec screenshots = panel.crash;
  screenshots.include_screenshots = true;
  check(contains(tel71::set_crash_spec(&panel, screenshots),
                 "TelemetryCrashScreenshotsRefused") &&
            panel == before,
        "crash screenshots refused by name");
  check(contains(tel71::record_event(panel, "level_finished"),
                 "TelemetryCollectionRefused") &&
            contains(tel71::record_event(panel,
                                         "level_finished"),
                     "collected=false"),
        "record_event refused by name");
  tel71::CrashReportDraft draft;
  draft.crash_id = "crash_1";
  draft.build_version = "authored";
  draft.exception_kind = "authored_draft";
  check(contains(tel71::capture_crash(panel, draft),
                 "TelemetryCrashCaptureRefused") &&
            contains(tel71::capture_crash(panel, draft),
                     "uploaded=false"),
        "capture_crash refused by name");
  check(contains(tel71::upload_reports(panel),
                 "TelemetryUploadRefused") &&
            contains(tel71::upload_reports(panel),
                     "uploaded=false"),
        "upload_reports refused by name");
  frame([&] {
    result =
        p82::draw_telemetry_crash(title.c_str(), &state,
                                  &panel);
  });
  check(result.draw.rows_shown == 8,
        "rows unchanged after refusals");

  tel71::EventSchema extra;
  extra.event_id = "level_started";
  extra.category = tel71::EventCategory::Gameplay;
  extra.property_keys = {"level_id"};
  check(tel71::add_event(&panel, extra).empty(),
        "add third event schema");
  frame([&] {
    result =
        p82::draw_telemetry_crash(title.c_str(), &state,
                                  &panel);
  });
  check(result.events_shown == 3, "three events after add");

  // Starting document: consent off, categories
  // present but disabled, no events -- and a raw
  // category-less panel does not validate, which is
  // why the starting document is not simply empty.
  tel71::TelemetryPanel empty =
      p82::empty_telemetry_document();
  check(tel71::validate_panel(empty).empty() &&
            !empty.consent.opt_in &&
            !empty.consent.crash_reports_opt_in &&
            !empty.crash.enabled && empty.events.empty(),
        "empty telemetry document validates, consent off");
  check(contains(tel71::validate_panel(tel71::TelemetryPanel{}),
                 "TelemetryNoCategories"),
        "category-less telemetry panel refused by name");
  const p82::FrameStats empty_stats = frame([&] {
    result =
        p82::draw_telemetry_crash(title.c_str(), &state,
                                  &empty);
  });
  check(result.categories_shown == 6 &&
            result.enabled_categories_shown == 0 &&
            result.effective_categories_shown == 0 &&
            result.events_shown == 0 && !result.opt_in_shown &&
            empty_stats.vertices > 100,
        "empty telemetry draws disabled categories and "
        "named empty event state");
  p82::TelemetryResult null_result =
      p82::draw_telemetry_crash(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "telemetry null state refused by name");
}

void test_all_panels_one_frame(
    const reg::PanelRegistry& registry) {
  ach69::AchievementPanel achievement_panel =
      sample_achievement();
  acc69::AccessibilityPanel accessibility_panel =
      sample_accessibility();
  mob70::MobilePanel mobile_panel = mob70::default_panel();
  xr70::XrPanel xr_panel;
  clo70::CloudSavePanel cloud_panel = sample_cloud();
  tel71::TelemetryPanel telemetry_panel = sample_telemetry();
  p82::AchievementState achievement_state;
  p82::AccessibilityState accessibility_state;
  p82::MobileState mobile_state;
  p82::XrState xr_state;
  p82::CloudSaveState cloud_state;
  p82::TelemetryState telemetry_state;
  std::size_t total_rows = 0;
  const p82::FrameStats stats = frame([&] {
    total_rows +=
        p82::draw_achievements_profile(
            title_of(registry, "achievement").c_str(),
            &achievement_state, &achievement_panel)
            .draw.rows_shown;
    total_rows +=
        p82::draw_accessibility(
            title_of(registry, "accessibility").c_str(),
            &accessibility_state, &accessibility_panel)
            .draw.rows_shown;
    total_rows +=
        p82::draw_mobile_touch_layout(
            title_of(registry, "mobile").c_str(),
            &mobile_state, &mobile_panel)
            .draw.rows_shown;
    total_rows +=
        p82::draw_xr_comfort_display(
            title_of(registry, "xr").c_str(), &xr_state,
            &xr_panel)
            .draw.rows_shown;
    total_rows +=
        p82::draw_cloud_save(
            title_of(registry, "cloud_save").c_str(),
            &cloud_state, &cloud_panel)
            .draw.rows_shown;
    total_rows +=
        p82::draw_telemetry_crash(
            title_of(registry, "telemetry").c_str(),
            &telemetry_state, &telemetry_panel)
            .draw.rows_shown;
  });
  check(total_rows == 6 + 3 + 4 + 4 + 3 + 8,
        "all six panels rows in one frame");
  check(stats.vertices > 2000 && stats.draw_commands >= 6,
        "all six panels submit geometry in one frame");
  check(!stats.window_open,
        "headless frame opens no real window");
  check(!achievement_panel.persisted &&
            !accessibility_panel.applied &&
            !mobile_panel.applied && !xr_panel.applied &&
            !cloud_panel.synced &&
            !telemetry_panel.collected &&
            !telemetry_panel.uploaded,
        "caliber flags stay false after drawing");
}

}  // namespace

int main() {
  const reg::PanelRegistry registry =
      reg::default_registry();
  test_registry_counts();

  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.DisplaySize = ImVec2(1280.0f, 800.0f);
  unsigned char* pixels = nullptr;
  int tex_w = 0;
  int tex_h = 0;
  io.Fonts->GetTexDataAsAlpha8(&pixels, &tex_w, &tex_h);
  check(pixels != nullptr && tex_w > 0 && tex_h > 0,
        "headless font atlas built");
  test_achievement(registry);
  test_accessibility(registry);
  test_mobile(registry);
  test_xr(registry);
  test_cloud(registry);
  test_telemetry(registry);
  test_all_panels_one_frame(registry);

  ImGui::DestroyContext();
  std::printf("editor82 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
