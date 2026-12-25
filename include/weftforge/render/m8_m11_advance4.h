// Shuttleforge M8/M9/M10+/M11+ advance, fourth cut
// (2026-12-25 late, based on 28a59d0).
//
//  M8: promo preset single-source sync lives in
//      tools/m8_preset_sync.py (preset JSON vs video
//      generator constants vs native Shader.metal /
//      main.swift constants, drift named, preset wins).
//  M9: encode plan -> ffmpeg/libx264 argument generation.
//      GOP, bitrate/VBV, B-frame run and keyframe
//      placement all derive from the plan; changing the
//      plan changes the arguments (tested). Real-frame
//      sample verification in tools/m9_ffmpeg_params.sh
//      (ffprobe keyframe/bitrate reconciliation).
//  M10+: dissolve keyframe track linked to the Sequencer
//      camera-cut track: keyframed weight curve over the
//      dissolve window, named rejection when a hard cut
//      or a second dissolve overlaps the window, frame
//      snapshot hash deterministic.
//  M11+: census-wide catenary wire replacement (demo
//      builds all 84 census spans) + grass blade cards
//      replacing pyramid stand-ins: crossed cards whose
//      geometry follows the procedural alpha blade shape
//      (tapered blades), alpha function exposed for the
//      future textured path. formal_assets stays 0.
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

#include "weftforge/render/m8_m11_advance3.h"

namespace wf::milestone {

// ============================ M9 ============================
// Encode plan -> ffmpeg libx264 arguments. Every value
// is derived from the request+plan, nothing hard-coded:
//  -g / keyint / min-keyint  = plan GOP (I-frame spacing
//    actually present in the plan is cross-checked)
//  -b:v = target bitrate; -maxrate = 1.5x, -bufsize = 2x
//    (VBV headroom for I-frame bursts in the plan budget)
//  bframes = longest B run in the plan frame kinds
//  scenecut=0 + forced keyframes at planned I frames so
//    the encoder cannot move keyframes off the plan grid
//    (resume/GOP accounting depends on it).
struct FfmpegX264Args {
  std::string error;  // named, empty = ok
  std::vector<std::string> args;  // argv after input spec
  std::string shell;              // space-joined, for logs
  int gop_frames = 0;
  int bframes = 0;
  std::int64_t bitrate_bps = 0;
  std::vector<int> keyframe_frames;
  bool ok() const { return error.empty(); }
};

inline FfmpegX264Args ffmpeg_x264_args(const EncodeRequest& req,
                                       const EncodePlan& plan) {
  FfmpegX264Args out;
  if (!plan.ok()) {
    out.error = "FFMPEG_PLAN_INVALID";
    return out;
  }
  if (plan.frames.empty() ||
      plan.frames.size() != static_cast<std::size_t>(req.frame_count)) {
    out.error = "FFMPEG_PLAN_FRAME_MISMATCH";
    return out;
  }
  // Cross-check the plan's actual I spacing against the
  // requested GOP: a plan whose keyframes drifted from
  // the request must not silently produce arguments.
  int last_i = -1;
  int b_run = 0;
  for (const PlannedFrame& f : plan.frames) {
    if (f.kind == FrameKind::I) {
      if (last_i >= 0 && f.index - last_i != req.gop_frames) {
        out.error = "FFMPEG_PLAN_GOP_DRIFT";
        return out;
      }
      last_i = f.index;
      out.keyframe_frames.push_back(f.index);
      b_run = 0;
    } else if (f.kind == FrameKind::B) {
      out.bframes = std::max(out.bframes, ++b_run);
    } else {
      b_run = 0;
    }
  }
  if (out.keyframe_frames.empty() || out.keyframe_frames[0] != 0) {
    out.error = "FFMPEG_PLAN_NO_INITIAL_KEYFRAME";
    return out;
  }
  out.gop_frames = req.gop_frames;
  out.bitrate_bps =
      static_cast<std::int64_t>(std::llround(req.target_video_bitrate_bps));
  const std::int64_t maxrate = out.bitrate_bps * 3 / 2;
  const std::int64_t bufsize = out.bitrate_bps * 2;
  char fps_buf[32];
  std::snprintf(fps_buf, sizeof(fps_buf), "%.3f", req.fps);
  std::string force;
  for (std::size_t i = 0; i < out.keyframe_frames.size(); ++i) {
    if (i) force += "+";
    force += "eq(n," + std::to_string(out.keyframe_frames[i]) + ")";
  }
  out.args = {
      "-c:v", "libx264",
      "-pix_fmt", "yuv420p",
      "-r", fps_buf,
      "-g", std::to_string(out.gop_frames),
      "-keyint_min", std::to_string(out.gop_frames),
      "-sc_threshold", "0",
      "-bf", std::to_string(out.bframes),
      "-b:v", std::to_string(out.bitrate_bps),
      "-maxrate", std::to_string(maxrate),
      "-bufsize", std::to_string(bufsize),
      "-x264-params",
      "keyint=" + std::to_string(out.gop_frames) +
          ":min-keyint=" + std::to_string(out.gop_frames) +
          ":scenecut=0:bframes=" + std::to_string(out.bframes),
      "-force_key_frames", "expr:" + force,
  };
  if (req.audio_sample_rate > 0) {
    out.args.insert(out.args.end(),
                    {"-c:a", "aac",
                     "-b:a", std::to_string(static_cast<std::int64_t>(
                                 std::llround(req.audio_bitrate_bps))),
                     "-ar", std::to_string(req.audio_sample_rate),
                     "-ac", std::to_string(req.audio_channels)});
  } else {
    out.args.push_back("-an");
  }
  for (std::size_t i = 0; i < out.args.size(); ++i) {
    if (i) out.shell += " ";
    // Quote the force_key_frames expression for shell logs.
    if (out.args[i].rfind("expr:", 0) == 0)
      out.shell += "'" + out.args[i] + "'";
    else
      out.shell += out.args[i];
  }
  return out;
}

// ============================ M10+ ==========================
// Dissolve keyframe track: (time, weight-of-B) keys over
// one dissolve window, linked to the camera-cut track.
// Weight between keys is smoothstep-eased (matches the
// third-cut dissolve_weight curve family); outside the
// window the endpoint weights hold. Validation is named:
// non-monotonic keys, weights outside [0,1], a hard cut
// strictly inside the window, or a second dissolve cut
// overlapping the window are all rejected by name --
// the Sequencer must not stack transitions silently.
struct DissolveKeyframe {
  double t_s = 0.0;
  float weight_b = 0.0f;
};
struct DissolveTrack {
  std::string from_shot;
  std::string to_shot;
  std::vector<DissolveKeyframe> keys;  // sorted by t_s
  double window_start() const {
    return keys.empty() ? 0.0 : keys.front().t_s;
  }
  double window_end() const {
    return keys.empty() ? 0.0 : keys.back().t_s;
  }
};

inline std::string validate_dissolve_track(
    const DissolveTrack& track, const std::vector<CameraCut>& cuts) {
  if (track.keys.size() < 2) return "DISSOLVE_KEYS_TOO_FEW";
  if (track.from_shot.empty() || track.to_shot.empty() ||
      track.from_shot == track.to_shot)
    return "DISSOLVE_SHOTS_INVALID";
  for (std::size_t i = 0; i < track.keys.size(); ++i) {
    const DissolveKeyframe& k = track.keys[i];
    if (!(k.weight_b >= 0.0f && k.weight_b <= 1.0f))
      return "DISSOLVE_WEIGHT_OUT_OF_RANGE";
    if (i > 0 && !(k.t_s > track.keys[i - 1].t_s))
      return "DISSOLVE_KEYS_NON_MONOTONIC";
  }
  if (track.keys.front().weight_b != 0.0f ||
      track.keys.back().weight_b != 1.0f)
    return "DISSOLVE_ENDPOINT_WEIGHTS";
  const double t0 = track.window_start();
  const double t1 = track.window_end();
  for (const CameraCut& c : cuts) {
    const bool is_own_cut =
        c.transition == CutTransition::Dissolve &&
        c.shot == track.to_shot &&
        std::abs(c.at_s - t0) < 1e-9;
    if (is_own_cut) continue;
    if (c.transition == CutTransition::Hard) {
      if (c.at_s > t0 && c.at_s < t1)
        return "DISSOLVE_CUT_CONFLICT:" + c.shot;
    } else if (c.dissolve_s > 0.0) {
      const double c1 = c.at_s + c.dissolve_s;
      if (c.at_s < t1 && c1 > t0)
        return "DISSOLVE_OVERLAP_CONFLICT:" + c.shot;
    }
  }
  return "";
}

inline float dissolve_track_weight(const DissolveTrack& track, double t) {
  if (track.keys.empty()) return 0.0f;
  if (t <= track.keys.front().t_s) return track.keys.front().weight_b;
  if (t >= track.keys.back().t_s) return track.keys.back().weight_b;
  for (std::size_t i = 1; i < track.keys.size(); ++i) {
    if (t <= track.keys[i].t_s) {
      const DissolveKeyframe& a = track.keys[i - 1];
      const DissolveKeyframe& b = track.keys[i];
      const double u = (t - a.t_s) / (b.t_s - a.t_s);
      const double s = u * u * (3.0 - 2.0 * u);
      return static_cast<float>(a.weight_b +
                                (b.weight_b - a.weight_b) * s);
    }
  }
  return track.keys.back().weight_b;
}

// Deterministic frame snapshot hash over the linked
// tracks: per frame, active shot name + dissolve weight
// (quantized) folded into FNV-1a. Same inputs -> same
// hash across runs (tested); a moved keyframe changes it.
inline std::uint64_t dissolve_snapshot_hash(
    const DissolveTrack& track, const std::vector<CameraCut>& cuts,
    double fps, int frame_count) {
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    for (int i = 0; i < 8; ++i) {
      h ^= (v >> (i * 8)) & 0xffu;
      h *= 1099511628211ull;
    }
  };
  std::vector<CameraCut> sorted = cuts;
  std::sort(sorted.begin(), sorted.end(),
            [](const CameraCut& a, const CameraCut& b) {
              return a.at_s < b.at_s;
            });
  for (int f = 0; f < frame_count; ++f) {
    const double t = fps > 0.0 ? f / fps : 0.0;
    std::string shot = track.from_shot;
    for (const CameraCut& c : sorted)
      if (c.at_s <= t) shot = c.shot;
    for (char ch : shot) mix(static_cast<std::uint8_t>(ch));
    const float w = dissolve_track_weight(track, t);
    mix(static_cast<std::uint64_t>(std::llround(w * 100000.0f)));
    mix(static_cast<std::uint64_t>(f));
  }
  return h;
}

// ============================ M11+ ==========================
// Grass blade cards replacing pyramid stand-ins. The
// procedural alpha shape: N blades per card, each blade
// a tapered strip (wide at base, point at tip, slight
// lean); alpha(u,v) is 1 inside any blade silhouette.
// Card geometry is built from the same silhouette as
// tapered triangle strips (alpha-shaped geometry), so
// the CPU software rasterizer -- which has no alpha
// test path for these materials -- still renders blade
// silhouettes, not rectangles. The alpha function is
// the contract for the future textured-card path.
struct GrassBladeParams {
  int blades_per_card = 7;
  int cards_per_tuft = 3;   // crossed cards
  float width_m = 0.5f;     // tuft footprint
  float height_m = 0.45f;
  std::uint32_t seed = 1;
};
struct GrassCardStats {
  std::size_t triangles = 0;
  int blades = 0;
  float alpha_coverage = 0.0f;  // mean alpha over card UV
};

// Deterministic per-blade layout from the seed: blade i
// base offset in [0.06,0.94], height factor, lean, width.
inline void grass_blade_layout(const GrassBladeParams& p, int i,
                               float& base_u, float& height_f,
                               float& lean, float& half_w) {
  auto hash01 = [](std::uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15;
    x *= 0x846ca68bu; x ^= x >> 16;
    return static_cast<float>(x & 0xffffffu) / 16777216.0f;
  };
  const std::uint32_t s = p.seed * 2654435761u +
                          static_cast<std::uint32_t>(i) * 40503u;
  base_u = 0.06f + 0.88f * hash01(s ^ 0x9e3779b9u);
  height_f = 0.62f + 0.38f * hash01(s ^ 0x85ebca6bu);
  lean = (hash01(s ^ 0xc2b2ae35u) - 0.5f) * 0.35f;
  half_w = 0.016f + 0.014f * hash01(s ^ 0x27d4eb2fu);
}

// Alpha silhouette of one card in UV space (u across,
// v up, both [0,1]). Blade center drifts with lean*v^2,
// half-width tapers to 0 at the blade tip.
inline float grass_card_alpha(const GrassBladeParams& p, float u,
                              float v) {
  if (u < 0.0f || u > 1.0f || v < 0.0f || v > 1.0f) return 0.0f;
  for (int i = 0; i < p.blades_per_card; ++i) {
    float base_u, height_f, lean, half_w;
    grass_blade_layout(p, i, base_u, height_f, lean, half_w);
    if (v > height_f) continue;
    const float vv = v / height_f;
    const float center = base_u + lean * vv * vv;
    const float hw = half_w * (1.0f - vv) * (1.0f - vv * 0.35f);
    if (std::abs(u - center) <= hw) return 1.0f;
  }
  return 0.0f;
}

// Build crossed blade cards for one tuft at `pos`
// (ground point), rotated rot_y_deg. Each blade is a
// 2-segment tapered strip following its lean; normals
// face the card plane normal (double-sided in render
// via material; rasterizer culling noted in report).
inline GrassCardStats build_grass_blade_cards(
    Vec3 pos, float rot_y_deg, const GrassBladeParams& p,
    std::uint32_t material, std::vector<render::SoftTriangle>& tris) {
  GrassCardStats st;
  if (p.blades_per_card <= 0 || p.cards_per_tuft <= 0 ||
      !(p.width_m > 0.0f) || !(p.height_m > 0.0f))
    return st;
  // Alpha coverage by deterministic UV sampling.
  {
    int inside = 0;
    const int n = 64;
    for (int y = 0; y < n; ++y)
      for (int x = 0; x < n; ++x)
        if (grass_card_alpha(p, (x + 0.5f) / n, (y + 0.5f) / n) > 0.0f)
          ++inside;
    st.alpha_coverage = static_cast<float>(inside) / (n * n);
  }
  const float base_ang = rot_y_deg * 3.14159265f / 180.0f;
  for (int card = 0; card < p.cards_per_tuft; ++card) {
    const float ang = base_ang + 3.14159265f * card / p.cards_per_tuft;
    const Vec3 right{std::cos(ang), 0.0f, -std::sin(ang)};
    const Vec3 normal{std::sin(ang), 0.0f, std::cos(ang)};
    for (int i = 0; i < p.blades_per_card; ++i) {
      float base_u, height_f, lean, half_w;
      grass_blade_layout(p, i, base_u, height_f, lean, half_w);
      // Strip points at v = 0, 0.5, 1 of blade height.
      Vec3 left[3], right_p[3];
      for (int seg = 0; seg < 3; ++seg) {
        const float vv = seg * 0.5f;
        const float center_u = base_u + lean * vv * vv;
        const float hw = half_w * (1.0f - vv) * (1.0f - vv * 0.35f);
        const float y = pos.y + vv * height_f * p.height_m;
        auto at = [&](float u) {
          return pos + right * ((u - 0.5f) * p.width_m) +
                 Vec3{0.0f, y - pos.y, 0.0f};
        };
        left[seg] = at(center_u - hw);
        right_p[seg] = at(center_u + hw);
        left[seg].y = y;
        right_p[seg].y = y;
      }
      for (int seg = 0; seg < 2; ++seg) {
        const Vec3 quad[4] = {left[seg], right_p[seg],
                              right_p[seg + 1], left[seg + 1]};
        const int idx[2][3] = {{0, 1, 2}, {0, 2, 3}};
        for (const auto& q : idx) {
          render::SoftTriangle t;
          for (int k = 0; k < 3; ++k) {
            t.v[k] = quad[q[k]];
            t.n[k] = normal;
            t.uv[k] = Vec2{0.0f, 0.0f};
          }
          t.material = material;
          t.cast_shadow = false;
          tris.push_back(t);
          ++st.triangles;
        }
      }
      ++st.blades;
    }
  }
  return st;
}

}  // namespace wf::milestone
