// M8/M9/M10+/M11+ advance sixth-cut tests (2026-12-25).
// CPU software layer only; real GPU NOT_VERIFIED,
// formal assets do not exist (formal_assets=0).
#include "catch_amalgamated.hpp"

#include <cmath>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance6.h"

using namespace wf;
using namespace wf::milestone;

namespace {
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
EncodeRequest req240() {
  EncodeRequest req;
  req.frame_count = 240;
  req.fps = 24.0;
  req.gop_frames = 48;
  req.target_video_bitrate_bps = 2'000'000.0;
  req.audio_sample_rate = 0;
  return req;
}
}  // namespace

TEST_CASE("M9 strict VBV GOP budget table uniform plan passes",
          "[m9][advance6]") {
  const EncodeRequest req = req240();
  const EncodePlan plan = plan_encode(req);
  REQUIRE(plan.ok());
  const GopBitsTable t =
      vbv_budget_table(req, plan, FfmpegVbvProfile{});
  REQUIRE(t.ok());
  REQUIRE(t.rows.size() == 5);
  REQUIRE(t.maxrate_bps == 3'000'000);
  REQUIRE(t.bufsize_bits == 800'000);
  std::int64_t sum = 0;
  for (const GopBitsRow& r : t.rows) {
    REQUIRE(r.frame_count == 48);
    // cap = bufsize + maxrate * 2 s
    REQUIRE(r.cap_bits == 800'000 + 6'000'000);
    REQUIRE(!r.overrun);
    sum += r.budget_bits;
  }
  REQUIRE(sum == plan.total_video_bits);
}

TEST_CASE("M9 complexity spike GOP budget overrun named",
          "[m9][advance6]") {
  EncodeRequest req = req240();
  req.complexity.assign(240, 1.0f);
  for (int i = 96; i < 144; ++i) req.complexity[i] = 14.0f;
  const EncodePlan plan = plan_encode(req);
  REQUIRE(plan.ok());
  const GopBitsTable t =
      vbv_budget_table(req, plan, FfmpegVbvProfile{});
  REQUIRE(t.error.empty());
  REQUIRE(!t.ok());
  REQUIRE(t.violations.size() == 1);
  REQUIRE(t.violations[0].rfind("VBV_GOP_BUDGET_OVERRUN:gop2 ",
                                0) == 0);
  REQUIRE(t.rows[2].overrun);
  REQUIRE(t.rows[2].budget_bits > t.rows[2].cap_bits);
  // Looser profile (bufsize 2x, the pre-strict derivation)
  // raises the cap: profile choice is visible in the table.
  FfmpegVbvProfile loose;
  loose.bufsize_bitrate_factor = 2.0;
  const GopBitsTable lt = vbv_budget_table(req, plan, loose);
  REQUIRE(lt.rows[2].cap_bits > t.rows[2].cap_bits);
}

TEST_CASE("M9 measured GOP table groups by keyframe boundaries",
          "[m9][advance6]") {
  std::vector<std::int64_t> bits(240, 20'000);
  const std::vector<int> keys = {0, 48, 72, 96, 144, 168, 192};
  const GopBitsTable t = vbv_measured_gop_table(
      bits, keys, 24.0, 3'000'000, 800'000);
  REQUIRE(t.ok());
  REQUIRE(t.rows.size() == 7);
  REQUIRE(t.rows[1].frame_count == 24);  // cut-shortened GOP
  REQUIRE(t.rows[1].first_frame == 48);
  REQUIRE(t.rows[1].cap_bits == 800'000 + 3'000'000);
  // Spike measured bits in GOP 3 (frames 96..143) overrun.
  for (int i = 96; i < 144; ++i) bits[i] = 200'000;
  const GopBitsTable bad = vbv_measured_gop_table(
      bits, keys, 24.0, 3'000'000, 800'000);
  REQUIRE(!bad.ok());
  REQUIRE(bad.violations.size() == 1);
  REQUIRE(bad.violations[0].rfind(
              "VBV_GOP_MEASURED_OVERRUN:gop3 ", 0) == 0);
  // No initial keyframe named.
  const GopBitsTable nokey = vbv_measured_gop_table(
      bits, {48, 96}, 24.0, 3'000'000, 800'000);
  REQUIRE(nokey.error == "VBV_MEASURED_NO_INITIAL_KEYFRAME");
}

TEST_CASE("M10 dissolve document playback frames and events",
          "[m10][advance6]") {
  const DissolvePlayback pb =
      evaluate_dissolve_document(doc_ab(), 24.0, 168,
                                 "saltflat_wide");
  REQUIRE(pb.ok());
  REQUIRE(pb.frames.size() == 168);
  // Before dissolve: single shot.
  REQUIRE(pb.frames[24].shot_a == "saltflat_wide");
  REQUIRE(!pb.frames[24].dissolving);
  REQUIRE(pb.frames[24].weight_b == 0.0f);
  // Dissolve begin frame 48, mid frame 60 weight at key.
  REQUIRE(pb.frames[48].events ==
          std::vector<std::string>{"dissolve_begin:beach_anchor"});
  REQUIRE(pb.frames[48].dissolving);
  REQUIRE(pb.frames[60].shot_a == "saltflat_wide");
  REQUIRE(pb.frames[60].shot_b == "beach_anchor");
  REQUIRE(std::abs(pb.frames[60].weight_b - 0.35f) < 1e-6f);
  // Dissolve end frame 72: new shot only.
  REQUIRE(pb.frames[72].events ==
          std::vector<std::string>{"dissolve_end:beach_anchor"});
  REQUIRE(!pb.frames[72].dissolving);
  REQUIRE(pb.frames[72].shot_a == "beach_anchor");
  // Hard cut frame 120.
  REQUIRE(pb.frames[120].events ==
          std::vector<std::string>{"cut:diamond"});
  REQUIRE(pb.frames[120].shot_a == "diamond");
  // Weight monotonic inside the window.
  for (int f = 49; f < 72; ++f)
    REQUIRE(pb.frames[f].weight_b >= pb.frames[f - 1].weight_b);
  // Deterministic hash; moved key changes it.
  const DissolvePlayback pb2 =
      evaluate_dissolve_document(doc_ab(), 24.0, 168,
                                 "saltflat_wide");
  REQUIRE(pb.hash == pb2.hash);
  DissolveDocument moved = doc_ab();
  moved.tracks[0].keys[1].t_s = 2.6;
  const DissolvePlayback pb3 =
      evaluate_dissolve_document(moved, 24.0, 168,
                                 "saltflat_wide");
  REQUIRE(pb3.ok());
  REQUIRE(pb3.hash != pb.hash);
}

TEST_CASE("M10 playback rejects off-grid cut and invalid doc",
          "[m10][advance6]") {
  DissolveDocument doc = doc_ab();
  doc.cuts.push_back(hard_cut(6.02, "offgrid"));
  const DissolvePlayback pb =
      evaluate_dissolve_document(doc, 24.0, 192, "saltflat_wide");
  REQUIRE(pb.error == "CUT_OFF_FRAME_GRID:offgrid");
  DissolveDocument bad = doc_ab();
  bad.tracks[0].keys[1].weight_b = 1.5f;
  const DissolvePlayback pb2 =
      evaluate_dissolve_document(bad, 24.0, 168, "saltflat_wide");
  REQUIRE(pb2.error == "DISSOLVE_WEIGHT_OUT_OF_RANGE");
}

TEST_CASE("M10 merged playback Sequencer plus dissolve hash",
          "[m10][advance6]") {
  Sequencer seq;
  SeqClip cam;
  cam.name = "cam";
  cam.kind = TrackKind::Camera;
  cam.start_s = 0.0;
  cam.end_s = 7.0;
  cam.channels["pos.x"] = {{0.0, 0.0}, {7.0, 3.5}};
  cam.channels["fov_deg"] = {{0.0, 52.0}, {7.0, 40.0}};
  seq.clips = {cam};
  const MergedPlayback mp =
      evaluate_merged_playback(seq, doc_ab(), 24.0, 168,
                               "saltflat_wide");
  REQUIRE(mp.ok());
  REQUIRE(mp.frames.size() == 168);
  REQUIRE(std::abs(mp.frames[0].seq.camera_pos.x) < 1e-6f);
  REQUIRE(mp.frames[167].seq.camera_pos.x > 3.4f);
  REQUIRE(mp.frames[60].dissolve.dissolving);
  const MergedPlayback mp2 =
      evaluate_merged_playback(seq, doc_ab(), 24.0, 168,
                               "saltflat_wide");
  REQUIRE(mp.hash == mp2.hash);
  // Sequencer change alone changes merged hash.
  Sequencer seq2 = seq;
  seq2.clips[0].channels["pos.x"][1].value = 4.0;
  const MergedPlayback mp3 =
      evaluate_merged_playback(seq2, doc_ab(), 24.0, 168,
                               "saltflat_wide");
  REQUIRE(mp3.hash != mp.hash);
  // Per-frame hashes distinct across the dissolve.
  REQUIRE(mp.frames[48].hash != mp.frames[60].hash);
}

TEST_CASE("M11 ice translucency backlight and absorption",
          "[m11][advance6]") {
  const IceTranslucencyParams p;
  const Vec3 n{0, 0, 1};
  const Vec3 view{0, 0, 1};        // camera in front
  const Vec3 sun_behind{0, 0.2f, -1};  // sun behind the chunk
  const Vec3 sun_front{0, 0.2f, 1};
  const Vec3 back =
      ice_translucency_shade(n, view, sun_behind, p);
  const Vec3 front =
      ice_translucency_shade(n, view, sun_front, p);
  // Looking toward the sun through ice transmits: brighter
  // and blue-shifted (red absorbed first).
  REQUIRE(back.z > front.z);
  REQUIRE(back.z > back.x);
  // Thickness proxy: facing = full depth, grazing = thin.
  REQUIRE(std::abs(ice_thickness_proxy(n, view, 0.85f) - 0.85f) <
          1e-6f);
  REQUIRE(ice_thickness_proxy(n, Vec3{1, 0, 0}, 0.85f) < 0.01f);
  // Thicker chunk transmits less.
  IceTranslucencyParams thick = p;
  thick.max_thickness_m = 2.5f;
  const Vec3 back_thick =
      ice_translucency_shade(n, view, sun_behind, thick);
  REQUIRE(back_thick.z < back.z);
  // Deterministic.
  const Vec3 back2 =
      ice_translucency_shade(n, view, sun_behind, p);
  REQUIRE(back.x == back2.x);
  REQUIRE(back.z == back2.z);
}

TEST_CASE("M11 grass wind from weather speed direction closure",
          "[m11][advance6]") {
  const world::WeatherParams calm =
      world::weather_preset(world::WeatherKind::Clear);  // 2 m/s
  const world::WeatherParams storm =
      world::weather_preset(world::WeatherKind::Thunderstorm);
  const GrassWindParams pc = grass_wind_from_weather(calm);
  const GrassWindParams ps = grass_wind_from_weather(storm);
  REQUIRE(ps.amplitude_m > pc.amplitude_m);
  REQUIRE(ps.cycles_per_loop > pc.cycles_per_loop);
  REQUIRE(ps.gust_cycles >= pc.gust_cycles);
  // Direction follows weather wind_dir_rad.
  world::WeatherParams east = calm;
  east.wind_dir_rad = 0.0f;
  world::WeatherParams north = calm;
  north.wind_dir_rad = 1.5707963f;
  const Vec3 de = grass_wind_from_weather(east).direction;
  const Vec3 dn = grass_wind_from_weather(north).direction;
  REQUIRE(std::abs(de.x - 1.0f) < 1e-6f);
  REQUIRE(std::abs(dn.z - 1.0f) < 1e-5f);
  // 16 s loop closure at constant weather, several speeds.
  for (float speed : {0.0f, 2.0f, 7.5f, 14.0f, 25.0f}) {
    world::WeatherParams w = calm;
    w.wind_speed_ms = speed;
    w.wind_dir_rad = 0.7f;
    for (double t : {0.0, 1.3, 5.33, 11.9}) {
      const Vec3 a =
          grass_wind_offset_weather(Vec3{1.2f, 0, -0.6f}, 1.0f,
                                    t, w);
      const Vec3 b =
          grass_wind_offset_weather(Vec3{1.2f, 0, -0.6f}, 1.0f,
                                    t + 16.0, w);
      REQUIRE((a - b).length() < 1e-6f);
    }
  }
  // Base pinned, tip moves more; storm tip excursion larger.
  const Vec3 base = grass_wind_offset_weather(
      Vec3{0, 0, 0}, 0.0f, 3.0, storm);
  REQUIRE(base.length() == 0.0f);
  float max_calm = 0.0f, max_storm = 0.0f;
  for (int i = 0; i < 160; ++i) {
    const double t = i * 0.1;
    max_calm = std::max(max_calm,
                        grass_wind_offset_weather(Vec3{0, 0, 0},
                                                  1.0f, t, calm)
                            .length());
    max_storm = std::max(max_storm,
                         grass_wind_offset_weather(Vec3{0, 0, 0},
                                                   1.0f, t, storm)
                             .length());
  }
  REQUIRE(max_storm > max_calm * 2.0f);
  REQUIRE(max_storm <= ps.amplitude_m + 1e-6f);
}
