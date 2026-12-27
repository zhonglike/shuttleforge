// One-hundred-forty-first cut B group: animation
// curve editor upgrade (editor_curve141.h),
// mounted as a section of the existing Sequencer
// panel (panels76 draw_sequencer over
// sequencer56). Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - evaluation: linear lerp, stepped hold,
//     auto Catmull-Rom Hermite, weighted bezier
//     solve (incl. synthesized non-weighted side),
//     end holds, empty-curve default, named
//     refusals leaving the output untouched;
//   - named easing presets: endpoint/monotonic
//     properties, derivative endpoints, preset
//     application converting a segment to fitted
//     weighted bezier (polynomial presets exact);
//   - transactional edits (add/remove/move key,
//     value, tangent mode, handle, preset,
//     rename, default, clear, load text) with
//     named refusals leaving the curve
//     byte-identical;
//   - strict serialization round-trip bit-exact
//     and malformed-input named refusals with the
//     output untouched;
//   - headless Sequencer panel frames (the real
//     draw_sequencer with the curve section
//     inside) CPU-rasterized to PNG evidence.
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: curve persistence NOT_DONE, not
// bound to a sequencer clip channel; real window
// / real click / GPU NOT_VERIFIED (injected
// ImGui IO + CPU rasterisation only). A3
// unauthorized (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor141.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance141-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_curve141.h"
#include "weftforge/editor/editor_panels76.h"
#include "weftforge/editor/editor_recent118.h"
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
bool near(double a, double b, double eps = 1e-9) {
  return std::fabs(a - b) <= eps;
}

namespace c141 = wf::editor::curve141;
namespace p76 = wf::editor::panels76;
namespace seq56 = wf::editor::sequencer56;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;
using c141::EasePreset141;
using c141::TangentMode141;
using c141::TangentSide141;

c141::Key141 make_key(double t, double v,
                      TangentMode141 in_mode,
                      TangentMode141 out_mode) {
  c141::Key141 key;
  key.time_s = t;
  key.value = v;
  key.in_mode = in_mode;
  key.out_mode = out_mode;
  return key;
}

double eval_of(const c141::Curve141& curve, double t,
               const char* what) {
  double value = -12345.0;
  const std::string error =
      c141::evaluate141(curve, t, &value);
  check(error.empty(), what);
  return value;
}

void test_verdict_and_evaluation() {
  check(!c141::kRealWindowVerified &&
            !c141::kRealClickVerified &&
            !c141::kGpuVerified &&
            !c141::kRegisteredAsPanel &&
            c141::kEmbeddedInSequencer &&
            c141::kEditorAppMounted &&
            !c141::kPersistenceDone &&
            !c141::kBoundToClipChannel &&
            c141::kAppPanelCount141 == 68 &&
            !c141::kA3Authorized &&
            !c141::kBeyondUeClaimed,
        "141 verdict flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  const c112::AppCodepoints112 codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114 &&
            codepoints.merge_codepoints.size() == 359,
        "CJK atlas merge 359 ripple zero");
  check(contains(c141::claim_real_gpu141(),
                 "RealGpuNotVerified"),
        "real GPU claim refused by name");

  // Linear segment.
  c141::Curve141 linear;
  linear.name = "Linear";
  linear.keys.push_back(make_key(
      0.0, 0.0, TangentMode141::Linear,
      TangentMode141::Linear));
  linear.keys.push_back(make_key(
      2.0, 4.0, TangentMode141::Linear,
      TangentMode141::Linear));
  check(near(eval_of(linear, 0.5, "linear eval"), 1.0),
        "linear quarter");
  check(near(eval_of(linear, 1.0, "linear eval"), 2.0),
        "linear midpoint");
  check(near(eval_of(linear, -5.0, "hold left"), 0.0),
        "left of first key holds");
  check(near(eval_of(linear, 99.0, "hold right"), 4.0),
        "right of last key holds");

  // Stepped holds the left key until the next key.
  c141::Curve141 stepped;
  stepped.name = "Stepped";
  stepped.keys.push_back(make_key(
      0.0, 1.0, TangentMode141::Stepped,
      TangentMode141::Stepped));
  stepped.keys.push_back(make_key(
      1.0, 3.0, TangentMode141::Stepped,
      TangentMode141::Stepped));
  stepped.keys.push_back(make_key(
      2.0, 2.0, TangentMode141::Stepped,
      TangentMode141::Stepped));
  check(near(eval_of(stepped, 0.999, "stepped eval"), 1.0),
        "stepped holds before key");
  check(near(eval_of(stepped, 1.0, "stepped eval"), 3.0),
        "stepped jumps at key");
  check(near(eval_of(stepped, 1.5, "stepped eval"), 3.0),
        "stepped holds after key");

  // Auto Catmull-Rom: symmetric peak keys give a
  // smooth midpoint above the linear chord ends.
  c141::Curve141 automatic;
  automatic.name = "Auto";
  automatic.keys.push_back(make_key(
      0.0, 0.0, TangentMode141::Auto,
      TangentMode141::Auto));
  automatic.keys.push_back(make_key(
      1.0, 1.0, TangentMode141::Auto,
      TangentMode141::Auto));
  automatic.keys.push_back(make_key(
      2.0, 0.0, TangentMode141::Auto,
      TangentMode141::Auto));
  check(near(eval_of(automatic, 1.0, "auto at key"), 1.0),
        "auto passes through key");
  // Hermite at u=0.5, ma=(1-0)/1=1 (one-sided),
  // mb=(0-0)/2=0: 0.5*0+0.125*1+0.5*1-0.125*0.
  check(near(eval_of(automatic, 0.5, "auto eval"), 0.625),
        "auto hermite midpoint exact");
  check(near(eval_of(automatic, 1.5, "auto eval"), 0.625),
        "auto hermite symmetric");

  // Weighted bezier both sides, handles at thirds
  // with zero dv slope: ease-in-quad shape u^2.
  c141::Curve141 bezier;
  bezier.name = "Bezier";
  c141::Key141 ba = make_key(
      0.0, 0.0, TangentMode141::WeightedBezier,
      TangentMode141::WeightedBezier);
  ba.out_handle.dt = 1.0 / 3.0;
  ba.out_handle.dv = 0.0;
  c141::Key141 bb = make_key(
      1.0, 1.0, TangentMode141::WeightedBezier,
      TangentMode141::WeightedBezier);
  bb.in_handle.dt = 1.0 / 3.0;
  bb.in_handle.dv = 2.0 / 3.0;
  bezier.keys.push_back(ba);
  bezier.keys.push_back(bb);
  check(near(eval_of(bezier, 0.5, "bezier eval"), 0.25,
             1e-9),
        "weighted bezier ease-in-quad midpoint");
  check(near(eval_of(bezier, 0.25, "bezier eval"), 0.0625,
             1e-9),
        "weighted bezier ease-in-quad quarter");

  // Weighted on one side only: the linear side's
  // control point is synthesized; endpoints and
  // monotonicity still hold.
  c141::Curve141 mixed;
  mixed.name = "Mixed";
  c141::Key141 ma = make_key(
      0.0, 0.0, TangentMode141::Linear,
      TangentMode141::WeightedBezier);
  ma.out_handle.dt = 0.1;
  ma.out_handle.dv = 0.0;
  mixed.keys.push_back(ma);
  mixed.keys.push_back(make_key(
      1.0, 1.0, TangentMode141::Linear,
      TangentMode141::Linear));
  const double mixed_mid =
      eval_of(mixed, 0.5, "mixed eval");
  check(mixed_mid > 0.0 && mixed_mid < 0.5,
        "one-sided weighted eases in");
  std::vector<double> samples;
  check(c141::sample141(mixed, 0.0, 1.0, 33, &samples)
                .empty() &&
            samples.size() == 33 &&
            near(samples.front(), 0.0) &&
            near(samples.back(), 1.0),
        "sample endpoints");
  bool monotonic = true;
  for (std::size_t i = 1; i < samples.size(); ++i)
    if (samples[i] < samples[i - 1] - 1e-12)
      monotonic = false;
  check(monotonic, "mixed bezier monotonic");

  // Empty curve reports its default value.
  c141::Curve141 empty;
  empty.name = "Empty";
  empty.default_value = 7.5;
  check(near(eval_of(empty, 3.0, "empty eval"), 7.5),
        "empty curve default value");

  // Named refusals leave the output untouched.
  double out = 42.0;
  check(contains(c141::evaluate141(
                     linear,
                     std::numeric_limits<double>::quiet_NaN(),
                     &out),
                 "EvalTimeNotFinite") &&
            out == 42.0,
        "non-finite eval time refused, out untouched");
  check(contains(c141::evaluate141(linear, 0.5, nullptr),
                 "NullTarget"),
        "null eval target refused");
  c141::Curve141 broken;
  broken.name = "Broken";
  broken.keys.push_back(make_key(
      1.0, 0.0, TangentMode141::Auto,
      TangentMode141::Auto));
  broken.keys.push_back(make_key(
      1.0, 1.0, TangentMode141::Auto,
      TangentMode141::Auto));
  check(contains(c141::evaluate141(broken, 1.0, &out),
                 "KeyTimesNotIncreasing") &&
            out == 42.0,
        "duplicate key times refused at eval");
  std::vector<double> untouched;
  untouched.push_back(9.0);
  check(contains(c141::sample141(linear, 1.0, 1.0, 8,
                                 &untouched),
                 "SampleRangeInvalid") &&
            untouched.size() == 1 && untouched[0] == 9.0,
        "sample range refused, out untouched");
  check(contains(c141::sample141(linear, 0.0, 1.0, 1,
                                 &untouched),
                 "SampleCountInvalid"),
        "sample count refused");
}

void test_presets() {
  const EasePreset141 presets[] = {
      EasePreset141::Linear, EasePreset141::EaseInQuad,
      EasePreset141::EaseOutQuad,
      EasePreset141::EaseInOutQuad,
      EasePreset141::EaseInCubic,
      EasePreset141::EaseOutCubic,
      EasePreset141::EaseInOutCubic,
      EasePreset141::EaseInSine,
      EasePreset141::EaseOutSine,
      EasePreset141::EaseInOutSine,
      EasePreset141::EaseInBack,
      EasePreset141::EaseOutBack,
      EasePreset141::EaseInOutBack};
  for (EasePreset141 preset : presets) {
    double at0 = -1.0;
    double at1 = -1.0;
    EasePreset141 parsed = EasePreset141::Linear;
    check(c141::ease_value141(preset, 0.0, &at0).empty() &&
              near(at0, 0.0, 1e-12) &&
              c141::ease_value141(preset, 1.0, &at1)
                  .empty() &&
              near(at1, 1.0, 1e-12) &&
              c141::parse_ease_preset141(
                  c141::ease_preset_name141(preset),
                  &parsed) &&
              parsed == preset,
          "preset endpoints and name round-trip");
  }
  double value = 0.0;
  check(c141::ease_value141(EasePreset141::EaseInQuad,
                            0.5, &value)
                .empty() &&
            near(value, 0.25),
        "ease_in_quad midpoint");
  check(c141::ease_value141(EasePreset141::EaseOutCubic,
                            0.5, &value)
                .empty() &&
            near(value, 0.875),
        "ease_out_cubic midpoint");
  check(c141::ease_value141(EasePreset141::EaseInOutSine,
                            0.5, &value)
                .empty() &&
            near(value, 0.5, 1e-12),
        "ease_in_out_sine midpoint");
  check(c141::ease_value141(EasePreset141::EaseOutBack,
                            0.7, &value)
                .empty() &&
            value > 1.0,
        "ease_out_back overshoots");
  check(near(c141::ease_derivative141(
                 EasePreset141::EaseInQuad, 0.0),
             0.0) &&
            near(c141::ease_derivative141(
                     EasePreset141::EaseInQuad, 1.0),
                 2.0) &&
            near(c141::ease_derivative141(
                     EasePreset141::EaseOutCubic, 0.0),
                 3.0) &&
            near(c141::ease_derivative141(
                     EasePreset141::EaseOutCubic, 1.0),
                 0.0),
        "preset endpoint derivatives");
  double untouched = 42.0;
  check(contains(c141::ease_value141(
                     EasePreset141::Linear, 1.5,
                     &untouched),
                 "EaseInputOutOfRange") &&
            untouched == 42.0,
        "ease input refused, out untouched");
  check(contains(c141::ease_value141(
                     static_cast<EasePreset141>(99), 0.5,
                     &untouched),
                 "EasePresetInvalid"),
        "invalid preset refused");

  // Applying a polynomial preset reproduces it
  // exactly through the weighted bezier segment.
  c141::CurveState141 state;
  state.curve.name = "Preset";
  state.curve.keys.push_back(make_key(
      0.0, 0.0, TangentMode141::Auto,
      TangentMode141::Auto));
  state.curve.keys.push_back(make_key(
      2.0, 4.0, TangentMode141::Auto,
      TangentMode141::Auto));
  state.selected = 0;
  check(c141::apply_preset141(
            &state, 0, EasePreset141::EaseInOutCubic)
            .empty(),
        "apply ease_in_out_cubic");
  check(state.curve.keys[0].out_mode ==
                TangentMode141::WeightedBezier &&
            state.curve.keys[1].in_mode ==
                TangentMode141::WeightedBezier,
        "preset converts facing sides to weighted");
  check(near(eval_of(state.curve, 1.0, "preset eval"),
             2.0, 1e-9),
        "preset segment midpoint exact");
  // In-out cubic is piecewise, so the fitted
  // single bezier is the smoothstep through the
  // same endpoint derivatives: exact midpoint,
  // quarter at 4 * (3u^2 - 2u^3), u = 0.25.
  check(near(eval_of(state.curve, 0.5, "preset eval"),
             0.625, 1e-9),
        "preset segment quarter fitted smoothstep");
  check(c141::apply_preset141(
            &state, 0, EasePreset141::EaseInCubic)
            .empty() &&
            near(eval_of(state.curve, 1.0, "preset eval"),
                 0.5, 1e-9),
        "single-polynomial preset exact");
  // Sine preset is a fitted approximation: close
  // to the analytic preset, endpoints exact.
  check(c141::apply_preset141(
            &state, 0, EasePreset141::EaseInOutSine)
            .empty(),
        "apply ease_in_out_sine");
  check(near(eval_of(state.curve, 1.0, "sine eval"), 2.0,
             1e-9) &&
            near(eval_of(state.curve, 0.5, "sine eval"),
                 4.0 * c141::ease_value_unchecked141(
                           EasePreset141::EaseInOutSine,
                           0.25),
                 0.05),
        "sine preset fitted closely");
}

void test_transactional_edits() {
  c141::CurveState141 state =
      c141::make_default_state141();
  check(state.curve.keys.size() == 4 &&
            state.selected == 1 &&
            c141::validate_curve141(state.curve).empty(),
        "default curve valid");
  const auto bytes = [&state] {
    return c141::serialize141(state.curve);
  };

  // Add key inserts sorted and selects it.
  check(c141::add_key141(
            &state,
            make_key(1.5, 0.75, TangentMode141::Auto,
                     TangentMode141::Auto))
            .empty() &&
            state.curve.keys.size() == 5 &&
            state.selected == 2 &&
            near(state.curve.keys[2].time_s, 1.5),
        "add key sorted and selected");
  // Duplicate time refused, byte-identical.
  std::string before = bytes();
  const std::int64_t selected_before = state.selected;
  check(contains(c141::add_key141(
                     &state,
                     make_key(1.5, 9.0,
                              TangentMode141::Auto,
                              TangentMode141::Auto)),
                 "KeyTimeDuplicate") &&
            bytes() == before &&
            state.selected == selected_before,
        "duplicate key refused byte-identical");
  // Out-of-range key refused byte-identical.
  check(contains(c141::add_key141(
                     &state,
                     make_key(-1.0, 0.0,
                              TangentMode141::Auto,
                              TangentMode141::Auto)),
                 "KeyTimeOutOfRange") &&
            bytes() == before,
        "negative key time refused byte-identical");
  check(contains(c141::add_key141(
                     &state,
                     make_key(2.5,
                              std::numeric_limits<double>::
                                  infinity(),
                              TangentMode141::Auto,
                              TangentMode141::Auto)),
                 "KeyValueOutOfRange") &&
            bytes() == before,
        "infinite key value refused byte-identical");

  // Move within neighbours works; crossing one
  // refuses and the key stays.
  check(c141::move_key141(&state, 2, 1.25, 0.5).empty() &&
            near(state.curve.keys[2].time_s, 1.25) &&
            near(state.curve.keys[2].value, 0.5),
        "move key inside neighbours");
  before = bytes();
  check(contains(c141::move_key141(&state, 2, 2.5, 0.5),
                 "KeyTimesNotIncreasing") &&
            bytes() == before,
        "move across neighbour refused byte-identical");
  check(contains(c141::move_key141(&state, 99, 0.0, 0.0),
                 "KeyIndexOutOfRange") &&
            bytes() == before,
        "move bad index refused byte-identical");
  check(c141::set_key_value141(&state, 2, 0.6).empty() &&
            near(state.curve.keys[2].value, 0.6),
        "set key value");

  // Tangent mode switch seeds a weighted handle.
  check(c141::set_tangent_mode141(
            &state, 1, TangentSide141::Out,
            TangentMode141::WeightedBezier)
            .empty() &&
            state.curve.keys[1].out_handle.dt > 0.0,
        "weighted switch seeds handle");
  check(c141::set_handle141(&state, 1,
                            TangentSide141::Out, 0.2,
                            0.1)
            .empty() &&
            near(state.curve.keys[1].out_handle.dt, 0.2),
        "set weighted handle");
  before = bytes();
  check(contains(c141::set_handle141(
                     &state, 1, TangentSide141::In, 0.2,
                     0.1),
                 "HandleModeNotWeighted") &&
            bytes() == before,
        "handle on auto side refused byte-identical");
  check(contains(c141::set_handle141(
                     &state, 1, TangentSide141::Out, -0.1,
                     0.0),
                 "HandleTimeNegative") &&
            bytes() == before,
        "negative handle dt refused byte-identical");
  check(contains(c141::set_handle141(
                     &state, 1, TangentSide141::Out, 5.0,
                     0.0),
                 "HandleCrossesNeighbor") &&
            bytes() == before,
        "handle past neighbour refused byte-identical");
  check(contains(c141::set_tangent_mode141(
                     &state, 1, TangentSide141::Out,
                     static_cast<TangentMode141>(42)),
                 "TangentModeInvalid") &&
            bytes() == before,
        "invalid tangent mode refused byte-identical");

  // Preset refusals: last key has no segment; a
  // flat segment cannot take a preset.
  check(contains(c141::apply_preset141(
                     &state, state.curve.keys.size() - 1,
                     EasePreset141::EaseInQuad),
                 "PresetNoSegment") &&
            bytes() == before,
        "preset on last key refused byte-identical");
  c141::CurveState141 flat;
  flat.curve.name = "Flat";
  flat.curve.keys.push_back(make_key(
      0.0, 1.0, TangentMode141::Auto,
      TangentMode141::Auto));
  flat.curve.keys.push_back(make_key(
      1.0, 1.0, TangentMode141::Auto,
      TangentMode141::Auto));
  const std::string flat_before =
      c141::serialize141(flat.curve);
  check(contains(c141::apply_preset141(
                     &flat, 0, EasePreset141::EaseInQuad),
                 "PresetFlatSegment") &&
            c141::serialize141(flat.curve) == flat_before,
        "preset on flat segment refused byte-identical");

  // Rename / default / probe refusals.
  check(c141::rename141(&state, "Hero Curve-2").empty() &&
            state.curve.name == "Hero Curve-2",
        "rename curve");
  before = bytes();
  check(contains(c141::rename141(&state, "bad/name!"),
                 "NameInvalidChar") &&
            bytes() == before,
        "bad name refused byte-identical");
  check(contains(c141::rename141(&state, ""),
                 "NameEmpty") &&
            bytes() == before,
        "empty name refused byte-identical");
  check(c141::set_default_value141(&state, -2.5).empty(),
        "set default value");
  before = bytes();
  check(contains(c141::set_default_value141(
                     &state,
                     std::numeric_limits<double>::quiet_NaN()),
                 "DefaultValueInvalid") &&
            bytes() == before,
        "nan default refused byte-identical");
  check(c141::set_probe_time141(&state, 1.75).empty() &&
            near(state.probe_time_s, 1.75),
        "set probe time");
  check(contains(c141::set_probe_time141(&state, -0.5),
                 "ProbeTimeOutOfRange") &&
            near(state.probe_time_s, 1.75),
        "probe time refused, unchanged");
  check(contains(c141::select_key141(&state, 99),
                 "KeyIndexOutOfRange"),
        "select bad index refused");

  // Remove keys down to empty; selection clamps.
  check(c141::remove_key141(&state, 0).empty() &&
            state.curve.keys.size() == 4,
        "remove key");
  before = bytes();
  check(contains(c141::remove_key141(&state, 99),
                 "KeyIndexOutOfRange") &&
            bytes() == before,
        "remove bad index refused byte-identical");
  check(c141::clear_keys141(&state).empty() &&
            state.curve.keys.empty() &&
            state.selected == -1 &&
            near(eval_of(state.curve, 1.0, "cleared eval"),
                 -2.5),
        "clear keys, default holds");
  check(contains(c141::add_key141(
                     nullptr,
                     make_key(0.0, 0.0,
                              TangentMode141::Auto,
                              TangentMode141::Auto)),
                 "NullTarget"),
        "null state refused");
}

void test_serialization() {
  c141::CurveState141 state =
      c141::make_default_state141();
  check(c141::apply_preset141(
            &state, 1, EasePreset141::EaseOutBack)
            .empty(),
        "serialize fixture preset");
  check(c141::set_tangent_mode141(
            &state, 0, TangentSide141::Out,
            TangentMode141::Stepped)
            .empty(),
        "serialize fixture stepped");
  const std::string text =
      c141::serialize141(state.curve);
  c141::Curve141 parsed;
  check(c141::parse141(text, &parsed).empty(),
        "parse serialized curve");
  check(c141::serialize141(parsed) == text,
        "serialization round-trip byte-exact");
  check(parsed.keys.size() == state.curve.keys.size() &&
            parsed.keys[1].out_handle.dv ==
                state.curve.keys[1].out_handle.dv &&
            parsed.keys[2].in_handle.dt ==
                state.curve.keys[2].in_handle.dt,
        "round-trip handles bit-exact");
  // Empty curve round-trips too.
  c141::Curve141 empty;
  empty.name = "Empty One";
  empty.default_value = 0.1;
  c141::Curve141 empty_parsed;
  check(c141::parse141(c141::serialize141(empty),
                       &empty_parsed)
                .empty() &&
            c141::serialize141(empty_parsed) ==
                c141::serialize141(empty),
        "empty curve round-trip");

  // Malformed inputs refused by name, output
  // untouched.
  const std::string sentinel =
      c141::serialize141(parsed);
  const auto refuse = [&parsed, &sentinel](
                          const std::string& bad,
                          const char* name,
                          const char* what) {
    check(contains(c141::parse141(bad, &parsed), name) &&
              c141::serialize141(parsed) == sentinel,
          what);
  };
  refuse("", "ParseTruncated", "empty text refused");
  refuse("weftforge-curve141 2\nname X\ndefault 0\n"
         "keys 0\nend\n",
         "ParseHeader", "bad version refused");
  refuse("weftforge-curve141 1\nname\ndefault 0\n"
         "keys 0\nend\n",
         "ParseName", "missing name refused");
  refuse("weftforge-curve141 1\nname X\ndefault nan\n"
         "keys 0\nend\n",
         "ParseDefault", "nan default refused");
  refuse("weftforge-curve141 1\nname X\ndefault 0\n"
         "keys -1\nend\n",
         "ParseKeyCount", "negative key count refused");
  refuse("weftforge-curve141 1\nname X\ndefault 0\n"
         "keys 1\nend\n",
         "ParseKeyCountMismatch",
         "count mismatch refused");
  refuse("weftforge-curve141 1\nname X\ndefault 0\n"
         "keys 1\nkey 0 0 auto auto 0 0 0\nend\n",
         "ParseKeyLine", "short key line refused");
  refuse("weftforge-curve141 1\nname X\ndefault 0\n"
         "keys 1\nkey 0x1 0 auto auto 0 0 0 0\nend\n",
         "ParseNumber", "hex number refused");
  refuse("weftforge-curve141 1\nname X\ndefault 0\n"
         "keys 1\nkey inf 0 auto auto 0 0 0 0\nend\n",
         "ParseNumber", "inf number refused");
  refuse("weftforge-curve141 1\nname X\ndefault 0\n"
         "keys 1\nkey 0 0 cubic auto 0 0 0 0\nend\n",
         "ParseTangentMode", "unknown mode refused");
  refuse("weftforge-curve141 1\nname X\ndefault 0\n"
         "keys 0\ndone\n",
         "ParseEnd", "missing end refused");
  refuse(text + "extra\n", "ParseKeyCountMismatch",
         "trailing junk refused");
  refuse("weftforge-curve141 1\nname X\ndefault 0\n"
         "keys 2\nkey 1 0 auto auto 0 0 0 0\n"
         "key 0.5 1 auto auto 0 0 0 0\nend\n",
         "KeyTimesNotIncreasing",
         "unsorted keys refused at parse");
  refuse("weftforge-curve141 1\nname Bad/Name\n"
         "default 0\nkeys 0\nend\n",
         "NameInvalidChar", "bad name refused at parse");

  // load_text commits whole or not at all.
  c141::CurveState141 loaded =
      c141::make_default_state141();
  const std::string loaded_before =
      c141::serialize141(loaded.curve);
  check(contains(c141::load_text141(&loaded, "junk"),
                 "ParseTruncated") &&
            c141::serialize141(loaded.curve) ==
                loaded_before,
        "load junk refused byte-identical");
  check(c141::load_text141(&loaded, text).empty() &&
            c141::serialize141(loaded.curve) == text,
        "load text commits");
}

// ---- Headless frames -----------------------------
// The real Sequencer panel (draw_sequencer) with
// the 141 curve section inside, CPU-rasterized.
// EditorApp::frame needs an RHI device, so this
// is the real panel window, not a captured whole
// EditorApp frame.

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

struct Frame141 {
  p76::SequencerState state;
  seq56::SequencerPanel panel;
  p76::DrawResult result;
};

seq56::SequencerPanel make_sequencer_panel() {
  seq56::SequencerPanel panel;
  seq56::PanelTrack camera;
  camera.id = 1;
  camera.kind = seq56::TrackKind::Camera;
  camera.name = "Camera";
  check(panel.add_track(camera).empty(),
        "frame camera track");
  seq56::PanelTrack transform;
  transform.id = 2;
  transform.kind = seq56::TrackKind::Transform;
  transform.name = "Hero";
  check(panel.add_track(transform).empty(),
        "frame transform track");
  seq56::PanelClip shot;
  shot.id = 11;
  shot.track_id = 1;
  shot.clip.name = "OpeningShot";
  shot.clip.kind = seq56::TrackKind::Camera;
  shot.clip.start_s = 0.0;
  shot.clip.end_s = 3.0;
  std::vector<seq56::SeqKey> fov;
  seq56::SeqKey fov_a;
  fov_a.t = 0.0;
  fov_a.value = 50.0;
  fov.push_back(fov_a);
  seq56::SeqKey fov_b;
  fov_b.t = 3.0;
  fov_b.value = 35.0;
  fov.push_back(fov_b);
  shot.clip.channels["fov_deg"] = fov;
  check(panel.add_clip(shot).empty(), "frame camera clip");
  seq56::PanelClip move;
  move.id = 12;
  move.track_id = 2;
  move.clip.name = "HeroMove";
  move.clip.kind = seq56::TrackKind::Transform;
  move.clip.start_s = 0.5;
  move.clip.end_s = 2.5;
  check(panel.add_clip(move).empty(),
        "frame transform clip");
  check(panel.seek(1.5).ok(), "frame seek playhead");
  return panel;
}

void render_frame141(Frame141& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p76::draw_sequencer(
      "Sequencer###sequencer", &frame.state,
      &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "sequencer panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 900;
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font =
        ui.font_pixels(font_w, font_h);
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

  Frame141 frame;
  frame.panel = make_sequencer_panel();
  // Shape the default curve: ease-out-cubic into
  // the peak, weighted handles visible on the
  // selected key.
  check(c141::apply_preset141(
            &frame.state.curve141, 0,
            EasePreset141::EaseOutCubic)
            .empty(),
        "frame preset segment");
  check(c141::set_tangent_mode141(
            &frame.state.curve141, 2,
            TangentSide141::Out,
            TangentMode141::WeightedBezier)
            .empty(),
        "frame weighted out tangent");
  check(c141::select_key141(&frame.state.curve141, 1)
            .empty(),
        "frame select peak key");
  frame.state.curve141.last_status =
      "preset ease_out_cubic applied to segment 0";
  render_frame141(frame, ui, width, height);
  check(frame.result.visible &&
            frame.result.rows_shown == 2 &&
            frame.result.curve141_probe.drawn &&
            frame.result.curve141_probe.key_count == 4 &&
            frame.result.curve141_probe.selected == 1 &&
            frame.result.curve141_probe
                    .selected_in_mode ==
                "weighted_bezier" &&
            frame.result.curve141_probe.sample_points ==
                160,
        "curve section inside sequencer panel");
  double direct = 0.0;
  check(c141::evaluate141(frame.state.curve141.curve,
                          1.5, &direct)
                .empty() &&
            near(frame.result.curve141_probe
                     .playhead_value,
                 direct) &&
            near(frame.result.curve141_probe.probe_value,
                 direct),
        "probe values match direct evaluate");
  check(contains(frame.result.curve141_probe.footer,
                 "registry=68") &&
            contains(frame.result.curve141_probe.footer,
                     "persistence=NOT_DONE"),
        "footer caliber");
  const std::vector<std::uint8_t> en_image =
      capture("curve141_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en sequencer panel rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              frame.result.curve141_probe.footer.c_str());

  // Named refusal stands in the section; the
  // curve is unchanged.
  const std::string before =
      c141::serialize141(frame.state.curve141.curve);
  const std::string refusal = c141::move_key141(
      &frame.state.curve141, 1, 2.5, 1.0);
  check(contains(refusal, "KeyTimesNotIncreasing") &&
            c141::serialize141(
                frame.state.curve141.curve) == before,
        "frame move refusal named, curve unchanged");
  frame.state.curve141.last_error = refusal;
  render_frame141(frame, ui, width, height);
  check(frame.result.curve141_probe.drawn &&
            c141::serialize141(
                frame.state.curve141.curve) == before,
        "refused move left curve unchanged in frame");
  (void)capture("curve141_en_refused.png");

  // Null state refused by name (legacy path).
  p76::DrawResult null_result = p76::draw_sequencer(
      "Sequencer###sequencer", nullptr, &frame.panel);
  check(contains(null_result.error, "NullRefused"),
        "sequencer null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance141-20261227";
  test_verdict_and_evaluation();
  test_presets();
  test_transactional_edits();
  test_serialization();
  test_frames(dir);
  std::printf("editor141 checks=%d failures=%d\n",
              g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
