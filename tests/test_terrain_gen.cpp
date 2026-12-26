// Terrain generation data-layer tests (2026-12-25).
// Seeded noise / erosion accounting / drainage / biome
// and material soft weights / P3 + shallow-water +
// vegetation-scatter interfaces. CPU data layer only:
// no mesh, no GPU, climate parameters are tuning
// placeholders. Real GPU NOT_VERIFIED (unchanged).
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdint>
#include <vector>

#include "weftforge/world/terrain_gen.h"

using namespace wf::world;

namespace {
TerrainGenConfig small_config() {
  TerrainGenConfig cfg;
  cfg.nx = 128;
  cfg.nz = 128;
  cfg.hydraulic_droplets = 6000;
  return cfg;
}
}  // namespace

TEST_CASE("noise range continuity determinism", "[terrain]") {
  for (NoiseKind kind :
       {NoiseKind::Value, NoiseKind::Perlin, NoiseKind::Simplex}) {
    float mn = 1e9f, mx = -1e9f;
    double mean = 0.0, var = 0.0;
    int count = 0;
    float max_step = 0.0f;
    for (float z = -3.0f; z < 7.0f; z += 0.037f) {
      float prev = noise_sample(kind, -3.0f, z, 42);
      for (float x = -3.0f; x < 7.0f; x += 0.041f) {
        const float v = noise_sample(kind, x, z, 42);
        mn = std::min(mn, v);
        mx = std::max(mx, v);
        mean += v;
        var += static_cast<double>(v) * v;
        ++count;
        max_step = std::max(max_step, std::abs(v - prev));
        prev = v;
        // Deterministic: same input, same bits.
        REQUIRE(noise_sample(kind, x, z, 42) == v);
      }
    }
    mean /= count;
    var = var / count - mean * mean;
    INFO("kind " << static_cast<int>(kind) << " range [" << mn
                 << ", " << mx << "] sd " << std::sqrt(var));
    REQUIRE(mn >= -1.05f);
    REQUIRE(mx <= 1.05f);
    REQUIRE(std::abs(mean) < 0.08);
    REQUIRE(std::sqrt(var) > 0.15);   // not degenerate
    REQUIRE(max_step < 0.25f);        // continuous at 0.04 step
    // Different seed, different field.
    REQUIRE(noise_sample(kind, 1.3f, 2.7f, 42) !=
            noise_sample(kind, 1.3f, 2.7f, 43));
  }
  // fBm stays normalized; ridged stays in [0,1] with crests.
  float fmn = 1e9f, fmx = -1e9f, rmx = 0.0f;
  for (float z = 0; z < 8; z += 0.05f)
    for (float x = 0; x < 8; x += 0.05f) {
      const float f =
          fbm_noise(NoiseKind::Perlin, x, z, 7, 6);
      fmn = std::min(fmn, f);
      fmx = std::max(fmx, f);
      const float r = ridged_noise(x, z, 7, 5);
      REQUIRE(r >= 0.0f);
      REQUIRE(r <= 1.0f);
      rmx = std::max(rmx, r);
    }
  REQUIRE(fmn >= -1.05f);
  REQUIRE(fmx <= 1.05f);
  REQUIRE(rmx > 0.85f);  // crests actually form
}

TEST_CASE("thermal erosion conserves and relaxes slope",
          "[terrain]") {
  // Synthetic cone: steep flanks above talus.
  const int n = 65;
  std::vector<float> h(n * n, 0.0f);
  for (int z = 0; z < n; ++z)
    for (int x = 0; x < n; ++x) {
      const float d = std::sqrt(
          static_cast<float>((x - 32) * (x - 32) +
                             (z - 32) * (z - 32)));
      h[z * n + x] = std::max(0.0f, 60.0f - d * 3.0f);
    }
  double sum_before = 0.0;
  for (float v : h) sum_before += v;
  const float slope_before = terrain_max_slope(h, n, n, 2.0f);
  REQUIRE(slope_before > 1.4f);  // 3m per 2m cell
  // Uniform cone flank relaxes by diffusion along the
  // whole chain, so it needs many iterations (cheap
  // at 65x65); generation cliffs relax faster.
  const double moved = thermal_erode(h, n, n, 2.0f, 0.72f, 2500);
  REQUIRE(moved > 0.0);
  double sum_after = 0.0;
  for (float v : h) sum_after += v;
  // Pairwise transfers: total height conserved.
  REQUIRE(std::abs(sum_after - sum_before) <
          1e-3 * std::abs(sum_before));
  const float slope_after = terrain_max_slope(h, n, n, 2.0f);
  INFO("slope " << slope_before << " -> " << slope_after);
  REQUIRE(slope_after < slope_before * 0.75f);
  REQUIRE(slope_after < 1.0f);  // approaching talus 0.72
}

TEST_CASE("hydraulic erosion conservation account",
          "[terrain]") {
  // Tilted plane with a ridge: droplets must erode some
  // and deposit (nearly) exactly the same volume.
  const int n = 96;
  std::vector<float> h(n * n, 0.0f);
  for (int z = 0; z < n; ++z)
    for (int x = 0; x < n; ++x)
      h[z * n + x] = static_cast<float>(
          30.0f - z * 0.35f +
          6.0f * std::exp(-std::pow(x - 48.0f, 2) /
                           200.0f));
  const HydraulicResult r = hydraulic_erode(
      h, n, n, 4.0f, -5.0f, 1234, 8000, 64);
  INFO("eroded " << r.eroded_m3 << " deposited "
                 << r.deposited_m3);
  REQUIRE(r.eroded_m3 > 0.0);
  REQUIRE(std::abs(r.eroded_m3 - r.deposited_m3) <
          1e-4 * r.eroded_m3 + 1e-6);
  for (float v : h) REQUIRE(std::isfinite(v));
}

TEST_CASE("default world generation stats and determinism",
          "[terrain]") {
  TerrainGenConfig cfg;  // 256x256, 2x2 km
  TerrainGenError error = TerrainGenError::InvalidGrid;
  auto world = generate_terrain(cfg, &error);
  REQUIRE(world.has_value());
  REQUIRE(error == TerrainGenError::None);
  const auto& s = world->stats;
  INFO("land " << s.land_fraction << " ocean "
               << s.ocean_fraction << " lake " << s.lake_fraction
               << " peak " << s.max_height_m << " river cells "
               << s.river_cells);
  REQUIRE(s.land_fraction > 0.35f);
  REQUIRE(s.land_fraction < 0.90f);
  REQUIRE(s.ocean_fraction > 0.05f);   // coastline exists
  REQUIRE(s.min_height_m < cfg.sea_level_m);
  REQUIRE(s.max_height_m > 60.0f);     // real mountains
  REQUIRE(s.river_cells > 50);
  REQUIRE(s.river_length_m > 500.0f);
  float biome_sum = 0.0f;
  for (float f : s.biome_fraction) biome_sum += f;
  REQUIRE(std::abs(biome_sum - 1.0f) < 1e-4f);
  // Temperate default: grass/forest/conifer present,
  // salt-flat niche present but small.
  REQUIRE(s.biome_fraction[static_cast<int>(
              TerrainBiome::Grassland)] > 0.05f);
  REQUIRE(s.biome_fraction[static_cast<int>(
              TerrainBiome::Forest)] > 0.03f);
  REQUIRE(s.biome_fraction[static_cast<int>(
              TerrainBiome::SaltFlat)] > 0.0005f);
  REQUIRE(s.biome_fraction[static_cast<int>(
              TerrainBiome::SaltFlat)] < 0.08f);
  // Erosion accounts close; thermal relaxed the slopes.
  REQUIRE(world->erosion.thermal_moved_m3 > 0.0);
  REQUIRE(world->erosion.max_slope_after_thermal <
          world->erosion.max_slope_before);
  REQUIRE(std::abs(world->erosion.hydraulic_residual_m3) <
          1e-4 * world->erosion.hydraulic_eroded_m3 + 1e-6);
  // Same config -> identical hash; different seed differs.
  auto again = generate_terrain(cfg);
  REQUIRE(again.has_value());
  REQUIRE(again->hash() == world->hash());
  TerrainGenConfig other = cfg;
  other.seed += 1;
  other.nx = other.nz = 128;
  other.hydraulic_droplets = 4000;
  auto different = generate_terrain(other);
  REQUIRE(different.has_value());
  REQUIRE(different->hash() != world->hash());
}

TEST_CASE("weights sum to one and scatter interfaces",
          "[terrain]") {
  auto world = generate_terrain(small_config());
  REQUIRE(world.has_value());
  for (std::size_t i = 0; i < world->heights.size(); ++i) {
    float bs = 0.0f, ms = 0.0f;
    for (int b = 0; b < kTerrainBiomeCount; ++b) {
      const float w =
          world->biome_weights[i * kTerrainBiomeCount + b];
      REQUIRE(w >= 0.0f);
      REQUIRE(w <= 1.0f);
      bs += w;
    }
    for (int m = 0; m < kSurfaceMaterialCount; ++m) {
      const float w =
          world->material_weights[i * kSurfaceMaterialCount + m];
      REQUIRE(w >= 0.0f);
      REQUIRE(w <= 1.0f);
      ms += w;
    }
    REQUIRE(std::abs(bs - 1.0f) < 1e-5f);
    REQUIRE(std::abs(ms - 1.0f) < 1e-5f);
    REQUIRE(world->vegetation_density[i] >= 0.0f);
    REQUIRE(world->vegetation_density[i] <= 1.0f);
    if (world->water_kind[i] != 0)
      REQUIRE(world->vegetation_density[i] == 0.0f);
  }
  // Scatter wiring: density mask + biome callback +
  // species table actually produce grounded instances.
  ScatterConfig scatter;
  scatter.seed = 99;
  scatter.area_min_x = world->config.origin_x;
  scatter.area_min_z = world->config.origin_z;
  scatter.area_size_m = world->config.world_size_m;
  scatter.spacing_m = 16.0f;
  scatter.density_mask = [&](float x, float z) {
    return world->density_at_world(x, z);
  };
  scatter.biome_at = [&](float x, float z) {
    return world->biome_at_world(x, z);
  };
  auto grid = world->to_heightfield_grid();
  REQUIRE(grid.valid());
  const auto instances = scatter_vegetation(
      scatter, terrain_vegetation_species(), &grid);
  INFO("instances " << instances.size());
  REQUIRE(instances.size() > 100);
  for (const auto& inst : instances) {
    auto sample = grid.sample(inst.position.x, inst.position.z);
    REQUIRE(sample.has_value());
    REQUIRE(std::abs(sample->height - inst.position.y) < 1e-3f);
    // Land species stay above water; reeds (id 4) may
    // stand in shallows down to their -0.6m band.
    REQUIRE(inst.position.y > world->config.sea_level_m - 0.65f);
    if (inst.species_id != 4)
      REQUIRE(inst.position.y >
              world->config.sea_level_m - 0.05f);
  }
  // Outside the region: density 0, biome Ocean.
  REQUIRE(world->density_at_world(1e6f, 0.0f) == 0.0f);
  REQUIRE(world->biome_at_world(1e6f, 0.0f) ==
          static_cast<std::uint8_t>(TerrainBiome::Ocean));
}

TEST_CASE("rivers drain to water or border", "[terrain]") {
  auto world = generate_terrain(small_config());
  REQUIRE(world.has_value());
  REQUIRE(world->stats.river_cells > 20);
  // Every river cell's receiver chain terminates at a
  // below-sea cell or a border outlet, without cycles.
  int checked = 0;
  for (std::int32_t iz = 0; iz < world->nz(); ++iz)
    for (std::int32_t ix = 0; ix < world->nx(); ++ix) {
      if (!world->river[world->index(ix, iz)]) continue;
      const auto path = trace_river(*world, ix, iz);
      REQUIRE(!path.empty());
      REQUIRE(path.size() <= world->heights.size());
      const std::int32_t end = path.back();
      const std::int32_t ex = end % world->nx();
      const std::int32_t ez = end / world->nx();
      const bool at_water =
          world->heights[static_cast<std::size_t>(end)] <=
          world->config.sea_level_m;
      const bool at_border = ex == 0 || ez == 0 ||
                             ex == world->nx() - 1 ||
                             ez == world->nz() - 1;
      REQUIRE((at_water || at_border));
      ++checked;
    }
  REQUIRE(checked == world->stats.river_cells);
  // Flow accumulation grows downstream along a long trace.
  std::size_t best = 0;
  for (std::size_t i = 0; i < world->flow_accum.size(); ++i)
    if (world->river[i] &&
        world->flow_accum[i] > world->flow_accum[best])
      best = i;
  REQUIRE(world->flow_accum[best] >=
          world->config.river_threshold_cells);
  REQUIRE(trace_river(*world, -1, 0).empty());
}

TEST_CASE("biome classifier covers all land classes",
          "[terrain]") {
  auto dominant = [](const BiomeSampleInput& in) {
    const auto w = classify_biome(in);
    float sum = 0.0f;
    int best = 0;
    for (int b = 0; b < kTerrainBiomeCount; ++b) {
      sum += w[b];
      if (w[b] > w[best]) best = b;
    }
    REQUIRE(std::abs(sum - 1.0f) < 1e-5f);
    return static_cast<TerrainBiome>(best);
  };
  BiomeSampleInput in;
  in.height_m = 40.0f;
  in.slope = 0.1f;
  in.temperature_c = 27.0f;
  in.moisture = 0.08f;
  REQUIRE(dominant(in) == TerrainBiome::Desert);
  in.temperature_c = 18.0f;
  in.moisture = 0.45f;
  REQUIRE(dominant(in) == TerrainBiome::Grassland);
  in.moisture = 0.85f;
  REQUIRE(dominant(in) == TerrainBiome::Forest);
  in.temperature_c = 6.0f;
  in.height_m = 90.0f;
  in.moisture = 0.6f;
  REQUIRE(dominant(in) == TerrainBiome::ConiferForest);
  in.temperature_c = 0.0f;
  in.height_m = 30.0f;
  in.moisture = 0.35f;
  REQUIRE(dominant(in) == TerrainBiome::Tundra);
  in.temperature_c = -8.0f;
  in.height_m = 260.0f;
  in.slope = 0.4f;
  REQUIRE(dominant(in) == TerrainBiome::SnowPeak);
  in.temperature_c = 16.0f;
  in.height_m = 1.0f;
  in.slope = 0.02f;
  in.moisture = 0.9f;
  in.near_water = 1.0f;
  in.salinity = 0.1f;
  REQUIRE(dominant(in) == TerrainBiome::Wetland);
  // Salt flat niche: low, flat, dry, saline, warm.
  in.moisture = 0.25f;
  in.near_water = 0.4f;
  in.salinity = 0.95f;
  in.temperature_c = 20.0f;
  in.slope = 0.005f;
  in.height_m = 0.8f;
  REQUIRE(dominant(in) == TerrainBiome::SaltFlat);
  // Same spot without salinity is not a salt flat.
  in.salinity = 0.05f;
  REQUIRE(dominant(in) != TerrainBiome::SaltFlat);
  // Water classes are exact.
  in.ocean = true;
  REQUIRE(dominant(in) == TerrainBiome::Ocean);
  in.ocean = false;
  in.lake = true;
  REQUIRE(dominant(in) == TerrainBiome::Lake);
  // Material sanity: steep -> rock, cold flat -> snow,
  // coast -> sand-heavy.
  BiomeSampleInput steep;
  steep.height_m = 80.0f;
  steep.slope = 1.2f;
  steep.temperature_c = 12.0f;
  steep.moisture = 0.5f;
  auto mw = classify_material(steep, classify_biome(steep));
  REQUIRE(mw[static_cast<int>(SurfaceMaterial::Rock)] > 0.5f);
  BiomeSampleInput cold;
  cold.height_m = 200.0f;
  cold.slope = 0.05f;
  cold.temperature_c = -6.0f;
  cold.moisture = 0.5f;
  mw = classify_material(cold, classify_biome(cold));
  REQUIRE(mw[static_cast<int>(SurfaceMaterial::Snow)] > 0.4f);
  BiomeSampleInput coast;
  coast.height_m = 0.6f;
  coast.slope = 0.03f;
  coast.temperature_c = 18.0f;
  coast.moisture = 0.4f;
  mw = classify_material(coast, classify_biome(coast));
  REQUIRE(mw[static_cast<int>(SurfaceMaterial::Sand)] > 0.3f);
}

TEST_CASE("heightfield and shallow water handoff", "[terrain]") {
  auto world = generate_terrain(small_config());
  REQUIRE(world.has_value());
  auto grid = world->to_heightfield_grid();
  REQUIRE(grid.valid());
  REQUIRE(grid.nx() == world->nx());
  REQUIRE(grid.cell_size() == world->cell_size_m);
  auto sample = grid.sample(world->config.origin_x +
                                world->cell_size_m * 10.0f,
                            world->config.origin_z +
                                world->cell_size_m * 10.0f);
  REQUIRE(sample.has_value());
  REQUIRE(std::abs(sample->height - world->height_at(10, 10)) <
          1e-4f);
  auto water = world->to_shallow_water();
  REQUIRE(water.valid());
  // Ocean cells start wet, high land starts dry.
  const auto& st = world->stats;
  REQUIRE(st.ocean_fraction > 0.0f);
  auto wet = water.wading_at(
      world->config.origin_x +
          world->cell_size_m * (st.peak_ix),
      world->config.origin_z +
          world->cell_size_m * (st.peak_iz));
  REQUIRE(wet.has_value());
  REQUIRE(wet->depth_m == 0.0f);
  // Find an ocean cell and confirm depth there.
  bool found_wet = false;
  for (std::int32_t iz = 0; iz < world->nz() && !found_wet; ++iz)
    for (std::int32_t ix = 0; ix < world->nx(); ++ix) {
      if (world->water_kind[world->index(ix, iz)] != 1)
        continue;
      auto w = water.wading_at(
          world->config.origin_x + world->cell_size_m * ix,
          world->config.origin_z + world->cell_size_m * iz);
      REQUIRE(w.has_value());
      REQUIRE(w->depth_m > 0.0f);
      found_wet = true;
      break;
    }
  REQUIRE(found_wet);
}

TEST_CASE("invalid configs are named rejections", "[terrain]") {
  TerrainGenError error = TerrainGenError::None;
  TerrainGenConfig cfg = small_config();
  cfg.nx = 4;
  REQUIRE(!generate_terrain(cfg, &error).has_value());
  REQUIRE(error == TerrainGenError::InvalidGrid);
  cfg = small_config();
  cfg.world_size_m = -1.0f;
  REQUIRE(!generate_terrain(cfg, &error).has_value());
  REQUIRE(error == TerrainGenError::InvalidSize);
  cfg = small_config();
  cfg.mountain_height_m = -5.0f;
  REQUIRE(!generate_terrain(cfg, &error).has_value());
  REQUIRE(error == TerrainGenError::InvalidHeights);
  cfg = small_config();
  cfg.talus_slope = 0.0f;
  REQUIRE(!generate_terrain(cfg, &error).has_value());
  REQUIRE(error == TerrainGenError::InvalidErosion);
  cfg = small_config();
  cfg.river_threshold_cells = 0.5f;
  REQUIRE(!generate_terrain(cfg, &error).has_value());
  REQUIRE(error == TerrainGenError::InvalidRiver);
  // Erosion-free config is legal (all-zero work).
  cfg = small_config();
  cfg.thermal_iterations = 0;
  cfg.hydraulic_droplets = 0;
  auto bare = generate_terrain(cfg, &error);
  REQUIRE(bare.has_value());
  REQUIRE(error == TerrainGenError::None);
  REQUIRE(bare->erosion.thermal_moved_m3 == 0.0);
  REQUIRE(bare->erosion.hydraulic_eroded_m3 == 0.0);
}
