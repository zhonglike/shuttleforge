// M8/M9/M10+/M11+ advance tests (2026-12-25). CPU
// software layer only; real GPU NOT_VERIFIED, formal
// scene assets do not exist, encode plan is not an
// encoder.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <set>
#include <vector>

#include "weftforge/render/m8_m11_advance.h"

using namespace wf;
using namespace wf::milestone;

TEST_CASE("M8 cloud density coverage and transmittance", "[m8]") {
  CloudParams clear;
  clear.coverage = 0.0f;
  CloudParams overcast;
  overcast.coverage = 1.0f;
  REQUIRE(clear.valid());
  // Outside slab is exactly zero.
  REQUIRE(cloud_density(overcast, {0, 100, 0}, 0.0f) == 0.0f);
  REQUIRE(cloud_density(overcast, {0, 5000, 0}, 0.0f) == 0.0f);
  // Mean density grows with coverage over a sample grid.
  auto mean_density = [](const CloudParams& p) {
    double sum = 0.0;
    int n = 0;
    for (int ix = 0; ix < 24; ++ix)
      for (int iz = 0; iz < 24; ++iz) {
        sum += cloud_density(
            p, {ix * 173.0f, 1500.0f, iz * 191.0f}, 12.0f);
        ++n;
      }
    return sum / n;
  };
  const double d_clear = mean_density(clear);
  const double d_mid = mean_density(CloudParams{});
  const double d_over = mean_density(overcast);
  REQUIRE(d_clear < d_mid);
  REQUIRE(d_mid < d_over);
  REQUIRE(d_over > 0.25);
  // Deterministic + wind advection moves the field.
  const float a = cloud_density(overcast, {100, 1500, 200}, 0.0f);
  REQUIRE(a == cloud_density(overcast, {100, 1500, 200}, 0.0f));
  CloudParams windy = overcast;
  windy.wind_x_ms = 10.0f;
  windy.wind_z_ms = 0.0f;
  // Sampling downwind later equals sampling upwind now.
  REQUIRE(cloud_density(windy, {100 + 10 * 30, 1500, 200}, 30.0f) ==
          Catch::Approx(cloud_density(windy, {100, 1500, 200}, 0.0f))
              .margin(1e-6));
  // Transmittance: overcast << clear, both in (0,1].
  const Vec3 sun = Vec3{0.3f, 0.8f, 0.2f}.normalized();
  const float t_clear = cloud_sun_transmittance(clear, {0, 0, 0}, sun, 0.0f);
  const float t_over = cloud_sun_transmittance(overcast, {0, 0, 0}, sun, 0.0f);
  REQUIRE(t_clear > 0.5f);
  REQUIRE(t_over < t_clear);
  REQUIRE(t_over > 0.0f);
  REQUIRE(cloud_sun_transmittance(overcast, {0, 0, 0}, {0, -1, 0}, 0.0f) ==
          0.0f);
  // Weather coupling: thunderstorm cover/wind/thickness.
  world::WeatherParams storm = world::weather_preset(world::WeatherKind::Thunderstorm);
  const CloudParams from_storm = cloud_from_weather(storm);
  REQUIRE(from_storm.coverage == Catch::Approx(storm.cloud_cover));
  REQUIRE(from_storm.density_scale > 1.0f);
  REQUIRE(from_storm.base_height_m < CloudParams{}.base_height_m);
}

TEST_CASE("M8 Gerstner ocean sampling and buoyancy", "[m8]") {
  const OceanSpectrum ocean = OceanSpectrum::default_spectrum();
  REQUIRE(ocean.valid());
  float hmin = 1e9f, hmax = -1e9f;
  for (int ix = 0; ix < 40; ++ix)
    for (int iz = 0; iz < 40; ++iz) {
      const OceanSample s = ocean.sample(ix * 7.3f, iz * 6.1f, 3.0f);
      REQUIRE(std::isfinite(s.height_m));
      REQUIRE(s.normal.y > 0.3f);  // no flipped normals
      REQUIRE(s.normal.length() == Catch::Approx(1.0f).margin(1e-4));
      hmin = std::min(hmin, s.height_m);
      hmax = std::max(hmax, s.height_m);
    }
  // Amplitude sum is 0.905m; sampled range must be a
  // substantial fraction but never exceed the bound.
  REQUIRE(hmax - hmin > 0.5f);
  REQUIRE(hmax <= 0.905f + 1e-4f);
  REQUIRE(hmin >= -0.905f - 1e-4f);
  // Time evolution + determinism.
  REQUIRE(ocean.sample(10, 20, 0.0f).height_m !=
          ocean.sample(10, 20, 2.0f).height_m);
  REQUIRE(ocean.sample(10, 20, 2.0f).height_m ==
          ocean.sample(10, 20, 2.0f).height_m);
  // Single sine wave (steepness 0) analytic check.
  OceanSpectrum single;
  single.waves = {{{1, 0, 0}, 62.83185f, 0.5f, 0.0f, 1.0f}};
  const OceanSample crest = single.sample(15.70796f, 0.0f, 0.0f);
  REQUIRE(crest.height_m == Catch::Approx(0.5f).margin(1e-3));
  REQUIRE(crest.displaced.x == Catch::Approx(15.70796f).margin(1e-3));
  // Buoyancy fraction endpoints.
  REQUIRE(ocean.submerged_fraction(0, 0, 0.0f, -5.0f, -4.0f) == 1.0f);
  REQUIRE(ocean.submerged_fraction(0, 0, 0.0f, 5.0f, 6.0f) == 0.0f);
  const float mid = ocean.submerged_fraction(0, 0, 0.0f, -1.0f, 1.0f);
  REQUIRE(mid > 0.0f);
  REQUIRE(mid < 1.0f);
}

TEST_CASE("M9 encode plan GOP bitrate audio subtitles", "[m9]") {
  EncodeRequest req;
  req.frame_count = 144;  // 6s at 24fps
  req.fps = 24.0;
  req.gop_frames = 48;
  req.target_video_bitrate_bps = 8'000'000.0;
  req.complexity.assign(144, 1.0f);
  req.complexity[60] = 4.0f;  // busy frame gets more bits
  req.subtitles = {{0.5, 2.0, "第一句"}, {5.5, 7.0, "越界句"}};
  const EncodePlan plan = plan_encode(req);
  REQUIRE(plan.ok());
  REQUIRE(plan.frames.size() == 144);
  REQUIRE(plan.duration_s == Catch::Approx(6.0));
  // Keyframes exactly on GOP boundaries.
  for (int i = 0; i < 144; ++i) {
    const bool is_i = plan.frames[static_cast<std::size_t>(i)].kind ==
                      FrameKind::I;
    REQUIRE(is_i == (i % 48 == 0));
  }
  // Exact total budget, complexity rewarded.
  std::int64_t sum = 0;
  for (const auto& f : plan.frames) sum += f.bits_budget;
  REQUIRE(sum == plan.total_video_bits);
  REQUIRE(plan.total_video_bits == 48'000'000);
  REQUIRE(plan.frames[60].bits_budget > plan.frames[61].bits_budget);
  REQUIRE(plan.frames[0].bits_budget > plan.frames[1].bits_budget);
  // PTS grid exact.
  REQUIRE(plan.frames[24].pts_s == Catch::Approx(1.0));
  // Audio packets cover 6s*48k, aligned to video frames.
  REQUIRE(!plan.audio_packets.empty());
  std::int64_t samples = 0;
  for (const auto& p : plan.audio_packets) {
    samples += p.samples;
    REQUIRE(p.aligned_video_frame >= 0);
    REQUIRE(p.aligned_video_frame < 144);
    REQUIRE(std::abs(p.pts_s - p.aligned_video_frame / 24.0) < 1.0 / 24.0);
  }
  REQUIRE(samples == 288000);
  // Subtitle spans clamp to the sequence.
  REQUIRE(plan.subtitle_spans.size() == 2);
  REQUIRE(plan.subtitle_spans[0].first_frame == 12);
  REQUIRE(plan.subtitle_spans[0].last_frame == 47);
  REQUIRE(plan.subtitle_spans[1].last_frame == 143);
  // Hash chain verifies; tamper is located.
  REQUIRE(verify_hash_chain(plan, req.complexity) == -1);
  EncodePlan tampered = plan;
  tampered.frames[70].hash_chain ^= 0xFF;
  REQUIRE(verify_hash_chain(tampered, req.complexity) == 70);
  // Named rejects.
  EncodeRequest bad = req;
  bad.gop_frames = 0;
  REQUIRE(plan_encode(bad).error == M9Error::InvalidGop);
  bad = req;
  bad.complexity.assign(10, 1.0f);
  REQUIRE(plan_encode(bad).error == M9Error::InvalidComplexity);
  bad = req;
  bad.subtitles = {{2.0, 1.0, "x"}};
  REQUIRE(plan_encode(bad).error == M9Error::InvalidSubtitle);
}

TEST_CASE("M9 resume encode expands holes to whole GOPs", "[m9]") {
  EncodeRequest req;
  req.frame_count = 144;
  req.gop_frames = 48;
  const EncodePlan plan = plan_encode(req);
  REQUIRE(plan.ok());
  // All verified -> complete, nothing to redo.
  std::set<int> all;
  for (int i = 0; i < 144; ++i) all.insert(i);
  const ResumeEncodePlan done = resume_encode(plan, all, {});
  REQUIRE(done.complete);
  REQUIRE(done.frames_to_encode.empty());
  // One corrupt frame in GOP1 + missing tail in GOP2:
  // both GOPs redo whole, GOP0 kept.
  std::set<int> verified = all;
  verified.erase(130);
  verified.erase(131);
  const ResumeEncodePlan resume = resume_encode(plan, verified, {60});
  REQUIRE(!resume.complete);
  REQUIRE(resume.gops_touched == std::vector<int>({1, 2}));
  REQUIRE(resume.frames_to_encode.size() == 96);
  REQUIRE(resume.frames_to_encode.front() == 48);
  REQUIRE(resume.frames_to_encode.back() == 143);
  // Out-of-range is named, not clamped.
  REQUIRE(resume_encode(plan, {999}, {}).error ==
          M9Error::ResumeOutOfRange);
}

TEST_CASE("M10 sequencer tracks blend events subtitles", "[m10]") {
  Sequencer seq;
  SeqClip cam_a;
  cam_a.name = "cam_a";
  cam_a.kind = TrackKind::Camera;
  cam_a.start_s = 0.0;
  cam_a.end_s = 4.0;
  cam_a.fade_out_s = 2.0;
  cam_a.channels["pos.x"] = {{0, 0, 0, 2, Ease::Linear},
                             {4, 8, 2, 0, Ease::Linear}};
  cam_a.channels["fov_deg"] = {{0, 50, 0, 0, Ease::EaseInOut},
                               {4, 70, 0, 0, Ease::Linear}};
  SeqClip cam_b = cam_a;
  cam_b.name = "cam_b";
  cam_b.start_s = 2.0;
  cam_b.end_s = 6.0;
  cam_b.fade_in_s = 2.0;
  cam_b.fade_out_s = 0.0;
  cam_b.channels["pos.x"] = {{0, 100, 0, 0, Ease::Linear},
                             {4, 100, 0, 0, Ease::Linear}};
  cam_b.channels.erase("fov_deg");
  SeqClip xf;
  xf.kind = TrackKind::Transform;
  xf.start_s = 0.0;
  xf.end_s = 6.0;
  xf.channels["rot_y_deg"] = {{0, 0, 0, 0, Ease::EaseOut},
                              {6, 90, 0, 0, Ease::Linear}};
  xf.channels["pos.y"] = {{0, 0, 0, 3, Ease::Linear},
                          {3, 4.5, 0, 0, Ease::Linear},
                          {6, 0, -3, 0, Ease::Linear}};
  SeqClip mat;
  mat.kind = TrackKind::Material;
  mat.start_s = 0.0;
  mat.end_s = 6.0;
  mat.channels["emissive_intensity"] = {{0, 0, 0, 0, Ease::Hold},
                                        {3, 0, 0, 0, Ease::Linear},
                                        {6, 2, 0, 0, Ease::Linear}};
  SeqClip audio;
  audio.kind = TrackKind::AudioEvent;
  audio.start_s = 0.0;
  audio.end_s = 6.0;
  audio.events = {{1.0, 0.0, "door_open"}, {3.5, 0.0, "bell"}};
  SeqClip subs;
  subs.kind = TrackKind::Subtitle;
  subs.start_s = 0.0;
  subs.end_s = 6.0;
  subs.events = {{0.5, 2.0, "我们到了"}, {3.0, 2.0, "看，贩卖机还亮着"}};
  seq.clips = {cam_a, cam_b, xf, mat, audio, subs};

  // Hermite midpoint with tangent 2/s over 4s: value at
  // u=0.5 is h00*0+h10*4*2+h01*8 = 0.125*8+0.5*8 = 5.
  const SeqSnapshot early = seq.evaluate(0.0, -1.0);
  REQUIRE(early.camera_pos.x == Catch::Approx(0.0f));
  // Crossfade midpoint t=3: weights equal (smoothstep
  // 0.5 both), cam_a pos.x hermite at local 3:
  // u=.75 h00=.15625 h10=.046875 h01=.84375 h11=-.140625
  // = .046875*8 + .84375*8 - .140625*8 = 6.0; blend with
  // cam_b 100 -> 53.
  const SeqSnapshot mid = seq.evaluate(3.0, 2.9);
  REQUIRE(mid.camera_pos.x == Catch::Approx(53.0f).margin(0.01));
  // EaseInOut fov midpoint of cam_a alone at t=2 (cam_b
  // weight 0 at its start): 50 + 20*0.5 = 60.
  REQUIRE(seq.evaluate(2.0, 1.9).camera_fov_deg ==
          Catch::Approx(60.0f).margin(0.01));
  // Transform ease-out rot at t=3: 90*(1-0.25)=67.5.
  REQUIRE(mid.transform_rot_y_deg == Catch::Approx(67.5f).margin(0.01));
  // Hermite hop apex key at t=3 exact.
  REQUIRE(mid.transform_pos.y == Catch::Approx(4.5f).margin(1e-4));
  // Hold then ramp emissive.
  REQUIRE(seq.evaluate(2.0, 1.9).material_emissive ==
          Catch::Approx(0.0f));
  REQUIRE(seq.evaluate(4.5, 4.4).material_emissive ==
          Catch::Approx(1.0f).margin(1e-4));
  // Events fire exactly when crossed; subtitle active.
  REQUIRE(seq.evaluate(1.0, 0.9).audio_events_fired ==
          std::vector<std::string>({"door_open"}));
  REQUIRE(seq.evaluate(1.1, 1.0).audio_events_fired.empty());
  REQUIRE(seq.evaluate(1.0, 0.9).subtitle == "我们到了");
  REQUIRE(seq.evaluate(4.0, 3.9).subtitle == "看，贩卖机还亮着");
  REQUIRE(seq.evaluate(5.5, 5.4).subtitle.empty());
  // M9 frame-plan bridge: 24fps x 6s = 144 snapshots,
  // deterministic hashes, events fire once across frames.
  const auto frames = seq.frame_snapshots(24.0, 6.0);
  REQUIRE(frames.size() == 144);
  const auto frames2 = seq.frame_snapshots(24.0, 6.0);
  int fired = 0;
  for (std::size_t i = 0; i < frames.size(); ++i) {
    REQUIRE(frames[i].hash == frames2[i].hash);
    fired += static_cast<int>(frames[i].audio_events_fired.size());
  }
  REQUIRE(fired == 2);
  REQUIRE(frames[0].hash != frames[72].hash);
}

TEST_CASE("M11 instances bind expand render and diff", "[m11]") {
  using render::SoftMaterial;
  auto flat = [](Vec3 c, float rough) {
    SoftMaterial m;
    m.pbr.basecolor = c;
    m.pbr.roughness = rough;
    return m;
  };
  std::map<std::string, SoftMaterial> palette = {
      {"wet_saltflat", flat({0.55f, 0.50f, 0.45f}, 0.6f)},
      {"asphalt", flat({0.06f, 0.06f, 0.07f}, 0.4f)},
      {"concrete_pole", flat({0.35f, 0.34f, 0.32f}, 0.85f)},
      {"wire", flat({0.02f, 0.02f, 0.02f}, 0.6f)},
      {"glass", flat({0.10f, 0.22f, 0.28f}, 0.1f)},
      {"vending_red", flat({0.45f, 0.06f, 0.05f}, 0.4f)},
      {"dry_grass", flat({0.32f, 0.27f, 0.12f}, 0.95f)},
      {"ice", flat({0.55f, 0.75f, 0.88f}, 0.15f)},
      {"black_sand", flat({0.04f, 0.04f, 0.045f}, 0.9f)},
  };
  // Key entities at scene_prep positions (subset; the
  // full 357/142 entity instance lists come from
  // tools/m11_render_instances.py over the loader).
  std::vector<SceneEntityInput> entities = {
      {"terrain", "wet_saltflat", {0, 0, 0}, {500, 0.1f, 500}, 0, {}, false},
      {"road", "asphalt", {0, 0.03f, 0}, {700, 0.05f, 7}, -45, {}, false},
      {"bus_stop", "glass", {4.5f, 1.3f, -4.5f}, {4.2f, 2.6f, 1.6f}, 0, {}, false},
      {"vending_machine", "vending_red", {6.8f, 1.0f, -6.8f}, {1.1f, 2.0f, 0.8f}, 0, {}, false},
  };
  for (int i = 0; i < 9; ++i) {
    const float along = -60.0f + i * 15.0f;
    entities.push_back({"power_pole", "concrete_pole",
                        {along * 0.7071f + 6.0f, 4.0f, along * 0.7071f - 6.0f},
                        {0.35f, 8.0f, 0.35f}, 0, {}, false});
  }
  entities.push_back({"wire", "wire", {-36, 7.6f, -48}, {1, 1, 1}, 0,
                      {48, 7.6f, 36}, true});
  for (int i = 0; i < 40; ++i) {
    const float x = -30.0f + (i * 37 % 61);
    const float z = -25.0f + (i * 53 % 51);
    entities.push_back({"grass_tuft", "dry_grass", {x, 0, z},
                        {0.5f, 0.45f, 0.5f}, static_cast<float>(i * 29 % 180),
                        {}, false});
  }
  const InstanceBuild build = build_render_instances(entities, palette);
  REQUIRE(build.error.empty());
  REQUIRE(build.instances.size() == entities.size());
  for (const auto& inst : build.instances) {
    REQUIRE(!inst.formal_asset);       // gap honesty
    REQUIRE(!inst.gap.empty());
    REQUIRE(inst.material_index < build.materials.size());
  }
  REQUIRE(build.gap_counts.size() >= 3);
  // Unbound material is a named refusal, no partial list.
  std::vector<SceneEntityInput> bad = entities;
  bad.push_back({"ice_chunk", "no_such_material", {0, 0, 0}, {1, 1, 1}, 0, {}, false});
  const InstanceBuild refused = build_render_instances(bad, palette);
  REQUIRE(refused.error == "UNBOUND_MATERIAL:no_such_material");
  REQUIRE(refused.instances.empty());

  std::vector<render::SoftTriangle> tris;
  const std::size_t added = expand_instances(build.instances, tris);
  // terrain plane2+road plane2+bus12+vend12+9*12 poles
  // +wire12+40*4 grass pyramids
  REQUIRE(added == 2 + 2 + 12 + 12 + 108 + 12 + 160);
  REQUIRE(tris.size() == added);

  // Render instance scene from a camera anchor direction
  // and diff against the 12-25 reference scene render at
  // the same size: different geometry/materials must
  // show up as a measured, finite difference (not equal,
  // not garbage).
  render::SoftCamera cam;
  cam.pos = {19.0f, 2.3f, 7.5f};
  cam.look = {4.5f, 1.25f, -5.0f};
  cam.fov_deg = 52.0f;
  const render::SoftEnvironment env = render::soft_environment_at(18.7f);
  const render::SoftImage img =
      render::render_software(tris, build.materials, cam, env, 320, 180, 256);
  std::size_t covered = 0;
  for (float d : img.depth)
    if (std::isfinite(d)) ++covered;
  REQUIRE(covered > 320u * 180u / 4);  // ground fills lower frame
  std::vector<render::SoftTriangle> ref_tris;
  std::vector<render::SoftMaterial> ref_mats;
  REQUIRE(render::build_saltflat_reference_scene(ref_tris, ref_mats));
  const render::SoftImage ref =
      render::render_software(ref_tris, ref_mats, cam, env, 320, 180, 256);
  const render::SoftImageDiff diff = render::soft_image_diff(img, ref);
  REQUIRE(diff.same_size);
  REQUIRE(diff.changed_pixels > 0);
  REQUIRE(diff.mean_abs_channel > 0.0);
  REQUIRE(diff.mean_abs_channel < 128.0);
  // Deterministic re-render.
  const render::SoftImage img2 =
      render::render_software(tris, build.materials, cam, env, 320, 180, 256);
  REQUIRE(img.fnv1a() == img2.fnv1a());

  // Diamond-side geometry kinds expand as declared.
  std::vector<SceneEntityInput> diamond = {
      {"terrain", "black_sand", {0, 0, -50}, {400, 0.1f, 100}, 0, {}, false},
      {"ice_chunk", "ice", {3, 0.4f, -5}, {1.2f, 0.8f, 1.0f}, 30, {}, false},
      {"ice_chunk", "ice", {-4, 0.3f, 2}, {0.8f, 0.6f, 0.7f}, 80, {}, false},
  };
  const InstanceBuild dbuild = build_render_instances(diamond, palette);
  REQUIRE(dbuild.error.empty());
  std::vector<render::SoftTriangle> dtris;
  REQUIRE(expand_instances(dbuild.instances, dtris) == 2 + 8 + 8);
}
