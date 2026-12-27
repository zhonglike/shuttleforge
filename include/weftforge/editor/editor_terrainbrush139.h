#pragma once

// Shuttleforge editor, 139th cut B group
// (2026-12-27): terrain sculpting brush preview
// and strength-curve upgrade on top of the 57th
// cut terrain brush (editor_terrain_brush57.h)
// and its Landscape panel (panels77
// draw_terrain_brush). Mounted as a section of
// that existing Landscape panel; a section, not
// a panel -- nothing registers, the app registry
// stays at 68 panels, the i18n app table stays
// 114 entries, section copy is English only
// matching the panel, so the CJK merge count
// stays 359: ripple zero. EditorApp reaches the
// section through the existing terrain_brush
// panel dispatch; editor_app.cpp is unchanged.
//
// What lands:
//   1. Strength curve: control points over
//      normalised brush distance t in [0,1]
//      (endpoints pinned at t=0 and t=1, values
//      in [0,1], 2..16 points, minimum t gap),
//      piecewise-linear sampling, two shape
//      contracts -- Arbitrary (ring/bump curves
//      allowed) and MonotonicNonIncreasing
//      (centre strongest, never rising outward).
//      Presets Flat / LinearDown / SmoothDown /
//      Plateau / Ring. Every edit (add, remove,
//      move, replace, shape switch, preset) is
//      transactional: a candidate is validated
//      whole and refused by name, leaving the
//      curve byte-identical.
//   2. Effective weight composition:
//      w(t) = falloff57(t) * curve(t) when the
//      curve is enabled, plain falloff57(t)
//      when it is not. The default curve is
//      Flat (value 1 everywhere), so enabling
//      the section changes no stroke until the
//      curve is edited.
//   3. Preview data: a 33-sample profile
//      (falloff / curve / effective per t),
//      9 gradient stops, centre / peak / inner
//      (largest t with w >= 0.5) / outer
//      (largest t with w >= 0.05) radii in
//      cells, the weighted-disc area integral
//      2*pi*int(w(t)*t dt) and the matching
//      footprint cell estimate, plus an exact
//      footprint prediction (affected /
//      out-of-bounds cell counts) that mirrors
//      the apply loop cell for cell.
//   4. Overlay rendering: concentric falloff
//      gradient rings, the radius ring, the
//      inner half-strength ring and a centre
//      cross, drawn both on the Landscape
//      height preview (replacing the single
//      footprint circle when the preview builds)
//      and on the section's own top-down disc.
//      The section also draws the curve editor
//      canvas (effective profile + curve line +
//      control-point handles; click selects,
//      drag moves through the transactional
//      API, double-click adds, right-click on
//      an interior point removes) with numeric
//      sliders for the selected point as the
//      deterministic path.
//   5. Apply wiring: apply_stroke139 routes
//      through terrain57 apply_stroke_weighted
//      (added this cut; the legacy apply_stroke
//      delegates to it with the plain falloff),
//      so curve-shaped strokes keep the exact
//      undo/redo, clamping and out-of-bounds
//      accounting of the 57th cut. panels77
//      apply_terrain_brush -- the Apply Stroke
//      button path -- calls apply_stroke139.
//
// Honest gaps: the curve shapes height and
// weight strokes only through the one weight
// function; there is no per-mode curve, no
// curve persistence to disk and no spline
// interpolation (piecewise linear, disclosed).
// Real window / real click / GPU terrain
// NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only). A3 is not authorised
// (a3_online_authorized=false); no claim of
// surpassing UE is made. Including this header
// needs the vendored ImGui include path; only
// .cpp files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_terrain_brush57.h"

namespace wf::editor::terrainbrush139 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInLandscape = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr std::size_t kAppPanelCount139 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMinCurvePoints139 = 2;
inline constexpr std::size_t kMaxCurvePoints139 = 16;
inline constexpr double kMinPointGap139 = 0.01;
inline constexpr std::size_t kProfileSamples139 = 33;
inline constexpr std::size_t kGradientStops139 = 9;
inline constexpr int kMinRings139 = 4;
inline constexpr int kMaxRings139 = 32;
inline constexpr double kInnerThreshold139 = 0.5;
inline constexpr double kOuterThreshold139 = 0.05;

namespace ter = terrain57;

enum class CurveShape139 {
  Arbitrary,
  MonotonicNonIncreasing,
};

enum class CurvePreset139 {
  Flat,
  LinearDown,
  SmoothDown,
  Plateau,
  Ring,
};

inline const char* curve_shape_name139(
    CurveShape139 shape) {
  switch (shape) {
    case CurveShape139::Arbitrary: return "arbitrary";
    case CurveShape139::MonotonicNonIncreasing:
      return "monotonic_non_increasing";
  }
  return "unknown";
}

inline const char* curve_preset_name139(
    CurvePreset139 preset) {
  switch (preset) {
    case CurvePreset139::Flat: return "flat";
    case CurvePreset139::LinearDown: return "linear_down";
    case CurvePreset139::SmoothDown: return "smooth_down";
    case CurvePreset139::Plateau: return "plateau";
    case CurvePreset139::Ring: return "ring";
  }
  return "unknown";
}

struct CurvePoint139 {
  double t = 0.0;      // normalised distance [0,1]
  double value = 1.0;  // strength multiplier [0,1]
  bool operator==(const CurvePoint139& other) const {
    return t == other.t && value == other.value;
  }
};

struct StrengthCurve139 {
  CurveShape139 shape = CurveShape139::Arbitrary;
  // Default Flat: value 1 at both ends, so the
  // composed weight equals the plain falloff.
  std::vector<CurvePoint139> points{
      CurvePoint139{0.0, 1.0}, CurvePoint139{1.0, 1.0}};
  bool operator==(const StrengthCurve139& other) const {
    return shape == other.shape && points == other.points;
  }
};

namespace detail {
inline std::string err139(const char* name,
                          const std::string& detail_text) {
  return std::string("TerrainBrush139") + name + ":" +
         detail_text;
}
inline std::string num139(double value) {
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%.6g", value);
  return buffer;
}
}  // namespace detail

inline bool is_monotonic139(
    const StrengthCurve139& curve) {
  for (std::size_t i = 1; i < curve.points.size(); ++i)
    if (curve.points[i].value > curve.points[i - 1].value)
      return false;
  return true;
}

// Whole-curve validation; "" when valid. Every
// refusal names the broken rule and the values.
inline std::string validate_curve139(
    const StrengthCurve139& curve) {
  const std::vector<CurvePoint139>& points = curve.points;
  if (points.size() < kMinCurvePoints139)
    return detail::err139(
        "CurveTooFewPoints",
        "points=" + std::to_string(points.size()) +
            ":min=" + std::to_string(kMinCurvePoints139));
  if (points.size() > kMaxCurvePoints139)
    return detail::err139(
        "CurveTooManyPoints",
        "points=" + std::to_string(points.size()) +
            ":max=" + std::to_string(kMaxCurvePoints139));
  for (std::size_t i = 0; i < points.size(); ++i) {
    const CurvePoint139& point = points[i];
    if (!std::isfinite(point.t) ||
        !std::isfinite(point.value))
      return detail::err139(
          "CurvePointNotFinite",
          "index=" + std::to_string(i));
    if (point.t < 0.0 || point.t > 1.0)
      return detail::err139(
          "CurvePointTOutOfRange",
          "index=" + std::to_string(i) +
              ":t=" + detail::num139(point.t));
    if (point.value < 0.0 || point.value > 1.0)
      return detail::err139(
          "CurvePointValueOutOfRange",
          "index=" + std::to_string(i) +
              ":value=" + detail::num139(point.value));
    if (i > 0) {
      const double gap = point.t - points[i - 1].t;
      if (!(gap > 0.0))
        return detail::err139(
            "CurvePointsNotIncreasing",
            "index=" + std::to_string(i) +
                ":t=" + detail::num139(point.t) +
                ":prev_t=" +
                detail::num139(points[i - 1].t));
      if (gap < kMinPointGap139)
        return detail::err139(
            "CurvePointGapTooSmall",
            "index=" + std::to_string(i) +
                ":gap=" + detail::num139(gap) +
                ":min_gap=" +
                detail::num139(kMinPointGap139));
    }
  }
  if (points.front().t != 0.0)
    return detail::err139(
        "CurveStartNotZero",
        "t=" + detail::num139(points.front().t));
  if (points.back().t != 1.0)
    return detail::err139(
        "CurveEndNotOne",
        "t=" + detail::num139(points.back().t));
  if (curve.shape ==
          CurveShape139::MonotonicNonIncreasing &&
      !is_monotonic139(curve)) {
    for (std::size_t i = 1; i < points.size(); ++i)
      if (points[i].value > points[i - 1].value)
        return detail::err139(
            "CurveNotMonotonic",
            "index=" + std::to_string(i) +
                ":value=" + detail::num139(points[i].value) +
                ":prev_value=" +
                detail::num139(points[i - 1].value));
  }
  return "";
}

// Piecewise-linear sample. The curve is assumed
// valid (validate_curve139); t clamps to [0,1]
// and a non-finite t samples 0 so a bad caller
// cannot sculpt.
inline double sample_curve139(
    const StrengthCurve139& curve, double t) {
  if (!std::isfinite(t) || curve.points.empty())
    return 0.0;
  const std::vector<CurvePoint139>& points = curve.points;
  if (t <= points.front().t) return points.front().value;
  if (t >= points.back().t) return points.back().value;
  for (std::size_t i = 1; i < points.size(); ++i) {
    if (t > points[i].t) continue;
    const CurvePoint139& lo = points[i - 1];
    const CurvePoint139& hi = points[i];
    const double span = hi.t - lo.t;
    if (!(span > 0.0)) return hi.value;
    const double f = (t - lo.t) / span;
    return lo.value + (hi.value - lo.value) * f;
  }
  return points.back().value;
}

// Preset point sets. Ring is non-monotonic by
// design (hollow centre, peak mid-radius);
// applying it under the monotonic shape is a
// named refusal, never a silent clamp.
inline StrengthCurve139 preset_curve139(
    CurvePreset139 preset, CurveShape139 shape) {
  StrengthCurve139 curve;
  curve.shape = shape;
  curve.points.clear();
  const auto add = [&curve](double t, double value) {
    CurvePoint139 point;
    point.t = t;
    point.value = value;
    curve.points.push_back(point);
  };
  switch (preset) {
    case CurvePreset139::Flat:
      add(0.0, 1.0);
      add(1.0, 1.0);
      break;
    case CurvePreset139::LinearDown:
      add(0.0, 1.0);
      add(1.0, 0.0);
      break;
    case CurvePreset139::SmoothDown:
      add(0.0, 1.0);
      add(0.25, 0.84375);
      add(0.5, 0.5);
      add(0.75, 0.15625);
      add(1.0, 0.0);
      break;
    case CurvePreset139::Plateau:
      add(0.0, 1.0);
      add(0.5, 1.0);
      add(0.8, 0.35);
      add(1.0, 0.0);
      break;
    case CurvePreset139::Ring:
      add(0.0, 0.0);
      add(0.35, 0.55);
      add(0.6, 1.0);
      add(0.85, 0.4);
      add(1.0, 0.0);
      break;
  }
  return curve;
}

// ---- Transactional curve edits -------------------
// Each edit validates a candidate whole; on a
// named refusal the live curve is untouched.

inline std::string commit_curve139(
    StrengthCurve139* curve, StrengthCurve139 candidate,
    const char* op) {
  if (curve == nullptr)
    return detail::err139("NullTarget", op);
  const std::string error = validate_curve139(candidate);
  if (!error.empty()) return error;
  *curve = std::move(candidate);
  return "";
}

inline std::string set_curve_points139(
    StrengthCurve139* curve,
    std::vector<CurvePoint139> points) {
  if (curve == nullptr)
    return detail::err139("NullTarget", "set_points");
  StrengthCurve139 candidate = *curve;
  candidate.points = std::move(points);
  return commit_curve139(curve, std::move(candidate),
                         "set_points");
}

inline std::string add_curve_point139(
    StrengthCurve139* curve, double t, double value,
    std::size_t* index_out = nullptr) {
  if (curve == nullptr)
    return detail::err139("NullTarget", "add_point");
  StrengthCurve139 candidate = *curve;
  CurvePoint139 point;
  point.t = t;
  point.value = value;
  std::size_t at = 0;
  while (at < candidate.points.size() &&
         candidate.points[at].t < t)
    ++at;
  candidate.points.insert(
      candidate.points.begin() +
          static_cast<std::ptrdiff_t>(at),
      point);
  const std::string error = commit_curve139(
      curve, std::move(candidate), "add_point");
  if (error.empty() && index_out != nullptr)
    *index_out = at;
  return error;
}

inline std::string remove_curve_point139(
    StrengthCurve139* curve, std::size_t index) {
  if (curve == nullptr)
    return detail::err139("NullTarget", "remove_point");
  if (index >= curve->points.size())
    return detail::err139(
        "CurvePointIndexOutOfRange",
        "index=" + std::to_string(index) +
            ":points=" +
            std::to_string(curve->points.size()));
  if (index == 0 || index + 1 == curve->points.size())
    return detail::err139(
        "CurveEndpointPinned",
        "index=" + std::to_string(index) +
            ":endpoints t=0 and t=1 cannot be removed");
  StrengthCurve139 candidate = *curve;
  candidate.points.erase(
      candidate.points.begin() +
      static_cast<std::ptrdiff_t>(index));
  return commit_curve139(curve, std::move(candidate),
                         "remove_point");
}

inline std::string move_curve_point139(
    StrengthCurve139* curve, std::size_t index,
    double new_t, double new_value) {
  if (curve == nullptr)
    return detail::err139("NullTarget", "move_point");
  if (index >= curve->points.size())
    return detail::err139(
        "CurvePointIndexOutOfRange",
        "index=" + std::to_string(index) +
            ":points=" +
            std::to_string(curve->points.size()));
  const bool endpoint =
      index == 0 || index + 1 == curve->points.size();
  if (endpoint && new_t != curve->points[index].t)
    return detail::err139(
        "CurveEndpointTLocked",
        "index=" + std::to_string(index) +
            ":t=" + detail::num139(curve->points[index].t) +
            ":new_t=" + detail::num139(new_t));
  StrengthCurve139 candidate = *curve;
  candidate.points[index].t = new_t;
  candidate.points[index].value = new_value;
  return commit_curve139(curve, std::move(candidate),
                         "move_point");
}

inline std::string set_curve_shape139(
    StrengthCurve139* curve, CurveShape139 shape) {
  if (curve == nullptr)
    return detail::err139("NullTarget", "set_shape");
  StrengthCurve139 candidate = *curve;
  candidate.shape = shape;
  return commit_curve139(curve, std::move(candidate),
                         "set_shape");
}

inline std::string apply_curve_preset139(
    StrengthCurve139* curve, CurvePreset139 preset) {
  if (curve == nullptr)
    return detail::err139("NullTarget", "apply_preset");
  StrengthCurve139 candidate =
      preset_curve139(preset, curve->shape);
  const std::string error = validate_curve139(candidate);
  if (!error.empty())
    return detail::err139(
        "CurvePresetRefused",
        std::string("preset=") +
            curve_preset_name139(preset) + ":" + error);
  *curve = std::move(candidate);
  return "";
}

// ---- Effective weight + preview data -------------

inline double effective_weight139(
    const ter::BrushSettings& settings,
    const StrengthCurve139& curve, bool curve_enabled,
    double t) {
  const double falloff =
      ter::falloff_weight(settings.falloff, t);
  if (!curve_enabled) return falloff;
  return falloff * sample_curve139(curve, t);
}

struct ProfileSample139 {
  double t = 0.0;
  double falloff = 0.0;
  double curve = 1.0;
  double effective = 0.0;
};

struct BrushPreview139 {
  bool curve_enabled = false;
  double radius_cells = 0.0;
  double strength = 0.0;
  std::vector<ProfileSample139> profile;
  std::vector<ProfileSample139> gradient;
  double centre_value = 0.0;
  double peak_t = 0.0;
  double peak_value = 0.0;
  // Largest t with effective >= threshold, -1
  // when the profile never reaches it.
  double inner_t = -1.0;
  double outer_t = -1.0;
  double inner_radius_cells = 0.0;
  double outer_radius_cells = 0.0;
  // 2*pi*int_0^1 effective(t)*t dt and the
  // matching weighted footprint in cells.
  double area_integral = 0.0;
  double footprint_cells_estimate = 0.0;
};

// Builds the preview for the panel's current
// brush settings. Settings and (when enabled)
// curve are validated by name; on refusal *out
// is untouched.
inline std::string build_preview139(
    const ter::BrushSettings& settings,
    const StrengthCurve139& curve, bool curve_enabled,
    std::size_t layers, BrushPreview139* out) {
  if (out == nullptr)
    return detail::err139("NullTarget", "build_preview");
  const std::string settings_error =
      ter::TerrainBrushDoc::validate_settings(settings,
                                              layers);
  if (!settings_error.empty()) return settings_error;
  if (curve_enabled) {
    const std::string curve_error =
        validate_curve139(curve);
    if (!curve_error.empty()) return curve_error;
  }
  BrushPreview139 made;
  made.curve_enabled = curve_enabled;
  made.radius_cells = settings.radius_cells;
  made.strength = settings.strength;
  const auto sample_at = [&](double t) {
    ProfileSample139 sample;
    sample.t = t;
    sample.falloff =
        ter::falloff_weight(settings.falloff, t);
    sample.curve =
        curve_enabled ? sample_curve139(curve, t) : 1.0;
    sample.effective = sample.falloff * sample.curve;
    return sample;
  };
  for (std::size_t i = 0; i < kProfileSamples139; ++i) {
    const double t =
        static_cast<double>(i) /
        static_cast<double>(kProfileSamples139 - 1);
    made.profile.push_back(sample_at(t));
  }
  for (std::size_t i = 0; i < kGradientStops139; ++i) {
    const double t =
        static_cast<double>(i) /
        static_cast<double>(kGradientStops139 - 1);
    made.gradient.push_back(sample_at(t));
  }
  made.centre_value = made.profile.front().effective;
  // Fine scan for peak, threshold radii and the
  // area integral (trapezoid on effective*t).
  constexpr int kFineSteps = 2000;
  double integral = 0.0;
  double prev = 0.0;  // effective(0)*0
  for (int i = 0; i <= kFineSteps; ++i) {
    const double t = static_cast<double>(i) /
                     static_cast<double>(kFineSteps);
    const double w = effective_weight139(
        settings, curve, curve_enabled, t);
    if (w > made.peak_value) {
      made.peak_value = w;
      made.peak_t = t;
    }
    if (w >= kInnerThreshold139) made.inner_t = t;
    if (w >= kOuterThreshold139) made.outer_t = t;
    const double integrand = w * t;
    if (i > 0)
      integral +=
          0.5 * (prev + integrand) /
          static_cast<double>(kFineSteps);
    prev = integrand;
  }
  constexpr double kPi = 3.14159265358979323846;
  made.area_integral = 2.0 * kPi * integral;
  made.footprint_cells_estimate =
      made.area_integral * settings.radius_cells *
      settings.radius_cells;
  if (made.inner_t >= 0.0)
    made.inner_radius_cells =
        made.inner_t * settings.radius_cells;
  if (made.outer_t >= 0.0)
    made.outer_radius_cells =
        made.outer_t * settings.radius_cells;
  *out = std::move(made);
  return "";
}

struct Footprint139 {
  std::size_t affected_cells = 0;
  std::size_t out_of_bounds_cells = 0;
};

// Exact footprint prediction: the same cell loop
// bounds and w > 0 test as the terrain57 apply
// path, so predicted counts equal the stroke
// report counts for the same inputs.
inline std::string predict_footprint139(
    std::size_t grid_width, std::size_t grid_height,
    double centre_x, double centre_y,
    const ter::BrushSettings& settings,
    const StrengthCurve139& curve, bool curve_enabled,
    Footprint139* out) {
  if (out == nullptr)
    return detail::err139("NullTarget",
                          "predict_footprint");
  if (grid_width == 0 || grid_height == 0)
    return detail::err139(
        "GridEmpty",
        "grid=" + std::to_string(grid_width) + "x" +
            std::to_string(grid_height));
  if (!std::isfinite(centre_x) || !std::isfinite(centre_y))
    return detail::err139("CentreNotFinite",
                          "predict_footprint");
  // Footprint counts do not depend on the paint
  // layer; validate radius/strength/flatten with
  // a layer count that cannot trip the layer rule.
  const std::size_t layers_for_validation =
      settings.target_layer < 1000000
          ? settings.target_layer + 1
          : settings.target_layer;
  const std::string settings_error =
      ter::TerrainBrushDoc::validate_settings(
          settings, layers_for_validation);
  if (!settings_error.empty()) return settings_error;
  if (curve_enabled) {
    const std::string curve_error =
        validate_curve139(curve);
    if (!curve_error.empty()) return curve_error;
  }
  const double radius = settings.radius_cells;
  const long long x0 =
      static_cast<long long>(std::floor(centre_x - radius));
  const long long x1 =
      static_cast<long long>(std::ceil(centre_x + radius));
  const long long y0 =
      static_cast<long long>(std::floor(centre_y - radius));
  const long long y1 =
      static_cast<long long>(std::ceil(centre_y + radius));
  Footprint139 made;
  for (long long gy = y0; gy <= y1; ++gy) {
    for (long long gx = x0; gx <= x1; ++gx) {
      const double dx = static_cast<double>(gx) - centre_x;
      const double dy = static_cast<double>(gy) - centre_y;
      const double dist = std::sqrt(dx * dx + dy * dy);
      const double w = effective_weight139(
          settings, curve, curve_enabled, dist / radius);
      if (!(w > 0.0)) continue;
      if (gx < 0 || gy < 0 ||
          gx >= static_cast<long long>(grid_width) ||
          gy >= static_cast<long long>(grid_height))
        ++made.out_of_bounds_cells;
      else
        ++made.affected_cells;
    }
  }
  *out = made;
  return "";
}

// ---- Apply wiring --------------------------------
// Curve enabled: the composed weight drives the
// terrain57 weighted stroke (same undo, clamp
// and out-of-bounds accounting). Curve disabled:
// the plain 57th-cut stroke, byte for byte. An
// invalid enabled curve refuses by name before
// any cell is touched.
inline ter::StrokeResult apply_stroke139(
    ter::TerrainBrushDoc* doc, double centre_x,
    double centre_y, const ter::BrushSettings& settings,
    const StrengthCurve139& curve, bool curve_enabled) {
  ter::StrokeResult result;
  if (doc == nullptr) {
    result.error = detail::err139("NullTarget", "apply");
    return result;
  }
  if (!curve_enabled)
    return doc->apply_stroke(centre_x, centre_y, settings);
  const std::string curve_error = validate_curve139(curve);
  if (!curve_error.empty()) {
    result.error = curve_error;
    return result;
  }
  const ter::BrushSettings captured_settings = settings;
  const StrengthCurve139 captured_curve = curve;
  return doc->apply_stroke_weighted(
      centre_x, centre_y, settings,
      [captured_settings, captured_curve](double t) {
        return effective_weight139(captured_settings,
                                   captured_curve, true, t);
      });
}

// ---- Section state -------------------------------

struct SectionState139 {
  bool curve_enabled = true;
  StrengthCurve139 curve;
  bool show_gradient = true;
  int ring_count = 12;
  std::size_t selected_point = 0;
  int dragging_point = -1;  // -1 = not dragging
  std::size_t strokes_applied = 0;
  std::string last_error;
  std::string last_status;
};

inline std::string set_curve_enabled139(
    SectionState139* state, bool enabled) {
  if (state == nullptr)
    return detail::err139("NullTarget", "set_enabled");
  if (enabled) {
    const std::string error =
        validate_curve139(state->curve);
    if (!error.empty()) return error;
  }
  state->curve_enabled = enabled;
  return "";
}

inline std::string set_ring_count139(SectionState139* state,
                                     int ring_count) {
  if (state == nullptr)
    return detail::err139("NullTarget", "set_ring_count");
  if (ring_count < kMinRings139 ||
      ring_count > kMaxRings139)
    return detail::err139(
        "RingCountOutOfRange",
        "rings=" + std::to_string(ring_count) +
            ":range=" + std::to_string(kMinRings139) +
            ".." + std::to_string(kMaxRings139));
  state->ring_count = ring_count;
  return "";
}

inline std::string describe139(
    const SectionState139& state,
    const BrushPreview139* preview) {
  std::string text = "TerrainBrush139 curve=";
  text += state.curve_enabled ? "enabled" : "disabled";
  text += " shape=";
  text += curve_shape_name139(state.curve.shape);
  text += " points=" +
          std::to_string(state.curve.points.size());
  text += is_monotonic139(state.curve)
              ? " monotonic=yes"
              : " monotonic=no";
  if (preview != nullptr) {
    text += " radius_cells=" +
            detail::num139(preview->radius_cells);
    text += " inner_radius_cells=" +
            detail::num139(preview->inner_radius_cells);
    text += " peak=" + detail::num139(preview->peak_value);
    text += " area_integral=" +
            detail::num139(preview->area_integral);
  }
  text += " strokes_applied=" +
          std::to_string(state.strokes_applied);
  text += " interpolation=piecewise_linear";
  text += " persistence=NOT_DONE";
  text += " real_window=NOT_VERIFIED";
  text += " real_click=NOT_VERIFIED";
  text += " gpu=NOT_VERIFIED registry=68";
  return text;
}

// ---- Overlay rendering ---------------------------
// Concentric gradient rings (alpha follows the
// effective weight), solid radius ring, inner
// half-strength ring, centre cross. Returns the
// gradient rings drawn (0 for a null draw list
// or a non-positive radius).
inline std::size_t draw_overlay139(
    ImDrawList* draw, ImVec2 centre_px, float radius_px,
    const BrushPreview139& preview, bool show_gradient,
    int ring_count, float radius_py = -1.0f) {
  if (draw == nullptr || !(radius_px > 0.0f)) return 0;
  // The height preview stretches cells to the
  // child rect, so the true footprint there is
  // an ellipse; radius_py carries the y scale.
  if (!(radius_py > 0.0f)) radius_py = radius_px;
  std::size_t rings_drawn = 0;
  if (show_gradient && ring_count > 0) {
    for (int i = ring_count - 1; i >= 0; --i) {
      const double t =
          (static_cast<double>(i) + 0.5) /
          static_cast<double>(ring_count);
      double w = 0.0;
      if (!preview.profile.empty()) {
        const double scaled =
            t * static_cast<double>(
                    preview.profile.size() - 1);
        const std::size_t lo = static_cast<std::size_t>(
            std::floor(scaled));
        const std::size_t hi =
            std::min(lo + 1, preview.profile.size() - 1);
        const double f = scaled - static_cast<double>(lo);
        w = preview.profile[lo].effective +
            (preview.profile[hi].effective -
             preview.profile[lo].effective) *
                f;
      }
      const int alpha = static_cast<int>(
          std::clamp(w, 0.0, 1.0) * 110.0);
      if (alpha <= 0) continue;
      const float ring_f = static_cast<float>(i + 1) /
                           static_cast<float>(ring_count);
      draw->AddEllipseFilled(
          centre_px,
          ImVec2(radius_px * ring_f, radius_py * ring_f),
          IM_COL32(255, 190, 70, alpha), 0.0f, 64);
      ++rings_drawn;
    }
  }
  draw->AddEllipse(centre_px, ImVec2(radius_px, radius_py),
                   IM_COL32(255, 210, 90, 255), 0.0f, 64,
                   2.0f);
  if (preview.inner_t > 0.0) {
    const float inner_px =
        radius_px * static_cast<float>(preview.inner_t);
    const float inner_py =
        radius_py * static_cast<float>(preview.inner_t);
    // Segmented inner ring so it reads apart from
    // the solid radius ring.
    constexpr int kSegments = 40;
    constexpr double kPi = 3.14159265358979323846;
    for (int i = 0; i < kSegments; i += 2) {
      const double a0 = 2.0 * kPi * i / kSegments;
      const double a1 = 2.0 * kPi * (i + 1) / kSegments;
      draw->AddLine(
          ImVec2(centre_px.x +
                     inner_px * static_cast<float>(
                                    std::cos(a0)),
                 centre_px.y +
                     inner_py * static_cast<float>(
                                    std::sin(a0))),
          ImVec2(centre_px.x +
                     inner_px * static_cast<float>(
                                    std::cos(a1)),
                 centre_px.y +
                     inner_py * static_cast<float>(
                                    std::sin(a1))),
          IM_COL32(120, 220, 255, 255), 1.5f);
    }
  }
  const float arm =
      std::min(10.0f, std::min(radius_px, radius_py) * 0.25f);
  draw->AddLine(ImVec2(centre_px.x - arm, centre_px.y),
                ImVec2(centre_px.x + arm, centre_px.y),
                IM_COL32(255, 210, 90, 255), 1.5f);
  draw->AddLine(ImVec2(centre_px.x, centre_px.y - arm),
                ImVec2(centre_px.x, centre_px.y + arm),
                IM_COL32(255, 210, 90, 255), 1.5f);
  draw->AddCircleFilled(centre_px, 3.0f,
                        IM_COL32(255, 210, 90, 255));
  return rings_drawn;
}

// ---- Section render ------------------------------
// English copy matching the Landscape panel;
// drawn inside draw_terrain_brush under the
// height preview. Settings come from the panel
// controls above; the section edits the curve
// and the preview parameters only.

struct Probe139 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t profile_samples = 0;
  std::size_t gradient_stops = 0;
  std::size_t points_shown = 0;
  std::size_t rings_drawn = 0;
  double inner_radius_cells = 0.0;
  double peak_value = 0.0;
  bool has_prediction = false;
  std::size_t predicted_affected = 0;
  std::size_t predicted_out_of_bounds = 0;
};

struct SectionResult139 {
  std::string error;
  bool preview_valid = false;
};

namespace detail {
inline ImVec2 curve_to_px(ImVec2 origin, ImVec2 size,
                          double t, double value) {
  return ImVec2(
      origin.x + static_cast<float>(t) * size.x,
      origin.y + (1.0f - static_cast<float>(value)) *
                     size.y);
}
}  // namespace detail

inline SectionResult139 render_section139(
    SectionState139* state,
    const ter::BrushSettings& settings, double centre_x,
    double centre_y, std::size_t grid_width,
    std::size_t grid_height, std::size_t layers,
    Probe139* probe = nullptr) {
  SectionResult139 result;
  Probe139 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe139();
  if (state == nullptr) {
    result.error =
        detail::err139("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Brush falloff preview & strength curve";
  probe->points_shown = state->curve.points.size();

  BrushPreview139 preview;
  // No grid yet: the layer rule has nothing to
  // check against, so validate the rest only.
  const std::size_t layers_for_preview =
      layers > 0 ? layers
                 : (settings.target_layer < 1000000
                        ? settings.target_layer + 1
                        : settings.target_layer);
  const std::string preview_error = build_preview139(
      settings, state->curve, state->curve_enabled,
      layers_for_preview, &preview);
  result.preview_valid = preview_error.empty();
  if (result.preview_valid) {
    probe->profile_samples = preview.profile.size();
    probe->gradient_stops = preview.gradient.size();
    probe->inner_radius_cells =
        preview.inner_radius_cells;
    probe->peak_value = preview.peak_value;
  }
  Footprint139 footprint;
  std::string footprint_error;
  if (grid_width > 0 && grid_height > 0) {
    footprint_error = predict_footprint139(
        grid_width, grid_height, centre_x, centre_y,
        settings, state->curve, state->curve_enabled,
        &footprint);
    if (footprint_error.empty()) {
      probe->has_prediction = true;
      probe->predicted_affected = footprint.affected_cells;
      probe->predicted_out_of_bounds =
          footprint.out_of_bounds_cells;
    }
  }

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Brush falloff preview & strength curve");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(effective = falloff x curve; piecewise "
      "linear; real window NOT_VERIFIED)");
  bool enabled = state->curve_enabled;
  if (ImGui::Checkbox("Strength curve", &enabled)) {
    const std::string error =
        set_curve_enabled139(state, enabled);
    state->last_error = error;
  }
  ImGui::SameLine();
  ImGui::Checkbox("Gradient rings", &state->show_gradient);
  ImGui::SameLine();
  int rings = state->ring_count;
  ImGui::SetNextItemWidth(140.0f);
  if (ImGui::SliderInt("Rings", &rings, kMinRings139,
                       kMaxRings139)) {
    const std::string error = set_ring_count139(state, rings);
    if (!error.empty()) state->last_error = error;
  }
  ImGui::SetNextItemWidth(220.0f);
  if (ImGui::BeginCombo(
          "Curve shape",
          curve_shape_name139(state->curve.shape))) {
    constexpr CurveShape139 kShapes[] = {
        CurveShape139::Arbitrary,
        CurveShape139::MonotonicNonIncreasing};
    for (CurveShape139 shape : kShapes) {
      if (ImGui::Selectable(curve_shape_name139(shape),
                            state->curve.shape == shape)) {
        const std::string error =
            set_curve_shape139(&state->curve, shape);
        state->last_error = error;
        if (error.empty())
          state->last_status =
              std::string("curve shape ") +
              curve_shape_name139(shape);
      }
    }
    ImGui::EndCombo();
  }
  ImGui::SameLine();
  ImGui::TextDisabled("Presets:");
  constexpr CurvePreset139 kPresets[] = {
      CurvePreset139::Flat, CurvePreset139::LinearDown,
      CurvePreset139::SmoothDown, CurvePreset139::Plateau,
      CurvePreset139::Ring};
  for (CurvePreset139 preset : kPresets) {
    ImGui::SameLine();
    if (ImGui::SmallButton(curve_preset_name139(preset))) {
      const std::string error =
          apply_curve_preset139(&state->curve, preset);
      state->last_error = error;
      if (error.empty()) {
        state->selected_point = 0;
        state->last_status =
            std::string("preset ") +
            curve_preset_name139(preset) + " applied";
      }
    }
  }
  if (!preview_error.empty())
    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                       "%s", preview_error.c_str());

  // Curve editor canvas.
  if (ImGui::BeginChild("##brush139_curve",
                        ImVec2(0.0f, 180.0f), true,
                        ImGuiWindowFlags_NoScrollbar)) {
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 size = ImGui::GetContentRegionAvail();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    if (size.x > 8.0f && size.y > 8.0f) {
      const ImVec2 plot_origin(origin.x + 34.0f,
                               origin.y + 10.0f);
      const ImVec2 plot_size(size.x - 48.0f,
                             size.y - 34.0f);
      draw->AddRectFilled(
          plot_origin,
          ImVec2(plot_origin.x + plot_size.x,
                 plot_origin.y + plot_size.y),
          IM_COL32(24, 27, 34, 255));
      for (int i = 0; i <= 4; ++i) {
        const float f = static_cast<float>(i) / 4.0f;
        draw->AddLine(
            ImVec2(plot_origin.x + f * plot_size.x,
                   plot_origin.y),
            ImVec2(plot_origin.x + f * plot_size.x,
                   plot_origin.y + plot_size.y),
            IM_COL32(52, 58, 70, 255), 1.0f);
        draw->AddLine(
            ImVec2(plot_origin.x,
                   plot_origin.y + f * plot_size.y),
            ImVec2(plot_origin.x + plot_size.x,
                   plot_origin.y + f * plot_size.y),
            IM_COL32(52, 58, 70, 255), 1.0f);
      }
      draw->AddText(
          ImVec2(plot_origin.x, plot_origin.y +
                                    plot_size.y + 4.0f),
          IM_COL32(180, 188, 200, 255),
          "t = distance / radius");
      draw->AddText(ImVec2(origin.x + 2.0f, plot_origin.y),
                    IM_COL32(180, 188, 200, 255), "1");
      draw->AddText(
          ImVec2(origin.x + 2.0f,
                 plot_origin.y + plot_size.y - 12.0f),
          IM_COL32(180, 188, 200, 255), "0");
      if (result.preview_valid) {
        // Effective profile (amber) under the
        // curve itself (cyan).
        for (std::size_t i = 1; i < preview.profile.size();
             ++i) {
          const ProfileSample139& a = preview.profile[i - 1];
          const ProfileSample139& b = preview.profile[i];
          draw->AddLine(
              detail::curve_to_px(plot_origin, plot_size, a.t,
                                  a.effective),
              detail::curve_to_px(plot_origin, plot_size, b.t,
                                  b.effective),
              IM_COL32(255, 190, 70, 255), 2.0f);
          draw->AddLine(
              detail::curve_to_px(plot_origin, plot_size, a.t,
                                  a.curve),
              detail::curve_to_px(plot_origin, plot_size, b.t,
                                  b.curve),
              IM_COL32(120, 220, 255, 200), 1.5f);
        }
      }
      const std::vector<CurvePoint139>& points =
          state->curve.points;
      for (std::size_t i = 0; i < points.size(); ++i) {
        const ImVec2 at = detail::curve_to_px(
            plot_origin, plot_size, points[i].t,
            points[i].value);
        const bool selected = i == state->selected_point;
        draw->AddCircleFilled(
            at, selected ? 6.0f : 4.5f,
            selected ? IM_COL32(255, 240, 200, 255)
                     : IM_COL32(120, 220, 255, 255));
        draw->AddCircle(at, selected ? 6.0f : 4.5f,
                        IM_COL32(20, 24, 32, 255), 0, 1.5f);
      }
      // Mouse editing through the transactional
      // API; refusals land named in last_error
      // and the point stays where it was.
      const ImVec2 mouse = ImGui::GetMousePos();
      const bool inside =
          mouse.x >= plot_origin.x &&
          mouse.x <= plot_origin.x + plot_size.x &&
          mouse.y >= plot_origin.y &&
          mouse.y <= plot_origin.y + plot_size.y;
      const double mouse_t = std::clamp(
          static_cast<double>(mouse.x - plot_origin.x) /
              static_cast<double>(plot_size.x),
          0.0, 1.0);
      const double mouse_value = std::clamp(
          1.0 - static_cast<double>(mouse.y - plot_origin.y) /
                    static_cast<double>(plot_size.y),
          0.0, 1.0);
      const auto nearest_point = [&]() -> int {
        int best = -1;
        float best_dist = 14.0f;
        for (std::size_t i = 0; i < points.size(); ++i) {
          const ImVec2 at = detail::curve_to_px(
              plot_origin, plot_size, points[i].t,
              points[i].value);
          const float dx = mouse.x - at.x;
          const float dy = mouse.y - at.y;
          const float dist = std::sqrt(dx * dx + dy * dy);
          if (dist < best_dist) {
            best_dist = dist;
            best = static_cast<int>(i);
          }
        }
        return best;
      };
      if (ImGui::IsWindowHovered() && inside) {
        if (ImGui::IsMouseDoubleClicked(
                ImGuiMouseButton_Left)) {
          std::size_t added = 0;
          const std::string error = add_curve_point139(
              &state->curve, mouse_t, mouse_value, &added);
          state->last_error = error;
          if (error.empty()) state->selected_point = added;
        } else if (ImGui::IsMouseClicked(
                       ImGuiMouseButton_Left)) {
          const int hit = nearest_point();
          if (hit >= 0) {
            state->selected_point =
                static_cast<std::size_t>(hit);
            state->dragging_point = hit;
          }
        } else if (ImGui::IsMouseClicked(
                       ImGuiMouseButton_Right)) {
          const int hit = nearest_point();
          if (hit > 0 &&
              static_cast<std::size_t>(hit) + 1 <
                  points.size()) {
            const std::string error =
                remove_curve_point139(
                    &state->curve,
                    static_cast<std::size_t>(hit));
            state->last_error = error;
            if (error.empty() &&
                state->selected_point >=
                    state->curve.points.size())
              state->selected_point =
                  state->curve.points.size() - 1;
          }
        }
      }
      if (state->dragging_point >= 0) {
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
          const std::size_t index =
              static_cast<std::size_t>(
                  state->dragging_point);
          if (index < state->curve.points.size()) {
            const bool endpoint =
                index == 0 ||
                index + 1 == state->curve.points.size();
            const double drag_t =
                endpoint ? state->curve.points[index].t
                         : mouse_t;
            const std::string error = move_curve_point139(
                &state->curve, index, drag_t, mouse_value);
            if (!error.empty())
              state->last_error = error;
            else
              state->last_error.clear();
          }
        } else {
          state->dragging_point = -1;
        }
      }
    }
  }
  ImGui::EndChild();
  ImGui::TextDisabled(
      "cyan = curve, amber = effective (falloff x "
      "curve); drag points, double-click adds, "
      "right-click removes");

  // Selected-point numeric editing (the
  // deterministic path) plus add/remove.
  if (!state->curve.points.empty()) {
    if (state->selected_point >= state->curve.points.size())
      state->selected_point =
          state->curve.points.size() - 1;
    const std::size_t index = state->selected_point;
    const CurvePoint139& point = state->curve.points[index];
    ImGui::Text("Point %zu of %zu", index + 1,
                state->curve.points.size());
    float point_t = static_cast<float>(point.t);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(150.0f);
    const bool endpoint =
        index == 0 ||
        index + 1 == state->curve.points.size();
    if (endpoint) ImGui::BeginDisabled();
    if (ImGui::SliderFloat("Point t", &point_t, 0.0f, 1.0f,
                           "%.3f")) {
      const std::string error = move_curve_point139(
          &state->curve, index, point_t, point.value);
      state->last_error = error;
    }
    if (endpoint) ImGui::EndDisabled();
    float point_value = static_cast<float>(point.value);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(150.0f);
    if (ImGui::SliderFloat("Point value", &point_value,
                           0.0f, 1.0f, "%.3f")) {
      const std::string error = move_curve_point139(
          &state->curve, index, point.t, point_value);
      state->last_error = error;
    }
    if (ImGui::SmallButton("Add point")) {
      // Midpoint of the widest t gap.
      double best_gap = 0.0;
      double add_t = 0.5;
      double add_value = 0.5;
      const std::vector<CurvePoint139>& points =
          state->curve.points;
      for (std::size_t i = 1; i < points.size(); ++i) {
        const double gap = points[i].t - points[i - 1].t;
        if (gap > best_gap) {
          best_gap = gap;
          add_t = 0.5 * (points[i].t + points[i - 1].t);
          add_value = 0.5 * (points[i].value +
                             points[i - 1].value);
        }
      }
      std::size_t added = 0;
      const std::string error = add_curve_point139(
          &state->curve, add_t, add_value, &added);
      state->last_error = error;
      if (error.empty()) state->selected_point = added;
    }
    ImGui::SameLine();
    if (endpoint) ImGui::BeginDisabled();
    if (ImGui::SmallButton("Remove point")) {
      const std::string error =
          remove_curve_point139(&state->curve, index);
      state->last_error = error;
      if (error.empty() &&
          state->selected_point >=
              state->curve.points.size())
        state->selected_point =
            state->curve.points.size() - 1;
    }
    if (endpoint) ImGui::EndDisabled();
  }

  // Top-down disc preview + numeric readouts.
  if (ImGui::BeginChild("##brush139_disc",
                        ImVec2(0.0f, 210.0f), true,
                        ImGuiWindowFlags_NoScrollbar)) {
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 size = ImGui::GetContentRegionAvail();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    if (size.x > 8.0f && size.y > 8.0f &&
        result.preview_valid) {
      const float disc_radius =
          std::min(size.x * 0.28f, size.y * 0.5f - 24.0f);
      const ImVec2 disc_centre(origin.x + disc_radius + 16.0f,
                               origin.y + size.y * 0.5f);
      draw->AddRectFilled(
          ImVec2(disc_centre.x - disc_radius - 8.0f,
                 disc_centre.y - disc_radius - 8.0f),
          ImVec2(disc_centre.x + disc_radius + 8.0f,
                 disc_centre.y + disc_radius + 8.0f),
          IM_COL32(24, 27, 34, 255));
      probe->rings_drawn = draw_overlay139(
          draw, disc_centre, disc_radius, preview,
          state->show_gradient, state->ring_count);
      char radius_label[96];
      std::snprintf(radius_label, sizeof(radius_label),
                    "radius %.2f cells",
                    preview.radius_cells);
      draw->AddText(
          ImVec2(disc_centre.x - disc_radius,
                 disc_centre.y + disc_radius + 12.0f),
          IM_COL32(240, 242, 248, 255), radius_label);
      const float text_x =
          disc_centre.x + disc_radius + 28.0f;
      float text_y = origin.y + 8.0f;
      const auto line = [&](const std::string& text,
                            ImU32 color) {
        draw->AddText(ImVec2(text_x, text_y), color,
                      text.c_str());
        text_y += 18.0f;
      };
      char buffer[192];
      std::snprintf(
          buffer, sizeof(buffer),
          "mode %s, falloff %s, strength %.3g",
          ter::brush_mode_name(settings.mode),
          ter::falloff_name(settings.falloff),
          settings.strength);
      line(buffer, IM_COL32(240, 242, 248, 255));
      std::snprintf(
          buffer, sizeof(buffer),
          "centre w %.3f, peak %.3f at t %.3f",
          preview.centre_value, preview.peak_value,
          preview.peak_t);
      line(buffer, IM_COL32(240, 242, 248, 255));
      if (preview.inner_t >= 0.0)
        std::snprintf(
            buffer, sizeof(buffer),
            "inner ring (w>=0.5) %.2f cells (t %.3f)",
            preview.inner_radius_cells, preview.inner_t);
      else
        std::snprintf(buffer, sizeof(buffer),
                      "inner ring (w>=0.5) none: peak "
                      "below 0.5");
      line(buffer, IM_COL32(120, 220, 255, 255));
      if (preview.outer_t >= 0.0)
        std::snprintf(
            buffer, sizeof(buffer),
            "outer reach (w>=0.05) %.2f cells (t %.3f)",
            preview.outer_radius_cells, preview.outer_t);
      else
        std::snprintf(buffer, sizeof(buffer),
                      "outer reach (w>=0.05) none");
      line(buffer, IM_COL32(240, 242, 248, 255));
      std::snprintf(
          buffer, sizeof(buffer),
          "weighted area %.3f, footprint ~%.1f cells",
          preview.area_integral,
          preview.footprint_cells_estimate);
      line(buffer, IM_COL32(240, 242, 248, 255));
      if (probe->has_prediction) {
        std::snprintf(
            buffer, sizeof(buffer),
            "next stroke at (%.1f, %.1f): %zu cells, "
            "%zu out of bounds",
            centre_x, centre_y, footprint.affected_cells,
            footprint.out_of_bounds_cells);
        line(buffer, IM_COL32(255, 210, 90, 255));
      } else if (grid_width == 0) {
        line("no terrain grid: stroke prediction "
             "unavailable",
             IM_COL32(180, 188, 200, 255));
      }
      std::snprintf(
          buffer, sizeof(buffer),
          "curve %s, %zu points, monotonic %s",
          state->curve_enabled ? "enabled" : "disabled",
          state->curve.points.size(),
          is_monotonic139(state->curve) ? "yes" : "no");
      line(buffer, IM_COL32(180, 188, 200, 255));
    }
  }
  ImGui::EndChild();
  if (!footprint_error.empty() && grid_width > 0)
    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                       "%s", footprint_error.c_str());
  ImGui::PushTextWrapPos(0.0f);
  if (!state->last_status.empty())
    ImGui::TextDisabled("%s", state->last_status.c_str());
  if (!state->last_error.empty())
    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                       "%s", state->last_error.c_str());
  probe->footer = describe139(
      *state, result.preview_valid ? &preview : nullptr);
  ImGui::TextDisabled("%s", probe->footer.c_str());
  ImGui::PopTextWrapPos();
  return result;
}

}  // namespace wf::editor::terrainbrush139
