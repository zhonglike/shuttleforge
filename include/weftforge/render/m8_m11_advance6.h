// Shuttleforge M8/M9/M10+/M11+ advance, sixth cut
// (2026-12-25 late, based on f3f6483).
//
//  M8: v4 1080 preview fixing the three v3 gaps (cloud
//      body soft/pink, nearshore cyan band artificial,
//      rocks flat) lives in the tri-backend generator +
//      docs/reports/tri-backend-20261225/v4; new look
//      parameters registered as preset v2
//      (m8_sunset_preset_v2.json) and enforced by
//      tools/m8_preset_sync.py --preset-v2. No 4K this
//      cut (owner judgement on v3/v4 first).
//  M9: strict VBV profile connected to the plan bits
//      budget: per-GOP budget table derived from the
//      encode plan, each GOP checked against the strict
//      profile cap (per-second window + token bucket),
//      overruns named per GOP; measured packet bits
//      grouped by actual keyframe boundaries checked
//      the same way (240-frame re-verification in
//      tools/m9_vbv_budget.sh).
//  M10+: dissolve document playback evaluation: document
//      -> per-frame shot pair / weight / cut events,
//      merged with Sequencer frame snapshots into one
//      deterministic merged hash.
//  M11+: ice translucency approximation (thickness proxy
//      + backlight transmission, palette-baked in the
//      demo close-up) and grass wind driven by weather
//      wind speed/direction (integer cycles per loop,
//      gust envelope phase-closed over 16 s when weather
//      is held constant across the loop).
//      formal_assets stays 0.
//
// CPU software layer only. Real GPU NOT_VERIFIED;
// carrier 0/4, template 0/7, READY NONE, M7 gate
// untouched (canonical excepted; memory gate closed).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance5.h"
#include "weftforge/world/weather.h"

namespace wf::milestone {

// ============================ M9 ============================
// Per-GOP bits budget under the strict VBV profile. The
// plan already allocates bits_budget per frame (complexity
// weighted); this layer groups frames by GOP (plan GOP
// index, or measured keyframe boundaries) and checks each
// GOP total against what the strict profile can actually
// deliver over that GOP's duration:
//   window cap = maxrate * duration        (per-second
//                sliding window promise, GOP >= 1 s; for
//                shorter GOPs the window still allows a
//                full second of maxrate, so the cap is
//                maxrate * max(duration, 1 s) minus the
//                bits neighbouring GOPs must share --
//                conservatively we use maxrate*duration
//                + bufsize, the token-bucket bound)
//   bucket cap = bufsize + maxrate * duration
// The effective cap is the tighter of the two bounds we
// can state without neighbour assumptions:
//   cap = maxrate * duration + bufsize   (bucket)
// and, when duration >= 1 s, also
//   cap = min(cap, maxrate * duration + bufsize) -- same
// expression; the per-second window is verified directly
// on measured packets by check_vbv. The budget table's
// job is earlier: catch a plan whose complexity spike
// allocates a GOP more bits than the profile can emit,
// by name, before encoding -- instead of x264 silently
// starving quality inside the spike GOP.
struct GopBitsRow {
  int gop_index = 0;
  int first_frame = 0;
  int frame_count = 0;
  std::int64_t budget_bits = 0;   // plan allocation (or measured)
  std::int64_t cap_bits = 0;      // strict-profile deliverable cap
  bool overrun = false;
};
struct GopBitsTable {
  std::string error;              // named, empty = ok
  std::vector<GopBitsRow> rows;
  std::vector<std::string> violations;  // named per GOP
  std::int64_t maxrate_bps = 0;
  std::int64_t bufsize_bits = 0;
  bool ok() const { return error.empty() && violations.empty(); }
};

inline std::int64_t vbv_gop_cap_bits(int frame_count, double fps,
                                     std::int64_t maxrate_bps,
                                     std::int64_t bufsize_bits) {
  if (frame_count <= 0 || !(fps > 0.0)) return 0;
  const double duration = frame_count / fps;
  return bufsize_bits + static_cast<std::int64_t>(std::llround(
                            maxrate_bps * duration));
}

inline GopBitsTable vbv_budget_table(const EncodeRequest& req,
                                     const EncodePlan& plan,
                                     const FfmpegVbvProfile& profile) {
  GopBitsTable out;
  if (!plan.ok()) {
    out.error = "VBV_BUDGET_PLAN_INVALID";
    return out;
  }
  if (plan.frames.size() !=
      static_cast<std::size_t>(req.frame_count)) {
    out.error = "VBV_BUDGET_PLAN_FRAME_MISMATCH";
    return out;
  }
  out.maxrate_bps = static_cast<std::int64_t>(std::llround(
      req.target_video_bitrate_bps * profile.maxrate_factor));
  out.bufsize_bits = static_cast<std::int64_t>(std::llround(
      req.target_video_bitrate_bps *
      profile.bufsize_bitrate_factor));
  for (const PlannedFrame& f : plan.frames) {
    if (out.rows.empty() ||
        out.rows.back().gop_index != f.gop_index) {
      GopBitsRow row;
      row.gop_index = f.gop_index;
      row.first_frame = f.index;
      out.rows.push_back(row);
    }
    GopBitsRow& row = out.rows.back();
    row.frame_count += 1;
    row.budget_bits += f.bits_budget;
  }
  for (GopBitsRow& row : out.rows) {
    row.cap_bits = vbv_gop_cap_bits(row.frame_count, req.fps,
                                    out.maxrate_bps,
                                    out.bufsize_bits);
    row.overrun = row.budget_bits > row.cap_bits;
    if (row.overrun) {
      char buf[160];
      std::snprintf(buf, sizeof(buf),
                    "VBV_GOP_BUDGET_OVERRUN:gop%d budget=%lld "
                    "cap=%lld first_frame=%d frames=%d",
                    row.gop_index,
                    static_cast<long long>(row.budget_bits),
                    static_cast<long long>(row.cap_bits),
                    row.first_frame, row.frame_count);
      out.violations.push_back(buf);
    }
  }
  return out;
}

// Measured side: group ffprobe packet bits by actual
// keyframe boundaries (plan grid union inserted cut
// keyframes, so cut-shortened GOPs get their own row and
// their own cap) and check each GOP's measured bits
// against the same strict-profile cap.
inline GopBitsTable vbv_measured_gop_table(
    const std::vector<std::int64_t>& frame_bits,
    const std::vector<int>& keyframe_frames, double fps,
    std::int64_t maxrate_bps, std::int64_t bufsize_bits) {
  GopBitsTable out;
  out.maxrate_bps = maxrate_bps;
  out.bufsize_bits = bufsize_bits;
  if (frame_bits.empty() || !(fps > 0.0) || maxrate_bps <= 0 ||
      bufsize_bits <= 0) {
    out.error = "VBV_MEASURED_INPUT_INVALID";
    return out;
  }
  std::vector<int> keys = keyframe_frames;
  std::sort(keys.begin(), keys.end());
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
  if (keys.empty() || keys[0] != 0) {
    out.error = "VBV_MEASURED_NO_INITIAL_KEYFRAME";
    return out;
  }
  for (std::size_t k = 0; k < keys.size(); ++k) {
    const int begin = keys[k];
    const int end = (k + 1 < keys.size())
                        ? keys[k + 1]
                        : static_cast<int>(frame_bits.size());
    if (begin < 0 || begin >= static_cast<int>(frame_bits.size()) ||
        end <= begin) {
      out.error = "VBV_MEASURED_KEYFRAME_RANGE";
      out.rows.clear();
      return out;
    }
    GopBitsRow row;
    row.gop_index = static_cast<int>(k);
    row.first_frame = begin;
    row.frame_count = end - begin;
    for (int i = begin; i < end; ++i)
      row.budget_bits += frame_bits[static_cast<std::size_t>(i)];
    row.cap_bits = vbv_gop_cap_bits(row.frame_count, fps,
                                    maxrate_bps, bufsize_bits);
    row.overrun = row.budget_bits > row.cap_bits;
    if (row.overrun) {
      char buf[160];
      std::snprintf(buf, sizeof(buf),
                    "VBV_GOP_MEASURED_OVERRUN:gop%d measured=%lld "
                    "cap=%lld first_frame=%d frames=%d",
                    row.gop_index,
                    static_cast<long long>(row.budget_bits),
                    static_cast<long long>(row.cap_bits),
                    row.first_frame, row.frame_count);
      out.violations.push_back(buf);
    }
    out.rows.push_back(row);
  }
  return out;
}

// ============================ M10+ ==========================
// Dissolve document playback evaluation. Per frame on the
// fps grid: active shot pair + dissolve weight + events
// fired on that frame (hard cut, dissolve begin/end).
// Cuts must land on the frame grid (named rejection, same
// rule as cut keyframes); dissolve keyframe times may be
// off-grid, weight is sampled at frame time. Outside a
// dissolve window weight_b is 0 (shot_a only) before the
// window and the pair collapses to the new shot after it.
struct DissolveFrameState {
  int frame = 0;
  double t_s = 0.0;
  std::string shot_a;
  std::string shot_b;    // empty when not dissolving
  float weight_b = 0.0f;
  bool dissolving = false;
  std::vector<std::string> events;  // fired on this frame
};
struct DissolvePlayback {
  std::string error;  // named, empty = ok
  std::vector<DissolveFrameState> frames;
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline DissolvePlayback evaluate_dissolve_document(
    const DissolveDocument& doc, double fps, int frame_count,
    const std::string& initial_shot) {
  DissolvePlayback out;
  if (!(fps > 0.0) || frame_count <= 0) {
    out.error = "DISSOLVE_PLAYBACK_GRID_INVALID";
    return out;
  }
  std::string e = doc.validate();
  if (!e.empty()) {
    out.error = e;
    return out;
  }
  // Cut frame alignment (hard cut frame / dissolve end
  // frame reuse the fifth-cut rule; dissolve begin must
  // also be on-grid so begin/end events are exact).
  auto frame_of = [&](double t, int& frame) {
    const double exact = t * fps;
    const long f = std::lround(exact);
    if (std::abs(exact - static_cast<double>(f)) > 1e-4)
      return false;
    frame = static_cast<int>(f);
    return true;
  };
  std::vector<CameraCut> cuts = doc.cuts;
  std::sort(cuts.begin(), cuts.end(),
            [](const CameraCut& a, const CameraCut& b) {
              return a.at_s < b.at_s;
            });
  for (const CameraCut& c : cuts) {
    int f = 0;
    if (!frame_of(c.at_s, f) ||
        (c.transition == CutTransition::Dissolve &&
         !frame_of(c.at_s + c.dissolve_s, f))) {
      out.error = "CUT_OFF_FRAME_GRID:" + c.shot;
      return out;
    }
  }
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    for (int i = 0; i < 8; ++i) {
      h ^= (v >> (i * 8)) & 0xffu;
      h *= 1099511628211ull;
    }
  };
  auto mix_str = [&](const std::string& s) {
    for (char ch : s) mix(static_cast<std::uint8_t>(ch));
    mix(0xffu);
  };
  std::string current = initial_shot;
  for (int f = 0; f < frame_count; ++f) {
    const double t = f / fps;
    DissolveFrameState st;
    st.frame = f;
    st.t_s = t;
    // Events + current-shot transitions at this frame.
    for (const CameraCut& c : cuts) {
      int cf = 0;
      frame_of(c.at_s, cf);
      if (c.transition == CutTransition::Hard && cf == f) {
        st.events.push_back("cut:" + c.shot);
        current = c.shot;
      }
      if (c.transition == CutTransition::Dissolve) {
        int ef = 0;
        frame_of(c.at_s + c.dissolve_s, ef);
        if (cf == f)
          st.events.push_back("dissolve_begin:" + c.shot);
        if (ef == f) {
          st.events.push_back("dissolve_end:" + c.shot);
          current = c.shot;
        }
      }
    }
    // Active dissolve track window (validation guarantees
    // at most one).
    const DissolveTrack* active = nullptr;
    for (const DissolveTrack& tr : doc.tracks)
      if (t >= tr.window_start() && t < tr.window_end())
        active = &tr;
    if (active) {
      st.dissolving = true;
      st.shot_a = active->from_shot;
      st.shot_b = active->to_shot;
      st.weight_b = dissolve_track_weight(*active, t);
    } else {
      st.shot_a = current;
      st.weight_b = 0.0f;
    }
    mix(static_cast<std::uint64_t>(f));
    mix_str(st.shot_a);
    mix_str(st.shot_b);
    mix(static_cast<std::uint64_t>(
        std::llround(st.weight_b * 100000.0f)));
    for (const std::string& ev : st.events) mix_str(ev);
    out.frames.push_back(std::move(st));
  }
  out.hash = h;
  return out;
}

// Merged playback: Sequencer snapshot + dissolve state per
// frame, one hash over both. This is the frame contract a
// player/renderer consumes: camera/transform/material from
// the Sequencer, shot pair + weight + events from the
// dissolve document.
struct MergedPlaybackFrame {
  SeqSnapshot seq;
  DissolveFrameState dissolve;
  std::uint64_t hash = 0;
};
struct MergedPlayback {
  std::string error;
  std::vector<MergedPlaybackFrame> frames;
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline MergedPlayback evaluate_merged_playback(
    const Sequencer& seq, const DissolveDocument& doc, double fps,
    int frame_count, const std::string& initial_shot) {
  MergedPlayback out;
  DissolvePlayback dis =
      evaluate_dissolve_document(doc, fps, frame_count, initial_shot);
  if (!dis.ok()) {
    out.error = dis.error;
    return out;
  }
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
  };
  double prev_t = fps > 0.0 ? -1.0 / fps : 0.0;
  for (int f = 0; f < frame_count; ++f) {
    MergedPlaybackFrame mf;
    const double t = f / fps;
    mf.seq = seq.evaluate(t, prev_t);
    prev_t = t;
    mf.dissolve = dis.frames[static_cast<std::size_t>(f)];
    std::uint64_t fh = mf.seq.hash;
    fh ^= dis.hash + static_cast<std::uint64_t>(f) *
                          0x9e3779b97f4a7c15ull;
    fh = hash_mix64(fh ^
                    static_cast<std::uint64_t>(std::llround(
                        mf.dissolve.weight_b * 100000.0f)));
    mf.hash = fh;
    mix(fh);
    out.frames.push_back(std::move(mf));
  }
  out.hash = h;
  return out;
}

// ============================ M11+ ==========================
// Ice translucency approximation. Real ice transmits
// backlight with wavelength-dependent absorption (blue
// survives, red dies first) and scatters internally; this
// is a cheap proxy, not volumetric SSS:
//   thickness proxy: chord through the chunk estimated
//     from |normal.view| -- facing the camera means the
//     full chunk depth behind the surface, grazing means
//     a thin edge.
//   transmission = exp(-sigma * thickness) per channel,
//     gated by how directly the camera looks toward the
//     sun through the chunk, pow(clamp(-dot(view,sun))).
//   wrap diffuse softens the terminator (light bleeding
//     around the limb) with the same absorption tint.
// The demo palette-bakes this per triangle (software
// rasterizer has no per-vertex colour path); the function
// is the contract for a future shader material.
struct IceTranslucencyParams {
  Vec3 sigma_per_m{2.6f, 1.15f, 0.55f};  // R dies first -> blue ice
  float max_thickness_m = 0.85f;
  float transmission_strength = 1.35f;
  float wrap = 0.45f;                    // terminator wrap 0..1
  Vec3 sun_color{1.0f, 0.82f, 0.62f};
  Vec3 ambient{0.20f, 0.26f, 0.34f};
  Vec3 base_albedo{0.72f, 0.84f, 0.92f};
};

inline float ice_thickness_proxy(Vec3 normal, Vec3 view_dir,
                                 float max_thickness_m) {
  const float ndv = std::abs(normal.normalized().dot(
      view_dir.normalized()));
  return max_thickness_m * std::pow(ndv, 0.7f);
}

inline Vec3 ice_translucency_shade(Vec3 normal, Vec3 view_dir,
                                   Vec3 sun_dir,
                                   const IceTranslucencyParams& p) {
  const Vec3 n = normal.normalized();
  const Vec3 v = view_dir.normalized();
  const Vec3 l = sun_dir.normalized();
  const float thick =
      ice_thickness_proxy(n, v, p.max_thickness_m);
  const Vec3 absorb{std::exp(-p.sigma_per_m.x * thick),
                    std::exp(-p.sigma_per_m.y * thick),
                    std::exp(-p.sigma_per_m.z * thick)};
  // Wrap diffuse with absorption tint.
  const float wrap_ndl =
      std::clamp((n.dot(l) + p.wrap) / (1.0f + p.wrap), 0.0f, 1.0f);
  const Vec3 light = p.ambient + p.sun_color * (wrap_ndl * 0.85f);
  Vec3 col{p.base_albedo.x * light.x * (0.35f + 0.65f * absorb.x),
           p.base_albedo.y * light.y * (0.35f + 0.65f * absorb.y),
           p.base_albedo.z * light.z * (0.35f + 0.65f * absorb.z)};
  // Backlight transmission: camera looking toward the sun
  // through the chunk.
  const float toward_sun = std::clamp(-v.dot(l), 0.0f, 1.0f);
  const float gate = std::pow(toward_sun, 3.0f);
  const float tg = gate * p.transmission_strength;
  const Vec3 transmitted{p.sun_color.x * absorb.x * tg,
                         p.sun_color.y * absorb.y * tg,
                         p.sun_color.z * absorb.z * tg};
  return col + transmitted;
}

// Grass wind from weather. Weather wind speed/direction
// (world::WeatherParams, direction the wind blows toward,
// radians in the XZ plane: dir = (cos, 0, sin)) drive
// sway amplitude, direction, phase speed and gust depth.
// Cycles per loop stay integer at any speed, so with
// weather held constant across the loop the 16 s promo
// loop closes exactly; a mid-loop weather change is a
// live-scene input and closure is then not promised
// (stated, not hidden).
struct WeatherWindMapping {
  float base_amplitude_m = 0.012f;
  float amplitude_per_ms = 0.0085f;
  float max_amplitude_m = 0.17f;
  double loop_s = 16.0;
};

inline GrassWindParams grass_wind_from_weather(
    const world::WeatherParams& w,
    const WeatherWindMapping& m = WeatherWindMapping{}) {
  GrassWindParams p;
  const float speed = std::max(0.0f, w.wind_speed_ms);
  p.amplitude_m = std::min(
      m.max_amplitude_m,
      m.base_amplitude_m + m.amplitude_per_ms * speed);
  p.direction = Vec3{std::cos(w.wind_dir_rad), 0.0f,
                     std::sin(w.wind_dir_rad)};
  p.loop_s = m.loop_s;
  // Phase speed rises with wind but stays an integer
  // number of cycles per loop (closure).
  p.cycles_per_loop =
      std::clamp(static_cast<int>(std::lround(2.0 + speed * 0.55)),
                 2, 12);
  p.gust_cycles =
      std::clamp(static_cast<int>(std::lround(1.0 + speed * 0.22)),
                 1, 5);
  p.spatial_freq = 0.20f + 0.03f * speed;
  return p;
}

// Gust depth also scales with wind: calm air sways almost
// uniformly, storm wind arrives in envelopes. Same phase
// structure as grass_wind_offset (integer cycles), gust
// floor drops as speed rises.
inline Vec3 grass_wind_offset_weather(Vec3 tuft_pos,
                                      float height_frac, double t_s,
                                      const world::WeatherParams& w,
                                      const WeatherWindMapping& m =
                                          WeatherWindMapping{}) {
  const GrassWindParams p = grass_wind_from_weather(w, m);
  if (!(p.loop_s > 0.0) || height_frac <= 0.0f) return Vec3{};
  const double spatial =
      (tuft_pos.x * 0.8 + tuft_pos.z * 0.6) * p.spatial_freq;
  auto fract = [](double x) { return x - std::floor(x); };
  const double phase =
      fract(t_s / p.loop_s * p.cycles_per_loop + spatial);
  const double gust_phase =
      fract(t_s / p.loop_s * p.gust_cycles + spatial * 0.5);
  const double gust_depth =
      std::clamp(0.15 + 0.045 * w.wind_speed_ms, 0.15, 0.75);
  const double gust =
      (1.0 - gust_depth) +
      gust_depth * (0.5 + 0.5 * std::sin(6.283185307179586 *
                                         gust_phase));
  const double sway = std::sin(6.283185307179586 * phase) * gust;
  const float h = std::min(height_frac, 1.0f);
  const float mag =
      p.amplitude_m * h * h * static_cast<float>(sway);
  return p.direction.normalized() * mag;
}

}  // namespace wf::milestone
