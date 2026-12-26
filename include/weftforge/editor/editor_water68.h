#pragma once

// Shuttleforge editor step 18 (sixty-eighth cut,
// 2026-12-26): water-body panel, data layer. Each
// body authors a surface height, depth and area, a
// flow speed and direction, wave amplitude / length
// / speed / steepness, transparency against opacity,
// refractive index and refraction strength, fresnel
// power, absorption and a foam threshold. Every
// field is range-checked and cross-field
// contradictions are refused by name (opacity plus
// transparency not summing to one, authored wave
// steepness that does not match 2*pi*amplitude /
// length, wave speed off the deep-water dispersion
// relation, a wave taller than half the depth,
// transparency clearer than absorption over the
// authored depth allows, an ocean surface off sea
// level, a river without flow, a pool or pond too
// rough for its kind, waves or refraction authored
// while the panel toggle disables them). Edits are
// transactional: a refused edit leaves the panel
// untouched. Serialisation is deterministic (fixed
// field order, exact float round-trip) and
// deserialise is strict and transactional.
//
// Caliber, in plain fields: simulated=false
// everywhere. Nothing here simulates water, moves a
// surface or writes files; simulate is refused by
// name. Header-only; real-window panel rendering
// and real water simulation NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::water68 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealWaterVerified = false;
inline constexpr std::size_t kMaxBodies = 512;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr float kMinSurfaceHeightM = -500.0f;
inline constexpr float kMaxSurfaceHeightM = 9000.0f;
inline constexpr float kMaxDepthM = 11000.0f;
inline constexpr float kMinBottomElevationM = -11000.0f;
inline constexpr float kMaxFlowSpeedMps = 30.0f;
inline constexpr float kMaxWaveAmplitudeM = 20.0f;
inline constexpr float kMaxWaveLengthM = 2000.0f;
inline constexpr float kMaxWaveSpeedMps = 100.0f;
inline constexpr float kOpacitySumTolerance = 0.001f;
inline constexpr float kSteepnessTolerance = 0.1f;
inline constexpr float kTransparencySlack = 0.05f;
inline constexpr float kPi = 3.14159265358979f;

enum class WaterKind { Ocean, Lake, River, Pond, Pool };

inline const char* water_kind_name(WaterKind kind) {
  switch (kind) {
    case WaterKind::Ocean: return "ocean";
    case WaterKind::Lake: return "lake";
    case WaterKind::River: return "river";
    case WaterKind::Pond: return "pond";
    case WaterKind::Pool: return "pool";
  }
  return "unknown";
}

struct WaterSettings {
  float sea_level_m = 0.0f;
  float gravity_mps2 = 9.81f;
  bool waves_enabled = true;
  bool refraction_enabled = true;
  bool foam_enabled = true;
  bool operator==(const WaterSettings& o) const {
    return sea_level_m == o.sea_level_m &&
           gravity_mps2 == o.gravity_mps2 &&
           waves_enabled == o.waves_enabled &&
           refraction_enabled == o.refraction_enabled &&
           foam_enabled == o.foam_enabled;
  }
};

struct WaterBody {
  std::string id;
  WaterKind kind = WaterKind::Lake;
  float surface_height_m = 10.0f;
  float depth_m = 20.0f;
  float area_m2 = 10000.0f;
  float flow_speed_mps = 0.5f;
  // Compass-style heading in [0, 360).
  float flow_direction_deg = 90.0f;
  float wave_amplitude_m = 0.3f;
  float wave_length_m = 20.0f;
  float wave_speed_mps = 5.0f;
  // Authored steepness, checked against
  // 2*pi*amplitude / length capped at 1.
  float wave_steepness = 0.1f;
  float transparency = 0.6f;
  float opacity = 0.4f;
  // Water is about 1.33; authored range covers
  // stylised media up to dense glass-like values.
  float refractive_index = 1.33f;
  float refraction_strength = 0.5f;
  float fresnel_power = 5.0f;
  // Beer-Lambert absorption coefficient, per metre.
  float absorption_per_m = 0.02f;
  float foam_threshold = 0.8f;
  bool operator==(const WaterBody& o) const {
    return id == o.id && kind == o.kind &&
           surface_height_m == o.surface_height_m &&
           depth_m == o.depth_m && area_m2 == o.area_m2 &&
           flow_speed_mps == o.flow_speed_mps &&
           flow_direction_deg == o.flow_direction_deg &&
           wave_amplitude_m == o.wave_amplitude_m &&
           wave_length_m == o.wave_length_m &&
           wave_speed_mps == o.wave_speed_mps &&
           wave_steepness == o.wave_steepness &&
           transparency == o.transparency &&
           opacity == o.opacity &&
           refractive_index == o.refractive_index &&
           refraction_strength == o.refraction_strength &&
           fresnel_power == o.fresnel_power &&
           absorption_per_m == o.absorption_per_m &&
           foam_threshold == o.foam_threshold;
  }
};

inline float bottom_elevation_m(const WaterBody& body) {
  return body.surface_height_m - body.depth_m;
}

// Fraction of light surviving the full authored
// depth under Beer-Lambert absorption.
inline float transmittance(const WaterBody& body) {
  return std::exp(-body.absorption_per_m * body.depth_m);
}

// Deep-water dispersion phase speed sqrt(g*L / 2pi).
inline float dispersion_speed_mps(const WaterSettings& settings,
                                  const WaterBody& body) {
  if (body.wave_length_m <= 0.0f) return 0.0f;
  return std::sqrt(settings.gravity_mps2 * body.wave_length_m /
                   (2.0f * kPi));
}

inline float expected_steepness(const WaterBody& body) {
  if (body.wave_length_m <= 0.0f) return 0.0f;
  const float raw = 2.0f * kPi * body.wave_amplitude_m /
                    body.wave_length_m;
  return raw > 1.0f ? 1.0f : raw;
}

// Wave period length / speed; zero for a still
// surface (no wave speed authored).
inline float wave_period_s(const WaterBody& body) {
  if (body.wave_speed_mps <= 0.0f) return 0.0f;
  return body.wave_length_m / body.wave_speed_mps;
}

struct WaterPanel {
  WaterSettings settings;
  std::vector<WaterBody> bodies;
  // Plain caliber: authoring data only, never
  // simulated by this layer.
  bool simulated = false;
  const WaterBody* find_body(const std::string& id) const {
    for (const WaterBody& entry : bodies)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  bool operator==(const WaterPanel& o) const {
    return settings == o.settings && bodies == o.bodies &&
           simulated == o.simulated;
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
inline std::string fmt(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%g",
                static_cast<double>(value));
  return buf;
}
inline std::string range_error(const std::string& where,
                               const char* name, float value,
                               float lo, float hi,
                               bool exclusive_lo = false) {
  const bool bad =
      !std::isfinite(value) ||
      (exclusive_lo ? value <= lo : value < lo) || value > hi;
  if (!bad) return "";
  return std::string("WaterFieldOutOfRange:") + where + ":" +
         name + "=" + fmt(value) + ":range=" + fmt(lo) + ".." +
         fmt(hi) + (exclusive_lo ? ":exclusive_low=true" : "");
}
}  // namespace detail

inline std::string validate_settings(
    const WaterSettings& settings) {
  const std::string where = "settings";
  std::string err;
  if (!(err = detail::range_error(where, "sea_level_m",
                                  settings.sea_level_m,
                                  kMinSurfaceHeightM,
                                  kMaxSurfaceHeightM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "gravity_mps2",
                                  settings.gravity_mps2, 0.0f,
                                  50.0f, true))
           .empty())
    return err;
  return "";
}

inline std::string validate_body(const WaterSettings& settings,
                                 const WaterBody& body) {
  if (!detail::valid_id(body.id))
    return "WaterBodyIdInvalid:id=" + body.id;
  const std::string where = "id=" + body.id;
  std::string err;
  if (!(err = detail::range_error(where, "surface_height_m",
                                  body.surface_height_m,
                                  kMinSurfaceHeightM,
                                  kMaxSurfaceHeightM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "depth_m", body.depth_m,
                                  0.0f, kMaxDepthM, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "area_m2", body.area_m2,
                                  0.0f, 1.0e10f, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "flow_speed_mps",
                                  body.flow_speed_mps, 0.0f,
                                  kMaxFlowSpeedMps))
           .empty())
    return err;
  if (!std::isfinite(body.flow_direction_deg) ||
      body.flow_direction_deg < 0.0f ||
      body.flow_direction_deg >= 360.0f)
    return "WaterFieldOutOfRange:" + where +
           ":flow_direction_deg=" +
           detail::fmt(body.flow_direction_deg) +
           ":range=0..360:exclusive_high=true";
  if (!(err = detail::range_error(where, "wave_amplitude_m",
                                  body.wave_amplitude_m, 0.0f,
                                  kMaxWaveAmplitudeM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "wave_length_m",
                                  body.wave_length_m, 0.0f,
                                  kMaxWaveLengthM, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "wave_speed_mps",
                                  body.wave_speed_mps, 0.0f,
                                  kMaxWaveSpeedMps))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "wave_steepness",
                                  body.wave_steepness, 0.0f,
                                  1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "transparency",
                                  body.transparency, 0.0f, 1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "opacity", body.opacity,
                                  0.0f, 1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "refractive_index",
                                  body.refractive_index, 1.0f,
                                  2.5f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "refraction_strength",
                                  body.refraction_strength, 0.0f,
                                  1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "fresnel_power",
                                  body.fresnel_power, 0.0f,
                                  20.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "absorption_per_m",
                                  body.absorption_per_m, 0.0f,
                                  10.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "foam_threshold",
                                  body.foam_threshold, 0.0f,
                                  1.0f))
           .empty())
    return err;
  if (std::fabs(body.opacity + body.transparency - 1.0f) >
      kOpacitySumTolerance)
    return "WaterOpacityTransparencyMismatch:" + where +
           ":opacity=" + detail::fmt(body.opacity) +
           ":transparency=" + detail::fmt(body.transparency) +
           ":expected=sum_1";
  if (std::fabs(body.wave_steepness -
                expected_steepness(body)) >
      kSteepnessTolerance)
    return "WaterWaveSteepnessMismatch:" + where +
           ":wave_steepness=" +
           detail::fmt(body.wave_steepness) +
           ":expected_steepness=" +
           detail::fmt(expected_steepness(body)) +
           ":tolerance=" + detail::fmt(kSteepnessTolerance);
  if (body.wave_amplitude_m > 0.0f) {
    const float dispersion =
        dispersion_speed_mps(settings, body);
    if (body.wave_speed_mps > 1.5f * dispersion ||
        body.wave_speed_mps < 0.2f * dispersion)
      return "WaterWaveSpeedOffDispersion:" + where +
             ":wave_speed_mps=" +
             detail::fmt(body.wave_speed_mps) +
             ":dispersion_speed_mps=" +
             detail::fmt(dispersion) +
             ":expected=0.2..1.5_x_dispersion";
  }
  if (body.wave_amplitude_m > 0.5f * body.depth_m)
    return "WaterWaveAmplitudeOverDepth:" + where +
           ":wave_amplitude_m=" +
           detail::fmt(body.wave_amplitude_m) +
           ":depth_m=" + detail::fmt(body.depth_m) +
           ":expected=amplitude<=depth/2";
  if (body.transparency >
      transmittance(body) + kTransparencySlack)
    return "WaterTransparencyOverAbsorptionLimit:" + where +
           ":transparency=" + detail::fmt(body.transparency) +
           ":transmittance=" + detail::fmt(transmittance(body)) +
           ":absorption_per_m=" +
           detail::fmt(body.absorption_per_m) +
           ":depth_m=" + detail::fmt(body.depth_m);
  if (bottom_elevation_m(body) < kMinBottomElevationM)
    return "WaterBottomBelowFloor:" + where +
           ":bottom_elevation_m=" +
           detail::fmt(bottom_elevation_m(body)) +
           ":floor_m=" + detail::fmt(kMinBottomElevationM);
  if (body.kind == WaterKind::Ocean &&
      std::fabs(body.surface_height_m - settings.sea_level_m) >
          0.01f)
    return "WaterOceanSurfaceOffSeaLevel:" + where +
           ":surface_height_m=" +
           detail::fmt(body.surface_height_m) +
           ":sea_level_m=" + detail::fmt(settings.sea_level_m);
  if (body.kind == WaterKind::River &&
      body.flow_speed_mps <= 0.0f)
    return "WaterRiverWithoutFlow:" + where +
           ":flow_speed_mps=" +
           detail::fmt(body.flow_speed_mps) + ":expected>0";
  if (body.kind == WaterKind::Pool &&
      (body.wave_amplitude_m > 0.2f ||
       body.flow_speed_mps > 1.0f))
    return "WaterPoolTooRough:" + where +
           ":wave_amplitude_m=" +
           detail::fmt(body.wave_amplitude_m) +
           ":flow_speed_mps=" +
           detail::fmt(body.flow_speed_mps) +
           ":expected=amplitude<=0.2_and_flow<=1";
  if (body.kind == WaterKind::Pond &&
      body.flow_speed_mps > 2.0f)
    return "WaterPondFlowTooFast:" + where +
           ":flow_speed_mps=" +
           detail::fmt(body.flow_speed_mps) + ":cap_mps=2";
  if (body.kind == WaterKind::Lake &&
      body.flow_speed_mps > 5.0f)
    return "WaterLakeFlowTooFast:" + where +
           ":flow_speed_mps=" +
           detail::fmt(body.flow_speed_mps) + ":cap_mps=5";
  if (!settings.waves_enabled && body.wave_amplitude_m > 0.0f)
    return "WaterWavesDisabledButAmplitudeSet:" + where +
           ":waves_enabled=false:wave_amplitude_m=" +
           detail::fmt(body.wave_amplitude_m);
  if (!settings.refraction_enabled &&
      body.refraction_strength > 0.0f)
    return "WaterRefractionDisabledButStrengthSet:" + where +
           ":refraction_enabled=false:refraction_strength=" +
           detail::fmt(body.refraction_strength);
  return "";
}

// Whole-panel validation: settings, every body
// against the settings toggles and sea level, and
// duplicate ids.
inline std::string validate_panel(const WaterPanel& panel) {
  if (panel.simulated)
    return "WaterSimulatedInDataLayer:simulated=true"
           ":expected=false";
  std::string err = validate_settings(panel.settings);
  if (!err.empty()) return err;
  if (panel.bodies.size() > kMaxBodies)
    return "WaterBodyCountInvalid:count=" +
           std::to_string(panel.bodies.size()) + ":max=" +
           std::to_string(kMaxBodies);
  for (std::size_t i = 0; i < panel.bodies.size(); ++i) {
    err = validate_body(panel.settings, panel.bodies[i]);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.bodies.size(); ++j)
      if (panel.bodies[j].id == panel.bodies[i].id)
        return "WaterBodyIdDuplicate:id=" + panel.bodies[i].id;
  }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_settings(WaterPanel* panel,
                                const WaterSettings& s) {
  WaterPanel next = *panel;
  next.settings = s;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_body(WaterPanel* panel,
                            const WaterBody& body) {
  WaterPanel next = *panel;
  next.bodies.push_back(body);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_body(WaterPanel* panel,
                               const WaterBody& body) {
  WaterPanel next = *panel;
  bool found = false;
  for (WaterBody& entry : next.bodies)
    if (entry.id == body.id) {
      entry = body;
      found = true;
    }
  if (!found) return "WaterBodyUnknown:id=" + body.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_body(WaterPanel* panel,
                               const std::string& id) {
  if (panel->find_body(id) == nullptr)
    return "WaterBodyUnknown:id=" + id;
  WaterPanel next = *panel;
  std::vector<WaterBody> kept;
  for (const WaterBody& entry : next.bodies)
    if (entry.id != id) kept.push_back(entry);
  next.bodies = kept;
  *panel = next;
  return "";
}

struct WaterReport {
  std::string error;
  std::size_t body_count = 0;
  std::size_t ocean_count = 0;
  float total_area_m2 = 0.0f;
  float max_wave_amplitude_m = 0.0f;
  float max_flow_speed_mps = 0.0f;
  float mean_transparency = 0.0f;
  // Report only: nothing is simulated.
  bool simulated = false;
  bool ok() const { return error.empty(); }
};

inline WaterReport report_water(const WaterPanel& panel) {
  WaterReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.body_count = panel.bodies.size();
  float transparency_sum = 0.0f;
  for (const WaterBody& body : panel.bodies) {
    if (body.kind == WaterKind::Ocean) ++report.ocean_count;
    report.total_area_m2 += body.area_m2;
    if (body.wave_amplitude_m > report.max_wave_amplitude_m)
      report.max_wave_amplitude_m = body.wave_amplitude_m;
    if (body.flow_speed_mps > report.max_flow_speed_mps)
      report.max_flow_speed_mps = body.flow_speed_mps;
    transparency_sum += body.transparency;
  }
  if (!panel.bodies.empty())
    report.mean_transparency =
        transparency_sum /
        static_cast<float>(panel.bodies.size());
  return report;
}

// Simulating water is outside the data layer and
// is refused by name.
inline std::string simulate(const WaterPanel& panel) {
  return "WaterSimulateRefused:simulated=" +
         std::string(panel.simulated ? "true" : "false") +
         ":bodies=" + std::to_string(panel.bodies.size()) +
         ":sea_level_m=" +
         detail::fmt(panel.settings.sea_level_m) +
         ":real_water=NOT_VERIFIED";
}

inline std::string describe_panel(const WaterPanel& panel) {
  return "WaterPanel bodies=" +
         std::to_string(panel.bodies.size()) +
         " sea_level_m=" +
         detail::fmt(panel.settings.sea_level_m) +
         " waves_enabled=" +
         std::string(panel.settings.waves_enabled ? "true"
                                                  : "false") +
         " simulated=false"
         " real_window=NOT_VERIFIED"
         " real_water=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, fields in fixed order, strings
// percent-escaped (empty string is "~", a literal
// '~' escapes to %7E), floats with %.9g so a float
// round-trips exactly. Same panel always serializes
// to the same bytes; deserialize is strict about
// structure and transactional on the target panel.

namespace detail {
inline std::string escape(const std::string& value) {
  if (value.empty()) return "~";
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : value) {
    const bool plain = (c >= 'a' && c <= 'z') ||
                       (c >= 'A' && c <= 'Z') ||
                       (c >= '0' && c <= '9') || c == '_' ||
                       c == '-' || c == '.';
    if (plain) {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 0x0f];
    }
  }
  return out;
}
inline bool unescape(const std::string& value,
                     std::string* out) {
  if (value == "~") {
    *out = "";
    return true;
  }
  std::string result;
  for (std::size_t i = 0; i < value.size(); ++i) {
    if (value[i] != '%') {
      result += value[i];
      continue;
    }
    if (i + 2 >= value.size()) return false;
    const auto digit = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    const int hi = digit(value[i + 1]);
    const int lo = digit(value[i + 2]);
    if (hi < 0 || lo < 0) return false;
    result += static_cast<char>(hi * 16 + lo);
    i += 2;
  }
  *out = result;
  return true;
}
inline std::vector<std::string> split_lines(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t end = text.find('\n', start);
    if (end == std::string::npos) {
      lines.push_back(text.substr(start));
      break;
    }
    lines.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  while (start <= line.size()) {
    const std::size_t end = line.find(' ', start);
    if (end == std::string::npos) {
      fields.push_back(line.substr(start));
      break;
    }
    fields.push_back(line.substr(start, end - start));
    start = end + 1;
  }
  return fields;
}
inline bool field_value(const std::vector<std::string>& fields,
                        std::size_t index, const char* key,
                        std::string* value) {
  if (index >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[index].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[index].substr(prefix.size());
  return true;
}
inline bool parse_u64(const std::string& text,
                      std::uint64_t* value) {
  if (text.empty() || text.size() > 18) return false;
  std::uint64_t result = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    result = result * 10 + static_cast<std::uint64_t>(c - '0');
  }
  *value = result;
  return true;
}
inline bool parse_i64(const std::string& text,
                      std::int64_t* value) {
  if (text.empty()) return false;
  const bool negative = text[0] == '-';
  std::uint64_t magnitude = 0;
  if (!parse_u64(text.substr(negative ? 1 : 0), &magnitude) ||
      magnitude > 0x7fffffffffffffffull)
    return false;
  *value = negative ? -static_cast<std::int64_t>(magnitude)
                    : static_cast<std::int64_t>(magnitude);
  return true;
}
inline bool parse_f32(const std::string& text, float* value) {
  if (text.empty()) return false;
  errno = 0;
  char* end = nullptr;
  const float parsed = std::strtof(text.c_str(), &end);
  if (errno != 0 || end == text.c_str() ||
      *end != '\0' || !std::isfinite(parsed))
    return false;
  *value = parsed;
  return true;
}
inline std::string fmt_f32(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%.9g",
                static_cast<double>(value == 0.0f ? 0.0f
                                                   : value));
  return buf;
}
inline bool parse_bool(const std::string& text, bool* value) {
  if (text == "0") { *value = false; return true; }
  if (text == "1") { *value = true; return true; }
  return false;
}
inline const char* bool_text(bool value) {
  return value ? "1" : "0";
}
}  // namespace detail

namespace detail {
inline bool water_kind_from(const std::string& name,
                            WaterKind* kind) {
  if (name == "ocean") *kind = WaterKind::Ocean;
  else if (name == "lake") *kind = WaterKind::Lake;
  else if (name == "river") *kind = WaterKind::River;
  else if (name == "pond") *kind = WaterKind::Pond;
  else if (name == "pool") *kind = WaterKind::Pool;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool simulated = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(const WaterPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  const WaterSettings& s = panel.settings;
  std::string& out = result.text;
  out += "water68-panel v1\n";
  out += "simulated=false\n";
  out += "settings sea_level_m=" + detail::fmt_f32(s.sea_level_m) +
         " gravity_mps2=" + detail::fmt_f32(s.gravity_mps2) +
         " waves_enabled=" +
         std::string(detail::bool_text(s.waves_enabled)) +
         " refraction_enabled=" +
         std::string(detail::bool_text(s.refraction_enabled)) +
         " foam_enabled=" +
         std::string(detail::bool_text(s.foam_enabled)) + "\n";
  out += "bodies=" + std::to_string(panel.bodies.size()) + "\n";
  for (const WaterBody& body : panel.bodies)
    out += "body id=" + detail::escape(body.id) +
           " kind=" + water_kind_name(body.kind) +
           " surface_height_m=" +
           detail::fmt_f32(body.surface_height_m) +
           " depth_m=" + detail::fmt_f32(body.depth_m) +
           " area_m2=" + detail::fmt_f32(body.area_m2) +
           " flow_speed_mps=" +
           detail::fmt_f32(body.flow_speed_mps) +
           " flow_direction_deg=" +
           detail::fmt_f32(body.flow_direction_deg) +
           " wave_amplitude_m=" +
           detail::fmt_f32(body.wave_amplitude_m) +
           " wave_length_m=" +
           detail::fmt_f32(body.wave_length_m) +
           " wave_speed_mps=" +
           detail::fmt_f32(body.wave_speed_mps) +
           " wave_steepness=" +
           detail::fmt_f32(body.wave_steepness) +
           " transparency=" +
           detail::fmt_f32(body.transparency) +
           " opacity=" + detail::fmt_f32(body.opacity) +
           " refractive_index=" +
           detail::fmt_f32(body.refractive_index) +
           " refraction_strength=" +
           detail::fmt_f32(body.refraction_strength) +
           " fresnel_power=" +
           detail::fmt_f32(body.fresnel_power) +
           " absorption_per_m=" +
           detail::fmt_f32(body.absorption_per_m) +
           " foam_threshold=" +
           detail::fmt_f32(body.foam_threshold) + "\n";
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     WaterPanel* panel) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("WaterDeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
  const auto next_fields =
      [&lines, &cursor](const char* tag,
                        std::size_t field_count,
                        std::vector<std::string>* fields) {
        if (cursor >= lines.size()) return false;
        *fields = detail::split_fields(lines[cursor]);
        if (fields->size() != field_count + 1 ||
            (*fields)[0] != tag)
          return false;
        ++cursor;
        return true;
      };
  const auto count_line =
      [&lines, &cursor](const char* key, std::size_t cap,
                        std::uint64_t* count) {
        const std::string prefix = std::string(key) + "=";
        if (cursor >= lines.size() ||
            lines[cursor].compare(0, prefix.size(), prefix) !=
                0 ||
            !detail::parse_u64(
                lines[cursor].substr(prefix.size()), count) ||
            *count > cap)
          return false;
        ++cursor;
        return true;
      };
  const auto parse_float_field =
      [](const std::vector<std::string>& fields,
         std::size_t index, const char* key, float* out) {
        std::string value;
        return detail::field_value(fields, index, key, &value) &&
               detail::parse_f32(value, out);
      };
  const auto parse_bool_field =
      [](const std::vector<std::string>& fields,
         std::size_t index, const char* key, bool* out) {
        std::string value;
        return detail::field_value(fields, index, key, &value) &&
               detail::parse_bool(value, out);
      };
  if (lines.size() < 2 || lines[0] != "water68-panel v1")
    return "WaterDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "simulated=false")
    return "WaterDeserializeInvalid:line=2:reason="
           "simulated_not_false";
  cursor = 2;
  WaterPanel next;
  std::vector<std::string> fields;
  std::string value;
  std::uint64_t count = 0;
  {
    WaterSettings& s = next.settings;
    if (!next_fields("settings", 5, &fields) ||
        !parse_float_field(fields, 1, "sea_level_m",
                           &s.sea_level_m) ||
        !parse_float_field(fields, 2, "gravity_mps2",
                           &s.gravity_mps2) ||
        !parse_bool_field(fields, 3, "waves_enabled",
                          &s.waves_enabled) ||
        !parse_bool_field(fields, 4, "refraction_enabled",
                          &s.refraction_enabled) ||
        !parse_bool_field(fields, 5, "foam_enabled",
                          &s.foam_enabled))
      return fail("settings_line");
  }
  if (!count_line("bodies", kMaxBodies, &count))
    return fail("bodies_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    WaterBody body;
    if (!next_fields("body", 18, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &body.id) ||
        !detail::field_value(fields, 2, "kind", &value) ||
        !detail::water_kind_from(value, &body.kind) ||
        !parse_float_field(fields, 3, "surface_height_m",
                           &body.surface_height_m) ||
        !parse_float_field(fields, 4, "depth_m", &body.depth_m) ||
        !parse_float_field(fields, 5, "area_m2", &body.area_m2) ||
        !parse_float_field(fields, 6, "flow_speed_mps",
                           &body.flow_speed_mps) ||
        !parse_float_field(fields, 7, "flow_direction_deg",
                           &body.flow_direction_deg) ||
        !parse_float_field(fields, 8, "wave_amplitude_m",
                           &body.wave_amplitude_m) ||
        !parse_float_field(fields, 9, "wave_length_m",
                           &body.wave_length_m) ||
        !parse_float_field(fields, 10, "wave_speed_mps",
                           &body.wave_speed_mps) ||
        !parse_float_field(fields, 11, "wave_steepness",
                           &body.wave_steepness) ||
        !parse_float_field(fields, 12, "transparency",
                           &body.transparency) ||
        !parse_float_field(fields, 13, "opacity", &body.opacity) ||
        !parse_float_field(fields, 14, "refractive_index",
                           &body.refractive_index) ||
        !parse_float_field(fields, 15, "refraction_strength",
                           &body.refraction_strength) ||
        !parse_float_field(fields, 16, "fresnel_power",
                           &body.fresnel_power) ||
        !parse_float_field(fields, 17, "absorption_per_m",
                           &body.absorption_per_m) ||
        !parse_float_field(fields, 18, "foam_threshold",
                           &body.foam_threshold))
      return fail("body_line");
    next.bodies.push_back(body);
  }
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::water68
