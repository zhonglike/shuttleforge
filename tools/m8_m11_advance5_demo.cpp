// Shuttleforge M8-M11 advance fifth-cut evidence demo.
// Usage: m8_m11_advance5_demo <evidence_out_dir> <frames_tmp_dir>
//  M9: 240 real-pixel PPM frames (10 s @24fps, hard cuts
//      at frames 72/168, complexity spike seconds 4-6)
//      + plan/cut-driven ffmpeg args file for
//      tools/m9_vbv_long.sh (VBV + keyframe ffprobe check).
//  M10: dissolve editor op sequence evidence text.
//  M11: sculpted ice vs old box close-up render; grass
//      wind sway three-frame strip (t=0, 16/3, 32/3 s).
// CPU software layer; real GPU NOT_VERIFIED.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance5.h"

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
void add_box(std::vector<render::SoftTriangle>& tris, Vec3 center,
             Vec3 half, std::uint32_t mat) {
  const Vec3 c[8] = {
      center + Vec3{-half.x, -half.y, -half.z},
      center + Vec3{half.x, -half.y, -half.z},
      center + Vec3{half.x, half.y, -half.z},
      center + Vec3{-half.x, half.y, -half.z},
      center + Vec3{-half.x, -half.y, half.z},
      center + Vec3{half.x, -half.y, half.z},
      center + Vec3{half.x, half.y, half.z},
      center + Vec3{-half.x, half.y, half.z}};
  const int faces[6][4] = {{0, 1, 2, 3}, {5, 4, 7, 6}, {4, 0, 3, 7},
                           {1, 5, 6, 2}, {3, 2, 6, 7}, {4, 5, 1, 0}};
  const Vec3 normals[6] = {{0, 0, -1}, {0, 0, 1}, {-1, 0, 0},
                           {1, 0, 0},  {0, 1, 0}, {0, -1, 0}};
  for (int f = 0; f < 6; ++f)
    add_quad(tris, c[faces[f][0]], c[faces[f][1]], c[faces[f][2]],
             c[faces[f][3]], normals[f], mat);
}
std::uint32_t hash2(int x, int y, int seed) {
  std::uint32_t h = static_cast<std::uint32_t>(x) * 0x8da6b343u +
                    static_cast<std::uint32_t>(y) * 0xd8163841u +
                    static_cast<std::uint32_t>(seed) * 0xcb1ab31fu;
  h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12;
  return h;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc < 3) {
    std::fprintf(stderr, "usage: %s <out_dir> <frames_dir>\n", argv[0]);
    return 2;
  }
  const std::string out = argv[1];
  const std::string frames_dir = argv[2];

  // ---- M9: 240 frames, cuts at 72/168, spike 96..143 ----
  {
    const int W = 320, H = 180, N = 240;
    for (int f = 0; f < N; ++f) {
      const int shot = f < 72 ? 0 : (f < 168 ? 1 : 2);
      const bool spike = f >= 96 && f < 144;  // seconds 4-6
      std::vector<std::uint8_t> rgb(W * H * 3);
      for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
          std::uint8_t* px = &rgb[(y * W + x) * 3];
          if (spike) {
            // High-complexity noise field, moving per frame:
            // VBV must cap the rate here.
            std::uint32_t h = hash2(x, y, f);
            px[0] = h & 0xff;
            px[1] = (h >> 8) & 0xff;
            px[2] = (h >> 16) & 0xff;
          } else {
            // Calm gradient + moving disc, hue per shot so
            // cuts are real scene changes.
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
    const EncodePlan plan = plan_encode(req);
    if (!plan.ok()) return 1;
    auto hard = [](double at, const char* shot) {
      CameraCut c;
      c.at_s = at;
      c.shot = shot;
      c.transition = CutTransition::Hard;
      return c;
    };
    const std::vector<CameraCut> cuts = {hard(3.0, "beach"),
                                         hard(7.0, "saltflat")};
    const FfmpegCutArgs a = ffmpeg_x264_args_with_cuts(req, plan, cuts);
    if (!a.ok()) {
      std::fprintf(stderr, "args error %s\n", a.base.error.c_str());
      return 1;
    }
    // Per-second-strict VBV profile (see advance5 header:
    // loose bufsize=2x burst to 5.78 Mbps vs 3 Mbps cap).
    FfmpegX264Args strict_args = a.base;
    const AppliedVbv vbv =
        apply_vbv_profile(strict_args, req, FfmpegVbvProfile{});
    std::string text = strict_args.shell + "\n";
    text += "expected_keyframes";
    for (int f : a.all_keyframe_frames)
      text += " " + std::to_string(f);
    text += "\ninserted_cut_frames";
    for (int f : a.inserted_cut_frames)
      text += " " + std::to_string(f);
    text += "\nmaxrate_bps " + std::to_string(vbv.maxrate_bps) +
            "\nbufsize_bits " + std::to_string(vbv.bufsize_bits) +
            "\n";
    if (!write_text(frames_dir + "/ffmpeg_args.txt", text)) return 1;
    std::printf("[m9] frames=%d args=%s\n", N,
                strict_args.shell.c_str());
  }

  // ---- M10: editor op sequence evidence ----
  {
    DissolveEditor ed;
    std::string log;
    auto step = [&](const char* what, const std::string& e) {
      log += std::string(what) + " -> " +
             (e.empty() ? "OK" : e) + "\n";
      return e.empty();
    };
    CameraCut c0;
    c0.at_s = 0.0; c0.shot = "saltflat_wide";
    CameraCut c1;
    c1.at_s = 2.0; c1.shot = "beach_anchor";
    c1.transition = CutTransition::Dissolve; c1.dissolve_s = 1.0;
    DissolveTrack t;
    t.from_shot = "saltflat_wide";
    t.to_shot = "beach_anchor";
    t.keys = {{2.0, 0.0f}, {2.5, 0.35f}, {3.0, 1.0f}};
    bool ok = step("add_cut saltflat_wide", ed.add_cut(c0));
    ok &= step("add_cut beach_anchor dissolve", ed.add_cut(c1));
    ok &= step("add_track saltflat->beach", ed.add_track(t));
    ok &= step("move_key mid 2.5->2.6 w0.5",
               ed.move_key(0, 1, 2.6, 0.5f));
    log += std::string("undo -> ") + (ed.undo() ? "OK" : "FAIL") +
           "\n";
    log += std::string("redo -> ") + (ed.redo() ? "OK" : "FAIL") +
           "\n";
    CameraCut intruder;
    intruder.at_s = 2.5; intruder.shot = "intruder";
    log += "add_cut intruder inside window -> " +
           ed.add_cut(intruder) + " (rollback, expected)\n";
    log += "--- serialized document ---\n" + ed.doc.serialize();
    DissolveDocument back;
    std::string err;
    const bool rt = DissolveDocument::parse(ed.doc.serialize(), back,
                                            err) &&
                    back.serialize() == ed.doc.serialize();
    log += std::string("roundtrip -> ") + (rt ? "OK" : "FAIL") + "\n";
    if (!ok || !rt) return 1;
    if (!write_text(out + "/m10_dissolve_editor.txt", log)) return 1;
    std::printf("[m10] editor ops ok, roundtrip ok\n");
  }

  // ---- M11: ice vs box + grass wind strip ----
  const std::vector<render::SoftMaterial> mats = {
      flat(Vec3{0.05f, 0.05f, 0.055f}, 0.95f),  // 0 black sand
      flat(Vec3{0.62f, 0.78f, 0.88f}, 0.28f),   // 1 ice
      flat(Vec3{0.16f, 0.34f, 0.12f}, 0.9f),    // 2 grass
      flat(Vec3{0.45f, 0.40f, 0.33f}, 0.95f),   // 3 dry ground
  };
  render::SoftEnvironment env;
  env.sun_elevation_deg = 14.0f;
  env.sun_direction = Vec3{-0.45f, 0.35f, -0.82f}.normalized();
  env.distant_ridge = false;
  env.sky_color = Vec3{0.30f, 0.42f, 0.58f};
  env.fog_color = Vec3{0.45f, 0.52f, 0.60f};
  env.ocean_color = Vec3{0.05f, 0.10f, 0.16f};
  {
    std::vector<render::SoftTriangle> tris;
    add_quad(tris, Vec3{-30, 0, -30}, Vec3{30, 0, -30},
             Vec3{30, 0, 30}, Vec3{-30, 0, 30}, Vec3{0, 1, 0}, 0);
    // Left: old box stand-in. Right: sculpted ice.
    add_box(tris, Vec3{-1.15f, 0.34f, 0.0f},
            Vec3{0.55f, 0.34f, 0.45f}, 1);
    IceSculptParams ip;
    ip.subdivisions = 3;
    const IceSculptStats st =
        build_sculpted_ice(Vec3{1.15f, 0.0f, 0.0f}, ip, 1, tris);
    // Two smaller sculpted chunks behind for context.
    IceSculptParams ip2 = ip;
    ip2.seed = 21;
    ip2.radius_m = 0.34f;
    build_sculpted_ice(Vec3{2.3f, 0.0f, -1.6f}, ip2, 1, tris);
    ip2.seed = 33;
    ip2.radius_m = 0.26f;
    build_sculpted_ice(Vec3{0.2f, 0.0f, -2.2f}, ip2, 1, tris);
    render::SoftCamera cam;
    cam.pos = Vec3{0.0f, 1.15f, 4.6f};
    cam.look = Vec3{0.0f, 0.32f, -0.4f};
    cam.fov_deg = 46.0f;
    const render::SoftImage img =
        render::render_software(tris, mats, cam, env, 960, 540, 512);
    const std::vector<std::uint8_t> png = render::soft_encode_png(img);
    if (!write_file(out + "/m11_ice_sculpt_vs_box.png", png.data(),
                    png.size()))
      return 1;
    std::printf("[m11] ice tris=%zu facets=%zu volume=%.4f m3 "
                "bbox_y=%.3f\n",
                st.triangles, st.facet_triangles, st.volume_m3,
                st.bbox_max.y);
  }
  {
    // Three panels t = 0, 16/3, 32/3 over the 16 s loop.
    const int PW = 480, PH = 360;
    render::SoftImage strip;
    strip.width = PW * 3;
    strip.height = PH;
    strip.rgb.assign(strip.width * PH * 3, 0);
    GrassWindParams wp;
    wp.amplitude_m = 0.09f;  // exaggerated for evidence legibility
    const double times[3] = {0.0, 16.0 / 3.0, 32.0 / 3.0};
    for (int panel = 0; panel < 3; ++panel) {
      std::vector<render::SoftTriangle> tris;
      add_quad(tris, Vec3{-30, 0, -30}, Vec3{30, 0, -30},
               Vec3{30, 0, 30}, Vec3{-30, 0, 30}, Vec3{0, 1, 0}, 3);
      for (int i = 0; i < 90; ++i) {
        const float gx = -2.6f + (i % 15) * 0.37f +
                         0.1f * ((i * 37) % 10) / 10.0f;
        const float gz = -1.8f + (i / 15) * 0.55f;
        GrassBladeParams gp;
        gp.seed = static_cast<std::uint32_t>(100 + i);
        gp.height_m = 0.5f;
        const std::size_t begin = tris.size();
        build_grass_blade_cards(Vec3{gx, 0, gz}, float(i * 37 % 180),
                                gp, 2, tris);
        apply_grass_wind(tris, begin, tris.size(), Vec3{gx, 0, gz},
                         0.0f, gp.height_m, times[panel], wp);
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
      std::printf("[m11] wind panel %d t=%.3f fnv=%016llx\n", panel,
                  times[panel],
                  static_cast<unsigned long long>(img.fnv1a()));
    }
    const std::vector<std::uint8_t> png = render::soft_encode_png(strip);
    if (!write_file(out + "/m11_grass_wind_strip.png", png.data(),
                    png.size()))
      return 1;
  }
  return 0;
}
