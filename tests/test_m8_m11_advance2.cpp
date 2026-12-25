// M8/M9/M10+/M11+ advance second-cut tests (2026-12-25).
// CPU software layer only; real GPU NOT_VERIFIED, formal
// scene assets do not exist, encode plan is not an
// encoder, cloud shadow is a single-scattering approx.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <set>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance2.h"

using namespace wf;
using namespace wf::milestone;

namespace {
render::SoftMaterial flat_mat(Vec3 c, float rough) {
  render::SoftMaterial m;
  m.pbr.basecolor = c;
  m.pbr.roughness = rough;
  return m;
}
std::string synthetic_manifest(int frames, double fps) {
  std::string s = "{\"format\":\"wf-m9-capture-manifest\",\"version\":1,";
  char buf[256];
  std::snprintf(buf, sizeof(buf), "\"fps\":%.1f,\"frame_count\":%d,"
                                 "\"frames\":[",
                fps, frames);
  s += buf;
  for (int i = 0; i < frames; ++i) {
    std::snprintf(buf, sizeof(buf),
                  "%s{\"index\":%d,\"time_s\":%.6f,\"size\":64,"
                  "\"sha256\":\"%064x\"}",
                  i ? "," : "", i, i / fps, i + 1);
    s += buf;
  }
  s += "]}";
  return s;
}
framework::Skeleton test_skeleton() {
  framework::Skeleton sk;
  sk.joint_names = {"root", "spine", "head"};
  sk.parents = {-1, 0, 1};
  sk.bind_pose.resize(3);
  sk.bind_pose[1].translation = {0, 0.5f, 0};
  sk.bind_pose[2].translation = {0, 0.5f, 0};
  return sk;
}
framework::ChannelClip test_clip() {
  framework::ChannelClip clip;
  clip.name = "wave";
  clip.duration_s = 2.0f;
  clip.loop = true;
  framework::AnimChannel root_t;
  root_t.joint = 0;
  root_t.path = framework::AnimPath::Translation;
  root_t.vec_keys = {{0.0f, {0, 0, 0}, {}, {}},
                     {1.0f, {0, 0.4f, 0}, {}, {}},
                     {2.0f, {0, 0, 0}, {}, {}}};
  framework::AnimChannel head_r;
  head_r.joint = 2;
  head_r.path = framework::AnimPath::Rotation;
  const float s = std::sin(0.5f), c = std::cos(0.5f);  // 1 rad about z
  head_r.quat_keys = {{0.0f, {0, 0, 0, 1}, {}, {}},
                      {1.0f, {0, 0, s, c}, {}, {}},
                      {2.0f, {0, 0, 0, 1}, {}, {}}};
  clip.channels = {root_t, head_r};
  return clip;
}
}  // namespace

TEST_CASE("M8 cloud shadow map and application", "[m8]") {
  const Vec3 sun = Vec3{0.35f, 0.75f, 0.25f}.normalized();
  CloudParams clear;
  clear.coverage = 0.0f;
  clear.feature_scale_m = 700.0f;
  CloudParams broken = clear;
  broken.coverage = 0.65f;
  const CloudShadowMap map_clear =
      build_cloud_shadow_map(clear, sun, 30.0f, 0, 0, 1600.0f, 33);
  const CloudShadowMap map_broken =
      build_cloud_shadow_map(broken, sun, 30.0f, 0, 0, 1600.0f, 33);
  REQUIRE(map_clear.valid());
  REQUIRE(map_broken.valid());
  REQUIRE(map_broken.mean_transmittance < map_clear.mean_transmittance);
  REQUIRE(map_broken.min_transmittance < 0.9f);
  REQUIRE(map_broken.mean_transmittance > 0.0f);
  // Outside the map is unattenuated; texel centers exact.
  REQUIRE(map_broken.sample(100000.0f, 0.0f) == 1.0f);
  REQUIRE(map_broken.sample(map_broken.min_x, map_broken.min_z) ==
          Catch::Approx(map_broken.transmittance[0]).margin(1e-6));
  // Deterministic rebuild.
  const CloudShadowMap again =
      build_cloud_shadow_map(broken, sun, 30.0f, 0, 0, 1600.0f, 33);
  REQUIRE(again.transmittance == map_broken.transmittance);
  // Invalid params -> invalid map, sample stays 1.
  CloudParams bad;
  bad.coverage = 2.0f;
  REQUIRE(!build_cloud_shadow_map(bad, sun, 0, 0, 0, 100, 8).valid());

  // Apply over a rendered ground plane.
  std::vector<SceneEntityInput> entities = {
      {"terrain", "salt", {0, 0, 0}, {400, 0.1f, 400}, 0, {}, false}};
  std::map<std::string, render::SoftMaterial> palette = {
      {"salt", flat_mat({0.62f, 0.58f, 0.52f}, 0.7f)}};
  const InstanceBuild build = build_render_instances(entities, palette);
  REQUIRE(build.error.empty());
  std::vector<render::SoftTriangle> tris;
  expand_instances(build.instances, tris);
  render::SoftCamera cam;
  cam.pos = {-30.0f, 6.0f, 30.0f};
  cam.look = {10.0f, 0.0f, -10.0f};
  cam.fov_deg = 55.0f;
  render::SoftEnvironment env = render::soft_environment_at(15.0f);
  env.sun_direction = sun;
  env.sun_elevation_deg = 48.0f;
  render::SoftImage img =
      render::render_software(tris, build.materials, cam, env, 320, 180, 256);
  const std::vector<std::uint8_t> before = img.rgb;
  const CloudShadowStats st = apply_cloud_shadow(img, cam, map_broken);
  REQUIRE(st.ground_pixels > 1000);
  REQUIRE(st.darkened_pixels > 0);
  REQUIRE(st.mean_attenuation < 1.0);
  REQUIRE(st.mean_attenuation >= 0.35);
  REQUIRE(st.mean_luminance_after < st.mean_luminance_before);
  // Sky pixels (infinite depth) untouched.
  std::uint64_t sky_checked = 0;
  for (std::size_t i = 0; i < img.depth.size(); ++i) {
    if (std::isfinite(img.depth[i])) continue;
    REQUIRE(img.rgb[i * 3] == before[i * 3]);
    REQUIRE(img.rgb[i * 3 + 1] == before[i * 3 + 1]);
    REQUIRE(img.rgb[i * 3 + 2] == before[i * 3 + 2]);
    ++sky_checked;
  }
  REQUIRE(sky_checked > 0);
}

TEST_CASE("M8 Gerstner ocean mesh into software rasterizer", "[m8]") {
  const OceanSpectrum ocean = OceanSpectrum::default_spectrum();
  std::vector<render::SoftTriangle> tris;
  const std::size_t added =
      build_ocean_mesh(ocean, 0, 0, 240.0f, 24, 12.0f, 0, tris);
  REQUIRE(added == 2u * 24u * 24u);
  REQUIRE(tris.size() == added);
  float max_abs_y = 0.0f;
  for (const auto& t : tris) {
    REQUIRE(!t.cast_shadow);
    for (int k = 0; k < 3; ++k) {
      max_abs_y = std::max(max_abs_y, std::abs(t.v[k].y));
      REQUIRE(t.n[k].length() == Catch::Approx(1.0f).margin(1e-4));
      REQUIRE(t.n[k].y > 0.0f);
    }
  }
  // Amplitude sum of the default spectrum is 0.905 m.
  REQUIRE(max_abs_y <= 0.905f);
  REQUIRE(max_abs_y > 0.1f);  // actually displaced
  // Time evolution changes the surface; same time repeats.
  std::vector<render::SoftTriangle> later, again;
  build_ocean_mesh(ocean, 0, 0, 240.0f, 24, 13.0f, 0, later);
  build_ocean_mesh(ocean, 0, 0, 240.0f, 24, 12.0f, 0, again);
  REQUIRE(later[100].v[0].y != tris[100].v[0].y);
  REQUIRE(again[100].v[0].y == tris[100].v[0].y);
  REQUIRE(build_ocean_mesh(ocean, 0, 0, -1.0f, 24, 0, 0, tris) == 0);
}

TEST_CASE("M9 encode plan embedded in manifest file", "[m9]") {
  EncodeRequest req;
  req.frame_count = 96;
  req.fps = 24.0;
  req.gop_frames = 24;
  req.target_video_bitrate_bps = 4'000'000.0;
  const EncodePlan plan = plan_encode(req);
  REQUIRE(plan.ok());
  const std::string manifest = synthetic_manifest(96, 24.0);
  const std::string embedded =
      embed_encode_plan(manifest, plan, req.gop_frames, req.fps);
  REQUIRE(!embedded.empty());
  // Re-embedding is refused.
  REQUIRE(embed_encode_plan(embedded, plan, 24, 24.0).empty());

  const ManifestPlanCheck check = parse_manifest_encode_plan(embedded);
  REQUIRE(check.ok());
  REQUIRE(check.manifest_frame_count == 96);
  REQUIRE(check.gop_frames == 24);
  REQUIRE(check.plan.frames.size() == 96);
  REQUIRE(check.plan.total_video_bits == plan.total_video_bits);
  REQUIRE(check.plan.frames[24].kind == FrameKind::I);
  REQUIRE(check.plan.frames[24].hash_chain == plan.frames[24].hash_chain);
  REQUIRE(check.plan.audio_packets.size() == plan.audio_packets.size());

  // Resume: all verified -> ready; one corrupt + one
  // missing in different GOPs -> both GOPs re-encoded.
  std::set<int> all;
  for (int i = 0; i < 96; ++i) all.insert(i);
  const ManifestResumeCheck ready =
      manifest_resume_check(embedded, all, {});
  REQUIRE(ready.ok());
  REQUIRE(ready.encode_ready);
  REQUIRE(ready.frames_to_encode.empty());
  REQUIRE(ready.encoded_verified.size() == 96);

  std::set<int> verified = all;
  verified.erase(30);  // missing, GOP 1
  verified.erase(70);  // corrupt, GOP 2
  const ManifestResumeCheck resume =
      manifest_resume_check(embedded, verified, {70});
  REQUIRE(resume.ok());
  REQUIRE(!resume.encode_ready);
  REQUIRE(resume.missing == std::vector<int>{30});
  REQUIRE(resume.corrupt == std::vector<int>{70});
  REQUIRE(resume.frames_to_encode.size() == 48);  // GOPs 1+2 whole
  REQUIRE(resume.frames_to_encode.front() == 24);
  REQUIRE(resume.frames_to_encode.back() == 71);
  REQUIRE(resume.encoded_verified.size() == 48);

  // Tamper battery: named refusals, never partial trust.
  auto tamper = [&](const std::string& from, const std::string& to) {
    std::string s = embedded;
    const std::size_t p = s.find(from);
    REQUIRE(p != std::string::npos);
    s.replace(p, from.size(), to);
    return parse_manifest_encode_plan(s).error;
  };
  // Bits edited -> sum no longer matches total.
  REQUIRE(tamper("\"bits\":" + std::to_string(plan.frames[0].bits_budget),
                 "\"bits\":" +
                     std::to_string(plan.frames[0].bits_budget + 8)) ==
          "PLAN_BITS_MISMATCH");
  // Chain edited -> digest binds it.
  std::string chain_tamper = embedded;
  const std::size_t cp = chain_tamper.find("\"chain\":\"");
  REQUIRE(cp != std::string::npos);
  chain_tamper[cp + 9] = chain_tamper[cp + 9] == '0' ? '1' : '0';
  REQUIRE(parse_manifest_encode_plan(chain_tamper).error ==
          "PLAN_DIGEST_MISMATCH");
  // Kind edited at a GOP boundary -> structure invalid.
  REQUIRE(tamper("\"index\":24,\"kind\":\"I\"",
                 "\"index\":24,\"kind\":\"B\"") ==
          "PLAN_STRUCTURE_INVALID");
  // Manifest frame count drift -> mismatch.
  REQUIRE(tamper("\"frame_count\":96,\"frames\"",
                 "\"frame_count\":95,\"frames\"") ==
          "PLAN_FRAME_COUNT_MISMATCH");
  // No plan / wrong format.
  REQUIRE(parse_manifest_encode_plan(manifest).error == "PLAN_MISSING");
  REQUIRE(parse_manifest_encode_plan("{}").error == "MANIFEST_BAD_FORMAT");
  // Resume out of range named.
  REQUIRE(manifest_resume_check(embedded, {999}, {}).error ==
          "RESUME_OUT_OF_RANGE");
}

TEST_CASE("M10 skeletal track sampling and fade", "[m10]") {
  Sequencer2 seq;
  SkeletalClip sc;
  sc.name = "wave";
  sc.skeleton = test_skeleton();
  sc.clip = test_clip();
  sc.start_s = 1.0;
  sc.end_s = 5.0;
  sc.fade_in_s = 1.0;
  seq.skeletal = {sc};

  // Before clip: no pose.
  REQUIRE(seq.evaluate(0.5, 0.0).pose.empty());
  // Fade-in midpoint (t=1.5, local 0.5): root y between
  // bind (0) and sampled (~0.2 linear toward 0.4 at 1s).
  const Seq2Snapshot mid_fade = seq.evaluate(1.5, 1.4);
  REQUIRE(mid_fade.pose.size() == 3);
  REQUIRE(mid_fade.skeletal_clip == "wave");
  REQUIRE(mid_fade.pose[0].translation.y > 0.0f);
  REQUIRE(mid_fade.pose[0].translation.y < 0.2f);
  // Full weight at local 1.0 (t=2.0): root y = 0.4 peak,
  // head rotated (quat z = sin(0.5)).
  const Seq2Snapshot full = seq.evaluate(2.0, 1.9);
  REQUIRE(full.pose[0].translation.y == Catch::Approx(0.4f).margin(1e-5));
  REQUIRE(full.pose[2].rotation.z ==
          Catch::Approx(std::sin(0.5f)).margin(1e-4));
  // Loop seam: local 2.0 wraps to clip start.
  const Seq2Snapshot seam = seq.evaluate(3.0, 2.9);
  REQUIRE(seam.pose[0].translation.y == Catch::Approx(0.0f).margin(1e-5));

  // Overlapping second clip blends (root y averaged-ish).
  SkeletalClip sc2 = sc;
  sc2.name = "still";
  sc2.clip.name = "still";
  sc2.clip.channels.clear();
  sc2.start_s = 1.0;
  sc2.end_s = 5.0;
  sc2.fade_in_s = 0.0;
  Sequencer2 seq2;
  seq2.skeletal = {sc, sc2};
  const Seq2Snapshot blended = seq2.evaluate(2.0, 1.9);
  REQUIRE(blended.pose[0].translation.y > 0.05f);
  REQUIRE(blended.pose[0].translation.y < 0.35f);
}

TEST_CASE("M10 camera cuts, dissolve and time remap", "[m10]") {
  Sequencer2 seq;
  seq.shots = {{"wide", {0, 2, 10}, {0, 1, 0}, 50.0f},
               {"close", {2, 1.6f, 3}, {0, 1.4f, 0}, 35.0f},
               {"aerial", {-20, 15, -20}, {0, 0, 0}, 60.0f}};
  seq.cuts = {{0.0, "wide", CutTransition::Hard, 0.0},
              {2.0, "close", CutTransition::Dissolve, 1.0},
              {4.0, "aerial", CutTransition::Hard, 0.0}};
  // Slow motion between timeline 2..4 (rate 0.25), then
  // catch up 4..5 at rate 1.75 back to realtime offset.
  seq.remap.keys = {{0.0, 0.0}, {2.0, 2.0}, {4.0, 2.5}, {5.0, 4.25}};
  REQUIRE(seq.remap.valid());
  REQUIRE(seq.remap.map(3.0) == Catch::Approx(2.25));
  REQUIRE(seq.remap.rate_at(3.0) == Catch::Approx(0.25));
  REQUIRE(seq.remap.rate_at(1.0) == Catch::Approx(1.0));
  REQUIRE(seq.remap.map(5.0) == Catch::Approx(4.25));
  TimeRemap bad;
  bad.keys = {{0, 0}, {1, 2}, {2, 1}};  // source not monotonic
  REQUIRE(!bad.valid());
  REQUIRE(bad.map(1.5) == 1.5);  // identity fallback

  const Seq2Snapshot before = seq.evaluate(1.0, 0.9);
  REQUIRE(before.active_shot == "wide");
  REQUIRE(before.camera_fov_deg == 50.0f);
  REQUIRE(before.cut_events_fired.empty());
  // Dissolve midpoint t=2.5: alpha 0.5, pos halfway.
  const Seq2Snapshot mid = seq.evaluate(2.5, 2.4);
  REQUIRE(mid.active_shot == "close");
  REQUIRE(mid.dissolve_from == "wide");
  REQUIRE(mid.dissolve_alpha == Catch::Approx(0.5f).margin(1e-6));
  REQUIRE(mid.camera_pos.x == Catch::Approx(1.0f).margin(1e-5));
  REQUIRE(mid.camera_fov_deg == Catch::Approx(42.5f).margin(1e-5));
  REQUIRE(mid.source_t == Catch::Approx(2.125));
  REQUIRE(mid.playback_rate == Catch::Approx(0.25));
  // Cut event fires exactly once across frame grid.
  const auto snaps = seq.frame_snapshots(24.0, 5.0);
  REQUIRE(snaps.size() == 120);
  int cut_events = 0;
  for (const auto& s : snaps) cut_events +=
      static_cast<int>(s.cut_events_fired.size());
  REQUIRE(cut_events == 3);  // wide@0, close@2, aerial@4
  REQUIRE(snaps.back().active_shot == "aerial");
  // Deterministic hashes double-run.
  const auto snaps2 = seq.frame_snapshots(24.0, 5.0);
  for (std::size_t i = 0; i < snaps.size(); ++i)
    REQUIRE(snaps[i].hash == snaps2[i].hash);
  // Missing shot named, falls back to base camera.
  Sequencer2 seq3;
  seq3.cuts = {{0.0, "ghost", CutTransition::Hard, 0.0}};
  REQUIRE(seq3.evaluate(0.1, 0.0).skeletal_error ==
          "CAMERA_SHOT_MISSING:ghost");
}

TEST_CASE("M11 full census parse", "[m11]") {
  const std::string json =
      "{\"format\":\"wf-m11-render-instances\",\"version\":1,"
      "\"formal_assets\":0,\"scenes\":["
      "{\"instance_count\":3,\"cameras\":[{\"name\":\"anchor_a\","
      "\"pos\":[-38,3.2,30],\"look_at\":[6.8,1.4,-6.8],"
      "\"fov_deg\":55}],\"instances\":["
      "{\"kind\":\"terrain\",\"material\":\"wet_saltflat\","
      "\"pos\":[0,0,0],\"scale_m\":[500,0.1,500],\"rot_y_deg\":0},"
      "{\"kind\":\"wire\",\"material\":\"wire\",\"pos\":[0,8,0],"
      "\"scale_m\":[1,1,1],\"rot_y_deg\":0,\"wire_to\":[15,8,15]},"
      "{\"kind\":\"grass_tuft\",\"material\":\"dry_grass\","
      "\"pos\":[1,0,2],\"scale_m\":[0.5,0.45,0.5],\"rot_y_deg\":30}]},"
      "{\"instance_count\":1,\"cameras\":[],\"instances\":["
      "{\"kind\":\"ice_chunk\",\"material\":\"ice\",\"pos\":[1,0.5,1],"
      "\"scale_m\":[2,1,2],\"rot_y_deg\":10}]}]}";
  const SceneCensus salt = parse_instance_census(json, 0);
  REQUIRE(salt.ok());
  REQUIRE(salt.entities.size() == 3);
  REQUIRE(salt.anchors.size() == 1);
  REQUIRE(salt.anchors[0].name == "anchor_a");
  REQUIRE(salt.anchors[0].pos.x == -38.0f);
  REQUIRE(salt.entities[1].has_wire_to);
  REQUIRE(salt.entities[1].wire_to.x == 15.0f);
  REQUIRE(salt.kind_counts.at("grass_tuft") == 1);
  const SceneCensus diamond = parse_instance_census(json, 1);
  REQUIRE(diamond.ok());
  REQUIRE(diamond.entities.size() == 1);
  REQUIRE(diamond.entities[0].kind == "ice_chunk");
  // Named refusals.
  REQUIRE(parse_instance_census("{}", 0).error == "CENSUS_BAD_FORMAT");
  REQUIRE(parse_instance_census(json, 5).error == "CENSUS_SCENE_MISSING");
  std::string bad_count = json;
  bad_count.replace(bad_count.find("\"instance_count\":3"), 18,
                    "\"instance_count\":4");
  REQUIRE(parse_instance_census(bad_count, 0).error ==
          "CENSUS_COUNT_MISMATCH");
  // Census entities feed the first-cut instance builder.
  std::map<std::string, render::SoftMaterial> palette = {
      {"wet_saltflat", flat_mat({0.5f, 0.5f, 0.5f}, 0.7f)},
      {"wire", flat_mat({0.02f, 0.02f, 0.02f}, 0.6f)},
      {"dry_grass", flat_mat({0.3f, 0.34f, 0.13f}, 0.95f)},
  };
  const InstanceBuild build = build_render_instances(salt.entities, palette);
  REQUIRE(build.error.empty());
  std::vector<render::SoftTriangle> tris;
  REQUIRE(expand_instances(build.instances, tris) == 2 + 12 + 4);
}
