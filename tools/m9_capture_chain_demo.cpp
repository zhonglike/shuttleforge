// Shuttleforge M9 real-capture-frame chain demo (2026-12-25,
// eighth cut). Renders 240 real frames with the CPU software
// renderer (small scene, moving camera; frames 96-143 are a
// fast pan so measured inter-frame complexity spikes there),
// measures per-frame complexity from actual pixel deltas,
// feeds it to plan_encode + strict-VBV budget reallocation,
// and writes PPM frames + a plan table for the manifest /
// ffmpeg / framemd5 shell chain (tools/m9_capture_chain.sh).
// Size is parameterised (argv[2]=width argv[3]=height,
// default 160x90; ninth cut adds 640x360 re-verification
// that the 2M target is actually spent). NOT a promo
// render and NOT real-GPU evidence (llvmpipe not involved;
// pure CPU renderer). formal_assets=0: scene is procedural
// boxes/ground, no formal art.
//
// Build: g++ -std=c++20 -O1 -I include
//   tools/m9_capture_chain_demo.cpp -o /tmp/m9_capture_chain
// Run:   /tmp/m9_capture_chain <out_dir> [width height]
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance8.h"
#include "weftforge/render/software_render.h"

using namespace wf;
using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {
void add_box(std::vector<render::SoftTriangle>& tris, Vec3 c,
             Vec3 half, std::uint32_t material) {
  // 12 triangles, outward normals, axis-aligned box.
  const Vec3 p[8] = {
      {c.x - half.x, c.y - half.y, c.z - half.z},
      {c.x + half.x, c.y - half.y, c.z - half.z},
      {c.x + half.x, c.y + half.y, c.z - half.z},
      {c.x - half.x, c.y + half.y, c.z - half.z},
      {c.x - half.x, c.y - half.y, c.z + half.z},
      {c.x + half.x, c.y - half.y, c.z + half.z},
      {c.x + half.x, c.y + half.y, c.z + half.z},
      {c.x - half.x, c.y + half.y, c.z + half.z}};
  struct Face {
    int a, b, c2;
    Vec3 n;
  };
  const Face faces[] = {
      {0, 1, 2, {0, 0, -1}}, {0, 2, 3, {0, 0, -1}},
      {5, 4, 7, {0, 0, 1}},  {5, 7, 6, {0, 0, 1}},
      {4, 0, 3, {-1, 0, 0}}, {4, 3, 7, {-1, 0, 0}},
      {1, 5, 6, {1, 0, 0}},  {1, 6, 2, {1, 0, 0}},
      {3, 2, 6, {0, 1, 0}},  {3, 6, 7, {0, 1, 0}},
      {4, 5, 1, {0, -1, 0}}, {4, 1, 0, {0, -1, 0}}};
  for (const Face& f : faces) {
    render::SoftTriangle t;
    t.v[0] = p[f.a];
    t.v[1] = p[f.b];
    t.v[2] = p[f.c2];
    t.n[0] = t.n[1] = t.n[2] = f.n;
    t.material = material;
    tris.push_back(t);
  }
}
}  // namespace

int main(int argc, char** argv) {
  const std::string out_dir =
      argc > 1 ? argv[1] : "/tmp/m9_capture_chain";
  fs::create_directories(out_dir);
  constexpr int kFrames = 240;
  const int kW = argc > 2 ? std::atoi(argv[2]) : 160;
  const int kH = argc > 3 ? std::atoi(argv[3]) : 90;
  if (kW < 16 || kH < 16 || kW > 7680 || kH > 4320 ||
      (kW & 1) || (kH & 1)) {
    std::printf("M9_CAPTURE_CHAIN FAIL bad size %dx%d "
                "(need even, 16..7680x4320)\n", kW, kH);
    return 2;
  }
  constexpr double kFps = 24.0;

  // Scene: ground slab + a grid of boxes with varied
  // heights/materials (procedural, formal_assets=0).
  std::vector<render::SoftTriangle> tris;
  add_box(tris, {0.0f, -0.25f, 0.0f}, {30.0f, 0.25f, 30.0f}, 0);
  std::uint32_t seed = 12345;
  auto rnd = [&seed]() {
    seed = seed * 1664525u + 1013904223u;
    return static_cast<float>((seed >> 8) & 0xffff) / 65535.0f;
  };
  for (int gx = -3; gx <= 3; ++gx)
    for (int gz = -3; gz <= 3; ++gz) {
      if (gx == 0 && gz == 0) continue;
      const float h = 0.6f + rnd() * 2.6f;
      add_box(tris,
              {gx * 4.0f + (rnd() - 0.5f), h * 0.5f,
               gz * 4.0f + (rnd() - 0.5f)},
              {0.9f + rnd() * 0.5f, h * 0.5f,
               0.9f + rnd() * 0.5f},
              1u + static_cast<std::uint32_t>(rnd() * 3.99f));
    }
  std::vector<render::SoftMaterial> mats(5);
  const Vec3 palette[5] = {{0.45f, 0.42f, 0.38f},
                           {0.62f, 0.30f, 0.22f},
                           {0.25f, 0.42f, 0.55f},
                           {0.55f, 0.48f, 0.25f},
                           {0.35f, 0.50f, 0.38f}};
  for (int i = 0; i < 5; ++i) {
    mats[i].pbr.basecolor = palette[i];
    mats[i].pbr.roughness = 0.55f + 0.08f * i;
  }
  const render::SoftEnvironment env =
      render::soft_environment_at(17.8f);

  std::vector<float> complexity(kFrames, 1.0f);
  std::vector<std::uint8_t> prev;
  std::uint64_t chain = 1469598103934665603ull;
  for (int f = 0; f < kFrames; ++f) {
    const double t = f / kFps;
    // Slow orbit, with a fast pan across frames 96-143
    // (the complexity spike GOP) then slow again.
    double angle = 0.35 + t * 0.05;
    if (f >= 96 && f < 144)
      angle += (f - 96) * 0.045;  // fast pan segment
    else if (f >= 144)
      angle += 48 * 0.045;
    render::SoftCamera cam;
    cam.pos = {static_cast<float>(std::sin(angle) * 17.0), 4.2f,
               static_cast<float>(std::cos(angle) * 17.0)};
    cam.look = {0.0f, 1.2f, 0.0f};
    cam.fov_deg = 52.0f;
    render::SoftImage img = render::render_software(
        tris, mats, cam, env, kW, kH, 256);
    if (img.rgb.size() !=
        static_cast<std::size_t>(kW * kH * 3)) {
      std::printf("M9_CAPTURE_CHAIN FAIL render frame %d\n", f);
      return 1;
    }
    // Measured complexity: mean absolute pixel delta vs
    // the previous captured frame, mapped to the plan's
    // relative-weight scale (floor 0.25 so static frames
    // still get budget; spike frames measure several x).
    if (!prev.empty()) {
      double acc = 0.0;
      for (std::size_t i = 0; i < img.rgb.size(); ++i)
        acc += std::abs(static_cast<int>(img.rgb[i]) -
                        static_cast<int>(prev[i]));
      const double mad = acc / img.rgb.size();  // 0..255
      complexity[f] =
          static_cast<float>(0.25 + mad * 0.55);
    }
    prev = img.rgb;
    chain ^= img.fnv1a() + 0x9e3779b97f4a7c15ull + (chain << 6) +
             (chain >> 2);
    char name[64];
    std::snprintf(name, sizeof(name), "/frame_%04d.ppm", f);
    std::ofstream out(out_dir + name, std::ios::binary);
    out << "P6\n" << kW << " " << kH << "\n255\n";
    out.write(reinterpret_cast<const char*>(img.rgb.data()),
              static_cast<std::streamsize>(img.rgb.size()));
    if (!out) {
      std::printf("M9_CAPTURE_CHAIN FAIL write frame %d\n", f);
      return 1;
    }
  }

  EncodeRequest req;
  req.frame_count = kFrames;
  req.fps = kFps;
  req.gop_frames = 48;
  req.target_video_bitrate_bps = 2'000'000.0;
  req.audio_sample_rate = 0;
  req.complexity = complexity;
  const EncodePlan plan = plan_encode(req);
  if (!plan.ok()) {
    std::printf("M9_CAPTURE_CHAIN FAIL plan_encode\n");
    return 1;
  }
  const GopReallocResult realloc =
      vbv_reallocate_plan(req, plan, FfmpegVbvProfile{});
  if (!realloc.ok() || !realloc.all_within_cap()) {
    std::printf("M9_CAPTURE_CHAIN FAIL realloc %s\n",
                realloc.error.c_str());
    return 1;
  }
  EncodePlan applied;
  const std::string apply_err =
      vbv_apply_realloc_to_plan(plan, realloc, applied);
  if (!apply_err.empty() ||
      applied.total_video_bits != plan.total_video_bits) {
    std::printf("M9_CAPTURE_CHAIN FAIL apply %s\n",
                apply_err.c_str());
    return 1;
  }

  std::ofstream table(out_dir + "/plan_table.csv");
  table << "gop,first_frame,frame_count,complexity_sum,"
           "before_bits,after_bits,cap_bits,clamped\n";
  for (const GopReallocRow& r : realloc.rows)
    table << r.gop_index << "," << r.first_frame << ","
          << r.frame_count << "," << r.complexity << ","
          << r.before_bits << "," << r.after_bits << ","
          << r.cap_bits << "," << (r.clamped ? 1 : 0) << "\n";
  std::ofstream meta(out_dir + "/capture_meta.txt");
  meta << "frames=" << kFrames << " size=" << kW << "x" << kH
       << " fps=" << kFps << "\n";
  meta << "renderer=cpu_software_render formal_assets=0\n";
  meta << "frame_chain_fnv=" << std::hex << chain << std::dec
       << "\n";
  meta << "total_video_bits=" << plan.total_video_bits << "\n";
  meta << "moved_bits=" << realloc.moved_bits << "\n";
  float cmin = complexity[0], cmax = complexity[0];
  for (float c : complexity) {
    cmin = std::min(cmin, c);
    cmax = std::max(cmax, c);
  }
  meta << "complexity_min=" << cmin << " complexity_max=" << cmax
       << "\n";
  std::printf(
      "M9_CAPTURE_CHAIN_OK frames=%d chain=%016llx "
      "complexity=[%.3f,%.3f] total_bits=%lld moved=%lld\n",
      kFrames, static_cast<unsigned long long>(chain), cmin,
      cmax, static_cast<long long>(plan.total_video_bits),
      static_cast<long long>(realloc.moved_bits));
  for (const GopReallocRow& r : realloc.rows)
    std::printf(
        "  gop%d frames[%d,%d) complexity=%.1f before=%lld "
        "after=%lld cap=%lld%s\n",
        r.gop_index, r.first_frame,
        r.first_frame + r.frame_count, r.complexity,
        static_cast<long long>(r.before_bits),
        static_cast<long long>(r.after_bits),
        static_cast<long long>(r.cap_bits),
        r.clamped ? " CLAMPED" : "");
  return 0;
}
