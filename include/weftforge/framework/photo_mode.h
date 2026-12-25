#pragma once

// Shuttleforge photo-mode data layer (2026-12-25,
// clean-room; M9 capture manifest / M10 Timeline are the
// capture-authoring side, this is the in-game photo
// camera + filter + metadata side).
//
// Implemented: free-camera parameters with named range
// validation, focal-length <-> FOV conversion (36x24mm
// full-frame reference), thin-lens circle-of-confusion
// estimate for depth-of-field data, composition guides
// (rule-of-thirds lines, horizon/level angle, safe
// margins), a filter chain (exposure / contrast /
// saturation / colour temperature / vignette / seeded
// film grain) really applied to a CPU SoftImage, hide-UI
// state, and capture metadata emitted as manifest fields
// compatible in spirit with tools/m9_capture_manifest.py
// entries (index/time/size/sha256 stay the manifest's
// job; photo fields ride alongside).
//
// Scope honesty: filter math operates on sRGB bytes with
// a gamma-2.2 linearisation approximation -- a data-layer
// reference, NOT a colour-managed pipeline and NOT the
// GPU post chain. Depth of field is a CoC estimate only;
// no bokeh gather is implemented. No real camera, no
// RHI readback, real GPU NOT_VERIFIED. carrier 0/4,
// template 0/7, READY NONE unchanged.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>

#include "weftforge/core/math.h"
#include "weftforge/render/software_render.h"

namespace wf::photo {

enum class PhotoError {
  Ok,
  FocalOutOfRange,
  ApertureOutOfRange,
  FocusOutOfRange,
  ShutterOutOfRange,
  ExposureOutOfRange,
  AngleOutOfRange,
  FilterOutOfRange,
  BadImage,
};

inline const char* to_string(PhotoError e) {
  switch (e) {
    case PhotoError::Ok: return "Ok";
    case PhotoError::FocalOutOfRange: return "FocalOutOfRange";
    case PhotoError::ApertureOutOfRange: return "ApertureOutOfRange";
    case PhotoError::FocusOutOfRange: return "FocusOutOfRange";
    case PhotoError::ShutterOutOfRange: return "ShutterOutOfRange";
    case PhotoError::ExposureOutOfRange: return "ExposureOutOfRange";
    case PhotoError::AngleOutOfRange: return "AngleOutOfRange";
    case PhotoError::FilterOutOfRange: return "FilterOutOfRange";
    case PhotoError::BadImage: return "BadImage";
  }
  return "Unknown";
}

struct PhotoCamera {
  Vec3 position{0, 1.7f, 0};
  float yaw_deg = 0.0f;    // around Y, 0 = -Z forward
  float pitch_deg = 0.0f;  // + up, clamped by validation
  float roll_deg = 0.0f;   // dutch angle; level guide reads this
  float focal_mm = 35.0f;          // 12..200
  float aperture_f = 4.0f;         // f/1.2 .. f/16
  float focus_distance_m = 10.0f;  // 0.2 .. 1000
  float shutter_s = 1.0f / 250.0f; // 30s .. 1/8000 (data only)
  float exposure_comp_ev = 0.0f;   // -3 .. +3

  PhotoError validate() const {
    if (!std::isfinite(focal_mm) || focal_mm < 12.0f || focal_mm > 200.0f)
      return PhotoError::FocalOutOfRange;
    if (!std::isfinite(aperture_f) || aperture_f < 1.2f ||
        aperture_f > 16.0f)
      return PhotoError::ApertureOutOfRange;
    if (!std::isfinite(focus_distance_m) || focus_distance_m < 0.2f ||
        focus_distance_m > 1000.0f)
      return PhotoError::FocusOutOfRange;
    if (!std::isfinite(shutter_s) || shutter_s < 1.0f / 8000.0f ||
        shutter_s > 30.0f)
      return PhotoError::ShutterOutOfRange;
    if (!std::isfinite(exposure_comp_ev) || exposure_comp_ev < -3.0f ||
        exposure_comp_ev > 3.0f)
      return PhotoError::ExposureOutOfRange;
    if (!std::isfinite(yaw_deg) || !std::isfinite(pitch_deg) ||
        !std::isfinite(roll_deg) || pitch_deg < -89.0f ||
        pitch_deg > 89.0f || roll_deg < -45.0f || roll_deg > 45.0f)
      return PhotoError::AngleOutOfRange;
    return PhotoError::Ok;
  }

  // Full-frame 36x24mm reference.
  float horizontal_fov_deg() const {
    return 2.0f * std::atan(18.0f / focal_mm) * 57.2957795f;
  }
  float vertical_fov_deg() const {
    return 2.0f * std::atan(12.0f / focal_mm) * 57.2957795f;
  }
  // Forward direction from yaw/pitch (roll does not move it).
  Vec3 forward() const {
    const float yaw = yaw_deg * 0.0174532925f;
    const float pitch = pitch_deg * 0.0174532925f;
    return {std::sin(yaw) * std::cos(pitch), std::sin(pitch),
            -std::cos(yaw) * std::cos(pitch)};
  }
  // Thin-lens circle of confusion diameter on sensor (mm)
  // for an object at depth_m. Estimate for DoF data /
  // future bokeh radius; no gather pass exists.
  float circle_of_confusion_mm(float depth_m) const {
    if (!(depth_m > 0.0f) || !std::isfinite(depth_m)) return 0.0f;
    const float f = focal_mm;
    const float s = focus_distance_m * 1000.0f;  // mm
    const float d = depth_m * 1000.0f;
    if (d <= f) return 0.0f;
    const float coc =
        (f * f / (aperture_f * (s - f))) * std::fabs(d - s) / d;
    return coc;
  }
};

// ---- composition guides (normalised image space) ----------------------
struct CompositionGuides {
  // Rule-of-thirds lines at 1/3 and 2/3 both axes.
  float thirds_x[2] = {1.0f / 3.0f, 2.0f / 3.0f};
  float thirds_y[2] = {1.0f / 3.0f, 2.0f / 3.0f};
  float safe_margin = 0.05f;  // title-safe inset fraction
  // Horizon tilt in image space equals camera roll;
  // level indicator is "level" within tolerance.
  float horizon_tilt_deg = 0.0f;
  bool level = true;
};

inline CompositionGuides guides_for(const PhotoCamera& cam,
                                    float level_tolerance_deg = 0.5f) {
  CompositionGuides g;
  g.horizon_tilt_deg = cam.roll_deg;
  g.level = std::fabs(cam.roll_deg) <= level_tolerance_deg;
  return g;
}

// ---- filter chain ------------------------------------------------------
struct FilterChain {
  float exposure_ev = 0.0f;    // -3..+3, linear gain 2^ev
  float contrast = 1.0f;       // 0.5..1.8 around mid grey
  float saturation = 1.0f;     // 0..2, 0 = monochrome
  float temperature_k = 6500.0f;  // 2500 warm .. 10000 cool
  float vignette = 0.0f;       // 0..1 corner darkening
  float grain = 0.0f;          // 0..1 seeded film grain amount
  std::uint64_t grain_seed = 1;

  PhotoError validate() const {
    auto bad = [](float v, float lo, float hi) {
      return !std::isfinite(v) || v < lo || v > hi;
    };
    if (bad(exposure_ev, -3, 3) || bad(contrast, 0.5f, 1.8f) ||
        bad(saturation, 0, 2) || bad(temperature_k, 2500, 10000) ||
        bad(vignette, 0, 1) || bad(grain, 0, 1))
      return PhotoError::FilterOutOfRange;
    return PhotoError::Ok;
  }
  bool is_identity() const {
    return exposure_ev == 0 && contrast == 1 && saturation == 1 &&
           temperature_k == 6500.0f && vignette == 0 && grain == 0;
  }
};

inline FilterChain preset_original() { return FilterChain{}; }
inline FilterChain preset_warm_sun() {
  FilterChain f;
  f.exposure_ev = 0.25f;
  f.contrast = 1.08f;
  f.saturation = 1.25f;
  f.temperature_k = 4800.0f;  // warmer than neutral
  f.vignette = 0.25f;
  return f;
}
inline FilterChain preset_film() {
  FilterChain f;
  f.exposure_ev = -0.1f;
  f.contrast = 1.18f;
  f.saturation = 0.72f;
  f.temperature_k = 5800.0f;
  f.vignette = 0.55f;
  f.grain = 0.35f;
  f.grain_seed = 20261225ull;
  return f;
}

namespace detail {
inline float srgb_to_lin(float c) { return std::pow(c, 2.2f); }
inline float lin_to_srgb(float c) {
  return std::pow(std::clamp(c, 0.0f, 1.0f), 1.0f / 2.2f);
}
// Deterministic per-pixel grain in [-1, 1).
inline float grain_noise(int x, int y, std::uint64_t seed) {
  std::uint64_t h = seed ^ (std::uint64_t(std::uint32_t(x)) << 32) ^
                    std::uint32_t(y);
  h ^= h >> 33; h *= 0xff51afd7ed558ccdull;
  h ^= h >> 33; h *= 0xc4ceb9fe1a85ec53ull;
  h ^= h >> 33;
  return static_cast<float>(h >> 40) / 8388608.0f - 1.0f;
}
}  // namespace detail

// Apply the chain in place to an sRGB SoftImage.
// Order: exposure (linear) -> temperature gains (linear,
// approx: warm boosts R / cuts B, cool the reverse,
// neutral 6500K = identity) -> contrast+saturation
// (sRGB space) -> vignette -> grain. Deterministic for a
// given seed; identity chain leaves bytes untouched.
inline PhotoError apply_filter(render::SoftImage& img,
                               const FilterChain& f) {
  if (f.validate() != PhotoError::Ok) return PhotoError::FilterOutOfRange;
  if (img.width <= 0 || img.height <= 0 ||
      img.rgb.size() !=
          static_cast<std::size_t>(img.width) * img.height * 3)
    return PhotoError::BadImage;
  if (f.is_identity()) return PhotoError::Ok;
  const float gain = std::pow(2.0f, f.exposure_ev);
  // Temperature: t in [-1, 1], negative = warm.
  const float t = std::clamp((f.temperature_k - 6500.0f) / 3500.0f,
                             -1.0f, 1.0f);
  const float gain_r = gain * (1.0f - 0.18f * t);
  const float gain_g = gain * (1.0f - 0.04f * t);
  const float gain_b = gain * (1.0f + 0.22f * t);
  const float cx = (img.width - 1) * 0.5f;
  const float cy = (img.height - 1) * 0.5f;
  const float max_r2 = cx * cx + cy * cy;
  for (int y = 0; y < img.height; ++y) {
    for (int x = 0; x < img.width; ++x) {
      const std::size_t i =
          (static_cast<std::size_t>(y) * img.width + x) * 3;
      float c[3];
      const float gains[3] = {gain_r, gain_g, gain_b};
      for (int k = 0; k < 3; ++k) {
        const float lin =
            detail::srgb_to_lin(img.rgb[i + k] / 255.0f) * gains[k];
        c[k] = detail::lin_to_srgb(lin);
        c[k] = std::clamp((c[k] - 0.5f) * f.contrast + 0.5f, 0.0f, 1.0f);
      }
      const float luma = 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
      for (int k = 0; k < 3; ++k)
        c[k] = std::clamp(luma + (c[k] - luma) * f.saturation, 0.0f, 1.0f);
      if (f.vignette > 0.0f && max_r2 > 0.0f) {
        const float dx = x - cx, dy = y - cy;
        const float r2 = (dx * dx + dy * dy) / max_r2;  // 0 centre..1 corner
        const float v = 1.0f - f.vignette * 0.75f * r2 * r2;
        for (int k = 0; k < 3; ++k) c[k] *= v;
      }
      if (f.grain > 0.0f) {
        const float n =
            detail::grain_noise(x, y, f.grain_seed) * f.grain * 0.12f;
        for (int k = 0; k < 3; ++k)
          c[k] = std::clamp(c[k] + n, 0.0f, 1.0f);
      }
      for (int k = 0; k < 3; ++k)
        img.rgb[i + k] = static_cast<std::uint8_t>(
            std::lround(std::clamp(c[k], 0.0f, 1.0f) * 255.0f));
    }
  }
  return PhotoError::Ok;
}

// ---- mode state + capture metadata ------------------------------------
struct PhotoModeState {
  bool active = false;
  bool hide_ui = true;  // photo mode hides HUD by default
  PhotoCamera camera;
  FilterChain filter;
  std::string filter_name = "original";
};

struct PhotoMetadata {
  std::string captured_at;     // ISO-ish string, caller clock
  int game_day = 1;
  float game_hour = 12.0f;
  Vec3 position{0, 0, 0};
  std::string weather;         // e.g. "clear", caller vocabulary
  std::string engine_version;
  std::string filter_name = "original";
  PhotoCamera camera;

  // Flat string fields to ride alongside an M9 manifest
  // frame entry (which keeps index/time_s/size/sha256).
  std::map<std::string, std::string> manifest_fields() const {
    auto num = [](double v, int prec) {
      char buf[64];
      std::snprintf(buf, sizeof(buf), "%.*f", prec, v);
      return std::string(buf);
    };
    std::map<std::string, std::string> m;
    m["photo_captured_at"] = captured_at;
    m["photo_game_day"] = std::to_string(game_day);
    m["photo_game_hour"] = num(game_hour, 3);
    m["photo_position"] = num(position.x, 3) + "," + num(position.y, 3) +
                          "," + num(position.z, 3);
    m["photo_weather"] = weather;
    m["photo_engine_version"] = engine_version;
    m["photo_filter"] = filter_name;
    m["photo_focal_mm"] = num(camera.focal_mm, 1);
    m["photo_aperture_f"] = num(camera.aperture_f, 2);
    m["photo_focus_distance_m"] = num(camera.focus_distance_m, 2);
    m["photo_shutter_s"] = num(camera.shutter_s, 6);
    m["photo_exposure_comp_ev"] = num(camera.exposure_comp_ev, 2);
    m["photo_yaw_deg"] = num(camera.yaw_deg, 2);
    m["photo_pitch_deg"] = num(camera.pitch_deg, 2);
    m["photo_roll_deg"] = num(camera.roll_deg, 2);
    return m;
  }
};

}  // namespace wf::photo
