#pragma once

// Shuttleforge spatial audio deepening, CPU reference /
// data layer (2026-12-25). Builds on framework/audio.h
// (bus/voice mixer, inverse-distance attenuation, equal-
// power pan) and framework/audio_node_graph.h (offline
// procedural sources); neither is modified.
//
// What lands here: listener/source poses, four distance
// attenuation models, azimuth/elevation, Doppler ratio +
// offline resample, cone directivity, a procedural HRTF
// *approximation* (Woodworth ITD + analytic ILD/lowpass
// shadowing -- NOT measured HRTF data, no dataset), caller-
// supplied occlusion fraction/transmission mapped to gain
// + lowpass cutoff with click-free parameter smoothing,
// Sabine RT60 estimation, first-order image-source early
// reflections, a Schroeder comb/allpass reverb processor,
// artistic environment presets, and a stateful spatial
// voice processor rendering mono -> interleaved stereo
// offline.
//
// Scope honesty: offline deterministic rendering only.
// No real-time device callback, no scene raycast (the
// occlusion fraction is supplied by the caller), no
// measured HRTF, real audio device output NOT_VERIFIED.
// D6-DEV boundary unchanged: this layer produces PCM the
// existing mixer/null backend (or a future registered
// backend) consumes; it opens no device.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/framework/audio.h"
#include "weftforge/framework/audio_node_graph.h"

namespace wf::framework {

inline constexpr float kSpeedOfSoundMps = 343.0f;
inline constexpr float kPiF = 3.14159265358979323846f;

struct AudioVec3 {
  float x = 0, y = 0, z = 0;
  AudioVec3 operator+(const AudioVec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
  AudioVec3 operator-(const AudioVec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
  AudioVec3 operator*(float s) const { return {x * s, y * s, z * s}; }
};
inline float audio_dot(const AudioVec3& a, const AudioVec3& b) {
  return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline AudioVec3 audio_cross(const AudioVec3& a, const AudioVec3& b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float audio_length(const AudioVec3& a) { return std::sqrt(audio_dot(a, a)); }
inline bool audio_finite(const AudioVec3& a) {
  return std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(a.z);
}
// Returns false (out untouched) for near-zero / non-finite.
inline bool audio_normalize(const AudioVec3& a, AudioVec3* out) {
  if (!audio_finite(a)) return false;
  const float len = audio_length(a);
  if (len < 1e-9f) return false;
  *out = a * (1.0f / len);
  return true;
}

struct ListenerPose {
  AudioVec3 position;
  AudioVec3 forward{0, 0, -1};
  AudioVec3 up{0, 1, 0};
  AudioVec3 velocity;  // m/s, for Doppler
};
struct SourcePose {
  AudioVec3 position;
  AudioVec3 forward{0, 0, -1};  // cone axis
  AudioVec3 velocity;           // m/s, for Doppler
};

// ---- Distance attenuation ---------------------------------------------
enum class AttenuationModel : std::uint32_t {
  InverseDistance = 0,  // amplitude ~ (min/d)^rolloff (physical 1/r)
  InverseSquare = 1,    // amplitude ~ (min/d)^(2*rolloff), steep/artistic
  Linear = 2,           // 1 at min -> 0 at max
  Logarithmic = 3,      // ln(max/d) / ln(max/min)
};
struct AttenuationParams {
  AttenuationModel model = AttenuationModel::InverseDistance;
  float min_distance_m = 1.0f;   // full gain inside
  float max_distance_m = 50.0f;  // silent at/beyond (all models)
  float rolloff = 1.0f;
};
inline Status validate_attenuation(const AttenuationParams& p) {
  if (!std::isfinite(p.min_distance_m) || !std::isfinite(p.max_distance_m) ||
      !std::isfinite(p.rolloff))
    return make_error(ErrorCode::InvalidArgument, "attenuation params non-finite");
  if (p.min_distance_m <= 0.0f)
    return make_error(ErrorCode::InvalidArgument, "attenuation min_distance_m <= 0");
  if (p.max_distance_m <= p.min_distance_m)
    return make_error(ErrorCode::InvalidArgument,
                      "attenuation max_distance_m <= min_distance_m");
  if (p.rolloff < 0.0f)
    return make_error(ErrorCode::InvalidArgument, "attenuation rolloff < 0");
  return ok_status();
}
// Precondition: validate_attenuation(p).ok(). Gain in [0,1].
inline float attenuation_gain(const AttenuationParams& p, float distance_m) {
  const float d = std::max(distance_m, 0.0f);
  if (d >= p.max_distance_m) return 0.0f;
  if (d <= p.min_distance_m) return 1.0f;
  float g = 0.0f;
  switch (p.model) {
    case AttenuationModel::InverseDistance:
      g = std::pow(p.min_distance_m / d, p.rolloff);
      break;
    case AttenuationModel::InverseSquare:
      g = std::pow(p.min_distance_m / d, 2.0f * p.rolloff);
      break;
    case AttenuationModel::Linear:
      g = std::pow(1.0f - (d - p.min_distance_m) /
                              (p.max_distance_m - p.min_distance_m),
                   p.rolloff);
      break;
    case AttenuationModel::Logarithmic:
      g = std::pow(std::log(p.max_distance_m / d) /
                       std::log(p.max_distance_m / p.min_distance_m),
                   p.rolloff);
      break;
  }
  return std::clamp(g, 0.0f, 1.0f);
}

// Equal-power stereo gains, pan in [-1,1] (clamped). Same
// law as audio.h stereo_pan_gains, duplicated inline so
// this header stays single-TU linkable.
inline void equal_power_pan_gains(float pan, float* left, float* right) {
  const float p = std::clamp(pan, -1.0f, 1.0f);
  const float angle = (p + 1.0f) * kPiF * 0.25f;
  *left = std::cos(angle);
  *right = std::sin(angle);
}

// ---- Direction ---------------------------------------------------------
struct SpatialDirection {
  float distance_m = 0;
  float azimuth_rad = 0;    // 0 front, +right, +/-pi behind
  float elevation_rad = 0;  // +above listener plane
  float pan = 0;            // sin(azimuth), -1..1
};
inline Result<SpatialDirection> spatial_direction(const ListenerPose& listener,
                                                  const AudioVec3& source_pos) {
  if (!audio_finite(listener.position) || !audio_finite(source_pos))
    return make_error(ErrorCode::InvalidArgument, "spatial pose non-finite");
  AudioVec3 fwd, right, true_up;
  if (!audio_normalize(listener.forward, &fwd))
    return make_error(ErrorCode::InvalidArgument, "listener forward degenerate");
  if (!audio_normalize(audio_cross(fwd, listener.up), &right))
    return make_error(ErrorCode::InvalidArgument,
                      "listener up parallel to forward");
  true_up = audio_cross(right, fwd);
  const AudioVec3 delta = source_pos - listener.position;
  SpatialDirection out;
  out.distance_m = audio_length(delta);
  if (out.distance_m < 1e-9f) return out;  // at listener: front, pan 0
  const AudioVec3 dir = delta * (1.0f / out.distance_m);
  out.azimuth_rad = std::atan2(audio_dot(dir, right), audio_dot(dir, fwd));
  out.elevation_rad =
      std::asin(std::clamp(audio_dot(dir, true_up), -1.0f, 1.0f));
  out.pan = std::sin(out.azimuth_rad);
  return out;
}

// ---- Doppler -----------------------------------------------------------
// f' / f = (c + v_listener_toward_source) /
//          (c - v_source_toward_listener), clamped to
// [0.5, 2]. Named reject when a radial speed reaches c
// (shock regime is out of scope, not silently clamped).
inline Result<float> doppler_ratio(const ListenerPose& listener,
                                   const SourcePose& source,
                                   float speed_of_sound = kSpeedOfSoundMps) {
  if (!audio_finite(listener.velocity) || !audio_finite(source.velocity) ||
      !(speed_of_sound > 0.0f))
    return make_error(ErrorCode::InvalidArgument, "doppler input invalid");
  const AudioVec3 delta = source.position - listener.position;
  const float dist = audio_length(delta);
  if (dist < 1e-9f) return 1.0f;
  const AudioVec3 u = delta * (1.0f / dist);  // listener -> source
  const float v_listener = audio_dot(listener.velocity, u);
  const float v_source = -audio_dot(source.velocity, u);  // toward listener
  if (v_source >= speed_of_sound || -v_listener >= speed_of_sound)
    return make_error(ErrorCode::OutOfRange,
                      "doppler radial speed >= speed of sound");
  const float ratio = (speed_of_sound + v_listener) / (speed_of_sound - v_source);
  return std::clamp(ratio, 0.5f, 2.0f);
}
// Offline variable-rate resample (linear interpolation).
// ratio > 1 raises pitch and shortens. Deterministic.
inline Result<std::vector<float>> doppler_resample_mono(
    const std::vector<float>& input, float ratio) {
  if (!(ratio > 0.0f) || !std::isfinite(ratio))
    return make_error(ErrorCode::InvalidArgument, "doppler ratio invalid");
  if (input.empty()) return std::vector<float>{};
  const std::size_t out_frames =
      std::max<std::size_t>(1, static_cast<std::size_t>(input.size() / ratio));
  std::vector<float> out(out_frames);
  for (std::size_t i = 0; i < out_frames; ++i) {
    const double pos = double(i) * ratio;
    const std::size_t i0 = std::min<std::size_t>(
        static_cast<std::size_t>(pos), input.size() - 1);
    const std::size_t i1 = std::min(i0 + 1, input.size() - 1);
    const float frac = static_cast<float>(pos - double(i0));
    out[i] = input[i0] * (1.0f - frac) + input[i1] * frac;
  }
  return out;
}

// ---- Cone directivity --------------------------------------------------
struct ConeParams {
  float inner_angle_deg = 360.0f;  // full gain inside (default omni)
  float outer_angle_deg = 360.0f;  // outer_gain beyond
  float outer_gain = 0.0f;
};
inline Status validate_cone(const ConeParams& c) {
  if (!std::isfinite(c.inner_angle_deg) || !std::isfinite(c.outer_angle_deg) ||
      !std::isfinite(c.outer_gain))
    return make_error(ErrorCode::InvalidArgument, "cone params non-finite");
  if (c.inner_angle_deg < 0.0f || c.outer_angle_deg < c.inner_angle_deg ||
      c.outer_angle_deg > 360.0f)
    return make_error(ErrorCode::InvalidArgument, "cone angles invalid");
  if (c.outer_gain < 0.0f || c.outer_gain > 1.0f)
    return make_error(ErrorCode::InvalidArgument, "cone outer_gain outside [0,1]");
  return ok_status();
}
// Smoothstep between inner and outer half-angles.
inline Result<float> cone_gain(const SourcePose& source,
                               const AudioVec3& listener_pos,
                               const ConeParams& cone) {
  Status v = validate_cone(cone);
  if (!v.ok()) return v.error();
  if (cone.inner_angle_deg >= 360.0f) return 1.0f;
  AudioVec3 fwd, to_listener;
  if (!audio_normalize(source.forward, &fwd))
    return make_error(ErrorCode::InvalidArgument, "source forward degenerate");
  if (!audio_normalize(listener_pos - source.position, &to_listener))
    return 1.0f;  // coincident: no direction, full gain
  const float angle_deg =
      std::acos(std::clamp(audio_dot(fwd, to_listener), -1.0f, 1.0f)) *
      180.0f / kPiF;
  const float inner = cone.inner_angle_deg * 0.5f;
  const float outer = cone.outer_angle_deg * 0.5f;
  if (angle_deg <= inner) return 1.0f;
  if (angle_deg >= outer) return cone.outer_gain;
  const float t = (angle_deg - inner) / (outer - inner);
  const float smooth = t * t * (3.0f - 2.0f * t);
  return 1.0f + (cone.outer_gain - 1.0f) * smooth;
}

// ---- HRTF approximation (procedural, NOT measured) ---------------------
struct HrtfCoeffs {
  float delay_s_left = 0, delay_s_right = 0;      // ITD, one side zero
  float gain_left = 1, gain_right = 1;            // ILD shadowing
  float lowpass_hz_left = 18000, lowpass_hz_right = 18000;
};
// Woodworth spherical-head ITD + analytic ILD / head-
// shadow lowpass. Approximation for prototyping; it is
// not a measured HRTF dataset and makes no localization
// accuracy claim.
inline HrtfCoeffs hrtf_approx_coeffs(float azimuth_rad, float elevation_rad,
                                     float head_radius_m = 0.0875f,
                                     float speed_of_sound = kSpeedOfSoundMps) {
  const float az = std::clamp(azimuth_rad, -kPiF, kPiF);
  const float el = std::clamp(elevation_rad, -kPiF * 0.5f, kPiF * 0.5f);
  // Fold behind-head azimuths for the Woodworth formula.
  float theta = az;
  if (theta > kPiF * 0.5f) theta = kPiF - theta;
  if (theta < -kPiF * 0.5f) theta = -kPiF - theta;
  const float itd = (head_radius_m / speed_of_sound) *
                    (theta + std::sin(theta)) * std::cos(el);
  HrtfCoeffs c;
  c.delay_s_left = std::max(itd, 0.0f);    // right source: left ear later
  c.delay_s_right = std::max(-itd, 0.0f);
  const float side = std::sin(az);         // + right
  const float front_back = 0.9f + 0.1f * std::cos(az);
  c.gain_right = front_back * (1.0f - 0.35f * std::max(-side, 0.0f));
  c.gain_left = front_back * (1.0f - 0.35f * std::max(side, 0.0f));
  const float shadow = std::exp(-1.6f * std::abs(side));
  const float elev_bright = 1.0f + 0.25f * std::sin(el);
  c.lowpass_hz_right =
      18000.0f * elev_bright * (side >= 0.0f ? 1.0f : shadow);
  c.lowpass_hz_left =
      18000.0f * elev_bright * (side <= 0.0f ? 1.0f : shadow);
  return c;
}
struct HrtfTableEntry {
  float azimuth_deg;
  HrtfCoeffs coeffs;
};
// Procedurally generated azimuth table (elevation 0).
inline std::vector<HrtfTableEntry> generate_hrtf_table(std::size_t bins = 24) {
  std::vector<HrtfTableEntry> table;
  if (bins == 0) return table;
  table.reserve(bins);
  for (std::size_t i = 0; i < bins; ++i) {
    const float az = -kPiF + 2.0f * kPiF * float(i) / float(bins);
    table.push_back({az * 180.0f / kPiF, hrtf_approx_coeffs(az, 0.0f)});
  }
  return table;
}

// ---- Occlusion ---------------------------------------------------------
// Caller supplies how much of the direct path is blocked
// (fraction, e.g. from scene raycasts the engine does not
// do here) and the blocking material's transmission.
struct OcclusionInput {
  float fraction = 0.0f;      // 0 clear .. 1 fully blocked
  float transmission = 0.0f;  // 0 opaque .. 1 acoustically transparent
};
inline Status validate_occlusion(const OcclusionInput& o) {
  if (!std::isfinite(o.fraction) || !std::isfinite(o.transmission) ||
      o.fraction < 0.0f || o.fraction > 1.0f || o.transmission < 0.0f ||
      o.transmission > 1.0f)
    return make_error(ErrorCode::InvalidArgument,
                      "occlusion fraction/transmission outside [0,1]");
  return ok_status();
}
inline float occlusion_amount(const OcclusionInput& o) {
  return o.fraction * (1.0f - o.transmission);
}
inline float occlusion_gain(const OcclusionInput& o) {
  return 1.0f - 0.85f * occlusion_amount(o);  // floor 0.15, never mute
}
// Exponential (log-domain) cutoff map 18 kHz -> 400 Hz.
inline float occlusion_cutoff_hz(const OcclusionInput& o) {
  const float a = occlusion_amount(o);
  return std::exp(std::log(18000.0f) +
                  a * (std::log(400.0f) - std::log(18000.0f)));
}

// One-pole parameter smoother (click avoidance). tau <= 0
// snaps. dt in seconds.
struct ParameterSmoother {
  float current = 0.0f;
  float tau_s = 0.03f;
  bool initialized = false;
  float process(float target, float dt_s) {
    if (!initialized || tau_s <= 0.0f) {
      current = target;
      initialized = true;
      return current;
    }
    const float coeff = 1.0f - std::exp(-std::max(dt_s, 0.0f) / tau_s);
    current += (target - current) * coeff;
    return current;
  }
  void reset(float value) {
    current = value;
    initialized = true;
  }
};

// Stateful RBJ lowpass (same formula family as the node
// graph filter, but streaming with smoothed cutoff).
struct BiquadLowpass {
  float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
  float x1 = 0, x2 = 0, y1 = 0, y2 = 0;
  void set_cutoff(float cutoff_hz, float sample_rate, float q = 0.70710678f) {
    const float fc = std::clamp(cutoff_hz, 20.0f, sample_rate * 0.49f);
    const float w = 2.0f * kPiF * fc / sample_rate;
    const float alpha = std::sin(w) / (2.0f * q);
    const float cw = std::cos(w);
    const float a0 = 1.0f + alpha;
    b0 = ((1.0f - cw) * 0.5f) / a0;
    b1 = (1.0f - cw) / a0;
    b2 = b0;
    a1 = (-2.0f * cw) / a0;
    a2 = (1.0f - alpha) / a0;
  }
  float process(float x) {
    const float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
    x2 = x1; x1 = x; y2 = y1; y1 = y;
    return y;
  }
  void reset() { x1 = x2 = y1 = y2 = 0; }
};
struct OnePoleLowpass {
  float alpha = 1.0f;  // 1 = passthrough
  float state = 0.0f;
  void set_cutoff(float cutoff_hz, float sample_rate) {
    const float fc = std::clamp(cutoff_hz, 20.0f, sample_rate * 0.49f);
    alpha = 1.0f - std::exp(-2.0f * kPiF * fc / sample_rate);
  }
  float process(float x) {
    state += alpha * (x - state);
    return state;
  }
  void reset() { state = 0; }
};
// Fractional delay line, linear interpolation.
class FractionalDelay {
 public:
  explicit FractionalDelay(std::size_t max_delay_samples = 4096)
      : ring_(std::max<std::size_t>(max_delay_samples, 2), 0.0f) {}
  float process(float x, float delay_samples) {
    ring_[pos_] = x;
    const float d = std::clamp(delay_samples, 0.0f,
                               float(ring_.size() - 2));
    const std::size_t back = static_cast<std::size_t>(d);
    const float frac = d - float(back);
    const std::size_t i0 = (pos_ + ring_.size() - back) % ring_.size();
    const std::size_t i1 = (i0 + ring_.size() - 1) % ring_.size();
    const float y = ring_[i0] * (1.0f - frac) + ring_[i1] * frac;
    pos_ = (pos_ + 1) % ring_.size();
    return y;
  }
  void reset() {
    std::fill(ring_.begin(), ring_.end(), 0.0f);
    pos_ = 0;
  }

 private:
  std::vector<float> ring_;
  std::size_t pos_ = 0;
};

// ---- Reverb parameters -------------------------------------------------
struct RoomParams {
  AudioVec3 dims_m{5, 3, 4};  // x width, y height, z depth
  // Absorption coefficients [floor, ceiling, -x, +x, -z, +z].
  std::array<float, 6> absorption{0.2f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f};
};
inline Status validate_room(const RoomParams& r) {
  if (!audio_finite(r.dims_m) || r.dims_m.x <= 0 || r.dims_m.y <= 0 ||
      r.dims_m.z <= 0)
    return make_error(ErrorCode::InvalidArgument, "room dims must be positive");
  for (float a : r.absorption)
    if (!std::isfinite(a) || a <= 0.0f || a > 1.0f)
      return make_error(ErrorCode::InvalidArgument,
                        "room absorption outside (0,1]");
  return ok_status();
}
// Sabine: RT60 = 0.161 * V / A (metric). Diffuse-field
// estimate; not valid for strongly non-diffuse spaces.
inline Result<float> rt60_sabine_s(const RoomParams& r) {
  Status v = validate_room(r);
  if (!v.ok()) return v.error();
  const float volume = r.dims_m.x * r.dims_m.y * r.dims_m.z;
  const float floor_area = r.dims_m.x * r.dims_m.z;
  const float wall_x_area = r.dims_m.y * r.dims_m.z;
  const float wall_z_area = r.dims_m.x * r.dims_m.y;
  const float absorption_area =
      floor_area * (r.absorption[0] + r.absorption[1]) +
      wall_x_area * (r.absorption[2] + r.absorption[3]) +
      wall_z_area * (r.absorption[4] + r.absorption[5]);
  return 0.161f * volume / absorption_area;
}

struct EarlyReflectionTap {
  float delay_s = 0;
  float gain = 0;      // relative to direct at 1 m
  int wall = -1;       // 0 floor 1 ceiling 2 -x 3 +x 4 -z 5 +z
};
// First-order image-source reflections in an axis-aligned
// room spanning [0,dims]. Positions must be inside.
inline Result<std::vector<EarlyReflectionTap>> early_reflections(
    const RoomParams& room, const AudioVec3& source,
    const AudioVec3& listener, float speed_of_sound = kSpeedOfSoundMps) {
  Status v = validate_room(room);
  if (!v.ok()) return v.error();
  auto inside = [&](const AudioVec3& p) {
    return audio_finite(p) && p.x >= 0 && p.x <= room.dims_m.x && p.y >= 0 &&
           p.y <= room.dims_m.y && p.z >= 0 && p.z <= room.dims_m.z;
  };
  if (!inside(source) || !inside(listener))
    return make_error(ErrorCode::OutOfRange,
                      "early reflection source/listener outside room");
  std::vector<EarlyReflectionTap> taps;
  for (int wall = 0; wall < 6; ++wall) {
    AudioVec3 image = source;
    switch (wall) {
      case 0: image.y = -source.y; break;
      case 1: image.y = 2.0f * room.dims_m.y - source.y; break;
      case 2: image.x = -source.x; break;
      case 3: image.x = 2.0f * room.dims_m.x - source.x; break;
      case 4: image.z = -source.z; break;
      case 5: image.z = 2.0f * room.dims_m.z - source.z; break;
    }
    const float dist = audio_length(image - listener);
    EarlyReflectionTap tap;
    tap.delay_s = dist / speed_of_sound;
    tap.gain = std::sqrt(1.0f - room.absorption[wall]) / std::max(dist, 1.0f);
    tap.wall = wall;
    taps.push_back(tap);
  }
  std::sort(taps.begin(), taps.end(),
            [](const EarlyReflectionTap& a, const EarlyReflectionTap& b) {
              return a.delay_s < b.delay_s;
            });
  return taps;
}

struct ReverbParams {
  float rt60_s = 1.0f;
  float wet = 0.25f;
  float dry = 1.0f;
  float predelay_s = 0.02f;
  float damping_hz = 6000.0f;  // in-loop lowpass
  float early_gain = 0.4f;
};
inline Status validate_reverb(const ReverbParams& p) {
  if (!std::isfinite(p.rt60_s) || p.rt60_s <= 0.0f || p.rt60_s > 30.0f)
    return make_error(ErrorCode::InvalidArgument, "reverb rt60 outside (0,30]");
  if (!std::isfinite(p.wet) || !std::isfinite(p.dry) || p.wet < 0 || p.dry < 0)
    return make_error(ErrorCode::InvalidArgument, "reverb wet/dry invalid");
  if (!std::isfinite(p.predelay_s) || p.predelay_s < 0.0f ||
      p.predelay_s > 1.0f)
    return make_error(ErrorCode::InvalidArgument, "reverb predelay outside [0,1]");
  if (!std::isfinite(p.damping_hz) || p.damping_hz < 100.0f)
    return make_error(ErrorCode::InvalidArgument, "reverb damping_hz < 100");
  if (!std::isfinite(p.early_gain) || p.early_gain < 0.0f)
    return make_error(ErrorCode::InvalidArgument, "reverb early_gain < 0");
  return ok_status();
}
enum class ReverbPreset : std::uint32_t { Forest = 0, Cave = 1, Cabin = 2, Seaside = 3 };
// Artistic parameter sets. Outdoor presets (forest,
// seaside) are not room-acoustics claims; Sabine does not
// apply outdoors, these are tuned starting points only.
inline ReverbParams reverb_preset(ReverbPreset preset) {
  ReverbParams p;
  switch (preset) {
    case ReverbPreset::Forest:
      p = {1.2f, 0.18f, 1.0f, 0.020f, 6000.0f, 0.30f};
      break;
    case ReverbPreset::Cave:
      p = {3.8f, 0.45f, 1.0f, 0.040f, 3500.0f, 0.60f};
      break;
    case ReverbPreset::Cabin:
      p = {0.45f, 0.22f, 1.0f, 0.008f, 8000.0f, 0.50f};
      break;
    case ReverbPreset::Seaside:
      p = {0.9f, 0.15f, 1.0f, 0.030f, 7000.0f, 0.20f};
      break;
  }
  return p;
}
// Bridge to the node graph: a feedback Delay node whose
// loop gain decays 60 dB in rt60_s. Coarse single-delay
// approximation of the Schroeder processor below.
inline Result<AudioNode> make_reverb_delay_node(const std::string& id,
                                                const std::string& input_id,
                                                const ReverbParams& params) {
  Status v = validate_reverb(params);
  if (!v.ok()) return v.error();
  AudioNode node;
  node.id = id;
  node.type = AudioNodeType::Delay;
  node.inputs = {input_id};
  node.channels = 1;
  node.delay_s = std::clamp(params.rt60_s / 8.0f, 0.02f, 0.18f);
  node.feedback =
      std::pow(10.0f, -3.0f * node.delay_s / params.rt60_s);
  node.wet = std::clamp(params.wet, 0.0f, 1.0f);
  return node;
}

// Schroeder reverb: predelay + 4 parallel damped combs
// per ear + 2 series allpasses per ear + optional early
// reflection taps on a shared delay line. Comb feedback
// derived from RT60 (g = 10^(-3*delay/RT60)).
class ReverbProcessor {
 public:
  Status configure(std::uint32_t sample_rate, const ReverbParams& params) {
    if (sample_rate == 0)
      return make_error(ErrorCode::InvalidArgument, "reverb sample_rate 0");
    Status v = validate_reverb(params);
    if (!v.ok()) return v;
    sample_rate_ = sample_rate;
    params_ = params;
    const float scale = float(sample_rate) / 44100.0f;
    const std::array<float, 4> comb_base{1116, 1188, 1277, 1356};
    const std::array<float, 2> ap_base{556, 441};
    for (int ear = 0; ear < 2; ++ear) {
      for (int i = 0; i < 4; ++i) {
        const std::size_t len = std::max<std::size_t>(
            1, static_cast<std::size_t>((comb_base[i] + ear * 23) * scale));
        combs_[ear][i].init(len, params.rt60_s, float(sample_rate),
                             params.damping_hz);
      }
      for (int i = 0; i < 2; ++i) {
        const std::size_t len = std::max<std::size_t>(
            1, static_cast<std::size_t>((ap_base[i] + ear * 23) * scale));
        allpass_[ear][i].init(len, 0.5f);
      }
    }
    predelay_.assign(
        std::max<std::size_t>(
            1, static_cast<std::size_t>(params.predelay_s * sample_rate)),
        0.0f);
    predelay_pos_ = 0;
    early_line_.assign(sample_rate / 2 + 1, 0.0f);  // 0.5 s tap window
    early_pos_ = 0;
    configured_ = true;
    return ok_status();
  }
  void set_early_taps(std::vector<EarlyReflectionTap> taps) {
    taps_ = std::move(taps);
  }
  bool configured() const { return configured_; }
  // Mono in, interleaved stereo out (accumulates).
  Status process(const float* mono_in, std::size_t frames,
                 float* out_interleaved_stereo) {
    if (!configured_)
      return make_error(ErrorCode::NotInitialized, "reverb not configured");
    if (frames > 0 && (mono_in == nullptr || out_interleaved_stereo == nullptr))
      return make_error(ErrorCode::InvalidArgument, "reverb null buffer");
    for (std::size_t f = 0; f < frames; ++f) {
      const float x = mono_in[f];
      const float pre = predelay_[predelay_pos_];
      predelay_[predelay_pos_] = x;
      predelay_pos_ = (predelay_pos_ + 1) % predelay_.size();
      early_line_[early_pos_] = x;
      float early = 0.0f;
      for (const auto& tap : taps_) {
        const std::size_t back = static_cast<std::size_t>(
            tap.delay_s * float(sample_rate_) + 0.5f);
        if (back >= early_line_.size()) continue;
        const std::size_t idx =
            (early_pos_ + early_line_.size() - back) % early_line_.size();
        early += early_line_[idx] * tap.gain;
      }
      early_pos_ = (early_pos_ + 1) % early_line_.size();
      for (int ear = 0; ear < 2; ++ear) {
        float wet = 0.0f;
        for (auto& comb : combs_[ear]) wet += comb.process(pre);
        wet *= 0.25f;
        for (auto& ap : allpass_[ear]) wet = ap.process(wet);
        out_interleaved_stereo[f * 2 + ear] +=
            x * params_.dry + (wet + early * params_.early_gain) * params_.wet;
      }
    }
    return ok_status();
  }

 private:
  struct Comb {
    std::vector<float> line;
    std::size_t pos = 0;
    float feedback = 0;
    OnePoleLowpass damp;
    void init(std::size_t len, float rt60_s, float sample_rate,
              float damping_hz) {
      line.assign(len, 0.0f);
      pos = 0;
      const float delay_s = float(len) / sample_rate;
      feedback = std::pow(10.0f, -3.0f * delay_s / rt60_s);
      damp.set_cutoff(damping_hz, sample_rate);
      damp.reset();
    }
    float process(float x) {
      const float y = line[pos];
      line[pos] = x + damp.process(y) * feedback;
      pos = (pos + 1) % line.size();
      return y;
    }
  };
  struct Allpass {
    std::vector<float> line;
    std::size_t pos = 0;
    float gain = 0.5f;
    void init(std::size_t len, float g) {
      line.assign(len, 0.0f);
      pos = 0;
      gain = g;
    }
    float process(float x) {
      const float delayed = line[pos];
      const float y = -gain * x + delayed;
      line[pos] = x + gain * y;
      pos = (pos + 1) % line.size();
      return y;
    }
  };
  std::uint32_t sample_rate_ = 48000;
  ReverbParams params_{};
  bool configured_ = false;
  std::array<std::array<Comb, 4>, 2> combs_;
  std::array<std::array<Allpass, 2>, 2> allpass_;
  std::vector<float> predelay_{1, 0.0f};
  std::size_t predelay_pos_ = 0;
  std::vector<float> early_line_{1, 0.0f};
  std::size_t early_pos_ = 0;
  std::vector<EarlyReflectionTap> taps_;
};

// Schroeder backward-integration RT60 estimate from a
// decay tail (mono). Fits -5..-35 dB slope; returns -1
// when the tail is too short/quiet to fit.
inline float estimate_rt60_schroeder_s(const std::vector<float>& mono,
                                       std::uint32_t sample_rate) {
  if (mono.size() < sample_rate / 10 || sample_rate == 0) return -1.0f;
  std::vector<double> edc(mono.size() + 1, 0.0);
  for (std::size_t i = mono.size(); i-- > 0;)
    edc[i] = edc[i + 1] + double(mono[i]) * double(mono[i]);
  if (edc[0] <= 0.0) return -1.0f;
  auto db_at = [&](std::size_t i) {
    return 10.0 * std::log10(std::max(edc[i] / edc[0], 1e-12));
  };
  std::size_t i5 = mono.size(), i35 = mono.size();
  for (std::size_t i = 0; i < mono.size(); ++i) {
    if (i5 == mono.size() && db_at(i) <= -5.0) i5 = i;
    if (db_at(i) <= -35.0) { i35 = i; break; }
  }
  if (i5 == mono.size() || i35 == mono.size() || i35 <= i5) return -1.0f;
  // Least-squares slope over [i5, i35], subsampled.
  double sx = 0, sy = 0, sxx = 0, sxy = 0;
  std::size_t n = 0;
  const std::size_t step = std::max<std::size_t>(1, (i35 - i5) / 200);
  for (std::size_t i = i5; i <= i35; i += step) {
    const double x = double(i) / sample_rate;
    const double y = db_at(i);
    sx += x; sy += y; sxx += x * x; sxy += x * y; ++n;
  }
  const double denom = double(n) * sxx - sx * sx;
  if (n < 2 || denom == 0.0) return -1.0f;
  const double slope = (double(n) * sxy - sx * sy) / denom;  // dB/s, negative
  if (slope >= -1.0) return -1.0f;
  return static_cast<float>(-60.0 / slope);
}

// ---- Spatial voice processor -------------------------------------------
struct SpatialRenderParams {
  ListenerPose listener;
  SourcePose source;
  AttenuationParams attenuation;
  ConeParams cone;
  OcclusionInput occlusion;
  bool use_hrtf = true;  // false: plain equal-power pan
  float gain = 1.0f;
};
struct SpatialFrameGains {
  float distance_m = 0, azimuth_rad = 0, elevation_rad = 0, pan = 0;
  float attenuation = 0, cone = 1, occlusion_gain = 1;
  float occlusion_cutoff_hz = 18000;
  float gain_left = 0, gain_right = 0;  // total per-ear, pre-HRTF-filter
  float doppler = 1;
  HrtfCoeffs hrtf;
};
inline Result<SpatialFrameGains> spatial_frame_gains(
    const SpatialRenderParams& p) {
  Status v = validate_attenuation(p.attenuation);
  if (!v.ok()) return v.error();
  v = validate_occlusion(p.occlusion);
  if (!v.ok()) return v.error();
  if (!std::isfinite(p.gain) || p.gain < 0.0f)
    return make_error(ErrorCode::InvalidArgument, "spatial gain invalid");
  auto dir = spatial_direction(p.listener, p.source.position);
  if (!dir.ok()) return dir.error();
  auto cone = cone_gain(p.source, p.listener.position, p.cone);
  if (!cone.ok()) return cone.error();
  auto doppler = doppler_ratio(p.listener, p.source);
  if (!doppler.ok()) return doppler.error();
  SpatialFrameGains g;
  g.distance_m = dir.value().distance_m;
  g.azimuth_rad = dir.value().azimuth_rad;
  g.elevation_rad = dir.value().elevation_rad;
  g.pan = dir.value().pan;
  g.attenuation = attenuation_gain(p.attenuation, g.distance_m);
  g.cone = cone.value();
  g.occlusion_gain = occlusion_gain(p.occlusion);
  g.occlusion_cutoff_hz = occlusion_cutoff_hz(p.occlusion);
  g.doppler = doppler.value();
  g.hrtf = hrtf_approx_coeffs(g.azimuth_rad, g.elevation_rad);
  const float base = p.gain * g.attenuation * g.cone * g.occlusion_gain;
  if (p.use_hrtf) {
    // HRTF ILD replaces pan gains (avoid double-counting
    // lateralization); equal-power pan is the fallback.
    g.gain_left = base * g.hrtf.gain_left;
    g.gain_right = base * g.hrtf.gain_right;
  } else {
    float pl = 0, pr = 0;
    equal_power_pan_gains(g.pan, &pl, &pr);
    g.gain_left = base * pl;
    g.gain_right = base * pr;
  }
  return g;
}

// Stateful mono -> stereo spatializer. Gains and occlusion
// cutoff are smoothed per sub-block (32 frames) to avoid
// clicks; HRTF ear lowpass + fractional ITD delay applied
// when use_hrtf. Doppler is reported in SpatialFrameGains
// and applied by the caller via doppler_resample_mono
// (streaming varispeed is backend work, not faked here).
class SpatialVoiceProcessor {
 public:
  explicit SpatialVoiceProcessor(std::uint32_t sample_rate = 48000)
      : sample_rate_(sample_rate) {}
  Status process(const float* mono_in, std::size_t frames,
                 const SpatialRenderParams& params,
                 float* out_interleaved_stereo) {
    if (sample_rate_ == 0)
      return make_error(ErrorCode::InvalidArgument, "spatial sample_rate 0");
    if (frames > 0 && (mono_in == nullptr || out_interleaved_stereo == nullptr))
      return make_error(ErrorCode::InvalidArgument, "spatial null buffer");
    auto gains = spatial_frame_gains(params);
    if (!gains.ok()) return gains.error();
    const SpatialFrameGains& g = gains.value();
    constexpr std::size_t kSubBlock = 32;
    for (std::size_t base = 0; base < frames; base += kSubBlock) {
      const std::size_t count = std::min(kSubBlock, frames - base);
      const float dt = float(count) / float(sample_rate_);
      const float gl = smooth_left_.process(g.gain_left, dt);
      const float gr = smooth_right_.process(g.gain_right, dt);
      const float log_cutoff = smooth_log_cutoff_.process(
          std::log(g.occlusion_cutoff_hz), dt);
      occlusion_filter_.set_cutoff(std::exp(log_cutoff), float(sample_rate_));
      ear_lowpass_[0].set_cutoff(g.hrtf.lowpass_hz_left, float(sample_rate_));
      ear_lowpass_[1].set_cutoff(g.hrtf.lowpass_hz_right, float(sample_rate_));
      const float delay_l = params.use_hrtf
                                ? g.hrtf.delay_s_left * float(sample_rate_)
                                : 0.0f;
      const float delay_r = params.use_hrtf
                                ? g.hrtf.delay_s_right * float(sample_rate_)
                                : 0.0f;
      for (std::size_t i = 0; i < count; ++i) {
        const float x = occlusion_filter_.process(mono_in[base + i]);
        float left = x * gl;
        float right = x * gr;
        if (params.use_hrtf) {
          left = delay_[0].process(ear_lowpass_[0].process(left), delay_l);
          right = delay_[1].process(ear_lowpass_[1].process(right), delay_r);
        }
        out_interleaved_stereo[(base + i) * 2] += left;
        out_interleaved_stereo[(base + i) * 2 + 1] += right;
      }
    }
    return ok_status();
  }
  void reset() {
    occlusion_filter_.reset();
    ear_lowpass_[0].reset();
    ear_lowpass_[1].reset();
    delay_[0].reset();
    delay_[1].reset();
    smooth_left_.initialized = false;
    smooth_right_.initialized = false;
    smooth_log_cutoff_.initialized = false;
  }

 private:
  std::uint32_t sample_rate_;
  BiquadLowpass occlusion_filter_;
  std::array<OnePoleLowpass, 2> ear_lowpass_;
  std::array<FractionalDelay, 2> delay_{FractionalDelay(256),
                                        FractionalDelay(256)};
  ParameterSmoother smooth_left_{0.0f, 0.03f, false};
  ParameterSmoother smooth_right_{0.0f, 0.03f, false};
  ParameterSmoother smooth_log_cutoff_{0.0f, 0.05f, false};
};

}  // namespace wf::framework
