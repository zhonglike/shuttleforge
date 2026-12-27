#pragma once

// Shuttleforge editor step: animation curve editor
// upgrade (one-hundred-forty-first cut B group,
// 2026-12-27). A scalar keyframe curve data layer
// plus its editor section, mounted inside the
// existing Sequencer panel (panels76
// draw_sequencer, over sequencer56). It is a
// section of that panel, not a new panel: it is
// not registered, the panel registry stays 68 and
// the i18n table stays 114; the section copy is
// English matching the Sequencer panel, so the
// CJK atlas merge (359) ripple is zero.
// editor_app.cpp is unchanged (reached through
// the existing sequencer dispatch).
//
// Data layer: a named curve of keyframes, each
// with time/value and independent in/out tangent
// modes (linear / stepped / auto / weighted
// bezier) plus weighted-bezier handles (time and
// value offsets from the key). Evaluation is
// piecewise: stepped holds the left key, linear
// lerps, auto is Catmull-Rom finite-difference
// Hermite, and any weighted-bezier side makes the
// segment a cubic bezier solved for x by Newton
// iteration with a bisection fallback (the other
// side's control point is synthesized from its
// tangent when it is not itself weighted).
// Named easing presets (ease-in/out/in-out over
// quad/cubic/sine/back, plus linear) apply to a
// segment by converting it to weighted bezier
// handles fitted from the preset endpoint
// derivatives, exact for the single-polynomial
// presets (linear/quad/cubic/back in and out)
// and a close fit for the piecewise in-out and
// sine presets.
// Every edit (add/remove/move key, set value,
// tangent mode, handle, preset, rename, default
// value, clear) is transactional: a candidate
// curve is validated whole and committed only on
// success; a named refusal leaves the state
// byte-identical. Strict text serialization
// round-trips bit-exactly (%.17g) and malformed
// input is refused by name with the output
// untouched. Serialization is data-layer only:
// curve persistence to disk / project files is
// NOT_DONE, and the curve is not yet bound to a
// sequencer clip channel.
//
// Honest gaps: real window, real click/drag and
// GPU rendering NOT_VERIFIED (headless injected
// ImGui IO + CPU rasterisation only). A3 is not
// authorized and no AiPolicy is widened here.
// Header-only; needs the vendored ImGui include
// path for the section render.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

namespace wf::editor::curve141 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInSequencer = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kBoundToClipChannel = false;
inline constexpr std::size_t kAppPanelCount141 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr double kMaxKeyTimeS141 = 3600.0;
inline constexpr double kMaxAbsValue141 = 1.0e6;
inline constexpr double kMaxHandleDtS141 = 60.0;
inline constexpr std::size_t kMaxKeys141 = 512;
inline constexpr std::size_t kMaxNameLen141 = 48;
inline constexpr double kMinKeyGapS141 = 1.0e-9;

enum class TangentMode141 {
  Linear,
  Stepped,
  Auto,
  WeightedBezier
};

inline const char* tangent_mode_name141(
    TangentMode141 mode) {
  switch (mode) {
    case TangentMode141::Linear: return "linear";
    case TangentMode141::Stepped: return "stepped";
    case TangentMode141::Auto: return "auto";
    case TangentMode141::WeightedBezier:
      return "weighted_bezier";
  }
  return "?";
}

inline bool tangent_mode_valid141(TangentMode141 mode) {
  return mode == TangentMode141::Linear ||
         mode == TangentMode141::Stepped ||
         mode == TangentMode141::Auto ||
         mode == TangentMode141::WeightedBezier;
}

inline bool parse_tangent_mode141(
    const std::string& text, TangentMode141* out) {
  if (out == nullptr) return false;
  constexpr TangentMode141 kModes[] = {
      TangentMode141::Linear, TangentMode141::Stepped,
      TangentMode141::Auto,
      TangentMode141::WeightedBezier};
  for (TangentMode141 mode : kModes) {
    if (text == tangent_mode_name141(mode)) {
      *out = mode;
      return true;
    }
  }
  return false;
}

enum class EasePreset141 {
  Linear,
  EaseInQuad,
  EaseOutQuad,
  EaseInOutQuad,
  EaseInCubic,
  EaseOutCubic,
  EaseInOutCubic,
  EaseInSine,
  EaseOutSine,
  EaseInOutSine,
  EaseInBack,
  EaseOutBack,
  EaseInOutBack
};

inline const char* ease_preset_name141(
    EasePreset141 preset) {
  switch (preset) {
    case EasePreset141::Linear: return "linear";
    case EasePreset141::EaseInQuad: return "ease_in_quad";
    case EasePreset141::EaseOutQuad:
      return "ease_out_quad";
    case EasePreset141::EaseInOutQuad:
      return "ease_in_out_quad";
    case EasePreset141::EaseInCubic:
      return "ease_in_cubic";
    case EasePreset141::EaseOutCubic:
      return "ease_out_cubic";
    case EasePreset141::EaseInOutCubic:
      return "ease_in_out_cubic";
    case EasePreset141::EaseInSine: return "ease_in_sine";
    case EasePreset141::EaseOutSine:
      return "ease_out_sine";
    case EasePreset141::EaseInOutSine:
      return "ease_in_out_sine";
    case EasePreset141::EaseInBack: return "ease_in_back";
    case EasePreset141::EaseOutBack:
      return "ease_out_back";
    case EasePreset141::EaseInOutBack:
      return "ease_in_out_back";
  }
  return "?";
}

inline bool ease_preset_valid141(EasePreset141 preset) {
  EasePreset141 parsed = EasePreset141::Linear;
  // Round-trip through the name table: an
  // out-of-range enum value names "?" and fails.
  const char* name = ease_preset_name141(preset);
  constexpr EasePreset141 kPresets[] = {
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
  for (EasePreset141 candidate : kPresets) {
    if (std::string(name) ==
        ease_preset_name141(candidate)) {
      parsed = candidate;
      return parsed == preset;
    }
  }
  return false;
}

inline bool parse_ease_preset141(
    const std::string& text, EasePreset141* out) {
  if (out == nullptr) return false;
  constexpr EasePreset141 kPresets[] = {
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
  for (EasePreset141 preset : kPresets) {
    if (text == ease_preset_name141(preset)) {
      *out = preset;
      return true;
    }
  }
  return false;
}

namespace detail {
inline std::string err141(const char* name,
                          const std::string& detail) {
  std::string out = "Curve141";
  out += name;
  if (!detail.empty()) {
    out += ":";
    out += detail;
  }
  return out;
}
inline std::string num141(double value) {
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%.17g", value);
  return buffer;
}
inline bool name_char_ok141(char c) {
  return (c >= 'A' && c <= 'Z') ||
         (c >= 'a' && c <= 'z') ||
         (c >= '0' && c <= '9') || c == ' ' || c == '_' ||
         c == '-';
}
}  // namespace detail

// Pure easing value f(u); u is clamped to [0,1]
// here, the validated wrapper below refuses
// out-of-range input by name instead. Back
// presets overshoot outside [0,1] by design.
inline double ease_value_unchecked141(
    EasePreset141 preset, double u) {
  const double t = std::clamp(u, 0.0, 1.0);
  constexpr double kPi = 3.14159265358979323846;
  constexpr double kBack = 1.70158;
  constexpr double kBackInOut = kBack * 1.525;
  switch (preset) {
    case EasePreset141::Linear:
      return t;
    case EasePreset141::EaseInQuad:
      return t * t;
    case EasePreset141::EaseOutQuad:
      return 1.0 - (1.0 - t) * (1.0 - t);
    case EasePreset141::EaseInOutQuad:
      return t < 0.5 ? 2.0 * t * t
                     : 1.0 - std::pow(-2.0 * t + 2.0, 2.0) /
                                 2.0;
    case EasePreset141::EaseInCubic:
      return t * t * t;
    case EasePreset141::EaseOutCubic:
      return 1.0 - std::pow(1.0 - t, 3.0);
    case EasePreset141::EaseInOutCubic:
      return t < 0.5 ? 4.0 * t * t * t
                     : 1.0 - std::pow(-2.0 * t + 2.0, 3.0) /
                                 2.0;
    case EasePreset141::EaseInSine:
      return 1.0 - std::cos(t * kPi / 2.0);
    case EasePreset141::EaseOutSine:
      return std::sin(t * kPi / 2.0);
    case EasePreset141::EaseInOutSine:
      return -(std::cos(kPi * t) - 1.0) / 2.0;
    case EasePreset141::EaseInBack:
      return (kBack + 1.0) * t * t * t - kBack * t * t;
    case EasePreset141::EaseOutBack: {
      const double s = t - 1.0;
      return 1.0 + (kBack + 1.0) * s * s * s +
             kBack * s * s;
    }
    case EasePreset141::EaseInOutBack:
      if (t < 0.5) {
        const double s = 2.0 * t;
        return (s * s *
                ((kBackInOut + 1.0) * s - kBackInOut)) /
               2.0;
      }
      {
        const double s = 2.0 * t - 2.0;
        return (s * s *
                    ((kBackInOut + 1.0) * s + kBackInOut) +
                2.0) /
               2.0;
      }
  }
  return t;
}

// Analytic derivative df/du, used to fit bezier
// handles when a preset is applied to a segment.
inline double ease_derivative141(EasePreset141 preset,
                                 double u) {
  const double t = std::clamp(u, 0.0, 1.0);
  constexpr double kPi = 3.14159265358979323846;
  constexpr double kBack = 1.70158;
  constexpr double kBackInOut = kBack * 1.525;
  switch (preset) {
    case EasePreset141::Linear:
      return 1.0;
    case EasePreset141::EaseInQuad:
      return 2.0 * t;
    case EasePreset141::EaseOutQuad:
      return 2.0 * (1.0 - t);
    case EasePreset141::EaseInOutQuad:
      return t < 0.5 ? 4.0 * t : 4.0 * (1.0 - t);
    case EasePreset141::EaseInCubic:
      return 3.0 * t * t;
    case EasePreset141::EaseOutCubic:
      return 3.0 * (1.0 - t) * (1.0 - t);
    case EasePreset141::EaseInOutCubic:
      return t < 0.5 ? 12.0 * t * t
                     : 12.0 * (1.0 - t) * (1.0 - t);
    case EasePreset141::EaseInSine:
      return std::sin(t * kPi / 2.0) * kPi / 2.0;
    case EasePreset141::EaseOutSine:
      return std::cos(t * kPi / 2.0) * kPi / 2.0;
    case EasePreset141::EaseInOutSine:
      return std::sin(kPi * t) * kPi / 2.0;
    case EasePreset141::EaseInBack:
      return 3.0 * (kBack + 1.0) * t * t -
             2.0 * kBack * t;
    case EasePreset141::EaseOutBack: {
      const double s = t - 1.0;
      return 3.0 * (kBack + 1.0) * s * s +
             2.0 * kBack * s;
    }
    case EasePreset141::EaseInOutBack:
      if (t < 0.5) {
        const double s = 2.0 * t;
        return s * (3.0 * (kBackInOut + 1.0) * s -
                    2.0 * kBackInOut);
      }
      {
        const double s = 2.0 * t - 2.0;
        return s * (3.0 * (kBackInOut + 1.0) * s +
                    2.0 * kBackInOut);
      }
  }
  return 1.0;
}

inline std::string ease_value141(EasePreset141 preset,
                                 double u, double* out) {
  if (out == nullptr)
    return detail::err141("NullTarget", "ease_value");
  if (!ease_preset_valid141(preset))
    return detail::err141("EasePresetInvalid",
                          std::to_string(
                              static_cast<int>(preset)));
  if (!std::isfinite(u) || u < 0.0 || u > 1.0)
    return detail::err141("EaseInputOutOfRange",
                          "u=" + detail::num141(u));
  *out = ease_value_unchecked141(preset, u);
  return "";
}

struct BezierHandle141 {
  // Offsets from the owning key toward the
  // neighbouring key: dt >= 0 seconds along time,
  // dv along value (sign follows the slope).
  double dt = 0.0;
  double dv = 0.0;
};

struct Key141 {
  double time_s = 0.0;
  double value = 0.0;
  TangentMode141 in_mode = TangentMode141::Auto;
  TangentMode141 out_mode = TangentMode141::Auto;
  BezierHandle141 in_handle;
  BezierHandle141 out_handle;
};

struct Curve141 {
  std::string name = "Curve";
  // Value reported by an empty curve.
  double default_value = 0.0;
  // Strictly increasing time_s.
  std::vector<Key141> keys;
};

// "" when the curve is usable. Every edit and
// every parse funnels through this whole-curve
// validation, so a committed curve is always
// evaluable.
inline std::string validate_curve141(
    const Curve141& curve) {
  if (curve.name.empty())
    return detail::err141("NameEmpty", "");
  if (curve.name.size() > kMaxNameLen141)
    return detail::err141(
        "NameTooLong",
        "len=" + std::to_string(curve.name.size()));
  for (char c : curve.name) {
    if (!detail::name_char_ok141(c))
      return detail::err141("NameInvalidChar",
                            curve.name);
  }
  if (!std::isfinite(curve.default_value) ||
      std::fabs(curve.default_value) > kMaxAbsValue141)
    return detail::err141(
        "DefaultValueInvalid",
        "value=" + detail::num141(curve.default_value));
  if (curve.keys.size() > kMaxKeys141)
    return detail::err141(
        "TooManyKeys",
        "keys=" + std::to_string(curve.keys.size()));
  for (std::size_t i = 0; i < curve.keys.size(); ++i) {
    const Key141& key = curve.keys[i];
    const std::string at =
        "key=" + std::to_string(i) + " ";
    if (!std::isfinite(key.time_s) || key.time_s < 0.0 ||
        key.time_s > kMaxKeyTimeS141)
      return detail::err141(
          "KeyTimeOutOfRange",
          at + "time=" + detail::num141(key.time_s));
    if (!std::isfinite(key.value) ||
        std::fabs(key.value) > kMaxAbsValue141)
      return detail::err141(
          "KeyValueOutOfRange",
          at + "value=" + detail::num141(key.value));
    if (!tangent_mode_valid141(key.in_mode) ||
        !tangent_mode_valid141(key.out_mode))
      return detail::err141("TangentModeInvalid", at);
    if (i > 0) {
      const double prev = curve.keys[i - 1].time_s;
      if (!(key.time_s > prev + kMinKeyGapS141))
        return detail::err141(
            "KeyTimesNotIncreasing",
            at + "time=" + detail::num141(key.time_s) +
                " prev=" + detail::num141(prev));
    }
    const BezierHandle141* handles[2] = {&key.in_handle,
                                         &key.out_handle};
    const char* sides[2] = {"in", "out"};
    for (int side = 0; side < 2; ++side) {
      const BezierHandle141& handle = *handles[side];
      if (!std::isfinite(handle.dt) ||
          !std::isfinite(handle.dv))
        return detail::err141(
            "HandleNotFinite",
            at + "side=" + sides[side]);
      if (handle.dt < 0.0)
        return detail::err141(
            "HandleTimeNegative",
            at + "side=" + sides[side] +
                " dt=" + detail::num141(handle.dt));
      if (handle.dt > kMaxHandleDtS141)
        return detail::err141(
            "HandleTimeTooLong",
            at + "side=" + sides[side] +
                " dt=" + detail::num141(handle.dt));
      if (std::fabs(handle.dv) > 2.0 * kMaxAbsValue141)
        return detail::err141(
            "HandleValueOutOfRange",
            at + "side=" + sides[side] +
                " dv=" + detail::num141(handle.dv));
    }
    // A weighted handle may not reach past the
    // neighbouring key, so bezier x stays
    // monotonic inside the segment.
    if (i > 0 &&
        key.time_s > curve.keys[i - 1].time_s &&
        key.in_handle.dt >
            key.time_s - curve.keys[i - 1].time_s)
      return detail::err141(
          "HandleCrossesNeighbor",
          at + "side=in dt=" +
              detail::num141(key.in_handle.dt));
    if (i + 1 < curve.keys.size() &&
        curve.keys[i + 1].time_s > key.time_s &&
        key.out_handle.dt >
            curve.keys[i + 1].time_s - key.time_s)
      return detail::err141(
          "HandleCrossesNeighbor",
          at + "side=out dt=" +
              detail::num141(key.out_handle.dt));
  }
  return "";
}

namespace detail {
// Catmull-Rom finite-difference tangent at key i
// (one-sided segment slope at the ends).
inline double auto_tangent141(const Curve141& curve,
                              std::size_t i) {
  const std::size_t n = curve.keys.size();
  if (n < 2) return 0.0;
  if (i == 0) {
    const Key141& a = curve.keys[0];
    const Key141& b = curve.keys[1];
    return (b.value - a.value) / (b.time_s - a.time_s);
  }
  if (i + 1 >= n) {
    const Key141& a = curve.keys[n - 2];
    const Key141& b = curve.keys[n - 1];
    return (b.value - a.value) / (b.time_s - a.time_s);
  }
  const Key141& prev = curve.keys[i - 1];
  const Key141& next = curve.keys[i + 1];
  return (next.value - prev.value) /
         (next.time_s - prev.time_s);
}

inline double segment_slope141(const Key141& a,
                               const Key141& b) {
  return (b.value - a.value) / (b.time_s - a.time_s);
}

// Cubic bezier component at parameter s.
inline double bezier141(double p0, double p1, double p2,
                        double p3, double s) {
  const double r = 1.0 - s;
  return r * r * r * p0 + 3.0 * r * r * s * p1 +
         3.0 * r * s * s * p2 + s * s * s * p3;
}
inline double bezier_deriv141(double p0, double p1,
                              double p2, double p3,
                              double s) {
  const double r = 1.0 - s;
  return 3.0 * r * r * (p1 - p0) +
         6.0 * r * s * (p2 - p1) +
         3.0 * s * s * (p3 - p2);
}

// Solve bezier x(s) = t for s in [0,1]: Newton
// from s = u, bisection fallback keeps the root
// bracketed (x is monotonic by validation).
inline double solve_bezier_s141(double x0, double x1,
                                double x2, double x3,
                                double t, double u) {
  double lo = 0.0;
  double hi = 1.0;
  double s = std::clamp(u, 0.0, 1.0);
  for (int iter = 0; iter < 64; ++iter) {
    const double x = bezier141(x0, x1, x2, x3, s);
    const double err = x - t;
    if (std::fabs(err) < 1.0e-12) break;
    if (err > 0.0)
      hi = s;
    else
      lo = s;
    const double deriv =
        bezier_deriv141(x0, x1, x2, x3, s);
    double next = 0.5 * (lo + hi);
    if (deriv > 1.0e-12) {
      const double newton = s - err / deriv;
      if (newton > lo && newton < hi) next = newton;
    }
    s = next;
  }
  return s;
}
}  // namespace detail

// Evaluate the curve at time t. Outside the key
// range the end values hold; an empty curve
// reports its default value. Refusals by name
// leave *out untouched.
inline std::string evaluate141(const Curve141& curve,
                               double t, double* out) {
  if (out == nullptr)
    return detail::err141("NullTarget", "evaluate");
  const std::string valid = validate_curve141(curve);
  if (!valid.empty()) return valid;
  if (!std::isfinite(t))
    return detail::err141("EvalTimeNotFinite",
                          "time=" + detail::num141(t));
  if (curve.keys.empty()) {
    *out = curve.default_value;
    return "";
  }
  if (t <= curve.keys.front().time_s) {
    *out = curve.keys.front().value;
    return "";
  }
  if (t >= curve.keys.back().time_s) {
    *out = curve.keys.back().value;
    return "";
  }
  std::size_t i = 0;
  while (i + 1 < curve.keys.size() &&
         curve.keys[i + 1].time_s <= t)
    ++i;
  const Key141& a = curve.keys[i];
  const Key141& b = curve.keys[i + 1];
  const double gap = b.time_s - a.time_s;
  const double u = (t - a.time_s) / gap;
  if (a.out_mode == TangentMode141::Stepped ||
      b.in_mode == TangentMode141::Stepped) {
    *out = a.value;
    return "";
  }
  const bool a_weighted =
      a.out_mode == TangentMode141::WeightedBezier;
  const bool b_weighted =
      b.in_mode == TangentMode141::WeightedBezier;
  if (a_weighted || b_weighted) {
    // Control points; a non-weighted side gets a
    // synthesized handle from its tangent slope.
    double x1 = 0.0;
    double y1 = 0.0;
    double x2 = 0.0;
    double y2 = 0.0;
    if (a_weighted) {
      x1 = a.time_s + a.out_handle.dt;
      y1 = a.value + a.out_handle.dv;
    } else {
      const double slope =
          a.out_mode == TangentMode141::Auto
              ? detail::auto_tangent141(curve, i)
              : detail::segment_slope141(a, b);
      x1 = a.time_s + gap / 3.0;
      y1 = a.value + slope * gap / 3.0;
    }
    if (b_weighted) {
      x2 = b.time_s - b.in_handle.dt;
      y2 = b.value - b.in_handle.dv;
    } else {
      const double slope =
          b.in_mode == TangentMode141::Auto
              ? detail::auto_tangent141(curve, i + 1)
              : detail::segment_slope141(a, b);
      x2 = b.time_s - gap / 3.0;
      y2 = b.value - slope * gap / 3.0;
    }
    const double s = detail::solve_bezier_s141(
        a.time_s, x1, x2, b.time_s, t, u);
    *out = detail::bezier141(a.value, y1, y2, b.value, s);
    return "";
  }
  if (a.out_mode == TangentMode141::Linear &&
      b.in_mode == TangentMode141::Linear) {
    *out = a.value + (b.value - a.value) * u;
    return "";
  }
  // Hermite with per-side tangents (linear side
  // uses the segment slope, auto side the
  // Catmull-Rom finite difference).
  const double slope = detail::segment_slope141(a, b);
  const double ma =
      a.out_mode == TangentMode141::Auto
          ? detail::auto_tangent141(curve, i)
          : slope;
  const double mb =
      b.in_mode == TangentMode141::Auto
          ? detail::auto_tangent141(curve, i + 1)
          : slope;
  const double u2 = u * u;
  const double u3 = u2 * u;
  const double h00 = 2.0 * u3 - 3.0 * u2 + 1.0;
  const double h10 = u3 - 2.0 * u2 + u;
  const double h01 = -2.0 * u3 + 3.0 * u2;
  const double h11 = u3 - u2;
  *out = h00 * a.value + h10 * gap * ma + h01 * b.value +
         h11 * gap * mb;
  return "";
}

// Evenly spaced samples over [t0, t1] inclusive,
// for drawing and inspection. Refusals by name
// leave *out untouched.
inline std::string sample141(const Curve141& curve,
                             double t0, double t1,
                             std::size_t count,
                             std::vector<double>* out) {
  if (out == nullptr)
    return detail::err141("NullTarget", "sample");
  if (!std::isfinite(t0) || !std::isfinite(t1) ||
      !(t1 > t0))
    return detail::err141(
        "SampleRangeInvalid",
        "t0=" + detail::num141(t0) +
            " t1=" + detail::num141(t1));
  if (count < 2 || count > 4096)
    return detail::err141(
        "SampleCountInvalid",
        "count=" + std::to_string(count));
  std::vector<double> values;
  values.reserve(count);
  for (std::size_t i = 0; i < count; ++i) {
    const double t =
        t0 + (t1 - t0) * static_cast<double>(i) /
                 static_cast<double>(count - 1);
    double value = 0.0;
    const std::string error = evaluate141(curve, t, &value);
    if (!error.empty()) return error;
    values.push_back(value);
  }
  *out = std::move(values);
  return "";
}

// ---- Strict serialization ----------------------
// Canonical text form, one record per line:
//   weftforge-curve141 1
//   name <name>
//   default <number>
//   keys <count>
//   key <time> <value> <in> <out> <in_dt> <in_dv>
//       <out_dt> <out_dv>
//   end
// Numbers are %.17g so a round trip is
// bit-exact. The parser is strict: exact header,
// exact field counts, decimal numbers only (no
// hex / nan / inf spellings), named modes, key
// count matching the records, nothing after end.
inline std::string serialize141(const Curve141& curve) {
  std::string out = "weftforge-curve141 1\n";
  out += "name " + curve.name + "\n";
  out += "default " + detail::num141(curve.default_value) +
         "\n";
  out += "keys " + std::to_string(curve.keys.size()) + "\n";
  for (const Key141& key : curve.keys) {
    out += "key " + detail::num141(key.time_s) + " " +
           detail::num141(key.value) + " " +
           tangent_mode_name141(key.in_mode) + " " +
           tangent_mode_name141(key.out_mode) + " " +
           detail::num141(key.in_handle.dt) + " " +
           detail::num141(key.in_handle.dv) + " " +
           detail::num141(key.out_handle.dt) + " " +
           detail::num141(key.out_handle.dv) + "\n";
  }
  out += "end\n";
  return out;
}

namespace detail {
inline std::vector<std::string> split_lines141(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t nl = text.find('\n', start);
    if (nl == std::string::npos) {
      lines.push_back(text.substr(start));
      break;
    }
    lines.push_back(text.substr(start, nl - start));
    start = nl + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields141(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  while (start < line.size()) {
    const std::size_t sp = line.find(' ', start);
    if (sp == std::string::npos) {
      fields.push_back(line.substr(start));
      break;
    }
    fields.push_back(line.substr(start, sp - start));
    start = sp + 1;
  }
  return fields;
}
// Strict decimal number: optional sign, digits
// with optional fraction and exponent, whole
// field consumed, finite result.
inline bool parse_number141(const std::string& field,
                            double* out) {
  if (field.empty() || out == nullptr) return false;
  bool digit = false;
  for (char c : field) {
    if (c >= '0' && c <= '9') {
      digit = true;
    } else if (c != '+' && c != '-' && c != '.' &&
               c != 'e' && c != 'E') {
      return false;
    }
  }
  if (!digit) return false;
  char* end = nullptr;
  const double value = std::strtod(field.c_str(), &end);
  if (end == field.c_str() || *end != '\0') return false;
  if (!std::isfinite(value)) return false;
  *out = value;
  return true;
}
}  // namespace detail

inline std::string parse141(const std::string& text,
                            Curve141* out) {
  if (out == nullptr)
    return detail::err141("NullTarget", "parse");
  const std::vector<std::string> lines =
      detail::split_lines141(text);
  if (lines.size() < 5)
    return detail::err141(
        "ParseTruncated",
        "lines=" + std::to_string(lines.size()));
  if (lines[0] != "weftforge-curve141 1")
    return detail::err141("ParseHeader", lines[0]);
  Curve141 curve;
  if (lines[1].rfind("name ", 0) != 0 ||
      lines[1].size() <= 5)
    return detail::err141("ParseName", lines[1]);
  curve.name = lines[1].substr(5);
  {
    const std::vector<std::string> fields =
        detail::split_fields141(lines[2]);
    if (fields.size() != 2 || fields[0] != "default" ||
        !detail::parse_number141(fields[1],
                                 &curve.default_value))
      return detail::err141("ParseDefault", lines[2]);
  }
  std::size_t declared = 0;
  {
    const std::vector<std::string> fields =
        detail::split_fields141(lines[3]);
    double count_value = 0.0;
    if (fields.size() != 2 || fields[0] != "keys" ||
        !detail::parse_number141(fields[1], &count_value) ||
        count_value < 0.0 ||
        count_value != std::floor(count_value) ||
        count_value >
            static_cast<double>(kMaxKeys141))
      return detail::err141("ParseKeyCount", lines[3]);
    declared = static_cast<std::size_t>(count_value);
  }
  if (lines.size() != 5 + declared)
    return detail::err141(
        "ParseKeyCountMismatch",
        "declared=" + std::to_string(declared) +
            " lines=" + std::to_string(lines.size()));
  for (std::size_t i = 0; i < declared; ++i) {
    const std::string& line = lines[4 + i];
    const std::vector<std::string> fields =
        detail::split_fields141(line);
    if (fields.size() != 9 || fields[0] != "key")
      return detail::err141("ParseKeyLine", line);
    Key141 key;
    double numbers[6];
    const int number_fields[6] = {1, 2, 5, 6, 7, 8};
    for (int n = 0; n < 6; ++n) {
      if (!detail::parse_number141(
              fields[static_cast<std::size_t>(
                  number_fields[n])],
              &numbers[n]))
        return detail::err141("ParseNumber", line);
    }
    key.time_s = numbers[0];
    key.value = numbers[1];
    key.in_handle.dt = numbers[2];
    key.in_handle.dv = numbers[3];
    key.out_handle.dt = numbers[4];
    key.out_handle.dv = numbers[5];
    if (!parse_tangent_mode141(fields[3], &key.in_mode) ||
        !parse_tangent_mode141(fields[4], &key.out_mode))
      return detail::err141("ParseTangentMode", line);
    curve.keys.push_back(key);
  }
  if (lines[4 + declared] != "end")
    return detail::err141("ParseEnd",
                          lines[4 + declared]);
  const std::string valid = validate_curve141(curve);
  if (!valid.empty()) return valid;
  *out = std::move(curve);
  return "";
}

// ---- Editor state + transactional edits --------

struct CurveState141 {
  Curve141 curve;
  // Selected key index; -1 when nothing selected
  // (empty curve).
  std::int64_t selected = -1;
  double probe_time_s = 0.0;
  std::string last_error;
  std::string last_status;
};

inline Curve141 make_default_curve141() {
  Curve141 curve;
  curve.name = "Curve";
  curve.default_value = 0.0;
  const double times[4] = {0.0, 1.0, 2.0, 3.0};
  const double values[4] = {0.0, 1.0, 0.25, 1.0};
  for (int i = 0; i < 4; ++i) {
    Key141 key;
    key.time_s = times[i];
    key.value = values[i];
    key.in_mode = TangentMode141::Auto;
    key.out_mode = TangentMode141::Auto;
    curve.keys.push_back(key);
  }
  return curve;
}

inline CurveState141 make_default_state141() {
  CurveState141 state;
  state.curve = make_default_curve141();
  state.selected = 1;
  state.probe_time_s = 1.5;
  return state;
}

namespace detail {
// Commit a candidate curve only when it
// validates whole; on refusal the state is
// untouched (byte-identical serialization).
inline std::string commit141(CurveState141* state,
                             Curve141 candidate,
                             std::int64_t selected) {
  const std::string valid = validate_curve141(candidate);
  if (!valid.empty()) return valid;
  state->curve = std::move(candidate);
  if (state->curve.keys.empty()) {
    state->selected = -1;
  } else if (selected >= 0 &&
             selected < static_cast<std::int64_t>(
                            state->curve.keys.size())) {
    state->selected = selected;
  } else if (state->selected >=
             static_cast<std::int64_t>(
                 state->curve.keys.size())) {
    state->selected = static_cast<std::int64_t>(
                          state->curve.keys.size()) -
                      1;
  }
  return "";
}
inline std::string check_index141(
    const CurveState141& state, std::size_t index,
    const char* what) {
  if (index >= state.curve.keys.size())
    return err141("KeyIndexOutOfRange",
                  std::string(what) + " index=" +
                      std::to_string(index) + " keys=" +
                      std::to_string(
                          state.curve.keys.size()));
  return "";
}
}  // namespace detail

inline std::string add_key141(CurveState141* state,
                              const Key141& key) {
  if (state == nullptr)
    return detail::err141("NullTarget", "add_key");
  for (const Key141& existing : state->curve.keys) {
    if (std::fabs(existing.time_s - key.time_s) <=
        kMinKeyGapS141)
      return detail::err141(
          "KeyTimeDuplicate",
          "time=" + detail::num141(key.time_s));
  }
  Curve141 candidate = state->curve;
  std::size_t at = 0;
  while (at < candidate.keys.size() &&
         candidate.keys[at].time_s < key.time_s)
    ++at;
  candidate.keys.insert(
      candidate.keys.begin() +
          static_cast<std::ptrdiff_t>(at),
      key);
  return detail::commit141(
      state, std::move(candidate),
      static_cast<std::int64_t>(at));
}

inline std::string remove_key141(CurveState141* state,
                                 std::size_t index) {
  if (state == nullptr)
    return detail::err141("NullTarget", "remove_key");
  const std::string index_error =
      detail::check_index141(*state, index, "remove_key");
  if (!index_error.empty()) return index_error;
  Curve141 candidate = state->curve;
  candidate.keys.erase(
      candidate.keys.begin() +
      static_cast<std::ptrdiff_t>(index));
  std::int64_t selected = state->selected;
  if (selected > static_cast<std::int64_t>(index))
    --selected;
  return detail::commit141(state, std::move(candidate),
                           selected);
}

// Move a key in time and/or value. Crossing a
// neighbour is refused by whole-curve validation
// (KeyTimesNotIncreasing); the key stays put.
inline std::string move_key141(CurveState141* state,
                               std::size_t index,
                               double new_time_s,
                               double new_value) {
  if (state == nullptr)
    return detail::err141("NullTarget", "move_key");
  const std::string index_error =
      detail::check_index141(*state, index, "move_key");
  if (!index_error.empty()) return index_error;
  Curve141 candidate = state->curve;
  candidate.keys[index].time_s = new_time_s;
  candidate.keys[index].value = new_value;
  return detail::commit141(
      state, std::move(candidate),
      static_cast<std::int64_t>(index));
}

inline std::string set_key_value141(CurveState141* state,
                                    std::size_t index,
                                    double value) {
  if (state == nullptr)
    return detail::err141("NullTarget", "set_key_value");
  const std::string index_error = detail::check_index141(
      *state, index, "set_key_value");
  if (!index_error.empty()) return index_error;
  return move_key141(state, index,
                     state->curve.keys[index].time_s,
                     value);
}

enum class TangentSide141 { In, Out };

inline std::string set_tangent_mode141(
    CurveState141* state, std::size_t index,
    TangentSide141 side, TangentMode141 mode) {
  if (state == nullptr)
    return detail::err141("NullTarget",
                          "set_tangent_mode");
  const std::string index_error = detail::check_index141(
      *state, index, "set_tangent_mode");
  if (!index_error.empty()) return index_error;
  if (!tangent_mode_valid141(mode))
    return detail::err141(
        "TangentModeInvalid",
        "mode=" + std::to_string(static_cast<int>(mode)));
  Curve141 candidate = state->curve;
  if (side == TangentSide141::In)
    candidate.keys[index].in_mode = mode;
  else
    candidate.keys[index].out_mode = mode;
  // Switching a side to weighted bezier with a
  // zero handle would pin the control point on
  // the key; seed a third-of-segment handle from
  // the segment slope so the shape starts sane.
  Key141& key = candidate.keys[index];
  BezierHandle141& handle =
      side == TangentSide141::In ? key.in_handle
                                 : key.out_handle;
  if (mode == TangentMode141::WeightedBezier &&
      handle.dt == 0.0 && handle.dv == 0.0) {
    double gap = 1.0;
    double slope = 0.0;
    if (side == TangentSide141::Out &&
        index + 1 < candidate.keys.size()) {
      const Key141& next = candidate.keys[index + 1];
      gap = next.time_s - key.time_s;
      slope = detail::segment_slope141(key, next);
    } else if (side == TangentSide141::In && index > 0) {
      const Key141& prev = candidate.keys[index - 1];
      gap = key.time_s - prev.time_s;
      slope = detail::segment_slope141(prev, key);
    }
    handle.dt = gap / 3.0;
    handle.dv = slope * gap / 3.0;
  }
  return detail::commit141(
      state, std::move(candidate),
      static_cast<std::int64_t>(index));
}

inline std::string set_handle141(CurveState141* state,
                                 std::size_t index,
                                 TangentSide141 side,
                                 double dt, double dv) {
  if (state == nullptr)
    return detail::err141("NullTarget", "set_handle");
  const std::string index_error =
      detail::check_index141(*state, index, "set_handle");
  if (!index_error.empty()) return index_error;
  const Key141& key = state->curve.keys[index];
  const TangentMode141 mode =
      side == TangentSide141::In ? key.in_mode
                                 : key.out_mode;
  if (mode != TangentMode141::WeightedBezier)
    return detail::err141(
        "HandleModeNotWeighted",
        "index=" + std::to_string(index) + " side=" +
            (side == TangentSide141::In ? "in" : "out") +
            " mode=" + tangent_mode_name141(mode));
  Curve141 candidate = state->curve;
  BezierHandle141& handle =
      side == TangentSide141::In
          ? candidate.keys[index].in_handle
          : candidate.keys[index].out_handle;
  handle.dt = dt;
  handle.dv = dv;
  return detail::commit141(
      state, std::move(candidate),
      static_cast<std::int64_t>(index));
}

// Apply a named easing preset to the segment
// starting at key index: both facing sides become
// weighted bezier with handles fitted from the
// preset endpoint derivatives (control x at a
// third / two thirds of the segment, so x(s)=s;
// single-polynomial presets reproduce exactly,
// piecewise in-out and sine presets are fitted
// approximations with exact endpoints).
inline std::string apply_preset141(CurveState141* state,
                                   std::size_t index,
                                   EasePreset141 preset) {
  if (state == nullptr)
    return detail::err141("NullTarget", "apply_preset");
  const std::string index_error = detail::check_index141(
      *state, index, "apply_preset");
  if (!index_error.empty()) return index_error;
  if (!ease_preset_valid141(preset))
    return detail::err141(
        "EasePresetInvalid",
        "preset=" +
            std::to_string(static_cast<int>(preset)));
  if (index + 1 >= state->curve.keys.size())
    return detail::err141(
        "PresetNoSegment",
        "index=" + std::to_string(index));
  const Key141& a = state->curve.keys[index];
  const Key141& b = state->curve.keys[index + 1];
  if (a.value == b.value)
    return detail::err141(
        "PresetFlatSegment",
        "index=" + std::to_string(index) +
            " value=" + detail::num141(a.value));
  Curve141 candidate = state->curve;
  Key141& ca = candidate.keys[index];
  Key141& cb = candidate.keys[index + 1];
  const double gap = b.time_s - a.time_s;
  const double dv_total = b.value - a.value;
  ca.out_mode = TangentMode141::WeightedBezier;
  ca.out_handle.dt = gap / 3.0;
  ca.out_handle.dv =
      ease_derivative141(preset, 0.0) / 3.0 * dv_total;
  cb.in_mode = TangentMode141::WeightedBezier;
  cb.in_handle.dt = gap / 3.0;
  cb.in_handle.dv =
      ease_derivative141(preset, 1.0) / 3.0 * dv_total;
  return detail::commit141(
      state, std::move(candidate),
      static_cast<std::int64_t>(index));
}

inline std::string rename141(CurveState141* state,
                             const std::string& name) {
  if (state == nullptr)
    return detail::err141("NullTarget", "rename");
  Curve141 candidate = state->curve;
  candidate.name = name;
  return detail::commit141(state, std::move(candidate),
                           state->selected);
}

inline std::string set_default_value141(
    CurveState141* state, double value) {
  if (state == nullptr)
    return detail::err141("NullTarget",
                          "set_default_value");
  Curve141 candidate = state->curve;
  candidate.default_value = value;
  return detail::commit141(state, std::move(candidate),
                           state->selected);
}

inline std::string clear_keys141(CurveState141* state) {
  if (state == nullptr)
    return detail::err141("NullTarget", "clear_keys");
  Curve141 candidate = state->curve;
  candidate.keys.clear();
  return detail::commit141(state, std::move(candidate),
                           -1);
}

// Replace the whole curve from strict text
// (parse + validate, then commit; a refusal
// leaves the state byte-identical).
inline std::string load_text141(CurveState141* state,
                                const std::string& text) {
  if (state == nullptr)
    return detail::err141("NullTarget", "load_text");
  Curve141 parsed;
  const std::string error = parse141(text, &parsed);
  if (!error.empty()) return error;
  return detail::commit141(
      state, std::move(parsed),
      state->curve.keys.empty() ? -1 : 0);
}

inline std::string select_key141(CurveState141* state,
                                 std::size_t index) {
  if (state == nullptr)
    return detail::err141("NullTarget", "select_key");
  const std::string index_error =
      detail::check_index141(*state, index, "select_key");
  if (!index_error.empty()) return index_error;
  state->selected = static_cast<std::int64_t>(index);
  return "";
}

inline std::string set_probe_time141(CurveState141* state,
                                     double t) {
  if (state == nullptr)
    return detail::err141("NullTarget", "set_probe_time");
  if (!std::isfinite(t) || t < 0.0 || t > kMaxKeyTimeS141)
    return detail::err141(
        "ProbeTimeOutOfRange",
        "time=" + detail::num141(t));
  state->probe_time_s = t;
  return "";
}

inline std::string claim_real_gpu141() {
  return detail::err141("RealGpuNotVerified",
                        "curve141");
}

inline std::string describe141(
    const CurveState141& state) {
  double probe_value = 0.0;
  const std::string error = evaluate141(
      state.curve, state.probe_time_s, &probe_value);
  std::string out = "curve141 name=" + state.curve.name;
  out += " keys=" +
         std::to_string(state.curve.keys.size());
  out += " selected=" + std::to_string(state.selected);
  out += " probe=" + detail::num141(state.probe_time_s);
  out += " value=" +
         (error.empty() ? detail::num141(probe_value)
                        : error);
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " persistence=NOT_DONE";
  out += " clip_binding=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render ------------------------------
// English copy matching the Sequencer panel;
// drawn inside draw_sequencer below the track
// rows. Controls edit the curve through the
// transactional API; the canvas draws the
// post-edit curve, key points, the selected
// key's handles and the sequencer playhead.

struct Probe141 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t key_count = 0;
  std::int64_t selected = -1;
  double selected_time_s = 0.0;
  double selected_value = 0.0;
  std::string selected_in_mode;
  std::string selected_out_mode;
  double probe_time_s = 0.0;
  double probe_value = 0.0;
  double playhead_s = 0.0;
  double playhead_value = 0.0;
  std::size_t sample_points = 0;
};

struct SectionResult141 {
  std::string error;
  bool value_valid = false;
  double probe_value = 0.0;
  double playhead_value = 0.0;
};

namespace detail {
inline void apply_edit141(CurveState141* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
}  // namespace detail

inline SectionResult141 render_section141(
    CurveState141* state, double playhead_s,
    Probe141* probe = nullptr) {
  SectionResult141 result;
  Probe141 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe141();
  if (state == nullptr) {
    result.error =
        detail::err141("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title =
      "Curve editor (keys / tangents / easing)";
  probe->playhead_s = playhead_s;

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Curve editor (keys / tangents / easing)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Sequencer; persistence NOT_DONE; "
      "real window NOT_VERIFIED)");

  // Plot domain from the keys and the playhead.
  double t_min = 0.0;
  double t_max = 1.0;
  double v_min = -0.25;
  double v_max = 1.25;
  if (!state->curve.keys.empty()) {
    t_min = std::min(0.0, state->curve.keys.front().time_s);
    t_max = state->curve.keys.back().time_s;
    v_min = state->curve.keys.front().value;
    v_max = v_min;
    for (const Key141& key : state->curve.keys) {
      v_min = std::min(v_min, key.value);
      v_max = std::max(v_max, key.value);
    }
  }
  t_max = std::max(t_max, playhead_s);
  t_max = std::max(t_max, state->probe_time_s);
  if (!(t_max > t_min)) t_max = t_min + 1.0;
  if (!(v_max > v_min)) {
    v_min -= 0.5;
    v_max += 0.5;
  }
  const double v_pad = (v_max - v_min) * 0.15;
  v_min -= v_pad;
  v_max += v_pad;

  const float canvas_height = 190.0f;
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float width = ImGui::GetContentRegionAvail().x;
  if (width > 60.0f) {
    ImGui::InvisibleButton("##curve141_canvas",
                           ImVec2(width, canvas_height));
    const auto x_at = [&](double t) {
      return origin.x +
             width * static_cast<float>((t - t_min) /
                                        (t_max - t_min));
    };
    const auto y_at = [&](double v) {
      return origin.y +
             canvas_height *
                 static_cast<float>(1.0 - (v - v_min) /
                                              (v_max -
                                               v_min));
    };
    const auto time_at_x = [&](float x) {
      return t_min +
             (t_max - t_min) *
                 static_cast<double>(x - origin.x) /
                 static_cast<double>(width);
    };
    const auto value_at_y = [&](float y) {
      return v_min +
             (v_max - v_min) *
                 (1.0 - static_cast<double>(y - origin.y) /
                            static_cast<double>(
                                canvas_height));
    };
    // Click selects the nearest key; dragging
    // moves the selected key through the
    // transactional move (crossing a neighbour
    // refuses by name and the key stays).
    if (ImGui::IsItemActive() &&
        !state->curve.keys.empty()) {
      const ImVec2 mouse = ImGui::GetMousePos();
      if (ImGui::IsMouseClicked(0)) {
        std::size_t nearest = 0;
        double best = 1.0e30;
        for (std::size_t i = 0;
             i < state->curve.keys.size(); ++i) {
          const Key141& key = state->curve.keys[i];
          const double dx =
              static_cast<double>(x_at(key.time_s) -
                                  mouse.x);
          const double dy =
              static_cast<double>(y_at(key.value) -
                                  mouse.y);
          const double dist = dx * dx + dy * dy;
          if (dist < best) {
            best = dist;
            nearest = i;
          }
        }
        detail::apply_edit141(
            state, select_key141(state, nearest),
            "key " + std::to_string(nearest) +
                " selected");
      } else if (state->selected >= 0) {
        const std::size_t index =
            static_cast<std::size_t>(state->selected);
        const std::string error = move_key141(
            state, index,
            std::clamp(time_at_x(mouse.x), 0.0,
                       kMaxKeyTimeS141),
            value_at_y(mouse.y));
        if (!error.empty()) state->last_error = error;
      }
    }
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 canvas_end(origin.x + width,
                            origin.y + canvas_height);
    draw->AddRectFilled(origin, canvas_end,
                        IM_COL32(24, 27, 34, 255));
    // Grid: 6 vertical / 4 horizontal lines with
    // time and value labels.
    for (int g = 0; g <= 6; ++g) {
      const double t =
          t_min + (t_max - t_min) * g / 6.0;
      const float x = x_at(t);
      draw->AddLine(ImVec2(x, origin.y),
                    ImVec2(x, canvas_end.y),
                    IM_COL32(44, 48, 58, 255), 1.0f);
      char label[32];
      std::snprintf(label, sizeof(label), "%.3g", t);
      draw->AddText(ImVec2(x + 3.0f, canvas_end.y - 16.0f),
                    IM_COL32(150, 158, 172, 255), label);
    }
    for (int g = 0; g <= 4; ++g) {
      const double v =
          v_min + (v_max - v_min) * g / 4.0;
      const float y = y_at(v);
      draw->AddLine(ImVec2(origin.x, y),
                    ImVec2(canvas_end.x, y),
                    IM_COL32(44, 48, 58, 255), 1.0f);
      char label[32];
      std::snprintf(label, sizeof(label), "%.3g", v);
      draw->AddText(ImVec2(origin.x + 4.0f, y - 14.0f),
                    IM_COL32(150, 158, 172, 255), label);
    }
    if (v_min < 0.0 && v_max > 0.0)
      draw->AddLine(ImVec2(origin.x, y_at(0.0)),
                    ImVec2(canvas_end.x, y_at(0.0)),
                    IM_COL32(70, 76, 90, 255), 1.0f);
    // Curve polyline from the data layer.
    std::vector<double> samples;
    const std::string sample_error =
        sample141(state->curve, t_min, t_max, 160,
                  &samples);
    if (sample_error.empty()) {
      probe->sample_points = samples.size();
      for (std::size_t i = 1; i < samples.size(); ++i) {
        const double ta =
            t_min + (t_max - t_min) *
                        static_cast<double>(i - 1) /
                        static_cast<double>(
                            samples.size() - 1);
        const double tb =
            t_min + (t_max - t_min) *
                        static_cast<double>(i) /
                        static_cast<double>(
                            samples.size() - 1);
        draw->AddLine(
            ImVec2(x_at(ta), y_at(samples[i - 1])),
            ImVec2(x_at(tb), y_at(samples[i])),
            IM_COL32(120, 220, 255, 255), 2.0f);
      }
    }
    // Selected key handles.
    if (state->selected >= 0 &&
        state->selected <
            static_cast<std::int64_t>(
                state->curve.keys.size())) {
      const Key141& key = state->curve.keys[static_cast<
          std::size_t>(state->selected)];
      const ImVec2 center(x_at(key.time_s),
                          y_at(key.value));
      if (key.in_mode == TangentMode141::WeightedBezier) {
        const ImVec2 handle(
            x_at(key.time_s - key.in_handle.dt),
            y_at(key.value - key.in_handle.dv));
        draw->AddLine(center, handle,
                      IM_COL32(255, 190, 70, 255), 1.5f);
        draw->AddCircleFilled(
            handle, 4.0f, IM_COL32(255, 190, 70, 255));
      }
      if (key.out_mode == TangentMode141::WeightedBezier) {
        const ImVec2 handle(
            x_at(key.time_s + key.out_handle.dt),
            y_at(key.value + key.out_handle.dv));
        draw->AddLine(center, handle,
                      IM_COL32(255, 190, 70, 255), 1.5f);
        draw->AddCircleFilled(
            handle, 4.0f, IM_COL32(255, 190, 70, 255));
      }
    }
    // Key points.
    for (std::size_t i = 0; i < state->curve.keys.size();
         ++i) {
      const Key141& key = state->curve.keys[i];
      const ImVec2 center(x_at(key.time_s),
                          y_at(key.value));
      const bool selected =
          state->selected ==
          static_cast<std::int64_t>(i);
      draw->AddCircleFilled(
          center, selected ? 7.0f : 5.0f,
          selected ? IM_COL32(255, 210, 90, 255)
                   : IM_COL32(235, 238, 245, 255));
      draw->AddCircle(center, selected ? 7.0f : 5.0f,
                      IM_COL32(20, 24, 32, 255), 0, 1.5f);
      char label[64];
      std::snprintf(label, sizeof(label), "k%zu %.3g,%.3g",
                    i, key.time_s, key.value);
      draw->AddText(
          ImVec2(std::min(center.x + 9.0f,
                          canvas_end.x - 64.0f),
                 center.y - 7.0f),
                    IM_COL32(220, 226, 236, 255), label);
    }
    // Playhead line and curve value there.
    double playhead_value = 0.0;
    const std::string playhead_error = evaluate141(
        state->curve, playhead_s, &playhead_value);
    if (playhead_error.empty()) {
      result.playhead_value = playhead_value;
      probe->playhead_value = playhead_value;
      const float x = x_at(playhead_s);
      draw->AddLine(ImVec2(x, origin.y),
                    ImVec2(x, canvas_end.y),
                    IM_COL32(255, 90, 90, 255), 2.0f);
      draw->AddCircleFilled(
          ImVec2(x, y_at(playhead_value)), 5.0f,
          IM_COL32(255, 90, 90, 255));
      char label[96];
      std::snprintf(label, sizeof(label),
                    "playhead %.3fs value %.4g",
                    playhead_s, playhead_value);
      draw->AddText(ImVec2(origin.x + 6.0f, origin.y + 4.0f),
                    IM_COL32(240, 242, 248, 255), label);
    }
    if (state->curve.keys.empty())
      draw->AddText(
          ImVec2(origin.x + 6.0f, origin.y + 22.0f),
          IM_COL32(180, 188, 200, 255),
          "no keys; default value holds");
  }

  // Key edit row.
  if (ImGui::SmallButton("Add key at playhead")) {
    double value = 0.0;
    std::string error =
        evaluate141(state->curve, playhead_s, &value);
    if (error.empty()) {
      Key141 key;
      key.time_s = playhead_s;
      key.value = value;
      error = add_key141(state, key);
    }
    detail::apply_edit141(state, error,
                          "key added at playhead");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Delete selected")) {
    std::string error;
    if (state->selected < 0)
      error = detail::err141("NoKeySelected",
                             "delete");
    else
      error = remove_key141(
          state, static_cast<std::size_t>(state->selected));
    detail::apply_edit141(state, error, "key deleted");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear keys")) {
    detail::apply_edit141(state, clear_keys141(state),
                          "keys cleared");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Reset default curve")) {
    CurveState141 fresh = make_default_state141();
    fresh.last_status = "default curve restored";
    *state = std::move(fresh);
  }
  ImGui::SameLine();
  ImGui::TextDisabled("%zu keys, selected %lld",
                      state->curve.keys.size(),
                      static_cast<long long>(
                          state->selected));

  // Selected-key tangent / handle / preset row.
  if (state->selected >= 0 &&
      state->selected <
          static_cast<std::int64_t>(
              state->curve.keys.size())) {
    const std::size_t index =
        static_cast<std::size_t>(state->selected);
    const Key141& key = state->curve.keys[index];
    float key_time = static_cast<float>(key.time_s);
    ImGui::SetNextItemWidth(120.0f);
    if (ImGui::DragFloat("Key time (s)", &key_time,
                         0.01f, 0.0f,
                         static_cast<float>(
                             kMaxKeyTimeS141),
                         "%.3f")) {
      const std::string error = move_key141(
          state, index, static_cast<double>(key_time),
          key.value);
      if (!error.empty()) state->last_error = error;
    }
    ImGui::SameLine();
    float key_value = static_cast<float>(key.value);
    ImGui::SetNextItemWidth(120.0f);
    if (ImGui::DragFloat("Key value", &key_value, 0.01f,
                         -10.0f, 10.0f, "%.4g")) {
      const std::string error = set_key_value141(
          state, index, static_cast<double>(key_value));
      if (!error.empty()) state->last_error = error;
    }
    constexpr TangentMode141 kModes[] = {
        TangentMode141::Linear, TangentMode141::Stepped,
        TangentMode141::Auto,
        TangentMode141::WeightedBezier};
    ImGui::SetNextItemWidth(170.0f);
    if (ImGui::BeginCombo(
            "In tangent",
            tangent_mode_name141(key.in_mode))) {
      for (TangentMode141 mode : kModes) {
        if (ImGui::Selectable(
                tangent_mode_name141(mode),
                key.in_mode == mode)) {
          detail::apply_edit141(
              state,
              set_tangent_mode141(state, index,
                                  TangentSide141::In,
                                  mode),
              std::string("in tangent ") +
                  tangent_mode_name141(mode));
        }
      }
      ImGui::EndCombo();
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(170.0f);
    if (ImGui::BeginCombo(
            "Out tangent",
            tangent_mode_name141(key.out_mode))) {
      for (TangentMode141 mode : kModes) {
        if (ImGui::Selectable(
                tangent_mode_name141(mode),
                key.out_mode == mode)) {
          detail::apply_edit141(
              state,
              set_tangent_mode141(state, index,
                                  TangentSide141::Out,
                                  mode),
              std::string("out tangent ") +
                  tangent_mode_name141(mode));
        }
      }
      ImGui::EndCombo();
    }
    // Handle sliders for weighted sides; a
    // non-weighted side reports the named refusal
    // if edited through the API, so the sliders
    // only show for weighted sides.
    const Key141& current = state->curve.keys[index];
    if (current.out_mode ==
        TangentMode141::WeightedBezier) {
      float dt =
          static_cast<float>(current.out_handle.dt);
      float dv =
          static_cast<float>(current.out_handle.dv);
      ImGui::SetNextItemWidth(150.0f);
      if (ImGui::SliderFloat("Out handle dt", &dt, 0.0f,
                             2.0f, "%.3f")) {
        const std::string error = set_handle141(
            state, index, TangentSide141::Out,
            static_cast<double>(dt),
            current.out_handle.dv);
        if (!error.empty()) state->last_error = error;
      }
      ImGui::SameLine();
      ImGui::SetNextItemWidth(150.0f);
      if (ImGui::SliderFloat("Out handle dv", &dv, -2.0f,
                             2.0f, "%.3f")) {
        const std::string error = set_handle141(
            state, index, TangentSide141::Out,
            current.out_handle.dt,
            static_cast<double>(dv));
        if (!error.empty()) state->last_error = error;
      }
    }
    if (current.in_mode ==
        TangentMode141::WeightedBezier) {
      float dt =
          static_cast<float>(current.in_handle.dt);
      float dv =
          static_cast<float>(current.in_handle.dv);
      ImGui::SetNextItemWidth(150.0f);
      if (ImGui::SliderFloat("In handle dt", &dt, 0.0f,
                             2.0f, "%.3f")) {
        const std::string error = set_handle141(
            state, index, TangentSide141::In,
            static_cast<double>(dt),
            current.in_handle.dv);
        if (!error.empty()) state->last_error = error;
      }
      ImGui::SameLine();
      ImGui::SetNextItemWidth(150.0f);
      if (ImGui::SliderFloat("In handle dv", &dv, -2.0f,
                             2.0f, "%.3f")) {
        const std::string error = set_handle141(
            state, index, TangentSide141::In,
            current.in_handle.dt,
            static_cast<double>(dv));
        if (!error.empty()) state->last_error = error;
      }
    }
    // Easing preset applied to the segment that
    // starts at the selected key.
    static int preset_index = 5;  // ease_out_cubic
    constexpr EasePreset141 kPresets[] = {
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
    ImGui::SetNextItemWidth(190.0f);
    if (ImGui::BeginCombo(
            "Easing preset",
            ease_preset_name141(kPresets[preset_index]))) {
      for (int p = 0; p < 13; ++p) {
        if (ImGui::Selectable(
                ease_preset_name141(kPresets[p]),
                preset_index == p))
          preset_index = p;
      }
      ImGui::EndCombo();
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Apply preset to segment")) {
      detail::apply_edit141(
          state,
          apply_preset141(state, index,
                          kPresets[preset_index]),
          std::string("preset ") +
              ease_preset_name141(kPresets[preset_index]) +
              " applied");
    }
  }

  // Probe readout row.
  float probe_time =
      static_cast<float>(state->probe_time_s);
  ImGui::SetNextItemWidth(240.0f);
  if (ImGui::SliderFloat(
          "Probe time (s)", &probe_time, 0.0f,
          static_cast<float>(std::max(t_max, 1.0)),
          "%.3f")) {
    const std::string error = set_probe_time141(
        state, static_cast<double>(probe_time));
    if (!error.empty()) state->last_error = error;
  }
  double probe_value = 0.0;
  const std::string probe_error = evaluate141(
      state->curve, state->probe_time_s, &probe_value);
  result.value_valid = probe_error.empty();
  if (result.value_valid) {
    result.probe_value = probe_value;
    ImGui::SameLine();
    ImGui::TextDisabled("value %.6g at %.3fs",
                        probe_value,
                        state->probe_time_s);
  } else {
    result.error = probe_error;
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                       "%s", probe_error.c_str());
  }

  probe->key_count = state->curve.keys.size();
  probe->selected = state->selected;
  probe->probe_time_s = state->probe_time_s;
  probe->probe_value = probe_value;
  if (state->selected >= 0 &&
      state->selected <
          static_cast<std::int64_t>(
              state->curve.keys.size())) {
    const Key141& key = state->curve.keys[static_cast<
        std::size_t>(state->selected)];
    probe->selected_time_s = key.time_s;
    probe->selected_value = key.value;
    probe->selected_in_mode =
        tangent_mode_name141(key.in_mode);
    probe->selected_out_mode =
        tangent_mode_name141(key.out_mode);
  }
  ImGui::PushTextWrapPos(0.0f);
  if (!state->last_status.empty())
    ImGui::TextDisabled("%s",
                        state->last_status.c_str());
  if (!state->last_error.empty())
    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                       "%s", state->last_error.c_str());
  probe->footer = describe141(*state);
  ImGui::TextDisabled("%s", probe->footer.c_str());
  ImGui::PopTextWrapPos();
  return result;
}

}  // namespace wf::editor::curve141
