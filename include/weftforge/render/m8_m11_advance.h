#pragma once

// Shuttleforge M8/M9/M10+/M11+ advance batch (2026-12-25).
// Owner direction: do not stall on the M7 delivery gate;
// advance M8, M9, M10+, M11+. This header deepens each
// milestone's software layer on top of the 2026-12-24
// first batch (M8 day cycle, M9 capture resume, M10
// timeline, M11 scene loader). M7 gate / carrier /
// template calibers are untouched.
//
// Scope honesty: CPU data/reference layer only.
//  M8: volumetric-cloud density field + Gerstner ocean
//      spectrum sampling; no GPU raymarch, no FFT ocean.
//  M9: encode *plan* (GOP/bitrate/audio/subtitle/resume/
//      hash chain); not an encoder. A small ffmpeg sample
//      is validated separately in the report.
//  M10+: unified multi-track sequencer evaluation feeding
//      an M9-style frame plan; no editor UI/playback clock.
//  M11+: loader entities -> render instances -> software
//      rasterizer triangles; geometry is simplified
//      stand-ins, formal art assets still do not exist.
// Real GPU NOT_VERIFIED; carrier 0/4, template 0/7,
// READY NONE unchanged.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/software_render.h"
#include "weftforge/world/weather.h"

namespace wf::milestone {

inline float clampf(float v, float lo, float hi) {
  return std::clamp(v, lo, hi);
}
inline float smoothstepf(float e0, float e1, float x) {
  if (e1 <= e0) return x >= e1 ? 1.0f : 0.0f;
  const float u = clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
  return u * u * (3.0f - 2.0f * u);
}
inline std::uint64_t fnv1a64(const std::uint8_t* data, std::size_t n,
                             std::uint64_t h = 1469598103934665603ull) {
  for (std::size_t i = 0; i < n; ++i) {
    h ^= data[i];
    h *= 1099511628211ull;
  }
  return h;
}
inline std::uint64_t hash_mix64(std::uint64_t x) {
  x += 0x9E3779B97F4A7C15ull;
  x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
  x = (x ^ (x >> 27)) * 0x94D049BB133111EFull;
  return x ^ (x >> 31);
}

// ============================ M8 ============================
// Volumetric cloud density field (CPU reference).
struct CloudParams {
  float coverage = 0.45f;      // 0..1 weather cloud_cover
  float base_height_m = 900.0f;
  float top_height_m = 2400.0f;
  float density_scale = 1.0f;  // extinction multiplier
  float wind_x_ms = 6.0f;
  float wind_z_ms = 1.5f;
  float feature_scale_m = 1400.0f;  // large billow size
  std::uint64_t seed = 0xC10D5EEDull;
  bool valid() const {
    return std::isfinite(coverage) && coverage >= 0.0f && coverage <= 1.0f &&
           base_height_m > 0.0f && top_height_m > base_height_m &&
           density_scale > 0.0f && feature_scale_m > 10.0f;
  }
};

// Couple to the weather layer: cover comes straight from
// WeatherParams, wind advects the field, heavy precip
// thickens extinction. Game values, not meteorology.
inline CloudParams cloud_from_weather(const world::WeatherParams& w,
                                      CloudParams base = {}) {
  base.coverage = clampf(w.cloud_cover, 0.0f, 1.0f);
  base.wind_x_ms = std::cos(w.wind_dir_rad) * w.wind_speed_ms;
  base.wind_z_ms = std::sin(w.wind_dir_rad) * w.wind_speed_ms;
  base.density_scale =
      0.7f + 0.9f * base.coverage + std::min(w.precip_mm_h, 20.0f) * 0.02f;
  if (w.precip_mm_h > 0.5f) base.base_height_m = 650.0f;
  return base;
}

namespace m8_detail {
inline float lattice(std::int64_t x, std::int64_t y, std::int64_t z,
                     std::uint64_t seed) {
  std::uint64_t h = seed ^ (static_cast<std::uint64_t>(x) * 0xA24BAED4963EE407ull) ^
                    (static_cast<std::uint64_t>(y) * 0x9FB21C651E98DF25ull) ^
                    (static_cast<std::uint64_t>(z) * 0xC2B2AE3D27D4EB4Full);
  return static_cast<float>(hash_mix64(h) >> 40) / 16777216.0f;  // 0..1
}
inline float value_noise3(float x, float y, float z, std::uint64_t seed) {
  const std::int64_t ix = static_cast<std::int64_t>(std::floor(x));
  const std::int64_t iy = static_cast<std::int64_t>(std::floor(y));
  const std::int64_t iz = static_cast<std::int64_t>(std::floor(z));
  const float fx = x - static_cast<float>(ix);
  const float fy = y - static_cast<float>(iy);
  const float fz = z - static_cast<float>(iz);
  auto s = [](float u) { return u * u * (3.0f - 2.0f * u); };
  const float ux = s(fx), uy = s(fy), uz = s(fz);
  float c[2][2][2];
  for (int dz = 0; dz < 2; ++dz)
    for (int dy = 0; dy < 2; ++dy)
      for (int dx = 0; dx < 2; ++dx)
        c[dz][dy][dx] = lattice(ix + dx, iy + dy, iz + dz, seed);
  auto lp = [](float a, float b, float u) { return a + (b - a) * u; };
  return lp(lp(lp(c[0][0][0], c[0][0][1], ux), lp(c[0][1][0], c[0][1][1], ux), uy),
            lp(lp(c[1][0][0], c[1][0][1], ux), lp(c[1][1][0], c[1][1][1], ux), uy),
            uz);
}
}  // namespace m8_detail

// Density 0..~1 at a world point. Zero outside the cloud
// slab; coverage moves the fBm threshold so cover 0 is
// (nearly) clear and cover 1 is overcast.
inline float cloud_density(const CloudParams& p, Vec3 pos, float time_s) {
  if (!p.valid() || pos.y < p.base_height_m || pos.y > p.top_height_m)
    return 0.0f;
  const float hfrac =
      (pos.y - p.base_height_m) / (p.top_height_m - p.base_height_m);
  // Rounded slab profile: thin at base/top, fat mid-low.
  const float profile = std::pow(std::sin(3.14159265f * std::pow(hfrac, 0.75f)), 1.2f);
  const float wx = pos.x - p.wind_x_ms * time_s;
  const float wz = pos.z - p.wind_z_ms * time_s;
  const float inv = 1.0f / p.feature_scale_m;
  float fbm = 0.0f, amp = 0.55f, freq = 1.0f, norm = 0.0f;
  for (int oct = 0; oct < 4; ++oct) {
    fbm += amp * m8_detail::value_noise3(wx * inv * freq,
                                         pos.y * inv * freq * 0.55f,
                                         wz * inv * freq,
                                         p.seed + oct * 0x9E37ull);
    norm += amp;
    amp *= 0.5f;
    freq *= 2.13f;
  }
  fbm /= norm;
  const float threshold = 0.78f - 0.62f * p.coverage;
  const float shaped = smoothstepf(threshold, threshold + 0.28f, fbm);
  return clampf(shaped * profile * p.density_scale, 0.0f, 1.5f);
}

// Sun transmittance through the cloud column above a point:
// Beer-Lambert over marched density toward the sun.
// Approximation (single scattering, no phase function).
inline float cloud_sun_transmittance(const CloudParams& p, Vec3 pos,
                                     Vec3 sun_dir, float time_s,
                                     int steps = 24) {
  if (sun_dir.y <= 0.02f) return 0.0f;  // sun below horizon
  const Vec3 dir = sun_dir.normalized();
  const float span = (p.top_height_m - std::max(pos.y, p.base_height_m)) /
                     std::max(dir.y, 0.05f);
  if (span <= 0.0f) return 1.0f;
  const float step = span / static_cast<float>(std::max(steps, 1));
  float optical = 0.0f;
  for (int i = 0; i < steps; ++i) {
    const Vec3 q = pos + dir * (step * (static_cast<float>(i) + 0.5f));
    optical += cloud_density(p, q, time_s) * step;
  }
  // Extinction tuned so a dense overcast column transmits
  // a few percent, broken cloud transmits most light.
  return std::exp(-optical * 0.0045f);
}

// Gerstner ocean spectrum (CPU reference sampling).
struct GerstnerWave {
  Vec3 direction{1.0f, 0.0f, 0.0f};  // xz, normalized on use
  float wavelength_m = 60.0f;
  float amplitude_m = 0.35f;
  float steepness = 0.55f;  // 0 sine .. 1 sharp crests
  float speed_scale = 1.0f;
};
struct OceanSample {
  Vec3 displaced{};   // world position of the surface point
  Vec3 normal{0, 1, 0};
  float height_m = 0.0f;
};
struct OceanSpectrum {
  std::vector<GerstnerWave> waves;
  float mean_level_m = 0.0f;
  static OceanSpectrum default_spectrum() {
    OceanSpectrum s;
    s.waves = {
        {{1.0f, 0, 0.25f}, 110.0f, 0.42f, 0.50f, 1.0f},
        {{0.8f, 0, -0.6f}, 57.0f, 0.26f, 0.60f, 1.0f},
        {{-0.3f, 0, 1.0f}, 29.0f, 0.14f, 0.70f, 1.05f},
        {{1.0f, 0, 0.9f}, 14.0f, 0.06f, 0.75f, 1.1f},
        {{0.2f, 0, -1.0f}, 7.0f, 0.025f, 0.8f, 1.15f},
    };
    return s;
  }
  bool valid() const {
    if (waves.empty() || waves.size() > 32) return false;
    for (const auto& w : waves)
      if (!(w.wavelength_m > 0.5f) || w.amplitude_m < 0.0f ||
          w.steepness < 0.0f || w.steepness > 1.0f)
        return false;
    return true;
  }
  OceanSample sample(float x, float z, float time_s) const {
    OceanSample out;
    out.displaced = {x, mean_level_m, z};
    out.height_m = mean_level_m;
    Vec3 tangent_x{1, 0, 0}, tangent_z{0, 0, 1};
    const float g = 9.81f;
    for (const auto& w : waves) {
      Vec3 d = w.direction;
      d.y = 0.0f;
      d = d.normalized();
      if (d.length() < 0.5f) continue;
      const float k = 6.2831853f / w.wavelength_m;      // wavenumber
      const float omega = std::sqrt(g * k) * w.speed_scale;  // dispersion
      const float phase = k * (d.x * x + d.z * z) - omega * time_s;
      const float c = std::cos(phase), s = std::sin(phase);
      const float q = w.steepness / std::max(k * w.amplitude_m *
                                                 static_cast<float>(waves.size()),
                                             1e-4f);
      const float qa = q * w.amplitude_m;
      out.displaced.x += qa * d.x * c;
      out.displaced.z += qa * d.z * c;
      out.displaced.y += w.amplitude_m * s;
      // Analytic partial derivatives for the normal.
      const float wa = k * w.amplitude_m;
      tangent_x.x -= q * wa * d.x * d.x * s;
      tangent_x.y += wa * d.x * c;
      tangent_x.z -= q * wa * d.x * d.z * s;
      tangent_z.x -= q * wa * d.x * d.z * s;
      tangent_z.y += wa * d.z * c;
      tangent_z.z -= q * wa * d.z * d.z * s;
    }
    out.height_m = out.displaced.y;
    out.normal = tangent_z.cross(tangent_x).normalized();
    if (out.normal.y < 0.0f) out.normal = -out.normal;
    return out;
  }
  // Buoyancy interface (shallow-water compatible shape):
  // submerged fraction of a vertical span at (x,z).
  float submerged_fraction(float x, float z, float time_s, float bottom_y,
                           float top_y) const {
    if (top_y <= bottom_y) return 0.0f;
    const float h = sample(x, z, time_s).height_m;
    return clampf((h - bottom_y) / (top_y - bottom_y), 0.0f, 1.0f);
  }
};

// ============================ M9 ============================
// Encode plan over a captured frame sequence.
enum class M9Error : std::uint8_t {
  None,
  InvalidFrameCount,
  InvalidFps,
  InvalidGop,
  InvalidBitrate,
  InvalidComplexity,
  InvalidAudio,
  InvalidSubtitle,
  ResumeOutOfRange,
};
enum class FrameKind : std::uint8_t { I, P, B };
struct SubtitleCue {
  double start_s = 0.0;
  double end_s = 0.0;
  std::string text;
};
struct EncodeRequest {
  int frame_count = 0;
  double fps = 24.0;
  int gop_frames = 48;              // keyframe interval
  double target_video_bitrate_bps = 8'000'000.0;
  std::vector<float> complexity;    // per frame, >0; empty = uniform
  int audio_sample_rate = 48000;    // 0 = no audio track
  int audio_channels = 2;
  double audio_bitrate_bps = 160'000.0;
  int audio_packet_samples = 1024;  // AAC-like frame size
  std::vector<SubtitleCue> subtitles;
};
struct PlannedFrame {
  int index = 0;
  double pts_s = 0.0;
  FrameKind kind = FrameKind::P;
  int gop_index = 0;
  std::int64_t bits_budget = 0;
  std::uint64_t hash_chain = 0;  // over synthetic frame bytes
};
struct AudioPacketPlan {
  int index = 0;
  std::int64_t first_sample = 0;
  int samples = 0;
  double pts_s = 0.0;
  int aligned_video_frame = 0;  // video frame covering pts
};
struct SubtitleSpan {
  std::size_t cue = 0;
  int first_frame = 0;
  int last_frame = -1;  // inclusive; last<first = off-screen cue
};
struct EncodePlan {
  M9Error error = M9Error::None;
  std::vector<PlannedFrame> frames;
  std::vector<AudioPacketPlan> audio_packets;
  std::vector<SubtitleSpan> subtitle_spans;
  std::int64_t total_video_bits = 0;
  double duration_s = 0.0;
  bool ok() const { return error == M9Error::None; }
};

// Deterministic synthetic frame bytes stand-in: the plan
// hashes these so resume verification has something exact
// to check without pretending to be an encoder. Real
// captures feed their own bytes into the same chain.
inline std::uint64_t synthetic_frame_hash(int index, float complexity) {
  std::uint64_t h = hash_mix64(static_cast<std::uint64_t>(index) + 0xF9A11ull);
  const std::uint32_t cbits = static_cast<std::uint32_t>(complexity * 1000.0f);
  return hash_mix64(h ^ cbits);
}

inline EncodePlan plan_encode(const EncodeRequest& req) {
  EncodePlan plan;
  if (req.frame_count <= 0) { plan.error = M9Error::InvalidFrameCount; return plan; }
  if (!(req.fps > 0.0) || req.fps > 240.0) { plan.error = M9Error::InvalidFps; return plan; }
  if (req.gop_frames <= 0) { plan.error = M9Error::InvalidGop; return plan; }
  if (!(req.target_video_bitrate_bps > 0.0)) { plan.error = M9Error::InvalidBitrate; return plan; }
  if (!req.complexity.empty() &&
      req.complexity.size() != static_cast<std::size_t>(req.frame_count)) {
    plan.error = M9Error::InvalidComplexity;
    return plan;
  }
  for (float c : req.complexity)
    if (!(c > 0.0f) || !std::isfinite(c)) {
      plan.error = M9Error::InvalidComplexity;
      return plan;
    }
  if (req.audio_sample_rate < 0 ||
      (req.audio_sample_rate > 0 &&
       (req.audio_channels <= 0 || req.audio_packet_samples <= 0 ||
        !(req.audio_bitrate_bps > 0.0)))) {
    plan.error = M9Error::InvalidAudio;
    return plan;
  }
  for (const auto& cue : req.subtitles)
    if (!(cue.end_s > cue.start_s) || cue.start_s < 0.0) {
      plan.error = M9Error::InvalidSubtitle;
      return plan;
    }

  plan.duration_s = req.frame_count / req.fps;
  const double total_bits = req.target_video_bitrate_bps * plan.duration_s;
  auto complexity_of = [&](int i) {
    return req.complexity.empty() ? 1.0f : req.complexity[static_cast<std::size_t>(i)];
  };
  auto kind_of = [&](int i) {
    if (i % req.gop_frames == 0) return FrameKind::I;
    // B frames between references, P every 4th frame.
    return (i % 4 == 0) ? FrameKind::P : FrameKind::B;
  };
  auto kind_weight = [](FrameKind k) {
    return k == FrameKind::I ? 6.0 : (k == FrameKind::P ? 2.2 : 1.0);
  };
  double weight_sum = 0.0;
  for (int i = 0; i < req.frame_count; ++i)
    weight_sum += kind_weight(kind_of(i)) * complexity_of(i);

  std::uint64_t chain = 1469598103934665603ull;
  std::int64_t allocated = 0;
  for (int i = 0; i < req.frame_count; ++i) {
    PlannedFrame f;
    f.index = i;
    f.pts_s = i / req.fps;
    f.kind = kind_of(i);
    f.gop_index = i / req.gop_frames;
    const double share =
        total_bits * kind_weight(f.kind) * complexity_of(i) / weight_sum;
    f.bits_budget = static_cast<std::int64_t>(std::llround(share));
    allocated += f.bits_budget;
    chain = hash_mix64(chain ^ synthetic_frame_hash(i, complexity_of(i)));
    f.hash_chain = chain;
    plan.frames.push_back(f);
  }
  // Rounding drift lands on the last keyframe so the plan
  // total is exact, never silently over/under budget.
  const std::int64_t drift =
      static_cast<std::int64_t>(std::llround(total_bits)) - allocated;
  for (int i = req.frame_count - 1; i >= 0; --i)
    if (plan.frames[static_cast<std::size_t>(i)].kind == FrameKind::I) {
      plan.frames[static_cast<std::size_t>(i)].bits_budget += drift;
      break;
    }
  plan.total_video_bits = static_cast<std::int64_t>(std::llround(total_bits));

  if (req.audio_sample_rate > 0) {
    const std::int64_t total_samples = static_cast<std::int64_t>(
        std::llround(plan.duration_s * req.audio_sample_rate));
    int idx = 0;
    for (std::int64_t s = 0; s < total_samples;
         s += req.audio_packet_samples, ++idx) {
      AudioPacketPlan pkt;
      pkt.index = idx;
      pkt.first_sample = s;
      pkt.samples = static_cast<int>(
          std::min<std::int64_t>(req.audio_packet_samples, total_samples - s));
      pkt.pts_s = static_cast<double>(s) / req.audio_sample_rate;
      pkt.aligned_video_frame = std::min(
          req.frame_count - 1,
          static_cast<int>(std::floor(pkt.pts_s * req.fps)));
      plan.audio_packets.push_back(pkt);
    }
  }
  for (std::size_t i = 0; i < req.subtitles.size(); ++i) {
    SubtitleSpan span;
    span.cue = i;
    span.first_frame =
        static_cast<int>(std::ceil(req.subtitles[i].start_s * req.fps - 1e-9));
    span.last_frame =
        static_cast<int>(std::ceil(req.subtitles[i].end_s * req.fps - 1e-9)) - 1;
    span.first_frame = std::max(span.first_frame, 0);
    span.last_frame = std::min(span.last_frame, req.frame_count - 1);
    plan.subtitle_spans.push_back(span);
  }
  return plan;
}

struct ResumeEncodePlan {
  M9Error error = M9Error::None;
  std::vector<int> frames_to_encode;  // GOP-expanded, sorted
  std::vector<int> gops_touched;
  bool complete = false;  // nothing left to encode
};
// Given frames already encoded+verified and frames found
// corrupt (manifest resume classification feeds these),
// expand to whole GOPs: a P/B frame cannot be re-encoded
// without its GOP references, so any hole redoes its GOP
// from the keyframe. Verified frames in untouched GOPs
// are kept.
inline ResumeEncodePlan resume_encode(const EncodePlan& plan,
                                      const std::set<int>& verified,
                                      const std::set<int>& corrupt) {
  ResumeEncodePlan out;
  const int n = static_cast<int>(plan.frames.size());
  for (int i : verified)
    if (i < 0 || i >= n) { out.error = M9Error::ResumeOutOfRange; return out; }
  for (int i : corrupt)
    if (i < 0 || i >= n) { out.error = M9Error::ResumeOutOfRange; return out; }
  std::set<int> gops;
  for (int i = 0; i < n; ++i)
    if (verified.count(i) == 0 || corrupt.count(i) > 0)
      gops.insert(plan.frames[static_cast<std::size_t>(i)].gop_index);
  out.gops_touched.assign(gops.begin(), gops.end());
  for (int i = 0; i < n; ++i)
    if (gops.count(plan.frames[static_cast<std::size_t>(i)].gop_index))
      out.frames_to_encode.push_back(i);
  out.complete = out.frames_to_encode.empty();
  return out;
}
// framemd5-style chain check: recompute over the same
// synthetic bytes; returns first divergent frame or -1.
inline int verify_hash_chain(const EncodePlan& plan,
                             const std::vector<float>& complexity) {
  std::uint64_t chain = 1469598103934665603ull;
  for (const auto& f : plan.frames) {
    const float c = complexity.empty()
                        ? 1.0f
                        : complexity[static_cast<std::size_t>(f.index)];
    chain = hash_mix64(chain ^ synthetic_frame_hash(f.index, c));
    if (chain != f.hash_chain) return f.index;
  }
  return -1;
}

// ============================ M10+ ============================
enum class TrackKind : std::uint8_t {
  Camera,
  Transform,
  Material,
  AudioEvent,
  Subtitle,
};
enum class Ease : std::uint8_t { Linear, EaseIn, EaseOut, EaseInOut, Hold };
inline double apply_ease(Ease e, double u) {
  u = std::clamp(u, 0.0, 1.0);
  switch (e) {
    case Ease::Hold: return 0.0;
    case Ease::EaseIn: return u * u;
    case Ease::EaseOut: return 1.0 - (1.0 - u) * (1.0 - u);
    case Ease::EaseInOut: return u * u * (3.0 - 2.0 * u);
    default: return u;
  }
}
struct SeqKey {
  double t = 0.0;          // seconds, clip-local
  double value = 0.0;
  double in_tangent = 0.0;   // value/sec; used when ease==Linear
  double out_tangent = 0.0;
  Ease ease_to_next = Ease::Linear;
};
struct SeqEvent {
  double t = 0.0;  // clip-local
  double duration_s = 0.0;
  std::string id;    // audio event id or subtitle text
};
struct SeqClip {
  std::string name;
  TrackKind kind = TrackKind::Transform;
  double start_s = 0.0;
  double end_s = 0.0;
  double fade_in_s = 0.0;
  double fade_out_s = 0.0;
  // Scalar channels by name, e.g. camera: pos.x/pos.y/pos.z,
  // look.x.., fov_deg; transform: pos.*, rot_y_deg, scale;
  // material: roughness, emissive_intensity, opacity.
  std::map<std::string, std::vector<SeqKey>> channels;
  std::vector<SeqEvent> events;  // AudioEvent / Subtitle clips
  double weight_at(double t) const {
    if (t < start_s || t > end_s) return 0.0;
    double w = 1.0;
    if (fade_in_s > 0.0) w = std::min(w, (t - start_s) / fade_in_s);
    if (fade_out_s > 0.0) w = std::min(w, (end_s - t) / fade_out_s);
    const double u = std::clamp(w, 0.0, 1.0);
    return u * u * (3.0 - 2.0 * u);
  }
};
inline bool eval_channel(const std::vector<SeqKey>& keys, double local_t,
                         double& out) {
  if (keys.empty()) return false;
  if (local_t <= keys.front().t) { out = keys.front().value; return true; }
  if (local_t >= keys.back().t) { out = keys.back().value; return true; }
  for (std::size_t i = 0; i + 1 < keys.size(); ++i) {
    const SeqKey& a = keys[i];
    const SeqKey& b = keys[i + 1];
    if (local_t < a.t || local_t > b.t) continue;
    const double dt = b.t - a.t;
    if (dt <= 0.0) { out = b.value; return true; }
    const double u = (local_t - a.t) / dt;
    if (a.ease_to_next == Ease::Hold) { out = a.value; return true; }
    if (a.ease_to_next != Ease::Linear) {
      out = a.value + (b.value - a.value) * apply_ease(a.ease_to_next, u);
      return true;
    }
    // Cubic Hermite with authored tangents (value/sec).
    const double u2 = u * u, u3 = u2 * u;
    const double h00 = 2 * u3 - 3 * u2 + 1, h10 = u3 - 2 * u2 + u;
    const double h01 = -2 * u3 + 3 * u2, h11 = u3 - u2;
    out = h00 * a.value + h10 * dt * a.out_tangent + h01 * b.value +
          h11 * dt * b.in_tangent;
    return true;
  }
  return false;
}
struct SeqSnapshot {
  double t = 0.0;
  Vec3 camera_pos{0, 1.7f, 6};
  Vec3 camera_look{0, 1.2f, 0};
  float camera_fov_deg = 52.0f;
  Vec3 transform_pos{};
  float transform_rot_y_deg = 0.0f;
  float transform_scale = 1.0f;
  float material_roughness = 0.6f;
  float material_emissive = 0.0f;
  float material_opacity = 1.0f;
  std::vector<std::string> audio_events_fired;  // crossed since prev frame
  std::string subtitle;                          // active cue or empty
  std::uint64_t hash = 0;
};
struct Sequencer {
  std::vector<SeqClip> clips;
  // Blended scalar for (kind, channel): clip weights
  // normalize; returns false when no clip covers t.
  bool blended(TrackKind kind, const std::string& channel, double t,
               double& out) const {
    double sum = 0.0, wsum = 0.0;
    for (const auto& clip : clips) {
      if (clip.kind != kind) continue;
      const double w = clip.weight_at(t);
      if (w <= 0.0) continue;
      auto it = clip.channels.find(channel);
      if (it == clip.channels.end()) continue;
      double v = 0.0;
      if (!eval_channel(it->second, t - clip.start_s, v)) continue;
      sum += w * v;
      wsum += w;
    }
    if (wsum <= 0.0) return false;
    out = sum / wsum;
    return true;
  }
  SeqSnapshot evaluate(double t, double prev_t) const {
    SeqSnapshot s;
    s.t = t;
    double v = 0.0;
    auto get = [&](TrackKind k, const char* ch, float& dst) {
      if (blended(k, ch, t, v)) dst = static_cast<float>(v);
    };
    get(TrackKind::Camera, "pos.x", s.camera_pos.x);
    get(TrackKind::Camera, "pos.y", s.camera_pos.y);
    get(TrackKind::Camera, "pos.z", s.camera_pos.z);
    get(TrackKind::Camera, "look.x", s.camera_look.x);
    get(TrackKind::Camera, "look.y", s.camera_look.y);
    get(TrackKind::Camera, "look.z", s.camera_look.z);
    get(TrackKind::Camera, "fov_deg", s.camera_fov_deg);
    get(TrackKind::Transform, "pos.x", s.transform_pos.x);
    get(TrackKind::Transform, "pos.y", s.transform_pos.y);
    get(TrackKind::Transform, "pos.z", s.transform_pos.z);
    get(TrackKind::Transform, "rot_y_deg", s.transform_rot_y_deg);
    get(TrackKind::Transform, "scale", s.transform_scale);
    get(TrackKind::Material, "roughness", s.material_roughness);
    get(TrackKind::Material, "emissive_intensity", s.material_emissive);
    get(TrackKind::Material, "opacity", s.material_opacity);
    for (const auto& clip : clips) {
      for (const auto& ev : clip.events) {
        const double at = clip.start_s + ev.t;
        if (clip.kind == TrackKind::AudioEvent && at > prev_t && at <= t)
          s.audio_events_fired.push_back(ev.id);
        if (clip.kind == TrackKind::Subtitle && t >= at &&
            t < at + ev.duration_s)
          s.subtitle = ev.id;
      }
    }
    // Deterministic snapshot hash over quantized fields.
    std::uint64_t h = 1469598103934665603ull;
    auto mixf = [&](float f) {
      const std::int64_t q = static_cast<std::int64_t>(std::llround(f * 10000.0f));
      h = hash_mix64(h ^ static_cast<std::uint64_t>(q));
    };
    mixf(s.camera_pos.x); mixf(s.camera_pos.y); mixf(s.camera_pos.z);
    mixf(s.camera_look.x); mixf(s.camera_look.y); mixf(s.camera_look.z);
    mixf(s.camera_fov_deg);
    mixf(s.transform_pos.x); mixf(s.transform_pos.y); mixf(s.transform_pos.z);
    mixf(s.transform_rot_y_deg); mixf(s.transform_scale);
    mixf(s.material_roughness); mixf(s.material_emissive);
    mixf(s.material_opacity);
    h = fnv1a64(reinterpret_cast<const std::uint8_t*>(s.subtitle.data()),
                s.subtitle.size(), h);
    s.hash = h;
    return s;
  }
  // M9 frame-plan bridge: exact fps grid snapshots.
  std::vector<SeqSnapshot> frame_snapshots(double fps, double duration_s) const {
    std::vector<SeqSnapshot> out;
    if (!(fps > 0.0) || !(duration_s > 0.0)) return out;
    const int n = static_cast<int>(std::llround(fps * duration_s));
    double prev = -1.0 / fps;
    for (int i = 0; i < n; ++i) {
      const double t = i / fps;
      out.push_back(evaluate(t, prev));
      prev = t;
    }
    return out;
  }
};

// ============================ M11+ ============================
enum class InstanceGeometry : std::uint8_t {
  Box,
  Plane,
  Pyramid,     // grass tuft / cone stand-in
  Octahedron,  // ice chunk stand-in
  WireSegment, // thin box between endpoints (approx)
  Skipped,     // listed, no geometry (gap recorded)
};
struct SceneEntityInput {
  std::string kind;      // M11 loader kind
  std::string material;  // M11 loader material binding
  Vec3 pos{};
  Vec3 scale{1, 1, 1};   // full extents in meters
  float rot_y_deg = 0.0f;
  Vec3 wire_to{};        // WireSegment only
  bool has_wire_to = false;
};
struct RenderInstance {
  std::string kind;
  std::string material;
  std::uint32_t material_index = 0;
  InstanceGeometry geometry = InstanceGeometry::Box;
  Vec3 pos{};
  Vec3 scale{1, 1, 1};
  float rot_y_deg = 0.0f;
  Vec3 wire_to{};
  bool formal_asset = false;  // always false in this batch
  std::string gap;            // what formal production still owes
};
struct InstanceBuild {
  std::string error;  // named, empty = ok
  std::vector<RenderInstance> instances;
  std::vector<render::SoftMaterial> materials;
  std::map<std::string, int> gap_counts;
};
inline InstanceGeometry geometry_for_kind(const std::string& kind,
                                          std::string& gap) {
  if (kind == "terrain" || kind == "road" || kind == "ocean") {
    gap = "procedural plane; no heightfield mesh/displacement asset";
    return InstanceGeometry::Plane;
  }
  if (kind == "grass_tuft") {
    gap = "pyramid stand-in; no blade cards/alpha texture";
    return InstanceGeometry::Pyramid;
  }
  if (kind == "ice_chunk") {
    gap = "octahedron stand-in; no sculpted ice mesh, no true SSS/refraction";
    return InstanceGeometry::Octahedron;
  }
  if (kind == "wire") {
    gap = "thin-box segment; no catenary tube mesh";
    return InstanceGeometry::WireSegment;
  }
  gap = "box stand-in; no formal mesh/UV/texture set";
  return InstanceGeometry::Box;
}
// Bind loader entities to a named material palette.
// Unbound material is a named refusal (mirrors the M11
// loader's UNBOUND_MATERIAL), never a silent default.
inline InstanceBuild build_render_instances(
    const std::vector<SceneEntityInput>& entities,
    const std::map<std::string, render::SoftMaterial>& palette) {
  InstanceBuild out;
  std::map<std::string, std::uint32_t> index_of;
  for (const auto& e : entities) {
    auto pit = palette.find(e.material);
    if (pit == palette.end()) {
      out.error = "UNBOUND_MATERIAL:" + e.material;
      out.instances.clear();
      return out;
    }
    auto iit = index_of.find(e.material);
    std::uint32_t mi = 0;
    if (iit == index_of.end()) {
      mi = static_cast<std::uint32_t>(out.materials.size());
      index_of[e.material] = mi;
      out.materials.push_back(pit->second);
    } else {
      mi = iit->second;
    }
    RenderInstance inst;
    inst.kind = e.kind;
    inst.material = e.material;
    inst.material_index = mi;
    inst.geometry = geometry_for_kind(e.kind, inst.gap);
    inst.pos = e.pos;
    inst.scale = e.scale;
    inst.rot_y_deg = e.rot_y_deg;
    inst.wire_to = e.wire_to;
    inst.formal_asset = false;
    out.gap_counts[inst.gap]++;
    out.instances.push_back(inst);
  }
  return out;
}

namespace m11_detail {
inline Vec3 rot_y(Vec3 p, float yaw_rad) {
  const float c = std::cos(yaw_rad), s = std::sin(yaw_rad);
  return {p.x * c + p.z * s, p.y, -p.x * s + p.z * c};
}
inline void push_tri(std::vector<render::SoftTriangle>& tris, Vec3 a, Vec3 b,
                     Vec3 c, std::uint32_t mat) {
  render::SoftTriangle t;
  t.v[0] = a; t.v[1] = b; t.v[2] = c;
  const Vec3 n = (b - a).cross(c - a).normalized();
  t.n[0] = t.n[1] = t.n[2] = n;
  t.uv[0] = {0, 0}; t.uv[1] = {1, 0}; t.uv[2] = {1, 1};
  t.material = mat;
  tris.push_back(t);
}
inline void push_box(std::vector<render::SoftTriangle>& tris, Vec3 center,
                     Vec3 half, float yaw, std::uint32_t mat) {
  const Vec3 local[8] = {
      {-half.x, -half.y, -half.z}, {half.x, -half.y, -half.z},
      {half.x, half.y, -half.z},   {-half.x, half.y, -half.z},
      {-half.x, -half.y, half.z},  {half.x, -half.y, half.z},
      {half.x, half.y, half.z},    {-half.x, half.y, half.z}};
  Vec3 w[8];
  for (int i = 0; i < 8; ++i) w[i] = center + rot_y(local[i], yaw);
  static const int kFaces[12][3] = {
      {0, 1, 2}, {0, 2, 3}, {5, 4, 7}, {5, 7, 6}, {4, 0, 3}, {4, 3, 7},
      {1, 5, 6}, {1, 6, 2}, {3, 2, 6}, {3, 6, 7}, {4, 5, 1}, {4, 1, 0}};
  for (const auto& f : kFaces)
    push_tri(tris, w[f[0]], w[f[1]], w[f[2]], mat);
}
}  // namespace m11_detail

// Expand instances into software-rasterizer triangles.
// Returns triangles appended; Skipped instances add none.
inline std::size_t expand_instances(
    const std::vector<RenderInstance>& instances,
    std::vector<render::SoftTriangle>& tris) {
  using namespace m11_detail;
  const std::size_t before = tris.size();
  for (const auto& inst : instances) {
    const float yaw = inst.rot_y_deg * 3.14159265f / 180.0f;
    const Vec3 half{std::max(inst.scale.x, 0.01f) * 0.5f,
                    std::max(inst.scale.y, 0.01f) * 0.5f,
                    std::max(inst.scale.z, 0.01f) * 0.5f};
    switch (inst.geometry) {
      case InstanceGeometry::Box:
        push_box(tris, inst.pos, half, yaw, inst.material_index);
        break;
      case InstanceGeometry::Plane: {
        const Vec3 c[4] = {{-half.x, 0, -half.z}, {half.x, 0, -half.z},
                           {half.x, 0, half.z}, {-half.x, 0, half.z}};
        Vec3 w[4];
        for (int i = 0; i < 4; ++i) w[i] = inst.pos + rot_y(c[i], yaw);
        push_tri(tris, w[0], w[2], w[1], inst.material_index);
        push_tri(tris, w[0], w[3], w[2], inst.material_index);
        break;
      }
      case InstanceGeometry::Pyramid: {
        const Vec3 base[4] = {{-half.x, 0, -half.z}, {half.x, 0, -half.z},
                              {half.x, 0, half.z}, {-half.x, 0, half.z}};
        Vec3 w[4];
        for (int i = 0; i < 4; ++i) w[i] = inst.pos + rot_y(base[i], yaw);
        const Vec3 apex = inst.pos + Vec3{0, inst.scale.y, 0};
        for (int i = 0; i < 4; ++i)
          push_tri(tris, w[i], w[(i + 1) % 4], apex, inst.material_index);
        break;
      }
      case InstanceGeometry::Octahedron: {
        const Vec3 top = inst.pos + Vec3{0, half.y, 0};
        const Vec3 bot = inst.pos - Vec3{0, half.y, 0};
        const Vec3 ring[4] = {{half.x, 0, 0}, {0, 0, half.z},
                              {-half.x, 0, 0}, {0, 0, -half.z}};
        Vec3 w[4];
        for (int i = 0; i < 4; ++i) w[i] = inst.pos + rot_y(ring[i], yaw);
        for (int i = 0; i < 4; ++i) {
          push_tri(tris, w[i], w[(i + 1) % 4], top, inst.material_index);
          push_tri(tris, w[(i + 1) % 4], w[i], bot, inst.material_index);
        }
        break;
      }
      case InstanceGeometry::WireSegment: {
        const Vec3 mid = (inst.pos + inst.wire_to) * 0.5f;
        const float len = (inst.wire_to - inst.pos).length();
        const float wire_yaw =
            std::atan2(-(inst.wire_to.z - inst.pos.z),
                       inst.wire_to.x - inst.pos.x);
        push_box(tris, mid, {std::max(len, 0.01f) * 0.5f, 0.02f, 0.02f},
                 wire_yaw, inst.material_index);
        break;
      }
      case InstanceGeometry::Skipped:
        break;
    }
  }
  return tris.size() - before;
}

}  // namespace wf::milestone
