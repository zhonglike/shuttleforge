// M8/M9/M10+/M11+ advance evidence demo (2026-12-25).
// Writes: M8 cloud+ocean CPU image, M11 instance-scene
// render + diff vs 12-25 reference scene, M9 encode plan
// text + synthetic PPM frames for a real ffmpeg sample
// encode, M10 sequencer frame hashes. Software layer
// only; real GPU NOT_VERIFIED, formal assets do not
// exist. Usage: demo <outdir>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance.h"

using namespace wf;
using namespace wf::milestone;

namespace {
bool write_file(const std::string& path, const std::vector<std::uint8_t>& bytes) {
  FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) return false;
  const std::size_t wrote = std::fwrite(bytes.data(), 1, bytes.size(), f);
  std::fclose(f);
  return wrote == bytes.size();
}
bool write_text(const std::string& path, const std::string& text) {
  return write_file(path, {text.begin(), text.end()});
}
std::uint8_t to_byte(float linear) {
  const float srgb = std::pow(std::clamp(linear, 0.0f, 1.0f), 1.0f / 2.2f);
  return static_cast<std::uint8_t>(std::clamp(srgb * 255.0f + 0.5f, 0.0f, 255.0f));
}

render::SoftImage render_m8_cloud_ocean() {
  const int W = 480, H = 270;
  render::SoftImage img;
  img.width = W;
  img.height = H;
  img.rgb.assign(static_cast<std::size_t>(W * H * 3), 0);
  img.depth.assign(static_cast<std::size_t>(W * H), 0.0f);
  img.visibility.assign(static_cast<std::size_t>(W * H), 1.0f);
  const render::SoftEnvironment env = render::soft_environment_at(17.2f);
  world::WeatherParams weather =
      world::weather_preset(world::WeatherKind::PartlyCloudy);
  CloudParams cloud = cloud_from_weather(weather);
  cloud.coverage = 0.62f;  // evidence framing: broken deck
  cloud.feature_scale_m = 850.0f;
  const OceanSpectrum ocean = OceanSpectrum::default_spectrum();
  const Vec3 cam{0, 6.0f, 0};
  const float horizon = 0.52f;  // fraction of height
  for (int y = 0; y < H; ++y) {
    const float v = static_cast<float>(y) / H;  // 0 top
    for (int x = 0; x < W; ++x) {
      const float u = static_cast<float>(x) / W;
      Vec3 col;
      if (v < horizon) {
        // Sky gradient + cloud slab sampled where the ray
        // crosses mid-cloud height.
        const float elev = (horizon - v) * 1.15f;  // ~tan(elevation)
        col = env.sky_color * (0.55f + 0.75f * (1.0f - v / horizon)) +
              env.fog_color * (0.35f * (v / horizon));
        if (elev > 0.015f) {
          // Angular mapping onto the slab (avoids horizon
          // streaking from true perspective compression).
          const Vec3 p{(u - 0.5f) * 2800.0f, 1400.0f,
                       500.0f + (horizon - v) * 3200.0f};
          const float d = cloud_density(cloud, p, 40.0f);
          const float trans =
              cloud_sun_transmittance(cloud, {p.x, 900.0f, p.z},
                                      env.sun_direction, 40.0f, 10);
          const float sun_near =
              std::exp(-std::pow((u - 0.78f) * 2.2f, 2.0f));
          const Vec3 cloud_col =
              Vec3{0.98f, 0.90f, 0.84f} * (0.45f + 0.55f * trans) +
              Vec3{0.35f, 0.16f, 0.05f} * sun_near;
          const float horizon_fade = std::clamp(elev * 9.0f, 0.0f, 1.0f);
          const float a = std::clamp(d * 1.7f, 0.0f, 0.94f) * horizon_fade;
          col = col * (1.0f - a) + cloud_col * a;
        }
        // Sun glow toward the right.
        const float sun_u = 0.78f, sun_v = horizon - 0.16f;
        const float sd = std::hypot(u - sun_u, (v - sun_v) * 1.8f);
        col = col + Vec3{1.0f, 0.62f, 0.34f} *
                        (0.38f * std::exp(-sd * sd * 140.0f));
      } else {
        // Ocean: map pixel to water plane, Gerstner normal
        // drives fresnel sky reflection + sun glitter.
        const float depth_frac = (v - horizon) / (1.0f - horizon);
        const float dist = 9.0f + 260.0f * std::pow(depth_frac, 2.4f);
        const float wx = (u - 0.5f) * dist * 1.6f;
        const OceanSample s = ocean.sample(wx * 0.45f, dist * 0.45f, 40.0f);
        const Vec3 view = (Vec3{wx, s.height_m, dist} - cam).normalized();
        const float fres =
            std::pow(1.0f - std::max(0.0f, -view.dot(s.normal)), 3.0f);
        col = env.ocean_color * 0.9f +
              env.sky_color * (0.10f + 0.62f * fres);
        const Vec3 half = (env.sun_direction - view).normalized();
        const float spec =
            std::pow(std::max(0.0f, s.normal.dot(half)), 60.0f);
        col = col + Vec3{1.0f, 0.66f, 0.40f} * (spec * 1.1f);
        col = col * (0.92f + 0.16f * std::clamp(s.height_m, -0.5f, 0.5f));
        const float fog = std::clamp((dist - 120.0f) / 220.0f, 0.0f, 1.0f);
        col = col * (1.0f - fog * 0.7f) + env.fog_color * (fog * 0.7f);
      }
      const std::size_t i = static_cast<std::size_t>(y * W + x) * 3;
      img.rgb[i] = to_byte(col.x);
      img.rgb[i + 1] = to_byte(col.y);
      img.rgb[i + 2] = to_byte(col.z);
    }
  }
  return img;
}

render::SoftMaterial flat(Vec3 c, float rough) {
  render::SoftMaterial m;
  m.pbr.basecolor = c;
  m.pbr.roughness = rough;
  return m;
}

std::vector<SceneEntityInput> saltflat_subset() {
  std::vector<SceneEntityInput> e = {
      {"terrain", "wet_saltflat", {0, 0, 0}, {500, 0.1f, 500}, 0, {}, false},
      {"road", "asphalt", {0, 0.03f, 0}, {700, 0.05f, 7}, -45, {}, false},
      {"bus_stop", "glass", {4.5f, 1.3f, -4.5f}, {4.2f, 2.6f, 1.6f}, 0, {}, false},
      {"vending_machine", "vending_red", {6.8f, 1.0f, -6.8f}, {1.1f, 2.0f, 0.8f}, 0, {}, false},
  };
  for (int i = 0; i < 9; ++i) {
    const float along = -60.0f + i * 15.0f;
    e.push_back({"power_pole", "concrete_pole",
                 {along * 0.7071f + 6.0f, 4.0f, along * 0.7071f - 6.0f},
                 {0.35f, 8.0f, 0.35f}, 0, {}, false});
  }
  e.push_back({"wire", "wire", {-36.4f, 7.6f, -48.4f}, {1, 1, 1}, 0,
               {48.4f, 7.6f, 36.4f}, true});
  for (int i = 0; i < 40; ++i) {
    e.push_back({"grass_tuft", "dry_grass",
                 {-30.0f + (i * 37 % 61), 0, -25.0f + (i * 53 % 51)},
                 {0.5f, 0.45f, 0.5f}, static_cast<float>(i * 29 % 180), {}, false});
  }
  return e;
}
}  // namespace

int main(int argc, char** argv) {
  const std::string out = argc > 1 ? argv[1] : ".";
  // M8 image.
  const render::SoftImage m8 = render_m8_cloud_ocean();
  if (!write_file(out + "/m8_cloud_ocean.png", render::soft_encode_png(m8))) {
    std::fprintf(stderr, "write m8 png failed\n");
    return 1;
  }
  std::printf("M8 cloud/ocean 480x270 fnv=%016llx\n",
              static_cast<unsigned long long>(m8.fnv1a()));

  // M11 instance render + diff vs reference scene.
  std::map<std::string, render::SoftMaterial> palette = {
      {"wet_saltflat", flat({0.55f, 0.50f, 0.45f}, 0.6f)},
      {"asphalt", flat({0.06f, 0.06f, 0.07f}, 0.4f)},
      {"concrete_pole", flat({0.35f, 0.34f, 0.32f}, 0.85f)},
      {"wire", flat({0.02f, 0.02f, 0.02f}, 0.6f)},
      {"glass", flat({0.10f, 0.22f, 0.28f}, 0.1f)},
      {"vending_red", flat({0.45f, 0.06f, 0.05f}, 0.4f)},
      {"dry_grass", flat({0.30f, 0.34f, 0.13f}, 0.95f)},
  };
  palette["wet_saltflat"].procedural = render::SoftProcedural::Ground;
  const InstanceBuild build = build_render_instances(saltflat_subset(), palette);
  if (!build.error.empty()) {
    std::fprintf(stderr, "instance build: %s\n", build.error.c_str());
    return 1;
  }
  std::vector<render::SoftTriangle> tris;
  const std::size_t added = expand_instances(build.instances, tris);
  render::SoftCamera cam;
  // scene_prep camera anchor day1_first_render.
  cam.pos = {-38.0f, 3.2f, 30.0f};
  cam.look = {6.8f, 1.4f, -6.8f};
  cam.fov_deg = 55.0f;
  const render::SoftEnvironment env = render::soft_environment_at(18.7f);
  const render::SoftImage inst_img =
      render::render_software(tris, build.materials, cam, env, 640, 360, 512);
  std::vector<render::SoftTriangle> ref_tris;
  std::vector<render::SoftMaterial> ref_mats;
  if (!render::build_saltflat_reference_scene(ref_tris, ref_mats)) return 1;
  const render::SoftImage ref_img =
      render::render_software(ref_tris, ref_mats, cam, env, 640, 360, 512);
  const render::SoftImageDiff diff = render::soft_image_diff(inst_img, ref_img);
  if (!write_file(out + "/m11_instance_saltflat.png",
                  render::soft_encode_png(inst_img)))
    return 1;
  std::printf(
      "M11 instances=%zu triangles=%zu fnv=%016llx diff_vs_reference "
      "changed=%llu/%llu mean_abs=%.3f max=%d\n",
      build.instances.size(), added,
      static_cast<unsigned long long>(inst_img.fnv1a()),
      static_cast<unsigned long long>(diff.changed_pixels),
      static_cast<unsigned long long>(diff.pixels), diff.mean_abs_channel,
      diff.max_abs_channel);
  for (const auto& [gap, count] : build.gap_counts)
    std::printf("M11 gap x%d: %s\n", count, gap.c_str());

  // M9 plan + synthetic PPM frames for ffmpeg sample.
  EncodeRequest req;
  req.frame_count = 48;
  req.fps = 24.0;
  req.gop_frames = 24;
  req.target_video_bitrate_bps = 2'000'000.0;
  req.complexity.assign(48, 1.0f);
  for (int i = 24; i < 48; ++i) req.complexity[static_cast<std::size_t>(i)] = 2.0f;
  req.subtitles = {{0.25, 1.25, "M9 sample"}, {1.25, 2.0, "resume demo"}};
  const EncodePlan plan = plan_encode(req);
  if (!plan.ok()) return 1;
  std::set<int> verified;
  for (int i = 0; i < 48; ++i) verified.insert(i);
  verified.erase(30);
  const ResumeEncodePlan resume = resume_encode(plan, verified, {7});
  char buf[512];
  std::string text;
  std::snprintf(buf, sizeof(buf),
                "frames=%d duration=%.3fs total_video_bits=%lld "
                "audio_packets=%zu chain_ok=%d\n",
                req.frame_count, plan.duration_s,
                static_cast<long long>(plan.total_video_bits),
                plan.audio_packets.size(),
                verify_hash_chain(plan, req.complexity) == -1 ? 1 : 0);
  text += buf;
  std::snprintf(buf, sizeof(buf),
                "resume corrupt={7} missing={30} gops_touched=%zu "
                "frames_to_encode=%zu first=%d last=%d\n",
                resume.gops_touched.size(), resume.frames_to_encode.size(),
                resume.frames_to_encode.empty() ? -1 : resume.frames_to_encode.front(),
                resume.frames_to_encode.empty() ? -1 : resume.frames_to_encode.back());
  text += buf;
  for (const auto& f : plan.frames) {
    std::snprintf(buf, sizeof(buf), "f%02d pts=%.4f kind=%c gop=%d bits=%lld chain=%016llx\n",
                  f.index, f.pts_s,
                  f.kind == FrameKind::I ? 'I' : (f.kind == FrameKind::P ? 'P' : 'B'),
                  f.gop_index, static_cast<long long>(f.bits_budget),
                  static_cast<unsigned long long>(f.hash_chain));
    text += buf;
  }
  if (!write_text(out + "/m9_encode_plan.txt", text)) return 1;
  std::printf("M9 plan frames=48 bits=%lld audio_packets=%zu resume_frames=%zu\n",
              static_cast<long long>(plan.total_video_bits),
              plan.audio_packets.size(), resume.frames_to_encode.size());
  // Synthetic frames: moving bright box over gradient.
  for (int i = 0; i < 48; ++i) {
    const int W = 160, H = 90;
    std::string ppm = "P6\n160 90\n255\n";
    std::vector<std::uint8_t> bytes(ppm.begin(), ppm.end());
    for (int y = 0; y < H; ++y)
      for (int x = 0; x < W; ++x) {
        const bool box = x >= 10 + i * 2 && x < 34 + i * 2 && y >= 30 && y < 54;
        bytes.push_back(box ? 240 : static_cast<std::uint8_t>(x));
        bytes.push_back(box ? 200 : static_cast<std::uint8_t>(y * 2));
        bytes.push_back(box ? 120 : 160);
      }
    char name[64];
    std::snprintf(name, sizeof(name), "/frame_%03d.ppm", i);
    if (!write_file(out + name, bytes)) return 1;
  }

  // M10 sequencer snapshots summary.
  Sequencer seq;
  SeqClip cam_clip;
  cam_clip.kind = TrackKind::Camera;
  cam_clip.start_s = 0.0;
  cam_clip.end_s = 2.0;
  cam_clip.channels["pos.x"] = {{0, 19, 0, -4, Ease::Linear},
                                {2, 10, -4, 0, Ease::Linear}};
  cam_clip.channels["pos.y"] = {{0, 2.3, 0, 0, Ease::EaseInOut},
                                {2, 1.7, 0, 0, Ease::Linear}};
  cam_clip.channels["pos.z"] = {{0, 7.5, 0, -3, Ease::Linear},
                                {2, 2.0, -3, 0, Ease::Linear}};
  SeqClip subs;
  subs.kind = TrackKind::Subtitle;
  subs.start_s = 0.0;
  subs.end_s = 2.0;
  subs.events = {{0.25, 1.0, "M9 sample"}, {1.25, 0.75, "resume demo"}};
  seq.clips = {cam_clip, subs};
  const auto snaps = seq.frame_snapshots(24.0, 2.0);
  std::printf("M10 snapshots=%zu first_hash=%016llx last_hash=%016llx "
              "subtitle_f24=%s\n",
              snaps.size(),
              static_cast<unsigned long long>(snaps.front().hash),
              static_cast<unsigned long long>(snaps.back().hash),
              snaps[24].subtitle.c_str());
  return 0;
}
