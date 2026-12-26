// Fifty-seventh cut: editor step 7 data layers --
// terrain brush (height raise/lower/smooth/flatten,
// weight painting with renormalisation, falloff curves,
// radius/strength validation, exact undo/redo restore,
// out-of-bounds clamp report), particle panel (emitter
// parameter ranges, colour curve, deterministic capped
// software preview descriptor, real-GPU claim always
// refused), animation blueprint state machine (parameter
// comparison conditions, normalised blend weights,
// deterministic advance, unreachable report, illegal
// transition refusal). Own main, single TU, header-only.
// Real-window GUI / mouse / real GPU / real skeletal
// playback NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_editor57.cpp -o /tmp/t57editor
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/editor/editor_anim_blueprint57.h"
#include "weftforge/editor/editor_particle_panel57.h"
#include "weftforge/editor/editor_terrain_brush57.h"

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

// ---- terrain brush --------------------------------------------
using namespace wf::editor::terrain57;

void test_terrain() {
  check(!kRealWindowVerified && !kRealMouseVerified &&
            !kRealGpuVerified,
        "terrain57 not verified flags");
  check(near(falloff_weight(FalloffCurve::Linear, 0.0), 1.0) &&
            near(falloff_weight(FalloffCurve::Linear, 0.5), 0.5) &&
            near(falloff_weight(FalloffCurve::Linear, 1.0), 0.0),
        "linear falloff");
  check(near(falloff_weight(FalloffCurve::Smooth, 0.0), 1.0) &&
            near(falloff_weight(FalloffCurve::Smooth, 0.5), 0.5) &&
            falloff_weight(FalloffCurve::Smooth, 0.25) > 0.75,
        "smooth falloff eases");
  check(near(falloff_weight(FalloffCurve::Constant, 0.99), 1.0) &&
            near(falloff_weight(FalloffCurve::Constant, 1.0), 0.0),
        "constant falloff rim");
  check(falloff_weight(FalloffCurve::Linear,
                       std::numeric_limits<double>::quiet_NaN()) ==
            0.0,
        "falloff NaN zero");

  TerrainBrushDoc doc;
  BrushSettings raise;
  raise.mode = BrushMode::Raise;
  raise.falloff = FalloffCurve::Constant;
  raise.radius_cells = 1.5;
  raise.strength = 2.0;
  check(contains(doc.apply_stroke(2, 2, raise).error,
                 "TerrainBrushGridNotInitialized"),
        "stroke before init named");
  check(contains(doc.init(0, 4, 2), "TerrainBrushGridSizeInvalid"),
        "zero width named");
  check(contains(doc.init(4, 4, 0),
                 "TerrainBrushLayerCountInvalid"),
        "zero layers named");
  check(contains(doc.init(4, 4, 99),
                 "TerrainBrushLayerCountInvalid"),
        "too many layers named");
  check(contains(doc.init(4, 4, 2, 5.0, 5.0),
                 "TerrainBrushHeightRangeInvalid"),
        "empty height range named");
  check(doc.init(9, 9, 3, -10.0, 10.0).empty(), "init ok");
  check(near(doc.height_at(4, 4), 0.0) &&
            near(doc.weight_at(4, 4, 0), 1.0) &&
            near(doc.weight_at(4, 4, 2), 0.0),
        "initial height and weights");
  std::string err;
  (void)doc.height_at(99, 0, &err);
  check(contains(err, "TerrainBrushCellOutOfRange"),
        "height read out of range named");
  (void)doc.weight_at(0, 0, 7, &err);
  check(contains(err, "TerrainBrushLayerOutOfRange"),
        "weight read bad layer named");

  // Settings validation.
  BrushSettings bad = raise;
  bad.radius_cells = 0.0;
  check(contains(doc.apply_stroke(4, 4, bad).error,
                 "TerrainBrushRadiusInvalid"),
        "zero radius named");
  bad.radius_cells = -1.0;
  check(contains(doc.apply_stroke(4, 4, bad).error,
                 "TerrainBrushRadiusInvalid"),
        "negative radius named");
  bad.radius_cells = kMaxRadiusCells + 1.0;
  check(contains(doc.apply_stroke(4, 4, bad).error,
                 "TerrainBrushRadiusInvalid"),
        "huge radius named");
  bad = raise;
  bad.strength = 0.0;
  check(contains(doc.apply_stroke(4, 4, bad).error,
                 "TerrainBrushStrengthInvalid"),
        "zero strength named");
  bad.strength = std::numeric_limits<double>::quiet_NaN();
  check(contains(doc.apply_stroke(4, 4, bad).error,
                 "TerrainBrushStrengthInvalid"),
        "NaN strength named");
  bad = raise;
  bad.mode = BrushMode::Flatten;
  bad.flatten_height =
      std::numeric_limits<double>::infinity();
  check(contains(doc.apply_stroke(4, 4, bad).error,
                 "TerrainBrushFlattenHeightNotFinite"),
        "infinite flatten height named");
  bad = raise;
  bad.mode = BrushMode::PaintWeight;
  bad.target_layer = 3;
  check(contains(doc.apply_stroke(4, 4, bad).error,
                 "TerrainBrushLayerOutOfRange"),
        "paint bad layer named");
  check(contains(doc.apply_stroke(
                     std::numeric_limits<double>::quiet_NaN(), 4,
                     raise)
                     .error,
                 "TerrainBrushCenterNotFinite"),
        "NaN centre named");
  check(doc.undo_depth() == 0, "refused strokes push no undo");

  // Raise with constant falloff: 3x3 block +2.
  StrokeResult r = doc.apply_stroke(4, 4, raise);
  check(r.ok() && r.affected_cells == 9 &&
            r.out_of_bounds_cells == 0 &&
            r.height_clamped_cells == 0,
        "raise stroke report");
  check(near(doc.height_at(4, 4), 2.0) &&
            near(doc.height_at(3, 3), 2.0) &&
            near(doc.height_at(2, 4), 0.0),
        "raise heights");
  check(doc.undo_depth() == 1, "undo pushed");

  // Lower partially back, then exact undo/redo.
  BrushSettings lower = raise;
  lower.mode = BrushMode::Lower;
  lower.strength = 0.5;
  check(doc.apply_stroke(4, 4, lower).ok() &&
            near(doc.height_at(4, 4), 1.5),
        "lower stroke");
  check(doc.undo().ok() && doc.height_at(4, 4) == 2.0,
        "undo exact restore");
  check(doc.redo().ok() && doc.height_at(4, 4) == 1.5,
        "redo exact restore");
  check(doc.undo().ok() && doc.undo().ok() &&
            doc.height_at(4, 4) == 0.0 && doc.undo_depth() == 0,
        "undo to start exact");
  check(contains(doc.undo().error, "TerrainBrushUndoStackEmpty"),
        "undo empty named");
  // A fresh stroke clears redo.
  check(doc.apply_stroke(4, 4, raise).ok() &&
            doc.redo_depth() == 0,
        "new stroke clears redo");
  check(contains(doc.redo().error, "TerrainBrushRedoStackEmpty"),
        "redo empty named");

  // Flatten towards a target with full blend.
  BrushSettings flat;
  flat.mode = BrushMode::Flatten;
  flat.falloff = FalloffCurve::Constant;
  flat.radius_cells = 1.5;
  flat.strength = 1.0;
  flat.flatten_height = 7.0;
  check(doc.apply_stroke(4, 4, flat).ok() &&
            near(doc.height_at(4, 4), 7.0),
        "flatten to target");
  check(doc.undo().ok() && doc.height_at(4, 4) == 2.0,
        "flatten undo exact");

  // Smooth pulls a spike towards its neighbourhood.
  TerrainBrushDoc spike;
  (void)spike.init(5, 5, 1);
  (void)spike.set_height_at(2, 2, 9.0);
  BrushSettings smooth;
  smooth.mode = BrushMode::Smooth;
  smooth.falloff = FalloffCurve::Constant;
  smooth.radius_cells = 0.6;
  smooth.strength = 1.0;
  check(spike.apply_stroke(2, 2, smooth).ok() &&
            near(spike.height_at(2, 2), 1.0),
        "smooth spike to 3x3 average");
  check(spike.undo().ok() && spike.height_at(2, 2) == 9.0,
        "smooth undo exact");
  check(contains(spike.set_height_at(9, 0, 1.0),
                 "TerrainBrushCellOutOfRange"),
        "set height out of range named");
  check(contains(spike.set_height_at(
                     0, 0,
                     std::numeric_limits<double>::quiet_NaN()),
                 "TerrainBrushHeightNotFinite"),
        "set height NaN named");

  // Height clamp report.
  TerrainBrushDoc clamp_doc;
  (void)clamp_doc.init(3, 3, 1, -1.0, 1.0);
  BrushSettings big = raise;
  big.strength = 50.0;
  StrokeResult cr = clamp_doc.apply_stroke(1, 1, big);
  check(cr.ok() && cr.height_clamped_cells == 9 &&
            near(clamp_doc.height_at(1, 1), 1.0),
        "height clamp reported");

  // Out-of-bounds footprint is counted, never written.
  TerrainBrushDoc edge;
  (void)edge.init(4, 4, 2);
  StrokeResult er = edge.apply_stroke(0, 0, raise);
  check(er.ok() && er.affected_cells == 4 &&
            er.out_of_bounds_cells == 5,
        "corner stroke out-of-bounds report");
  StrokeResult outside = edge.apply_stroke(-50, -50, raise);
  check(outside.ok() && outside.affected_cells == 0 &&
            outside.out_of_bounds_cells == 9,
        "wholly outside stroke is a no-op report");
  check(edge.undo_depth() == 1,
        "no-op stroke pushes no undo");

  // Weight painting renormalises per cell.
  TerrainBrushDoc paint;
  (void)paint.init(5, 5, 3);
  check(paint.set_cell_weights(2, 2, {2.0, 1.0, 1.0}).empty() &&
            near(paint.weight_at(2, 2, 0), 0.5),
        "set weights normalised");
  check(contains(paint.set_cell_weights(2, 2, {1.0, 1.0}),
                 "TerrainBrushWeightCountMismatch"),
        "weight count mismatch named");
  check(contains(paint.set_cell_weights(2, 2, {0.0, 0.0, 0.0}),
                 "TerrainBrushWeightSumZero"),
        "weight sum zero named");
  check(contains(paint.set_cell_weights(2, 2, {1.0, -1.0, 1.0}),
                 "TerrainBrushWeightInvalid"),
        "negative weight named");
  BrushSettings brush;
  brush.mode = BrushMode::PaintWeight;
  brush.falloff = FalloffCurve::Constant;
  brush.radius_cells = 0.6;
  brush.strength = 0.25;
  brush.target_layer = 1;
  check(paint.apply_stroke(2, 2, brush).ok(), "paint stroke ok");
  const std::vector<double> w = paint.cell_weights(2, 2);
  check(w.size() == 3 && near(w[1], 0.5) &&
            near(w[0] + w[1] + w[2], 1.0) &&
            near(w[0], 1.0 / 3.0) && near(w[2], 1.0 / 6.0),
        "paint renormalises others proportionally");
  check(paint.undo().ok() &&
            paint.weight_at(2, 2, 0) == 0.5 &&
            paint.weight_at(2, 2, 1) == 0.25,
        "paint undo exact");
  // Painting to saturation keeps the sum at 1.
  brush.strength = 10.0;
  check(paint.apply_stroke(2, 2, brush).ok() &&
            near(paint.weight_at(2, 2, 1), 1.0) &&
            near(paint.weight_at(2, 2, 0), 0.0),
        "paint saturates target layer");
  check(contains(describe_doc(paint), "NOT_VERIFIED"),
        "describe terrain honesty");
}

// ---- particle panel -------------------------------------------
using namespace wf::editor::particles57;

void test_particles() {
  check(!wf::editor::particles57::kRealWindowVerified &&
            !wf::editor::particles57::kRealGpuVerified,
        "particles57 not verified flags");
  ParticlePanel panel;
  check(validate_params(panel.params()).empty(),
        "default params valid");
  check(panel.estimated_alive() == 200, "estimated alive rate*lifetime");

  EmitterParams p = panel.params();
  auto refuse = [&](EmitterParams q, const char* field,
                    const char* what) {
    check(contains(panel.set_params(q),
                   "ParticlePanelParamOutOfRange") &&
              contains(panel.set_params(q), field),
          what);
  };
  p.emission_rate = -1.0;
  refuse(p, "emission_rate", "negative rate named");
  p = panel.params();
  p.emission_rate = kMaxEmissionRate + 1.0;
  refuse(p, "emission_rate", "huge rate named");
  p = panel.params();
  p.lifetime_s = 0.0;
  refuse(p, "lifetime_s", "zero lifetime named");
  p = panel.params();
  p.lifetime_s = kMaxLifetimeS + 1.0;
  refuse(p, "lifetime_s", "huge lifetime named");
  p = panel.params();
  p.speed = -0.1;
  refuse(p, "speed", "negative speed named");
  p = panel.params();
  p.speed_variance = 1.5;
  refuse(p, "speed_variance", "variance over 1 named");
  p = panel.params();
  p.size_start = 0.0;
  refuse(p, "size_start", "zero size start named");
  p = panel.params();
  p.size_end = kMaxSize + 1.0;
  refuse(p, "size_end", "huge size end named");
  p = panel.params();
  p.gravity = std::numeric_limits<double>::quiet_NaN();
  refuse(p, "gravity", "NaN gravity named");
  p = panel.params();
  p.spread_degrees = 181.0;
  refuse(p, "spread_degrees", "spread over 180 named");
  check(panel.revision() == 0, "refused params leave panel untouched");

  p = panel.params();
  p.color_curve.clear();
  check(contains(panel.set_params(p),
                 "ParticlePanelColorCurveEmpty"),
        "empty colour curve named");
  p = panel.params();
  p.color_curve = {{0.5, 1, 0, 0, 1}, {0.5, 0, 1, 0, 1}};
  check(contains(panel.set_params(p),
                 "ParticlePanelColorKeyTimeNotIncreasing"),
        "non-increasing colour keys named");
  p = panel.params();
  p.color_curve = {{0.0, 2.0, 0, 0, 1}, {1.0, 0, 0, 0, 1}};
  check(contains(panel.set_params(p),
                 "ParticlePanelColorChannelOutOfRange"),
        "colour channel over 1 named");
  p = panel.params();
  p.color_curve = {{-0.1, 1, 1, 1, 1}, {1.0, 0, 0, 0, 1}};
  check(contains(panel.set_params(p),
                 "ParticlePanelColorKeyTimeOutOfRange"),
        "colour key time out of range named");

  // Colour curve evaluation.
  const std::vector<ColorKey> curve{{0.0, 1, 0, 0, 1},
                                    {1.0, 0, 0, 1, 0}};
  const Rgba mid = evaluate_color(curve, 0.5);
  check(near(mid.r, 0.5) && near(mid.b, 0.5) && near(mid.a, 0.5),
        "colour curve midpoint");
  check(evaluate_color(curve, -3.0).r == 1.0 &&
            evaluate_color(curve, 3.0).b == 1.0,
        "colour curve clamps at ends");

  // Deterministic preview.
  PreviewFrame a = panel.preview_frame(1.25, 42);
  PreviewFrame b = panel.preview_frame(1.25, 42);
  PreviewFrame c = panel.preview_frame(1.25, 43);
  check(a.ok() && a.particle_count == 200 &&
            a.requested_count == 200 && !a.count_clamped,
        "preview count under cap");
  check(a.particles == b.particles, "same seed identical frame");
  check(!(a.particles == c.particles),
        "different seed different frame");
  check(a.label == "software_preview" && !a.real_gpu,
        "preview labelled software, not GPU");
  bool ages_ok = true;
  bool sizes_ok = true;
  for (const PreviewParticle& q : a.particles) {
    ages_ok = ages_ok && q.age_s >= 0.0 &&
              q.age_s < panel.params().lifetime_s;
    sizes_ok = sizes_ok && q.size >= panel.params().size_end &&
               q.size <= panel.params().size_start;
  }
  check(ages_ok, "preview ages within lifetime");
  check(sizes_ok, "preview sizes within start/end");
  check(contains(panel.preview_frame(-1.0, 1).error,
                 "ParticlePanelPreviewTimeInvalid"),
        "negative preview time named");
  check(contains(
            panel.preview_frame(
                     std::numeric_limits<double>::quiet_NaN(), 1)
                .error,
            "ParticlePanelPreviewTimeInvalid"),
        "NaN preview time named");

  // Cap clamp is reported, never silent.
  EmitterParams flood = panel.params();
  flood.emission_rate = kMaxEmissionRate;
  flood.lifetime_s = kMaxLifetimeS;
  check(panel.set_params(flood).empty(), "flood params accepted");
  PreviewFrame capped = panel.preview_frame(0.0, 7);
  check(capped.ok() &&
            capped.requested_count == 600000 &&
            capped.particle_count == kMaxPreviewParticles &&
            capped.count_clamped &&
            capped.particles.size() == kMaxPreviewParticles,
        "preview cap clamp reported");
  check(contains(panel.claim_real_gpu_preview(),
                 "ParticlePanelRealGpuClaimRefused"),
        "real GPU claim always refused");
  check(contains(describe_panel(panel), "software_preview") &&
            contains(describe_panel(panel), "NOT_VERIFIED"),
        "describe particle honesty");
}

// ---- animation blueprint --------------------------------------
using namespace wf::editor::anim57;

AnimBlueprint make_blueprint() {
  AnimBlueprint bp;
  (void)bp.declare_parameter("speed", 0.0);
  (void)bp.declare_parameter("grounded", 1.0);
  (void)bp.add_state({1, "Idle", {{"idle", 3.0}, {"breathe", 1.0}}});
  (void)bp.add_state({2, "Walk", {{"walk", 1.0}}});
  (void)bp.add_state({3, "Run", {{"run", 1.0}}});
  (void)bp.add_state({4, "Jump", {{"jump", 1.0}}});
  (void)bp.add_state({5, "Dance", {{"dance", 1.0}}});
  AnimTransition t;
  t.id = 10;
  t.from = 1;
  t.to = 2;
  t.condition = {"speed", CompareOp::Greater, 0.1, 1e-6};
  t.priority = 1;
  t.blend_duration_s = 0.5;
  (void)bp.add_transition(t);
  t.id = 11;
  t.from = 2;
  t.to = 3;
  t.condition = {"speed", CompareOp::Greater, 4.0, 1e-6};
  t.priority = 0;
  t.blend_duration_s = 0.0;
  (void)bp.add_transition(t);
  t.id = 12;
  t.from = 2;
  t.to = 1;
  t.condition = {"speed", CompareOp::LessEqual, 0.1, 1e-6};
  t.priority = 1;
  t.blend_duration_s = 0.0;
  (void)bp.add_transition(t);
  t.id = 13;
  t.from = 3;
  t.to = 2;
  t.condition = {"speed", CompareOp::LessEqual, 4.0, 1e-6};
  t.priority = 0;
  t.blend_duration_s = 0.0;
  (void)bp.add_transition(t);
  t.id = 14;
  t.from = 1;
  t.to = 4;
  t.condition = {"grounded", CompareOp::Equal, 0.0, 1e-6};
  t.priority = 0;  // beats Walk when both hold
  t.blend_duration_s = 0.0;
  (void)bp.add_transition(t);
  t.id = 15;
  t.from = 4;
  t.to = 1;
  t.condition = {"grounded", CompareOp::Equal, 1.0, 1e-6};
  t.priority = 0;
  t.blend_duration_s = 0.0;
  (void)bp.add_transition(t);
  (void)bp.set_entry_state(1);
  return bp;
}

void test_anim() {
  check(!wf::editor::anim57::kRealWindowVerified &&
            !kRealPlaybackVerified,
        "anim57 not verified flags");
  check(condition_holds({"s", CompareOp::Greater, 1.0, 1e-6}, 2.0) &&
            !condition_holds({"s", CompareOp::Greater, 1.0, 1e-6},
                             1.0) &&
            condition_holds({"s", CompareOp::Equal, 1.0, 0.1},
                            1.05) &&
            condition_holds({"s", CompareOp::NotEqual, 1.0, 0.1},
                            2.0),
        "condition comparisons");

  AnimBlueprint bp = make_blueprint();
  check(bp.states().size() == 5 && bp.transitions().size() == 6,
        "blueprint built");
  check(bp.current_state() == 1 && bp.entry_state() == 1,
        "entry is current");
  const auto idle_w = bp.state_clip_weights(1);
  check(near(idle_w.at("idle"), 0.75) &&
            near(idle_w.at("breathe"), 0.25),
        "state clip weights normalised");
  check(bp.state_clip_weights(99).empty(),
        "missing state weights empty");
  const auto cur_w = bp.current_clip_weights();
  check(near(cur_w.at("idle") + cur_w.at("breathe"), 1.0),
        "current clip weights sum 1");

  // Unreachable: Dance has no incoming edge.
  const UnreachableReport un = bp.unreachable_states();
  check(un.ok() && un.state_ids == std::vector<std::uint32_t>({5}) &&
            un.state_names ==
                std::vector<std::string>({"Dance"}),
        "unreachable state reported");
  AnimBlueprint no_entry;
  check(contains(no_entry.unreachable_states().error,
                 "AnimBlueprintEntryStateNotSet"),
        "unreachable without entry named");
  check(contains(no_entry.advance(0.1).error,
                 "AnimBlueprintEntryStateNotSet"),
        "advance without entry named");

  // Refusals.
  check(contains(bp.declare_parameter("", 0.0),
                 "AnimBlueprintParameterNameEmpty"),
        "empty parameter name named");
  check(contains(bp.declare_parameter("speed", 0.0),
                 "AnimBlueprintDuplicateParameter"),
        "duplicate parameter named");
  check(contains(bp.set_parameter("nope", 1.0),
                 "AnimBlueprintParameterUndeclared"),
        "set undeclared parameter named");
  check(contains(
            bp.set_parameter(
                "speed",
                std::numeric_limits<double>::quiet_NaN()),
            "AnimBlueprintParameterValueNotFinite"),
        "set NaN parameter named");
  check(contains(bp.add_state({0, "X", {{"x", 1.0}}}),
                 "AnimBlueprintStateIdZero"),
        "state id zero named");
  check(contains(bp.add_state({1, "X", {{"x", 1.0}}}),
                 "AnimBlueprintDuplicateStateId"),
        "duplicate state id named");
  check(contains(bp.add_state({9, "Idle", {{"x", 1.0}}}),
                 "AnimBlueprintDuplicateStateName"),
        "duplicate state name named");
  check(contains(bp.add_state({9, "X", {}}),
                 "AnimBlueprintStateClipsEmpty"),
        "state without clips named");
  check(contains(bp.add_state({9, "X", {{"x", 0.0}}}),
                 "AnimBlueprintClipWeightSumZero"),
        "clip weight sum zero named");
  check(contains(bp.add_state({9, "X", {{"x", -1.0}}}),
                 "AnimBlueprintClipWeightInvalid"),
        "negative clip weight named");
  check(contains(
            bp.add_state({9, "X", {{"x", 1.0}, {"x", 1.0}}}),
            "AnimBlueprintDuplicateClip"),
        "duplicate clip named");
  AnimTransition t;
  t.id = 99;
  t.from = 42;
  t.to = 1;
  t.condition = {"speed", CompareOp::Greater, 1.0, 1e-6};
  check(contains(bp.add_transition(t),
                 "AnimBlueprintTransitionFromStateMissing"),
        "transition from missing named");
  t.from = 1;
  t.to = 42;
  check(contains(bp.add_transition(t),
                 "AnimBlueprintTransitionToStateMissing"),
        "transition to missing named");
  t.to = 1;
  check(contains(bp.add_transition(t),
                 "AnimBlueprintSelfTransition"),
        "self transition named");
  t.to = 2;
  t.condition.parameter = "mana";
  check(contains(bp.add_transition(t),
                 "AnimBlueprintConditionParameterUndeclared"),
        "undeclared condition parameter named");
  t.condition.parameter = "speed";
  t.condition.threshold =
      std::numeric_limits<double>::infinity();
  check(contains(bp.add_transition(t),
                 "AnimBlueprintConditionThresholdNotFinite"),
        "infinite threshold named");
  t.condition.threshold = 0.1;
  t.blend_duration_s = -1.0;
  check(contains(bp.add_transition(t),
                 "AnimBlueprintBlendDurationInvalid"),
        "negative blend duration named");
  t.blend_duration_s = 0.5;
  check(contains(bp.add_transition(t),
                 "AnimBlueprintDuplicateTransition"),
        "duplicate transition named");
  check(contains(bp.set_entry_state(42),
                 "AnimBlueprintEntryStateMissing"),
        "entry missing named");
  check(bp.states().size() == 5 && bp.transitions().size() == 6,
        "refusals leave blueprint untouched");

  // Advance: nothing holds at speed 0, grounded 1.
  AdvanceResult r = bp.advance(0.1);
  check(r.ok() && !r.transitioned && bp.current_state() == 1,
        "advance stays when no condition holds");
  check(contains(bp.advance(-0.1).error,
                 "AnimBlueprintAdvanceDtInvalid"),
        "negative dt named");
  check(contains(bp.advance(kMaxAdvanceDtS + 1.0).error,
                 "AnimBlueprintAdvanceDtInvalid"),
        "huge dt named");

  // Priority: grounded==0 (Jump, pri 0) beats speed (Walk).
  (void)bp.set_parameter("speed", 2.0);
  (void)bp.set_parameter("grounded", 0.0);
  r = bp.advance(0.1);
  check(r.ok() && r.transitioned && r.to == 4 &&
            bp.current_state() == 4,
        "priority picks jump over walk");
  (void)bp.set_parameter("grounded", 1.0);
  r = bp.advance(0.1);
  check(r.transitioned && bp.current_state() == 1,
        "land back to idle");

  // Blend: Idle->Walk over 0.5s.
  r = bp.advance(0.25);
  check(r.ok() && r.transitioned && r.blending &&
            near(r.blend_progress, 0.5) && bp.blending(),
        "blend starts at half progress");
  const auto blend_w = bp.current_state_weights();
  check(blend_w.size() == 2 && near(blend_w.at(1), 0.5) &&
            near(blend_w.at(2), 0.5),
        "blend state weights sum 1");
  const auto blend_clips = bp.current_clip_weights();
  double clip_sum = 0.0;
  for (const auto& [clip, w] : blend_clips) clip_sum += w;
  check(near(clip_sum, 1.0) && near(blend_clips.at("walk"), 0.5) &&
            near(blend_clips.at("idle"), 0.375),
        "blend clip weights normalised");
  check(contains(bp.force_transition(3).error,
                 "AnimBlueprintTransitionWhileBlending"),
        "force while blending named");
  r = bp.advance(0.25);
  check(r.ok() && r.transitioned && !r.blending &&
            bp.current_state() == 2 && !bp.blending(),
        "blend completes into walk");

  // Deterministic chain Walk->Run->Walk->Idle.
  (void)bp.set_parameter("speed", 6.0);
  r = bp.advance(0.1);
  check(r.transitioned && bp.current_state() == 3,
        "walk to run on speed");
  (void)bp.set_parameter("speed", 2.0);
  r = bp.advance(0.1);
  check(r.transitioned && bp.current_state() == 2,
        "run back to walk");
  (void)bp.set_parameter("speed", 0.0);
  r = bp.advance(0.1);
  check(r.transitioned && bp.current_state() == 1,
        "walk back to idle");

  // Illegal forced transitions.
  check(contains(bp.force_transition(3).error,
                 "AnimBlueprintIllegalTransition"),
        "forced move without edge named");
  check(contains(bp.force_transition(42).error,
                 "AnimBlueprintTransitionToStateMissing"),
        "forced move to missing named");
  check(contains(bp.force_transition(2).error,
                 "AnimBlueprintTransitionConditionNotMet"),
        "forced move unmet condition named");
  check(bp.current_state() == 1,
        "refused forced moves do not move");
  (void)bp.set_parameter("speed", 1.0);
  r = bp.force_transition(2);
  check(r.ok() && r.transitioned && bp.current_state() == 2,
        "forced move along met edge ok");

  // Reset returns to entry.
  check(bp.reset().empty() && bp.current_state() == 1 &&
            !bp.blending(),
        "reset to entry");
  check(contains(describe_blueprint(bp), "NOT_VERIFIED"),
        "describe anim honesty");

  // Same inputs, same path: replay determinism.
  AnimBlueprint replay = make_blueprint();
  (void)replay.set_parameter("speed", 2.0);
  (void)replay.set_parameter("grounded", 0.0);
  const AdvanceResult rr = replay.advance(0.1);
  check(rr.transitioned && rr.to == 4,
        "replay picks same transition");
}
}  // namespace

int main() {
  test_terrain();
  test_particles();
  test_anim();
  std::printf(
      "editor57 checks=%d fail=%d real_window=NOT_VERIFIED "
      "real_mouse=NOT_VERIFIED real_gpu=NOT_VERIFIED "
      "real_playback=NOT_VERIFIED\n",
      g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
