// M9/M10+/M11+ advance seventh-cut tests (2026-12-25).
// CPU software layer only; real GPU NOT_VERIFIED,
// formal assets do not exist (formal_assets=0).
#include "catch_amalgamated.hpp"

#include <cmath>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance7.h"

using namespace wf;
using namespace wf::milestone;

namespace {
EncodeRequest req240_spike() {
  EncodeRequest req;
  req.frame_count = 240;
  req.fps = 24.0;
  req.gop_frames = 48;
  req.target_video_bitrate_bps = 2'000'000.0;
  req.audio_sample_rate = 0;
  req.complexity.assign(240, 1.0f);
  for (int i = 96; i < 144; ++i) req.complexity[i] = 6.0f;  // 6th-cut spike: gop2 ~12 Mbit
  return req;
}
CameraCut hard_cut(double at, const char* shot) {
  CameraCut c;
  c.at_s = at;
  c.shot = shot;
  c.transition = CutTransition::Hard;
  return c;
}
DissolveDocument doc_ab() {
  DissolveDocument doc;
  doc.cuts = {hard_cut(0.0, "saltflat_wide")};
  CameraCut dis;
  dis.at_s = 2.0;
  dis.shot = "beach_anchor";
  dis.transition = CutTransition::Dissolve;
  dis.dissolve_s = 1.0;
  doc.cuts.push_back(dis);
  doc.cuts.push_back(hard_cut(5.0, "diamond"));
  DissolveTrack t;
  t.from_shot = "saltflat_wide";
  t.to_shot = "beach_anchor";
  t.keys = {{2.0, 0.0f}, {2.5, 0.35f}, {3.0, 1.0f}};
  doc.tracks = {t};
  return doc;
}
std::vector<ShotFrameStream> streams_64x36(int frames) {
  std::vector<ShotFrameStream> out;
  for (const char* shot :
       {"saltflat_wide", "beach_anchor", "diamond"}) {
    ShotFrameStream s;
    s.shot = shot;
    for (int f = 0; f < frames; ++f)
      s.frames.push_back(synthetic_shot_frame(shot, 64, 36, f));
    out.push_back(std::move(s));
  }
  return out;
}
float sample_diff(const WeatherWindSample& a,
                  const WeatherWindSample& b) {
  float d = 0.0f;
  d = std::max(d, std::abs(a.wind_speed_ms - b.wind_speed_ms));
  d = std::max(d, std::abs(a.wind_dir_rad - b.wind_dir_rad));
  d = std::max(d, std::abs(a.gust_depth - b.gust_depth));
  d = std::max(d, std::abs(a.amplitude_m - b.amplitude_m));
  d = std::max(d, (a.direction - b.direction).length());
  return d;
}
}  // namespace

TEST_CASE("M9 spike GOP reallocated under cap total conserved",
          "[m9][advance7]") {
  const EncodeRequest req = req240_spike();
  const EncodePlan plan = plan_encode(req);
  REQUIRE(plan.ok());
  // Sixth-cut starting point: gop2 over cap.
  const GopBitsTable before =
      vbv_budget_table(req, plan, FfmpegVbvProfile{});
  REQUIRE(before.rows[2].budget_bits > 11'990'000);
  REQUIRE(before.rows[2].budget_bits < 12'010'000);
  REQUIRE(before.rows[2].cap_bits == 6'800'000);
  REQUIRE(before.rows[2].overrun);

  const GopReallocResult r =
      vbv_reallocate_plan(req, plan, FfmpegVbvProfile{});
  REQUIRE(r.ok());
  REQUIRE(r.rows.size() == 5);
  REQUIRE(r.all_within_cap());
  REQUIRE(r.total_before_bits == plan.total_video_bits);
  REQUIRE(r.total_after_bits == r.total_before_bits);
  REQUIRE(r.moved_bits ==
          before.rows[2].budget_bits - 6'800'000);
  // Spike pressed exactly to cap; grid verbatim.
  REQUIRE(r.rows[2].clamped);
  REQUIRE(r.rows[2].after_bits == 6'800'000);
  for (int i = 0; i < 5; ++i) {
    REQUIRE(r.rows[i].gop_index == i);
    REQUIRE(r.rows[i].first_frame == i * 48);
    REQUIRE(r.rows[i].frame_count == 48);
    REQUIRE(r.rows[i].after_bits <= r.rows[i].cap_bits);
    if (i != 2) {
      REQUIRE(!r.rows[i].clamped);
      REQUIRE(r.rows[i].after_bits > r.rows[i].before_bits);
    }
  }
  // Equal-complexity receivers split the excess equally
  // (within integer rounding of 1 bit).
  std::int64_t lo = r.rows[0].after_bits - r.rows[0].before_bits;
  std::int64_t hi = lo;
  for (int i : {1, 3, 4}) {
    const std::int64_t gain =
        r.rows[i].after_bits - r.rows[i].before_bits;
    lo = std::min(lo, gain);
    hi = std::max(hi, gain);
  }
  REQUIRE(hi - lo <= 1);
  REQUIRE(4 * lo <= r.moved_bits);
  REQUIRE(r.moved_bits <= 4 * hi);
}

TEST_CASE("M9 realloc applied to plan frames grid preserved",
          "[m9][advance7]") {
  const EncodeRequest req = req240_spike();
  const EncodePlan plan = plan_encode(req);
  const GopReallocResult r =
      vbv_reallocate_plan(req, plan, FfmpegVbvProfile{});
  REQUIRE(r.ok());
  EncodePlan adjusted;
  REQUIRE(vbv_apply_realloc_to_plan(plan, r, adjusted).empty());
  REQUIRE(adjusted.frames.size() == plan.frames.size());
  REQUIRE(adjusted.total_video_bits == plan.total_video_bits);
  std::vector<std::int64_t> gop_sum(5, 0);
  for (std::size_t i = 0; i < plan.frames.size(); ++i) {
    REQUIRE(adjusted.frames[i].index == plan.frames[i].index);
    REQUIRE(adjusted.frames[i].kind == plan.frames[i].kind);
    REQUIRE(adjusted.frames[i].gop_index ==
            plan.frames[i].gop_index);
    REQUIRE(adjusted.frames[i].bits_budget >= 0);
    gop_sum[static_cast<std::size_t>(
        adjusted.frames[i].gop_index)] +=
        adjusted.frames[i].bits_budget;
  }
  for (int i = 0; i < 5; ++i)
    REQUIRE(gop_sum[i] == r.rows[i].after_bits);
  // Keyframe grid identical.
  for (int f = 0; f < 240; f += 48)
    REQUIRE(adjusted.frames[f].kind == FrameKind::I);
}

TEST_CASE("M9 realloc proportional water-filling and identity",
          "[m9][advance7]") {
  // Receivers complexity 1 vs 3 split excess 1:3.
  const std::vector<GopReallocInput> in = {
      {0, 0, 48, 10.0, 10'000'000, 6'000'000},
      {1, 48, 48, 1.0, 1'000'000, 6'000'000},
      {2, 96, 48, 3.0, 1'000'000, 6'000'000},
  };
  const GopReallocResult r = vbv_reallocate_gop_budgets(in);
  REQUIRE(r.ok());
  REQUIRE(r.all_within_cap());
  REQUIRE(r.total_after_bits == 12'000'000);
  REQUIRE(r.rows[0].after_bits == 6'000'000);
  REQUIRE(r.rows[1].after_bits == 2'000'000);  // +1M
  REQUIRE(r.rows[2].after_bits == 4'000'000);  // +3M

  // Water-filling: high-complexity receiver fills to cap,
  // leftover re-spreads to the remaining receiver.
  const std::vector<GopReallocInput> wf = {
      {0, 0, 48, 10.0, 10'000'000, 6'000'000},
      {1, 48, 48, 100.0, 5'900'000, 6'000'000},
      {2, 96, 48, 1.0, 0, 6'000'000},
  };
  const GopReallocResult w = vbv_reallocate_gop_budgets(wf);
  REQUIRE(w.ok());
  REQUIRE(w.all_within_cap());
  REQUIRE(w.total_after_bits == 15'900'000);
  REQUIRE(w.rows[1].filled);
  REQUIRE(w.rows[1].after_bits == 6'000'000);
  REQUIRE(w.rows[2].after_bits == 3'900'000);

  // Tight feasible: total == total cap, everything at cap.
  const std::vector<GopReallocInput> tight = {
      {0, 0, 48, 5.0, 10'000'000, 6'000'000},
      {1, 48, 48, 1.0, 0, 4'000'000},
  };
  const GopReallocResult t = vbv_reallocate_gop_budgets(tight);
  REQUIRE(t.ok());
  REQUIRE(t.rows[0].after_bits == 6'000'000);
  REQUIRE(t.rows[1].after_bits == 4'000'000);

  // No overrun: identity, nothing moved.
  const std::vector<GopReallocInput> calm = {
      {0, 0, 48, 2.0, 2'000'000, 6'800'000},
      {1, 48, 48, 3.0, 3'000'000, 6'800'000},
  };
  const GopReallocResult c = vbv_reallocate_gop_budgets(calm);
  REQUIRE(c.ok());
  REQUIRE(c.moved_bits == 0);
  REQUIRE(c.rows[0].after_bits == 2'000'000);
  REQUIRE(c.rows[1].after_bits == 3'000'000);
}

TEST_CASE("M9 realloc infeasible and invalid named refusals",
          "[m9][advance7]") {
  const std::vector<GopReallocInput> over = {
      {0, 0, 48, 5.0, 10'000'000, 6'000'000},
      {1, 48, 48, 1.0, 0, 3'000'000},
  };
  const GopReallocResult r = vbv_reallocate_gop_budgets(over);
  REQUIRE(!r.ok());
  REQUIRE(r.error.rfind(
              "VBV_REALLOC_INFEASIBLE_TOTAL_EXCEEDS_CAP:", 0) == 0);
  REQUIRE(r.rows.empty());

  REQUIRE(vbv_reallocate_gop_budgets({}).error ==
          "VBV_REALLOC_INPUT_EMPTY");
  const std::vector<GopReallocInput> bad_cx = {
      {0, 0, 48, 0.0, 1'000'000, 6'000'000}};
  REQUIRE(vbv_reallocate_gop_budgets(bad_cx).error ==
          "VBV_REALLOC_INPUT_INVALID:gop0");
  const std::vector<GopReallocInput> overlap = {
      {0, 0, 48, 1.0, 1'000'000, 6'000'000},
      {1, 24, 48, 1.0, 1'000'000, 6'000'000}};
  REQUIRE(vbv_reallocate_gop_budgets(overlap).error ==
          "VBV_REALLOC_GRID_INVALID:gop1");
}

TEST_CASE("M10 linear blend endpoints exact midpoint linear",
          "[m10][advance7]") {
  RgbFrame black{2, 1, {0, 0, 0, 10, 128, 255}};
  RgbFrame white{2, 1, {255, 255, 255, 200, 30, 0}};
  const BlendResult at0 = blend_frames_linear(black, white, 0.0f);
  REQUIRE(at0.ok());
  REQUIRE(at0.frame.rgb == black.rgb);  // byte-exact
  const BlendResult at1 = blend_frames_linear(black, white, 1.0f);
  REQUIRE(at1.frame.rgb == white.rgb);
  // Linear-light midpoint of black/white is ~188, not 128:
  // proof the mix is not in sRGB byte space.
  const BlendResult mid = blend_frames_linear(black, white, 0.5f);
  REQUIRE(mid.ok());
  REQUIRE(mid.frame.rgb[0] >= 186);
  REQUIRE(mid.frame.rgb[0] <= 190);
  // sRGB round-trip identity for all byte values at w=0.5
  // against itself.
  RgbFrame ramp{256, 1, {}};
  for (int i = 0; i < 256; ++i) {
    ramp.rgb.push_back(static_cast<std::uint8_t>(i));
    ramp.rgb.push_back(static_cast<std::uint8_t>(255 - i));
    ramp.rgb.push_back(static_cast<std::uint8_t>(i));
  }
  const BlendResult self = blend_frames_linear(ramp, ramp, 0.5f);
  REQUIRE(self.frame.rgb == ramp.rgb);
  // Named refusals.
  RgbFrame other{4, 1, std::vector<std::uint8_t>(12, 0)};
  REQUIRE(blend_frames_linear(black, other, 0.5f).error ==
          "BLEND_DIMENSION_MISMATCH");
  REQUIRE(blend_frames_linear(black, white, 1.5f).error ==
          "BLEND_WEIGHT_OUT_OF_RANGE");
  RgbFrame broken{2, 2, {0, 0, 0}};
  REQUIRE(blend_frames_linear(broken, white, 0.5f).error ==
          "BLEND_FRAME_SIZE_INVALID");
}

TEST_CASE("M10 dissolve execution blends cuts hash determinism",
          "[m10][advance7]") {
  const std::vector<ShotFrameStream> streams = streams_64x36(168);
  const DissolveExecution ex = execute_dissolve_playback(
      doc_ab(), 24.0, 168, "saltflat_wide", streams);
  REQUIRE(ex.ok());
  REQUIRE(ex.frames.size() == 168);
  REQUIRE(ex.frames[0].width == 64);
  REQUIRE(ex.frames[0].height == 36);
  // Pre-dissolve frames byte-equal source A; dissolve-begin
  // frame weight 0 still byte-equal A.
  REQUIRE(ex.frames[24].rgb == streams[0].frames[24].rgb);
  REQUIRE(ex.frames[48].rgb == streams[0].frames[48].rgb);
  // Mid-dissolve frame 60 (weight 0.35): equals direct
  // blend of the two source frames, differs from both.
  const BlendResult expect = blend_frames_linear(
      streams[0].frames[60], streams[1].frames[60], 0.35f);
  REQUIRE(expect.ok());
  REQUIRE(ex.frames[60].rgb == expect.frame.rgb);
  REQUIRE(ex.frames[60].rgb != streams[0].frames[60].rgb);
  REQUIRE(ex.frames[60].rgb != streams[1].frames[60].rgb);
  // Dissolve end frame 72: only shot B, byte-exact.
  REQUIRE(ex.frames[72].rgb == streams[1].frames[72].rgb);
  // Hard cut exact switch: 119 = beach, 120 = diamond.
  REQUIRE(ex.frames[119].rgb == streams[1].frames[119].rgb);
  REQUIRE(ex.frames[120].rgb == streams[2].frames[120].rgb);
  // Double run: identical sequence + per-frame hashes.
  const DissolveExecution ex2 = execute_dissolve_playback(
      doc_ab(), 24.0, 168, "saltflat_wide", streams);
  REQUIRE(ex2.hash == ex.hash);
  REQUIRE(ex2.frame_hashes == ex.frame_hashes);
  // Moved weight key changes composited hash; frames
  // outside the dissolve window stay identical.
  DissolveDocument moved = doc_ab();
  moved.tracks[0].keys[1].weight_b = 0.55f;
  const DissolveExecution ex3 = execute_dissolve_playback(
      moved, 24.0, 168, "saltflat_wide", streams);
  REQUIRE(ex3.ok());
  REQUIRE(ex3.hash != ex.hash);
  REQUIRE(ex3.frame_hashes[24] == ex.frame_hashes[24]);
  REQUIRE(ex3.frame_hashes[60] != ex.frame_hashes[60]);
  REQUIRE(ex3.frame_hashes[120] == ex.frame_hashes[120]);
  // Missing shot named.
  std::vector<ShotFrameStream> partial = {streams[0]};
  const DissolveExecution bad = execute_dissolve_playback(
      doc_ab(), 24.0, 168, "saltflat_wide", partial);
  REQUIRE(bad.error == "BLEND_SHOT_MISSING:beach_anchor");
}

TEST_CASE("M11 ice material graph params absorption evaluated",
          "[m11][advance7]") {
  const IceMaterialParams p;
  const IceMaterialBinding b = make_ice_material_binding(p);
  REQUIRE(b.ok());
  REQUIRE(b.graph.validate() == render::MatError::Ok);
  render::MatEvalContext ctx;
  const render::MaterialGraph::Result res = b.graph.evaluate(ctx);
  REQUIRE(res.error == render::MatError::Ok);
  // Basecolor / roughness pass through the parameter nodes.
  REQUIRE(std::abs(res.pbr.basecolor.x - p.base_albedo.x) < 1e-6f);
  REQUIRE(std::abs(res.pbr.roughness - p.roughness) < 1e-6f);
  // Emissive = sun * strength * exp(-sigma * thickness),
  // computed by the graph Power/Multiply chain.
  const Vec3 absorb = p.absorption();
  REQUIRE(std::abs(res.pbr.emissive.x -
                   p.sun_color.x * p.transmission_strength *
                       absorb.x) < 1e-5f);
  REQUIRE(std::abs(res.pbr.emissive.y -
                   p.sun_color.y * p.transmission_strength *
                       absorb.y) < 1e-5f);
  REQUIRE(std::abs(res.pbr.emissive.z -
                   p.sun_color.z * p.transmission_strength *
                       absorb.z) < 1e-5f);
  // Red absorbed first: transmitted tint is blue-shifted.
  REQUIRE(absorb.z > absorb.y);
  REQUIRE(absorb.y > absorb.x);
  REQUIRE(res.pbr.emissive.z / p.sun_color.z >
          res.pbr.emissive.x / p.sun_color.x);
  // Thicker ice transmits less through the graph.
  IceMaterialParams thick = p;
  thick.thickness_m = 2.5f;
  const IceMaterialBinding bt = make_ice_material_binding(thick);
  REQUIRE(bt.ok());
  const auto res_t = bt.graph.evaluate(ctx);
  REQUIRE(res_t.pbr.emissive.z < res.pbr.emissive.z);
  REQUIRE(res_t.pbr.emissive.x < res.pbr.emissive.x);
  // Zero thickness: full sun*strength, no absorption.
  IceMaterialParams thin = p;
  thin.thickness_m = 0.0f;
  const auto res_0 =
      make_ice_material_binding(thin).graph.evaluate(ctx);
  REQUIRE(std::abs(res_0.pbr.emissive.z -
                   p.sun_color.z * p.transmission_strength) <
          1e-5f);
  // Stronger sigma (dirtier ice) transmits less.
  IceMaterialParams dirty = p;
  dirty.sigma_per_m = Vec3{5.2f, 2.3f, 1.1f};
  const auto res_d =
      make_ice_material_binding(dirty).graph.evaluate(ctx);
  REQUIRE(res_d.pbr.emissive.z < res.pbr.emissive.z);
  // GLSL text generation still works over the binding.
  const auto code = b.graph.generate_glsl();
  REQUIRE(code.error == render::MatError::Ok);
  REQUIRE(code.code.find("pow(") != std::string::npos);
  // Shade through material params matches advance6 shade
  // with the same thickness/sigma.
  const Vec3 n{0, 0, 1}, view{0, 0, 1}, sun{0, 0.2f, -1};
  const Vec3 via_material = ice_material_shade(p, n, view, sun);
  const Vec3 via_adv6 = ice_translucency_shade(
      n, view, sun, p.to_shade_params());
  REQUIRE(via_material.x == via_adv6.x);
  REQUIRE(via_material.z == via_adv6.z);
  REQUIRE(via_material.z > via_material.x);
  // Invalid params named.
  IceMaterialParams bad = p;
  bad.thickness_m = -1.0f;
  REQUIRE(make_ice_material_binding(bad).error ==
          "ICE_MATERIAL_PARAM_INVALID");
  bad = p;
  bad.sigma_per_m.y = -0.5f;
  REQUIRE(make_ice_material_binding(bad).error ==
          "ICE_MATERIAL_PARAM_INVALID");
}

TEST_CASE("M11 periodic weather closure t vs t+16 multi-sample",
          "[m11][advance7]") {
  WeatherLoopParams p;
  REQUIRE(p.validate().empty());
  // Weather really varies inside the loop (not a constant
  // function passing closure trivially).
  const WeatherWindSample s0 = weather_wind_sample_at(0.0, p);
  const WeatherWindSample s4 = weather_wind_sample_at(4.0, p);
  const WeatherWindSample s9 = weather_wind_sample_at(9.3, p);
  REQUIRE(sample_diff(s0, s4) > 0.05f);
  REQUIRE(sample_diff(s0, s9) > 0.05f);
  // Closure at many sample points, incl. negative t and
  // two loops out; integer cycles identical too.
  float worst = 0.0f;
  for (int i = 0; i < 64; ++i) {
    const double t = -3.7 + i * 0.531;
    const WeatherWindSample a = weather_wind_sample_at(t, p);
    const WeatherWindSample b = weather_wind_sample_at(t + 16.0, p);
    const WeatherWindSample c = weather_wind_sample_at(t + 32.0, p);
    worst = std::max(worst, sample_diff(a, b));
    worst = std::max(worst, sample_diff(a, c));
    REQUIRE(a.cycles_per_loop == b.cycles_per_loop);
    REQUIRE(a.gust_cycles == b.gust_cycles);
  }
  REQUIRE(worst < 1e-6f);
  // Gust depth stays in range; speed never negative even
  // with swing larger than base.
  WeatherLoopParams wild = p;
  wild.base_speed_ms = 1.0f;
  wild.speed_swing_ms = 6.0f;
  for (int i = 0; i < 128; ++i) {
    const WeatherWindSample s =
        weather_wind_sample_at(i * 0.125, wild);
    REQUIRE(s.wind_speed_ms >= 0.0f);
    REQUIRE(s.gust_depth >= 0.0f);
    REQUIRE(s.gust_depth <= 0.95f);
  }
  // Invalid params named.
  WeatherLoopParams bad = p;
  bad.loop_s = 0.0;
  REQUIRE(bad.validate() == "WEATHER_LOOP_PARAM_INVALID");
}

TEST_CASE("M11 mid-loop weather change schedule still closed",
          "[m11][advance7]") {
  PeriodicWeatherSchedule sched;
  sched.loop_s = 16.0;
  WeatherLoopParams calm;
  calm.base_speed_ms = 2.0f;
  calm.speed_swing_ms = 0.5f;
  calm.base_dir_rad = 0.3f;
  WeatherLoopParams storm;
  storm.base_speed_ms = 14.0f;
  storm.speed_swing_ms = 3.0f;
  storm.base_dir_rad = 2.1f;
  storm.gust_base = 0.7f;
  sched.segments = {{0.0, calm}, {0.5, storm}};  // change at 8 s
  REQUIRE(sched.validate().empty());
  // The change really happens mid-loop.
  REQUIRE(sched.sample_at(4.0).wind_speed_ms < 4.0f);
  REQUIRE(sched.sample_at(12.0).wind_speed_ms > 10.0f);
  // Closure across the change, many points both sides.
  float worst = 0.0f;
  for (int i = 0; i < 96; ++i) {
    const double t = i * 0.337 - 2.0;
    worst = std::max(
        worst, sample_diff(sched.sample_at(t),
                           sched.sample_at(t + 16.0)));
  }
  REQUIRE(worst < 1e-6f);
  // Grass offset closure under the changing weather.
  float worst_off = 0.0f;
  for (double t : {0.0, 1.3, 5.33, 7.9, 8.1, 11.9, 15.7}) {
    for (Vec3 tuft : {Vec3{0, 0, 0}, Vec3{1.2f, 0, -0.6f},
                      Vec3{-3.0f, 0, 2.5f}}) {
      const Vec3 a =
          grass_wind_offset_periodic(tuft, 1.0f, t, sched);
      const Vec3 b =
          grass_wind_offset_periodic(tuft, 1.0f, t + 16.0, sched);
      worst_off = std::max(worst_off, (a - b).length());
    }
  }
  REQUIRE(worst_off < 1e-6f);
  // Storm half sways more than calm half (excursion max).
  float max_calm = 0.0f, max_storm = 0.0f;
  for (int i = 0; i < 80; ++i) {
    max_calm = std::max(
        max_calm, grass_wind_offset_periodic(Vec3{0, 0, 0}, 1.0f,
                                             i * 0.1, sched)
                      .length());
    max_storm = std::max(
        max_storm,
        grass_wind_offset_periodic(Vec3{0, 0, 0}, 1.0f,
                                   8.0 + i * 0.1, sched)
            .length());
  }
  REQUIRE(max_storm > max_calm * 1.5f);
  // Invalid schedule named.
  PeriodicWeatherSchedule bad = sched;
  bad.segments[1].start_phase = 1.5;
  REQUIRE(bad.validate() == "WEATHER_SCHEDULE_INVALID");
}

TEST_CASE("M11 sway amplitude monotone in wind speed",
          "[m11][advance7]") {
  float prev = -1.0f;
  for (float speed = 0.0f; speed <= 30.0f; speed += 0.5f) {
    const float amp = weather_wind_amplitude(speed);
    REQUIRE(amp >= prev);
    prev = amp;
  }
  // Strictly increasing below the cap, flat at the cap.
  REQUIRE(weather_wind_amplitude(2.0f) <
          weather_wind_amplitude(7.5f));
  REQUIRE(weather_wind_amplitude(7.5f) <
          weather_wind_amplitude(14.0f));
  const WeatherWindMapping m;
  REQUIRE(weather_wind_amplitude(100.0f) == m.max_amplitude_m);
  REQUIRE(weather_wind_amplitude(100.0f) ==
          weather_wind_amplitude(50.0f));
  // Sampled amplitude follows sampled speed monotonically
  // across the periodic weather (pairwise check).
  WeatherLoopParams p;
  std::vector<WeatherWindSample> samples;
  for (int i = 0; i < 64; ++i)
    samples.push_back(weather_wind_sample_at(i * 0.25, p));
  for (const WeatherWindSample& a : samples)
    for (const WeatherWindSample& b : samples)
      if (a.wind_speed_ms < b.wind_speed_ms - 1e-6f)
        REQUIRE(a.amplitude_m <= b.amplitude_m + 1e-9f);
}
