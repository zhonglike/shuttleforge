#pragma once

// Shuttleforge editor step 18 (sixty-eighth cut,
// 2026-12-26): advanced terrain-editing panel, data
// layer. Erosion parameters (droplet iterations and
// lifetime, rain, evaporation, sediment capacity,
// deposition / erosion rates, inertia, brush radius,
// seed), river paths (source / mouth elevation,
// straight distance versus authored length and
// meander factor, width / depth / flow with a derived
// flow velocity) and biome bands (elevation band,
// moisture and temperature ranges, blend width) are
// authored data only. Every field is range-checked
// and cross-field contradictions are refused by name
// (a river flowing uphill, a meander factor that does
// not match length over straight distance, flow
// velocity over the cap, erosion plus deposition
// over unity, a brush wider than the heightmap, a
// droplet that evaporates before its lifetime ends,
// overlapping or unsorted biome elevation bands, an
// ocean band above sea level, a beach band that does
// not straddle sea level, snow that is too warm,
// desert that is too wet). Edits are transactional:
// a refused edit leaves the panel untouched.
// Serialisation is deterministic (fixed field order,
// exact float round-trip) and deserialise is strict
// and transactional.
//
// Caliber, in plain fields: applied=false
// everywhere. Nothing here erodes, carves a river or
// paints a biome, touches a heightmap or writes
// files; apply is refused by name. Header-only;
// real-window panel rendering and real terrain
// application NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::terrain68 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealTerrainVerified = false;
inline constexpr std::size_t kMaxRivers = 256;
inline constexpr std::size_t kMaxBiomeBands = 64;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr float kMaxTerrainSizeM = 100000.0f;
inline constexpr int kMinResolution = 33;
inline constexpr int kMaxResolution = 8193;
inline constexpr float kMinElevationM = -500.0f;
inline constexpr float kMaxElevationM = 9000.0f;
inline constexpr float kMinCellSizeM = 0.01f;
inline constexpr float kMaxCellSizeM = 1000.0f;
inline constexpr int kMaxErosionIterations = 1000000;
inline constexpr int kMaxDropletLifetime = 10000;
inline constexpr std::uint64_t kMaxDropletOperations =
    500000000ull;
inline constexpr int kMaxBrushRadiusCells = 64;
inline constexpr float kMaxRiverVelocityMps = 12.0f;
inline constexpr float kMeanderTolerance = 0.05f;

enum class BiomeKind {
  Ocean, Beach, Grassland, Forest,
  Desert, Wetland, Mountain, Snow
};

inline const char* biome_kind_name(BiomeKind kind) {
  switch (kind) {
    case BiomeKind::Ocean: return "ocean";
    case BiomeKind::Beach: return "beach";
    case BiomeKind::Grassland: return "grassland";
    case BiomeKind::Forest: return "forest";
    case BiomeKind::Desert: return "desert";
    case BiomeKind::Wetland: return "wetland";
    case BiomeKind::Mountain: return "mountain";
    case BiomeKind::Snow: return "snow";
  }
  return "unknown";
}

struct TerrainSettings {
  float terrain_size_m = 1024.0f;
  // Heightmap samples per edge; (resolution - 1)
  // must be a power of two so cells tile evenly.
  int heightmap_resolution = 1025;
  float min_elevation_m = -50.0f;
  float max_elevation_m = 500.0f;
  float sea_level_m = 0.0f;
  bool operator==(const TerrainSettings& o) const {
    return terrain_size_m == o.terrain_size_m &&
           heightmap_resolution == o.heightmap_resolution &&
           min_elevation_m == o.min_elevation_m &&
           max_elevation_m == o.max_elevation_m &&
           sea_level_m == o.sea_level_m;
  }
};

inline float cell_size_m(const TerrainSettings& settings) {
  if (settings.heightmap_resolution <= 1) return 0.0f;
  return settings.terrain_size_m /
         static_cast<float>(settings.heightmap_resolution - 1);
}

struct ErosionSettings {
  bool enabled = true;
  int iterations = 50000;
  int droplet_lifetime_steps = 30;
  float rain_amount = 1.0f;
  // Fraction of droplet water lost per step, [0, 1).
  float evaporation_rate = 0.01f;
  float sediment_capacity = 4.0f;
  float deposition_rate = 0.3f;
  float erosion_rate = 0.3f;
  float inertia = 0.05f;
  float min_slope = 0.01f;
  float gravity_mps2 = 9.81f;
  int brush_radius_cells = 3;
  std::uint64_t seed = 1;
  bool operator==(const ErosionSettings& o) const {
    return enabled == o.enabled &&
           iterations == o.iterations &&
           droplet_lifetime_steps == o.droplet_lifetime_steps &&
           rain_amount == o.rain_amount &&
           evaporation_rate == o.evaporation_rate &&
           sediment_capacity == o.sediment_capacity &&
           deposition_rate == o.deposition_rate &&
           erosion_rate == o.erosion_rate &&
           inertia == o.inertia && min_slope == o.min_slope &&
           gravity_mps2 == o.gravity_mps2 &&
           brush_radius_cells == o.brush_radius_cells &&
           seed == o.seed;
  }
};

inline std::uint64_t droplet_operations(
    const ErosionSettings& erosion) {
  return static_cast<std::uint64_t>(erosion.iterations) *
         static_cast<std::uint64_t>(
             erosion.droplet_lifetime_steps);
}

struct RiverPath {
  std::string id;
  float source_elevation_m = 300.0f;
  float mouth_elevation_m = 10.0f;
  float straight_distance_m = 800.0f;
  float length_m = 1000.0f;
  // length / straight distance, >= 1.
  float meander_factor = 1.25f;
  float width_m = 12.0f;
  float depth_m = 3.0f;
  float flow_rate_m3s = 40.0f;
  int point_count = 64;
  bool operator==(const RiverPath& o) const {
    return id == o.id &&
           source_elevation_m == o.source_elevation_m &&
           mouth_elevation_m == o.mouth_elevation_m &&
           straight_distance_m == o.straight_distance_m &&
           length_m == o.length_m &&
           meander_factor == o.meander_factor &&
           width_m == o.width_m && depth_m == o.depth_m &&
           flow_rate_m3s == o.flow_rate_m3s &&
           point_count == o.point_count;
  }
};

// Mean flow velocity from discharge over the
// rectangular cross-section width * depth.
inline float flow_velocity_mps(const RiverPath& river) {
  const float area = river.width_m * river.depth_m;
  if (area <= 0.0f) return 0.0f;
  return river.flow_rate_m3s / area;
}

struct BiomeBand {
  std::string id;
  BiomeKind kind = BiomeKind::Grassland;
  float min_elevation_m = 0.0f;
  float max_elevation_m = 100.0f;
  float min_moisture = 0.2f;
  float max_moisture = 0.6f;
  float min_temperature_c = 5.0f;
  float max_temperature_c = 25.0f;
  // Elevation blend into the neighbouring band.
  float blend_width_m = 10.0f;
  bool operator==(const BiomeBand& o) const {
    return id == o.id && kind == o.kind &&
           min_elevation_m == o.min_elevation_m &&
           max_elevation_m == o.max_elevation_m &&
           min_moisture == o.min_moisture &&
           max_moisture == o.max_moisture &&
           min_temperature_c == o.min_temperature_c &&
           max_temperature_c == o.max_temperature_c &&
           blend_width_m == o.blend_width_m;
  }
};

struct TerrainPanel {
  TerrainSettings settings;
  ErosionSettings erosion;
  std::vector<RiverPath> rivers;
  std::vector<BiomeBand> biomes;
  // Plain caliber: authoring data only, never
  // applied to a heightmap by this layer.
  bool applied = false;
  const RiverPath* find_river(const std::string& id) const {
    for (const RiverPath& entry : rivers)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  const BiomeBand* find_biome(const std::string& id) const {
    for (const BiomeBand& entry : biomes)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  bool operator==(const TerrainPanel& o) const {
    return settings == o.settings && erosion == o.erosion &&
           rivers == o.rivers && biomes == o.biomes &&
           applied == o.applied;
  }
};

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline std::string fmt(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%g",
                static_cast<double>(value));
  return buf;
}
inline std::string range_error(const std::string& where,
                               const char* name, float value,
                               float lo, float hi,
                               bool exclusive_lo = false) {
  const bool bad =
      !std::isfinite(value) ||
      (exclusive_lo ? value <= lo : value < lo) || value > hi;
  if (!bad) return "";
  return std::string("TerrainFieldOutOfRange:") + where + ":" +
         name + "=" + fmt(value) + ":range=" + fmt(lo) + ".." +
         fmt(hi) + (exclusive_lo ? ":exclusive_low=true" : "");
}
}  // namespace detail

inline std::string validate_settings(
    const TerrainSettings& settings) {
  const std::string where = "settings";
  std::string err;
  if (!(err = detail::range_error(where, "terrain_size_m",
                                  settings.terrain_size_m, 0.0f,
                                  kMaxTerrainSizeM, true))
           .empty())
    return err;
  if (settings.heightmap_resolution < kMinResolution ||
      settings.heightmap_resolution > kMaxResolution)
    return "TerrainFieldOutOfRange:settings"
           ":heightmap_resolution=" +
           std::to_string(settings.heightmap_resolution) +
           ":range=" + std::to_string(kMinResolution) + ".." +
           std::to_string(kMaxResolution);
  const int cells = settings.heightmap_resolution - 1;
  if ((cells & (cells - 1)) != 0)
    return "TerrainResolutionNotPowerOfTwoPlusOne:settings"
           ":heightmap_resolution=" +
           std::to_string(settings.heightmap_resolution) +
           ":expected=cells_power_of_two";
  if (!(err = detail::range_error(where, "min_elevation_m",
                                  settings.min_elevation_m,
                                  kMinElevationM, kMaxElevationM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "max_elevation_m",
                                  settings.max_elevation_m,
                                  kMinElevationM, kMaxElevationM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "sea_level_m",
                                  settings.sea_level_m,
                                  kMinElevationM, kMaxElevationM))
           .empty())
    return err;
  if (settings.min_elevation_m >= settings.max_elevation_m)
    return "TerrainElevationRangeInverted:settings"
           ":min_elevation_m=" +
           detail::fmt(settings.min_elevation_m) +
           ":max_elevation_m=" +
           detail::fmt(settings.max_elevation_m);
  if (settings.sea_level_m < settings.min_elevation_m ||
      settings.sea_level_m > settings.max_elevation_m)
    return "TerrainSeaLevelOutsideElevationRange:settings"
           ":sea_level_m=" + detail::fmt(settings.sea_level_m) +
           ":min_elevation_m=" +
           detail::fmt(settings.min_elevation_m) +
           ":max_elevation_m=" +
           detail::fmt(settings.max_elevation_m);
  const float cell = cell_size_m(settings);
  if (cell < kMinCellSizeM)
    return "TerrainCellTooSmall:settings:cell_size_m=" +
           detail::fmt(cell) + ":min_cell_size_m=" +
           detail::fmt(kMinCellSizeM);
  if (cell > kMaxCellSizeM)
    return "TerrainCellTooLarge:settings:cell_size_m=" +
           detail::fmt(cell) + ":max_cell_size_m=" +
           detail::fmt(kMaxCellSizeM);
  return "";
}

inline std::string validate_erosion(
    const TerrainSettings& settings,
    const ErosionSettings& erosion) {
  const std::string where = "erosion";
  if (erosion.iterations < 1 ||
      erosion.iterations > kMaxErosionIterations)
    return "TerrainFieldOutOfRange:erosion:iterations=" +
           std::to_string(erosion.iterations) + ":range=1.." +
           std::to_string(kMaxErosionIterations);
  if (erosion.droplet_lifetime_steps < 1 ||
      erosion.droplet_lifetime_steps > kMaxDropletLifetime)
    return "TerrainFieldOutOfRange:erosion"
           ":droplet_lifetime_steps=" +
           std::to_string(erosion.droplet_lifetime_steps) +
           ":range=1.." + std::to_string(kMaxDropletLifetime);
  std::string err;
  if (!(err = detail::range_error(where, "rain_amount",
                                  erosion.rain_amount, 0.0f,
                                  100.0f, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "evaporation_rate",
                                  erosion.evaporation_rate, 0.0f,
                                  0.99f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "sediment_capacity",
                                  erosion.sediment_capacity, 0.0f,
                                  1000.0f, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "deposition_rate",
                                  erosion.deposition_rate, 0.0f,
                                  1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "erosion_rate",
                                  erosion.erosion_rate, 0.0f,
                                  1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "inertia",
                                  erosion.inertia, 0.0f, 1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "min_slope",
                                  erosion.min_slope, 0.0f, 10.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "gravity_mps2",
                                  erosion.gravity_mps2, 0.0f,
                                  100.0f, true))
           .empty())
    return err;
  if (erosion.brush_radius_cells < 0 ||
      erosion.brush_radius_cells > kMaxBrushRadiusCells)
    return "TerrainFieldOutOfRange:erosion"
           ":brush_radius_cells=" +
           std::to_string(erosion.brush_radius_cells) +
           ":range=0.." + std::to_string(kMaxBrushRadiusCells);
  if (erosion.seed < 1)
    return "TerrainErosionSeedInvalid:erosion:seed=" +
           std::to_string(erosion.seed) + ":expected>=1";
  if (erosion.erosion_rate + erosion.deposition_rate > 1.0f)
    return "TerrainErosionDepositionOverUnity:erosion"
           ":erosion_rate=" + detail::fmt(erosion.erosion_rate) +
           ":deposition_rate=" +
           detail::fmt(erosion.deposition_rate) +
           ":expected=sum<=1";
  if (2 * erosion.brush_radius_cells + 1 >
      settings.heightmap_resolution)
    return "TerrainBrushWiderThanHeightmap:erosion"
           ":brush_radius_cells=" +
           std::to_string(erosion.brush_radius_cells) +
           ":heightmap_resolution=" +
           std::to_string(settings.heightmap_resolution);
  if (erosion.evaporation_rate *
          static_cast<float>(erosion.droplet_lifetime_steps) >=
      1.0f)
    return "TerrainDropletEvaporatesBeforeLifetime:erosion"
           ":evaporation_rate=" +
           detail::fmt(erosion.evaporation_rate) +
           ":droplet_lifetime_steps=" +
           std::to_string(erosion.droplet_lifetime_steps);
  if (droplet_operations(erosion) > kMaxDropletOperations)
    return "TerrainDropletBudgetOverCap:erosion"
           ":droplet_operations=" +
           std::to_string(droplet_operations(erosion)) +
           ":cap=" + std::to_string(kMaxDropletOperations) +
           ":truncated=false";
  return "";
}

inline std::string validate_river(const RiverPath& river) {
  if (!detail::valid_id(river.id))
    return "TerrainRiverIdInvalid:id=" + river.id;
  const std::string where = "id=" + river.id;
  std::string err;
  if (!(err = detail::range_error(where, "source_elevation_m",
                                  river.source_elevation_m,
                                  kMinElevationM, kMaxElevationM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "mouth_elevation_m",
                                  river.mouth_elevation_m,
                                  kMinElevationM, kMaxElevationM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "straight_distance_m",
                                  river.straight_distance_m, 0.0f,
                                  kMaxTerrainSizeM, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "length_m",
                                  river.length_m, 0.0f,
                                  2.0f * kMaxTerrainSizeM, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "meander_factor",
                                  river.meander_factor, 1.0f,
                                  5.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "width_m",
                                  river.width_m, 0.0f, 1000.0f,
                                  true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "depth_m",
                                  river.depth_m, 0.0f, 100.0f,
                                  true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "flow_rate_m3s",
                                  river.flow_rate_m3s, 0.0f,
                                  100000.0f))
           .empty())
    return err;
  if (river.point_count < 2 || river.point_count > 100000)
    return "TerrainFieldOutOfRange:" + where + ":point_count=" +
           std::to_string(river.point_count) +
           ":range=2..100000";
  if (river.mouth_elevation_m >= river.source_elevation_m)
    return "TerrainRiverFlowsUphill:" + where +
           ":source_elevation_m=" +
           detail::fmt(river.source_elevation_m) +
           ":mouth_elevation_m=" +
           detail::fmt(river.mouth_elevation_m);
  if (river.length_m < river.straight_distance_m)
    return "TerrainRiverShorterThanStraight:" + where +
           ":length_m=" + detail::fmt(river.length_m) +
           ":straight_distance_m=" +
           detail::fmt(river.straight_distance_m);
  const float ratio =
      river.length_m / river.straight_distance_m;
  if (std::fabs(ratio - river.meander_factor) >
      kMeanderTolerance)
    return "TerrainRiverMeanderMismatch:" + where +
           ":meander_factor=" +
           detail::fmt(river.meander_factor) +
           ":length_over_straight=" + detail::fmt(ratio) +
           ":tolerance=" + detail::fmt(kMeanderTolerance);
  if (river.width_m < river.depth_m)
    return "TerrainRiverNarrowerThanDeep:" + where +
           ":width_m=" + detail::fmt(river.width_m) +
           ":depth_m=" + detail::fmt(river.depth_m);
  if (flow_velocity_mps(river) > kMaxRiverVelocityMps)
    return "TerrainRiverVelocityOverCap:" + where +
           ":flow_velocity_mps=" +
           detail::fmt(flow_velocity_mps(river)) + ":cap_mps=" +
           detail::fmt(kMaxRiverVelocityMps);
  const float segment =
      river.length_m /
      static_cast<float>(river.point_count - 1);
  if (segment < 0.1f)
    return "TerrainRiverPointsTooDense:" + where +
           ":segment_length_m=" + detail::fmt(segment) +
           ":min_segment_length_m=0.1";
  return "";
}

inline std::string validate_biome(const BiomeBand& band) {
  if (!detail::valid_id(band.id))
    return "TerrainBiomeIdInvalid:id=" + band.id;
  const std::string where = "id=" + band.id;
  std::string err;
  if (!(err = detail::range_error(where, "min_elevation_m",
                                  band.min_elevation_m,
                                  kMinElevationM, kMaxElevationM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "max_elevation_m",
                                  band.max_elevation_m,
                                  kMinElevationM, kMaxElevationM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "min_moisture",
                                  band.min_moisture, 0.0f, 1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "max_moisture",
                                  band.max_moisture, 0.0f, 1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "min_temperature_c",
                                  band.min_temperature_c, -60.0f,
                                  60.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "max_temperature_c",
                                  band.max_temperature_c, -60.0f,
                                  60.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "blend_width_m",
                                  band.blend_width_m, 0.0f,
                                  1000.0f))
           .empty())
    return err;
  if (band.min_elevation_m >= band.max_elevation_m)
    return "TerrainBiomeElevationBandInverted:" + where +
           ":min_elevation_m=" +
           detail::fmt(band.min_elevation_m) +
           ":max_elevation_m=" +
           detail::fmt(band.max_elevation_m);
  if (band.min_moisture > band.max_moisture)
    return "TerrainBiomeMoistureRangeInverted:" + where +
           ":min_moisture=" + detail::fmt(band.min_moisture) +
           ":max_moisture=" + detail::fmt(band.max_moisture);
  if (band.min_temperature_c > band.max_temperature_c)
    return "TerrainBiomeTemperatureRangeInverted:" + where +
           ":min_temperature_c=" +
           detail::fmt(band.min_temperature_c) +
           ":max_temperature_c=" +
           detail::fmt(band.max_temperature_c);
  if (band.blend_width_m >=
      band.max_elevation_m - band.min_elevation_m)
    return "TerrainBiomeBlendOverBand:" + where +
           ":blend_width_m=" + detail::fmt(band.blend_width_m) +
           ":band_height_m=" +
           detail::fmt(band.max_elevation_m -
                       band.min_elevation_m);
  if (band.kind == BiomeKind::Snow &&
      band.max_temperature_c > 5.0f)
    return "TerrainBiomeSnowTooWarm:" + where +
           ":max_temperature_c=" +
           detail::fmt(band.max_temperature_c) + ":cap_c=5";
  if (band.kind == BiomeKind::Desert &&
      band.max_moisture > 0.35f)
    return "TerrainBiomeDesertTooWet:" + where +
           ":max_moisture=" + detail::fmt(band.max_moisture) +
           ":cap=0.35";
  if (band.kind == BiomeKind::Wetland &&
      band.min_moisture < 0.5f)
    return "TerrainBiomeWetlandTooDry:" + where +
           ":min_moisture=" + detail::fmt(band.min_moisture) +
           ":floor=0.5";
  return "";
}

// Whole-panel validation: settings, erosion against
// the heightmap, every river and biome band,
// duplicate ids, rivers inside the elevation range,
// biome bands authored in strictly increasing,
// non-overlapping elevation order inside the terrain
// elevation range, ocean / beach bands against sea
// level.
inline std::string validate_panel(const TerrainPanel& panel) {
  if (panel.applied)
    return "TerrainAppliedInDataLayer:applied=true"
           ":expected=false";
  std::string err = validate_settings(panel.settings);
  if (!err.empty()) return err;
  err = validate_erosion(panel.settings, panel.erosion);
  if (!err.empty()) return err;
  if (panel.rivers.size() > kMaxRivers)
    return "TerrainRiverCountInvalid:count=" +
           std::to_string(panel.rivers.size()) + ":max=" +
           std::to_string(kMaxRivers);
  if (panel.biomes.size() > kMaxBiomeBands)
    return "TerrainBiomeCountInvalid:count=" +
           std::to_string(panel.biomes.size()) + ":max=" +
           std::to_string(kMaxBiomeBands);
  for (std::size_t i = 0; i < panel.rivers.size(); ++i) {
    const RiverPath& river = panel.rivers[i];
    err = validate_river(river);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.rivers.size(); ++j)
      if (panel.rivers[j].id == river.id)
        return "TerrainRiverIdDuplicate:id=" + river.id;
    if (river.source_elevation_m >
        panel.settings.max_elevation_m)
      return "TerrainRiverSourceAboveTerrain:id=" + river.id +
             ":source_elevation_m=" +
             detail::fmt(river.source_elevation_m) +
             ":max_elevation_m=" +
             detail::fmt(panel.settings.max_elevation_m);
    if (river.mouth_elevation_m <
        panel.settings.min_elevation_m)
      return "TerrainRiverMouthBelowTerrain:id=" + river.id +
             ":mouth_elevation_m=" +
             detail::fmt(river.mouth_elevation_m) +
             ":min_elevation_m=" +
             detail::fmt(panel.settings.min_elevation_m);
  }
  for (std::size_t i = 0; i < panel.biomes.size(); ++i) {
    const BiomeBand& band = panel.biomes[i];
    err = validate_biome(band);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.biomes.size(); ++j)
      if (panel.biomes[j].id == band.id)
        return "TerrainBiomeIdDuplicate:id=" + band.id;
    if (band.min_elevation_m <
            panel.settings.min_elevation_m ||
        band.max_elevation_m >
            panel.settings.max_elevation_m)
      return "TerrainBiomeOutsideElevationRange:id=" + band.id +
             ":min_elevation_m=" +
             detail::fmt(band.min_elevation_m) +
             ":max_elevation_m=" +
             detail::fmt(band.max_elevation_m) +
             ":terrain_min_elevation_m=" +
             detail::fmt(panel.settings.min_elevation_m) +
             ":terrain_max_elevation_m=" +
             detail::fmt(panel.settings.max_elevation_m);
    if (band.kind == BiomeKind::Ocean &&
        band.max_elevation_m > panel.settings.sea_level_m)
      return "TerrainBiomeOceanAboveSeaLevel:id=" + band.id +
             ":max_elevation_m=" +
             detail::fmt(band.max_elevation_m) +
             ":sea_level_m=" +
             detail::fmt(panel.settings.sea_level_m);
    if (band.kind == BiomeKind::Beach &&
        (band.min_elevation_m > panel.settings.sea_level_m ||
         band.max_elevation_m < panel.settings.sea_level_m))
      return "TerrainBiomeBeachOffSeaLevel:id=" + band.id +
             ":min_elevation_m=" +
             detail::fmt(band.min_elevation_m) +
             ":max_elevation_m=" +
             detail::fmt(band.max_elevation_m) +
             ":sea_level_m=" +
             detail::fmt(panel.settings.sea_level_m);
    if (i > 0) {
      const BiomeBand& prev = panel.biomes[i - 1];
      if (band.min_elevation_m <= prev.min_elevation_m)
        return "TerrainBiomeBandsNotSorted:id=" + band.id +
               ":min_elevation_m=" +
               detail::fmt(band.min_elevation_m) +
               ":prev_id=" + prev.id +
               ":prev_min_elevation_m=" +
               detail::fmt(prev.min_elevation_m);
      if (band.min_elevation_m < prev.max_elevation_m)
        return "TerrainBiomeElevationBandOverlap:id=" + band.id +
               ":min_elevation_m=" +
               detail::fmt(band.min_elevation_m) +
               ":prev_id=" + prev.id +
               ":prev_max_elevation_m=" +
               detail::fmt(prev.max_elevation_m);
    }
  }
  return "";
}

// Biome band whose elevation range contains the
// elevation, or nullptr in a band gap or for a
// non-finite elevation. Pure lookup; blend width is
// authoring data and is not applied here.
inline const BiomeBand* classify_biome(
    const TerrainPanel& panel, float elevation_m) {
  if (!std::isfinite(elevation_m)) return nullptr;
  for (const BiomeBand& band : panel.biomes)
    if (elevation_m >= band.min_elevation_m &&
        elevation_m < band.max_elevation_m)
      return &band;
  return nullptr;
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_settings(TerrainPanel* panel,
                                const TerrainSettings& s) {
  TerrainPanel next = *panel;
  next.settings = s;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_erosion(TerrainPanel* panel,
                               const ErosionSettings& e) {
  TerrainPanel next = *panel;
  next.erosion = e;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_river(TerrainPanel* panel,
                             const RiverPath& river) {
  TerrainPanel next = *panel;
  next.rivers.push_back(river);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_river(TerrainPanel* panel,
                                const RiverPath& river) {
  TerrainPanel next = *panel;
  bool found = false;
  for (RiverPath& entry : next.rivers)
    if (entry.id == river.id) {
      entry = river;
      found = true;
    }
  if (!found) return "TerrainRiverUnknown:id=" + river.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_river(TerrainPanel* panel,
                                const std::string& id) {
  if (panel->find_river(id) == nullptr)
    return "TerrainRiverUnknown:id=" + id;
  TerrainPanel next = *panel;
  std::vector<RiverPath> kept;
  for (const RiverPath& entry : next.rivers)
    if (entry.id != id) kept.push_back(entry);
  next.rivers = kept;
  *panel = next;
  return "";
}
inline std::string add_biome(TerrainPanel* panel,
                             const BiomeBand& band) {
  TerrainPanel next = *panel;
  next.biomes.push_back(band);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_biome(TerrainPanel* panel,
                                const BiomeBand& band) {
  TerrainPanel next = *panel;
  bool found = false;
  for (BiomeBand& entry : next.biomes)
    if (entry.id == band.id) {
      entry = band;
      found = true;
    }
  if (!found) return "TerrainBiomeUnknown:id=" + band.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_biome(TerrainPanel* panel,
                                const std::string& id) {
  if (panel->find_biome(id) == nullptr)
    return "TerrainBiomeUnknown:id=" + id;
  TerrainPanel next = *panel;
  std::vector<BiomeBand> kept;
  for (const BiomeBand& entry : next.biomes)
    if (entry.id != id) kept.push_back(entry);
  next.biomes = kept;
  *panel = next;
  return "";
}

struct TerrainReport {
  std::string error;
  std::size_t river_count = 0;
  std::size_t biome_count = 0;
  float total_river_length_m = 0.0f;
  float max_flow_velocity_mps = 0.0f;
  float biome_elevation_coverage_m = 0.0f;
  float cell_size_m = 0.0f;
  float elevation_span_m = 0.0f;
  std::uint64_t droplet_operations = 0;
  // Report only: nothing is applied.
  bool applied = false;
  bool ok() const { return error.empty(); }
};

inline TerrainReport report_terrain(
    const TerrainPanel& panel) {
  TerrainReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.river_count = panel.rivers.size();
  report.biome_count = panel.biomes.size();
  for (const RiverPath& river : panel.rivers) {
    report.total_river_length_m += river.length_m;
    const float velocity = flow_velocity_mps(river);
    if (velocity > report.max_flow_velocity_mps)
      report.max_flow_velocity_mps = velocity;
  }
  for (const BiomeBand& band : panel.biomes)
    report.biome_elevation_coverage_m +=
        band.max_elevation_m - band.min_elevation_m;
  report.cell_size_m = cell_size_m(panel.settings);
  report.elevation_span_m = panel.settings.max_elevation_m -
                            panel.settings.min_elevation_m;
  report.droplet_operations = droplet_operations(panel.erosion);
  return report;
}

// Applying erosion / rivers / biomes to a real
// heightmap is outside the data layer and is
// refused by name.
inline std::string apply(const TerrainPanel& panel) {
  return "TerrainApplyRefused:applied=" +
         std::string(panel.applied ? "true" : "false") +
         ":rivers=" + std::to_string(panel.rivers.size()) +
         ":biomes=" + std::to_string(panel.biomes.size()) +
         ":iterations=" +
         std::to_string(panel.erosion.iterations) +
         ":real_terrain=NOT_VERIFIED";
}

inline std::string describe_panel(const TerrainPanel& panel) {
  return "TerrainPanel rivers=" +
         std::to_string(panel.rivers.size()) + " biomes=" +
         std::to_string(panel.biomes.size()) +
         " terrain_size_m=" +
         detail::fmt(panel.settings.terrain_size_m) +
         " heightmap_resolution=" +
         std::to_string(panel.settings.heightmap_resolution) +
         " iterations=" +
         std::to_string(panel.erosion.iterations) +
         " applied=false"
         " real_window=NOT_VERIFIED"
         " real_terrain=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, fields in fixed order, strings
// percent-escaped (empty string is "~", a literal
// '~' escapes to %7E), floats with %.9g so a float
// round-trips exactly. Same panel always serializes
// to the same bytes; deserialize is strict about
// structure and transactional on the target panel.

namespace detail {
inline std::string escape(const std::string& value) {
  if (value.empty()) return "~";
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : value) {
    const bool plain = (c >= 'a' && c <= 'z') ||
                       (c >= 'A' && c <= 'Z') ||
                       (c >= '0' && c <= '9') || c == '_' ||
                       c == '-' || c == '.';
    if (plain) {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 0x0f];
    }
  }
  return out;
}
inline bool unescape(const std::string& value,
                     std::string* out) {
  if (value == "~") {
    *out = "";
    return true;
  }
  std::string result;
  for (std::size_t i = 0; i < value.size(); ++i) {
    if (value[i] != '%') {
      result += value[i];
      continue;
    }
    if (i + 2 >= value.size()) return false;
    const auto digit = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    const int hi = digit(value[i + 1]);
    const int lo = digit(value[i + 2]);
    if (hi < 0 || lo < 0) return false;
    result += static_cast<char>(hi * 16 + lo);
    i += 2;
  }
  *out = result;
  return true;
}
inline std::vector<std::string> split_lines(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t end = text.find('\n', start);
    if (end == std::string::npos) {
      lines.push_back(text.substr(start));
      break;
    }
    lines.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  while (start <= line.size()) {
    const std::size_t end = line.find(' ', start);
    if (end == std::string::npos) {
      fields.push_back(line.substr(start));
      break;
    }
    fields.push_back(line.substr(start, end - start));
    start = end + 1;
  }
  return fields;
}
inline bool field_value(const std::vector<std::string>& fields,
                        std::size_t index, const char* key,
                        std::string* value) {
  if (index >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[index].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[index].substr(prefix.size());
  return true;
}
inline bool parse_u64(const std::string& text,
                      std::uint64_t* value) {
  if (text.empty() || text.size() > 18) return false;
  std::uint64_t result = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    result = result * 10 + static_cast<std::uint64_t>(c - '0');
  }
  *value = result;
  return true;
}
inline bool parse_i64(const std::string& text,
                      std::int64_t* value) {
  if (text.empty()) return false;
  const bool negative = text[0] == '-';
  std::uint64_t magnitude = 0;
  if (!parse_u64(text.substr(negative ? 1 : 0), &magnitude) ||
      magnitude > 0x7fffffffffffffffull)
    return false;
  *value = negative ? -static_cast<std::int64_t>(magnitude)
                    : static_cast<std::int64_t>(magnitude);
  return true;
}
inline bool parse_f32(const std::string& text, float* value) {
  if (text.empty()) return false;
  errno = 0;
  char* end = nullptr;
  const float parsed = std::strtof(text.c_str(), &end);
  if (errno != 0 || end == text.c_str() ||
      *end != '\0' || !std::isfinite(parsed))
    return false;
  *value = parsed;
  return true;
}
inline std::string fmt_f32(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%.9g",
                static_cast<double>(value == 0.0f ? 0.0f
                                                   : value));
  return buf;
}
inline bool parse_bool(const std::string& text, bool* value) {
  if (text == "0") { *value = false; return true; }
  if (text == "1") { *value = true; return true; }
  return false;
}
inline const char* bool_text(bool value) {
  return value ? "1" : "0";
}
}  // namespace detail

namespace detail {
inline bool biome_kind_from(const std::string& name,
                            BiomeKind* kind) {
  if (name == "ocean") *kind = BiomeKind::Ocean;
  else if (name == "beach") *kind = BiomeKind::Beach;
  else if (name == "grassland") *kind = BiomeKind::Grassland;
  else if (name == "forest") *kind = BiomeKind::Forest;
  else if (name == "desert") *kind = BiomeKind::Desert;
  else if (name == "wetland") *kind = BiomeKind::Wetland;
  else if (name == "mountain") *kind = BiomeKind::Mountain;
  else if (name == "snow") *kind = BiomeKind::Snow;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool applied = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(
    const TerrainPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  const TerrainSettings& s = panel.settings;
  const ErosionSettings& e = panel.erosion;
  std::string& out = result.text;
  out += "terrain68-panel v1\n";
  out += "applied=false\n";
  out += "settings terrain_size_m=" +
         detail::fmt_f32(s.terrain_size_m) +
         " heightmap_resolution=" +
         std::to_string(s.heightmap_resolution) +
         " min_elevation_m=" +
         detail::fmt_f32(s.min_elevation_m) +
         " max_elevation_m=" +
         detail::fmt_f32(s.max_elevation_m) +
         " sea_level_m=" + detail::fmt_f32(s.sea_level_m) +
         "\n";
  out += "erosion enabled=" + std::string(detail::bool_text(e.enabled)) +
         " iterations=" + std::to_string(e.iterations) +
         " droplet_lifetime_steps=" +
         std::to_string(e.droplet_lifetime_steps) +
         " rain_amount=" + detail::fmt_f32(e.rain_amount) +
         " evaporation_rate=" +
         detail::fmt_f32(e.evaporation_rate) +
         " sediment_capacity=" +
         detail::fmt_f32(e.sediment_capacity) +
         " deposition_rate=" +
         detail::fmt_f32(e.deposition_rate) +
         " erosion_rate=" + detail::fmt_f32(e.erosion_rate) +
         " inertia=" + detail::fmt_f32(e.inertia) +
         " min_slope=" + detail::fmt_f32(e.min_slope) +
         " gravity_mps2=" + detail::fmt_f32(e.gravity_mps2) +
         " brush_radius_cells=" +
         std::to_string(e.brush_radius_cells) +
         " seed=" + std::to_string(e.seed) + "\n";
  out += "rivers=" + std::to_string(panel.rivers.size()) + "\n";
  for (const RiverPath& river : panel.rivers)
    out += "river id=" + detail::escape(river.id) +
           " source_elevation_m=" +
           detail::fmt_f32(river.source_elevation_m) +
           " mouth_elevation_m=" +
           detail::fmt_f32(river.mouth_elevation_m) +
           " straight_distance_m=" +
           detail::fmt_f32(river.straight_distance_m) +
           " length_m=" + detail::fmt_f32(river.length_m) +
           " meander_factor=" +
           detail::fmt_f32(river.meander_factor) +
           " width_m=" + detail::fmt_f32(river.width_m) +
           " depth_m=" + detail::fmt_f32(river.depth_m) +
           " flow_rate_m3s=" +
           detail::fmt_f32(river.flow_rate_m3s) +
           " point_count=" + std::to_string(river.point_count) +
           "\n";
  out += "biomes=" + std::to_string(panel.biomes.size()) + "\n";
  for (const BiomeBand& band : panel.biomes)
    out += "biome id=" + detail::escape(band.id) +
           " kind=" + biome_kind_name(band.kind) +
           " min_elevation_m=" +
           detail::fmt_f32(band.min_elevation_m) +
           " max_elevation_m=" +
           detail::fmt_f32(band.max_elevation_m) +
           " min_moisture=" + detail::fmt_f32(band.min_moisture) +
           " max_moisture=" + detail::fmt_f32(band.max_moisture) +
           " min_temperature_c=" +
           detail::fmt_f32(band.min_temperature_c) +
           " max_temperature_c=" +
           detail::fmt_f32(band.max_temperature_c) +
           " blend_width_m=" +
           detail::fmt_f32(band.blend_width_m) + "\n";
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     TerrainPanel* panel) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("TerrainDeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
  const auto next_fields =
      [&lines, &cursor](const char* tag,
                        std::size_t field_count,
                        std::vector<std::string>* fields) {
        if (cursor >= lines.size()) return false;
        *fields = detail::split_fields(lines[cursor]);
        if (fields->size() != field_count + 1 ||
            (*fields)[0] != tag)
          return false;
        ++cursor;
        return true;
      };
  const auto count_line =
      [&lines, &cursor](const char* key, std::size_t cap,
                        std::uint64_t* count) {
        const std::string prefix = std::string(key) + "=";
        if (cursor >= lines.size() ||
            lines[cursor].compare(0, prefix.size(), prefix) !=
                0 ||
            !detail::parse_u64(
                lines[cursor].substr(prefix.size()), count) ||
            *count > cap)
          return false;
        ++cursor;
        return true;
      };
  const auto parse_int_field =
      [](const std::vector<std::string>& fields,
         std::size_t index, const char* key, int* out) {
        std::string value;
        std::int64_t parsed = 0;
        if (!detail::field_value(fields, index, key, &value) ||
            !detail::parse_i64(value, &parsed) ||
            parsed < -2147483648ll || parsed > 2147483647ll)
          return false;
        *out = static_cast<int>(parsed);
        return true;
      };
  const auto parse_float_field =
      [](const std::vector<std::string>& fields,
         std::size_t index, const char* key, float* out) {
        std::string value;
        return detail::field_value(fields, index, key, &value) &&
               detail::parse_f32(value, out);
      };
  if (lines.size() < 2 || lines[0] != "terrain68-panel v1")
    return "TerrainDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "applied=false")
    return "TerrainDeserializeInvalid:line=2:reason="
           "applied_not_false";
  cursor = 2;
  TerrainPanel next;
  std::vector<std::string> fields;
  std::string value;
  std::uint64_t count = 0;
  {
    TerrainSettings& s = next.settings;
    if (!next_fields("settings", 5, &fields) ||
        !parse_float_field(fields, 1, "terrain_size_m",
                           &s.terrain_size_m) ||
        !parse_int_field(fields, 2, "heightmap_resolution",
                         &s.heightmap_resolution) ||
        !parse_float_field(fields, 3, "min_elevation_m",
                           &s.min_elevation_m) ||
        !parse_float_field(fields, 4, "max_elevation_m",
                           &s.max_elevation_m) ||
        !parse_float_field(fields, 5, "sea_level_m",
                           &s.sea_level_m))
      return fail("settings_line");
  }
  {
    ErosionSettings& e = next.erosion;
    if (!next_fields("erosion", 13, &fields) ||
        !detail::field_value(fields, 1, "enabled", &value) ||
        !detail::parse_bool(value, &e.enabled) ||
        !parse_int_field(fields, 2, "iterations",
                         &e.iterations) ||
        !parse_int_field(fields, 3, "droplet_lifetime_steps",
                         &e.droplet_lifetime_steps) ||
        !parse_float_field(fields, 4, "rain_amount",
                           &e.rain_amount) ||
        !parse_float_field(fields, 5, "evaporation_rate",
                           &e.evaporation_rate) ||
        !parse_float_field(fields, 6, "sediment_capacity",
                           &e.sediment_capacity) ||
        !parse_float_field(fields, 7, "deposition_rate",
                           &e.deposition_rate) ||
        !parse_float_field(fields, 8, "erosion_rate",
                           &e.erosion_rate) ||
        !parse_float_field(fields, 9, "inertia", &e.inertia) ||
        !parse_float_field(fields, 10, "min_slope",
                           &e.min_slope) ||
        !parse_float_field(fields, 11, "gravity_mps2",
                           &e.gravity_mps2) ||
        !parse_int_field(fields, 12, "brush_radius_cells",
                         &e.brush_radius_cells) ||
        !detail::field_value(fields, 13, "seed", &value) ||
        !detail::parse_u64(value, &e.seed))
      return fail("erosion_line");
  }
  if (!count_line("rivers", kMaxRivers, &count))
    return fail("rivers_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    RiverPath river;
    if (!next_fields("river", 10, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &river.id) ||
        !parse_float_field(fields, 2, "source_elevation_m",
                           &river.source_elevation_m) ||
        !parse_float_field(fields, 3, "mouth_elevation_m",
                           &river.mouth_elevation_m) ||
        !parse_float_field(fields, 4, "straight_distance_m",
                           &river.straight_distance_m) ||
        !parse_float_field(fields, 5, "length_m",
                           &river.length_m) ||
        !parse_float_field(fields, 6, "meander_factor",
                           &river.meander_factor) ||
        !parse_float_field(fields, 7, "width_m",
                           &river.width_m) ||
        !parse_float_field(fields, 8, "depth_m",
                           &river.depth_m) ||
        !parse_float_field(fields, 9, "flow_rate_m3s",
                           &river.flow_rate_m3s) ||
        !parse_int_field(fields, 10, "point_count",
                         &river.point_count))
      return fail("river_line");
    next.rivers.push_back(river);
  }
  if (!count_line("biomes", kMaxBiomeBands, &count))
    return fail("biomes_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    BiomeBand band;
    if (!next_fields("biome", 9, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &band.id) ||
        !detail::field_value(fields, 2, "kind", &value) ||
        !detail::biome_kind_from(value, &band.kind) ||
        !parse_float_field(fields, 3, "min_elevation_m",
                           &band.min_elevation_m) ||
        !parse_float_field(fields, 4, "max_elevation_m",
                           &band.max_elevation_m) ||
        !parse_float_field(fields, 5, "min_moisture",
                           &band.min_moisture) ||
        !parse_float_field(fields, 6, "max_moisture",
                           &band.max_moisture) ||
        !parse_float_field(fields, 7, "min_temperature_c",
                           &band.min_temperature_c) ||
        !parse_float_field(fields, 8, "max_temperature_c",
                           &band.max_temperature_c) ||
        !parse_float_field(fields, 9, "blend_width_m",
                           &band.blend_width_m))
      return fail("biome_line");
    next.biomes.push_back(band);
  }
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::terrain68
