#pragma once

// Shuttleforge terrain generation data layer (2026-12-25,
// clean-room generic algorithms): seeded value/Perlin/
// simplex gradient noise + fBm/ridged/domain warp,
// continent/mountain/hill/lake-basin height synthesis,
// thermal + droplet hydraulic erosion (simplified, with
// conservation accounting), priority-flood drainage +
// D8 flow accumulation + river carving, temperature x
// moisture biome classification with soft weights
// (incl. salt-flat special class), surface material
// layer weights, vegetation scatter parameters.
//
// Output grid convention matches physics::HeightfieldGrid
// and world::ShallowWater exactly: nx*nz samples,
// row-major (z rows), sample (ix,iz) at
// origin + (ix*cell, h, iz*cell). to_heightfield_grid()
// and to_shallow_water() hand the result to P3 collision
// and the shallow-water layer without resampling.
// Vegetation output plugs into world_streaming scatter:
// density_at_world() is a ScatterConfig density mask,
// biome_at_world() its biome callback, and
// terrain_vegetation_species() returns species whose
// biome_mask bits match the TerrainBiome order below.
//
// Scope honesty: CPU data layer only. No mesh generation,
// no GPU, no streaming/chunk stitching (single square
// region; tile seams between regions are NOT solved --
// noise is world-continuous but erosion/drainage are
// per-region), no real-world GIS data, climate/erosion
// parameters are game tuning placeholders, and the
// evidence PNG is programmatic cartographic coloring,
// not a render. Real GPU NOT_VERIFIED (unchanged).

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <queue>
#include <utility>
#include <vector>

#include "weftforge/physics/terrain_collision.h"
#include "weftforge/world/shallow_water.h"
#include "weftforge/world/world_streaming.h"

namespace wf::world {

// ------------------------------------------------------------------
// Deterministic hashing / noise
// ------------------------------------------------------------------

namespace terrain_detail {

inline std::uint64_t splitmix64(std::uint64_t x) {
  x += 0x9E3779B97F4A7C15ull;
  x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
  x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
  return x ^ (x >> 31);
}

inline std::uint64_t lattice_hash(std::uint64_t seed,
                                  std::int64_t ix, std::int64_t iz,
                                  std::uint64_t salt) {
  std::uint64_t h = seed ^ (salt * 0xD1B54A32D192ED03ull);
  h ^= splitmix64(static_cast<std::uint64_t>(ix) *
                  0xA24BAED4963EE407ull);
  h ^= splitmix64(static_cast<std::uint64_t>(iz) *
                  0x9FB21C651E98DF25ull + 0x165667B19E3779F9ull);
  return splitmix64(h);
}

// Hash -> [-1, 1).
inline float hash_unit_signed(std::uint64_t h) {
  return static_cast<float>(h >> 40) *
             (2.0f / 16777216.0f) -
         1.0f;
}

inline float fade(float t) {  // quintic, Perlin improved
  return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
}
inline float smoothstep(float edge0, float edge1, float x) {
  // Reversed edges (edge0 > edge1) give a decreasing step.
  if (edge1 == edge0) return x >= edge1 ? 1.0f : 0.0f;
  const float t = std::clamp((x - edge0) / (edge1 - edge0),
                             0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}
// Soft band membership: 1 inside [lo,hi], smoothstep
// falloff of width w outside each edge.
inline float band(float x, float lo, float hi, float w) {
  return smoothstep(lo - w, lo + w, x) *
         (1.0f - smoothstep(hi - w, hi + w, x));
}
inline float lerp(float a, float b, float t) {
  return a + (b - a) * t;
}

struct SplitMixStream {
  std::uint64_t state;
  explicit SplitMixStream(std::uint64_t seed) : state(seed) {}
  std::uint64_t next() {
    state += 0x9E3779B97F4A7C15ull;
    return splitmix64(state - 0x9E3779B97F4A7C15ull);
  }
  float unit() {  // [0,1)
    return static_cast<float>(next() >> 40) *
           (1.0f / 16777216.0f);
  }
};

}  // namespace terrain_detail

enum class NoiseKind : std::uint8_t { Value, Perlin, Simplex };

// Value noise: hashed lattice values, quintic interp.
// Continuous, range [-1,1].
inline float value_noise(float x, float z, std::uint64_t seed) {
  const std::int64_t ix = static_cast<std::int64_t>(std::floor(x));
  const std::int64_t iz = static_cast<std::int64_t>(std::floor(z));
  const float fx = x - static_cast<float>(ix);
  const float fz = z - static_cast<float>(iz);
  const float u = terrain_detail::fade(fx);
  const float v = terrain_detail::fade(fz);
  auto corner = [&](std::int64_t cx, std::int64_t cz) {
    return terrain_detail::hash_unit_signed(
        terrain_detail::lattice_hash(seed, cx, cz, 0xA11CEull));
  };
  return terrain_detail::lerp(
      terrain_detail::lerp(corner(ix, iz), corner(ix + 1, iz), u),
      terrain_detail::lerp(corner(ix, iz + 1),
                           corner(ix + 1, iz + 1), u),
      v);
}

// Perlin gradient noise (improved fade), 8 unit gradients.
// Range approximately [-1,1] after scaling.
inline float perlin_noise(float x, float z, std::uint64_t seed) {
  static constexpr float kGrad[8][2] = {
      {1, 0}, {-1, 0}, {0, 1}, {0, -1},
      {0.70710678f, 0.70710678f}, {-0.70710678f, 0.70710678f},
      {0.70710678f, -0.70710678f}, {-0.70710678f, -0.70710678f}};
  const std::int64_t ix = static_cast<std::int64_t>(std::floor(x));
  const std::int64_t iz = static_cast<std::int64_t>(std::floor(z));
  const float fx = x - static_cast<float>(ix);
  const float fz = z - static_cast<float>(iz);
  const float u = terrain_detail::fade(fx);
  const float v = terrain_detail::fade(fz);
  auto corner = [&](std::int64_t cx, std::int64_t cz, float dx,
                    float dz) {
    const std::uint64_t h =
        terrain_detail::lattice_hash(seed, cx, cz, 0x9E3779ull);
    const auto& g = kGrad[h & 7u];
    return g[0] * dx + g[1] * dz;
  };
  const float n = terrain_detail::lerp(
      terrain_detail::lerp(corner(ix, iz, fx, fz),
                           corner(ix + 1, iz, fx - 1, fz), u),
      terrain_detail::lerp(corner(ix, iz + 1, fx, fz - 1),
                           corner(ix + 1, iz + 1, fx - 1, fz - 1),
                           u),
      v);
  return n * 1.41421356f;
}

// 2D simplex gradient noise (skewed triangular lattice).
// Range approximately [-1,1] after scaling.
inline float simplex_noise(float x, float z, std::uint64_t seed) {
  static constexpr float kGrad[8][2] = {
      {1, 0}, {-1, 0}, {0, 1}, {0, -1},
      {0.70710678f, 0.70710678f}, {-0.70710678f, 0.70710678f},
      {0.70710678f, -0.70710678f}, {-0.70710678f, -0.70710678f}};
  constexpr float kF2 = 0.3660254037844386f;   // (sqrt3-1)/2
  constexpr float kG2 = 0.21132486540518713f;  // (3-sqrt3)/6
  const float s = (x + z) * kF2;
  const std::int64_t i = static_cast<std::int64_t>(std::floor(x + s));
  const std::int64_t j = static_cast<std::int64_t>(std::floor(z + s));
  const float t = static_cast<float>(i + j) * kG2;
  const float x0 = x - (static_cast<float>(i) - t);
  const float z0 = z - (static_cast<float>(j) - t);
  const std::int64_t i1 = x0 > z0 ? 1 : 0;
  const std::int64_t j1 = x0 > z0 ? 0 : 1;
  const float x1 = x0 - static_cast<float>(i1) + kG2;
  const float z1 = z0 - static_cast<float>(j1) + kG2;
  const float x2 = x0 - 1.0f + 2.0f * kG2;
  const float z2 = z0 - 1.0f + 2.0f * kG2;
  auto contrib = [&](std::int64_t ci, std::int64_t cj, float dx,
                     float dz) {
    float t2 = 0.5f - dx * dx - dz * dz;
    if (t2 <= 0.0f) return 0.0f;
    const std::uint64_t h =
        terrain_detail::lattice_hash(seed, ci, cj, 0x51AB1Eull);
    const auto& g = kGrad[h & 7u];
    t2 *= t2;
    return t2 * t2 * (g[0] * dx + g[1] * dz);
  };
  const float n = contrib(i, j, x0, z0) +
                  contrib(i + i1, j + j1, x1, z1) +
                  contrib(i + 1, j + 1, x2, z2);
  return n * 80.0f;  // calibrated: range ~[-0.81,0.81],
  // Lipschitz step < 0.25 per 0.04 input (tested)
}

inline float noise_sample(NoiseKind kind, float x, float z,
                          std::uint64_t seed) {
  switch (kind) {
    case NoiseKind::Value: return value_noise(x, z, seed);
    case NoiseKind::Simplex: return simplex_noise(x, z, seed);
    case NoiseKind::Perlin: break;
  }
  return perlin_noise(x, z, seed);
}

// Fractal Brownian motion, amplitude-normalized so the
// range stays ~[-1,1] for any octave count.
inline float fbm_noise(NoiseKind kind, float x, float z,
                       std::uint64_t seed, int octaves,
                       float lacunarity = 2.02f,
                       float gain = 0.5f) {
  float amp = 1.0f, freq = 1.0f, sum = 0.0f, norm = 0.0f;
  for (int o = 0; o < std::max(octaves, 1); ++o) {
    sum += amp * noise_sample(kind, x * freq, z * freq,
                              seed + 0x1000193ull * o);
    norm += amp;
    amp *= gain;
    freq *= lacunarity;
  }
  return sum / norm;
}

// Ridged multifractal in [0,1]: sharp crests where the
// base noise crosses zero. Octave weighting by the
// previous octave (standard ridged construction).
inline float ridged_noise(float x, float z, std::uint64_t seed,
                          int octaves) {
  float amp = 0.5f, freq = 1.0f, sum = 0.0f, norm = 0.0f;
  float weight = 1.0f;
  for (int o = 0; o < std::max(octaves, 1); ++o) {
    float n = 1.0f - std::abs(perlin_noise(
                         x * freq, z * freq,
                         seed + 0x1000193ull * o));
    n = std::clamp(n, 0.0f, 1.0f);
    n *= n;
    sum += amp * weight * n;
    norm += amp;
    weight = std::clamp(n * 2.0f, 0.0f, 1.0f);
    amp *= 0.5f;
    freq *= 2.13f;
  }
  return std::clamp(sum / norm, 0.0f, 1.0f);
}

// ------------------------------------------------------------------
// Biomes / materials
// ------------------------------------------------------------------

// Order is the biome bit order for VegetationSpecies
// biome_mask (bit = 1u << biome). Ocean/Lake are water
// classes added to the eight land classes.
enum class TerrainBiome : std::uint8_t {
  Ocean = 0,
  Lake,
  Desert,
  Grassland,
  Forest,
  ConiferForest,
  Tundra,
  SnowPeak,
  Wetland,
  SaltFlat,
  Count
};
inline constexpr int kTerrainBiomeCount =
    static_cast<int>(TerrainBiome::Count);

enum class SurfaceMaterial : std::uint8_t {
  Grass = 0,
  Soil,
  Rock,
  Sand,
  Snow,
  Count
};
inline constexpr int kSurfaceMaterialCount =
    static_cast<int>(SurfaceMaterial::Count);

struct TerrainGenConfig {
  std::uint64_t seed = 20261225ull;
  std::int32_t nx = 256;
  std::int32_t nz = 256;
  float world_size_m = 2000.0f;  // square region edge (2x2 km)
  float origin_x = -1000.0f;
  float origin_z = -1000.0f;
  float sea_level_m = 0.0f;

  // Height synthesis (frequencies in cycles across region).
  float continent_freq = 1.6f;
  float mountain_freq = 2.6f;
  float hill_freq = 5.0f;
  float detail_freq = 14.0f;
  float warp_strength = 0.35f;     // domain warp, in cycles
  float mountain_height_m = 180.0f;
  float hill_height_m = 26.0f;
  float plain_height_m = 5.0f;
  float seabed_depth_m = 28.0f;
  float lake_basin_strength = 1.0f;  // 0 disables lake basins

  // Erosion.
  int thermal_iterations = 220;
  float talus_slope = 0.72f;  // rise/run, ~36 degrees
  int hydraulic_droplets = 14000;
  int droplet_lifetime = 64;

  // Rivers: flow-accumulation threshold in cells.
  float river_threshold_cells = 380.0f;
  float river_carve_max_m = 3.5f;

  // Climate. Latitude runs north(-z) to south(+z) across
  // the region; defaults are a temperate example only.
  float latitude_center_deg = 43.0f;
  float latitude_span_deg = 7.0f;
  float moisture_freq = 2.2f;
  float salinity_freq = 3.1f;  // salt-flat patchiness
};

enum class TerrainGenError : std::uint8_t {
  None,
  InvalidGrid,     // nx/nz < 8 or absurd
  InvalidSize,     // world_size_m <= 0 / non-finite
  InvalidHeights,  // negative heights/depths
  InvalidErosion,  // negative iterations/droplets, talus <= 0
  InvalidRiver,    // threshold < 1
};

struct ErosionAccounting {
  double thermal_moved_m3 = 0.0;    // volume relocated
  double hydraulic_eroded_m3 = 0.0;
  double hydraulic_deposited_m3 = 0.0;
  // eroded - deposited; ~0 by construction (droplets
  // deposit their remainder before dying).
  double hydraulic_residual_m3 = 0.0;
  float max_slope_before = 0.0f;
  float max_slope_after_thermal = 0.0f;
  float max_slope_after = 0.0f;
};

struct TerrainStats {
  float land_fraction = 0.0f;
  float ocean_fraction = 0.0f;
  float lake_fraction = 0.0f;
  float min_height_m = 0.0f;
  float max_height_m = 0.0f;
  float mean_land_height_m = 0.0f;
  std::int32_t peak_ix = 0, peak_iz = 0;
  std::int32_t river_cells = 0;
  float river_length_m = 0.0f;  // cells * cell, approx
  std::array<float, kTerrainBiomeCount> biome_fraction{};
};

struct TerrainWorld {
  TerrainGenConfig config;
  float cell_size_m = 0.0f;
  std::vector<float> heights;       // nx*nz, meters
  std::vector<float> slope;         // rise/run
  std::vector<float> curvature;     // laplacian / cell^2
  std::vector<float> temperature_c;
  std::vector<float> moisture;      // 0..1
  std::vector<float> flow_accum;    // upstream cells incl self
  std::vector<std::int32_t> receiver;  // D8 receiver index, -1 outlet
  std::vector<std::uint8_t> river;     // 1 = river cell
  std::vector<std::uint8_t> water_kind;  // 0 land 1 ocean 2 lake
  // Soft weights, per cell, each group sums to 1.
  std::vector<float> biome_weights;     // cells * kTerrainBiomeCount
  std::vector<float> material_weights;  // cells * kSurfaceMaterialCount
  std::vector<float> vegetation_density;  // 0..1 scatter accept
  ErosionAccounting erosion;
  TerrainStats stats;

  std::int32_t nx() const { return config.nx; }
  std::int32_t nz() const { return config.nz; }
  std::size_t index(std::int32_t ix, std::int32_t iz) const {
    return static_cast<std::size_t>(iz) * config.nx + ix;
  }
  float height_at(std::int32_t ix, std::int32_t iz) const {
    ix = std::clamp(ix, 0, config.nx - 1);
    iz = std::clamp(iz, 0, config.nz - 1);
    return heights[index(ix, iz)];
  }
  TerrainBiome dominant_biome(std::int32_t ix,
                              std::int32_t iz) const {
    ix = std::clamp(ix, 0, config.nx - 1);
    iz = std::clamp(iz, 0, config.nz - 1);
    const float* w =
        &biome_weights[index(ix, iz) * kTerrainBiomeCount];
    int best = 0;
    for (int b = 1; b < kTerrainBiomeCount; ++b)
      if (w[b] > w[best]) best = b;
    return static_cast<TerrainBiome>(best);
  }
  // Bilinear vegetation density in world coords (scatter
  // density mask); 0 outside the region.
  float density_at_world(float x, float z) const {
    const float fx = (x - config.origin_x) / cell_size_m;
    const float fz = (z - config.origin_z) / cell_size_m;
    if (fx < 0 || fz < 0 || fx > config.nx - 1 ||
        fz > config.nz - 1)
      return 0.0f;
    const std::int32_t ix =
        std::min(static_cast<std::int32_t>(fx), config.nx - 2);
    const std::int32_t iz =
        std::min(static_cast<std::int32_t>(fz), config.nz - 2);
    const float tx = fx - ix, tz = fz - iz;
    auto at = [&](std::int32_t cx, std::int32_t cz) {
      return vegetation_density[index(cx, cz)];
    };
    return terrain_detail::lerp(
        terrain_detail::lerp(at(ix, iz), at(ix + 1, iz), tx),
        terrain_detail::lerp(at(ix, iz + 1), at(ix + 1, iz + 1),
                             tx),
        tz);
  }
  // Dominant biome index in world coords (scatter biome
  // callback); Ocean outside the region.
  std::uint8_t biome_at_world(float x, float z) const {
    const float fx = (x - config.origin_x) / cell_size_m;
    const float fz = (z - config.origin_z) / cell_size_m;
    if (fx < 0 || fz < 0 || fx > config.nx - 1 ||
        fz > config.nz - 1)
      return static_cast<std::uint8_t>(TerrainBiome::Ocean);
    return static_cast<std::uint8_t>(dominant_biome(
        static_cast<std::int32_t>(std::lround(fx)),
        static_cast<std::int32_t>(std::lround(fz))));
  }
  // FNV-1a over quantized heights + biome/material
  // weights: same config -> same hash, determinism check.
  std::uint64_t hash() const {
    std::uint64_t h = 1469598103934665603ull;
    auto mix = [&](std::uint64_t v) {
      for (int i = 0; i < 8; ++i) {
        h ^= (v >> (i * 8)) & 0xFFull;
        h *= 1099511628211ull;
      }
    };
    for (float v : heights)
      mix(static_cast<std::uint64_t>(
          static_cast<std::int64_t>(std::llround(v * 1000.0))));
    for (float v : biome_weights)
      mix(static_cast<std::uint64_t>(
          static_cast<std::int64_t>(std::llround(v * 10000.0))));
    for (float v : material_weights)
      mix(static_cast<std::uint64_t>(
          static_cast<std::int64_t>(std::llround(v * 10000.0))));
    return h;
  }
  physics::HeightfieldGrid to_heightfield_grid() const {
    return physics::HeightfieldGrid(
        Vec3{config.origin_x, 0.0f, config.origin_z},
        cell_size_m, config.nx, config.nz, heights);
  }
  // Shallow water on the same grid, pre-filled to sea
  // level where terrain is below it (ocean + lakes +
  // carved river channels below sea level).
  ShallowWater to_shallow_water(bool open_boundary = true) const {
    ShallowWater water(config.origin_x, config.origin_z,
                       cell_size_m, config.nx, config.nz, heights,
                       open_boundary);
    for (std::int32_t iz = 0; iz < config.nz; ++iz)
      for (std::int32_t ix = 0; ix < config.nx; ++ix) {
        const float depth =
            config.sea_level_m - heights[index(ix, iz)];
        if (depth > 0.0f) water.set_depth(ix, iz, depth);
      }
    return water;
  }
};

// Species table for scatter_vegetation: biome_mask bits
// match TerrainBiome order. Ids: 0 grass tuft, 1 shrub,
// 2 broadleaf tree, 3 conifer, 4 reed, 5 salt-tolerant
// scrub. Density weights are tuning placeholders; the
// per-cell accept probability comes from
// TerrainWorld::density_at_world.
inline std::vector<VegetationSpecies>
terrain_vegetation_species() {
  auto bit = [](TerrainBiome b) {
    return 1u << static_cast<unsigned>(b);
  };
  std::vector<VegetationSpecies> out(6);
  // Height bands assume the default sea_level_m = 0
  // datum; callers with another datum adjust min_height_m.
  for (auto& sp : out) sp.min_height_m = 0.02f;
  out[4].min_height_m = -0.6f;  // reeds stand in shallows
  out[0].id = 0;
  out[0].density_weight = 3.0f;
  out[0].max_slope = 1.2f;
  out[0].biome_mask = bit(TerrainBiome::Grassland) |
                      bit(TerrainBiome::Forest) |
                      bit(TerrainBiome::Wetland) |
                      bit(TerrainBiome::Tundra);
  out[1].id = 1;
  out[1].density_weight = 1.5f;
  out[1].max_slope = 0.9f;
  out[1].biome_mask = bit(TerrainBiome::Grassland) |
                      bit(TerrainBiome::Forest) |
                      bit(TerrainBiome::Desert) |
                      bit(TerrainBiome::ConiferForest);
  out[2].id = 2;
  out[2].density_weight = 2.0f;
  out[2].max_slope = 0.65f;
  out[2].biome_mask = bit(TerrainBiome::Forest) |
                      bit(TerrainBiome::Grassland) |
                      bit(TerrainBiome::Wetland);
  out[3].id = 3;
  out[3].density_weight = 2.0f;
  out[3].max_slope = 0.8f;
  out[3].biome_mask = bit(TerrainBiome::ConiferForest) |
                      bit(TerrainBiome::Tundra);
  out[4].id = 4;
  out[4].density_weight = 2.5f;
  out[4].max_slope = 0.35f;
  out[4].biome_mask = bit(TerrainBiome::Wetland) |
                      bit(TerrainBiome::Lake);
  out[5].id = 5;
  out[5].density_weight = 1.0f;
  out[5].max_slope = 0.4f;
  out[5].biome_mask = bit(TerrainBiome::SaltFlat) |
                      bit(TerrainBiome::Desert);
  return out;
}

// ------------------------------------------------------------------
// Erosion (standalone, usable on any height grid)
// ------------------------------------------------------------------

// Max neighbor slope (rise/run) over 4-neighborhood.
inline float terrain_max_slope(const std::vector<float>& h,
                               std::int32_t nx, std::int32_t nz,
                               float cell) {
  float best = 0.0f;
  for (std::int32_t iz = 0; iz < nz; ++iz)
    for (std::int32_t ix = 0; ix < nx; ++ix) {
      const float c = h[static_cast<std::size_t>(iz) * nx + ix];
      if (ix + 1 < nx)
        best = std::max(best, std::abs(h[static_cast<std::size_t>(iz) * nx + ix + 1] - c) / cell);
      if (iz + 1 < nz)
        best = std::max(best, std::abs(h[static_cast<std::size_t>(iz + 1) * nx + ix] - c) / cell);
    }
  return best;
}

// Thermal (talus) erosion: material slides from a cell
// to a lower neighbor while their slope exceeds the
// talus slope. Pairwise transfers through a delta
// buffer conserve total volume exactly (up to float
// rounding); nothing leaves the grid. Returns volume
// relocated in m^3.
inline double thermal_erode(std::vector<float>& h, std::int32_t nx,
                            std::int32_t nz, float cell,
                            float talus_slope, int iterations) {
  if (nx < 2 || nz < 2 || !(cell > 0.0f) || iterations <= 0)
    return 0.0;
  std::vector<double> delta(h.size());
  double moved_m3 = 0.0;
  const double cell_area = static_cast<double>(cell) * cell;
  for (int it = 0; it < iterations; ++it) {
    std::fill(delta.begin(), delta.end(), 0.0);
    auto pair = [&](std::size_t a, std::size_t b) {
      const double dh = static_cast<double>(h[a]) - h[b];
      const double excess =
          std::abs(dh) - static_cast<double>(talus_slope) * cell;
      if (excess <= 0.0) return;
      // Small fraction of the excess: a cell can give to
      // 4 neighbors at once, and a quarter each overshoots
      // into inverted spikes that oscillate. 0.08 with
      // more iterations converges monotonically.
      const double move = excess * 0.08;
      if (dh > 0) {
        delta[a] -= move;
        delta[b] += move;
      } else {
        delta[a] += move;
        delta[b] -= move;
      }
      moved_m3 += move * cell_area;
    };
    for (std::int32_t iz = 0; iz < nz; ++iz)
      for (std::int32_t ix = 0; ix < nx; ++ix) {
        const std::size_t i =
            static_cast<std::size_t>(iz) * nx + ix;
        if (ix + 1 < nx) pair(i, i + 1);
        if (iz + 1 < nz) pair(i, i + nx);
      }
    for (std::size_t i = 0; i < h.size(); ++i)
      h[i] = static_cast<float>(h[i] + delta[i]);
  }
  return moved_m3;
}

struct HydraulicResult {
  double eroded_m3 = 0.0;
  double deposited_m3 = 0.0;
};

// Droplet hydraulic erosion (simplified Beyer-style):
// droplets spawn on land, flow downhill with inertia,
// erode/deposit bilinearly by sediment capacity. Every
// droplet deposits its remaining sediment before dying
// (lifetime end, pit, or reaching water), so
// eroded == deposited up to float rounding -- the
// conservation account tests assert. Single-cell
// bilinear distribution (no erosion brush radius) is a
// stated simplification; it can pit on coarse grids.
inline HydraulicResult hydraulic_erode(
    std::vector<float>& h, std::int32_t nx, std::int32_t nz,
    float cell, float sea_level, std::uint64_t seed,
    int droplets, int lifetime) {
  HydraulicResult result;
  if (nx < 4 || nz < 4 || !(cell > 0.0f) || droplets <= 0 ||
      lifetime <= 0)
    return result;
  const double cell_area = static_cast<double>(cell) * cell;
  terrain_detail::SplitMixStream rng(seed ^ 0xE20510ull);
  auto height_at = [&](float fx, float fz, float& grad_x,
                       float& grad_z) {
    const std::int32_t ix = std::clamp(
        static_cast<std::int32_t>(fx), 0, nx - 2);
    const std::int32_t iz = std::clamp(
        static_cast<std::int32_t>(fz), 0, nz - 2);
    const float tx = std::clamp(fx - ix, 0.0f, 1.0f);
    const float tz = std::clamp(fz - iz, 0.0f, 1.0f);
    const std::size_t i = static_cast<std::size_t>(iz) * nx + ix;
    const float h00 = h[i], h10 = h[i + 1], h01 = h[i + nx],
                h11 = h[i + nx + 1];
    grad_x = (h10 - h00) * (1 - tz) + (h11 - h01) * tz;
    grad_z = (h01 - h00) * (1 - tx) + (h11 - h10) * tx;
    return (h00 * (1 - tx) + h10 * tx) * (1 - tz) +
           (h01 * (1 - tx) + h11 * tx) * tz;
  };
  // Add amount (meters of height, signed) bilinearly;
  // weights sum to 1 so volume accounting is exact.
  auto add_bilinear = [&](float fx, float fz, float amount) {
    const std::int32_t ix = std::clamp(
        static_cast<std::int32_t>(fx), 0, nx - 2);
    const std::int32_t iz = std::clamp(
        static_cast<std::int32_t>(fz), 0, nz - 2);
    const float tx = std::clamp(fx - ix, 0.0f, 1.0f);
    const float tz = std::clamp(fz - iz, 0.0f, 1.0f);
    const std::size_t i = static_cast<std::size_t>(iz) * nx + ix;
    h[i] += amount * (1 - tx) * (1 - tz);
    h[i + 1] += amount * tx * (1 - tz);
    h[i + nx] += amount * (1 - tx) * tz;
    h[i + nx + 1] += amount * tx * tz;
  };
  // Erosion brush: 3x3 weighted distribution (weights
  // sum to 1, clamped duplicates merge) so funnelled
  // droplets incise a channel instead of a 1-cell pit.
  auto erode_brush = [&](float fx, float fz, float amount) {
    const std::int32_t cx = std::clamp(
        static_cast<std::int32_t>(std::lround(fx)), 0, nx - 1);
    const std::int32_t cz = std::clamp(
        static_cast<std::int32_t>(std::lround(fz)), 0, nz - 1);
    static constexpr float kW[3][3] = {
        {0.05f, 0.10f, 0.05f},
        {0.10f, 0.40f, 0.10f},
        {0.05f, 0.10f, 0.05f}};
    for (int dz = -1; dz <= 1; ++dz)
      for (int dx = -1; dx <= 1; ++dx) {
        const std::int32_t jx = std::clamp(cx + dx, 0, nx - 1);
        const std::int32_t jz = std::clamp(cz + dz, 0, nz - 1);
        h[static_cast<std::size_t>(jz) * nx + jx] -=
            amount * kW[dz + 1][dx + 1];
      }
  };
  constexpr float kInertia = 0.3f;
  constexpr float kCapacityFactor = 0.35f;
  constexpr float kErodeSpeed = 0.18f;
  constexpr float kDepositSpeed = 0.22f;
  constexpr float kEvaporate = 0.01f;
  constexpr float kGravity = 2.0f;  // game-scaled, see below
  constexpr float kMinSlope = 0.01f;
  for (int d = 0; d < droplets; ++d) {
    float px = 1.0f + rng.unit() * (nx - 3);
    float pz = 1.0f + rng.unit() * (nz - 3);
    float gx = 0, gz = 0;
    if (height_at(px, pz, gx, gz) <= sea_level) continue;
    float dir_x = 0, dir_z = 0, speed = 1.0f, water = 1.0f;
    float sediment = 0.0f;  // meters of height equivalent
    for (int step = 0; step < lifetime; ++step) {
      const float old_h = height_at(px, pz, gx, gz);
      dir_x = dir_x * kInertia - gx * (1 - kInertia);
      dir_z = dir_z * kInertia - gz * (1 - kInertia);
      const float len = std::sqrt(dir_x * dir_x + dir_z * dir_z);
      if (len < 1e-6f) break;  // pit / flat: deposit below
      dir_x /= len;
      dir_z /= len;
      px += dir_x;
      pz += dir_z;
      if (px < 1.0f || pz < 1.0f || px > nx - 2 ||
          pz > nz - 2)
        break;  // left region: deposit at clamped pos below
      float ngx = 0, ngz = 0;
      const float new_h = height_at(px, pz, ngx, ngz);
      if (new_h <= sea_level) break;  // no submarine erosion;
                                      // remainder deposits below
      const float dh = new_h - old_h;
      const float capacity = std::min(
          std::max(-dh, kMinSlope) * speed * water *
              kCapacityFactor,
          0.8f);  // sediment ceiling: final deposit stays
                  // a low mound, not a spike
      if (sediment > capacity || dh > 0.0f) {
        const float amount = std::min(
            dh > 0.0f ? std::min(dh, sediment)
                      : (sediment - capacity) * kDepositSpeed,
            0.20f);  // per-step cap: no single-cell spikes
        if (amount > 0.0f) {
          sediment -= amount;
          add_bilinear(px, pz, amount);
          result.deposited_m3 += amount * cell_area;
        }
      } else {
        const float amount = std::min(
            std::min((capacity - sediment) * kErodeSpeed,
                     -dh * 0.5f),
            0.15f);  // per-step cap against pitting
        if (amount > 0.0f) {
          sediment += amount;
          erode_brush(px, pz, amount);
          result.eroded_m3 += amount * cell_area;
        }
      }
      speed = std::min(
          std::sqrt(std::max(speed * speed - dh * kGravity,
                             0.0f)),
          3.0f);  // capped: capacity stays in a sane band
      water *= (1.0f - kEvaporate);
    }
    if (sediment > 0.0f) {
      // Deposit remainder: conservation closes by design.
      px = std::clamp(px, 1.0f, static_cast<float>(nx - 2));
      pz = std::clamp(pz, 1.0f, static_cast<float>(nz - 2));
      add_bilinear(px, pz, sediment);
      result.deposited_m3 += sediment * cell_area;
    }
  }
  return result;
}

// ------------------------------------------------------------------
// Drainage: priority-flood fill + D8 receivers + flow
// accumulation. The filled surface (with a tiny epsilon
// gradient across flats) guarantees every cell reaches
// the border by strictly descending receiver steps.
// ------------------------------------------------------------------

struct DrainageResult {
  std::vector<float> filled;          // depression-filled heights
  std::vector<std::int32_t> receiver; // -1 at border outlets
  std::vector<float> flow_accum;      // upstream cells incl self
};

inline DrainageResult compute_drainage(
    const std::vector<float>& h, std::int32_t nx,
    std::int32_t nz) {
  DrainageResult out;
  const std::size_t n = h.size();
  out.filled.assign(n, std::numeric_limits<float>::infinity());
  out.receiver.assign(n, -1);
  out.flow_accum.assign(n, 1.0f);
  if (nx < 2 || nz < 2 || n != static_cast<std::size_t>(nx) * nz)
    return out;
  using Node = std::pair<float, std::size_t>;  // (filled, index)
  std::priority_queue<Node, std::vector<Node>,
                      std::greater<Node>>
      pq;
  auto push_border = [&](std::int32_t ix, std::int32_t iz) {
    const std::size_t i = static_cast<std::size_t>(iz) * nx + ix;
    out.filled[i] = h[i];
    pq.emplace(h[i], i);
  };
  for (std::int32_t ix = 0; ix < nx; ++ix) {
    push_border(ix, 0);
    push_border(ix, nz - 1);
  }
  for (std::int32_t iz = 1; iz < nz - 1; ++iz) {
    push_border(0, iz);
    push_border(nx - 1, iz);
  }
  constexpr float kEpsilon = 1e-4f;  // flat gradient, meters
  static constexpr std::int32_t kDx[8] = {1, -1, 0, 0, 1, 1, -1, -1};
  static constexpr std::int32_t kDz[8] = {0, 0, 1, -1, 1, -1, 1, -1};
  while (!pq.empty()) {
    const auto [fh, i] = pq.top();
    pq.pop();
    if (fh > out.filled[i]) continue;
    const std::int32_t ix = static_cast<std::int32_t>(i % nx);
    const std::int32_t iz = static_cast<std::int32_t>(i / nx);
    for (int k = 0; k < 8; ++k) {
      const std::int32_t jx = ix + kDx[k], jz = iz + kDz[k];
      if (jx < 0 || jz < 0 || jx >= nx || jz >= nz) continue;
      const std::size_t j =
          static_cast<std::size_t>(jz) * nx + jx;
      if (std::isfinite(out.filled[j])) continue;
      out.filled[j] = std::max(h[j], fh + kEpsilon);
      pq.emplace(out.filled[j], j);
    }
  }
  // Receivers: lowest filled neighbor (strictly lower by
  // construction for interior cells); border = outlet.
  for (std::int32_t iz = 1; iz < nz - 1; ++iz)
    for (std::int32_t ix = 1; ix < nx - 1; ++ix) {
      const std::size_t i =
          static_cast<std::size_t>(iz) * nx + ix;
      float best = out.filled[i];
      std::int32_t best_j = -1;
      for (int k = 0; k < 8; ++k) {
        const std::size_t j =
            static_cast<std::size_t>(iz + kDz[k]) * nx +
            (ix + kDx[k]);
        if (out.filled[j] < best) {
          best = out.filled[j];
          best_j = static_cast<std::int32_t>(j);
        }
      }
      out.receiver[i] = best_j;  // flood parent guarantees one
    }
  // Accumulate in descending filled order.
  std::vector<std::size_t> order(n);
  for (std::size_t i = 0; i < n; ++i) order[i] = i;
  std::sort(order.begin(), order.end(), [&](std::size_t a,
                                            std::size_t b) {
    return out.filled[a] > out.filled[b];
  });
  for (std::size_t i : order) {
    const std::int32_t r = out.receiver[i];
    if (r >= 0) out.flow_accum[static_cast<std::size_t>(r)] +=
                    out.flow_accum[i];
  }
  return out;
}

// Trace receiver chain from a cell to border/water.
// Returns visited cell indices including start; ends at
// a border outlet, a below-sea cell, or (defensively)
// after nx*nz steps. Empty if start is out of range.
inline std::vector<std::int32_t> trace_river(
    const TerrainWorld& world, std::int32_t ix, std::int32_t iz) {
  std::vector<std::int32_t> path;
  if (ix < 0 || iz < 0 || ix >= world.nx() || iz >= world.nz())
    return path;
  std::int32_t cur =
      static_cast<std::int32_t>(world.index(ix, iz));
  const std::size_t limit = world.heights.size() + 1;
  while (path.size() < limit) {
    path.push_back(cur);
    if (world.heights[static_cast<std::size_t>(cur)] <=
        world.config.sea_level_m)
      break;
    const std::int32_t next =
        world.receiver[static_cast<std::size_t>(cur)];
    if (next < 0) break;
    cur = next;
  }
  return path;
}

// ------------------------------------------------------------------
// Biome / material classification (soft weights)
// ------------------------------------------------------------------

struct BiomeSampleInput {
  float height_m = 0.0f;     // above sea level datum of caller
  float sea_level_m = 0.0f;
  float slope = 0.0f;        // rise/run
  float temperature_c = 15.0f;
  float moisture = 0.5f;     // 0..1
  float salinity = 0.0f;     // 0..1 salt-flat patchiness
  float near_water = 0.0f;   // 0..1 proximity to water/river
  bool ocean = false;        // below sea, border-connected
  bool lake = false;         // below sea, enclosed
};

// Soft biome weights summing to 1. Membership bands over
// temperature x moisture with elevation/slope/salinity
// modifiers; transitions blend instead of hard edges.
// Thresholds are game tuning placeholders, not climate
// science.
inline std::array<float, kTerrainBiomeCount> classify_biome(
    const BiomeSampleInput& in) {
  std::array<float, kTerrainBiomeCount> w{};
  w.fill(0.0f);
  if (in.ocean) {
    w[static_cast<int>(TerrainBiome::Ocean)] = 1.0f;
    return w;
  }
  if (in.lake) {
    w[static_cast<int>(TerrainBiome::Lake)] = 1.0f;
    return w;
  }
  using terrain_detail::band;
  using terrain_detail::smoothstep;
  const float t = in.temperature_c;
  const float m = std::clamp(in.moisture, 0.0f, 1.0f);
  const float elev = in.height_m - in.sea_level_m;
  const float flat = 1.0f - smoothstep(0.08f, 0.30f, in.slope);
  const float lowland =
      1.0f - smoothstep(6.0f, 30.0f, elev);  // near sea level

  w[static_cast<int>(TerrainBiome::Desert)] =
      smoothstep(14.0f, 20.0f, t) *
      (1.0f - smoothstep(0.22f, 0.38f, m));
  w[static_cast<int>(TerrainBiome::Grassland)] =
      band(t, 6.0f, 26.0f, 4.0f) * band(m, 0.25f, 0.62f, 0.14f);
  w[static_cast<int>(TerrainBiome::Forest)] =
      band(t, 9.0f, 28.0f, 4.0f) * smoothstep(0.48f, 0.66f, m);
  w[static_cast<int>(TerrainBiome::ConiferForest)] =
      band(t, -2.0f, 13.0f, 3.5f) *
      smoothstep(0.30f, 0.48f, m) *
      (0.35f + 0.65f * smoothstep(15.0f, 70.0f, elev));
  w[static_cast<int>(TerrainBiome::Tundra)] =
      band(t, -6.0f, 5.0f, 3.0f) *
      (1.0f - smoothstep(0.75f, 0.95f, m));
  w[static_cast<int>(TerrainBiome::SnowPeak)] =
      (smoothstep(1.5f, -2.5f, t) +
       // Game-compressed vertical scale: snowline far
       // below the real-world altitude for the latitude.
       smoothstep(85.0f, 160.0f, elev) *
           smoothstep(11.0f, 4.0f, t)) *
      (1.0f - smoothstep(0.85f, 1.4f, in.slope) * 0.6f);
  w[static_cast<int>(TerrainBiome::Wetland)] =
      lowland * flat * smoothstep(0.55f, 0.78f, m) *
      (0.3f + 0.7f * std::clamp(in.near_water, 0.0f, 1.0f)) *
      band(t, 2.0f, 30.0f, 4.0f) *
      1.35f;  // specific niche beats generic forest
  // Salt flat: very low, very flat, dry-ish, saline --
  // the owner's showcase terrain class. Needs all four.
  w[static_cast<int>(TerrainBiome::SaltFlat)] =
      (1.0f - smoothstep(1.5f, 5.0f, elev)) *
      (1.0f - smoothstep(0.02f, 0.09f, in.slope)) *
      (1.0f - smoothstep(0.55f, 0.80f, m)) *
      smoothstep(0.35f, 0.65f, in.salinity) *
      smoothstep(4.0f, 12.0f, t) * 2.6f;  // wins its niche
  float sum = 0.0f;
  for (float v : w) sum += v;
  if (sum <= 1e-6f) {
    w[static_cast<int>(TerrainBiome::Grassland)] = 1.0f;
    return w;
  }
  for (float& v : w) v /= sum;
  return w;
}

// Surface material layer weights summing to 1:
// rock by slope, snow by cold/high + gentle slope, sand
// by coast/desert/salt-flat, grass by moisture/biome,
// soil as the remainder base.
inline std::array<float, kSurfaceMaterialCount>
classify_material(const BiomeSampleInput& in,
                  const std::array<float, kTerrainBiomeCount>&
                      biome) {
  using terrain_detail::smoothstep;
  std::array<float, kSurfaceMaterialCount> w{};
  const float elev = in.height_m - in.sea_level_m;
  const float steep = smoothstep(0.35f, 0.85f, in.slope);
  w[static_cast<int>(SurfaceMaterial::Rock)] =
      steep * 2.4f +
      biome[static_cast<int>(TerrainBiome::SnowPeak)] * 0.35f;
  w[static_cast<int>(SurfaceMaterial::Snow)] =
      (smoothstep(2.0f, -2.0f, in.temperature_c) +
       biome[static_cast<int>(TerrainBiome::SnowPeak)]) *
      (1.0f - steep) * 1.6f;
  const float coast =
      (1.0f - smoothstep(0.5f, 4.5f, elev)) *
      (1.0f - smoothstep(0.10f, 0.35f, in.slope));
  w[static_cast<int>(SurfaceMaterial::Sand)] =
      coast * 1.5f +
      biome[static_cast<int>(TerrainBiome::Desert)] * 1.8f +
      biome[static_cast<int>(TerrainBiome::SaltFlat)] * 1.8f;
  w[static_cast<int>(SurfaceMaterial::Grass)] =
      (biome[static_cast<int>(TerrainBiome::Grassland)] +
       biome[static_cast<int>(TerrainBiome::Forest)] +
       biome[static_cast<int>(TerrainBiome::Wetland)] * 0.8f +
       biome[static_cast<int>(TerrainBiome::ConiferForest)] *
           0.55f) *
      (1.0f - steep) * 1.5f;
  w[static_cast<int>(SurfaceMaterial::Soil)] =
      0.35f + biome[static_cast<int>(TerrainBiome::Forest)] *
                  0.5f +
      biome[static_cast<int>(TerrainBiome::Tundra)] * 0.6f;
  if (in.ocean || in.lake) {
    // Seabed/lakebed: sand + soil, no grass/snow.
    w[static_cast<int>(SurfaceMaterial::Grass)] = 0.0f;
    w[static_cast<int>(SurfaceMaterial::Snow)] = 0.0f;
    w[static_cast<int>(SurfaceMaterial::Sand)] += 1.2f;
    w[static_cast<int>(SurfaceMaterial::Soil)] += 0.4f;
  }
  float sum = 0.0f;
  for (float v : w) sum += v;
  if (sum <= 1e-6f) {
    w[static_cast<int>(SurfaceMaterial::Soil)] = 1.0f;
    return w;
  }
  for (float& v : w) v /= sum;
  return w;
}

// Per-biome vegetation density (scatter accept ceiling)
// before slope/water modulation. Tuning placeholders.
inline float biome_vegetation_density(TerrainBiome b) {
  switch (b) {
    case TerrainBiome::Forest: return 0.95f;
    case TerrainBiome::ConiferForest: return 0.85f;
    case TerrainBiome::Wetland: return 0.80f;
    case TerrainBiome::Grassland: return 0.65f;
    case TerrainBiome::Tundra: return 0.30f;
    case TerrainBiome::Desert: return 0.10f;
    case TerrainBiome::SaltFlat: return 0.06f;
    case TerrainBiome::SnowPeak: return 0.03f;
    case TerrainBiome::Ocean:
    case TerrainBiome::Lake:
    case TerrainBiome::Count: return 0.0f;
  }
  return 0.0f;
}

// ------------------------------------------------------------------
// Generation pipeline
// ------------------------------------------------------------------

inline std::optional<TerrainWorld> generate_terrain(
    const TerrainGenConfig& cfg,
    TerrainGenError* error_out = nullptr) {
  auto fail = [&](TerrainGenError e) {
    if (error_out) *error_out = e;
    return std::nullopt;
  };
  if (cfg.nx < 8 || cfg.nz < 8 || cfg.nx > 4096 || cfg.nz > 4096)
    return fail(TerrainGenError::InvalidGrid);
  if (!(cfg.world_size_m > 0.0f) ||
      !std::isfinite(cfg.world_size_m) ||
      !std::isfinite(cfg.sea_level_m))
    return fail(TerrainGenError::InvalidSize);
  if (cfg.mountain_height_m < 0 || cfg.hill_height_m < 0 ||
      cfg.plain_height_m < 0 || cfg.seabed_depth_m < 0 ||
      cfg.lake_basin_strength < 0)
    return fail(TerrainGenError::InvalidHeights);
  if (cfg.thermal_iterations < 0 || cfg.hydraulic_droplets < 0 ||
      cfg.droplet_lifetime < 0 || !(cfg.talus_slope > 0.0f))
    return fail(TerrainGenError::InvalidErosion);
  if (!(cfg.river_threshold_cells >= 1.0f) ||
      cfg.river_carve_max_m < 0)
    return fail(TerrainGenError::InvalidRiver);
  if (error_out) *error_out = TerrainGenError::None;

  using terrain_detail::lerp;
  using terrain_detail::smoothstep;
  TerrainWorld world;
  world.config = cfg;
  const std::int32_t nx = cfg.nx, nz = cfg.nz;
  world.cell_size_m =
      cfg.world_size_m / static_cast<float>(std::max(nx, nz) - 1);
  const float cell = world.cell_size_m;
  const std::size_t n =
      static_cast<std::size_t>(nx) * static_cast<std::size_t>(nz);
  world.heights.assign(n, 0.0f);

  // -- Height synthesis -------------------------------------------
  // Coordinates in cycles across the region; domain warp
  // bends coastlines/ridges off the noise lattice.
  for (std::int32_t iz = 0; iz < nz; ++iz)
    for (std::int32_t ix = 0; ix < nx; ++ix) {
      const float u = static_cast<float>(ix) / (nx - 1);
      const float v = static_cast<float>(iz) / (nz - 1);
      const float wx = u + cfg.warp_strength *
                               fbm_noise(NoiseKind::Perlin,
                                         u * 2.1f, v * 2.1f,
                                         cfg.seed ^ 0x9A17ull, 3);
      const float wz = v + cfg.warp_strength *
                               fbm_noise(NoiseKind::Perlin,
                                         u * 2.1f + 5.2f,
                                         v * 2.1f + 1.3f,
                                         cfg.seed ^ 0x9A17ull, 3);
      const float continent = fbm_noise(
          NoiseKind::Perlin, wx * cfg.continent_freq,
          wz * cfg.continent_freq, cfg.seed, 5);
      // Gentle edge falloff so the region tends to meet
      // water at borders (not a guarantee; stated).
      const float edge = std::min(
          std::min(u, 1.0f - u), std::min(v, 1.0f - v));
      const float edge_fall =
          smoothstep(0.0f, 0.16f, edge) * 0.55f + 0.45f;
      const float land_mask = smoothstep(
          -0.13f, 0.27f, continent * edge_fall +
                             (edge_fall - 0.45f) * 0.35f);
      const float mountain_mask =
          smoothstep(-0.28f, 0.30f,
                     fbm_noise(NoiseKind::Perlin,
                               wx * cfg.mountain_freq * 0.55f,
                               wz * cfg.mountain_freq * 0.55f,
                               cfg.seed ^ 0xBEEFull, 4)) *
          land_mask;
      const float ridge = ridged_noise(
          wx * cfg.mountain_freq, wz * cfg.mountain_freq,
          cfg.seed ^ 0x21D6Eull, 5);
      const float hills = fbm_noise(
          NoiseKind::Perlin, wx * cfg.hill_freq,
          wz * cfg.hill_freq, cfg.seed ^ 0x4111ull, 5);
      const float detail = fbm_noise(
          NoiseKind::Simplex, u * cfg.detail_freq,
          v * cfg.detail_freq, cfg.seed ^ 0xDE7A11ull, 4);
      float elev = 0.0f;
      // Seabed below, land above; blend across coastline.
      const float seabed =
          -cfg.seabed_depth_m *
          (0.35f + 0.65f * (1.0f - land_mask)) *
          (0.8f + 0.2f * hills);
      const float land =
          cfg.plain_height_m * (0.4f + 0.6f * land_mask) +
          std::max(hills, -0.35f) * cfg.hill_height_m *
              (0.25f + 0.75f * mountain_mask) +
          std::pow(ridge, 1.1f) * mountain_mask *
              cfg.mountain_height_m +
          detail * 1.6f;
      elev = lerp(seabed, land, land_mask);
      // Lake basins: enclosed depressions on low land.
      if (cfg.lake_basin_strength > 0.0f) {
        const float basin = smoothstep(
            0.42f, 0.72f,
            fbm_noise(NoiseKind::Value, wx * 3.4f, wz * 3.4f,
                      cfg.seed ^ 0x1A4Eull, 4));
        const float low = 1.0f - smoothstep(
                                   cfg.plain_height_m + 6.0f,
                                   cfg.plain_height_m + 30.0f,
                                   elev);
        const float depth =
            basin * low * land_mask *
            cfg.lake_basin_strength;
        elev = lerp(elev, cfg.sea_level_m - 2.2f,
                    std::clamp(depth, 0.0f, 0.92f));
      }
      world.heights[world.index(ix, iz)] =
          cfg.sea_level_m + elev;
    }

  // -- Erosion -----------------------------------------------------
  world.erosion.max_slope_before =
      terrain_max_slope(world.heights, nx, nz, cell);
  world.erosion.thermal_moved_m3 = thermal_erode(
      world.heights, nx, nz, cell, cfg.talus_slope,
      cfg.thermal_iterations);
  world.erosion.max_slope_after_thermal =
      terrain_max_slope(world.heights, nx, nz, cell);
  const HydraulicResult hydro = hydraulic_erode(
      world.heights, nx, nz, cell, cfg.sea_level_m, cfg.seed,
      cfg.hydraulic_droplets, cfg.droplet_lifetime);
  world.erosion.hydraulic_eroded_m3 = hydro.eroded_m3;
  world.erosion.hydraulic_deposited_m3 = hydro.deposited_m3;
  world.erosion.hydraulic_residual_m3 =
      hydro.eroded_m3 - hydro.deposited_m3;

  // -- Drainage + river carving ------------------------------------
  DrainageResult drainage =
      compute_drainage(world.heights, nx, nz);
  world.receiver = drainage.receiver;
  world.flow_accum = drainage.flow_accum;
  world.river.assign(n, 0);
  for (std::size_t i = 0; i < n; ++i) {
    if (world.flow_accum[i] >= cfg.river_threshold_cells &&
        world.heights[i] > cfg.sea_level_m) {
      world.river[i] = 1;
      const float depth = std::min(
          cfg.river_carve_max_m,
          0.55f * std::log10(world.flow_accum[i] /
                             cfg.river_threshold_cells + 1.0f) *
              2.2f);
      // Carve toward (not far below) sea level so channels
      // read as watercourses near the coast.
      world.heights[i] =
          std::max(world.heights[i] - depth,
                   cfg.sea_level_m - 1.2f);
    }
  }
  world.erosion.max_slope_after =
      terrain_max_slope(world.heights, nx, nz, cell);

  // -- Water kind: ocean = below sea & border-connected --
  world.water_kind.assign(n, 0);
  {
    std::vector<std::size_t> stack;
    auto seed_ocean = [&](std::int32_t ix, std::int32_t iz) {
      const std::size_t i = world.index(ix, iz);
      if (world.heights[i] <= cfg.sea_level_m &&
          world.water_kind[i] == 0) {
        world.water_kind[i] = 1;
        stack.push_back(i);
      }
    };
    for (std::int32_t ix = 0; ix < nx; ++ix) {
      seed_ocean(ix, 0);
      seed_ocean(ix, nz - 1);
    }
    for (std::int32_t iz = 0; iz < nz; ++iz) {
      seed_ocean(0, iz);
      seed_ocean(nx - 1, iz);
    }
    static constexpr std::int32_t kDx[4] = {1, -1, 0, 0};
    static constexpr std::int32_t kDz[4] = {0, 0, 1, -1};
    while (!stack.empty()) {
      const std::size_t i = stack.back();
      stack.pop_back();
      const std::int32_t ix = static_cast<std::int32_t>(i % nx);
      const std::int32_t iz = static_cast<std::int32_t>(i / nx);
      for (int k = 0; k < 4; ++k) {
        const std::int32_t jx = ix + kDx[k], jz = iz + kDz[k];
        if (jx < 0 || jz < 0 || jx >= nx || jz >= nz) continue;
        const std::size_t j = world.index(jx, jz);
        if (world.water_kind[j] == 0 &&
            world.heights[j] <= cfg.sea_level_m) {
          world.water_kind[j] = 1;
          stack.push_back(j);
        }
      }
    }
    for (std::size_t i = 0; i < n; ++i)
      if (world.water_kind[i] == 0 &&
          world.heights[i] <= cfg.sea_level_m)
        world.water_kind[i] = 2;  // enclosed: lake
  }

  // -- Distance to water (BFS, cells) for moisture --------
  std::vector<float> dist_water(n, 1e9f);
  {
    std::queue<std::size_t> q;
    for (std::size_t i = 0; i < n; ++i)
      if (world.water_kind[i] != 0 || world.river[i]) {
        dist_water[i] = 0.0f;
        q.push(i);
      }
    static constexpr std::int32_t kDx[4] = {1, -1, 0, 0};
    static constexpr std::int32_t kDz[4] = {0, 0, 1, -1};
    while (!q.empty()) {
      const std::size_t i = q.front();
      q.pop();
      const std::int32_t ix = static_cast<std::int32_t>(i % nx);
      const std::int32_t iz = static_cast<std::int32_t>(i / nx);
      for (int k = 0; k < 4; ++k) {
        const std::int32_t jx = ix + kDx[k], jz = iz + kDz[k];
        if (jx < 0 || jz < 0 || jx >= nx || jz >= nz) continue;
        const std::size_t j = world.index(jx, jz);
        if (dist_water[j] > dist_water[i] + 1.0f) {
          dist_water[j] = dist_water[i] + 1.0f;
          q.push(j);
        }
      }
    }
  }

  // -- Slope / curvature / climate / biome / material -----
  world.slope.assign(n, 0.0f);
  world.curvature.assign(n, 0.0f);
  world.temperature_c.assign(n, 0.0f);
  world.moisture.assign(n, 0.0f);
  world.biome_weights.assign(n * kTerrainBiomeCount, 0.0f);
  world.material_weights.assign(n * kSurfaceMaterialCount, 0.0f);
  world.vegetation_density.assign(n, 0.0f);
  for (std::int32_t iz = 0; iz < nz; ++iz)
    for (std::int32_t ix = 0; ix < nx; ++ix) {
      const std::size_t i = world.index(ix, iz);
      const float hl = world.height_at(ix - 1, iz);
      const float hr = world.height_at(ix + 1, iz);
      const float hd = world.height_at(ix, iz - 1);
      const float hu = world.height_at(ix, iz + 1);
      const float gx = (hr - hl) / (2.0f * cell);
      const float gz = (hu - hd) / (2.0f * cell);
      world.slope[i] = std::sqrt(gx * gx + gz * gz);
      world.curvature[i] =
          (hl + hr + hd + hu - 4.0f * world.heights[i]) /
          (cell * cell);
      const float u = static_cast<float>(ix) / (nx - 1);
      const float v = static_cast<float>(iz) / (nz - 1);
      // Latitude: north (-z, v=0) is higher latitude.
      const float lat = cfg.latitude_center_deg +
                        (0.5f - v) * cfg.latitude_span_deg;
      const float elev = world.heights[i] - cfg.sea_level_m;
      const float temp =
          29.0f - 0.45f * std::abs(lat) -
          6.5f * std::max(elev, 0.0f) / 1000.0f +
          fbm_noise(NoiseKind::Value, u * 3.0f, v * 3.0f,
                    cfg.seed ^ 0x7E11ull, 3) *
              1.5f;
      world.temperature_c[i] = temp;
      const float moist_noise =
          0.5f + 0.5f * fbm_noise(NoiseKind::Perlin,
                                  u * cfg.moisture_freq,
                                  v * cfg.moisture_freq,
                                  cfg.seed ^ 0x40157ull, 4);
      const float near_water =
          std::exp(-dist_water[i] / 16.0f);
      const float moisture = std::clamp(
          moist_noise * 0.78f + near_water * 0.34f -
              std::max(elev, 0.0f) / 900.0f,
          0.0f, 1.0f);
      world.moisture[i] = moisture;
      // Salinity concentrates on low flats near enclosed
      // water (drying lake edges), not just by noise.
      const float salinity = std::clamp(
          0.5f + 0.5f * fbm_noise(NoiseKind::Value,
                                  u * cfg.salinity_freq,
                                  v * cfg.salinity_freq,
                                  cfg.seed ^ 0x5A17ull, 3) +
              0.30f * std::exp(-dist_water[i] / 7.0f) *
                  (1.0f - smoothstep(1.0f, 5.0f, elev)),
          0.0f, 1.0f);
      BiomeSampleInput in;
      in.height_m = world.heights[i];
      in.sea_level_m = cfg.sea_level_m;
      in.slope = world.slope[i];
      in.temperature_c = temp;
      in.moisture = moisture;
      in.salinity = salinity;
      in.near_water = near_water;
      in.ocean = world.water_kind[i] == 1;
      in.lake = world.water_kind[i] == 2;
      const auto bw = classify_biome(in);
      const auto mw = classify_material(in, bw);
      for (int b = 0; b < kTerrainBiomeCount; ++b)
        world.biome_weights[i * kTerrainBiomeCount + b] = bw[b];
      for (int m = 0; m < kSurfaceMaterialCount; ++m)
        world.material_weights[i * kSurfaceMaterialCount + m] =
            mw[m];
      float density = 0.0f;
      for (int b = 0; b < kTerrainBiomeCount; ++b)
        density += bw[b] * biome_vegetation_density(
                               static_cast<TerrainBiome>(b));
      density *= 1.0f - smoothstep(0.55f, 1.0f, world.slope[i]);
      if (world.river[i]) density *= 0.25f;
      world.vegetation_density[i] = std::clamp(density, 0.0f, 1.0f);
    }

  // -- Stats ------------------------------------------------
  TerrainStats& st = world.stats;
  st.biome_fraction.fill(0.0f);
  st.min_height_m = *std::min_element(world.heights.begin(),
                                      world.heights.end());
  st.max_height_m = *std::max_element(world.heights.begin(),
                                      world.heights.end());
  double land_sum = 0.0;
  std::size_t land = 0, ocean = 0, lake = 0;
  float peak = -std::numeric_limits<float>::infinity();
  for (std::int32_t iz = 0; iz < nz; ++iz)
    for (std::int32_t ix = 0; ix < nx; ++ix) {
      const std::size_t i = world.index(ix, iz);
      if (world.water_kind[i] == 1) ++ocean;
      else if (world.water_kind[i] == 2) ++lake;
      else {
        ++land;
        land_sum += world.heights[i];
      }
      if (world.heights[i] > peak) {
        peak = world.heights[i];
        st.peak_ix = ix;
        st.peak_iz = iz;
      }
      if (world.river[i]) ++st.river_cells;
      for (int b = 0; b < kTerrainBiomeCount; ++b)
        st.biome_fraction[b] +=
            world.biome_weights[i * kTerrainBiomeCount + b];
    }
  const float inv_n = 1.0f / static_cast<float>(n);
  st.land_fraction = land * inv_n;
  st.ocean_fraction = ocean * inv_n;
  st.lake_fraction = lake * inv_n;
  st.mean_land_height_m =
      land ? static_cast<float>(land_sum / land) : 0.0f;
  st.river_length_m = st.river_cells * cell;
  for (float& f : st.biome_fraction) f *= inv_n;
  return world;
}

}  // namespace wf::world
