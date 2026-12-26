#pragma once

// Shuttleforge editor step 20 (seventieth cut,
// 2026-12-26): XR panel, data layer. Comfort
// settings (vignette mode / strength / radius,
// locomotion teleport vs smooth vs room-scale only,
// snap vs smooth turning), the display frame-rate
// gate (72 / 90 / 120 Hz only, authored frame time
// must fit the frame budget), IPD, field of view,
// per-eye resolution and foveated-rendering
// parameters are authored with range checks and
// cross-field contradictions refused by name
// (vignette strength with vignette off, smooth speed
// under teleport, snap angle outside the allowed
// set, unsupported refresh rate, frame time over
// budget, foveation radii inverted or beyond half
// the field of view, seated mode with room-scale
// locomotion). Edits are transactional: a refused
// edit leaves the panel untouched. Serialisation is
// deterministic (fixed field order, exact float
// round-trip) and deserialise is strict and
// transactional.
//
// Caliber, in plain fields: applied=false
// everywhere. Nothing here opens a headset, starts
// a session or tracks a pose; start_session is
// refused by name. Header-only; real-window panel
// rendering, real headset and real tracking
// NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::xr70 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealHeadsetVerified = false;
inline constexpr bool kRealTrackingVerified = false;
inline constexpr std::size_t kMaxIdLength = 64;
// The frame-rate gate: only these refresh rates.
inline constexpr int kSupportedRefreshHz[] = {72, 90, 120};
inline constexpr float kMinIpdMm = 50.0f;
inline constexpr float kMaxIpdMm = 80.0f;
inline constexpr float kMinFovDeg = 80.0f;
inline constexpr float kMaxFovDeg = 140.0f;
inline constexpr int kMinEyePx = 640;
inline constexpr int kMaxEyePx = 4096;
inline constexpr float kMinRenderScale = 0.5f;
inline constexpr float kMaxRenderScale = 2.0f;
inline constexpr float kMaxSmoothSpeedMps = 6.0f;
inline constexpr float kMaxSmoothTurnDegPerSec = 180.0f;
inline constexpr float kMinGuardianRadiusM = 0.5f;
inline constexpr float kMaxGuardianRadiusM = 10.0f;

enum class VignetteMode { Off, OnMove, Always };
enum class LocomotionMode { Teleport, Smooth, RoomScaleOnly };
enum class TurnMode { None, Snap, Smooth };
enum class FoveatedLevel { Off, Low, Medium, High };

inline const char* vignette_mode_name(VignetteMode mode) {
  switch (mode) {
    case VignetteMode::Off: return "off";
    case VignetteMode::OnMove: return "on_move";
    case VignetteMode::Always: return "always";
  }
  return "unknown";
}
inline const char* locomotion_mode_name(LocomotionMode mode) {
  switch (mode) {
    case LocomotionMode::Teleport: return "teleport";
    case LocomotionMode::Smooth: return "smooth";
    case LocomotionMode::RoomScaleOnly: return "room_scale_only";
  }
  return "unknown";
}
inline const char* turn_mode_name(TurnMode mode) {
  switch (mode) {
    case TurnMode::None: return "none";
    case TurnMode::Snap: return "snap";
    case TurnMode::Smooth: return "smooth";
  }
  return "unknown";
}
inline const char* foveated_level_name(FoveatedLevel level) {
  switch (level) {
    case FoveatedLevel::Off: return "off";
    case FoveatedLevel::Low: return "low";
    case FoveatedLevel::Medium: return "medium";
    case FoveatedLevel::High: return "high";
  }
  return "unknown";
}
inline bool refresh_supported(int refresh_hz) {
  for (int supported : kSupportedRefreshHz)
    if (refresh_hz == supported) return true;
  return false;
}
inline bool snap_angle_allowed(float angle_deg) {
  return angle_deg == 15.0f || angle_deg == 30.0f ||
         angle_deg == 45.0f || angle_deg == 90.0f;
}

struct ComfortSettings {
  VignetteMode vignette_mode = VignetteMode::OnMove;
  // 0.05..1 unless vignette is off (then exactly 0).
  float vignette_strength = 0.6f;
  // Inner clear radius as a fraction of the view,
  // 0.2..0.95 unless vignette is off (then exactly 0).
  float vignette_inner_radius = 0.55f;
  LocomotionMode locomotion = LocomotionMode::Teleport;
  // Smooth locomotion only, 0.1..6 m/s; else exactly 0.
  float smooth_speed_mps = 0.0f;
  TurnMode turn_mode = TurnMode::Snap;
  // Snap only, one of 15/30/45/90; else exactly 0.
  float snap_angle_deg = 30.0f;
  // Smooth turn only, 15..180 deg/s; else exactly 0.
  float smooth_turn_deg_per_sec = 0.0f;
  bool seated = false;
  // Authored eye height for seated / standing reset.
  float eye_height_m = 1.6f;
  bool operator==(const ComfortSettings& o) const {
    return vignette_mode == o.vignette_mode &&
           vignette_strength == o.vignette_strength &&
           vignette_inner_radius == o.vignette_inner_radius &&
           locomotion == o.locomotion &&
           smooth_speed_mps == o.smooth_speed_mps &&
           turn_mode == o.turn_mode &&
           snap_angle_deg == o.snap_angle_deg &&
           smooth_turn_deg_per_sec ==
               o.smooth_turn_deg_per_sec &&
           seated == o.seated && eye_height_m == o.eye_height_m;
  }
};

struct DisplaySettings {
  // Frame-rate gate: 72, 90 or 120 only.
  int refresh_hz = 90;
  // Authored worst-case frame time; must fit inside
  // the frame budget 1000/refresh_hz milliseconds.
  float frame_time_ms = 9.0f;
  float render_scale = 1.0f;
  // Interpupillary distance, millimetres.
  float ipd_mm = 64.0f;
  float fov_deg = 100.0f;
  int per_eye_width_px = 1832;
  int per_eye_height_px = 1920;
  bool reprojection_allowed = true;
  bool operator==(const DisplaySettings& o) const {
    return refresh_hz == o.refresh_hz &&
           frame_time_ms == o.frame_time_ms &&
           render_scale == o.render_scale && ipd_mm == o.ipd_mm &&
           fov_deg == o.fov_deg &&
           per_eye_width_px == o.per_eye_width_px &&
           per_eye_height_px == o.per_eye_height_px &&
           reprojection_allowed == o.reprojection_allowed;
  }
};

// Foveated rendering parameters. Off means every
// numeric field is exactly 0; on means the inner
// (full-rate) radius sits inside the outer radius,
// both within half the field of view.
struct FoveationSettings {
  FoveatedLevel level = FoveatedLevel::Medium;
  float inner_radius_deg = 12.0f;
  float outer_radius_deg = 32.0f;
  // Shading density at the periphery, 0.05..1.
  float peripheral_density = 0.35f;
  bool eye_tracked = true;
  bool operator==(const FoveationSettings& o) const {
    return level == o.level &&
           inner_radius_deg == o.inner_radius_deg &&
           outer_radius_deg == o.outer_radius_deg &&
           peripheral_density == o.peripheral_density &&
           eye_tracked == o.eye_tracked;
  }
};

struct GuardianSettings {
  bool enabled = true;
  // Play-area radius; 0.5..10 m when enabled,
  // exactly 0 when disabled.
  float radius_m = 1.8f;
  // Warning distance before the boundary, metres;
  // below the radius when enabled, 0 when disabled.
  float warning_distance_m = 0.3f;
  bool operator==(const GuardianSettings& o) const {
    return enabled == o.enabled && radius_m == o.radius_m &&
           warning_distance_m == o.warning_distance_m;
  }
};

struct XrPanel {
  ComfortSettings comfort;
  DisplaySettings display;
  FoveationSettings foveation;
  GuardianSettings guardian;
  // Plain caliber: authoring data only, never
  // applied to a headset by this layer.
  bool applied = false;
  bool operator==(const XrPanel& o) const {
    return comfort == o.comfort && display == o.display &&
           foveation == o.foveation && guardian == o.guardian &&
           applied == o.applied;
  }
};

inline XrPanel default_panel() { return XrPanel{}; }

inline float frame_budget_ms(const DisplaySettings& display) {
  return 1000.0f / static_cast<float>(display.refresh_hz);
}
inline float frame_headroom_ms(const DisplaySettings& display) {
  return frame_budget_ms(display) - display.frame_time_ms;
}
inline float pixels_per_degree(const DisplaySettings& display) {
  return static_cast<float>(display.per_eye_width_px) *
         display.render_scale / display.fov_deg;
}
inline std::uint64_t total_eye_pixels(
    const DisplaySettings& display) {
  const float scale = display.render_scale;
  const std::uint64_t width = static_cast<std::uint64_t>(
      static_cast<float>(display.per_eye_width_px) * scale);
  const std::uint64_t height = static_cast<std::uint64_t>(
      static_cast<float>(display.per_eye_height_px) * scale);
  return 2 * width * height;
}

namespace detail {
inline std::string fmt(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%g",
                static_cast<double>(value));
  return buf;
}
inline std::string range_error(const std::string& where,
                               const char* name, float value,
                               float lo, float hi) {
  const bool bad = !std::isfinite(value) || value < lo ||
                   value > hi;
  if (!bad) return "";
  return std::string("XrFieldOutOfRange:") + where + ":" + name +
         "=" + fmt(value) + ":range=" + fmt(lo) + ".." +
         fmt(hi);
}
}  // namespace detail

inline std::string validate_comfort(
    const ComfortSettings& comfort) {
  std::string err;
  if (comfort.vignette_mode == VignetteMode::Off) {
    if (comfort.vignette_strength != 0.0f ||
        comfort.vignette_inner_radius != 0.0f)
      return "XrVignetteParamsWhileOff:vignette_mode=off"
             ":vignette_strength=" +
             detail::fmt(comfort.vignette_strength) +
             ":vignette_inner_radius=" +
             detail::fmt(comfort.vignette_inner_radius);
  } else {
    if (!(err = detail::range_error("comfort",
                                    "vignette_strength",
                                    comfort.vignette_strength,
                                    0.05f, 1.0f))
             .empty())
      return err;
    if (!(err = detail::range_error(
              "comfort", "vignette_inner_radius",
              comfort.vignette_inner_radius, 0.2f, 0.95f))
             .empty())
      return err;
  }
  if (comfort.locomotion == LocomotionMode::Smooth) {
    if (!(err = detail::range_error("comfort", "smooth_speed_mps",
                                    comfort.smooth_speed_mps,
                                    0.1f, kMaxSmoothSpeedMps))
             .empty())
      return err;
  } else if (comfort.smooth_speed_mps != 0.0f) {
    return "XrSmoothSpeedWithoutSmoothLocomotion:locomotion=" +
           std::string(locomotion_mode_name(comfort.locomotion)) +
           ":smooth_speed_mps=" +
           detail::fmt(comfort.smooth_speed_mps);
  }
  if (comfort.turn_mode == TurnMode::Snap) {
    if (!snap_angle_allowed(comfort.snap_angle_deg))
      return "XrSnapAngleNotAllowed:snap_angle_deg=" +
             detail::fmt(comfort.snap_angle_deg) +
             ":allowed=15,30,45,90";
    if (comfort.smooth_turn_deg_per_sec != 0.0f)
      return "XrSmoothTurnRateWithSnapTurn"
             ":smooth_turn_deg_per_sec=" +
             detail::fmt(comfort.smooth_turn_deg_per_sec);
  } else if (comfort.turn_mode == TurnMode::Smooth) {
    if (comfort.snap_angle_deg != 0.0f)
      return "XrSnapAngleWithSmoothTurn:snap_angle_deg=" +
             detail::fmt(comfort.snap_angle_deg);
    if (!(err = detail::range_error(
              "comfort", "smooth_turn_deg_per_sec",
              comfort.smooth_turn_deg_per_sec, 15.0f,
              kMaxSmoothTurnDegPerSec))
             .empty())
      return err;
  } else {
    if (comfort.snap_angle_deg != 0.0f ||
        comfort.smooth_turn_deg_per_sec != 0.0f)
      return "XrTurnParamsWithoutTurnMode:turn_mode=none"
             ":snap_angle_deg=" +
             detail::fmt(comfort.snap_angle_deg) +
             ":smooth_turn_deg_per_sec=" +
             detail::fmt(comfort.smooth_turn_deg_per_sec);
  }
  if (!(err = detail::range_error("comfort", "eye_height_m",
                                  comfort.eye_height_m, 0.5f,
                                  2.2f))
           .empty())
    return err;
  if (comfort.seated &&
      comfort.locomotion == LocomotionMode::RoomScaleOnly)
    return "XrSeatedWithRoomScaleLocomotion:seated=true"
           ":locomotion=room_scale_only";
  if (comfort.seated && comfort.eye_height_m > 1.5f)
    return "XrSeatedEyeHeightTooHigh:seated=true"
           ":eye_height_m=" + detail::fmt(comfort.eye_height_m) +
           ":expected<=1.5";
  return "";
}

inline std::string validate_display(
    const DisplaySettings& display) {
  if (!refresh_supported(display.refresh_hz))
    return "XrRefreshRateNotSupported:refresh_hz=" +
           std::to_string(display.refresh_hz) +
           ":supported=72,90,120";
  std::string err;
  if (!(err = detail::range_error("display", "frame_time_ms",
                                  display.frame_time_ms, 0.1f,
                                  100.0f))
           .empty())
    return err;
  const float budget = frame_budget_ms(display);
  if (display.frame_time_ms > budget)
    return "XrFrameBudgetExceeded:refresh_hz=" +
           std::to_string(display.refresh_hz) +
           ":frame_time_ms=" + detail::fmt(display.frame_time_ms) +
           ":budget_ms=" + detail::fmt(budget);
  if (!(err = detail::range_error("display", "render_scale",
                                  display.render_scale,
                                  kMinRenderScale,
                                  kMaxRenderScale))
           .empty())
    return err;
  if (!(err = detail::range_error("display", "ipd_mm",
                                  display.ipd_mm, kMinIpdMm,
                                  kMaxIpdMm))
           .empty())
    return err;
  if (!(err = detail::range_error("display", "fov_deg",
                                  display.fov_deg, kMinFovDeg,
                                  kMaxFovDeg))
           .empty())
    return err;
  if (display.per_eye_width_px < kMinEyePx ||
      display.per_eye_width_px > kMaxEyePx)
    return "XrFieldOutOfRange:display:per_eye_width_px=" +
           std::to_string(display.per_eye_width_px) + ":range=" +
           std::to_string(kMinEyePx) + ".." +
           std::to_string(kMaxEyePx);
  if (display.per_eye_height_px < kMinEyePx ||
      display.per_eye_height_px > kMaxEyePx)
    return "XrFieldOutOfRange:display:per_eye_height_px=" +
           std::to_string(display.per_eye_height_px) + ":range=" +
           std::to_string(kMinEyePx) + ".." +
           std::to_string(kMaxEyePx);
  return "";
}

inline std::string validate_foveation(
    const DisplaySettings& display,
    const FoveationSettings& foveation) {
  if (foveation.level == FoveatedLevel::Off) {
    if (foveation.inner_radius_deg != 0.0f ||
        foveation.outer_radius_deg != 0.0f ||
        foveation.peripheral_density != 0.0f)
      return "XrFoveationParamsWhileOff:level=off"
             ":inner_radius_deg=" +
             detail::fmt(foveation.inner_radius_deg) +
             ":outer_radius_deg=" +
             detail::fmt(foveation.outer_radius_deg) +
             ":peripheral_density=" +
             detail::fmt(foveation.peripheral_density);
    if (foveation.eye_tracked)
      return "XrEyeTrackedFoveationWhileOff:level=off"
             ":eye_tracked=true";
    return "";
  }
  std::string err;
  const float half_fov = display.fov_deg * 0.5f;
  if (!(err = detail::range_error("foveation",
                                  "inner_radius_deg",
                                  foveation.inner_radius_deg,
                                  1.0f, half_fov))
           .empty())
    return err;
  if (!(err = detail::range_error("foveation",
                                  "outer_radius_deg",
                                  foveation.outer_radius_deg,
                                  1.0f, half_fov))
           .empty())
    return err;
  if (foveation.inner_radius_deg >= foveation.outer_radius_deg)
    return "XrFoveationRadiiInverted:inner_radius_deg=" +
           detail::fmt(foveation.inner_radius_deg) +
           ":outer_radius_deg=" +
           detail::fmt(foveation.outer_radius_deg);
  if (!(err = detail::range_error("foveation",
                                  "peripheral_density",
                                  foveation.peripheral_density,
                                  0.05f, 1.0f))
           .empty())
    return err;
  // Stronger levels must actually shade less at the
  // periphery than weaker ones claim to.
  const float density_cap =
      foveation.level == FoveatedLevel::Low
          ? 0.75f
          : (foveation.level == FoveatedLevel::Medium ? 0.5f
                                                      : 0.3f);
  if (foveation.peripheral_density > density_cap)
    return "XrFoveationDensityAboveLevelCap:level=" +
           std::string(foveated_level_name(foveation.level)) +
           ":peripheral_density=" +
           detail::fmt(foveation.peripheral_density) +
           ":cap=" + detail::fmt(density_cap);
  return "";
}

inline std::string validate_guardian(
    const GuardianSettings& guardian) {
  if (!guardian.enabled) {
    if (guardian.radius_m != 0.0f ||
        guardian.warning_distance_m != 0.0f)
      return "XrGuardianParamsWhileDisabled:enabled=false"
             ":radius_m=" + detail::fmt(guardian.radius_m) +
             ":warning_distance_m=" +
             detail::fmt(guardian.warning_distance_m);
    return "";
  }
  std::string err;
  if (!(err = detail::range_error("guardian", "radius_m",
                                  guardian.radius_m,
                                  kMinGuardianRadiusM,
                                  kMaxGuardianRadiusM))
           .empty())
    return err;
  if (!(err = detail::range_error("guardian",
                                  "warning_distance_m",
                                  guardian.warning_distance_m,
                                  0.05f, guardian.radius_m))
           .empty())
    return err;
  if (guardian.warning_distance_m >= guardian.radius_m)
    return "XrGuardianWarningBeyondRadius:radius_m=" +
           detail::fmt(guardian.radius_m) +
           ":warning_distance_m=" +
           detail::fmt(guardian.warning_distance_m);
  return "";
}

inline std::string validate_panel(const XrPanel& panel) {
  if (panel.applied)
    return "XrAppliedInDataLayer:applied=true:expected=false";
  std::string err = validate_comfort(panel.comfort);
  if (!err.empty()) return err;
  err = validate_display(panel.display);
  if (!err.empty()) return err;
  err = validate_foveation(panel.display, panel.foveation);
  if (!err.empty()) return err;
  err = validate_guardian(panel.guardian);
  if (!err.empty()) return err;
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_comfort(XrPanel* panel,
                               const ComfortSettings& comfort) {
  XrPanel next = *panel;
  next.comfort = comfort;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_display(XrPanel* panel,
                               const DisplaySettings& display) {
  XrPanel next = *panel;
  next.display = display;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_foveation(
    XrPanel* panel, const FoveationSettings& foveation) {
  XrPanel next = *panel;
  next.foveation = foveation;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_guardian(XrPanel* panel,
                                const GuardianSettings& guardian) {
  XrPanel next = *panel;
  next.guardian = guardian;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

struct XrReport {
  std::string error;
  int refresh_hz = 0;
  float frame_budget_ms = 0.0f;
  float frame_headroom_ms = 0.0f;
  float ipd_mm = 0.0f;
  float pixels_per_degree = 0.0f;
  std::uint64_t total_eye_pixels = 0;
  bool vignette_active = false;
  bool foveation_active = false;
  // Report only: nothing is applied to a headset.
  bool applied = false;
  bool ok() const { return error.empty(); }
};

inline XrReport report_xr(const XrPanel& panel) {
  XrReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.refresh_hz = panel.display.refresh_hz;
  report.frame_budget_ms = frame_budget_ms(panel.display);
  report.frame_headroom_ms = frame_headroom_ms(panel.display);
  report.ipd_mm = panel.display.ipd_mm;
  report.pixels_per_degree = pixels_per_degree(panel.display);
  report.total_eye_pixels = total_eye_pixels(panel.display);
  report.vignette_active =
      panel.comfort.vignette_mode != VignetteMode::Off;
  report.foveation_active =
      panel.foveation.level != FoveatedLevel::Off;
  return report;
}

// Starting a real XR session is outside the data
// layer and is refused by name.
inline std::string start_session(const XrPanel& panel) {
  return "XrSessionRefused:applied=" +
         std::string(panel.applied ? "true" : "false") +
         ":refresh_hz=" +
         std::to_string(panel.display.refresh_hz) +
         ":ipd_mm=" + detail::fmt(panel.display.ipd_mm) +
         ":real_headset=NOT_VERIFIED"
         ":real_tracking=NOT_VERIFIED";
}

inline std::string describe_panel(const XrPanel& panel) {
  const XrReport report = report_xr(panel);
  return "XrPanel refresh_hz=" +
         std::to_string(panel.display.refresh_hz) +
         " budget_ms=" + detail::fmt(report.frame_budget_ms) +
         " headroom_ms=" + detail::fmt(report.frame_headroom_ms) +
         " ipd_mm=" + detail::fmt(panel.display.ipd_mm) +
         " locomotion=" +
         locomotion_mode_name(panel.comfort.locomotion) +
         " turn=" + turn_mode_name(panel.comfort.turn_mode) +
         " vignette=" +
         vignette_mode_name(panel.comfort.vignette_mode) +
         " foveation=" +
         foveated_level_name(panel.foveation.level) +
         " applied=false"
         " real_window=NOT_VERIFIED"
         " real_headset=NOT_VERIFIED"
         " real_tracking=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, fields in fixed order, floats with
// %.9g so a float round-trips exactly. Same panel
// always serializes to the same bytes; deserialize
// is strict about structure and transactional on
// the target panel.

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
  if (errno != 0 || end == text.c_str() || *end != '\0' ||
      !std::isfinite(parsed))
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
inline bool vignette_mode_from(const std::string& name,
                               VignetteMode* out) {
  if (name == "off") *out = VignetteMode::Off;
  else if (name == "on_move") *out = VignetteMode::OnMove;
  else if (name == "always") *out = VignetteMode::Always;
  else return false;
  return true;
}
inline bool locomotion_mode_from(const std::string& name,
                                 LocomotionMode* out) {
  if (name == "teleport") *out = LocomotionMode::Teleport;
  else if (name == "smooth") *out = LocomotionMode::Smooth;
  else if (name == "room_scale_only")
    *out = LocomotionMode::RoomScaleOnly;
  else return false;
  return true;
}
inline bool turn_mode_from(const std::string& name,
                           TurnMode* out) {
  if (name == "none") *out = TurnMode::None;
  else if (name == "snap") *out = TurnMode::Snap;
  else if (name == "smooth") *out = TurnMode::Smooth;
  else return false;
  return true;
}
inline bool foveated_level_from(const std::string& name,
                                FoveatedLevel* out) {
  if (name == "off") *out = FoveatedLevel::Off;
  else if (name == "low") *out = FoveatedLevel::Low;
  else if (name == "medium") *out = FoveatedLevel::Medium;
  else if (name == "high") *out = FoveatedLevel::High;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool applied = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(const XrPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  const ComfortSettings& comfort = panel.comfort;
  const DisplaySettings& display = panel.display;
  const FoveationSettings& foveation = panel.foveation;
  const GuardianSettings& guardian = panel.guardian;
  out += "xr70-panel v1\n";
  out += "applied=false\n";
  out += "comfort vignette_mode=" +
         std::string(vignette_mode_name(comfort.vignette_mode)) +
         " vignette_strength=" +
         detail::fmt_f32(comfort.vignette_strength) +
         " vignette_inner_radius=" +
         detail::fmt_f32(comfort.vignette_inner_radius) +
         " locomotion=" +
         locomotion_mode_name(comfort.locomotion) +
         " smooth_speed_mps=" +
         detail::fmt_f32(comfort.smooth_speed_mps) +
         " turn_mode=" + turn_mode_name(comfort.turn_mode) +
         " snap_angle_deg=" +
         detail::fmt_f32(comfort.snap_angle_deg) +
         " smooth_turn_deg_per_sec=" +
         detail::fmt_f32(comfort.smooth_turn_deg_per_sec) +
         " seated=" +
         std::string(detail::bool_text(comfort.seated)) +
         " eye_height_m=" + detail::fmt_f32(comfort.eye_height_m) +
         "\n";
  out += "display refresh_hz=" +
         std::to_string(display.refresh_hz) +
         " frame_time_ms=" + detail::fmt_f32(display.frame_time_ms) +
         " render_scale=" + detail::fmt_f32(display.render_scale) +
         " ipd_mm=" + detail::fmt_f32(display.ipd_mm) +
         " fov_deg=" + detail::fmt_f32(display.fov_deg) +
         " per_eye_width_px=" +
         std::to_string(display.per_eye_width_px) +
         " per_eye_height_px=" +
         std::to_string(display.per_eye_height_px) +
         " reprojection_allowed=" +
         std::string(
             detail::bool_text(display.reprojection_allowed)) +
         "\n";
  out += "foveation level=" +
         std::string(foveated_level_name(foveation.level)) +
         " inner_radius_deg=" +
         detail::fmt_f32(foveation.inner_radius_deg) +
         " outer_radius_deg=" +
         detail::fmt_f32(foveation.outer_radius_deg) +
         " peripheral_density=" +
         detail::fmt_f32(foveation.peripheral_density) +
         " eye_tracked=" +
         std::string(detail::bool_text(foveation.eye_tracked)) +
         "\n";
  out += "guardian enabled=" +
         std::string(detail::bool_text(guardian.enabled)) +
         " radius_m=" + detail::fmt_f32(guardian.radius_m) +
         " warning_distance_m=" +
         detail::fmt_f32(guardian.warning_distance_m) + "\n";
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     XrPanel* panel) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("XrDeserializeInvalid:line=") +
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
  if (lines.size() < 2 || lines[0] != "xr70-panel v1")
    return "XrDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "applied=false")
    return "XrDeserializeInvalid:line=2:reason="
           "applied_not_false";
  cursor = 2;
  XrPanel next;
  std::vector<std::string> fields;
  std::string value;
  std::int64_t i64 = 0;
  const auto float_field = [&fields, &value](std::size_t index,
                                             const char* key,
                                             float* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::parse_f32(value, out);
  };
  const auto bool_field = [&fields, &value](std::size_t index,
                                            const char* key,
                                            bool* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::parse_bool(value, out);
  };
  const auto int_field = [&fields, &value, &i64](
                             std::size_t index, const char* key,
                             int* out) {
    if (!detail::field_value(fields, index, key, &value) ||
        !detail::parse_i64(value, &i64) ||
        i64 < -2147483648ll || i64 > 2147483647ll)
      return false;
    *out = static_cast<int>(i64);
    return true;
  };
  if (!next_fields("comfort", 10, &fields) ||
      !detail::field_value(fields, 1, "vignette_mode", &value) ||
      !detail::vignette_mode_from(
          value, &next.comfort.vignette_mode) ||
      !float_field(2, "vignette_strength",
                   &next.comfort.vignette_strength) ||
      !float_field(3, "vignette_inner_radius",
                   &next.comfort.vignette_inner_radius) ||
      !detail::field_value(fields, 4, "locomotion", &value) ||
      !detail::locomotion_mode_from(value,
                                    &next.comfort.locomotion) ||
      !float_field(5, "smooth_speed_mps",
                   &next.comfort.smooth_speed_mps) ||
      !detail::field_value(fields, 6, "turn_mode", &value) ||
      !detail::turn_mode_from(value, &next.comfort.turn_mode) ||
      !float_field(7, "snap_angle_deg",
                   &next.comfort.snap_angle_deg) ||
      !float_field(8, "smooth_turn_deg_per_sec",
                   &next.comfort.smooth_turn_deg_per_sec) ||
      !bool_field(9, "seated", &next.comfort.seated) ||
      !float_field(10, "eye_height_m",
                   &next.comfort.eye_height_m))
    return fail("comfort_line");
  if (!next_fields("display", 8, &fields) ||
      !int_field(1, "refresh_hz", &next.display.refresh_hz) ||
      !float_field(2, "frame_time_ms",
                   &next.display.frame_time_ms) ||
      !float_field(3, "render_scale",
                   &next.display.render_scale) ||
      !float_field(4, "ipd_mm", &next.display.ipd_mm) ||
      !float_field(5, "fov_deg", &next.display.fov_deg) ||
      !int_field(6, "per_eye_width_px",
                 &next.display.per_eye_width_px) ||
      !int_field(7, "per_eye_height_px",
                 &next.display.per_eye_height_px) ||
      !bool_field(8, "reprojection_allowed",
                  &next.display.reprojection_allowed))
    return fail("display_line");
  if (!next_fields("foveation", 5, &fields) ||
      !detail::field_value(fields, 1, "level", &value) ||
      !detail::foveated_level_from(value,
                                   &next.foveation.level) ||
      !float_field(2, "inner_radius_deg",
                   &next.foveation.inner_radius_deg) ||
      !float_field(3, "outer_radius_deg",
                   &next.foveation.outer_radius_deg) ||
      !float_field(4, "peripheral_density",
                   &next.foveation.peripheral_density) ||
      !bool_field(5, "eye_tracked",
                  &next.foveation.eye_tracked))
    return fail("foveation_line");
  if (!next_fields("guardian", 3, &fields) ||
      !bool_field(1, "enabled", &next.guardian.enabled) ||
      !float_field(2, "radius_m", &next.guardian.radius_m) ||
      !float_field(3, "warning_distance_m",
                   &next.guardian.warning_distance_m))
    return fail("guardian_line");
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::xr70
