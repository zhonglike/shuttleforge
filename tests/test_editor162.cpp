// One-hundred-sixty-second cut B group: editor
// weather preset / day-night curve upgrade data
// layer (editor_weather162.h), mounted as a
// section of the existing Weather panel
// (panels78 draw_weather over weather64, below
// the weather64 settings / presets / transition
// preview; no new panel exists in the registry
// and the upgraded definitions sit beside the
// weather64 settings they extend). Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - weather preset definitions (id, name,
//     category clear/overcast/rain/storm/snow/
//     fog, cloud / precipitation / wind speed and
//     direction / visibility / temperature /
//     humidity / fog parameters with stated legal
//     domains), 24h day-night curves (strictly
//     increasing key minutes, linear interpolation
//     wrapping across midnight, authored maximum
//     gap) and preset transitions (from / to /
//     duration / easing, eased sampling with the
//     category flipping at eased t >= 0.5) as
//     pure functions withheld by name;
//   - named diagnostics (duplicate ids, empty
//     names, parameter out of range, category
//     conflict, empty curve, curve key order,
//     curve gap, unknown preset reference,
//     invalid transition duration, same-preset
//     transition, authored capacity) healed one
//     at a time, strictly reducing, until summary
//     ok; a single-key constant curve under an
//     authored 1440-minute maximum gap is
//     legitimate and never diagnosed;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Weather panel frames (the real
//     draw_weather with the weather162 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime weather simulation
// NOT_DONE, persistence NOT_DONE; real window /
// real click / GPU NOT_VERIFIED (injected ImGui
// IO + CPU rasterisation only). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor162.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance162-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_panels78.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_theme108.h"
#include "weftforge/editor/editor_weather162.h"
#include "weftforge/editor/editor_weather64.h"
#include "weftforge/editor/ui_context.h"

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

namespace wx = wf::editor::weather162;
namespace w64 = wf::editor::weather64;
namespace p78 = wf::editor::panels78;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const wx::Diagnostic162* diag_of(
    const std::vector<wx::Diagnostic162>& diagnostics,
    wx::DiagnosticKind162 kind, const char* subject) {
  for (const wx::Diagnostic162& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean two-preset state: clear and rain, one
// day curve, one ease_in_out transition.
wx::State162 clean_state() {
  wx::State162 state;
  state.presets.push_back(wx::make_preset162(
      "clear_day", "Clear day", wx::Category162::Clear, 100,
      0, 3000, 90000, 20000, 18000, 450, 0));
  state.presets.push_back(wx::make_preset162(
      "rain_day", "Rain day", wx::Category162::Rain, 900,
      12000, 8000, 210000, 6000, 12000, 850, 100));
  wx::Curve162 curve;
  curve.id = "day_curve";
  curve.name = "Day curve";
  curve.keys.push_back(wx::make_key162(0, -30000, 50, 3000, 100));
  curve.keys.push_back(wx::make_key162(360, 0, 300, 3500, 250));
  curve.keys.push_back(
      wx::make_key162(720, 60000, 1000, 6500, 400));
  curve.keys.push_back(wx::make_key162(1080, 0, 300, 3500, 250));
  state.curves.push_back(curve);
  state.transitions.push_back(wx::make_transition162(
      "clear_to_rain", "Clear to rain", "clear_day",
      "rain_day", 60000, wx::Easing162::EaseInOut));
  return state;
}

void test_verdict_and_demo() {
  check(!wx::kRealWindowVerified && !wx::kRealClickVerified &&
            !wx::kGpuVerified && !wx::kRegisteredAsPanel &&
            wx::kEmbeddedInWeatherPanel &&
            wx::kEditorAppMounted &&
            !wx::kRuntimeWeatherDone &&
            !wx::kPersistenceDone &&
            wx::kAuthoredWeatherOnly &&
            wx::kAppPanelCount162 == 68 &&
            wx::kI18nEntryCount162 == 114 &&
            wx::kCjkMergeCount162 == 359 &&
            !wx::kA3Authorized && !wx::kBeyondUeClaimed,
        "caliber flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  const auto codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114 &&
            codepoints.merge_codepoints.size() == 359,
        "CJK atlas merge 359 ripple zero");
  check(contains(wx::claim_runtime_weather162(),
                 "RuntimeWeatherNotDone") &&
            contains(wx::claim_persistence162(),
                     "PersistenceNotDone") &&
            contains(wx::claim_real_window162(),
                     "RealWindowNotVerified"),
        "honest-gap claims named");

  const wx::State162 demo = wx::make_demo_state162();
  check(wx::validate_state162(demo).empty(),
        "demo structurally valid");
  const wx::Summary162 summary = wx::summary162(demo);
  check(summary.preset_count == 9 &&
            summary.distinct_preset_count == 8 &&
            summary.curve_count == 2 &&
            summary.distinct_curve_count == 2 &&
            summary.key_count == 8 &&
            summary.transition_count == 3 &&
            summary.distinct_transition_count == 3,
        "demo counts");
  check(summary.total_precip_milli_mm_h == 69000 &&
            summary.mean_temperature_milli_c == 12000 &&
            summary.withheld_preset_count == 3,
        "demo known totals");
  check(summary.diagnostic_count == 6 &&
            summary.preset_diag_count == 3 &&
            summary.curve_diag_count == 1 &&
            summary.transition_diag_count == 2 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo diagnostic breakdown");
  const std::vector<wx::Diagnostic162> diagnostics =
      wx::diagnostics162(demo);
  check(diag_of(diagnostics,
                wx::DiagnosticKind162::ParameterOutOfRange,
                "broken_preset") != nullptr &&
            diag_of(diagnostics,
                    wx::DiagnosticKind162::CategoryConflict,
                    "dry_rain") != nullptr &&
            diag_of(diagnostics,
                    wx::DiagnosticKind162::DuplicatePresetId,
                    "thick_fog") != nullptr &&
            diag_of(diagnostics,
                    wx::DiagnosticKind162::CurveKeyOrder,
                    "broken_curve") != nullptr &&
            diag_of(
                diagnostics,
                wx::DiagnosticKind162::UnknownPresetReference,
                "rain_to_nowhere") != nullptr &&
            diag_of(
                diagnostics,
                wx::DiagnosticKind162::
                    InvalidTransitionDuration,
                "fog_to_clear") != nullptr,
        "demo six named diagnostics");
  check(contains(wx::describe162(demo), "registry=68") &&
            contains(wx::describe162(demo),
                     "runtime_weather=NOT_DONE") &&
            contains(wx::describe162(demo),
                     "persistence=NOT_DONE") &&
            contains(wx::describe162(demo),
                     "authored_only=true"),
        "describe caliber");

  // Heal one at a time, strictly reducing.
  wx::State162 healed = demo;
  for (std::size_t expected = 5; expected > 0; --expected) {
    std::string line;
    check(wx::heal_first162(&healed, &line).empty() &&
              contains(line, "disclosed"),
          "heal step disclosed");
    check(wx::diagnostic_count162(healed) == expected,
          "heal strictly reduces");
  }
  std::string line;
  check(wx::heal_first162(&healed, &line).empty(),
        "final heal");
  const wx::Summary162 healed_summary =
      wx::summary162(healed);
  check(healed_summary.diagnostic_count == 0 &&
            healed_summary.status == "ok" &&
            healed_summary.preset_count == 8 &&
            healed_summary.key_count == 8 &&
            healed_summary.transition_count == 3 &&
            healed_summary.total_precip_milli_mm_h == 70000 &&
            healed_summary.mean_temperature_milli_c == 12000 &&
            healed_summary.withheld_preset_count == 0,
        "healed summary ok");
  check(healed.find_preset("broken_preset") != nullptr &&
            healed.find_preset("broken_preset")
                    ->cloud_permille == 1000 &&
            healed.find_preset("dry_rain") != nullptr &&
            healed.find_preset("dry_rain")
                    ->precip_milli_mm_h == 1000 &&
            healed.find_transition("rain_to_nowhere") !=
                nullptr &&
            healed.find_transition("rain_to_nowhere")
                    ->to_preset == "clear_morning" &&
            healed.find_transition("fog_to_clear") != nullptr &&
            healed.find_transition("fog_to_clear")
                    ->duration_ms == 30000,
        "healed placeholder values");
  const wx::Curve162* broken = healed.find_curve("broken_curve");
  check(broken != nullptr && broken->keys.size() == 4 &&
            broken->keys[0].minute == 0 &&
            broken->keys[1].minute == 360 &&
            broken->keys[2].minute == 720 &&
            broken->keys[3].minute == 1080,
        "healed curve keys sorted");
  check(contains(wx::heal_first162(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
}

void test_pure_functions() {
  const wx::State162 demo = wx::make_demo_state162();
  const wx::PresetEvaluation162 rain =
      wx::evaluate_preset162(demo, "steady_rain");
  check(rain.known && !rain.withheld &&
            rain.category == wx::Category162::Rain &&
            rain.cloud_permille == 900 &&
            rain.precip_milli_mm_h == 12000,
        "clean preset evaluation");
  check(contains(wx::evaluate_preset162(demo, "broken_preset")
                     .status,
                 "ParameterOutOfRange") &&
            contains(
                wx::evaluate_preset162(demo, "dry_rain").status,
                "CategoryConflict") &&
            contains(wx::evaluate_preset162(demo, "thick_fog")
                         .status,
                     "DuplicatePresetId") &&
            contains(wx::evaluate_preset162(demo, "missing")
                         .status,
                     "UnknownPreset"),
        "preset evaluation withheld by name");

  // Day curve: exact key, interpolation, wrap.
  const wx::CurveEvaluation162 noon =
      wx::evaluate_curve162(demo, "day_curve", 720);
  check(noon.known && !noon.withheld &&
            noon.sample.sun_milli_deg == 60000 &&
            noon.sample.light_permille == 1000 &&
            noon.sample.color_temp_k == 6500 &&
            noon.sample.ambient_permille == 400,
        "curve noon key exact");
  const wx::CurveEvaluation162 morning =
      wx::evaluate_curve162(demo, "day_curve", 540);
  check(morning.sample.sun_milli_deg == 30000 &&
            morning.sample.light_permille == 650 &&
            morning.sample.color_temp_k == 5000 &&
            morning.sample.ambient_permille == 325,
        "curve interpolation midpoint");
  const wx::CurveEvaluation162 evening =
      wx::evaluate_curve162(demo, "day_curve", 1260);
  check(evening.sample.sun_milli_deg == -15000 &&
            evening.sample.light_permille == 175 &&
            evening.sample.color_temp_k == 3250 &&
            evening.sample.ambient_permille == 175,
        "curve wrap segment interpolation");
  const wx::CurveEvaluation162 wrapped =
      wx::evaluate_curve162(demo, "day_curve", 1440);
  const wx::CurveEvaluation162 midnight =
      wx::evaluate_curve162(demo, "day_curve", 0);
  check(wrapped.sample.minute == 0 &&
            wrapped.sample.light_permille ==
                midnight.sample.light_permille &&
            midnight.sample.light_permille == 50,
        "minute 1440 wraps to midnight");
  const wx::CurveEvaluation162 negative =
      wx::evaluate_curve162(demo, "day_curve", -60);
  check(negative.sample.minute == 1380 &&
            negative.sample.sun_milli_deg == -25000 &&
            negative.sample.light_permille == 92 &&
            negative.sample.color_temp_k == 3083 &&
            negative.sample.ambient_permille == 125,
        "negative minute wraps to 23:00");
  check(contains(wx::evaluate_curve162(demo, "broken_curve", 720)
                     .status,
                 "CurveKeyOrder") &&
            contains(wx::evaluate_curve162(demo, "missing", 0)
                         .status,
                     "UnknownCurve"),
        "curve evaluation withheld by name");

  // Transition sampling with easing.
  const wx::TransitionEvaluation162 half =
      wx::evaluate_transition162(demo, "clear_to_rain", 30000);
  check(half.known && !half.withheld &&
            half.sample.eased_permille == 500 &&
            half.sample.category == wx::Category162::Rain &&
            half.sample.cloud_permille == 500 &&
            half.sample.precip_milli_mm_h == 6000 &&
            half.sample.wind_milli_mps == 5500 &&
            half.sample.wind_dir_milli_deg == 150000 &&
            half.sample.visibility_m == 13000 &&
            half.sample.temperature_milli_c == 15000 &&
            half.sample.humidity_permille == 650 &&
            half.sample.fog_permille == 50,
        "transition midpoint sample");
  const wx::TransitionEvaluation162 quarter =
      wx::evaluate_transition162(demo, "clear_to_rain", 15000);
  check(quarter.sample.eased_permille == 125 &&
            quarter.sample.category ==
                wx::Category162::Clear &&
            quarter.sample.cloud_permille == 200 &&
            quarter.sample.precip_milli_mm_h == 1500,
        "transition ease_in_out quarter");
  const wx::TransitionEvaluation162 start =
      wx::evaluate_transition162(demo, "clear_to_rain", 0);
  const wx::TransitionEvaluation162 end =
      wx::evaluate_transition162(demo, "clear_to_rain", 60000);
  check(start.sample.category == wx::Category162::Clear &&
            start.sample.cloud_permille == 100 &&
            end.sample.category == wx::Category162::Rain &&
            end.sample.cloud_permille == 900 &&
            end.sample.precip_milli_mm_h == 12000,
        "transition endpoints exact");
  check(contains(wx::evaluate_transition162(demo, "clear_to_rain",
                                            -1)
                     .status,
                 "ElapsedOutOfRange") &&
            contains(wx::evaluate_transition162(
                         demo, "clear_to_rain", 60001)
                         .status,
                     "ElapsedOutOfRange") &&
            contains(wx::evaluate_transition162(
                         demo, "rain_to_nowhere", 0)
                         .status,
                     "UnknownPresetReference") &&
            contains(wx::evaluate_transition162(
                         demo, "fog_to_clear", 0)
                         .status,
                     "InvalidTransitionDuration") &&
            contains(wx::evaluate_transition162(demo, "missing", 0)
                         .status,
                     "UnknownTransition"),
        "transition evaluation withheld by name");

  // Easing shapes and wind shortest arc.
  check(std::fabs(wx::eased_t162(wx::Easing162::Linear, 0.3) -
                  0.3) < 1e-9 &&
            std::fabs(wx::eased_t162(wx::Easing162::EaseIn,
                                     0.5) -
                      0.25) < 1e-9 &&
            std::fabs(wx::eased_t162(wx::Easing162::EaseOut,
                                     0.5) -
                      0.75) < 1e-9 &&
            std::fabs(wx::eased_t162(wx::Easing162::EaseInOut,
                                     0.5) -
                      0.5) < 1e-9 &&
            std::fabs(wx::eased_t162(wx::Easing162::Smoothstep,
                                     0.5) -
                      0.5) < 1e-9,
        "easing shapes");
  wx::Preset162 from = wx::make_preset162(
      "a", "A", wx::Category162::Clear, 0, 0, 0, 350000,
      20000, 10000, 400, 0);
  wx::Preset162 to = from;
  to.id = "b";
  to.wind_dir_milli_deg = 10000;
  const wx::TransitionSample162 arc =
      wx::sample_transition162(from, to,
                               wx::Easing162::Linear, 0.5);
  check(arc.wind_dir_milli_deg == 0,
        "wind direction shortest arc across north");
}

void test_diagnostic_kinds() {
  const auto expect_heal = [](wx::State162 state,
                              wx::DiagnosticKind162 kind,
                              const char* subject,
                              const char* what) {
    const std::vector<wx::Diagnostic162> diagnostics =
        wx::diagnostics162(state);
    check(diag_of(diagnostics, kind, subject) != nullptr,
          what);
    const std::size_t before = diagnostics.size();
    std::string line;
    check(wx::heal_first162(&state, &line).empty() &&
              wx::diagnostic_count162(state) < before,
          what);
    return state;
  };

  {
    wx::State162 state = clean_state();
    check(wx::diagnostic_count162(state) == 0,
          "clean state no diagnostics");
  }
  {
    wx::State162 state = clean_state();
    state.curves.push_back(state.curves[0]);
    expect_heal(state, wx::DiagnosticKind162::DuplicateCurveId,
                "day_curve", "duplicate curve id");
  }
  {
    wx::State162 state = clean_state();
    state.transitions.push_back(state.transitions[0]);
    expect_heal(state,
                wx::DiagnosticKind162::DuplicateTransitionId,
                "clear_to_rain", "duplicate transition id");
  }
  {
    wx::State162 state = clean_state();
    state.presets[0].name = "  ";
    const wx::State162 healed = expect_heal(
        state, wx::DiagnosticKind162::EmptyPresetName,
        "clear_day", "empty preset name");
    check(healed.presets[0].name == "clear_day",
          "empty preset name placeholder is id");
    check(!wx::evaluate_preset162(state, "clear_day").withheld,
          "empty name does not withhold");
  }
  {
    wx::State162 state = clean_state();
    state.curves[0].name.clear();
    expect_heal(state, wx::DiagnosticKind162::EmptyCurveName,
                "day_curve", "empty curve name");
  }
  {
    wx::State162 state = clean_state();
    state.transitions[0].name.clear();
    expect_heal(state,
                wx::DiagnosticKind162::EmptyTransitionName,
                "clear_to_rain", "empty transition name");
  }
  {
    wx::State162 state = clean_state();
    state.curves[0].keys[2].light_permille = 1200;
    const wx::State162 healed = expect_heal(
        state, wx::DiagnosticKind162::ParameterOutOfRange,
        "day_curve", "key parameter out of range");
    check(healed.curves[0].keys[2].light_permille == 1000,
          "key parameter clamped to legal bound");
  }
  {
    wx::State162 state = clean_state();
    state.presets[0].wind_dir_milli_deg = 360000;
    const wx::State162 healed = expect_heal(
        state, wx::DiagnosticKind162::ParameterOutOfRange,
        "clear_day", "wind direction exclusive bound");
    check(healed.presets[0].wind_dir_milli_deg == 359999,
          "wind direction clamped below full turn");
  }
  {
    wx::State162 state = clean_state();
    state.presets[0].category = wx::Category162::Fog;
    expect_heal(state, wx::DiagnosticKind162::CategoryConflict,
                "clear_day", "fog category conflict");
  }
  {
    wx::State162 state = clean_state();
    state.curves[0].keys.clear();
    const wx::State162 healed = expect_heal(
        state, wx::DiagnosticKind162::EmptyCurve, "day_curve",
        "empty curve");
    check(healed.curves[0].keys.size() == 4 &&
              wx::diagnostic_count162(healed) == 0,
          "empty curve placeholder keys");
  }
  {
    wx::State162 state = clean_state();
    state.curves[0].keys.erase(state.curves[0].keys.begin() +
                               1);
    state.curves[0].keys.erase(state.curves[0].keys.begin() +
                               1);
    const wx::State162 healed = expect_heal(
        state, wx::DiagnosticKind162::CurveGap, "day_curve",
        "curve gap");
    check(healed.curves[0].keys.size() == 4 &&
              wx::diagnostic_count162(healed) == 0,
          "curve gap subdivided with interpolated keys");
  }
  {
    wx::State162 state = clean_state();
    state.transitions[0].from_preset = "missing_preset";
    const wx::State162 healed = expect_heal(
        state, wx::DiagnosticKind162::UnknownPresetReference,
        "clear_to_rain", "unknown from preset");
    check(healed.transitions[0].from_preset == "clear_day",
          "unknown from reassigned or removed");
  }
  {
    wx::State162 state = clean_state();
    state.transitions[0].to_preset = "clear_day";
    const wx::State162 healed = expect_heal(
        state, wx::DiagnosticKind162::SamePresetTransition,
        "clear_to_rain", "same preset transition");
    check(healed.transitions[0].to_preset == "rain_day",
          "same preset reassigned to other preset");
  }
  {
    wx::State162 state = clean_state();
    state.capacity = 1;
    expect_heal(state, wx::DiagnosticKind162::CapacityExceeded,
                "presets", "preset capacity exceeded");
  }
  {
    wx::State162 state = clean_state();
    state.max_keys_per_curve = 2;
    expect_heal(state, wx::DiagnosticKind162::CapacityExceeded,
                "day_curve", "key capacity exceeded");
  }
  {
    // Single-key constant curve is legitimate only
    // under an authored 1440-minute maximum gap.
    wx::State162 state = clean_state();
    state.curves[0].keys.resize(1);
    check(diag_of(wx::diagnostics162(state),
                  wx::DiagnosticKind162::CurveGap,
                  "day_curve") != nullptr,
          "single key gaps under 360 authored maximum");
    state.max_curve_gap_minutes = 1440;
    check(wx::diagnostic_count162(state) == 0,
          "single key constant under 1440 maximum");
    const wx::CurveEvaluation162 sample =
        wx::evaluate_curve162(state, "day_curve", 720);
    check(!sample.withheld &&
              sample.sample.light_permille == 50,
          "single key constant sample");
  }
}

void test_edits_and_refusals() {
  const auto refused_identical =
      [](wx::State162* state, const std::string& error,
         const char* needle, const char* what) {
        check(contains(error, needle), what);
        (void)state;
      };
  wx::State162 state = clean_state();
  const std::string before = wx::serialize162(state);

  check(contains(wx::add_preset162(
                     &state, state.presets[0]),
                 "EditCreatesDiagnostic") &&
            wx::serialize162(state) == before,
        "add duplicate preset refused byte-identical");
  wx::Preset162 bad = wx::make_preset162(
      "bad_cloud", "Bad cloud", wx::Category162::Overcast,
      1200, 0, 3000, 90000, 10000, 10000, 500, 0);
  check(contains(wx::add_preset162(&state, bad),
                 "ParameterOutOfRange") &&
            wx::serialize162(state) == before,
        "add out-of-range preset refused by name");
  bad.cloud_permille = 100;
  check(contains(wx::add_preset162(&state, bad),
                 "CategoryConflict") &&
            wx::serialize162(state) == before,
        "add category-conflict preset refused by name");
  bad.cloud_permille = 800;
  check(wx::add_preset162(&state, bad).empty() &&
            state.presets.size() == 3,
        "add clean preset");
  check(wx::remove_preset162(&state, "bad_cloud").empty(),
        "remove unreferenced preset");
  check(contains(wx::remove_preset162(&state, "clear_day"),
                 "EditCreatesDiagnostic"),
        "remove referenced preset refused");
  check(contains(wx::remove_preset162(&state, "missing"),
                 "PresetUnknown"),
        "remove unknown preset refused by name");

  // Atomic parameter authoring clear -> storm.
  check(wx::set_preset_params162(
            &state, "clear_day", wx::Category162::Storm, 950,
            30000, 20000, 240000, 3000, 22000, 900, 200)
            .empty() &&
            state.find_preset("clear_day")->category ==
                wx::Category162::Storm,
        "set preset params atomic category change");
  const std::string storm_before = wx::serialize162(state);
  check(contains(wx::set_preset_params162(
                     &state, "clear_day",
                     wx::Category162::Storm, 950, 0, 20000,
                     240000, 3000, 22000, 900, 200),
                 "CategoryConflict") &&
            wx::serialize162(state) == storm_before,
        "set preset params conflict refused identical");
  check(wx::set_preset_params162(
            &state, "clear_day", wx::Category162::Clear, 100,
            0, 3000, 90000, 20000, 18000, 450, 0)
            .empty(),
        "set preset params back to clear");

  // Rename rewrites transition references.
  check(wx::rename_preset_id162(&state, "clear_day",
                                "clear_morning")
            .empty() &&
            state.transitions[0].from_preset == "clear_morning",
        "rename preset rewrites transition reference");
  const std::string renamed_before = wx::serialize162(state);
  check(contains(wx::rename_preset_id162(&state, "rain_day",
                                         "clear_morning"),
                 "EditCreatesDiagnostic") &&
            wx::serialize162(state) == renamed_before,
        "rename to existing id refused identical");
  check(contains(wx::set_preset_name162(&state, "missing",
                                        "Name"),
                 "PresetUnknown"),
        "set unknown preset name refused");

  // Curve key edits.
  check(wx::add_curve_key162(
            &state, "day_curve",
            wx::make_key162(1200, -10000, 150, 3200, 180))
            .empty() &&
            state.curves[0].keys.size() == 5,
        "append ordered curve key");
  const std::string curve_before = wx::serialize162(state);
  check(contains(wx::add_curve_key162(
                     &state, "day_curve",
                     wx::make_key162(60, 0, 100, 3000, 100)),
                 "CurveKeyOrder") &&
            wx::serialize162(state) == curve_before,
        "append out-of-order key refused identical");
  check(contains(wx::set_curve_key162(
                     &state, "day_curve", 1,
                     wx::make_key162(0, 0, 300, 3500, 250)),
                 "CurveKeyOrder"),
        "set duplicate-minute key refused");
  check(contains(wx::swap_curve_keys162(&state, "day_curve",
                                        0, 1),
                 "CurveKeyOrder"),
        "swap keys breaking order refused");
  check(contains(wx::remove_curve_key162(&state, "day_curve",
                                         9),
                 "CurveKeyUnknown"),
        "remove unknown key refused by name");
  check(wx::remove_curve_key162(&state, "day_curve", 4)
            .empty(),
        "remove appended key");
  check(contains(wx::remove_curve_key162(&state, "day_curve",
                                         1),
                 "CurveGap"),
        "remove key creating gap refused");
  check(contains(wx::rename_curve_id162(&state, "missing",
                                        "x"),
                 "CurveUnknown") &&
            contains(wx::set_curve_name162(&state, "missing",
                                           "x"),
                     "CurveUnknown"),
        "unknown curve refused by name");

  // Transition edits.
  check(contains(wx::add_transition162(
                     &state,
                     wx::make_transition162(
                         "bad_ref", "Bad ref", "clear_morning",
                         "missing_preset", 1000,
                         wx::Easing162::Linear)),
                 "UnknownPresetReference"),
        "add transition unknown reference refused");
  check(contains(wx::add_transition162(
                     &state,
                     wx::make_transition162(
                         "same", "Same", "clear_morning",
                         "clear_morning", 1000,
                         wx::Easing162::Linear)),
                 "SamePresetTransition"),
        "add same-preset transition refused");
  check(contains(wx::add_transition162(
                     &state,
                     wx::make_transition162(
                         "zero", "Zero", "clear_morning",
                         "rain_day", 0,
                         wx::Easing162::Linear)),
                 "InvalidTransitionDuration"),
        "add zero-duration transition refused");
  check(wx::set_transition162(&state, "clear_to_rain",
                              "rain_day", "clear_morning",
                              30000, wx::Easing162::Linear)
            .empty() &&
            state.transitions[0].duration_ms == 30000,
        "set transition atomic");
  check(contains(wx::set_transition162(
                     &state, "missing", "rain_day",
                     "clear_morning", 30000,
                     wx::Easing162::Linear),
                 "TransitionUnknown"),
        "set unknown transition refused");

  // Limits that would create diagnostics refuse.
  const std::string limits_before = wx::serialize162(state);
  check(contains(wx::set_limits162(&state, 64, 48, 180),
                 "CurveGap") &&
            wx::serialize162(state) == limits_before,
        "tighten max gap refused identical");
  check(contains(wx::set_capacity162(&state, 1),
                 "CapacityExceeded"),
        "shrink capacity refused");
  check(wx::set_limits162(&state, 32, 24, 360).empty(),
        "set limits clean");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  wx::State162 demo = wx::make_demo_state162();
  const wx::Preset162 extra = wx::make_preset162(
      "extra_clear", "Extra clear", wx::Category162::Clear,
      50, 0, 2000, 0, 30000, 20000, 400, 0);
  check(wx::add_preset162(&demo, extra).empty() &&
            wx::diagnostic_count162(demo) == 6,
        "unrelated edit beside diagnostics");
  check(wx::heal_first162(&demo, nullptr).empty() &&
            wx::diagnostic_count162(demo) == 5,
        "heal beside unrelated edit");

  check(wx::load_demo162(&state).empty() &&
            wx::diagnostic_count162(state) == 6,
        "load demo");
  check(wx::clear162(&state).empty() &&
            state.presets.empty() && state.curves.empty() &&
            state.transitions.empty(),
        "clear definitions");

  // Null targets refused by name.
  check(contains(wx::add_preset162(nullptr, extra),
                 "NullTarget") &&
            contains(wx::heal_first162(nullptr, nullptr),
                     "NullTarget") &&
            contains(wx::load_demo162(nullptr), "NullTarget") &&
            contains(wx::deserialize162("", nullptr),
                     "NullTarget"),
        "null targets refused by name");
  refused_identical(&state, "Weather162NullTarget:x",
                    "NullTarget", "refusal helper sanity");
}

std::string replaced(std::string text, const std::string& from,
                     const std::string& to) {
  const std::size_t at = text.find(from);
  if (at != std::string::npos)
    text.replace(at, from.size(), to);
  return text;
}

void test_serialization() {
  const wx::State162 demo = wx::make_demo_state162();
  const std::string text = wx::serialize162(demo);
  wx::State162 round;
  check(wx::deserialize162(text, &round).empty() &&
            wx::serialize162(round) == text &&
            wx::diagnostic_count162(round) == 6,
        "demo round-trip exact with diagnostics");
  wx::State162 healed = demo;
  for (int step = 0; step < 6; ++step)
    (void)wx::heal_first162(&healed, nullptr);
  const std::string healed_text = wx::serialize162(healed);
  wx::State162 healed_round;
  check(wx::deserialize162(healed_text, &healed_round)
                .empty() &&
            wx::serialize162(healed_round) == healed_text &&
            wx::diagnostic_count162(healed_round) == 0,
        "healed round-trip exact");
  const wx::State162 clean = clean_state();
  wx::State162 clean_round;
  check(wx::deserialize162(wx::serialize162(clean),
                           &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip equal");

  const auto malformed = [&text](const std::string& bad,
                                 const char* needle,
                                 const char* what) {
    wx::State162 target = clean_state();
    const std::string before = wx::serialize162(target);
    check(contains(wx::deserialize162(bad, &target), needle) &&
              wx::serialize162(target) == before,
          what);
    (void)text;
  };
  malformed(replaced(text, "weftforge-weather162 1",
                     "weftforge-weather162 2"),
            "Malformed:header", "bad header refused");
  malformed(replaced(text, "authored_only=1",
                     "authored_only=0"),
            "AuthoredOnlyRequired", "authored-only refused");
  malformed(replaced(text, "capacity=64", "capacity=064"),
            "Malformed:settings_capacity",
            "noncanonical capacity refused");
  malformed(replaced(text, "presets count=9",
                     "presets count=999"),
            "Malformed:presets_count_range",
            "preset count range refused");
  malformed(replaced(text, "category=clear", "category=wet"),
            "Malformed:preset_category",
            "bad category refused");
  malformed(replaced(text, "easing=ease_in_out",
                     "easing=bounce"),
            "Malformed:transition_easing", "bad easing refused");
  malformed(replaced(text, "cloud_permille=100",
                     "cloud_permille=+100"),
            "Malformed:preset_cloud_permille",
            "signed number refused");
  malformed(replaced(text, "cloud_permille=100",
                     "cloud_permille=0100"),
            "Malformed:preset_cloud_permille",
            "leading-zero number refused");
  malformed(replaced(text, "name=Clear%20morning",
                     "name=Clear%2fmorning"),
            "Malformed:preset_name_escape",
            "lowercase escape refused");
  malformed(replaced(text, "name=Clear%20morning",
                     "name=Clear morning"),
            "Malformed:preset_shape",
            "unescaped space refused");
  malformed(replaced(text, "preset id=clear_morning",
                     "preset id=clear/morning"),
            "PresetIdInvalid", "invalid preset id refused");
  malformed(replaced(text, "key minute=0", "key minute=zero"),
            "Malformed:key_minute", "bad key minute refused");
  malformed(replaced(text, "to_preset=missing_preset",
                     "to_preset=missing/preset"),
            "TransitionReferenceInvalid",
            "invalid transition reference refused");
  malformed(replaced(text, "end\n", ""),
            "Malformed:missing_end", "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
}
// Headless frame evidence: the real draw_weather
// with the weather162 section inside,
// CPU-rasterized. EditorApp::frame needs an RHI
// device, so this is the real panel window, not a
// captured whole EditorApp frame.
std::vector<std::uint8_t> rasterize(
    const std::uint8_t* atlas_rgba, int atlas_w, int atlas_h,
    const th::Color& bg, int width, int height) {
  std::vector<std::uint8_t> image(
      static_cast<std::size_t>(width) *
          static_cast<std::size_t>(height) * 4,
      255);
  for (std::size_t i = 0; i + 3 < image.size(); i += 4) {
    image[i] = bg.r;
    image[i + 1] = bg.g;
    image[i + 2] = bg.b;
    image[i + 3] = 255;
  }
  const ImDrawData* draw = ImGui::GetDrawData();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "raster draw data present");
  if (draw == nullptr) return image;
  for (int list_index = 0; list_index < draw->CmdListsCount;
       ++list_index) {
    const ImDrawList* list = draw->CmdLists[list_index];
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
      const int clip_x0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.x)));
      const int clip_y0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.y)));
      const int clip_x1 = std::min(
          width, static_cast<int>(std::ceil(cmd.ClipRect.z)));
      const int clip_y1 = std::min(
          height, static_cast<int>(std::ceil(cmd.ClipRect.w)));
      for (unsigned int e = 0; e + 2 < cmd.ElemCount; e += 3) {
        const ImDrawVert& a =
            list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset + e]];
        const ImDrawVert& b = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 1]];
        const ImDrawVert& c = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 2]];
        const float area = (b.pos.x - a.pos.x) *
                               (c.pos.y - a.pos.y) -
                           (b.pos.y - a.pos.y) *
                               (c.pos.x - a.pos.x);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(
            clip_x0,
            static_cast<int>(std::floor(std::min(
                a.pos.x, std::min(b.pos.x, c.pos.x)))));
        const int x1 = std::min(
            clip_x1,
            static_cast<int>(std::ceil(std::max(
                a.pos.x, std::max(b.pos.x, c.pos.x)))));
        const int y0 = std::max(
            clip_y0,
            static_cast<int>(std::floor(std::min(
                a.pos.y, std::min(b.pos.y, c.pos.y)))));
        const int y1 = std::min(
            clip_y1,
            static_cast<int>(std::ceil(std::max(
                a.pos.y, std::max(b.pos.y, c.pos.y)))));
        for (int y = y0; y < y1; ++y) {
          for (int x = x0; x < x1; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float w0 = ((b.pos.x - px) * (c.pos.y - py) -
                              (b.pos.y - py) * (c.pos.x - px)) /
                             area;
            const float w1 = ((c.pos.x - px) * (a.pos.y - py) -
                              (c.pos.y - py) * (a.pos.x - px)) /
                             area;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            const float u = w0 * a.uv.x + w1 * b.uv.x +
                            w2 * c.uv.x;
            const float v = w0 * a.uv.y + w1 * b.uv.y +
                            w2 * c.uv.y;
            const int tx = std::clamp(
                static_cast<int>(u * static_cast<float>(atlas_w)),
                0, atlas_w - 1);
            const int ty = std::clamp(
                static_cast<int>(v * static_cast<float>(atlas_h)),
                0, atlas_h - 1);
            const std::size_t texel =
                (static_cast<std::size_t>(ty) *
                     static_cast<std::size_t>(atlas_w) +
                 static_cast<std::size_t>(tx)) *
                4;
            const ImDrawVert* verts[3] = {&a, &b, &c};
            const float weights[3] = {w0, w1, w2};
            float src[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            for (int k = 0; k < 3; ++k) {
              const std::uint32_t col = verts[k]->col;
              src[0] += weights[k] *
                        static_cast<float>(col & 0xffu);
              src[1] += weights[k] *
                        static_cast<float>((col >> 8) & 0xffu);
              src[2] += weights[k] *
                        static_cast<float>((col >> 16) & 0xffu);
              src[3] += weights[k] *
                        static_cast<float>((col >> 24) & 0xffu);
            }
            const float alpha =
                (src[3] / 255.0f) *
                (static_cast<float>(atlas_rgba[texel + 3]) /
                 255.0f);
            if (alpha <= 0.0f) continue;
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            for (int ch = 0; ch < 3; ++ch) {
              const float tex = static_cast<float>(
                  atlas_rgba[texel + static_cast<std::size_t>(ch)]);
              const float shaded = src[ch] * tex / 255.0f;
              const float dst =
                  static_cast<float>(image[pixel + ch]);
              image[pixel + ch] = static_cast<std::uint8_t>(
                  std::clamp(shaded * alpha + dst * (1.0f - alpha),
                             0.0f, 255.0f));
            }
            image[pixel + 3] = 255;
          }
        }
      }
    }
  }
  return image;
}

std::size_t count_non_clear(const std::vector<std::uint8_t>& img,
                            const th::Color& bg) {
  std::size_t count = 0;
  for (std::size_t i = 0; i + 3 < img.size(); i += 4)
    if (img[i] != bg.r || img[i + 1] != bg.g ||
        img[i + 2] != bg.b)
      ++count;
  return count;
}

bool png_sig_ok(const std::vector<std::uint8_t>& png) {
  const std::uint8_t sig[8] = {137, 80, 78, 71,
                               13,  10, 26, 10};
  if (png.size() < 24) return false;
  for (int i = 0; i < 8; ++i)
    if (png[static_cast<std::size_t>(i)] != sig[i])
      return false;
  return true;
}
std::uint32_t png_be32(const std::vector<std::uint8_t>& png,
                       std::size_t at) {
  return (static_cast<std::uint32_t>(png[at]) << 24) |
         (static_cast<std::uint32_t>(png[at + 1]) << 16) |
         (static_cast<std::uint32_t>(png[at + 2]) << 8) |
         png[at + 3];
}

void write_evidence_png(const std::string& dir,
                        const char* name,
                        const std::vector<std::uint8_t>& image,
                        int width, int height) {
  std::filesystem::create_directories(dir);
  const std::string path = dir + "/" + name;
  const int written = stbi_write_png(
      path.c_str(), width, height, 4, image.data(), width * 4);
  check(written != 0, "evidence png written");
  std::ifstream in(path, std::ios::binary);
  std::vector<std::uint8_t> png(
      (std::istreambuf_iterator<char>(in)),
      std::istreambuf_iterator<char>());
  check(png_sig_ok(png), "evidence png signature");
  check(png_be32(png, 16) == static_cast<std::uint32_t>(width) &&
            png_be32(png, 20) ==
                static_cast<std::uint32_t>(height),
        "evidence png IHDR dimensions");
  check(png.size() > 5000, "evidence png size sane");
  std::printf("EVIDENCE png=%s bytes=%zu canvas=%dx%d\n",
              path.c_str(), png.size(), width, height);
}

w64::WeatherPanel sample_panel() {
  w64::WeatherPanel panel;
  w64::WeatherPreset storm;
  storm.id = "storm_night";
  storm.settings.state = w64::WeatherState::Storm;
  storm.settings.precipitation_mm_h = 25.0f;
  storm.settings.wind_speed_mps = 22.0f;
  storm.settings.cloud_cover = 0.95f;
  storm.settings.time_of_day_hours = 23.0f;
  storm.settings.sun_elevation_deg = -20.0f;
  check(w64::save_preset(&panel, storm).empty(),
        "frame weather64 save storm preset");
  w64::WeatherPreset morning;
  morning.id = "clear_morning";
  morning.settings.time_of_day_hours = 9.0f;
  morning.settings.sun_elevation_deg = 35.0f;
  check(w64::save_preset(&panel, morning).empty(),
        "frame weather64 save morning preset");
  check(w64::validate_panel(panel).empty() &&
            !panel.applied_to_scene,
        "frame weather64 panel validates, not applied");
  return panel;
}

struct Frame162 {
  p78::WeatherState78 state;
  w64::WeatherPanel panel;
  p78::WeatherResult result;
};

void render_frame162(Frame162& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p78::draw_weather(
      "Weather###weather", &frame.state, &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "weather panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 2000;
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font = ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0,
          "frame font pixels");
    const th::Color bg = th::gray(18);
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000, "frame ink");
    write_evidence_png(dir, name, image, width, height);
    return image;
  };

  Frame162 frame;
  frame.panel = sample_panel();
  frame.state.selected_preset = "storm_night";
  wx::State162& weather = frame.state.weather162;
  check(wx::load_demo162(&weather).empty(),
        "frame load authored demo");
  weather.last_status =
      "loaded authored demo (9 preset rows, 8 distinct, "
      "2 curves, 3 transitions, 6 named diagnostics; "
      "authored data only, nothing is simulated)";
  weather.last_error =
      "Weather162ParameterOutOfRange:entity=preset:"
      "subject=broken_preset:field=cloud_permille:"
      "cloud_permille=1200:range=0..1000";
  render_frame162(frame, ui, width, height);
  const wx::Probe162& probe = frame.result.weather162_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.presets_shown == 2 &&
            !frame.result.applied_to_scene &&
            frame.result.draft_valid &&
            probe.preset_count == 9 &&
            probe.curve_count == 2 && probe.key_count == 8 &&
            probe.transition_count == 3 &&
            probe.total_precip_milli_mm_h == 69000 &&
            probe.mean_temperature_milli_c == 12000 &&
            probe.diagnostic_count == 6 &&
            probe.preset_rows.size() == 9 &&
            probe.curve_rows.size() == 2 &&
            probe.transition_rows.size() == 3 &&
            probe.diagnostics.size() == 6 &&
            probe.authored_only,
        "weather162 section inside weather panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_weather=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("weather162_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en weather panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(wx::heal_first162(&weather, nullptr).empty(),
          "frame heal step");
  weather.last_error.clear();
  weather.last_status =
      "all diagnostics healed (cloud clamped to legal "
      "bound, placeholder precipitation authored, "
      "duplicate preset dropped, curve keys sorted, "
      "missing target reassigned, placeholder duration "
      "authored; runtime weather NOT_DONE)";
  render_frame162(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.preset_count == 8 &&
            probe.key_count == 8 &&
            probe.transition_count == 3 &&
            probe.total_precip_milli_mm_h == 70000 &&
            probe.mean_temperature_milli_c == 12000 &&
            probe.summary.status == "ok" &&
            probe.preset_rows[2].preset_id == "steady_rain" &&
            probe.preset_rows[2].category == "rain" &&
            probe.preset_rows[2].status == "ok" &&
            probe.curve_rows[0].curve_id == "day_curve" &&
            probe.curve_rows[0].noon_light_permille == 1000 &&
            probe.transition_rows[0].transition_id ==
                "clear_to_rain",
        "healed weather162 stands in frame, rows read");
  (void)capture("weather162_en_healed.png");

  // Null targets refused by name (legacy paths).
  p78::WeatherResult null_result = p78::draw_weather(
      "Weather###weather", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "weather panel null state refused by name");
  wx::SectionResult162 null_section =
      wx::render_section162(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "weather162 section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance162-20261227";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor162 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
