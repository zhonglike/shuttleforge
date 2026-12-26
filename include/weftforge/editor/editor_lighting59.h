#pragma once

// Shuttleforge editor step 9 (fifty-ninth cut,
// 2026-12-26): lighting panel, data layer. Directional,
// point and spot light parameters plus shadow settings
// (map resolution, cascade count/split blend, depth /
// normal / slope bias) are validated field by field;
// every illegal value is refused by name with the light
// id and the offending field, never clamped silently.
// Cascade split distances are computed with the standard
// uniform/logarithmic blend so the panel can preview
// them. Header-only; real-window panel rendering, shadow
// map rendering and real GPU lighting NOT_VERIFIED.

#include <cmath>
#include <cstdio>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace wf::editor::lighting59 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kShadowRenderVerified = false;
inline constexpr bool kRealGpuVerified = false;
inline constexpr std::size_t kMaxLights = 1024;
inline constexpr std::size_t kMaxDirectionalLights = 4;
inline constexpr std::size_t kMaxShadowCasters = 8;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr double kMaxColorChannel = 16.0;   // HDR headroom
inline constexpr double kMaxIntensity = 100000.0;  // lux-ish scale
inline constexpr double kMaxRange = 10000.0;       // metres
inline constexpr double kMaxSpotOuterDeg = 90.0;   // half-angle
inline constexpr std::uint32_t kMinShadowResolution = 256;
inline constexpr std::uint32_t kMaxShadowResolution = 8192;
inline constexpr std::uint32_t kMaxCascades = 4;
inline constexpr double kMaxShadowDistance = 10000.0;
inline constexpr double kMaxDepthBias = 0.1;
inline constexpr double kMaxNormalBias = 10.0;  // metres
inline constexpr double kMaxSlopeBias = 10.0;
inline constexpr double kMaxExposure = 32.0;

struct Color {
  double r = 1.0;
  double g = 1.0;
  double b = 1.0;
  bool operator==(const Color& o) const {
    return r == o.r && g == o.g && b == o.b;
  }
};

enum class LightKind { Directional, Point, Spot };

inline const char* light_kind_name(LightKind kind) {
  switch (kind) {
    case LightKind::Directional: return "directional";
    case LightKind::Point: return "point";
    case LightKind::Spot: return "spot";
  }
  return "?";
}

struct Light {
  std::string id;
  LightKind kind = LightKind::Directional;
  Color color;
  double intensity = 1.0;
  bool cast_shadow = false;
  // Directional + spot: direction the light travels.
  // Need not be unit length; normalized on use.
  double direction[3] = {0.0, -1.0, 0.0};
  // Point + spot: world position.
  double position[3] = {0.0, 0.0, 0.0};
  // Point + spot: influence radius in metres.
  double range = 10.0;
  // Spot only: cone half-angles in degrees.
  double inner_cone_deg = 20.0;
  double outer_cone_deg = 30.0;
};

enum class ShadowFilter { None, Pcf, Pcss };

inline const char* shadow_filter_name(ShadowFilter filter) {
  switch (filter) {
    case ShadowFilter::None: return "none";
    case ShadowFilter::Pcf: return "pcf";
    case ShadowFilter::Pcss: return "pcss";
  }
  return "?";
}

struct ShadowSettings {
  bool enabled = true;
  std::uint32_t resolution = 2048;  // square map, power of two
  std::uint32_t cascade_count = 4;  // directional CSM
  double cascade_lambda = 0.5;      // 0 uniform .. 1 logarithmic
  double max_distance = 200.0;      // metres
  double depth_bias = 0.0005;
  double normal_bias = 0.02;  // metres
  double slope_bias = 1.0;
  ShadowFilter filter = ShadowFilter::Pcf;
  bool operator==(const ShadowSettings& o) const {
    return enabled == o.enabled &&
           resolution == o.resolution &&
           cascade_count == o.cascade_count &&
           cascade_lambda == o.cascade_lambda &&
           max_distance == o.max_distance &&
           depth_bias == o.depth_bias &&
           normal_bias == o.normal_bias &&
           slope_bias == o.slope_bias && filter == o.filter;
  }
};

struct LightingPanel {
  std::vector<Light> lights;
  ShadowSettings shadow;
  Color ambient_color{0.1, 0.1, 0.1};
  double ambient_intensity = 1.0;
  double exposure = 1.0;
  const Light* find(const std::string& id) const {
    for (const Light& light : lights)
      if (light.id == id) return &light;
    return nullptr;
  }
};

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline std::string num(double v) {
  // Enough for a refusal message; not a serialization.
  char buf[40];
  std::snprintf(buf, sizeof(buf), "%.6g", v);
  return buf;
}
inline std::string check_color(const Color& color,
                               const std::string& where) {
  const double channels[3] = {color.r, color.g, color.b};
  const char* names[3] = {"r", "g", "b"};
  for (int i = 0; i < 3; ++i) {
    if (!std::isfinite(channels[i]))
      return "LightingColorNotFinite:" + where +
             ":channel=" + names[i];
    if (channels[i] < 0.0 || channels[i] > kMaxColorChannel)
      return "LightingColorOutOfRange:" + where +
             ":channel=" + names[i] +
             ":value=" + num(channels[i]) + ":range=0.." +
             num(kMaxColorChannel);
  }
  return "";
}
inline bool finite3(const double v[3]) {
  return std::isfinite(v[0]) && std::isfinite(v[1]) &&
         std::isfinite(v[2]);
}
}  // namespace detail

// Validate one light. Only the fields its kind uses are
// checked (a directional light's range/cone fields are
// inert panel state); everything checked is refused by
// name rather than clamped.
inline std::string validate_light(const Light& light) {
  if (!detail::valid_id(light.id))
    return "LightingLightIdInvalid:id=" + light.id;
  const std::string where = "id=" + light.id;
  const std::string color_err =
      detail::check_color(light.color, where);
  if (!color_err.empty()) return color_err;
  if (!std::isfinite(light.intensity))
    return "LightingIntensityNotFinite:" + where;
  if (light.intensity < 0.0 ||
      light.intensity > kMaxIntensity)
    return "LightingIntensityOutOfRange:" + where +
           ":value=" + detail::num(light.intensity) +
           ":range=0.." + detail::num(kMaxIntensity);
  if (light.kind == LightKind::Directional ||
      light.kind == LightKind::Spot) {
    if (!detail::finite3(light.direction))
      return "LightingDirectionNotFinite:" + where;
    const double len2 = light.direction[0] * light.direction[0] +
                        light.direction[1] * light.direction[1] +
                        light.direction[2] * light.direction[2];
    if (len2 <= 0.0)
      return "LightingDirectionZero:" + where;
  }
  if (light.kind == LightKind::Point ||
      light.kind == LightKind::Spot) {
    if (!detail::finite3(light.position))
      return "LightingPositionNotFinite:" + where;
    if (!std::isfinite(light.range))
      return "LightingRangeNotFinite:" + where;
    if (light.range <= 0.0 || light.range > kMaxRange)
      return "LightingRangeOutOfRange:" + where +
             ":value=" + detail::num(light.range) +
             ":range=(0.." + detail::num(kMaxRange) + "]";
  }
  if (light.kind == LightKind::Spot) {
    if (!std::isfinite(light.inner_cone_deg) ||
        !std::isfinite(light.outer_cone_deg))
      return "LightingConeNotFinite:" + where;
    if (light.outer_cone_deg <= 0.0 ||
        light.outer_cone_deg > kMaxSpotOuterDeg)
      return "LightingOuterConeOutOfRange:" + where +
             ":value=" + detail::num(light.outer_cone_deg) +
             ":range=(0.." + detail::num(kMaxSpotOuterDeg) +
             "]";
    if (light.inner_cone_deg < 0.0 ||
        light.inner_cone_deg > light.outer_cone_deg)
      return "LightingInnerConeOutOfRange:" + where +
             ":inner=" + detail::num(light.inner_cone_deg) +
             ":outer=" + detail::num(light.outer_cone_deg);
  }
  return "";
}

// Unit direction for directional/spot lights. Returns
// false (leaving `out` untouched) for a zero/non-finite
// direction or a point light, which has no direction.
inline bool normalized_direction(const Light& light,
                                 double out[3]) {
  if (light.kind == LightKind::Point) return false;
  if (!detail::finite3(light.direction)) return false;
  const double len = std::sqrt(light.direction[0] *
                                   light.direction[0] +
                               light.direction[1] *
                                   light.direction[1] +
                               light.direction[2] *
                                   light.direction[2]);
  if (len <= 0.0) return false;
  out[0] = light.direction[0] / len;
  out[1] = light.direction[1] / len;
  out[2] = light.direction[2] / len;
  return true;
}

// Spot penumbra fraction: 0 = hard edge (inner == outer),
// approaching 1 as the inner cone closes to a point.
// Returns -1 for non-spot lights.
inline double spot_penumbra_fraction(const Light& light) {
  if (light.kind != LightKind::Spot ||
      light.outer_cone_deg <= 0.0)
    return -1.0;
  return 1.0 - light.inner_cone_deg / light.outer_cone_deg;
}

// Inverse-square estimate for a point/spot light at a
// distance, cut to zero at the influence range. Negative
// or non-finite distances yield -1 (caller error), not a
// silently clamped value.
inline double estimate_point_intensity(const Light& light,
                                       double distance) {
  if (light.kind == LightKind::Directional) return -1.0;
  if (!std::isfinite(distance) || distance < 0.0) return -1.0;
  if (distance >= light.range) return 0.0;
  const double d = distance < 0.01 ? 0.01 : distance;
  return light.intensity / (d * d);
}

// Shadow settings are validated even while disabled, so
// re-enabling can never surface a stored illegal value.
inline std::string validate_shadow(
    const ShadowSettings& shadow) {
  const std::uint32_t res = shadow.resolution;
  const bool power_of_two = res != 0 && (res & (res - 1)) == 0;
  if (!power_of_two || res < kMinShadowResolution ||
      res > kMaxShadowResolution)
    return "LightingShadowResolutionInvalid:resolution=" +
           std::to_string(res) + ":range=" +
           std::to_string(kMinShadowResolution) + ".." +
           std::to_string(kMaxShadowResolution) +
           " power-of-two";
  if (shadow.cascade_count < 1 ||
      shadow.cascade_count > kMaxCascades)
    return "LightingShadowCascadeCountInvalid:cascades=" +
           std::to_string(shadow.cascade_count) + ":range=1.." +
           std::to_string(kMaxCascades);
  if (!std::isfinite(shadow.cascade_lambda))
    return "LightingShadowCascadeLambdaNotFinite";
  if (shadow.cascade_lambda < 0.0 ||
      shadow.cascade_lambda > 1.0)
    return "LightingShadowCascadeLambdaOutOfRange:value=" +
           detail::num(shadow.cascade_lambda) + ":range=0..1";
  if (!std::isfinite(shadow.max_distance))
    return "LightingShadowDistanceNotFinite";
  if (shadow.max_distance <= 0.0 ||
      shadow.max_distance > kMaxShadowDistance)
    return "LightingShadowDistanceOutOfRange:value=" +
           detail::num(shadow.max_distance) + ":range=(0.." +
           detail::num(kMaxShadowDistance) + "]";
  struct BiasField {
    const char* name;
    double value;
    double max;
  };
  const BiasField biases[3] = {
      {"depth_bias", shadow.depth_bias, kMaxDepthBias},
      {"normal_bias", shadow.normal_bias, kMaxNormalBias},
      {"slope_bias", shadow.slope_bias, kMaxSlopeBias}};
  for (const BiasField& bias : biases) {
    if (!std::isfinite(bias.value))
      return std::string("LightingShadowBiasNotFinite:field=") +
             bias.name;
    if (bias.value < 0.0 || bias.value > bias.max)
      return std::string(
                 "LightingShadowBiasOutOfRange:field=") +
             bias.name + ":value=" + detail::num(bias.value) +
             ":range=0.." + detail::num(bias.max);
  }
  return "";
}

struct CascadeSplits {
  std::string error;
  // cascade_count split distances, strictly increasing,
  // last == far (clamped to the shadow max distance).
  std::vector<double> splits;
  bool ok() const { return error.empty(); }
};

// Practical split scheme: blend uniform and logarithmic
// distributions by cascade_lambda. `far` beyond the
// shadow max distance is clamped to it (shadows simply
// end there); near/far themselves must be sane.
inline CascadeSplits compute_cascade_splits(
    const ShadowSettings& shadow, double near_plane,
    double far_plane) {
  CascadeSplits out;
  out.error = validate_shadow(shadow);
  if (!out.error.empty()) return out;
  if (!std::isfinite(near_plane) || !std::isfinite(far_plane) ||
      near_plane <= 0.0 || far_plane <= near_plane) {
    out.error = "LightingCascadeRangeInvalid:near=" +
                detail::num(near_plane) +
                ":far=" + detail::num(far_plane);
    return out;
  }
  const double far =
      far_plane < shadow.max_distance ? far_plane
                                      : shadow.max_distance;
  if (far <= near_plane) {
    out.error = "LightingCascadeRangeInvalid:near=" +
                detail::num(near_plane) +
                ":far=" + detail::num(far) +
                ":shadow_max=" +
                detail::num(shadow.max_distance);
    return out;
  }
  const double lambda = shadow.cascade_lambda;
  for (std::uint32_t i = 1; i <= shadow.cascade_count; ++i) {
    const double fraction =
        static_cast<double>(i) /
        static_cast<double>(shadow.cascade_count);
    const double uniform =
        near_plane + (far - near_plane) * fraction;
    const double logarithmic =
        near_plane * std::pow(far / near_plane, fraction);
    out.splits.push_back(lambda * logarithmic +
                         (1.0 - lambda) * uniform);
  }
  out.splits.back() = far;  // exact endpoint, no float drift
  return out;
}

// Whole-panel validation: every light, shadow settings,
// duplicate ids and the panel caps.
inline std::string validate_panel(const LightingPanel& panel) {
  if (panel.lights.size() > kMaxLights)
    return "LightingLightCountInvalid:count=" +
           std::to_string(panel.lights.size());
  std::size_t directional = 0;
  std::size_t casters = 0;
  for (std::size_t i = 0; i < panel.lights.size(); ++i) {
    const Light& light = panel.lights[i];
    const std::string err = validate_light(light);
    if (!err.empty()) return err;
    if (light.kind == LightKind::Directional) ++directional;
    if (light.cast_shadow) ++casters;
    for (std::size_t j = i + 1; j < panel.lights.size(); ++j)
      if (panel.lights[j].id == light.id)
        return "LightingLightIdDuplicate:id=" + light.id;
  }
  if (directional > kMaxDirectionalLights)
    return "LightingDirectionalCountInvalid:count=" +
           std::to_string(directional) + ":max=" +
           std::to_string(kMaxDirectionalLights);
  if (casters > kMaxShadowCasters)
    return "LightingShadowCasterCountInvalid:count=" +
           std::to_string(casters) + ":max=" +
           std::to_string(kMaxShadowCasters);
  const std::string shadow_err = validate_shadow(panel.shadow);
  if (!shadow_err.empty()) return shadow_err;
  const std::string ambient_err =
      detail::check_color(panel.ambient_color, "ambient");
  if (!ambient_err.empty()) return ambient_err;
  if (!std::isfinite(panel.ambient_intensity) ||
      panel.ambient_intensity < 0.0 ||
      panel.ambient_intensity > kMaxIntensity)
    return "LightingAmbientIntensityOutOfRange:value=" +
           detail::num(panel.ambient_intensity);
  if (!std::isfinite(panel.exposure) ||
      panel.exposure <= 0.0 || panel.exposure > kMaxExposure)
    return "LightingExposureOutOfRange:value=" +
           detail::num(panel.exposure) + ":range=(0.." +
           detail::num(kMaxExposure) + "]";
  return "";
}

inline std::string describe_panel(const LightingPanel& panel) {
  std::size_t casters = 0;
  for (const Light& light : panel.lights)
    if (light.cast_shadow) ++casters;
  return "LightingPanel lights=" +
         std::to_string(panel.lights.size()) +
         " shadow_casters=" + std::to_string(casters) +
         " shadow=" +
         (panel.shadow.enabled ? "enabled" : "disabled") +
         " resolution=" +
         std::to_string(panel.shadow.resolution) +
         " cascades=" +
         std::to_string(panel.shadow.cascade_count) +
         " real_window=NOT_VERIFIED"
         " shadow_render=NOT_VERIFIED real_gpu=NOT_VERIFIED";
}

}  // namespace wf::editor::lighting59
