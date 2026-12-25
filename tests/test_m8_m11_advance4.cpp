// M8/M9/M10+/M11+ advance fourth-cut tests (2026-12-25).
// CPU software layer only; real GPU NOT_VERIFIED,
// formal assets do not exist (formal_assets=0).
#include "catch_amalgamated.hpp"

#include <cmath>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance4.h"

using namespace wf;
using namespace wf::milestone;

namespace {
bool has_arg(const FfmpegX264Args& a, const std::string& flag,
             const std::string& value) {
  for (std::size_t i = 0; i + 1 < a.args.size(); ++i)
    if (a.args[i] == flag && a.args[i + 1] == value) return true;
  return false;
}
DissolveTrack sample_track() {
  DissolveTrack t;
  t.from_shot = "saltflat_wide";
  t.to_shot = "beach_anchor";
  t.keys = {{2.0, 0.0f}, {2.5, 0.35f}, {3.0, 1.0f}};
  return t;
}
}  // namespace

TEST_CASE("M9 ffmpeg args derive from encode plan", "[m9][advance4]") {
  EncodeRequest req;
  req.frame_count = 48;
  req.fps = 24.0;
  req.gop_frames = 12;
  req.target_video_bitrate_bps = 2'000'000.0;
  req.audio_sample_rate = 0;
  const EncodePlan plan = plan_encode(req);
  REQUIRE(plan.ok());
  const FfmpegX264Args a = ffmpeg_x264_args(req, plan);
  REQUIRE(a.ok());
  REQUIRE(a.gop_frames == 12);
  REQUIRE(a.keyframe_frames == std::vector<int>({0, 12, 24, 36}));
  REQUIRE(a.bframes == 3);  // plan pattern P B B B
  REQUIRE(has_arg(a, "-g", "12"));
  REQUIRE(has_arg(a, "-keyint_min", "12"));
  REQUIRE(has_arg(a, "-sc_threshold", "0"));
  REQUIRE(has_arg(a, "-bf", "3"));
  REQUIRE(has_arg(a, "-b:v", "2000000"));
  REQUIRE(has_arg(a, "-maxrate", "3000000"));
  REQUIRE(has_arg(a, "-bufsize", "4000000"));
  REQUIRE(a.shell.find("keyint=12:min-keyint=12:scenecut=0:bframes=3") !=
          std::string::npos);
  REQUIRE(a.shell.find("eq(n,0)+eq(n,12)+eq(n,24)+eq(n,36)") !=
          std::string::npos);
}

TEST_CASE("M9 plan change moves ffmpeg args", "[m9][advance4]") {
  EncodeRequest req;
  req.frame_count = 48;
  req.fps = 24.0;
  req.gop_frames = 24;
  req.target_video_bitrate_bps = 4'000'000.0;
  req.audio_sample_rate = 48000;
  const FfmpegX264Args a = ffmpeg_x264_args(req, plan_encode(req));
  REQUIRE(a.ok());
  REQUIRE(has_arg(a, "-g", "24"));
  REQUIRE(has_arg(a, "-b:v", "4000000"));
  REQUIRE(has_arg(a, "-maxrate", "6000000"));
  REQUIRE(a.keyframe_frames == std::vector<int>({0, 24}));
  REQUIRE(has_arg(a, "-c:a", "aac"));
  REQUIRE(has_arg(a, "-ar", "48000"));
}

TEST_CASE("M9 ffmpeg args reject drifted plan", "[m9][advance4]") {
  EncodeRequest req;
  req.frame_count = 48;
  req.gop_frames = 12;
  req.audio_sample_rate = 0;
  EncodePlan plan = plan_encode(req);
  REQUIRE(plan.ok());
  plan.frames[12].kind = FrameKind::P;  // keyframe moved off grid
  const FfmpegX264Args a = ffmpeg_x264_args(req, plan);
  REQUIRE_FALSE(a.ok());
  REQUIRE(a.error == "FFMPEG_PLAN_GOP_DRIFT");
  EncodePlan bad;
  bad.error = M9Error::InvalidGop;
  REQUIRE(ffmpeg_x264_args(req, bad).error == "FFMPEG_PLAN_INVALID");
}

TEST_CASE("M10 dissolve keyframe weight curve", "[m10][advance4]") {
  const DissolveTrack t = sample_track();
  REQUIRE(dissolve_track_weight(t, 1.0) == 0.0f);
  REQUIRE(dissolve_track_weight(t, 2.0) == 0.0f);
  REQUIRE(dissolve_track_weight(t, 2.5) == Catch::Approx(0.35f));
  REQUIRE(dissolve_track_weight(t, 3.0) == 1.0f);
  REQUIRE(dissolve_track_weight(t, 9.0) == 1.0f);
  // Smoothstep segment midpoint is the key average.
  REQUIRE(dissolve_track_weight(t, 2.25) == Catch::Approx(0.175f));
  float prev = -1.0f;
  for (int i = 0; i <= 100; ++i) {
    const float w = dissolve_track_weight(t, 2.0 + i * 0.01);
    REQUIRE(w >= prev);
    prev = w;
  }
}

TEST_CASE("M10 dissolve vs camera cut conflicts named",
          "[m10][advance4]") {
  const DissolveTrack t = sample_track();
  std::vector<CameraCut> own = {
      {0.0, "saltflat_wide", CutTransition::Hard, 0.0},
      {2.0, "beach_anchor", CutTransition::Dissolve, 1.0}};
  REQUIRE(validate_dissolve_track(t, own).empty());
  std::vector<CameraCut> hard_inside = own;
  hard_inside.push_back({2.6, "closeup", CutTransition::Hard, 0.0});
  REQUIRE(validate_dissolve_track(t, hard_inside) ==
          "DISSOLVE_CUT_CONFLICT:closeup");
  std::vector<CameraCut> overlap = own;
  overlap.push_back({2.8, "other", CutTransition::Dissolve, 1.0});
  REQUIRE(validate_dissolve_track(t, overlap) ==
          "DISSOLVE_OVERLAP_CONFLICT:other");
  // Hard cut exactly at window end is the next shot: allowed.
  std::vector<CameraCut> at_end = own;
  at_end.push_back({3.0, "closeup", CutTransition::Hard, 0.0});
  REQUIRE(validate_dissolve_track(t, at_end).empty());
  DissolveTrack bad = t;
  bad.keys[1].weight_b = 1.2f;
  REQUIRE(validate_dissolve_track(bad, own) ==
          "DISSOLVE_WEIGHT_OUT_OF_RANGE");
  bad = t;
  bad.keys[2].weight_b = 0.9f;
  REQUIRE(validate_dissolve_track(bad, own) ==
          "DISSOLVE_ENDPOINT_WEIGHTS");
  bad = t;
  bad.keys[1].t_s = 2.0;
  REQUIRE(validate_dissolve_track(bad, own) ==
          "DISSOLVE_KEYS_NON_MONOTONIC");
}

TEST_CASE("M10 dissolve snapshot hash deterministic", "[m10][advance4]") {
  const DissolveTrack t = sample_track();
  const std::vector<CameraCut> cuts = {
      {0.0, "saltflat_wide", CutTransition::Hard, 0.0},
      {2.0, "beach_anchor", CutTransition::Dissolve, 1.0}};
  const std::uint64_t h1 = dissolve_snapshot_hash(t, cuts, 24.0, 96);
  const std::uint64_t h2 = dissolve_snapshot_hash(t, cuts, 24.0, 96);
  REQUIRE(h1 == h2);
  DissolveTrack moved = t;
  moved.keys[1].t_s = 2.6;
  REQUIRE(dissolve_snapshot_hash(moved, cuts, 24.0, 96) != h1);
}

TEST_CASE("M11 grass blade alpha silhouette", "[m11][advance4]") {
  GrassBladeParams p;
  p.seed = 7;
  // Base row has blade pixels; top row only tallest tips.
  int base_inside = 0, top_inside = 0;
  for (int x = 0; x < 256; ++x) {
    if (grass_card_alpha(p, (x + 0.5f) / 256, 0.02f) > 0) ++base_inside;
    if (grass_card_alpha(p, (x + 0.5f) / 256, 0.99f) > 0) ++top_inside;
  }
  REQUIRE(base_inside > 10);
  REQUIRE(top_inside < base_inside);
  REQUIRE(grass_card_alpha(p, -0.1f, 0.5f) == 0.0f);
  REQUIRE(grass_card_alpha(p, 0.5f, 1.1f) == 0.0f);
  std::vector<render::SoftTriangle> tris;
  const GrassCardStats st =
      build_grass_blade_cards(Vec3{0, 0, 0}, 15.0f, p, 0, tris);
  // 3 cards x 7 blades x 2 segments x 2 triangles.
  REQUIRE(st.triangles == 84);
  REQUIRE(st.blades == 21);
  REQUIRE(tris.size() == 84);
  REQUIRE(st.alpha_coverage > 0.02f);
  REQUIRE(st.alpha_coverage < 0.45f);
  // Blade tips stay within tuft height, bases on ground.
  float ymax = 0.0f, ymin = 1e9f;
  for (const auto& t : tris)
    for (const Vec3& v : t.v) {
      ymax = std::max(ymax, v.y);
      ymin = std::min(ymin, v.y);
    }
  REQUIRE(ymin == Catch::Approx(0.0f));
  REQUIRE(ymax <= p.height_m + 1e-6f);
  REQUIRE(ymax > p.height_m * 0.6f);
  // Deterministic per seed; different seed differs.
  std::vector<render::SoftTriangle> tris2;
  build_grass_blade_cards(Vec3{0, 0, 0}, 15.0f, p, 0, tris2);
  REQUIRE(tris2[0].v[0].x == tris[0].v[0].x);
  GrassBladeParams p2 = p;
  p2.seed = 8;
  std::vector<render::SoftTriangle> tris3;
  build_grass_blade_cards(Vec3{0, 0, 0}, 15.0f, p2, 0, tris3);
  REQUIRE(tris3[0].v[0].x != tris[0].v[0].x);
}

TEST_CASE("M8 preset defaults are the sync authority",
          "[m8][advance4]") {
  // tools/m8_preset_sync.py checks these values against
  // tri gen / beach frag / Shader.metal / main.swift.
  const M8SunsetPreset preset;
  REQUIRE(preset.cloud_base_m == 300.0f);
  REQUIRE(preset.cloud_top_m == 620.0f);
  REQUIRE(preset.coverage == Catch::Approx(0.48f));
  REQUIRE(preset.sun_elevation_deg == Catch::Approx(2.6f));
  REQUIRE(preset.sun_azimuth_deg == Catch::Approx(-4.0f));
  REQUIRE(preset.march_steps == 64);
  REQUIRE(preset.light_steps == 8);
}
