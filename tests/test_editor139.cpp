// 139th cut B group: terrain sculpting brush
// falloff preview + strength curve
// (editor_terrainbrush139.h) on the 57th-cut
// terrain brush, mounted as a section of the
// existing Landscape panel (panels77
// draw_terrain_brush). Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114;
//   - curve validation by name (point count,
//     finite, t/value ranges, strictly
//     increasing, minimum gap, pinned endpoints,
//     monotonic shape) with every edit
//     transactional (refusal leaves the curve
//     byte-identical);
//   - piecewise-linear sampling, presets
//     (flat/linear/smooth/plateau/ring), shape
//     switching and preset refusal under the
//     monotonic contract;
//   - effective weight = falloff x curve, flat
//     curve and disabled curve both identical
//     to the plain 57th-cut falloff;
//   - preview data: 33-sample profile, 9
//     gradient stops, centre/peak/inner/outer
//     radii, weighted area integral;
//   - exact footprint prediction equal to the
//     stroke report (affected / out-of-bounds)
//     including edge centres and the hollow
//     ring curve;
//   - apply wiring through terrain57
//     apply_stroke_weighted and the panels77
//     Apply Stroke path: curve-shaped heights,
//     exact undo, invalid enabled curve refused
//     with the document untouched;
//   - headless Landscape panel frames (the real
//     draw_terrain_brush with the section
//     inside) CPU-rasterized to PNG evidence:
//     plateau curve, ring curve, named refusal.
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: piecewise-linear only, no curve
// persistence (NOT_DONE), no per-mode curve;
// real window / real click / GPU terrain
// NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the
// editor core document sources and vendored
// ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor139.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance139-20261227).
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

#include "weftforge/editor/editor_panels77.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_terrainbrush139.h"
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

namespace tb = wf::editor::terrainbrush139;
namespace ter = wf::editor::terrain57;
namespace p77 = wf::editor::panels77;
namespace rc = wf::editor::recent118;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

tb::CurvePoint139 pt(double t, double value) {
  tb::CurvePoint139 point;
  point.t = t;
  point.value = value;
  return point;
}

ter::BrushSettings settings(
    ter::BrushMode mode = ter::BrushMode::Raise,
    ter::FalloffCurve falloff = ter::FalloffCurve::Smooth,
    double radius = 6.0, double strength = 2.0) {
  ter::BrushSettings made;
  made.mode = mode;
  made.falloff = falloff;
  made.radius_cells = radius;
  made.strength = strength;
  return made;
}

void test_verdict_and_validation() {
  check(!tb::kRealWindowVerified &&
            !tb::kRealClickVerified &&
            !tb::kGpuVerified &&
            !tb::kRegisteredAsPanel &&
            tb::kEmbeddedInLandscape &&
            tb::kEditorAppMounted &&
            tb::kAppPanelCount139 == 68 &&
            !tb::kA3Authorized &&
            !tb::kBeyondUeClaimed,
        "139 verdict flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");

  tb::StrengthCurve139 curve;
  check(tb::validate_curve139(curve).empty(),
        "default flat curve valid");
  check(curve.points.size() == 2 &&
            tb::sample_curve139(curve, 0.37) == 1.0,
        "default curve is flat 1");

  const auto refused = [](std::vector<tb::CurvePoint139> pts,
                          const char* needle,
                          const char* what) {
    tb::StrengthCurve139 live;
    const tb::StrengthCurve139 before = live;
    const std::string error =
        tb::set_curve_points139(&live, std::move(pts));
    check(contains(error, needle) && live == before, what);
  };
  refused({pt(0.0, 1.0)}, "CurveTooFewPoints",
          "one point refused, curve unchanged");
  std::vector<tb::CurvePoint139> many;
  for (int i = 0; i <= 16; ++i)
    many.push_back(pt(i / 16.0, 1.0));
  refused(many, "CurveTooManyPoints",
          "17 points refused, curve unchanged");
  refused({pt(0.0, 1.0),
           pt(0.5, std::numeric_limits<double>::quiet_NaN()),
           pt(1.0, 0.0)},
          "CurvePointNotFinite", "NaN value refused");
  refused({pt(0.0, 1.0), pt(1.2, 0.0)},
          "CurvePointTOutOfRange", "t above 1 refused");
  refused({pt(0.0, 1.5), pt(1.0, 0.0)},
          "CurvePointValueOutOfRange",
          "value above 1 refused");
  refused({pt(0.0, 1.0), pt(0.5, 0.5), pt(0.5, 0.4),
           pt(1.0, 0.0)},
          "CurvePointsNotIncreasing",
          "duplicate t refused");
  refused({pt(0.0, 1.0), pt(0.505, 0.5), pt(0.51, 0.4),
           pt(1.0, 0.0)},
          "CurvePointGapTooSmall", "tiny t gap refused");
  refused({pt(0.1, 1.0), pt(1.0, 0.0)},
          "CurveStartNotZero", "start t not zero refused");
  refused({pt(0.0, 1.0), pt(0.9, 0.0)}, "CurveEndNotOne",
          "end t not one refused");

  // Monotonic shape refuses a rising curve.
  tb::StrengthCurve139 mono;
  check(tb::set_curve_shape139(
            &mono,
            tb::CurveShape139::MonotonicNonIncreasing)
            .empty(),
        "flat curve accepts monotonic shape");
  const tb::StrengthCurve139 mono_before = mono;
  check(contains(tb::set_curve_points139(
                     &mono,
                     {pt(0.0, 0.2), pt(0.5, 0.9),
                      pt(1.0, 0.0)}),
                 "CurveNotMonotonic") &&
            mono == mono_before,
        "rising curve refused under monotonic shape");
  check(tb::set_curve_points139(
            &mono, {pt(0.0, 1.0), pt(0.5, 0.5), pt(1.0, 0.5)})
            .empty(),
        "non-increasing curve accepted (plateau tail)");
  check(tb::is_monotonic139(mono), "is_monotonic true");
}

void test_sampling_presets_edits() {
  tb::StrengthCurve139 curve;
  check(tb::apply_curve_preset139(
            &curve, tb::CurvePreset139::LinearDown)
            .empty(),
        "linear_down preset applies");
  check(near(tb::sample_curve139(curve, 0.0), 1.0) &&
            near(tb::sample_curve139(curve, 0.25), 0.75) &&
            near(tb::sample_curve139(curve, 0.5), 0.5) &&
            near(tb::sample_curve139(curve, 1.0), 0.0),
        "linear_down samples");
  check(tb::sample_curve139(curve, -0.5) == 1.0 &&
            tb::sample_curve139(curve, 1.5) == 0.0 &&
            tb::sample_curve139(
                curve,
                std::numeric_limits<double>::quiet_NaN()) ==
                0.0,
        "sample clamps t, non-finite samples 0");

  check(tb::apply_curve_preset139(
            &curve, tb::CurvePreset139::Plateau)
            .empty(),
        "plateau preset applies");
  check(near(tb::sample_curve139(curve, 0.5), 1.0) &&
            near(tb::sample_curve139(curve, 0.65), 0.675) &&
            near(tb::sample_curve139(curve, 0.8), 0.35),
        "plateau samples piecewise linear");

  check(tb::apply_curve_preset139(
            &curve, tb::CurvePreset139::Ring)
            .empty(),
        "ring preset applies under arbitrary shape");
  check(tb::sample_curve139(curve, 0.0) == 0.0 &&
            near(tb::sample_curve139(curve, 0.6), 1.0) &&
            !tb::is_monotonic139(curve),
        "ring hollow centre, mid peak, non-monotonic");
  const tb::StrengthCurve139 ring_before = curve;
  check(contains(tb::set_curve_shape139(
                     &curve,
                     tb::CurveShape139::
                         MonotonicNonIncreasing),
                 "CurveNotMonotonic") &&
            curve == ring_before,
        "shape switch refused for ring, unchanged");

  tb::StrengthCurve139 mono;
  check(tb::set_curve_shape139(
            &mono,
            tb::CurveShape139::MonotonicNonIncreasing)
            .empty(),
        "mono shape set");
  const tb::StrengthCurve139 mono_before = mono;
  check(contains(tb::apply_curve_preset139(
                     &mono, tb::CurvePreset139::Ring),
                 "CurvePresetRefused") &&
            mono == mono_before,
        "ring preset refused under monotonic, unchanged");
  check(tb::apply_curve_preset139(
            &mono, tb::CurvePreset139::SmoothDown)
            .empty() &&
            near(tb::sample_curve139(mono, 0.5), 0.5),
        "smooth_down preset under monotonic");

  // Add / move / remove, transactional.
  tb::StrengthCurve139 edit;
  std::size_t added = 99;
  check(tb::add_curve_point139(&edit, 0.5, 0.25, &added)
                .empty() &&
            added == 1 && edit.points.size() == 3,
        "add point inserts sorted with index");
  check(contains(tb::add_curve_point139(&edit, 0.505, 0.5),
                 "CurvePointGapTooSmall") &&
            edit.points.size() == 3,
        "add too close refused, unchanged");
  check(tb::move_curve_point139(&edit, 1, 0.6, 0.4)
            .empty() &&
            near(edit.points[1].t, 0.6),
        "move interior point");
  const tb::StrengthCurve139 edit_before = edit;
  check(contains(tb::move_curve_point139(&edit, 1, 1.0, 0.4),
                 "CurvePointsNotIncreasing") &&
            edit == edit_before,
        "move onto neighbour refused, unchanged");
  check(contains(tb::move_curve_point139(&edit, 0, 0.2, 0.9),
                 "CurveEndpointTLocked") &&
            edit == edit_before,
        "endpoint t locked, unchanged");
  check(tb::move_curve_point139(&edit, 0, 0.0, 0.8)
            .empty() &&
            near(edit.points[0].value, 0.8),
        "endpoint value editable");
  check(contains(tb::remove_curve_point139(&edit, 0),
                 "CurveEndpointPinned"),
        "remove endpoint refused");
  check(contains(tb::remove_curve_point139(&edit, 9),
                 "CurvePointIndexOutOfRange"),
        "remove out of range refused");
  check(tb::remove_curve_point139(&edit, 1).empty() &&
            edit.points.size() == 2,
        "remove interior point");
  check(contains(tb::add_curve_point139(nullptr, 0.5, 0.5),
                 "NullTarget") &&
            contains(tb::apply_curve_preset139(
                         nullptr, tb::CurvePreset139::Flat),
                     "NullTarget"),
        "null curve refused by name");
}

void test_effective_and_preview() {
  const ter::BrushSettings brush = settings();
  tb::StrengthCurve139 flat;
  tb::StrengthCurve139 linear;
  check(tb::apply_curve_preset139(
            &linear, tb::CurvePreset139::LinearDown)
            .empty(),
        "linear for effective test");
  for (double t : {0.0, 0.2, 0.5, 0.9, 1.0}) {
    check(tb::effective_weight139(brush, linear, false, t) ==
              ter::falloff_weight(brush.falloff, t),
          "disabled curve equals plain falloff");
    check(tb::effective_weight139(brush, flat, true, t) ==
              ter::falloff_weight(brush.falloff, t),
          "flat curve equals plain falloff");
  }
  // Smooth falloff at t=0.5 is 0.5; linear curve
  // halves it again.
  check(near(tb::effective_weight139(brush, linear, true,
                                     0.5),
             0.25),
        "effective = falloff x curve at t=0.5");
  check(tb::effective_weight139(brush, linear, true, 1.0) ==
            0.0,
        "effective zero at rim");

  tb::BrushPreview139 preview;
  check(tb::build_preview139(brush, flat, true, 2, &preview)
            .empty(),
        "preview builds");
  check(preview.profile.size() == tb::kProfileSamples139 &&
            preview.gradient.size() ==
                tb::kGradientStops139,
        "profile 33 samples, gradient 9 stops");
  check(near(preview.centre_value, 1.0) &&
            near(preview.peak_value, 1.0) &&
            near(preview.peak_t, 0.0),
        "smooth+flat centre/peak");
  // Smooth falloff crosses 0.5 at t=0.5 exactly.
  check(std::fabs(preview.inner_t - 0.5) < 0.01 &&
            std::fabs(preview.inner_radius_cells - 3.0) <
                0.1,
        "inner half-strength radius at half radius");
  check(preview.outer_t > 0.8 && preview.outer_t < 1.0,
        "outer reach inside rim");
  check(preview.profile.front().effective == 1.0 &&
            preview.profile.back().effective == 0.0,
        "profile endpoints");

  // Constant falloff + flat: w=1 on [0,1), the
  // weighted disc integral is pi.
  const ter::BrushSettings constant = settings(
      ter::BrushMode::Raise, ter::FalloffCurve::Constant,
      4.0, 1.0);
  tb::BrushPreview139 disc;
  check(tb::build_preview139(constant, flat, true, 1, &disc)
            .empty() &&
            std::fabs(disc.area_integral - 3.14159265) <
                0.01 &&
            std::fabs(disc.footprint_cells_estimate -
                      3.14159265 * 16.0) < 0.2,
        "constant disc area integral is pi*r^2");

  tb::StrengthCurve139 ring;
  check(tb::apply_curve_preset139(&ring,
                                  tb::CurvePreset139::Ring)
            .empty(),
        "ring for preview");
  tb::BrushPreview139 ring_preview;
  check(tb::build_preview139(brush, ring, true, 2,
                             &ring_preview)
            .empty() &&
            ring_preview.centre_value == 0.0 &&
            ring_preview.peak_t > 0.3 &&
            ring_preview.peak_t < 0.8 &&
            ring_preview.peak_value > 0.3 &&
            ring_preview.peak_value < 0.5 &&
            ring_preview.inner_t == -1.0,
        "ring preview hollow centre, mid peak below "
        "half strength so no inner ring");

  // Refusals leave the output untouched.
  tb::BrushPreview139 kept = preview;
  ter::BrushSettings bad = brush;
  bad.radius_cells = 0.0;
  check(contains(tb::build_preview139(bad, flat, true, 2,
                                      &kept),
                 "TerrainBrushRadiusInvalid") &&
            kept.profile.size() == preview.profile.size() &&
            kept.radius_cells == preview.radius_cells,
        "bad radius refused, preview untouched");
  tb::StrengthCurve139 broken;
  broken.points.clear();
  check(contains(tb::build_preview139(brush, broken, true, 2,
                                      &kept),
                 "CurveTooFewPoints"),
        "broken enabled curve refused in preview");
  check(tb::build_preview139(brush, broken, false, 2, &kept)
            .empty(),
        "broken disabled curve ignored in preview");
  check(contains(tb::build_preview139(brush, flat, true, 2,
                                      nullptr),
                 "NullTarget"),
        "null preview out refused");
}

ter::TerrainBrushDoc make_doc(std::size_t w, std::size_t h,
                              std::size_t layers) {
  ter::TerrainBrushDoc doc;
  check(doc.init(w, h, layers).empty(), "doc init");
  return doc;
}

void test_footprint_and_apply() {
  tb::StrengthCurve139 plateau;
  check(tb::apply_curve_preset139(
            &plateau, tb::CurvePreset139::Plateau)
            .empty(),
        "plateau for footprint");
  tb::StrengthCurve139 ring;
  check(tb::apply_curve_preset139(&ring,
                                  tb::CurvePreset139::Ring)
            .empty(),
        "ring for footprint");

  const auto predict_matches =
      [](double cx, double cy, const ter::BrushSettings& b,
         const tb::StrengthCurve139& curve, bool enabled,
         const char* what) {
        tb::Footprint139 predicted;
        check(tb::predict_footprint139(24, 18, cx, cy, b,
                                       curve, enabled,
                                       &predicted)
                  .empty(),
              what);
        ter::TerrainBrushDoc doc = make_doc(24, 18, 3);
        const ter::StrokeResult stroke = tb::apply_stroke139(
            &doc, cx, cy, b, curve, enabled);
        check(stroke.ok() &&
                  stroke.affected_cells ==
                      predicted.affected_cells &&
                  stroke.out_of_bounds_cells ==
                      predicted.out_of_bounds_cells,
              what);
      };
  predict_matches(12, 9, settings(), plateau, true,
                  "prediction equals stroke, centre");
  predict_matches(0, 0, settings(), plateau, true,
                  "prediction equals stroke, corner oob");
  predict_matches(23.5, 17.5, settings(), ring, true,
                  "prediction equals stroke, ring edge");
  predict_matches(-3, 9, settings(), ring, true,
                  "prediction equals stroke, centre outside");
  ter::BrushSettings paint = settings(
      ter::BrushMode::PaintWeight,
      ter::FalloffCurve::Linear, 5.0, 0.8);
  paint.target_layer = 2;
  predict_matches(12, 9, paint, plateau, true,
                  "prediction equals stroke, paint layer 2");
  predict_matches(12, 9, settings(), plateau, false,
                  "prediction equals stroke, curve disabled");

  tb::Footprint139 fp;
  check(contains(tb::predict_footprint139(
                     0, 0, 0, 0, settings(), plateau, true,
                     &fp),
                 "GridEmpty"),
        "empty grid prediction refused");
  check(contains(tb::predict_footprint139(
                     24, 18,
                     std::numeric_limits<double>::quiet_NaN(),
                     0, settings(), plateau, true, &fp),
                 "CentreNotFinite"),
        "non-finite centre prediction refused");

  // Flat enabled == legacy heights exactly.
  ter::TerrainBrushDoc legacy = make_doc(24, 18, 2);
  ter::TerrainBrushDoc curved = make_doc(24, 18, 2);
  tb::StrengthCurve139 flat;
  check(legacy.apply_stroke(12, 9, settings()).ok() &&
            tb::apply_stroke139(&curved, 12, 9, settings(),
                                flat, true)
                .ok(),
        "flat vs legacy strokes ok");
  bool identical = true;
  for (std::size_t y = 0; y < 18; ++y)
    for (std::size_t x = 0; x < 24; ++x)
      identical = identical &&
                  legacy.height_at(x, y) ==
                      curved.height_at(x, y);
  check(identical, "flat curve heights identical to legacy");

  // Plateau attenuates the rim band vs legacy but
  // keeps the centre identical.
  ter::TerrainBrushDoc plateau_doc = make_doc(24, 18, 2);
  check(tb::apply_stroke139(&plateau_doc, 12, 9, settings(),
                            plateau, true)
            .ok(),
        "plateau stroke ok");
  check(plateau_doc.height_at(12, 9) ==
            legacy.height_at(12, 9),
        "plateau centre equals legacy centre");
  check(plateau_doc.height_at(17, 9) <
            legacy.height_at(17, 9),
        "plateau rim band below legacy");

  // Ring leaves the centre cell untouched and
  // raises the ring band; undo restores exactly.
  ter::TerrainBrushDoc ring_doc = make_doc(24, 18, 2);
  const ter::StrokeResult ring_stroke = tb::apply_stroke139(
      &ring_doc, 12, 9, settings(), ring, true);
  check(ring_stroke.ok() && ring_doc.height_at(12, 9) == 0.0 &&
            ring_doc.height_at(15, 9) > 0.0,
        "ring hollow centre, raised band");
  check(ring_doc.undo().ok() &&
            ring_doc.height_at(15, 9) == 0.0,
        "undo restores exact pre-stroke heights");
  check(ring_doc.redo().ok() &&
            ring_doc.height_at(15, 9) > 0.0,
        "redo reapplies ring stroke");

  // Invalid enabled curve refuses before touching
  // the document; disabled ignores it.
  tb::StrengthCurve139 broken;
  broken.points.push_back(pt(0.5, 2.0));
  ter::TerrainBrushDoc guarded = make_doc(24, 18, 2);
  const std::uint64_t revision_before = guarded.revision();
  const ter::StrokeResult refused_stroke =
      tb::apply_stroke139(&guarded, 12, 9, settings(),
                          broken, true);
  check(!refused_stroke.ok() &&
            contains(refused_stroke.error, "TerrainBrush139") &&
            guarded.revision() == revision_before &&
            guarded.undo_depth() == 0,
        "invalid enabled curve refused, doc untouched");
  check(tb::apply_stroke139(&guarded, 12, 9, settings(),
                            broken, false)
            .ok(),
        "invalid disabled curve ignored, stroke ok");
  check(contains(tb::apply_stroke139(nullptr, 0, 0,
                                     settings(), flat, true)
                     .error,
                 "NullTarget"),
        "null doc apply refused by name");

  // Section state setters.
  tb::SectionState139 state;
  check(tb::set_ring_count139(&state, 12).empty() &&
            contains(tb::set_ring_count139(&state, 3),
                     "RingCountOutOfRange") &&
            state.ring_count == 12,
        "ring count bounds transactional");
  state.curve = broken;
  state.curve_enabled = false;
  check(contains(tb::set_curve_enabled139(&state, true),
                 "TerrainBrush139") &&
            !state.curve_enabled,
        "enabling broken curve refused, stays disabled");
  const std::string described = tb::describe139(state, nullptr);
  check(contains(described, "registry=68") &&
            contains(described, "real_window=NOT_VERIFIED") &&
            contains(described, "piecewise_linear") &&
            contains(described, "persistence=NOT_DONE"),
        "describe carries caliber");
}

void test_panels77_path() {
  ter::TerrainBrushDoc doc = make_doc(24, 18, 2);
  p77::TerrainState state;
  state.centre_x = 12.0;
  state.centre_y = 9.0;
  state.brush = settings();
  check(tb::apply_curve_preset139(
            &state.brush139.curve,
            tb::CurvePreset139::Plateau)
            .empty(),
        "panel state plateau preset");
  const ter::StrokeResult stroke =
      p77::apply_terrain_brush(&state, &doc);
  check(stroke.ok() && stroke.affected_cells > 0 &&
            state.brush139.strokes_applied == 1 &&
            contains(state.last_stroke, "cells affected"),
        "panels77 Apply path uses curve, counter moves");
  state.brush139.curve_enabled = false;
  check(p77::apply_terrain_brush(&state, &doc).ok() &&
            state.brush139.strokes_applied == 1,
        "disabled curve stroke not counted as curve stroke");
  check(p77::undo_terrain_brush(&state, &doc).error.empty(),
        "panel undo still works");
}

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



// ---- Headless frames ------------------------------
// Mirrored chrome around the real sections
// (EditorApp::frame needs an RHI device; this is
// not a captured EditorApp frame). The mount
// smoke below drives the real
// draw_content_browser with both sections inside.

// ---- Headless frames ------------------------------
// The real Landscape panel (draw_terrain_brush)
// with the 139 section inside, CPU-rasterized.
// EditorApp::frame needs an RHI device, so this
// is the real panel window, not a captured
// whole EditorApp frame.

struct Frame139 {
  p77::TerrainState state;
  ter::TerrainBrushDoc doc;
  p77::TerrainResult result;
};

void seed_frame(Frame139& frame) {
  check(frame.doc.init(48, 36, 3).empty(),
        "frame grid init");
  bool seeded = true;
  for (std::size_t y = 0; y < frame.doc.height(); ++y)
    for (std::size_t x = 0; x < frame.doc.width(); ++x) {
      const double h =
          6.0 * std::sin(static_cast<double>(x) * 0.16) *
              std::cos(static_cast<double>(y) * 0.13) +
          static_cast<double>(x) * 0.12;
      seeded = frame.doc.set_height_at(x, y, h).empty() &&
               seeded;
    }
  check(seeded, "frame heights seeded");
  frame.state.centre_x = 24.0;
  frame.state.centre_y = 18.0;
  frame.state.brush = settings(ter::BrushMode::Raise,
                               ter::FalloffCurve::Smooth,
                               9.0, 2.5);
}

void render_frame139(Frame139& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p77::draw_terrain_brush(
      "Landscape###terrain_brush", &frame.state,
      &frame.doc);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "landscape panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 1240;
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

  Frame139 frame;
  seed_frame(frame);
  check(tb::apply_curve_preset139(
            &frame.state.brush139.curve,
            tb::CurvePreset139::Plateau)
            .empty(),
        "frame plateau preset");
  frame.state.brush139.selected_point = 2;
  const ter::StrokeResult stroke =
      p77::apply_terrain_brush(&frame.state, &frame.doc);
  check(stroke.ok() && stroke.affected_cells > 0,
        "frame stroke applied through panel path");
  render_frame139(frame, ui, width, height);
  check(frame.result.brush139.preview_valid &&
            frame.result.brush139_probe.drawn &&
            frame.result.brush139_probe.profile_samples ==
                tb::kProfileSamples139 &&
            frame.result.brush139_probe.has_prediction &&
            frame.result.brush139_probe.predicted_affected ==
                stroke.affected_cells,
        "section inside Landscape, prediction matches "
        "applied stroke");
  check(frame.result.brush139_probe.rings_drawn > 0 &&
            contains(frame.result.brush139_probe.footer,
                     "registry=68"),
        "gradient rings drawn, footer caliber");
  const std::vector<std::uint8_t> en_image =
      capture("terrainbrush139_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en landscape panel rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              frame.result.brush139_probe.footer.c_str());

  // Ring curve: hollow centre preview + prediction.
  check(tb::apply_curve_preset139(
            &frame.state.brush139.curve,
            tb::CurvePreset139::Ring)
            .empty(),
        "frame ring preset");
  frame.state.brush139.selected_point = 2;
  render_frame139(frame, ui, width, height);
  check(frame.result.brush139.preview_valid &&
            frame.result.brush139_probe.peak_value > 0.0 &&
            frame.result.brush139_probe.predicted_affected <
                stroke.affected_cells,
        "ring frame prediction smaller than plateau");
  (void)capture("terrainbrush139_en_ring.png");

  // Monotonic shape refuses the ring preset by
  // name; the refusal stands in the section and
  // the ring curve is unchanged.
  tb::StrengthCurve139 mono;
  check(tb::set_curve_shape139(
            &mono,
            tb::CurveShape139::MonotonicNonIncreasing)
            .empty(),
        "frame mono shape");
  frame.state.brush139.curve = mono;
  const std::string refusal = tb::apply_curve_preset139(
      &frame.state.brush139.curve, tb::CurvePreset139::Ring);
  check(contains(refusal, "CurvePresetRefused"),
        "frame ring refusal named");
  frame.state.brush139.last_error = refusal;
  render_frame139(frame, ui, width, height);
  check(frame.state.brush139.curve == mono &&
            frame.result.brush139.preview_valid,
        "refused preset left curve unchanged in frame");
  (void)capture("terrainbrush139_en_refused.png");

  // Uninitialized grid: section still draws, no
  // prediction invented.
  Frame139 empty;
  render_frame139(empty, ui, width, height);
  check(empty.result.brush139_probe.drawn &&
            !empty.result.brush139_probe.has_prediction,
        "empty grid section drawn, no prediction");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance139-20261227";
  test_verdict_and_validation();
  test_sampling_presets_edits();
  test_effective_and_preview();
  test_footprint_and_apply();
  test_panels77_path();
  test_frames(dir);
  std::printf("editor139 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
