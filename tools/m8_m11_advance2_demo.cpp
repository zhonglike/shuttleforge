// M8/M9/M10+/M11+ advance second-cut evidence demo
// (2026-12-25). Writes: M8 saltflat cloud-shadow
// before/after + Gerstner ocean mesh render, M9 manifest
// file with embedded encode plan (synthetic frame hashes,
// format-level only), M10 sequencer2 snapshot summary,
// M11 full-census instance renders at both scene anchors
// + diff vs reference scenes. Software layer only; real
// GPU NOT_VERIFIED, formal assets do not exist.
// Usage: demo <outdir> [m11_instances.json]
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance2.h"

using namespace wf;
using namespace wf::milestone;

namespace {
bool write_file(const std::string& path,
                const std::vector<std::uint8_t>& bytes) {
  FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) return false;
  const std::size_t wrote = std::fwrite(bytes.data(), 1, bytes.size(), f);
  std::fclose(f);
  return wrote == bytes.size();
}
bool write_text(const std::string& path, const std::string& text) {
  return write_file(path, {text.begin(), text.end()});
}
std::string read_file(const std::string& path) {
  FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) return "";
  std::string out;
  char buf[65536];
  std::size_t n;
  while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) out.append(buf, n);
  std::fclose(f);
  return out;
}
render::SoftMaterial flat(Vec3 c, float rough,
                          render::SoftProcedural proc =
                              render::SoftProcedural::None) {
  render::SoftMaterial m;
  m.pbr.basecolor = c;
  m.pbr.roughness = rough;
  m.procedural = proc;
  return m;
}
std::map<std::string, render::SoftMaterial> full_palette() {
  std::map<std::string, render::SoftMaterial> p = {
      {"wet_saltflat", flat({0.55f, 0.50f, 0.45f}, 0.6f,
                             render::SoftProcedural::Ground)},
      {"wet_asphalt", flat({0.06f, 0.06f, 0.07f}, 0.35f)},
      {"concrete_pole", flat({0.35f, 0.34f, 0.32f}, 0.85f)},
      {"wire", flat({0.02f, 0.02f, 0.02f}, 0.6f)},
      {"bus_stop_glass", flat({0.10f, 0.22f, 0.28f}, 0.1f)},
      {"vending_emissive", flat({0.45f, 0.06f, 0.05f}, 0.4f)},
      {"dry_grass", flat({0.30f, 0.34f, 0.13f}, 0.95f)},
      {"ice", flat({0.55f, 0.72f, 0.85f}, 0.18f,
                   render::SoftProcedural::Ice)},
      {"black_sand_wet", flat({0.05f, 0.05f, 0.055f}, 0.3f,
                              render::SoftProcedural::BlackSand)},
      {"ocean", flat({0.03f, 0.10f, 0.16f}, 0.12f,
                     render::SoftProcedural::Ocean)},
  };
  p["vending_emissive"].pbr.emissive = {0.55f, 0.10f, 0.06f};
  return p;
}
}  // namespace

int main(int argc, char** argv) {
  const std::string out = argc > 1 ? argv[1] : ".";
  const std::string census_path =
      argc > 2 ? argv[2]
               : "docs/reports/m8-m11-advance-20261225/m11_instances.json";

  // ---- M8 cloud shadow over saltflat reference scene ----
  {
    std::vector<render::SoftTriangle> tris;
    std::vector<render::SoftMaterial> mats;
    if (!render::build_saltflat_reference_scene(tris, mats)) return 1;
    render::SoftCamera cam;
    cam.pos = {-38.0f, 3.2f, 30.0f};  // day1_first_render anchor
    cam.look = {6.8f, 1.4f, -6.8f};
    cam.fov_deg = 55.0f;
    // Evidence framing: higher sun so cloud shadow reads.
    const render::SoftEnvironment env = render::soft_environment_at(15.5f);
    render::SoftImage img =
        render::render_software(tris, mats, cam, env, 640, 360, 512);
    if (!write_file(out + "/m8_cloud_shadow_before.png",
                    render::soft_encode_png(img)))
      return 1;
    CloudParams cloud;
    cloud.coverage = 0.55f;  // evidence framing: broken deck
    cloud.feature_scale_m = 220.0f;  // small enough that shadow
                                     // patches read at anchor scale
    const CloudShadowMap map = build_cloud_shadow_map(
        cloud, env.sun_direction, 40.0f, 0, 0, 700.0f, 97);
    if (!map.valid()) return 1;
    const CloudShadowStats st = apply_cloud_shadow(img, cam, map);
    if (!write_file(out + "/m8_cloud_shadow_after.png",
                    render::soft_encode_png(img)))
      return 1;
    std::printf(
        "M8 cloud_shadow map mean_T=%.3f min_T=%.3f ground_px=%llu "
        "darkened=%llu mean_att=%.3f lum %.2f->%.2f fnv=%016llx\n",
        map.mean_transmittance, map.min_transmittance,
        static_cast<unsigned long long>(st.ground_pixels),
        static_cast<unsigned long long>(st.darkened_pixels),
        st.mean_attenuation, st.mean_luminance_before,
        st.mean_luminance_after,
        static_cast<unsigned long long>(img.fnv1a()));
  }

  // ---- M8 Gerstner ocean mesh render ----
  {
    std::vector<render::SoftTriangle> tris;
    const std::size_t added = build_ocean_mesh(
        OceanSpectrum::default_spectrum(), 0, 60.0f, 320.0f, 48, 12.0f, 0,
        tris);
    std::vector<render::SoftMaterial> mats = {
        flat({0.03f, 0.10f, 0.16f}, 0.12f)};  // flat: procedural
        // Ocean foam band is world-z keyed, wrong on a mesh
    render::SoftCamera cam;
    cam.pos = {0, 7.0f, -55.0f};
    cam.look = {0, 0.5f, 80.0f};
    cam.fov_deg = 52.0f;
    render::SoftEnvironment env = render::soft_environment_at(17.2f);
    env.distant_ridge = false;
    const render::SoftImage img =
        render::render_software(tris, mats, cam, env, 480, 270, 256);
    if (!write_file(out + "/m8_ocean_mesh.png",
                    render::soft_encode_png(img)))
      return 1;
    std::printf("M8 ocean_mesh triangles=%zu fnv=%016llx\n", added,
                static_cast<unsigned long long>(img.fnv1a()));
  }

  // ---- M9 manifest file with embedded encode plan ----
  {
    EncodeRequest req;
    req.frame_count = 96;
    req.fps = 24.0;
    req.gop_frames = 24;
    req.target_video_bitrate_bps = 4'000'000.0;
    req.complexity.assign(96, 1.0f);
    for (int i = 48; i < 96; ++i)
      req.complexity[static_cast<std::size_t>(i)] = 2.0f;
    const EncodePlan plan = plan_encode(req);
    if (!plan.ok()) return 1;
    // Synthetic manifest frame entries (format-level only;
    // sha256 fields are placeholders, not real frame bytes).
    std::string manifest =
        "{\"format\":\"wf-m9-capture-manifest\",\"version\":1,"
        "\"fps\":24.0,\"frame_count\":96,\"frames\":[";
    char buf[256];
    for (int i = 0; i < 96; ++i) {
      std::snprintf(buf, sizeof(buf),
                    "%s{\"index\":%d,\"time_s\":%.6f,\"size\":64,"
                    "\"sha256\":\"%064x\"}",
                    i ? "," : "", i, i / 24.0, i + 1);
      manifest += buf;
    }
    manifest += "]}";
    const std::string embedded =
        embed_encode_plan(manifest, plan, req.gop_frames, req.fps);
    if (embedded.empty()) return 1;
    if (!write_text(out + "/m9_manifest_with_plan.json", embedded))
      return 1;
    const ManifestPlanCheck check = parse_manifest_encode_plan(embedded);
    std::set<int> verified;
    for (int i = 0; i < 96; ++i) verified.insert(i);
    verified.erase(30);
    verified.erase(70);
    const ManifestResumeCheck resume =
        manifest_resume_check(embedded, verified, {70});
    std::printf(
        "M9 manifest+plan parse_ok=%d digest=%s resume missing=%zu "
        "corrupt=%zu frames_to_encode=%zu kept=%zu ready=%d\n",
        check.ok() ? 1 : 0,
        hex64(encode_plan_digest(plan, req.gop_frames, req.fps)).c_str(),
        resume.missing.size(), resume.corrupt.size(),
        resume.frames_to_encode.size(), resume.encoded_verified.size(),
        resume.encode_ready ? 1 : 0);
    if (!check.ok() || !resume.ok()) return 1;
  }

  // ---- M10 sequencer2 summary ----
  {
    Sequencer2 seq;
    SkeletalClip sc;
    sc.name = "wave";
    sc.skeleton.joint_names = {"root", "spine", "head"};
    sc.skeleton.parents = {-1, 0, 1};
    sc.skeleton.bind_pose.resize(3);
    sc.skeleton.bind_pose[1].translation = {0, 0.5f, 0};
    sc.skeleton.bind_pose[2].translation = {0, 0.5f, 0};
    sc.clip.name = "wave";
    sc.clip.duration_s = 2.0f;
    framework::AnimChannel root_t;
    root_t.joint = 0;
    root_t.path = framework::AnimPath::Translation;
    root_t.vec_keys = {{0.0f, {0, 0, 0}, {}, {}},
                       {1.0f, {0, 0.4f, 0}, {}, {}},
                       {2.0f, {0, 0, 0}, {}, {}}};
    sc.clip.channels = {root_t};
    sc.start_s = 0.0;
    sc.end_s = 5.0;
    seq.skeletal = {sc};
    seq.shots = {{"wide", {0, 2, 10}, {0, 1, 0}, 50.0f},
                 {"close", {2, 1.6f, 3}, {0, 1.4f, 0}, 35.0f},
                 {"aerial", {-20, 15, -20}, {0, 0, 0}, 60.0f}};
    seq.cuts = {{0.0, "wide", CutTransition::Hard, 0.0},
                {2.0, "close", CutTransition::Dissolve, 1.0},
                {4.0, "aerial", CutTransition::Hard, 0.0}};
    seq.remap.keys = {{0.0, 0.0}, {2.0, 2.0}, {4.0, 2.5}, {5.0, 4.25}};
    const auto snaps = seq.frame_snapshots(24.0, 5.0);
    int cut_events = 0;
    for (const auto& s : snaps)
      cut_events += static_cast<int>(s.cut_events_fired.size());
    std::printf(
        "M10 seq2 snapshots=%zu cut_events=%d first_hash=%016llx "
        "mid_shot=%s alpha=%.2f rate=%.2f last_shot=%s "
        "pose_joints=%zu root_y_f36=%.3f\n",
        snaps.size(), cut_events,
        static_cast<unsigned long long>(snaps.front().hash),
        snaps[60].active_shot.c_str(), snaps[60].dissolve_alpha,
        snaps[60].playback_rate, snaps.back().active_shot.c_str(),
        snaps[36].pose.size(),
        snaps[36].pose.empty() ? 0.0f : snaps[36].pose[0].translation.y);
  }

  // ---- M11 full census, both anchors ----
  {
    const std::string json = read_file(census_path);
    if (json.empty()) {
      std::fprintf(stderr, "census read failed: %s\n", census_path.c_str());
      return 1;
    }
    const auto palette = full_palette();
    // Saltflat keeps the first-cut 18.7h anchor env; diamond
    // beach_wide at 18.7h is near-black on black sand, so
    // 17.0h for both instance and reference (disclosed).
    const render::SoftEnvironment env_salt =
        render::soft_environment_at(18.7f);
    const render::SoftEnvironment env_diamond =
        render::soft_environment_at(17.0f);
    struct SceneJob {
      std::size_t index;
      const char* anchor;
      const char* file;
      bool diamond;
    };
    const SceneJob jobs[] = {
        {0, "day1_first_render", "/m11_full_saltflat.png", false},
        {1, "beach_wide", "/m11_full_diamond.png", true},
        {1, "ice_closeup", "/m11_full_diamond_closeup.png", true},
    };
    for (const auto& job : jobs) {
      const SceneCensus census = parse_instance_census(json, job.index);
      if (!census.ok()) {
        std::fprintf(stderr, "census parse: %s\n", census.error.c_str());
        return 1;
      }
      const SceneCensus::Anchor* anchor = nullptr;
      for (const auto& a : census.anchors)
        if (a.name == job.anchor) anchor = &a;
      if (anchor == nullptr) {
        std::fprintf(stderr, "anchor missing: %s\n", job.anchor);
        return 1;
      }
      const InstanceBuild build =
          build_render_instances(census.entities, palette);
      if (!build.error.empty()) {
        std::fprintf(stderr, "instance build: %s\n", build.error.c_str());
        return 1;
      }
      std::vector<render::SoftTriangle> tris;
      const std::size_t added = expand_instances(build.instances, tris);
      render::SoftCamera cam;
      cam.pos = anchor->pos;
      cam.look = anchor->look;
      cam.fov_deg = anchor->fov_deg;
      const render::SoftEnvironment& env =
          job.diamond ? env_diamond : env_salt;
      const render::SoftImage img =
          render::render_software(tris, build.materials, cam, env, 640, 360,
                                  512);
      std::vector<render::SoftTriangle> ref_tris;
      std::vector<render::SoftMaterial> ref_mats;
      const bool ref_ok = job.diamond
                              ? render::build_diamond_beach_reference_scene(
                                    ref_tris, ref_mats)
                              : render::build_saltflat_reference_scene(
                                    ref_tris, ref_mats);
      if (!ref_ok) return 1;
      const render::SoftImage ref_img = render::render_software(
          ref_tris, ref_mats, cam, env, 640, 360, 512);
      const render::SoftImageDiff diff =
          render::soft_image_diff(img, ref_img);
      if (!write_file(out + job.file, render::soft_encode_png(img)))
        return 1;
      std::printf(
          "M11 %s anchor=%s instances=%zu triangles=%zu fnv=%016llx "
          "diff_vs_reference changed=%llu/%llu mean_abs=%.3f max=%d\n",
          job.diamond ? "diamond" : "saltflat", job.anchor,
          build.instances.size(), added,
          static_cast<unsigned long long>(img.fnv1a()),
          static_cast<unsigned long long>(diff.changed_pixels),
          static_cast<unsigned long long>(diff.pixels),
          diff.mean_abs_channel, diff.max_abs_channel);
      for (const auto& [gap, count] : build.gap_counts)
        std::printf("M11 gap x%d: %s\n", count, gap.c_str());
    }
  }
  return 0;
}
