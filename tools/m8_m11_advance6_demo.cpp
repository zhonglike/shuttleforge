// Shuttleforge M8-M11 advance sixth-cut evidence demo.
// Usage: m8_m11_advance6_demo <evidence_out_dir> <frames_tmp_dir>
//  M9: 240 real-pixel PPM frames (same content family as
//      5th cut: cuts 72/168, spike 96..143) + strict-VBV
//      ffmpeg args + per-GOP bits budget table file for
//      tools/m9_vbv_budget.sh (measured GOP + 1 s window
//      re-verification).
//  M10: dissolve document playback + merged Sequencer
//      evaluation evidence text (events, weights, hashes).
//  M11: ice translucency close-up (opaque vs palette-
//      baked transmission, sun behind chunk) and grass
//      wind weather strip (calm Clear vs Thunderstorm
//      presets, same tufts, t where gust differs).
// CPU software layer; real GPU NOT_VERIFIED.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance6.h"

using namespace wf;
using namespace wf::milestone;

namespace {
bool write_file(const std::string& path, const void* data,
                std::size_t n) {
  FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) return false;
  bool ok = std::fwrite(data, 1, n, f) == n;
  std::fclose(f);
  return ok;
}
bool write_text(const std::string& path, const std::string& s) {
  return write_file(path, s.data(), s.size());
}
render::SoftMaterial flat(Vec3 c, float rough) {
  render::SoftMaterial m;
  m.pbr.basecolor = c;
  m.pbr.roughness = rough;
  return m;
}
void add_quad(std::vector<render::SoftTriangle>& tris, Vec3 a, Vec3 b,
              Vec3 c, Vec3 d, Vec3 n, std::uint32_t mat) {
  const Vec3 quad[4] = {a, b, c, d};
  const int idx[2][3] = {{0, 1, 2}, {0, 2, 3}};
  for (const auto& q : idx) {
    render::SoftTriangle t;
    for (int k = 0; k < 3; ++k) {
      t.v[k] = quad[q[k]];
      t.n[k] = n;
      t.uv[k] = Vec2{0, 0};
    }
    t.material = mat;
    tris.push_back(t);
  }
}
std::uint32_t hash2(int x, int y, int seed) {
  std::uint32_t h = static_cast<std::uint32_t>(x) * 0x8da6b343u +
                    static_cast<std::uint32_t>(y) * 0xd8163841u +
                    static_cast<std::uint32_t>(seed) * 0xcb1ab31fu;
  h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12;
  return h;
}
CameraCut hard(double at, const char* shot) {
  CameraCut c;
  c.at_s = at;
  c.shot = shot;
  c.transition = CutTransition::Hard;
  return c;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc < 3) {
    std::fprintf(stderr, "usage: %s <out_dir> <frames_dir>\n", argv[0]);
    return 2;
  }
  const std::string out = argv[1];
  const std::string frames_dir = argv[2];

  // ---- M9: frames + strict args + GOP budget table ----
  {
    const int W = 320, H = 180, N = 240;
    for (int f = 0; f < N; ++f) {
      const int shot = f < 72 ? 0 : (f < 168 ? 1 : 2);
      const bool spike = f >= 96 && f < 144;
      std::vector<std::uint8_t> rgb(W * H * 3);
      for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
          std::uint8_t* px = &rgb[(y * W + x) * 3];
          if (spike) {
            std::uint32_t h = hash2(x, y, f);
            px[0] = h & 0xff;
            px[1] = (h >> 8) & 0xff;
            px[2] = (h >> 16) & 0xff;
          } else {
            const int cx = 40 + (f * 2) % 240, cy = 90;
            const int d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy);
            const int base_r = shot == 0 ? 70 : shot == 1 ? 40 : 90;
            const int base_g = shot == 0 ? 90 : shot == 1 ? 120 : 60;
            const int base_b = shot == 0 ? 140 : shot == 1 ? 80 : 110;
            if (d2 < 900) {
              px[0] = 240; px[1] = 210; px[2] = 120;
            } else {
              px[0] = static_cast<std::uint8_t>(base_r + y / 3);
              px[1] = static_cast<std::uint8_t>(base_g + x / 6);
              px[2] = static_cast<std::uint8_t>(base_b + (x + y) / 8);
            }
          }
        }
      char path[1024];
      std::snprintf(path, sizeof(path), "%s/frame_%04d.ppm",
                    frames_dir.c_str(), f);
      char header[64];
      const int hn = std::snprintf(header, sizeof(header),
                                   "P6\n%d %d\n255\n", W, H);
      FILE* fp = std::fopen(path, "wb");
      if (!fp) return 1;
      std::fwrite(header, 1, hn, fp);
      std::fwrite(rgb.data(), 1, rgb.size(), fp);
      std::fclose(fp);
    }
    EncodeRequest req;
    req.frame_count = N;
    req.fps = 24.0;
    req.gop_frames = 48;
    req.target_video_bitrate_bps = 2'000'000.0;
    req.audio_sample_rate = 0;
    // Complexity mirrors the content: spike GOP allocated
    // more, budget table must show it against the cap.
    req.complexity.assign(N, 1.0f);
    for (int i = 96; i < 144; ++i) req.complexity[i] = 6.0f;
    const EncodePlan plan = plan_encode(req);
    if (!plan.ok()) return 1;
    const std::vector<CameraCut> cuts = {hard(3.0, "beach"),
                                         hard(7.0, "saltflat")};
    const FfmpegCutArgs a = ffmpeg_x264_args_with_cuts(req, plan, cuts);
    if (!a.ok()) return 1;
    FfmpegX264Args strict_args = a.base;
    const AppliedVbv vbv =
        apply_vbv_profile(strict_args, req, FfmpegVbvProfile{});
    const GopBitsTable table =
        vbv_budget_table(req, plan, FfmpegVbvProfile{});
    std::string text = strict_args.shell + "\n";
    text += "expected_keyframes";
    for (int f : a.all_keyframe_frames)
      text += " " + std::to_string(f);
    text += "\nmaxrate_bps " + std::to_string(vbv.maxrate_bps) +
            "\nbufsize_bits " + std::to_string(vbv.bufsize_bits) +
            "\n";
    if (!write_text(frames_dir + "/ffmpeg_args.txt", text)) return 1;
    std::string budget = "gop first_frame frames budget_bits "
                         "cap_bits overrun\n";
    char line[256];
    for (const GopBitsRow& r : table.rows) {
      std::snprintf(line, sizeof(line), "%d %d %d %lld %lld %d\n",
                    r.gop_index, r.first_frame, r.frame_count,
                    static_cast<long long>(r.budget_bits),
                    static_cast<long long>(r.cap_bits),
                    r.overrun ? 1 : 0);
      budget += line;
    }
    for (const std::string& v : table.violations)
      budget += "violation " + v + "\n";
    if (!write_text(out + "/m9_gop_budget_table.txt", budget))
      return 1;
    std::printf("[m9] budget rows=%zu violations=%zu\n",
                table.rows.size(), table.violations.size());
    for (const GopBitsRow& r : table.rows)
      std::printf("  gop%d first=%d frames=%d budget=%lld "
                  "cap=%lld overrun=%d\n",
                  r.gop_index, r.first_frame, r.frame_count,
                  static_cast<long long>(r.budget_bits),
                  static_cast<long long>(r.cap_bits),
                  r.overrun ? 1 : 0);
  }

  // ---- M10: playback + merged evidence ----
  {
    DissolveDocument doc;
    doc.cuts = {hard(0.0, "saltflat_wide")};
    CameraCut dis;
    dis.at_s = 2.0;
    dis.shot = "beach_anchor";
    dis.transition = CutTransition::Dissolve;
    dis.dissolve_s = 1.0;
    doc.cuts.push_back(dis);
    doc.cuts.push_back(hard(5.0, "diamond"));
    DissolveTrack t;
    t.from_shot = "saltflat_wide";
    t.to_shot = "beach_anchor";
    t.keys = {{2.0, 0.0f}, {2.5, 0.35f}, {3.0, 1.0f}};
    doc.tracks = {t};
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
        evaluate_merged_playback(seq, doc, 24.0, 168,
                                 "saltflat_wide");
    if (!mp.ok()) {
      std::fprintf(stderr, "merged playback %s\n", mp.error.c_str());
      return 1;
    }
    std::string log;
    char line[512];
    for (int f : {0, 47, 48, 54, 60, 66, 71, 72, 119, 120, 167}) {
      const MergedPlaybackFrame& mf = mp.frames[f];
      std::string ev;
      for (const std::string& e : mf.dissolve.events)
        ev += (ev.empty() ? "" : ",") + e;
      std::snprintf(line, sizeof(line),
                    "frame %3d t=%.3f shot_a=%s shot_b=%s "
                    "weight_b=%.3f dissolving=%d events=%s "
                    "cam_x=%.3f fov=%.2f hash=%016llx\n",
                    f, mf.dissolve.t_s,
                    mf.dissolve.shot_a.c_str(),
                    mf.dissolve.shot_b.empty()
                        ? "-"
                        : mf.dissolve.shot_b.c_str(),
                    static_cast<double>(mf.dissolve.weight_b),
                    mf.dissolve.dissolving ? 1 : 0,
                    ev.empty() ? "-" : ev.c_str(),
                    static_cast<double>(mf.seq.camera_pos.x),
                    static_cast<double>(mf.seq.camera_fov_deg),
                    static_cast<unsigned long long>(mf.hash));
      log += line;
    }
    std::snprintf(line, sizeof(line),
                  "merged_hash=%016llx frames=%zu\n",
                  static_cast<unsigned long long>(mp.hash),
                  mp.frames.size());
    log += line;
    if (!write_text(out + "/m10_merged_playback.txt", log))
      return 1;
    std::printf("[m10] merged playback ok hash=%016llx\n",
                static_cast<unsigned long long>(mp.hash));
  }

  // ---- M11: ice translucency + weather grass ----
  render::SoftEnvironment env;
  env.sun_elevation_deg = 10.0f;
  env.sun_direction = Vec3{0.15f, 0.28f, -0.95f}.normalized();
  env.distant_ridge = false;
  env.sky_color = Vec3{0.30f, 0.42f, 0.58f};
  env.fog_color = Vec3{0.45f, 0.52f, 0.60f};
  env.ocean_color = Vec3{0.05f, 0.10f, 0.16f};
  {
    // Palette-bake translucency: 24 materials quantizing
    // ice_translucency_shade brightness/hue per triangle.
    // Left chunk opaque flat, right chunk palette-baked,
    // sun behind both (env.sun_direction toward -z).
    const int kPalette = 24;
    std::vector<render::SoftMaterial> mats;
    mats.push_back(flat(Vec3{0.05f, 0.05f, 0.055f}, 0.95f));  // 0 sand
    mats.push_back(flat(Vec3{0.62f, 0.78f, 0.88f}, 0.28f));   // 1 opaque
    const IceTranslucencyParams ip;
    const Vec3 view{0, 0.25f, 1};
    // Palette entries are shade samples over a normal fan
    // so material colour itself carries the transmission.
    // Palette ramp deep absorbed blue -> bright transmitted
    // cyan; per-triangle index from shade luminance below.
    for (int i = 0; i < kPalette; ++i) {
      const float u = static_cast<float>(i) / (kPalette - 1);
      const Vec3 deep{0.06f, 0.20f, 0.38f};
      const Vec3 bright{0.78f, 0.91f, 0.98f};
      mats.push_back(flat(deep + (bright - deep) * u, 0.22f));
    }
    std::vector<render::SoftTriangle> tris;
    add_quad(tris, Vec3{-30, 0, -30}, Vec3{30, 0, -30},
             Vec3{30, 0, 30}, Vec3{-30, 0, 30}, Vec3{0, 1, 0}, 0);
    IceSculptParams sp;
    sp.subdivisions = 3;
    build_sculpted_ice(Vec3{-1.15f, 0.0f, 0.0f}, sp, 1, tris);
    const std::size_t begin = tris.size();
    build_sculpted_ice(Vec3{1.15f, 0.0f, 0.0f}, sp, 1, tris);
    // Assign palette material by per-triangle shade index:
    // quantize transmission gate * absorption brightness.
    for (std::size_t i = begin; i < tris.size(); ++i) {
      const Vec3 c = ice_translucency_shade(
          tris[i].n[0], view, env.sun_direction, ip);
      const float lum = 0.2126f * c.x + 0.7152f * c.y +
                        0.0722f * c.z;
      const int idx = std::clamp(
          static_cast<int>(std::lround(lum * (kPalette - 1))),
          0, kPalette - 1);
      tris[i].material = static_cast<std::uint32_t>(2 + idx);
    }
    render::SoftCamera cam;
    cam.pos = Vec3{0.0f, 1.0f, 4.4f};
    cam.look = Vec3{0.0f, 0.35f, -0.4f};
    cam.fov_deg = 46.0f;
    const render::SoftImage img =
        render::render_software(tris, mats, cam, env, 960, 540, 512);
    const std::vector<std::uint8_t> png = render::soft_encode_png(img);
    if (!write_file(out + "/m11_ice_translucency.png", png.data(),
                    png.size()))
      return 1;
    std::printf("[m11] ice translucency fnv=%016llx\n",
                static_cast<unsigned long long>(img.fnv1a()));
  }
  {
    // Grass weather strip: Clear (2 m/s) vs Thunderstorm
    // (14 m/s) presets, same tufts, three times each row
    // would be wide; two panels at t=2.0 s same phase base.
    const std::vector<render::SoftMaterial> mats = {
        flat(Vec3{0.45f, 0.40f, 0.33f}, 0.95f),
        flat(Vec3{0.16f, 0.34f, 0.12f}, 0.9f)};
    const int PW = 640, PH = 400;
    render::SoftImage strip;
    strip.width = PW * 2;
    strip.height = PH;
    strip.rgb.assign(strip.width * PH * 3, 0);
    const world::WeatherParams weathers[2] = {
        world::weather_preset(world::WeatherKind::Clear),
        world::weather_preset(world::WeatherKind::Thunderstorm)};
    // Pick t maximising storm tip excursion so the lean is
    // legible in a still; same t for both panels.
    double best_t = 0.0;
    float best_mag = -1.0f;
    {
      world::WeatherParams w = weathers[1];
      w.wind_dir_rad = 0.35f;
      for (int i = 0; i < 320; ++i) {
        const double t = i * 0.05;
        const float mag = grass_wind_offset_weather(
                              Vec3{0, 0, 0}, 1.0f, t, w)
                              .length();
        if (mag > best_mag) { best_mag = mag; best_t = t; }
      }
    }
    std::printf("[m11] weather strip t=%.2f storm tip=%.3fm\n",
                best_t, static_cast<double>(best_mag));
    for (int panel = 0; panel < 2; ++panel) {
      world::WeatherParams w = weathers[panel];
      w.wind_dir_rad = 0.35f;  // toward +x/+z, visible lean
      std::vector<render::SoftTriangle> tris;
      add_quad(tris, Vec3{-30, 0, -30}, Vec3{30, 0, -30},
               Vec3{30, 0, 30}, Vec3{-30, 0, 30}, Vec3{0, 1, 0}, 0);
      for (int i = 0; i < 90; ++i) {
        const float gx = -2.6f + (i % 15) * 0.37f +
                         0.1f * ((i * 37) % 10) / 10.0f;
        const float gz = -1.8f + (i / 15) * 0.55f;
        GrassBladeParams gp;
        gp.seed = static_cast<std::uint32_t>(100 + i);
        gp.height_m = 0.5f;
        const std::size_t begin = tris.size();
        build_grass_blade_cards(Vec3{gx, 0, gz},
                                float(i * 37 % 180), gp, 1, tris);
        // Apply weather offset per vertex (height fraction).
        for (std::size_t k = begin; k < tris.size(); ++k)
          for (int v = 0; v < 3; ++v) {
            const float hf = tris[k].v[v].y / gp.height_m;
            tris[k].v[v] = tris[k].v[v] +
               grass_wind_offset_weather(
                               Vec3{gx, 0, gz}, hf, best_t, w);
          }
      }
      render::SoftCamera cam;
      cam.pos = Vec3{0.0f, 0.85f, 3.4f};
      cam.look = Vec3{0.0f, 0.28f, -0.6f};
      cam.fov_deg = 50.0f;
      const render::SoftImage img =
          render::render_software(tris, mats, cam, env, PW, PH, 256);
      for (int y = 0; y < PH; ++y)
        std::memcpy(&strip.rgb[(y * strip.width + panel * PW) * 3],
                    &img.rgb[y * PW * 3], PW * 3);
      const GrassWindParams gp2 = grass_wind_from_weather(w);
      std::printf("[m11] weather panel %d speed=%.1f amp=%.3f "
                  "cycles=%d gust=%d fnv=%016llx\n",
                  panel, static_cast<double>(w.wind_speed_ms),
                  static_cast<double>(gp2.amplitude_m),
                  gp2.cycles_per_loop, gp2.gust_cycles,
                  static_cast<unsigned long long>(img.fnv1a()));
    }
    const std::vector<std::uint8_t> png = render::soft_encode_png(strip);
    if (!write_file(out + "/m11_grass_weather_wind.png", png.data(),
                    png.size()))
      return 1;
  }
  return 0;
}
