// CPU software-render reference frame demo (2026-12-25).
// Renders the simplified salt-flat and Diamond Beach
// scenes at 640x360, each without AA and with 2x2 SSAA,
// verifies byte-identical determinism, writes PNGs +
// stats (timing, AA pixel-diff). Simplified geometry,
// CPU reference only: NOT formal assets, NOT the GPU
// image, real GPU NOT_VERIFIED. Ice translucency is an
// approximation, not true SSS/refraction.
// Usage: software_render_demo <outdir> [hour]
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

#include "weftforge/render/software_render.h"

using namespace wf;
using namespace wf::render;

namespace {
bool write_png(const std::string& path, const SoftImage& img) {
  const std::vector<std::uint8_t> png = soft_encode_png(img);
  std::ofstream f(path, std::ios::binary);
  if (!f) return false;
  f.write(reinterpret_cast<const char*>(png.data()),
          static_cast<std::streamsize>(png.size()));
  return static_cast<bool>(f);
}

struct Timed {
  SoftImage img;
  double ms = 0.0;
};
Timed render_timed(const std::vector<SoftTriangle>& tris,
                   const std::vector<SoftMaterial>& mats,
                   const SoftCamera& cam, const SoftEnvironment& env,
                   bool ssaa) {
  const auto t0 = std::chrono::steady_clock::now();
  Timed r;
  r.img = render_software_aa(tris, mats, cam, env, 640, 360, 1024, ssaa);
  const auto t1 = std::chrono::steady_clock::now();
  r.ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
  return r;
}

bool run_scene(const char* name, const std::vector<SoftTriangle>& tris,
               const std::vector<SoftMaterial>& mats, const SoftCamera& cam,
               const SoftEnvironment& env, const std::string& outdir,
               const std::string& base_file) {
  const Timed plain = render_timed(tris, mats, cam, env, false);
  const Timed plain2 = render_timed(tris, mats, cam, env, false);
  const Timed ssaa = render_timed(tris, mats, cam, env, true);
  const Timed ssaa2 = render_timed(tris, mats, cam, env, true);
  const bool deterministic = plain.img.rgb == plain2.img.rgb &&
                             ssaa.img.rgb == ssaa2.img.rgb;
  const SoftImageDiff diff = soft_image_diff(plain.img, ssaa.img);
  const std::string p_plain = outdir + "/" + base_file + ".png";
  const std::string p_ssaa = outdir + "/" + base_file + "_ssaa.png";
  if (!write_png(p_plain, plain.img) || !write_png(p_ssaa, ssaa.img)) {
    std::fprintf(stderr, "cannot write under %s\n", outdir.c_str());
    return false;
  }
  std::printf(
      "SOFTWARE_RENDER_OK scene=%s hour=%.2f sun_elev=%.2f fog=%.0f..%.0f "
      "tris=%llu pixels_shaded=%llu shadow_samples=%llu "
      "shadowed_pixels=%llu shadow_texel_m=%.4f ms_plain=%.1f "
      "ms_ssaa=%.1f aa_changed_px=%llu/%llu aa_mean_abs=%.3f "
      "aa_max_abs=%d fnv_plain=%016llx fnv_ssaa=%016llx "
      "deterministic=%d path=%s path_ssaa=%s\n",
      name, env.hour, env.sun_elevation_deg, env.fog_start_m, env.fog_end_m,
      static_cast<unsigned long long>(plain.img.stats.triangles),
      static_cast<unsigned long long>(plain.img.stats.pixels_shaded),
      static_cast<unsigned long long>(plain.img.stats.shadow_samples),
      static_cast<unsigned long long>(plain.img.stats.shadowed_pixels),
      plain.img.stats.shadow_texel_world_m, plain.ms, ssaa.ms,
      static_cast<unsigned long long>(diff.changed_pixels),
      static_cast<unsigned long long>(diff.pixels), diff.mean_abs_channel,
      diff.max_abs_channel,
      static_cast<unsigned long long>(plain.img.fnv1a()),
      static_cast<unsigned long long>(ssaa.img.fnv1a()),
      deterministic ? 1 : 0, p_plain.c_str(), p_ssaa.c_str());
  return deterministic;
}
}  // namespace

int main(int argc, char** argv) {
  const std::string outdir = argc > 1 ? argv[1] : ".";
  const float hour = argc > 2 ? static_cast<float>(std::atof(argv[2])) : 18.7f;
  std::vector<SoftTriangle> tris;
  std::vector<SoftMaterial> mats;
  if (!build_saltflat_reference_scene(tris, mats)) {
    std::fprintf(stderr, "saltflat scene build failed\n");
    return 1;
  }
  SoftCamera cam;  // composed reference view toward sunset
  bool ok = run_scene("saltflat", tris, mats, cam,
                      soft_environment_at(hour), outdir,
                      "saltflat_software_reference");
  if (!build_diamond_beach_reference_scene(tris, mats)) {
    std::fprintf(stderr, "diamond beach scene build failed\n");
    return 1;
  }
  ok &= run_scene("diamond_beach", tris, mats, diamond_beach_camera(),
                  diamond_beach_environment(), outdir,
                  "diamond_beach_software_reference");
  return ok ? 0 : 2;
}
