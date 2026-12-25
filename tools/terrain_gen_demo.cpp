// Terrain generation evidence demo (2026-12-25): generates
// the default 256x256 / 2x2 km world and writes a triptych
// PNG (hypsometric height + hillshade | biome weights |
// surface material weights). Programmatic cartographic
// coloring of the data layer -- NOT a render, NOT formal
// art, real GPU NOT_VERIFIED.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

#include "weftforge/render/software_render.h"
#include "weftforge/world/terrain_gen.h"

using namespace wf::world;

namespace {
struct Rgb {
  float r, g, b;
};
Rgb mix(Rgb a, Rgb b, float t) {
  return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t,
          a.b + (b.b - a.b) * t};
}
Rgb scale(Rgb c, float f) { return {c.r * f, c.g * f, c.b * f}; }

// Hypsometric ramp: deep water -> shore -> lowland ->
// highland -> rock -> snow.
Rgb height_color(float h, float sea) {
  const float e = h - sea;
  if (e < 0) {
    const float t = std::clamp(-e / 26.0f, 0.0f, 1.0f);
    return mix({0.35f, 0.55f, 0.72f}, {0.04f, 0.14f, 0.34f}, t);
  }
  if (e < 2.0f) return mix({0.85f, 0.80f, 0.58f},
                           {0.55f, 0.72f, 0.42f}, e / 2.0f);
  if (e < 30.0f)
    return mix({0.55f, 0.72f, 0.42f}, {0.35f, 0.55f, 0.32f},
               (e - 2.0f) / 28.0f);
  if (e < 75.0f)
    return mix({0.35f, 0.55f, 0.32f}, {0.55f, 0.48f, 0.36f},
               (e - 30.0f) / 45.0f);
  if (e < 115.0f)
    return mix({0.55f, 0.48f, 0.36f}, {0.62f, 0.60f, 0.58f},
               (e - 75.0f) / 40.0f);
  return mix({0.62f, 0.60f, 0.58f}, {0.96f, 0.97f, 0.98f},
             std::clamp((e - 115.0f) / 45.0f, 0.0f, 1.0f));
}

const std::array<Rgb, kTerrainBiomeCount> kBiomeColors = {{
    {0.10f, 0.30f, 0.58f},  // Ocean
    {0.25f, 0.55f, 0.78f},  // Lake
    {0.88f, 0.72f, 0.42f},  // Desert
    {0.58f, 0.76f, 0.38f},  // Grassland
    {0.16f, 0.46f, 0.22f},  // Forest
    {0.10f, 0.36f, 0.30f},  // ConiferForest
    {0.62f, 0.60f, 0.48f},  // Tundra
    {0.95f, 0.96f, 0.97f},  // SnowPeak
    {0.38f, 0.62f, 0.52f},  // Wetland
    {0.93f, 0.90f, 0.84f},  // SaltFlat (pale crust)
}};
const std::array<Rgb, kSurfaceMaterialCount> kMaterialColors = {{
    {0.42f, 0.68f, 0.30f},  // Grass
    {0.45f, 0.33f, 0.22f},  // Soil
    {0.52f, 0.50f, 0.48f},  // Rock
    {0.87f, 0.76f, 0.52f},  // Sand
    {0.96f, 0.97f, 0.98f},  // Snow
}};
}  // namespace

int main(int argc, char** argv) {
  const std::string out_path =
      argc > 1 ? argv[1]
               : "docs/reports/terrain-gen-20261225/"
                 "terrain_triptych.png";
  TerrainGenConfig cfg;  // default 256x256, 2x2 km
  TerrainGenError error = TerrainGenError::None;
  auto world = generate_terrain(cfg, &error);
  if (!world) {
    std::fprintf(stderr, "generate failed: %d\n",
                 static_cast<int>(error));
    return 1;
  }
  const int nx = cfg.nx, nz = cfg.nz;
  wf::render::SoftImage img;
  img.width = nx * 3;
  img.height = nz;
  img.rgb.assign(static_cast<std::size_t>(img.width) * nz * 3,
                 0);
  auto put = [&](int px, int py, Rgb c) {
    const std::size_t i =
        (static_cast<std::size_t>(py) * img.width + px) * 3;
    img.rgb[i] = static_cast<std::uint8_t>(
        std::clamp(c.r, 0.0f, 1.0f) * 255.0f);
    img.rgb[i + 1] = static_cast<std::uint8_t>(
        std::clamp(c.g, 0.0f, 1.0f) * 255.0f);
    img.rgb[i + 2] = static_cast<std::uint8_t>(
        std::clamp(c.b, 0.0f, 1.0f) * 255.0f);
  };
  for (int iz = 0; iz < nz; ++iz)
    for (int ix = 0; ix < nx; ++ix) {
      const std::size_t i = world->index(ix, iz);
      // Hillshade from height gradient, NW light.
      const float gx =
          (world->height_at(ix + 1, iz) -
           world->height_at(ix - 1, iz)) /
          (2.0f * world->cell_size_m);
      const float gz =
          (world->height_at(ix, iz + 1) -
           world->height_at(ix, iz - 1)) /
          (2.0f * world->cell_size_m);
      const float shade = std::clamp(
          0.82f + (-gx * 0.55f - gz * 0.35f), 0.45f, 1.25f);
      Rgb hc = scale(height_color(world->heights[i],
                                  cfg.sea_level_m),
                     world->water_kind[i] ? 1.0f : shade);
      if (world->river[i]) hc = {0.20f, 0.45f, 0.85f};
      put(ix, iz, hc);
      Rgb bc{0, 0, 0}, mc{0, 0, 0};
      for (int b = 0; b < kTerrainBiomeCount; ++b) {
        const float w =
            world->biome_weights[i * kTerrainBiomeCount + b];
        bc.r += kBiomeColors[b].r * w;
        bc.g += kBiomeColors[b].g * w;
        bc.b += kBiomeColors[b].b * w;
      }
      for (int m = 0; m < kSurfaceMaterialCount; ++m) {
        const float w =
            world->material_weights[i * kSurfaceMaterialCount + m];
        mc.r += kMaterialColors[m].r * w;
        mc.g += kMaterialColors[m].g * w;
        mc.b += kMaterialColors[m].b * w;
      }
      if (world->river[i]) bc = mix(bc, {0.20f, 0.45f, 0.85f},
                                    0.75f);
      put(nx + ix, iz, scale(bc, shade));
      if (world->water_kind[i])
        mc = mix(mc, {0.12f, 0.32f, 0.60f}, 0.65f);
      put(2 * nx + ix, iz,
          scale(mc, world->water_kind[i] ? 0.85f : shade));
    }
  const auto png = wf::render::soft_encode_png(img);
  std::filesystem::create_directories(
      std::filesystem::path(out_path).parent_path());
  std::ofstream out(out_path, std::ios::binary);
  out.write(reinterpret_cast<const char*>(png.data()),
            static_cast<std::streamsize>(png.size()));
  const auto& s = world->stats;
  std::printf(
      "terrain %dx%d cell %.2fm land %.1f%% ocean %.1f%% "
      "lake %.1f%% height [%.1f, %.1f]m peak (%d,%d) "
      "river %d cells %.0fm hash %016llx png %zu bytes -> %s\n",
      nx, nz, world->cell_size_m, s.land_fraction * 100,
      s.ocean_fraction * 100, s.lake_fraction * 100,
      s.min_height_m, s.max_height_m, s.peak_ix, s.peak_iz,
      s.river_cells, s.river_length_m,
      static_cast<unsigned long long>(world->hash()), png.size(),
      out_path.c_str());
  const char* names[kTerrainBiomeCount] = {
      "Ocean", "Lake",   "Desert", "Grassland", "Forest",
      "Conifer", "Tundra", "SnowPeak", "Wetland", "SaltFlat"};
  for (int b = 0; b < kTerrainBiomeCount; ++b)
    std::printf("  %-10s %.2f%%\n", names[b],
                s.biome_fraction[b] * 100);
  std::printf(
      "erosion thermal %.0f m3 hydraulic eroded %.0f "
      "deposited %.0f residual %.3f max slope %.2f -> %.2f "
      "(thermal) -> %.2f (hydraulic+carve)\n",
      world->erosion.thermal_moved_m3,
      world->erosion.hydraulic_eroded_m3,
      world->erosion.hydraulic_deposited_m3,
      world->erosion.hydraulic_residual_m3,
      world->erosion.max_slope_before,
      world->erosion.max_slope_after_thermal,
      world->erosion.max_slope_after);
  return 0;
}
