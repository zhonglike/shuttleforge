// M8/M9/M10+/M11+ advance fourth-cut evidence demo
// (2026-12-25). Writes into <outdir>:
//  M9: 48 real-pixel PPM frames + plan-derived ffmpeg
//      argument files (plan A GOP12/2Mbps, plan B
//      GOP24/4Mbps) for tools/m9_ffmpeg_params.sh.
//  M10: dissolve keyframe weight samples + snapshot hash.
//  M11: census-wide (84 wire spans, 240 grass tufts)
//      new-geometry render vs old dashed/pyramid render,
//      grass close-up (pyramid vs blade cards), grass
//      alpha silhouette image.
// Census source: docs/reports/m8-m11-advance-20261225/
// m11_instances.json (saltflat scene). Software layer
// only; real GPU NOT_VERIFIED, formal_assets=0.
// Usage: demo <outdir> <census_json>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <cstdlib>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance4.h"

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
std::string read_text(const std::string& path) {
  FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) return "";
  std::string out;
  char buf[8192];
  std::size_t n;
  while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0)
    out.append(buf, n);
  std::fclose(f);
  return out;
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
void add_pyramid(std::vector<render::SoftTriangle>& tris, Vec3 pos,
                 float half_w, float height, std::uint32_t mat) {
  const Vec3 apex = pos + Vec3{0, height, 0};
  const Vec3 base[4] = {pos + Vec3{-half_w, 0, -half_w},
                        pos + Vec3{half_w, 0, -half_w},
                        pos + Vec3{half_w, 0, half_w},
                        pos + Vec3{-half_w, 0, half_w}};
  for (int i = 0; i < 4; ++i) {
    render::SoftTriangle t;
    t.v[0] = base[i];
    t.v[1] = base[(i + 1) % 4];
    t.v[2] = apex;
    t.n[0] = t.n[1] = t.n[2] = Vec3{0, 1, 0};
    t.material = mat;
    tris.push_back(t);
  }
}

struct CensusWire { Vec3 from, to; };
struct CensusGrass { Vec3 pos; float rot_y = 0, height = 0.45f; };

bool parse_vec3_after(const std::string& s, std::size_t from,
                      const char* key, Vec3& out, std::size_t& next) {
  const std::size_t k = s.find(key, from);
  if (k == std::string::npos) return false;
  const char* p = s.c_str() + k + std::strlen(key);
  char* endp = nullptr;
  float v[3];
  for (int i = 0; i < 3; ++i) {
    while (*p && !(std::isdigit(static_cast<unsigned char>(*p)) ||
                    *p == '-' || *p == '.'))
      ++p;
    v[i] = std::strtof(p, &endp);
    if (endp == p) return false;
    p = endp;
  }
  out = Vec3{v[0], v[1], v[2]};
  next = static_cast<std::size_t>(p - s.c_str());
  return true;
}
bool parse_census(const std::string& json,
                  std::vector<CensusWire>& wires,
                  std::vector<CensusGrass>& grass) {
  // Saltflat scene is first; stop at diamond_beach scene.
  const std::size_t end = json.find("\"scene\": \"diamond_beach\"");
  const std::string s =
      end == std::string::npos ? json : json.substr(0, end);
  std::size_t pos = 0;
  while (true) {
    CensusWire w;
    std::size_t next = 0;
    if (!parse_vec3_after(s, pos, "\"wire_from\":", w.from, next))
      break;
    if (!parse_vec3_after(s, next, "\"wire_to\":", w.to, pos))
      return false;
    wires.push_back(w);
  }
  pos = 0;
  while (true) {
    const std::size_t k = s.find("\"kind\": \"grass_tuft\"", pos);
    if (k == std::string::npos) break;
    CensusGrass g;
    std::size_t next = 0;
    if (!parse_vec3_after(s, k, "\"pos\":", g.pos, next)) return false;
    const std::size_t r = s.find("\"rot_y_deg\":", next);
    if (r == std::string::npos) return false;
    g.rot_y = std::strtof(s.c_str() + r + 12, nullptr);
    Vec3 scale;
    if (!parse_vec3_after(s, r, "\"scale_m\":", scale, pos))
      return false;
    g.height = scale.y;
    grass.push_back(g);
  }
  return wires.size() == 84 && grass.size() == 240;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc < 3) {
    std::fprintf(stderr, "usage: demo <outdir> <census_json>\n");
    return 2;
  }
  const std::string out = argv[1];

  // ---- M9: frames + plan-derived ffmpeg args ----
  {
    const int W = 320, H = 180, N = 48;
    for (int i = 0; i < N; ++i) {
      std::vector<std::uint8_t> ppm;
      char header[64];
      std::snprintf(header, sizeof(header), "P6\n%d %d\n255\n", W, H);
      ppm.insert(ppm.end(), header, header + std::strlen(header));
      for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
          // Sunset gradient + moving sun disc + noise texture
          // so x264 has real residual to spend bits on.
          const float v = 1.0f - static_cast<float>(y) / H;
          float r = 60 + 170 * v, g = 40 + 90 * v, b = 90 + 40 * (1 - v);
          const float sx = 40 + i * 5.0f, sy = 120 - i * 1.2f;
          const float d = std::hypot(x - sx, y - sy);
          if (d < 22) { r = 255; g = 190; b = 110; }
          const std::uint32_t hsh =
              (x * 1973u + y * 9277u + i * 26699u) & 0xffu;
          r += (hsh & 15) - 8; g += ((hsh >> 4) & 15) - 8;
          ppm.push_back(static_cast<std::uint8_t>(std::clamp(r, 0.f, 255.f)));
          ppm.push_back(static_cast<std::uint8_t>(std::clamp(g, 0.f, 255.f)));
          ppm.push_back(static_cast<std::uint8_t>(std::clamp(b, 0.f, 255.f)));
        }
      char name[64];
      std::snprintf(name, sizeof(name), "/m9_frame_%03d.ppm", i);
      if (!write_file(out + name, ppm)) return 1;
    }
    auto write_args = [&](const char* file, int gop, double bps) {
      EncodeRequest req;
      req.frame_count = N;
      req.fps = 24.0;
      req.gop_frames = gop;
      req.target_video_bitrate_bps = bps;
      req.audio_sample_rate = 0;
      const FfmpegX264Args a = ffmpeg_x264_args(req, plan_encode(req));
      if (!a.ok()) return false;
      std::string lines;
      for (const std::string& s : a.args) lines += s + "\n";
      std::printf("M9 plan gop=%d bps=%.0f args: %s\n", gop, bps,
                  a.shell.c_str());
      return write_text(out + "/" + file, lines) &&
             write_text(out + "/" + file + ".shell.txt", a.shell + "\n");
    };
    if (!write_args("m9_ffmpeg_args_a.txt", 12, 2'000'000.0)) return 1;
    if (!write_args("m9_ffmpeg_args_b.txt", 24, 4'000'000.0)) return 1;
  }

  // ---- M10: dissolve keyframe track ----
  {
    DissolveTrack track;
    track.from_shot = "saltflat_wide";
    track.to_shot = "beach_anchor";
    track.keys = {{2.0, 0.0f}, {2.5, 0.35f}, {3.0, 1.0f}};
    const std::vector<CameraCut> cuts = {
        {0.0, "saltflat_wide", CutTransition::Hard, 0.0},
        {2.0, "beach_anchor", CutTransition::Dissolve, 1.0}};
    const std::string err = validate_dissolve_track(track, cuts);
    if (!err.empty()) {
      std::fprintf(stderr, "dissolve validate: %s\n", err.c_str());
      return 1;
    }
    std::string txt = "t_s weight_b\n";
    for (int i = 0; i <= 24; ++i) {
      const double t = 2.0 + i / 24.0;
      char line[64];
      std::snprintf(line, sizeof(line), "%.4f %.6f\n", t,
                    dissolve_track_weight(track, t));
      txt += line;
    }
    char hash_line[96];
    std::snprintf(hash_line, sizeof(hash_line),
                  "snapshot_hash_24fps_96f %016llx\n",
                  static_cast<unsigned long long>(
                      dissolve_snapshot_hash(track, cuts, 24.0, 96)));
    txt += hash_line;
    if (!write_text(out + "/m10_dissolve_track.txt", txt)) return 1;
    std::printf("M10 dissolve track ok %s", hash_line);
  }

  // ---- M11: census-wide catenary + grass cards ----
  std::vector<CensusWire> wires;
  std::vector<CensusGrass> grass;
  if (!parse_census(read_text(argv[2]), wires, grass)) {
    std::fprintf(stderr, "census parse: wires=%zu grass=%zu\n",
                 wires.size(), grass.size());
    return 1;
  }
  const std::vector<render::SoftMaterial> mats = {
      flat(Vec3{0.62f, 0.55f, 0.48f}, 0.95f),  // 0 ground salt
      flat(Vec3{0.08f, 0.08f, 0.09f}, 0.6f),   // 1 wire dark
      flat(Vec3{0.16f, 0.34f, 0.12f}, 0.9f),   // 2 grass
      flat(Vec3{0.45f, 0.44f, 0.42f}, 0.9f),   // 3 pole concrete
  };
  render::SoftEnvironment env;
  env.sun_elevation_deg = 5.0f;
  env.sun_direction = Vec3{-0.3f, 0.12f, -0.95f}.normalized();
  env.distant_ridge = false;
  render::SoftCamera cam;
  cam.pos = Vec3{-38.0f, 3.2f, 30.0f};
  cam.look = Vec3{6.8f, 1.4f, -6.8f};
  cam.fov_deg = 55.0f;

  auto ground = [](std::vector<render::SoftTriangle>& tris) {
    add_quad(tris, Vec3{-260, 0, -260}, Vec3{260, 0, -260},
             Vec3{260, 0, 260}, Vec3{-260, 0, 260}, Vec3{0, 1, 0}, 0);
  };
  // Poles at wire endpoints (dedupe roughly by rounding).
  auto poles = [&](std::vector<render::SoftTriangle>& tris) {
    std::vector<Vec3> seen;
    for (const CensusWire& w : wires)
      for (Vec3 p : {w.from, w.to}) {
        bool dup = false;
        for (Vec3 q : seen)
          if ((q - p).length() < 0.5f) dup = true;
        if (!dup) {
          seen.push_back(p);
          add_box(tris, Vec3{p.x, p.y * 0.5f, p.z},
                  Vec3{0.18f, p.y * 0.5f, 0.18f}, 3);
        }
      }
    return seen.size();
  };

  // New geometry: all 84 catenary tubes + 240 blade-card tufts.
  {
    std::vector<render::SoftTriangle> tris;
    ground(tris);
    const std::size_t pole_count = poles(tris);
    std::size_t wire_tris = 0;
    double sag_sum = 0.0;
    for (const CensusWire& w : wires) {
      const float chord = (w.to - w.from).length();
      const float sag = std::clamp(chord * 0.045f, 0.15f, 1.2f);
      const CatenaryWireStats st = build_catenary_wire(
          w.from, w.to, sag, 0.035f, 16, 5, 1, tris);
      wire_tris += st.triangles;
      sag_sum += st.midpoint_sag_m;
    }
    std::size_t grass_tris = 0;
    for (std::size_t i = 0; i < grass.size(); ++i) {
      GrassBladeParams p;
      p.seed = static_cast<std::uint32_t>(i + 1);
      p.height_m = grass[i].height;
      const GrassCardStats st = build_grass_blade_cards(
          grass[i].pos, grass[i].rot_y, p, 2, tris);
      grass_tris += st.triangles;
    }
    const render::SoftImage img =
        render::render_software(tris, mats, cam, env, 960, 540, 512);
    if (!write_file(out + "/m11_census_catenary_grass.png",
                    render::soft_encode_png(img)))
      return 1;
    std::printf(
        "M11 new: wires=%zu wire_tris=%zu mean_sag=%.3fm grass=%zu "
        "grass_tris=%zu poles=%zu total_tris=%zu\n",
        wires.size(), wire_tris, sag_sum / wires.size(), grass.size(),
        grass_tris, pole_count, tris.size());
  }
  // Old geometry: dashed thin-box segments + pyramids.
  {
    std::vector<render::SoftTriangle> tris;
    ground(tris);
    poles(tris);
    for (const CensusWire& w : wires) {
      const int dashes = 8;
      for (int i = 0; i < dashes; i += 2) {
        const Vec3 a = w.from + (w.to - w.from) * (i / float(dashes));
        const Vec3 b =
            w.from + (w.to - w.from) * ((i + 1) / float(dashes));
        add_box(tris, (a + b) * 0.5f,
                Vec3{std::abs(b.x - a.x) * 0.5f + 0.03f, 0.03f,
                     std::abs(b.z - a.z) * 0.5f + 0.03f},
                1);
      }
    }
    for (const CensusGrass& g : grass)
      add_pyramid(tris, g.pos, 0.25f, g.height, 2);
    const render::SoftImage img =
        render::render_software(tris, mats, cam, env, 960, 540, 512);
    if (!write_file(out + "/m11_census_old_dashed_pyramid.png",
                    render::soft_encode_png(img)))
      return 1;
    std::printf("M11 old: total_tris=%zu\n", tris.size());
  }
  // Grass close-up: pyramid (left) vs blade cards (right),
  // plus alpha silhouette sheet.
  {
    std::vector<render::SoftTriangle> tris;
    add_quad(tris, Vec3{-3, 0, -3}, Vec3{3, 0, -3}, Vec3{3, 0, 3},
             Vec3{-3, 0, 3}, Vec3{0, 1, 0}, 0);
    add_pyramid(tris, Vec3{-0.8f, 0, 0}, 0.25f, 0.45f, 2);
    GrassBladeParams p;
    p.seed = 7;
    build_grass_blade_cards(Vec3{0.8f, 0, 0}, 20.0f, p, 2, tris);
    // A few extra tufts behind for depth.
    for (int i = 0; i < 5; ++i) {
      GrassBladeParams q;
      q.seed = static_cast<std::uint32_t>(20 + i);
      build_grass_blade_cards(
          Vec3{0.2f + i * 0.45f, 0, -0.9f - (i % 2) * 0.5f},
          i * 37.0f, q, 2, tris);
    }
    render::SoftCamera close_cam;
    close_cam.pos = Vec3{0, 0.55f, 2.6f};
    close_cam.look = Vec3{0, 0.22f, 0};
    close_cam.fov_deg = 50.0f;
    const render::SoftImage img = render::render_software(
        tris, mats, close_cam, env, 960, 540, 512);
    if (!write_file(out + "/m11_grass_closeup_compare.png",
                    render::soft_encode_png(img)))
      return 1;

    render::SoftImage alpha;
    alpha.width = alpha.height = 256;
    alpha.rgb.resize(256 * 256 * 3);
    alpha.depth.assign(256 * 256, 1.0f);
    alpha.visibility.assign(256 * 256, 1.0f);
    for (int y = 0; y < 256; ++y)
      for (int x = 0; x < 256; ++x) {
        const float a = grass_card_alpha(
            p, (x + 0.5f) / 256, 1.0f - (y + 0.5f) / 256);
        const std::size_t o = (y * 256 + x) * 3;
        alpha.rgb[o] = a > 0 ? 70 : 24;
        alpha.rgb[o + 1] = a > 0 ? 160 : 24;
        alpha.rgb[o + 2] = a > 0 ? 60 : 28;
      }
    if (!write_file(out + "/m11_grass_alpha.png",
                    render::soft_encode_png(alpha)))
      return 1;
  }
  std::printf("ADVANCE4 DEMO OK\n");
  return 0;
}
