// One-hundred-forty-second cut B group: curve141
// bound to a sequencer clip channel
// (editor_curvebind142.h), mounted as a section of
// the existing Sequencer panel (panels76
// draw_sequencer over sequencer56) below the 141
// curve editor section. Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - named curve library transactions (add /
//     replace / remove) with named refusals
//     leaving the state byte-identical;
//   - bind / unbind / rebind transactions: missing
//     clip / channel / curve, already bound, same
//     curve, locked track refused by name;
//   - playhead evaluation: a bound channel reads
//     its curve through curve141 piecewise
//     evaluation (stepped / linear / auto Hermite
//     / weighted bezier) at clip-local time, the
//     legacy SeqKey value reported beside it,
//     unbind restoring legacy evaluation, blended
//     evaluation with fade weights and muted
//     tracks excluded;
//   - dangling references: removing the curve, the
//     clip or the channel keeps the binding row,
//     named, value withheld (no silent legacy
//     fallback), re-adding the curve heals it,
//     unbind / rebind still work on dangling rows;
//   - headless Sequencer panel frames (the real
//     draw_sequencer with the binding section
//     inside) CPU-rasterized to PNG evidence.
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: curve / binding persistence
// NOT_DONE; real window / real click / GPU
// NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor142.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance142-20261227).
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
#include "weftforge/editor/editor_curvebind142.h"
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
namespace cb = wf::editor::curvebind142;
namespace p76 = wf::editor::panels76;
namespace seq56 = wf::editor::sequencer56;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;
using c141::TangentMode141;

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

// Linear fov curve: 60 -> 45 -> 30 over 3s.
c141::Curve141 make_fov_curve() {
  c141::Curve141 curve;
  curve.name = "FovCurve";
  curve.keys.push_back(make_key(0.0, 60.0,
                                TangentMode141::Linear,
                                TangentMode141::Linear));
  curve.keys.push_back(make_key(1.5, 45.0,
                                TangentMode141::Linear,
                                TangentMode141::Linear));
  curve.keys.push_back(make_key(3.0, 30.0,
                                TangentMode141::Linear,
                                TangentMode141::Linear));
  return curve;
}

// One segment of each tangent kind: stepped hold
// 0..0.5, linear 0.5..1.0, auto Hermite 1.0..1.5,
// weighted bezier 1.5..2.0.
c141::Curve141 make_lift_curve() {
  c141::Curve141 curve;
  curve.name = "Lift";
  curve.keys.push_back(make_key(0.0, 0.0,
                                TangentMode141::Stepped,
                                TangentMode141::Stepped));
  curve.keys.push_back(make_key(0.5, 2.0,
                                TangentMode141::Stepped,
                                TangentMode141::Linear));
  curve.keys.push_back(make_key(1.0, 4.0,
                                TangentMode141::Linear,
                                TangentMode141::Auto));
  c141::Key141 peak = make_key(
      1.5, 4.0, TangentMode141::Auto,
      TangentMode141::WeightedBezier);
  peak.out_handle.dt = 0.25;
  peak.out_handle.dv = 1.0;
  curve.keys.push_back(peak);
  c141::Key141 end = make_key(
      2.0, 6.0, TangentMode141::WeightedBezier,
      TangentMode141::Linear);
  end.in_handle.dt = 0.25;
  end.in_handle.dv = 1.0;
  curve.keys.push_back(end);
  return curve;
}

c141::Curve141 make_flat_curve() {
  c141::Curve141 curve;
  curve.name = "Flat";
  curve.keys.push_back(make_key(0.0, 7.0,
                                TangentMode141::Linear,
                                TangentMode141::Linear));
  curve.keys.push_back(make_key(2.0, 7.0,
                                TangentMode141::Linear,
                                TangentMode141::Linear));
  return curve;
}

seq56::SeqKey seq_key(double t, double value) {
  seq56::SeqKey key;
  key.t = t;
  key.value = value;
  return key;
}

// Camera clip 11 (0..3s, fov_deg legacy 50 -> 35),
// Hero clip 12 (0.5..2.5s, pos.y legacy 0 -> 2,
// scale legacy flat 1, ghost empty channel), Hero
// alt clip 13 (0.5..2.5s, pos.y legacy flat 10)
// on its own transform track for blended checks.
seq56::SequencerPanel make_panel() {
  seq56::SequencerPanel panel;
  seq56::PanelTrack camera;
  camera.id = 1;
  camera.kind = seq56::TrackKind::Camera;
  camera.name = "Camera";
  check(panel.add_track(camera).empty(), "fixture camera");
  seq56::PanelTrack hero;
  hero.id = 2;
  hero.kind = seq56::TrackKind::Transform;
  hero.name = "Hero";
  check(panel.add_track(hero).empty(), "fixture hero");
  seq56::PanelTrack alt;
  alt.id = 3;
  alt.kind = seq56::TrackKind::Transform;
  alt.name = "HeroAlt";
  check(panel.add_track(alt).empty(), "fixture alt");

  seq56::PanelClip shot;
  shot.id = 11;
  shot.track_id = 1;
  shot.clip.name = "OpeningShot";
  shot.clip.kind = seq56::TrackKind::Camera;
  shot.clip.start_s = 0.0;
  shot.clip.end_s = 3.0;
  std::vector<seq56::SeqKey> fov;
  fov.push_back(seq_key(0.0, 50.0));
  fov.push_back(seq_key(3.0, 35.0));
  shot.clip.channels["fov_deg"] = fov;
  check(panel.add_clip(shot).empty(), "fixture shot clip");

  seq56::PanelClip move;
  move.id = 12;
  move.track_id = 2;
  move.clip.name = "HeroMove";
  move.clip.kind = seq56::TrackKind::Transform;
  move.clip.start_s = 0.5;
  move.clip.end_s = 2.5;
  std::vector<seq56::SeqKey> pos_y;
  pos_y.push_back(seq_key(0.0, 0.0));
  pos_y.push_back(seq_key(2.0, 2.0));
  move.clip.channels["pos.y"] = pos_y;
  std::vector<seq56::SeqKey> scale;
  scale.push_back(seq_key(0.0, 1.0));
  scale.push_back(seq_key(2.0, 1.0));
  move.clip.channels["scale"] = scale;
  move.clip.channels["ghost"] =
      std::vector<seq56::SeqKey>();
  check(panel.add_clip(move).empty(), "fixture move clip");

  seq56::PanelClip alt_move;
  alt_move.id = 13;
  alt_move.track_id = 3;
  alt_move.clip.name = "HeroAltMove";
  alt_move.clip.kind = seq56::TrackKind::Transform;
  alt_move.clip.start_s = 0.5;
  alt_move.clip.end_s = 2.5;
  std::vector<seq56::SeqKey> alt_y;
  alt_y.push_back(seq_key(0.0, 10.0));
  alt_y.push_back(seq_key(2.0, 10.0));
  alt_move.clip.channels["pos.y"] = alt_y;
  check(panel.add_clip(alt_move).empty(),
        "fixture alt clip");
  check(panel.seek(1.5).ok(), "fixture playhead");
  return panel;
}

cb::BindState142 make_state() {
  cb::BindState142 state;
  check(cb::add_curve142(&state, make_fov_curve()).empty(),
        "fixture add FovCurve");
  check(cb::add_curve142(&state, make_lift_curve()).empty(),
        "fixture add Lift");
  check(cb::add_curve142(&state, make_flat_curve()).empty(),
        "fixture add Flat");
  return state;
}

double direct_eval(const c141::Curve141& curve, double t) {
  double value = -12345.0;
  check(c141::evaluate141(curve, t, &value).empty(),
        "direct curve141 evaluate");
  return value;
}

void test_verdict_and_library() {
  check(!cb::kRealWindowVerified &&
            !cb::kRealClickVerified && !cb::kGpuVerified &&
            !cb::kRegisteredAsPanel &&
            cb::kEmbeddedInSequencer &&
            cb::kEditorAppMounted && !cb::kPersistenceDone &&
            cb::kBoundToClipChannel &&
            cb::kAppPanelCount142 == 68 &&
            !cb::kA3Authorized && !cb::kBeyondUeClaimed,
        "142 verdict flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  const c112::AppCodepoints112 codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114 &&
            codepoints.merge_codepoints.size() == 359,
        "CJK atlas merge 359 ripple zero");
  check(contains(cb::claim_real_gpu142(),
                 "RealGpuNotVerified"),
        "real GPU claim refused by name");

  cb::BindState142 state;
  check(cb::add_curve142(&state, make_fov_curve()).empty() &&
            state.library.size() == 1,
        "library add");
  const std::string before = cb::serialize_bind142(state);
  check(contains(cb::add_curve142(&state, make_fov_curve()),
                 "DuplicateCurveName") &&
            cb::serialize_bind142(state) == before,
        "duplicate curve refused byte-identical");
  c141::Curve141 broken = make_flat_curve();
  broken.name = "Broken";
  broken.keys[1].time_s = 0.0;  // not increasing
  check(!cb::add_curve142(&state, broken).empty() &&
            cb::serialize_bind142(state) == before,
        "invalid curve refused byte-identical");
  check(contains(cb::add_curve142(nullptr, make_flat_curve()),
                 "NullTarget"),
        "add null refused by name");
  check(contains(cb::replace_curve142(&state,
                                      make_flat_curve()),
                 "CurveMissing") &&
            cb::serialize_bind142(state) == before,
        "replace missing refused byte-identical");
  c141::Curve141 reshaped = make_fov_curve();
  reshaped.keys[1].value = 40.0;
  check(cb::replace_curve142(&state, reshaped).empty() &&
            near(direct_eval(*cb::find_curve142(state,
                                                "FovCurve"),
                             1.5),
                 40.0),
        "replace stored curve reshapes it");
  check(contains(cb::remove_curve142(&state, "Nope"),
                 "CurveMissing"),
        "remove missing refused by name");
  check(cb::remove_curve142(&state, "FovCurve").empty() &&
            state.library.empty(),
        "library remove");

  // Capacity is a named refusal, not a silent drop.
  cb::BindState142 full;
  for (std::size_t i = 0; i < cb::kMaxCurves142; ++i) {
    c141::Curve141 curve = make_flat_curve();
    curve.name = "C" + std::to_string(i);
    check(cb::add_curve142(&full, curve).empty(),
          "library fill");
  }
  c141::Curve141 extra = make_flat_curve();
  extra.name = "OneTooMany";
  check(contains(cb::add_curve142(&full, extra),
                 "TooManyCurves") &&
            full.library.size() == cb::kMaxCurves142,
        "library capacity refused by name");

  // Structural validation: duplicate binding rows
  // refused; a dangling reference is legal state.
  cb::BindState142 dup = make_state();
  cb::ChannelBinding142 row;
  row.clip_id = 11;
  row.channel = "fov_deg";
  row.curve_name = "FovCurve";
  dup.bindings.push_back(row);
  dup.bindings.push_back(row);
  check(contains(cb::validate_bind_state142(dup),
                 "DuplicateBinding"),
        "duplicate binding row refused");
  cb::BindState142 dangling = make_state();
  row.curve_name = "GoneCurve";
  dangling.bindings.push_back(row);
  check(cb::validate_bind_state142(dangling).empty(),
        "dangling reference is legal state");
  check(contains(cb::serialize_bind142(dangling),
                 "bind 11 fov_deg GoneCurve"),
        "serialize keeps dangling row");
}

void test_bind_transactions() {
  seq56::SequencerPanel panel = make_panel();
  cb::BindState142 state = make_state();
  check(cb::bind142(&state, panel, 11, "fov_deg",
                    "FovCurve")
            .empty() &&
            state.bindings.size() == 1,
        "bind fov_deg to FovCurve");
  const std::string before = cb::serialize_bind142(state);
  const std::string again = cb::bind142(
      &state, panel, 11, "fov_deg", "Flat");
  check(contains(again, "AlreadyBound") &&
            contains(again, "bound_curve=FovCurve") &&
            cb::serialize_bind142(state) == before,
        "second bind refused, bound curve named");
  check(contains(cb::bind142(&state, panel, 99, "fov_deg",
                             "Flat"),
                 "ClipMissing") &&
            cb::serialize_bind142(state) == before,
        "bind missing clip refused byte-identical");
  check(contains(cb::bind142(&state, panel, 11, "nope",
                             "Flat"),
                 "ChannelMissing") &&
            cb::serialize_bind142(state) == before,
        "bind missing channel refused byte-identical");
  check(contains(cb::bind142(&state, panel, 12, "pos.y",
                             "Nope"),
                 "CurveMissing") &&
            cb::serialize_bind142(state) == before,
        "bind missing curve refused byte-identical");
  check(contains(cb::bind142(&state, panel, 0, "pos.y",
                             "Flat"),
                 "BindingClipIdZero"),
        "bind clip id zero refused by name");
  check(contains(cb::bind142(&state, panel, 12, "",
                             "Flat"),
                 "ChannelNameInvalid"),
        "bind empty channel refused by name");
  check(contains(cb::bind142(nullptr, panel, 12, "pos.y",
                             "Flat"),
                 "NullTarget"),
        "bind null refused by name");

  // Locked track refuses bind / rebind / unbind.
  check(panel.set_track_locked(2, true).empty(),
        "lock hero track");
  check(contains(cb::bind142(&state, panel, 12, "pos.y",
                             "Lift"),
                 "TrackLocked") &&
            cb::serialize_bind142(state) == before,
        "bind on locked track refused byte-identical");
  check(panel.set_track_locked(2, false).empty(),
        "unlock hero track");
  check(cb::bind142(&state, panel, 12, "pos.y", "Lift")
            .empty(),
        "bind pos.y to Lift after unlock");

  check(contains(cb::rebind142(&state, panel, 12, "scale",
                               "Flat"),
                 "NotBound"),
        "rebind unbound refused by name");
  check(contains(cb::rebind142(&state, panel, 12, "pos.y",
                               "Lift"),
                 "AlreadyBoundToCurve"),
        "rebind same curve refused by name");
  const std::string bound_before =
      cb::serialize_bind142(state);
  check(contains(cb::rebind142(&state, panel, 12, "pos.y",
                               "Nope"),
                 "CurveMissing") &&
            cb::serialize_bind142(state) == bound_before,
        "rebind missing curve refused byte-identical");
  check(cb::rebind142(&state, panel, 12, "pos.y", "Flat")
            .empty() &&
            cb::find_binding142(state, 12, "pos.y")
                    ->curve_name == "Flat",
        "rebind changes the named curve");
  check(cb::rebind142(&state, panel, 12, "pos.y", "Lift")
            .empty(),
        "rebind back to Lift");

  check(contains(cb::unbind142(&state, panel, 12, "scale"),
                 "NotBound"),
        "unbind unbound refused by name");
  check(panel.set_track_locked(2, true).empty(),
        "lock hero track again");
  check(contains(cb::unbind142(&state, panel, 12, "pos.y"),
                 "TrackLocked"),
        "unbind on locked track refused by name");
  check(panel.set_track_locked(2, false).empty(),
        "unlock hero track again");
  check(cb::unbind142(&state, panel, 12, "pos.y").empty() &&
            cb::find_binding142(state, 12, "pos.y") ==
                nullptr,
        "unbind removes the row");
}

void test_evaluation() {
  seq56::SequencerPanel panel = make_panel();
  cb::BindState142 state = make_state();

  // Unbound: legacy SeqKey evaluation at playhead.
  cb::ChannelEval142 eval = cb::evaluate_channel142(
      panel, state, 11, "fov_deg", 1.5);
  check(eval.error.empty() && !eval.bound &&
            eval.value_valid && near(eval.value, 42.5) &&
            eval.source == "legacy_keys" &&
            eval.clip_active && near(eval.local_t, 1.5),
        "unbound channel reads legacy keys");

  // Bound: curve141 value at clip-local time, the
  // legacy value reported beside it, not blended.
  check(cb::bind142(&state, panel, 11, "fov_deg",
                    "FovCurve")
            .empty(),
        "bind for evaluation");
  eval = cb::evaluate_channel142(panel, state, 11,
                                 "fov_deg", 1.5);
  check(eval.error.empty() && eval.bound &&
            eval.value_valid && near(eval.value, 45.0) &&
            eval.source == "curve:FovCurve" &&
            eval.has_legacy && near(eval.legacy_value, 42.5),
        "bound channel reads curve at playhead");
  check(near(cb::evaluate_channel142(panel, state, 11,
                                     "fov_deg", 0.75)
                 .value,
             52.5),
        "bound linear segment quarter");

  // Every tangent kind through the binding, at
  // global times offset by the clip start (0.5s):
  // stepped hold, linear, auto Hermite and
  // weighted bezier all equal direct curve141
  // evaluation at the clip-local time.
  check(cb::bind142(&state, panel, 12, "pos.y", "Lift")
            .empty(),
        "bind Lift for tangent kinds");
  const c141::Curve141 lift = make_lift_curve();
  const double locals[6] = {0.25, 0.75, 1.25,
                            1.75, 0.5,  2.0};
  for (double local : locals) {
    const cb::ChannelEval142 at =
        cb::evaluate_channel142(panel, state, 12, "pos.y",
                                0.5 + local);
    check(at.value_valid &&
              near(at.value, direct_eval(lift, local),
                   1e-12) &&
              near(at.local_t, local),
          "bound value equals curve141 at local time");
  }
  check(near(cb::evaluate_channel142(panel, state, 12,
                                     "pos.y", 0.75)
                 .value,
             0.0),
        "stepped segment holds left key through binding");
  check(near(cb::evaluate_channel142(panel, state, 12,
                                     "pos.y", 1.25)
                 .value,
             3.0),
        "linear segment lerps through binding");

  // Outside the clip range the curve end values
  // hold but the clip reports inactive, weight 0.
  eval = cb::evaluate_channel142(panel, state, 12, "pos.y",
                                 0.0);
  check(eval.value_valid && !eval.clip_active &&
            near(eval.weight, 0.0) && near(eval.value, 0.0),
        "before clip: inactive, curve start holds");
  eval = cb::evaluate_channel142(panel, state, 12, "pos.y",
                                 4.0);
  check(eval.value_valid && !eval.clip_active &&
            near(eval.value, 6.0),
        "after clip: inactive, curve end holds");

  // Replacing the stored curve reshapes bound
  // evaluation; rebinding swaps the source;
  // unbinding restores legacy evaluation.
  c141::Curve141 reshaped = make_fov_curve();
  reshaped.keys[1].value = 40.0;
  check(cb::replace_curve142(&state, reshaped).empty() &&
            near(cb::evaluate_channel142(panel, state, 11,
                                         "fov_deg", 1.5)
                     .value,
                 40.0),
        "replace stored curve reshapes bound value");
  check(cb::rebind142(&state, panel, 11, "fov_deg", "Flat")
            .empty() &&
            near(cb::evaluate_channel142(panel, state, 11,
                                         "fov_deg", 1.5)
                     .value,
                 7.0),
        "rebind swaps evaluated curve");
  check(cb::unbind142(&state, panel, 11, "fov_deg")
            .empty() &&
            near(cb::evaluate_channel142(panel, state, 11,
                                         "fov_deg", 1.5)
                     .value,
                 42.5),
        "unbind restores legacy evaluation");

  // Empty legacy channel: named unbound, but a
  // bound curve gives it a value.
  eval = cb::evaluate_channel142(panel, state, 12, "ghost",
                                 1.5);
  check(contains(eval.error, "ChannelEmpty") &&
            !eval.value_valid,
        "empty channel named when unbound");
  check(cb::bind142(&state, panel, 12, "ghost", "Flat")
            .empty(),
        "bind empty channel");
  eval = cb::evaluate_channel142(panel, state, 12, "ghost",
                                 1.5);
  check(eval.value_valid && near(eval.value, 7.0) &&
            !eval.has_legacy,
        "bound empty channel reads curve");

  // Named refusals in evaluation itself.
  check(contains(cb::evaluate_channel142(panel, state, 99,
                                         "pos.y", 1.5)
                     .error,
                 "ClipMissing"),
        "evaluate missing clip named");
  check(contains(cb::evaluate_channel142(panel, state, 12,
                                         "nope", 1.5)
                     .error,
                 "ChannelMissing"),
        "evaluate missing channel named");
  check(contains(cb::evaluate_channel142(
                     panel, state, 12, "pos.y",
                     std::numeric_limits<double>::quiet_NaN())
                     .error,
                 "EvalTimeNotFinite"),
        "evaluate NaN time named");
  check(panel.set_track_muted(2, true).empty(),
        "mute hero track");
  eval = cb::evaluate_channel142(panel, state, 12, "pos.y",
                                 1.5);
  check(eval.track_muted && eval.value_valid,
        "muted flag reported, value still computed");
  check(panel.set_track_muted(2, false).empty(),
        "unmute hero track");
}

void test_dangling() {
  seq56::SequencerPanel panel = make_panel();
  cb::BindState142 state = make_state();
  check(cb::bind142(&state, panel, 11, "fov_deg",
                    "FovCurve")
            .empty(),
        "dangling fixture bind fov");
  check(cb::bind142(&state, panel, 12, "pos.y", "Lift")
            .empty(),
        "dangling fixture bind pos.y");

  // Removing the curve keeps the row, named, with
  // the value withheld -- no silent legacy
  // fallback -- while the other row still reads.
  check(cb::remove_curve142(&state, "FovCurve").empty(),
        "remove bound curve");
  std::vector<cb::BindingRow142> rows =
      cb::binding_rows142(panel, state, 1.5);
  check(rows.size() == 2, "dangling row not dropped");
  check(rows[0].eval.dangling &&
            contains(rows[0].eval.error, "DanglingCurve") &&
            contains(rows[0].eval.error, "curve=FovCurve") &&
            !rows[0].eval.value_valid &&
            rows[0].eval.has_legacy &&
            near(rows[0].eval.legacy_value, 42.5) &&
            rows[0].curve_name == "FovCurve",
        "dangling curve row named, value withheld");
  check(rows[1].eval.value_valid &&
            near(rows[1].eval.value, 4.0),
        "sibling row unaffected by dangling");
  check(cb::dangling_count142(panel, state, 1.5) == 1,
        "dangling count");
  check(contains(cb::describe142(panel, state),
                 "dangling=1") &&
            contains(cb::describe142(panel, state),
                     "clip_binding=BOUND") &&
            contains(cb::describe142(panel, state),
                     "persistence=NOT_DONE"),
        "describe reports dangling and caliber");

  // Re-adding a curve of that name heals the row.
  check(cb::add_curve142(&state, make_fov_curve()).empty(),
        "re-add curve heals");
  rows = cb::binding_rows142(panel, state, 1.5);
  check(!rows[0].eval.dangling && rows[0].eval.value_valid &&
            near(rows[0].eval.value, 45.0),
        "healed row evaluates again");

  // Removing the clip keeps its row as dangling;
  // unbind still cleans it up.
  check(panel.remove_clip(11).ok(), "remove bound clip");
  rows = cb::binding_rows142(panel, state, 1.5);
  check(rows.size() == 2 && rows[0].eval.dangling &&
            contains(rows[0].eval.error, "DanglingClip") &&
            rows[0].clip_name.empty(),
        "dangling clip row named, not dropped");
  check(cb::unbind142(&state, panel, 11, "fov_deg")
            .empty() &&
            state.bindings.size() == 1,
        "unbind dangling clip row");

  // Removing every key of the channel erases the
  // channel in sequencer56; the row dangles by
  // name, rebind repairs the curve reference but
  // not the missing channel, unbind cleans up.
  check(panel.remove_key(12, "pos.y", 0.0).empty() &&
            panel.remove_key(12, "pos.y", 2.0).empty(),
        "remove channel keys");
  rows = cb::binding_rows142(panel, state, 1.5);
  check(rows.size() == 1 && rows[0].eval.dangling &&
            contains(rows[0].eval.error,
                     "DanglingChannel"),
        "dangling channel row named, not dropped");
  check(cb::rebind142(&state, panel, 12, "pos.y", "Flat")
            .empty(),
        "rebind dangling channel row");
  rows = cb::binding_rows142(panel, state, 1.5);
  check(rows[0].eval.dangling &&
            rows[0].curve_name == "Flat",
        "rebound row still dangling on channel");
  check(cb::unbind142(&state, panel, 12, "pos.y").empty() &&
            state.bindings.empty(),
        "unbind dangling channel row");
}

void test_blended() {
  seq56::SequencerPanel panel = make_panel();
  cb::BindState142 state = make_state();
  // Both transform clips cover t=1.5 at weight 1:
  // legacy 1.0 and 10 blend to 5.5.
  cb::BlendedEval142 blended = cb::evaluate_blended142(
      panel, state, seq56::TrackKind::Transform, "pos.y",
      1.5);
  check(blended.has_value && near(blended.value, 5.5) &&
            blended.contributors == 2 &&
            blended.dangling_skipped == 0,
        "blended legacy channels");
  check(cb::bind142(&state, panel, 12, "pos.y", "Flat")
            .empty(),
        "bind for blended");
  blended = cb::evaluate_blended142(
      panel, state, seq56::TrackKind::Transform, "pos.y",
      1.5);
  check(blended.has_value && near(blended.value, 8.5) &&
            blended.contributors == 2,
        "blended bound curve with legacy sibling");
  check(panel.set_track_muted(3, true).empty(),
        "mute alt track");
  blended = cb::evaluate_blended142(
      panel, state, seq56::TrackKind::Transform, "pos.y",
      1.5);
  check(blended.has_value && near(blended.value, 7.0) &&
            blended.contributors == 1,
        "blended excludes muted track");
  // Dangling contributor skipped and counted; with
  // the sibling muted nothing remains and the
  // dangling name is the result.
  check(cb::remove_curve142(&state, "Flat").empty(),
        "remove curve for blended dangling");
  blended = cb::evaluate_blended142(
      panel, state, seq56::TrackKind::Transform, "pos.y",
      1.5);
  check(!blended.has_value &&
            blended.dangling_skipped == 1 &&
            contains(blended.error, "DanglingCurve"),
        "blended dangling skipped, named, no fallback");
  check(panel.set_track_muted(3, false).empty(),
        "unmute alt track");
  blended = cb::evaluate_blended142(
      panel, state, seq56::TrackKind::Transform, "pos.y",
      1.5);
  check(blended.has_value && near(blended.value, 10.0) &&
            blended.contributors == 1 &&
            blended.dangling_skipped == 1,
        "blended sibling carries, dangling counted");
  // No clip covers t=9: no value, no invented one.
  blended = cb::evaluate_blended142(
      panel, state, seq56::TrackKind::Transform, "pos.y",
      9.0);
  check(!blended.has_value && blended.error.empty() &&
            blended.contributors == 0,
        "blended outside clips has no value");
  // Fade weights normalize: clip 22 fades in over
  // 1s, so at t=1.0 its weight is smoothstep(0.5)
  // = 0.5 against clip 21's bound flat 7 at
  // weight 1: (7 + 0.5*10) / 1.5 = 8.
  seq56::SequencerPanel fade_panel;
  seq56::PanelTrack fade_track;
  fade_track.id = 1;
  fade_track.kind = seq56::TrackKind::Transform;
  fade_track.name = "Fade";
  check(fade_panel.add_track(fade_track).empty(),
        "fade fixture track");
  seq56::PanelClip fade_a;
  fade_a.id = 21;
  fade_a.track_id = 1;
  fade_a.clip.name = "FadeA";
  fade_a.clip.kind = seq56::TrackKind::Transform;
  fade_a.clip.start_s = 0.0;
  fade_a.clip.end_s = 2.0;
  std::vector<seq56::SeqKey> fade_a_keys;
  fade_a_keys.push_back(seq_key(0.0, 0.0));
  fade_a_keys.push_back(seq_key(2.0, 0.0));
  fade_a.clip.channels["pos.y"] = fade_a_keys;
  check(fade_panel.add_clip(fade_a).empty(),
        "fade fixture clip a");
  seq56::PanelClip fade_b;
  fade_b.id = 22;
  fade_b.track_id = 1;
  fade_b.clip.name = "FadeB";
  fade_b.clip.kind = seq56::TrackKind::Transform;
  fade_b.clip.start_s = 0.5;
  fade_b.clip.end_s = 2.5;
  fade_b.clip.fade_in_s = 1.0;
  std::vector<seq56::SeqKey> fade_b_keys;
  fade_b_keys.push_back(seq_key(0.0, 10.0));
  fade_b_keys.push_back(seq_key(2.0, 10.0));
  fade_b.clip.channels["pos.y"] = fade_b_keys;
  check(fade_panel.add_clip(fade_b).empty(),
        "fade fixture clip b");
  cb::BindState142 fade_state = make_state();
  check(cb::bind142(&fade_state, fade_panel, 21, "pos.y",
                    "Flat")
            .empty(),
        "fade fixture bind");
  blended = cb::evaluate_blended142(
      fade_panel, fade_state, seq56::TrackKind::Transform,
      "pos.y", 1.0);
  check(blended.has_value && near(blended.value, 8.0) &&
            blended.contributors == 2,
        "blended fade weights normalize");
  check(contains(cb::evaluate_blended142(
                     panel, state,
                     seq56::TrackKind::Transform, "pos.y",
                     std::numeric_limits<double>::infinity())
                     .error,
                 "EvalTimeNotFinite"),
        "blended infinite time named");
}

// ---- Headless frames -----------------------------
// The real Sequencer panel (draw_sequencer) with
// the 141 curve section and the 142 binding
// section inside, CPU-rasterized.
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

struct Frame142 {
  p76::SequencerState state;
  seq56::SequencerPanel panel;
  p76::DrawResult result;
};

void render_frame142(Frame142& frame, UiContext& ui,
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
  const int height = 1250;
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

  Frame142 frame;
  frame.panel = make_panel();
  // The seeded library holds the 141 default
  // curve; store the two fixture curves beside it
  // and bind both channels. The editor curve
  // shows Lift so the 141 section and the binding
  // rows tell the same story.
  cb::BindState142& bind_state = frame.state.curvebind142;
  check(cb::add_curve142(&bind_state, make_fov_curve())
            .empty(),
        "frame store FovCurve");
  check(cb::add_curve142(&bind_state, make_lift_curve())
            .empty(),
        "frame store Lift");
  check(c141::load_text141(
            &frame.state.curve141,
            c141::serialize141(make_lift_curve()))
            .empty(),
        "frame editor curve is Lift");
  check(cb::bind142(&bind_state, frame.panel, 11,
                    "fov_deg", "FovCurve")
            .empty(),
        "frame bind fov_deg");
  check(cb::bind142(&bind_state, frame.panel, 12, "pos.y",
                    "Lift")
            .empty(),
        "frame bind pos.y");
  bind_state.ui_clip_id = 12;
  bind_state.ui_channel = "pos.y";
  bind_state.ui_curve = "Lift";
  bind_state.last_status =
      "bound clip 12 channel pos.y -> Lift";
  render_frame142(frame, ui, width, height);
  const cb::Probe142& probe =
      frame.result.curvebind142_probe;
  check(frame.result.visible &&
            frame.result.rows_shown == 3 &&
            frame.result.curve141_probe.drawn && probe.drawn &&
            probe.curve_count == 3 &&
            probe.binding_count == 2 &&
            probe.dangling_count == 0 &&
            probe.rows.size() == 2 &&
            probe.ui_clip_id == 12 &&
            probe.ui_channel == "pos.y" &&
            probe.ui_curve == "Lift",
        "binding section inside sequencer panel");
  check(probe.rows[0].eval.value_valid &&
            near(probe.rows[0].eval.value, 45.0) &&
            probe.rows[1].eval.value_valid &&
            near(probe.rows[1].eval.value, 4.0) &&
            near(probe.rows[1].eval.legacy_value, 1.0),
        "frame rows evaluate bound curves at playhead");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer, "clip_binding=BOUND") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber");
  const std::vector<std::uint8_t> en_image =
      capture("curvebind142_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en sequencer panel rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              probe.footer.c_str());

  // Removing the bound curve leaves its row in the
  // panel, named dangling, value withheld; the
  // sibling row still evaluates.
  check(cb::remove_curve142(&bind_state, "FovCurve")
            .empty(),
        "frame remove bound curve");
  bind_state.last_status.clear();
  bind_state.last_error =
      cb::binding_rows142(frame.panel, bind_state, 1.5)[0]
          .eval.error;
  render_frame142(frame, ui, width, height);
  check(probe.drawn && probe.binding_count == 2 &&
            probe.dangling_count == 1 &&
            probe.rows.size() == 2 &&
            probe.rows[0].eval.dangling &&
            contains(probe.rows[0].eval.error,
                     "DanglingCurve") &&
            !probe.rows[0].eval.value_valid &&
            probe.rows[1].eval.value_valid,
        "dangling row stands in frame, sibling reads");
  (void)capture("curvebind142_en_dangling.png");

  // Null targets refused by name (legacy paths).
  p76::DrawResult null_result = p76::draw_sequencer(
      "Sequencer###sequencer", nullptr, &frame.panel);
  check(contains(null_result.error, "NullRefused"),
        "sequencer null state refused by name");
  check(contains(cb::render_section142(nullptr,
                                       &frame.state.curve141,
                                       &frame.panel)
                     .error,
                 "NullTarget"),
        "binding section null refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance142-20261227";
  test_verdict_and_library();
  test_bind_transactions();
  test_evaluation();
  test_dangling();
  test_blended();
  test_frames(dir);
  std::printf("editor142 checks=%d failures=%d\n",
              g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
