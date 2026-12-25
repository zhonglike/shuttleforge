// Generated-terrain software render evidence demo
// (2026-12-25): default-seed terrain world (disclosed
// overrides mountain_height_m=300, latitude=49 -- see
// terrain_software_render.h) downsampled to a 128x128
// vertex mesh, material-weight blend shading, river
// ribbons, vegetation cones, Fresnel water post pass,
// M8 environment at 10.2h, 960x540 with 2x2 SSAA.
// CPU reference only: simplified shading, NOT formal
// assets, NOT the GPU image, real GPU NOT_VERIFIED.
// Usage: terrain_software_render_demo <outdir>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#include "weftforge/render/terrain_software_render.h"

using namespace wf;
using namespace wf::render;

int main(int argc, char** argv) {
  const std::string outdir = argc > 1 ? argv[1] : ".";
  const auto t_gen0 = std::chrono::steady_clock::now();
  auto world = world::generate_terrain(terrain_render_world_config());
  const auto t_gen1 = std::chrono::steady_clock::now();
  if (!world) {
    std::fprintf(stderr, "terrain generation failed\n");
    return 1;
  }
  const TerrainRenderConfig cfg;
  TerrainRenderStats stats;
  const auto t0 = std::chrono::steady_clock::now();
  const SoftImage img =
      render_terrain_software(*world, cfg, 960, 540, true, &stats);
  const auto t1 = std::chrono::steady_clock::now();
  TerrainRenderStats stats2;
  const SoftImage img2 =
      render_terrain_software(*world, cfg, 960, 540, true, &stats2);
  const auto t2 = std::chrono::steady_clock::now();
  const bool deterministic = img.rgb == img2.rgb &&
                             img.width == 960 && img.height == 540;
  const std::string path =
      outdir + "/terrain_software_render.png";
  const std::vector<std::uint8_t> png = soft_encode_png(img);
  std::ofstream f(path, std::ios::binary);
  if (!f) {
    std::fprintf(stderr, "cannot write %s\n", path.c_str());
    return 1;
  }
  f.write(reinterpret_cast<const char*>(png.data()),
          static_cast<std::streamsize>(png.size()));
  const double gen_ms =
      std::chrono::duration<double, std::milli>(t_gen1 - t_gen0)
          .count();
  const double ms1 =
      std::chrono::duration<double, std::milli>(t1 - t0).count();
  const double ms2 =
      std::chrono::duration<double, std::milli>(t2 - t1).count();
  std::printf(
      "TERRAIN_RENDER_OK seed=%llu peak_m=%.1f land=%.3f "
      "ocean=%.3f river_cells=%d verts=%dx%d "
      "terrain_tris=%llu river_tris=%llu veg=%llu/%llu "
      "veg_tris=%llu materials=%llu total_tris=%llu "
      "pixels_shaded=%llu shadow_samples=%llu "
      "shadowed_pixels=%llu shadow_texel_m=%.2f "
      "water_coverage=%.3f gen_ms=%.1f ms_run1=%.1f "
      "ms_run2=%.1f fnv=%016llx deterministic=%d path=%s\n",
      static_cast<unsigned long long>(world->config.seed),
      world->stats.max_height_m, world->stats.land_fraction,
      world->stats.ocean_fraction, world->stats.river_cells,
      cfg.verts_per_axis, cfg.verts_per_axis,
      static_cast<unsigned long long>(stats.terrain_triangles),
      static_cast<unsigned long long>(stats.river_triangles),
      static_cast<unsigned long long>(stats.vegetation_instances),
      static_cast<unsigned long long>(stats.vegetation_scattered),
      static_cast<unsigned long long>(stats.vegetation_triangles),
      static_cast<unsigned long long>(stats.materials),
      static_cast<unsigned long long>(stats.soft.triangles),
      static_cast<unsigned long long>(stats.soft.pixels_shaded),
      static_cast<unsigned long long>(stats.soft.shadow_samples),
      static_cast<unsigned long long>(stats.soft.shadowed_pixels),
      stats.soft.shadow_texel_world_m, stats.water_coverage,
      gen_ms, ms1, ms2,
      static_cast<unsigned long long>(img.fnv1a()),
      deterministic ? 1 : 0, path.c_str());
  return deterministic ? 0 : 2;
}
