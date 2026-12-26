// Sixty-eighth cut B group: editor step 18 data
// layers -- advanced terrain panel data (erosion
// parameters with droplet budget, river paths with
// meander / velocity cross-checks, biome elevation
// bands sorted non-overlapping against sea level,
// applied=false), water panel data (surface height,
// flow, wave amplitude / length / speed / steepness
// against dispersion, transparency against opacity
// and absorption, refraction parameters,
// simulated=false), post-processing panel data
// (bloom threshold / intensity / radius, tone-map
// mode / exposure / gamma with the double-gamma
// rule, vignette parameters, presets with one
// active preset, applied=false). Each panel
// serialises deterministically and deserialises
// strictly and transactionally. Own main, single
// TU, header-only. Real-window GUI / real terrain
// application / real water simulation / real
// post-processing NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_editor68.cpp -o ~/.cache/wf68/t68editor
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/editor/editor_postfx68.h"
#include "weftforge/editor/editor_terrain68.h"
#include "weftforge/editor/editor_water68.h"

namespace {
int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool contains(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}
bool near(double a, double b, double eps = 1e-4) {
  return std::fabs(a - b) <= eps;
}
std::string replaced(std::string text, const std::string& from,
                     const std::string& to) {
  const std::size_t at = text.find(from);
  if (at != std::string::npos)
    text.replace(at, from.size(), to);
  return text;
}
const float kNan = std::numeric_limits<float>::quiet_NaN();
const float kInf = std::numeric_limits<float>::infinity();

// ---- Terrain -----------------------------------------------
namespace ter = wf::editor::terrain68;

ter::RiverPath river(const std::string& id) {
  ter::RiverPath entry;
  entry.id = id;
  return entry;
}
ter::BiomeBand biome(const std::string& id, ter::BiomeKind kind,
                     float lo, float hi) {
  ter::BiomeBand entry;
  entry.id = id;
  entry.kind = kind;
  entry.min_elevation_m = lo;
  entry.max_elevation_m = hi;
  return entry;
}
ter::TerrainPanel terrain_panel() {
  ter::TerrainPanel panel;
  panel.rivers.push_back(river("main_river"));
  ter::RiverPath tributary = river("tributary");
  tributary.source_elevation_m = 420.0f;
  tributary.mouth_elevation_m = 120.0f;
  tributary.straight_distance_m = 400.0f;
  tributary.length_m = 440.0f;
  tributary.meander_factor = 1.1f;
  tributary.width_m = 6.0f;
  tributary.depth_m = 2.0f;
  tributary.flow_rate_m3s = 12.0f;
  tributary.point_count = 45;
  panel.rivers.push_back(tributary);
  ter::BiomeBand ocean = biome("ocean", ter::BiomeKind::Ocean,
                               -50.0f, 0.0f);
  ocean.min_moisture = 0.9f;
  ocean.max_moisture = 1.0f;
  ocean.blend_width_m = 5.0f;
  panel.biomes.push_back(ocean);
  panel.biomes.push_back(
      biome("beach", ter::BiomeKind::Beach, 0.0f, 8.0f));
  panel.biomes.back().blend_width_m = 2.0f;
  panel.biomes.push_back(biome("grassland",
                               ter::BiomeKind::Grassland,
                               8.0f, 200.0f));
  ter::BiomeBand snow = biome("snow", ter::BiomeKind::Snow,
                              350.0f, 450.0f);
  snow.min_temperature_c = -20.0f;
  snow.max_temperature_c = 0.0f;
  panel.biomes.push_back(snow);
  return panel;
}

void test_terrain_field_validation() {
  check(!ter::kRealWindowVerified &&
            !ter::kRealTerrainVerified,
        "terrain caliber flags false");
  check(ter::validate_settings(ter::TerrainSettings{}).empty(),
        "default terrain settings valid");
  check(near(ter::cell_size_m(ter::TerrainSettings{}), 1.0),
        "default cell size one metre");
  {
    ter::TerrainSettings s;
    s.terrain_size_m = 0.0f;
    check(contains(ter::validate_settings(s),
                   "TerrainFieldOutOfRange:settings"
                   ":terrain_size_m"),
          "zero terrain size named");
    s = ter::TerrainSettings{};
    s.terrain_size_m = kNan;
    check(contains(ter::validate_settings(s),
                   "terrain_size_m"),
          "nan terrain size named");
    s = ter::TerrainSettings{};
    s.heightmap_resolution = 1000;
    check(contains(ter::validate_settings(s),
                   "TerrainResolutionNotPowerOfTwoPlusOne"),
          "non power of two resolution named");
    s = ter::TerrainSettings{};
    s.heightmap_resolution = 17;
    check(contains(ter::validate_settings(s),
                   "heightmap_resolution"),
          "tiny resolution named");
    s = ter::TerrainSettings{};
    s.min_elevation_m = 600.0f;
    check(contains(ter::validate_settings(s),
                   "TerrainElevationRangeInverted"),
          "inverted elevation range named");
    s = ter::TerrainSettings{};
    s.sea_level_m = 600.0f;
    check(contains(ter::validate_settings(s),
                   "TerrainSeaLevelOutsideElevationRange"),
          "sea level outside range named");
    s = ter::TerrainSettings{};
    s.terrain_size_m = 4.0f;
    check(contains(ter::validate_settings(s),
                   "TerrainCellTooSmall"),
          "cell too small named");
    s = ter::TerrainSettings{};
    s.heightmap_resolution = 33;
    s.terrain_size_m = 100000.0f;
    check(contains(ter::validate_settings(s),
                   "TerrainCellTooLarge"),
          "cell too large named");
  }
  check(ter::validate_erosion(ter::TerrainSettings{},
                              ter::ErosionSettings{})
            .empty(),
        "default erosion valid");
  check(ter::droplet_operations(ter::ErosionSettings{}) ==
            1500000ull,
        "droplet operations product");
  {
    const ter::TerrainSettings s;
    ter::ErosionSettings e;
    e.iterations = 0;
    check(contains(ter::validate_erosion(s, e), "iterations"),
          "zero iterations named");
    e = ter::ErosionSettings{};
    e.droplet_lifetime_steps = 0;
    check(contains(ter::validate_erosion(s, e),
                   "droplet_lifetime_steps"),
          "zero lifetime named");
    e = ter::ErosionSettings{};
    e.rain_amount = -1.0f;
    check(contains(ter::validate_erosion(s, e), "rain_amount"),
          "negative rain named");
    e = ter::ErosionSettings{};
    e.evaporation_rate = 1.0f;
    check(contains(ter::validate_erosion(s, e),
                   "evaporation_rate"),
          "full evaporation named");
    e = ter::ErosionSettings{};
    e.sediment_capacity = kInf;
    check(contains(ter::validate_erosion(s, e),
                   "sediment_capacity"),
          "infinite sediment capacity named");
    e = ter::ErosionSettings{};
    e.erosion_rate = 0.8f;
    e.deposition_rate = 0.5f;
    check(contains(ter::validate_erosion(s, e),
                   "TerrainErosionDepositionOverUnity"),
          "erosion plus deposition over unity named");
    e = ter::ErosionSettings{};
    e.inertia = 1.5f;
    check(contains(ter::validate_erosion(s, e), "inertia"),
          "inertia over one named");
    e = ter::ErosionSettings{};
    e.gravity_mps2 = 0.0f;
    check(contains(ter::validate_erosion(s, e), "gravity_mps2"),
          "zero gravity named");
    e = ter::ErosionSettings{};
    e.brush_radius_cells = 65;
    check(contains(ter::validate_erosion(s, e),
                   "brush_radius_cells"),
          "brush radius over cap named");
    e = ter::ErosionSettings{};
    e.seed = 0;
    check(contains(ter::validate_erosion(s, e),
                   "TerrainErosionSeedInvalid"),
          "zero seed named");
    ter::TerrainSettings small;
    small.heightmap_resolution = 33;
    small.terrain_size_m = 32.0f;
    e = ter::ErosionSettings{};
    e.brush_radius_cells = 20;
    check(contains(ter::validate_erosion(small, e),
                   "TerrainBrushWiderThanHeightmap"),
          "brush wider than heightmap named");
    e = ter::ErosionSettings{};
    e.evaporation_rate = 0.05f;
    check(contains(ter::validate_erosion(s, e),
                   "TerrainDropletEvaporatesBeforeLifetime"),
          "droplet evaporates before lifetime named");
    e = ter::ErosionSettings{};
    e.iterations = 1000000;
    e.droplet_lifetime_steps = 1000;
    e.evaporation_rate = 0.0f;
    check(contains(ter::validate_erosion(s, e),
                   "TerrainDropletBudgetOverCap"),
          "droplet budget over cap named");
  }
  check(ter::validate_river(river("r1")).empty(),
        "default river valid");
  check(near(ter::flow_velocity_mps(river("r1")), 40.0 / 36.0),
        "river flow velocity derived");
  {
    ter::RiverPath r = river("bad id!");
    check(contains(ter::validate_river(r),
                   "TerrainRiverIdInvalid"),
          "bad river id named");
    r = river("r1");
    r.mouth_elevation_m = 300.0f;
    check(contains(ter::validate_river(r),
                   "TerrainRiverFlowsUphill"),
          "river flows uphill named");
    r = river("r1");
    r.length_m = 700.0f;
    r.meander_factor = 1.0f;
    check(contains(ter::validate_river(r),
                   "TerrainRiverShorterThanStraight"),
          "river shorter than straight named");
    r = river("r1");
    r.meander_factor = 2.0f;
    check(contains(ter::validate_river(r),
                   "TerrainRiverMeanderMismatch"),
          "meander mismatch named");
    r = river("r1");
    r.width_m = 2.0f;
    r.flow_rate_m3s = 6.0f;
    check(contains(ter::validate_river(r),
                   "TerrainRiverNarrowerThanDeep"),
          "river narrower than deep named");
    r = river("r1");
    r.flow_rate_m3s = 1000.0f;
    check(contains(ter::validate_river(r),
                   "TerrainRiverVelocityOverCap"),
          "river velocity over cap named");
    r = river("r1");
    r.point_count = 100000;
    check(contains(ter::validate_river(r),
                   "TerrainRiverPointsTooDense"),
          "river points too dense named");
    r = river("r1");
    r.point_count = 1;
    check(contains(ter::validate_river(r), "point_count"),
          "river point count named");
    r = river("r1");
    r.width_m = kNan;
    check(contains(ter::validate_river(r), "width_m"),
          "nan river width named");
  }
  check(ter::validate_biome(biome("g", ter::BiomeKind::Grassland,
                                  0.0f, 100.0f))
            .empty(),
        "default biome valid");
  check(std::string(ter::biome_kind_name(ter::BiomeKind::Snow)) ==
            "snow",
        "biome kind name");
  {
    ter::BiomeBand b = biome("g", ter::BiomeKind::Grassland,
                             100.0f, 50.0f);
    check(contains(ter::validate_biome(b),
                   "TerrainBiomeElevationBandInverted"),
          "biome band inverted named");
    b = biome("g", ter::BiomeKind::Grassland, 0.0f, 100.0f);
    b.min_moisture = 0.8f;
    check(contains(ter::validate_biome(b),
                   "TerrainBiomeMoistureRangeInverted"),
          "biome moisture inverted named");
    b = biome("g", ter::BiomeKind::Grassland, 0.0f, 100.0f);
    b.min_temperature_c = 30.0f;
    check(contains(ter::validate_biome(b),
                   "TerrainBiomeTemperatureRangeInverted"),
          "biome temperature inverted named");
    b = biome("g", ter::BiomeKind::Grassland, 0.0f, 20.0f);
    b.blend_width_m = 20.0f;
    check(contains(ter::validate_biome(b),
                   "TerrainBiomeBlendOverBand"),
          "biome blend over band named");
    b = biome("s", ter::BiomeKind::Snow, 350.0f, 500.0f);
    check(contains(ter::validate_biome(b),
                   "TerrainBiomeSnowTooWarm"),
          "snow too warm named");
    b = biome("d", ter::BiomeKind::Desert, 0.0f, 100.0f);
    check(contains(ter::validate_biome(b),
                   "TerrainBiomeDesertTooWet"),
          "desert too wet named");
    b = biome("w", ter::BiomeKind::Wetland, 0.0f, 100.0f);
    check(contains(ter::validate_biome(b),
                   "TerrainBiomeWetlandTooDry"),
          "wetland too dry named");
    b = biome("g", ter::BiomeKind::Grassland, 0.0f, 100.0f);
    b.max_moisture = 1.5f;
    check(contains(ter::validate_biome(b), "max_moisture"),
          "biome moisture over one named");
  }
}

void test_terrain_panel_validation() {
  const ter::TerrainPanel panel = terrain_panel();
  check(ter::validate_panel(panel).empty(),
        "authored terrain panel valid");
  check(!panel.applied, "terrain panel applied false");
  check(panel.find_river("tributary") != nullptr &&
            panel.find_river("nope") == nullptr,
        "find river");
  check(panel.find_biome("snow") != nullptr &&
            panel.find_biome("nope") == nullptr,
        "find biome");
  const ter::BiomeBand* at_sea = ter::classify_biome(panel, 4.0f);
  check(at_sea != nullptr && at_sea->id == "beach",
        "classify beach at four metres");
  check(ter::classify_biome(panel, 250.0f) == nullptr,
        "classify gap is null");
  check(ter::classify_biome(panel, kNan) == nullptr,
        "classify nan is null");
  {
    ter::TerrainPanel bad = panel;
    bad.applied = true;
    check(contains(ter::validate_panel(bad),
                   "TerrainAppliedInDataLayer"),
          "applied in data layer named");
    bad = panel;
    bad.rivers.push_back(river("main_river"));
    check(contains(ter::validate_panel(bad),
                   "TerrainRiverIdDuplicate"),
          "duplicate river id named");
    bad = panel;
    bad.rivers[0].source_elevation_m = 600.0f;
    check(contains(ter::validate_panel(bad),
                   "TerrainRiverSourceAboveTerrain"),
          "river source above terrain named");
    bad = panel;
    bad.rivers[0].mouth_elevation_m = -100.0f;
    check(contains(ter::validate_panel(bad),
                   "TerrainRiverMouthBelowTerrain"),
          "river mouth below terrain named");
    bad = panel;
    bad.biomes.push_back(biome("grassland",
                               ter::BiomeKind::Forest,
                               200.0f, 300.0f));
    check(contains(ter::validate_panel(bad),
                   "TerrainBiomeIdDuplicate"),
          "duplicate biome id named");
    bad = panel;
    bad.biomes[3] = biome("peak", ter::BiomeKind::Mountain,
                          450.0f, 600.0f);
    check(contains(ter::validate_panel(bad),
                   "TerrainBiomeOutsideElevationRange"),
          "biome outside elevation range named");
    bad = panel;
    bad.biomes[0].max_elevation_m = 2.0f;
    bad.biomes[1].min_elevation_m = 2.0f;
    bad.biomes[1].max_elevation_m = 10.0f;
    check(contains(ter::validate_panel(bad),
                   "TerrainBiomeOceanAboveSeaLevel"),
          "ocean above sea level named");
    bad = panel;
    bad.biomes[1].min_elevation_m = 1.0f;
    check(contains(ter::validate_panel(bad),
                   "TerrainBiomeBeachOffSeaLevel"),
          "beach off sea level named");
    bad = panel;
    std::swap(bad.biomes[2], bad.biomes[3]);
    check(contains(ter::validate_panel(bad),
                   "TerrainBiomeBandsNotSorted"),
          "biome bands not sorted named");
    bad = panel;
    bad.biomes[2].max_elevation_m = 400.0f;
    check(contains(ter::validate_panel(bad),
                   "TerrainBiomeElevationBandOverlap"),
          "biome band overlap named");
  }
}

void test_terrain_transactions_report_serialize() {
  ter::TerrainPanel panel = terrain_panel();
  const ter::TerrainPanel before = panel;
  {
    ter::TerrainSettings s = panel.settings;
    s.sea_level_m = 600.0f;
    check(!ter::set_settings(&panel, s).empty() &&
              panel == before,
          "refused set_settings leaves panel untouched");
    s = panel.settings;
    s.terrain_size_m = 2048.0f;
    check(ter::set_settings(&panel, s).empty() &&
              near(ter::cell_size_m(panel.settings), 2.0),
          "set_settings accepted");
    check(ter::set_settings(&panel, before.settings).empty() &&
              panel == before,
          "set_settings restored");
    ter::ErosionSettings e = panel.erosion;
    e.erosion_rate = 0.9f;
    check(contains(ter::set_erosion(&panel, e),
                   "TerrainErosionDepositionOverUnity") &&
              panel == before,
          "refused set_erosion leaves panel untouched");
    e = panel.erosion;
    e.iterations = 60000;
    check(ter::set_erosion(&panel, e).empty() &&
              panel.erosion.iterations == 60000,
          "set_erosion accepted");
    check(ter::set_erosion(&panel, before.erosion).empty(),
          "set_erosion restored");
    check(contains(ter::add_river(&panel, river("main_river")),
                   "TerrainRiverIdDuplicate") &&
              panel == before,
          "refused add_river leaves panel untouched");
    check(ter::add_river(&panel, river("creek")).empty() &&
              panel.rivers.size() == 3,
          "add_river accepted");
    ter::RiverPath creek = river("creek");
    creek.flow_rate_m3s = 50.0f;
    check(ter::update_river(&panel, creek).empty() &&
              near(panel.find_river("creek")->flow_rate_m3s,
                   50.0),
          "update_river accepted");
    check(contains(ter::update_river(&panel, river("ghost")),
                   "TerrainRiverUnknown"),
          "update unknown river named");
    check(ter::remove_river(&panel, "creek").empty() &&
              panel == before,
          "remove_river accepted");
    check(contains(ter::remove_river(&panel, "creek"),
                   "TerrainRiverUnknown"),
          "remove unknown river named");
    check(contains(ter::add_biome(&panel,
                                  biome("low",
                                        ter::BiomeKind::Forest,
                                        -40.0f, -10.0f)),
                   "TerrainBiomeBandsNotSorted") &&
              panel == before,
          "refused add_biome leaves panel untouched");
    check(ter::add_biome(&panel,
                         biome("peak", ter::BiomeKind::Mountain,
                               450.0f, 500.0f))
              .empty() &&
              panel.biomes.size() == 5,
          "add_biome accepted");
    ter::BiomeBand peak = biome("peak",
                                ter::BiomeKind::Mountain,
                                460.0f, 500.0f);
    peak.blend_width_m = 5.0f;
    check(ter::update_biome(&panel, peak).empty() &&
              near(panel.find_biome("peak")->min_elevation_m,
                   460.0),
          "update_biome accepted");
    check(contains(ter::update_biome(
                       &panel,
                       biome("ghost", ter::BiomeKind::Forest,
                             460.0f, 500.0f)),
                   "TerrainBiomeUnknown"),
          "update unknown biome named");
    check(ter::remove_biome(&panel, "peak").empty() &&
              panel == before,
          "remove_biome accepted");
    check(contains(ter::remove_biome(&panel, "peak"),
                   "TerrainBiomeUnknown"),
          "remove unknown biome named");
  }
  const ter::TerrainReport report = ter::report_terrain(panel);
  check(report.ok() && !report.applied, "terrain report ok");
  check(report.river_count == 2 && report.biome_count == 4,
        "terrain report counts");
  check(near(report.total_river_length_m, 1440.0),
        "terrain report river length");
  check(near(report.max_flow_velocity_mps, 40.0 / 36.0),
        "terrain report max velocity");
  check(near(report.biome_elevation_coverage_m, 350.0),
        "terrain report biome coverage");
  check(near(report.elevation_span_m, 550.0) &&
            report.droplet_operations == 1500000ull,
        "terrain report span and droplets");
  {
    ter::TerrainPanel bad = panel;
    bad.applied = true;
    const ter::TerrainReport refused = ter::report_terrain(bad);
    check(!refused.ok() && !refused.applied,
          "terrain report refused on invalid panel");
  }
  check(contains(ter::apply(panel), "TerrainApplyRefused") &&
            contains(ter::apply(panel), "applied=false") &&
            contains(ter::apply(panel),
                     "real_terrain=NOT_VERIFIED"),
        "terrain apply refused by name");
  check(contains(ter::describe_panel(panel), "applied=false") &&
            contains(ter::describe_panel(panel),
                     "real_window=NOT_VERIFIED"),
        "terrain describe caliber");
  const ter::SerializeResult text = ter::serialize_panel(panel);
  check(text.ok() && !text.applied, "terrain serialize ok");
  check(contains(text.text, "terrain68-panel v1\n") &&
            contains(text.text, "applied=false\n"),
        "terrain serialize header");
  check(ter::serialize_panel(panel).text == text.text,
        "terrain serialize deterministic");
  ter::TerrainPanel restored;
  check(ter::deserialize_panel(text.text, &restored).empty() &&
            restored == panel,
        "terrain round-trip");
  {
    ter::TerrainPanel target = panel;
    check(contains(ter::deserialize_panel(
                       replaced(text.text, "terrain68-panel",
                                "terrain67-panel"),
                       &target),
                   "reason=header") &&
              target == panel,
          "terrain deserialize bad header named");
    check(contains(ter::deserialize_panel(
                       replaced(text.text, "applied=false",
                                "applied=true"),
                       &target),
                   "applied_not_false") &&
              target == panel,
          "terrain deserialize applied named");
    check(contains(ter::deserialize_panel(
                       replaced(text.text, "kind=snow",
                                "kind= lava"),
                       &target),
                   "biome_line") &&
              target == panel,
          "terrain deserialize bad kind named");
    check(contains(ter::deserialize_panel(
                       replaced(text.text, "seed=1", "seed=0"),
                       &target),
                   "TerrainErosionSeedInvalid") &&
              target == panel,
          "terrain deserialize invalid value named");
    check(contains(ter::deserialize_panel(text.text + "extra\n",
                                          &target),
                   "trailing_lines") &&
              target == panel,
          "terrain deserialize trailing lines named");
    check(contains(ter::deserialize_panel("", &target),
                   "reason=header") &&
              target == panel,
          "terrain deserialize empty named");
  }
  const ter::SerializeResult empty_text =
      ter::serialize_panel(ter::TerrainPanel{});
  ter::TerrainPanel empty_restored = panel;
  check(empty_text.ok() &&
            ter::deserialize_panel(empty_text.text,
                                   &empty_restored)
                .empty() &&
            empty_restored == ter::TerrainPanel{},
        "empty terrain round-trip");
  {
    ter::TerrainPanel bad = panel;
    bad.biomes[0].max_elevation_m = 5.0f;
    const ter::SerializeResult refused =
        ter::serialize_panel(bad);
    check(!refused.ok() && refused.text.empty() &&
              !refused.applied,
          "terrain serialize refused on invalid panel");
  }
}

// ---- Water -------------------------------------------------
namespace wat = wf::editor::water68;

wat::WaterBody body(const std::string& id, wat::WaterKind kind) {
  wat::WaterBody entry;
  entry.id = id;
  entry.kind = kind;
  return entry;
}
wat::WaterPanel water_panel() {
  wat::WaterPanel panel;
  wat::WaterBody ocean = body("ocean", wat::WaterKind::Ocean);
  ocean.surface_height_m = 0.0f;
  ocean.depth_m = 200.0f;
  ocean.area_m2 = 5000000.0f;
  ocean.flow_speed_mps = 0.8f;
  ocean.wave_amplitude_m = 1.2f;
  ocean.wave_length_m = 120.0f;
  ocean.wave_speed_mps = 13.0f;
  ocean.wave_steepness = 0.06f;
  ocean.transparency = 0.3f;
  ocean.opacity = 0.7f;
  ocean.absorption_per_m = 0.002f;
  panel.bodies.push_back(ocean);
  panel.bodies.push_back(body("lake", wat::WaterKind::Lake));
  wat::WaterBody river_body = body("river", wat::WaterKind::River);
  river_body.surface_height_m = 120.0f;
  river_body.depth_m = 3.0f;
  river_body.flow_speed_mps = 2.5f;
  river_body.wave_amplitude_m = 0.1f;
  river_body.wave_length_m = 4.0f;
  river_body.wave_speed_mps = 2.5f;
  river_body.wave_steepness = 0.16f;
  river_body.transparency = 0.5f;
  river_body.opacity = 0.5f;
  river_body.absorption_per_m = 0.1f;
  panel.bodies.push_back(river_body);
  return panel;
}

void test_water_field_validation() {
  check(!wat::kRealWindowVerified && !wat::kRealWaterVerified,
        "water caliber flags false");
  check(wat::validate_settings(wat::WaterSettings{}).empty(),
        "default water settings valid");
  {
    wat::WaterSettings s;
    s.sea_level_m = 10000.0f;
    check(contains(wat::validate_settings(s), "sea_level_m"),
          "sea level over cap named");
    s = wat::WaterSettings{};
    s.gravity_mps2 = 0.0f;
    check(contains(wat::validate_settings(s), "gravity_mps2"),
          "zero water gravity named");
  }
  const wat::WaterSettings settings;
  check(wat::validate_body(settings,
                           body("lake", wat::WaterKind::Lake))
            .empty(),
        "default lake body valid");
  check(std::string(wat::water_kind_name(wat::WaterKind::Pool)) ==
            "pool",
        "water kind name");
  {
    const wat::WaterBody lake = body("lake", wat::WaterKind::Lake);
    check(near(wat::bottom_elevation_m(lake), -10.0),
          "bottom elevation derived");
    check(near(wat::transmittance(lake), std::exp(-0.4), 1e-5),
          "transmittance derived");
    check(near(wat::dispersion_speed_mps(settings, lake),
               std::sqrt(9.81 * 20.0 / (2.0 * 3.14159265)),
               1e-3),
          "dispersion speed derived");
    check(near(wat::expected_steepness(lake),
               2.0 * 3.14159265 * 0.3 / 20.0, 1e-5),
          "expected steepness derived");
    check(near(wat::wave_period_s(lake), 4.0),
          "wave period derived");
    wat::WaterBody still = lake;
    still.wave_speed_mps = 0.0f;
    check(near(wat::wave_period_s(still), 0.0),
          "still wave period zero");
  }
  {
    wat::WaterBody b = body("bad id!", wat::WaterKind::Lake);
    check(contains(wat::validate_body(settings, b),
                   "WaterBodyIdInvalid"),
          "bad water id named");
    b = body("lake", wat::WaterKind::Lake);
    b.surface_height_m = kNan;
    check(contains(wat::validate_body(settings, b),
                   "surface_height_m"),
          "nan surface height named");
    b = body("lake", wat::WaterKind::Lake);
    b.depth_m = 0.0f;
    check(contains(wat::validate_body(settings, b), "depth_m"),
          "zero depth named");
    b = body("lake", wat::WaterKind::Lake);
    b.flow_direction_deg = 360.0f;
    check(contains(wat::validate_body(settings, b),
                   "flow_direction_deg"),
          "flow direction 360 named");
    b = body("lake", wat::WaterKind::Lake);
    b.wave_amplitude_m = 25.0f;
    check(contains(wat::validate_body(settings, b),
                   "wave_amplitude_m"),
          "wave amplitude over cap named");
    b = body("lake", wat::WaterKind::Lake);
    b.refractive_index = 0.9f;
    check(contains(wat::validate_body(settings, b),
                   "refractive_index"),
          "refractive index below one named");
    b = body("lake", wat::WaterKind::Lake);
    b.opacity = 0.9f;
    check(contains(wat::validate_body(settings, b),
                   "WaterOpacityTransparencyMismatch"),
          "opacity transparency mismatch named");
    b = body("lake", wat::WaterKind::Lake);
    b.wave_steepness = 0.9f;
    check(contains(wat::validate_body(settings, b),
                   "WaterWaveSteepnessMismatch"),
          "wave steepness mismatch named");
    b = body("lake", wat::WaterKind::Lake);
    b.wave_speed_mps = 50.0f;
    check(contains(wat::validate_body(settings, b),
                   "WaterWaveSpeedOffDispersion"),
          "wave speed off dispersion named");
    b = body("lake", wat::WaterKind::Lake);
    b.depth_m = 0.4f;
    b.absorption_per_m = 0.0f;
    check(contains(wat::validate_body(settings, b),
                   "WaterWaveAmplitudeOverDepth"),
          "wave amplitude over depth named");
    b = body("lake", wat::WaterKind::Lake);
    b.absorption_per_m = 1.0f;
    check(contains(wat::validate_body(settings, b),
                   "WaterTransparencyOverAbsorptionLimit"),
          "transparency over absorption limit named");
    b = body("deep", wat::WaterKind::Ocean);
    b.surface_height_m = 0.0f;
    b.depth_m = 11000.0f;
    b.wave_amplitude_m = 0.0f;
    b.wave_steepness = 0.0f;
    b.transparency = 0.0f;
    b.opacity = 1.0f;
    check(wat::validate_body(settings, b).empty(),
          "deep ocean at floor valid");
    b.depth_m = 11000.0f;
    b.surface_height_m = -100.0f;
    check(contains(wat::validate_body(settings, b),
                   "WaterBottomBelowFloor"),
          "bottom below floor named");
    b = body("ocean", wat::WaterKind::Ocean);
    check(contains(wat::validate_body(settings, b),
                   "WaterOceanSurfaceOffSeaLevel"),
          "ocean surface off sea level named");
    b = body("river", wat::WaterKind::River);
    b.flow_speed_mps = 0.0f;
    check(contains(wat::validate_body(settings, b),
                   "WaterRiverWithoutFlow"),
          "river without flow named");
    b = body("pool", wat::WaterKind::Pool);
    check(contains(wat::validate_body(settings, b),
                   "WaterPoolTooRough"),
          "pool too rough named");
    b = body("pond", wat::WaterKind::Pond);
    b.flow_speed_mps = 3.0f;
    check(contains(wat::validate_body(settings, b),
                   "WaterPondFlowTooFast"),
          "pond flow too fast named");
    b = body("lake", wat::WaterKind::Lake);
    b.flow_speed_mps = 6.0f;
    check(contains(wat::validate_body(settings, b),
                   "WaterLakeFlowTooFast"),
          "lake flow too fast named");
    wat::WaterSettings no_waves = settings;
    no_waves.waves_enabled = false;
    check(contains(wat::validate_body(
                       no_waves,
                       body("lake", wat::WaterKind::Lake)),
                   "WaterWavesDisabledButAmplitudeSet"),
          "waves disabled but amplitude set named");
    wat::WaterSettings no_refraction = settings;
    no_refraction.refraction_enabled = false;
    check(contains(wat::validate_body(
                       no_refraction,
                       body("lake", wat::WaterKind::Lake)),
                   "WaterRefractionDisabledButStrengthSet"),
          "refraction disabled but strength set named");
    b = body("lake", wat::WaterKind::Lake);
    b.foam_threshold = 1.5f;
    check(contains(wat::validate_body(settings, b),
                   "foam_threshold"),
          "foam threshold over one named");
    b = body("lake", wat::WaterKind::Lake);
    b.fresnel_power = -1.0f;
    check(contains(wat::validate_body(settings, b),
                   "fresnel_power"),
          "negative fresnel power named");
  }
}

void test_water_panel_validation() {
  const wat::WaterPanel panel = water_panel();
  check(wat::validate_panel(panel).empty(),
        "authored water panel valid");
  check(!panel.simulated, "water panel simulated false");
  check(panel.find_body("river") != nullptr &&
            panel.find_body("nope") == nullptr,
        "find water body");
  {
    wat::WaterPanel bad = panel;
    bad.simulated = true;
    check(contains(wat::validate_panel(bad),
                   "WaterSimulatedInDataLayer"),
          "simulated in data layer named");
    bad = panel;
    bad.bodies.push_back(body("lake", wat::WaterKind::Pond));
    bad.bodies.back().flow_speed_mps = 0.1f;
    check(contains(wat::validate_panel(bad),
                   "WaterBodyIdDuplicate"),
          "duplicate water id named");
    bad = panel;
    bad.settings.sea_level_m = 5.0f;
    check(contains(wat::validate_panel(bad),
                   "WaterOceanSurfaceOffSeaLevel"),
          "sea level move strands ocean named");
    bad = panel;
    bad.settings.waves_enabled = false;
    check(contains(wat::validate_panel(bad),
                   "WaterWavesDisabledButAmplitudeSet"),
          "waves toggle strands bodies named");
  }
}

void test_water_transactions_report_serialize() {
  wat::WaterPanel panel = water_panel();
  const wat::WaterPanel before = panel;
  {
    wat::WaterSettings s = panel.settings;
    s.sea_level_m = 5.0f;
    check(!wat::set_settings(&panel, s).empty() &&
              panel == before,
          "refused water set_settings leaves panel untouched");
    s = panel.settings;
    s.foam_enabled = false;
    check(wat::set_settings(&panel, s).empty() &&
              !panel.settings.foam_enabled,
          "water set_settings accepted");
    check(wat::set_settings(&panel, before.settings).empty() &&
              panel == before,
          "water set_settings restored");
    check(contains(wat::add_body(&panel,
                                 body("lake",
                                      wat::WaterKind::Lake)),
                   "WaterBodyIdDuplicate") &&
              panel == before,
          "refused add_body leaves panel untouched");
    wat::WaterBody pond = body("pond", wat::WaterKind::Pond);
    pond.surface_height_m = 30.0f;
    pond.depth_m = 2.0f;
    pond.flow_speed_mps = 0.1f;
    pond.wave_amplitude_m = 0.05f;
    pond.wave_length_m = 2.0f;
    pond.wave_speed_mps = 1.8f;
    pond.wave_steepness = 0.16f;
    pond.transparency = 0.8f;
    pond.opacity = 0.2f;
    pond.absorption_per_m = 0.05f;
    check(wat::add_body(&panel, pond).empty() &&
              panel.bodies.size() == 4,
          "add_body accepted");
    pond.flow_speed_mps = 0.2f;
    check(wat::update_body(&panel, pond).empty() &&
              near(panel.find_body("pond")->flow_speed_mps, 0.2),
          "update_body accepted");
    check(contains(wat::update_body(
                       &panel, body("ghost", wat::WaterKind::Lake)),
                   "WaterBodyUnknown"),
          "update unknown body named");
    check(wat::remove_body(&panel, "pond").empty() &&
              panel == before,
          "remove_body accepted");
    check(contains(wat::remove_body(&panel, "pond"),
                   "WaterBodyUnknown"),
          "remove unknown body named");
  }
  const wat::WaterReport report = wat::report_water(panel);
  check(report.ok() && !report.simulated, "water report ok");
  check(report.body_count == 3 && report.ocean_count == 1,
        "water report counts");
  check(near(report.total_area_m2, 5020000.0, 1.0),
        "water report total area");
  check(near(report.max_wave_amplitude_m, 1.2) &&
            near(report.max_flow_speed_mps, 2.5),
        "water report maxima");
  check(near(report.mean_transparency, 1.4 / 3.0, 1e-5),
        "water report mean transparency");
  {
    wat::WaterPanel bad = panel;
    bad.simulated = true;
    const wat::WaterReport refused = wat::report_water(bad);
    check(!refused.ok() && !refused.simulated,
          "water report refused on invalid panel");
  }
  check(contains(wat::simulate(panel), "WaterSimulateRefused") &&
            contains(wat::simulate(panel), "simulated=false") &&
            contains(wat::simulate(panel),
                     "real_water=NOT_VERIFIED"),
        "water simulate refused by name");
  check(contains(wat::describe_panel(panel),
                 "simulated=false") &&
            contains(wat::describe_panel(panel),
                     "real_window=NOT_VERIFIED"),
        "water describe caliber");
  const wat::SerializeResult text = wat::serialize_panel(panel);
  check(text.ok() && !text.simulated, "water serialize ok");
  check(contains(text.text, "water68-panel v1\n") &&
            contains(text.text, "simulated=false\n"),
        "water serialize header");
  check(wat::serialize_panel(panel).text == text.text,
        "water serialize deterministic");
  wat::WaterPanel restored;
  check(wat::deserialize_panel(text.text, &restored).empty() &&
            restored == panel,
        "water round-trip");
  {
    wat::WaterPanel target = panel;
    check(contains(wat::deserialize_panel(
                       replaced(text.text, "water68-panel",
                                "water67-panel"),
                       &target),
                   "reason=header") &&
              target == panel,
          "water deserialize bad header named");
    check(contains(wat::deserialize_panel(
                       replaced(text.text, "simulated=false",
                                "simulated=true"),
                       &target),
                   "simulated_not_false") &&
              target == panel,
          "water deserialize simulated named");
    check(contains(wat::deserialize_panel(
                       replaced(text.text, "kind=ocean",
                                "kind=sea"),
                       &target),
                   "body_line") &&
              target == panel,
          "water deserialize bad kind named");
    check(contains(wat::deserialize_panel(
                       replaced(text.text, "opacity=0.699999988",
                                "opacity=0.1"),
                       &target),
                   "WaterOpacityTransparencyMismatch") &&
              target == panel,
          "water deserialize invalid value named");
    check(contains(wat::deserialize_panel(text.text + "extra\n",
                                          &target),
                   "trailing_lines") &&
              target == panel,
          "water deserialize trailing lines named");
  }
  const wat::SerializeResult empty_text =
      wat::serialize_panel(wat::WaterPanel{});
  wat::WaterPanel empty_restored = panel;
  check(empty_text.ok() &&
            wat::deserialize_panel(empty_text.text,
                                   &empty_restored)
                .empty() &&
            empty_restored == wat::WaterPanel{},
        "empty water round-trip");
  {
    wat::WaterPanel bad = panel;
    bad.bodies[0].surface_height_m = 3.0f;
    const wat::SerializeResult refused = wat::serialize_panel(bad);
    check(!refused.ok() && refused.text.empty() &&
              !refused.simulated,
          "water serialize refused on invalid panel");
  }
}

// ---- Post-processing ---------------------------------------
namespace pfx = wf::editor::postfx68;

pfx::PostFxPreset preset(const std::string& id) {
  pfx::PostFxPreset entry;
  entry.id = id;
  return entry;
}
pfx::PostFxPanel postfx_panel() {
  pfx::PostFxPanel panel;
  pfx::PostFxPreset night = preset("night");
  night.settings.exposure_ev = -1.5f;
  night.settings.bloom_threshold = 0.8f;
  night.settings.bloom_intensity = 1.2f;
  night.settings.vignette_intensity = 0.55f;
  panel.presets.push_back(night);
  pfx::PostFxPreset daylight = preset("daylight");
  daylight.settings.tonemap_mode = pfx::TonemapMode::Neutral;
  daylight.settings.gamma = 2.2f;
  daylight.settings.exposure_ev = 0.5f;
  daylight.settings.bloom_enabled = false;
  daylight.settings.bloom_intensity = 0.0f;
  daylight.settings.vignette_enabled = false;
  daylight.settings.vignette_intensity = 0.0f;
  panel.presets.push_back(daylight);
  panel.active_preset_id = "night";
  return panel;
}

void test_postfx_field_validation() {
  check(!pfx::kRealWindowVerified && !pfx::kRealPostFxVerified,
        "postfx caliber flags false");
  check(pfx::validate_settings(pfx::PostFxSettings{}, "settings")
            .empty(),
        "default postfx settings valid");
  check(std::string(pfx::tonemap_mode_name(
            pfx::TonemapMode::Aces)) == "aces" &&
            std::string(pfx::tonemap_mode_name(
                pfx::TonemapMode::Agx)) == "agx",
        "tonemap mode names");
  check(pfx::tonemap_includes_display_transform(
            pfx::TonemapMode::Aces) &&
            pfx::tonemap_includes_display_transform(
                pfx::TonemapMode::Agx) &&
            !pfx::tonemap_includes_display_transform(
                pfx::TonemapMode::Reinhard),
        "filmic display transform set");
  {
    pfx::PostFxSettings s;
    s.exposure_ev = 2.0f;
    check(near(pfx::exposure_multiplier(s), 4.0),
          "exposure multiplier derived");
    check(near(pfx::bloom_scene_threshold(s), 0.25),
          "bloom scene threshold derived");
    s.exposure_ev = -1.0f;
    check(near(pfx::exposure_multiplier(s), 0.5) &&
              near(pfx::bloom_scene_threshold(s), 2.0),
          "negative exposure derived");
  }
  {
    pfx::PostFxSettings s;
    s.render_width_px = 8;
    check(contains(pfx::validate_settings(s, "settings"),
                   "render_width_px"),
          "tiny render width named");
    s = pfx::PostFxSettings{};
    s.bloom_threshold = -0.5f;
    check(contains(pfx::validate_settings(s, "settings"),
                   "bloom_threshold"),
          "negative bloom threshold named");
    s = pfx::PostFxSettings{};
    s.bloom_intensity = kNan;
    check(contains(pfx::validate_settings(s, "settings"),
                   "bloom_intensity"),
          "nan bloom intensity named");
    s = pfx::PostFxSettings{};
    s.bloom_radius_px = 0.0f;
    check(contains(pfx::validate_settings(s, "settings"),
                   "bloom_radius_px"),
          "zero bloom radius named");
    s = pfx::PostFxSettings{};
    s.bloom_scatter = 1.5f;
    check(contains(pfx::validate_settings(s, "settings"),
                   "bloom_scatter"),
          "bloom scatter over one named");
    s = pfx::PostFxSettings{};
    s.bloom_tint_g = -0.1f;
    check(contains(pfx::validate_settings(s, "settings"),
                   "bloom_tint_g"),
          "negative bloom tint named");
    s = pfx::PostFxSettings{};
    s.exposure_ev = 13.0f;
    check(contains(pfx::validate_settings(s, "settings"),
                   "exposure_ev"),
          "exposure over cap named");
    s = pfx::PostFxSettings{};
    s.gamma = 0.2f;
    check(contains(pfx::validate_settings(s, "settings"),
                   "gamma"),
          "gamma below floor named");
    s = pfx::PostFxSettings{};
    s.white_point = 0.0f;
    check(contains(pfx::validate_settings(s, "settings"),
                   "white_point"),
          "zero white point named");
    s = pfx::PostFxSettings{};
    s.vignette_smoothness = 0.0f;
    check(contains(pfx::validate_settings(s, "settings"),
                   "vignette_smoothness"),
          "zero vignette smoothness named");
    s = pfx::PostFxSettings{};
    s.vignette_center_x = 1.2f;
    check(contains(pfx::validate_settings(s, "settings"),
                   "vignette_center_x"),
          "vignette center outside frame named");
    s = pfx::PostFxSettings{};
    s.render_height_px = 32;
    check(contains(pfx::validate_settings(s, "settings"),
                   "PostFxBloomRadiusOverHalfFrame"),
          "bloom radius over half frame named");
    s = pfx::PostFxSettings{};
    s.bloom_threshold = 8.0f;
    check(contains(pfx::validate_settings(s, "settings"),
                   "PostFxBloomThresholdOverWhitePoint"),
          "bloom threshold over white point named");
    s = pfx::PostFxSettings{};
    s.gamma = 2.2f;
    check(contains(pfx::validate_settings(s, "settings"),
                   "PostFxDoubleGamma"),
          "aces double gamma named");
    s = pfx::PostFxSettings{};
    s.tonemap_mode = pfx::TonemapMode::Agx;
    s.gamma = 2.2f;
    check(contains(pfx::validate_settings(s, "settings"),
                   "PostFxDoubleGamma"),
          "agx double gamma named");
    s = pfx::PostFxSettings{};
    s.tonemap_mode = pfx::TonemapMode::None;
    s.gamma = 2.2f;
    check(pfx::validate_settings(s, "settings").empty(),
          "none mode gamma 2.2 valid");
    s = pfx::PostFxSettings{};
    s.tonemap_mode = pfx::TonemapMode::Reinhard;
    s.gamma = 2.2f;
    s.white_point = 1.0f;
    s.bloom_threshold = 0.5f;
    check(contains(pfx::validate_settings(s, "settings"),
                   "PostFxReinhardWhitePointTooLow"),
          "reinhard white point too low named");
    s = pfx::PostFxSettings{};
    s.bloom_intensity = 0.0f;
    check(contains(pfx::validate_settings(s, "settings"),
                   "PostFxBloomEnabledZeroIntensity"),
          "bloom enabled zero intensity named");
    s = pfx::PostFxSettings{};
    s.bloom_enabled = false;
    check(contains(pfx::validate_settings(s, "settings"),
                   "PostFxBloomDisabledButIntensitySet"),
          "bloom disabled but intensity set named");
    s = pfx::PostFxSettings{};
    s.vignette_intensity = 0.0f;
    check(contains(pfx::validate_settings(s, "settings"),
                   "PostFxVignetteEnabledZeroIntensity"),
          "vignette enabled zero intensity named");
    s = pfx::PostFxSettings{};
    s.vignette_enabled = false;
    check(contains(pfx::validate_settings(s, "settings"),
                   "PostFxVignetteDisabledButIntensitySet"),
          "vignette disabled but intensity set named");
    s = pfx::PostFxSettings{};
    s.vignette_center_x = 0.0f;
    s.vignette_center_y = 0.0f;
    check(contains(pfx::validate_settings(s, "settings"),
                   "PostFxVignetteCenterTooFar"),
          "vignette center too far named");
    s = pfx::PostFxSettings{};
    s.vignette_center_x = 0.8f;
    s.vignette_center_y = 0.2f;
    check(pfx::validate_settings(s, "settings").empty(),
          "vignette center offset within cap valid");
  }
  check(pfx::validate_preset(preset("p1")).empty(),
        "default preset valid");
  check(contains(pfx::validate_preset(preset("bad id!")),
                 "PostFxPresetIdInvalid"),
        "bad preset id named");
  {
    pfx::PostFxPreset bad = preset("p1");
    bad.settings.gamma = 2.2f;
    check(contains(pfx::validate_preset(bad),
                   "PostFxDoubleGamma:id=p1"),
          "preset settings error carries preset id");
  }
}

void test_postfx_panel_validation() {
  const pfx::PostFxPanel panel = postfx_panel();
  check(pfx::validate_panel(panel).empty(),
        "authored postfx panel valid");
  check(!panel.applied, "postfx panel applied false");
  check(panel.find_preset("daylight") != nullptr &&
            panel.find_preset("nope") == nullptr,
        "find preset");
  check(near(pfx::effective_settings(panel).exposure_ev, -1.5),
        "effective settings from active preset");
  {
    pfx::PostFxPanel no_active = panel;
    no_active.active_preset_id.clear();
    check(near(pfx::effective_settings(no_active).exposure_ev,
               0.0),
          "effective settings fall back to panel");
    pfx::PostFxPanel bad = panel;
    bad.applied = true;
    check(contains(pfx::validate_panel(bad),
                   "PostFxAppliedInDataLayer"),
          "postfx applied in data layer named");
    bad = panel;
    bad.presets.push_back(preset("night"));
    check(contains(pfx::validate_panel(bad),
                   "PostFxPresetIdDuplicate"),
          "duplicate preset id named");
    bad = panel;
    bad.presets[0].settings.render_width_px = 1280;
    bad.presets[0].settings.render_height_px = 720;
    check(contains(pfx::validate_panel(bad),
                   "PostFxPresetResolutionMismatch"),
          "preset resolution mismatch named");
    bad = panel;
    bad.active_preset_id = "ghost";
    check(contains(pfx::validate_panel(bad),
                   "PostFxActivePresetUnknown"),
          "active preset unknown named");
  }
}

void test_postfx_transactions_report_serialize() {
  pfx::PostFxPanel panel = postfx_panel();
  const pfx::PostFxPanel before = panel;
  {
    pfx::PostFxSettings s = panel.settings;
    s.gamma = 2.2f;
    check(contains(pfx::set_settings(&panel, s),
                   "PostFxDoubleGamma") &&
              panel == before,
          "refused postfx set_settings leaves panel untouched");
    s = panel.settings;
    s.render_width_px = 1280;
    s.render_height_px = 720;
    check(contains(pfx::set_settings(&panel, s),
                   "PostFxPresetResolutionMismatch") &&
              panel == before,
          "resolution change stranding presets named");
    s = panel.settings;
    s.exposure_ev = 1.0f;
    check(pfx::set_settings(&panel, s).empty() &&
              near(panel.settings.exposure_ev, 1.0),
          "postfx set_settings accepted");
    check(pfx::set_settings(&panel, before.settings).empty() &&
              panel == before,
          "postfx set_settings restored");
    check(contains(pfx::add_preset(&panel, preset("night")),
                   "PostFxPresetIdDuplicate") &&
              panel == before,
          "refused add_preset leaves panel untouched");
    pfx::PostFxPreset sunset = preset("sunset");
    sunset.settings.bloom_tint_r = 1.0f;
    sunset.settings.bloom_tint_g = 0.6f;
    sunset.settings.bloom_tint_b = 0.3f;
    check(pfx::add_preset(&panel, sunset).empty() &&
              panel.presets.size() == 3,
          "add_preset accepted");
    sunset.settings.exposure_ev = -0.5f;
    check(pfx::update_preset(&panel, sunset).empty() &&
              near(panel.find_preset("sunset")
                       ->settings.exposure_ev,
                   -0.5),
          "update_preset accepted");
    check(contains(pfx::update_preset(&panel, preset("ghost")),
                   "PostFxPresetUnknown"),
          "update unknown preset named");
    check(contains(pfx::remove_preset(&panel, "night"),
                   "PostFxRemoveActivePreset") &&
              panel.presets.size() == 3,
          "remove active preset named");
    check(pfx::set_active_preset(&panel, "sunset").empty() &&
              panel.active_preset_id == "sunset",
          "set_active_preset accepted");
    check(contains(pfx::set_active_preset(&panel, "ghost"),
                   "PostFxActivePresetUnknown") &&
              panel.active_preset_id == "sunset",
          "set unknown active preset named");
    check(pfx::remove_preset(&panel, "night").empty() &&
              panel.presets.size() == 2,
          "remove_preset accepted once inactive");
    check(contains(pfx::remove_preset(&panel, "night"),
                   "PostFxPresetUnknown"),
          "remove unknown preset named");
    check(pfx::set_active_preset(&panel, "").empty() &&
              panel.active_preset_id.empty(),
          "clear active preset accepted");
  }
  panel = before;
  const pfx::PostFxReport report = pfx::report_postfx(panel);
  check(report.ok() && !report.applied, "postfx report ok");
  check(report.preset_count == 2 && report.has_active_preset,
        "postfx report preset state");
  check(report.tonemap_mode == "aces",
        "postfx report tonemap mode");
  check(near(report.exposure_multiplier, std::pow(2.0, -1.5),
             1e-5),
        "postfx report exposure multiplier");
  check(near(report.bloom_scene_threshold,
             0.8 / std::pow(2.0, -1.5), 1e-5),
        "postfx report bloom scene threshold");
  check(report.bloom_enabled && report.vignette_enabled,
        "postfx report toggles");
  {
    pfx::PostFxPanel bad = panel;
    bad.active_preset_id = "ghost";
    const pfx::PostFxReport refused = pfx::report_postfx(bad);
    check(!refused.ok() && !refused.applied,
          "postfx report refused on invalid panel");
  }
  check(contains(pfx::apply(panel), "PostFxApplyRefused") &&
            contains(pfx::apply(panel), "applied=false") &&
            contains(pfx::apply(panel),
                     "real_postfx=NOT_VERIFIED"),
        "postfx apply refused by name");
  check(contains(pfx::describe_panel(panel), "applied=false") &&
            contains(pfx::describe_panel(panel),
                     "active_preset_id=night") &&
            contains(pfx::describe_panel(panel),
                     "real_window=NOT_VERIFIED"),
        "postfx describe caliber");
  const pfx::SerializeResult text = pfx::serialize_panel(panel);
  check(text.ok() && !text.applied, "postfx serialize ok");
  check(contains(text.text, "postfx68-panel v1\n") &&
            contains(text.text, "applied=false\n") &&
            contains(text.text, "active_preset_id=night\n"),
        "postfx serialize header");
  check(pfx::serialize_panel(panel).text == text.text,
        "postfx serialize deterministic");
  pfx::PostFxPanel restored;
  check(pfx::deserialize_panel(text.text, &restored).empty() &&
            restored == panel,
        "postfx round-trip");
  {
    pfx::PostFxPanel target = panel;
    check(contains(pfx::deserialize_panel(
                       replaced(text.text, "postfx68-panel",
                                "postfx67-panel"),
                       &target),
                   "reason=header") &&
              target == panel,
          "postfx deserialize bad header named");
    check(contains(pfx::deserialize_panel(
                       replaced(text.text, "applied=false",
                                "applied=true"),
                       &target),
                   "applied_not_false") &&
              target == panel,
          "postfx deserialize applied named");
    check(contains(pfx::deserialize_panel(
                       replaced(text.text, "tonemap_mode=aces",
                                "tonemap_mode=filmic"),
                       &target),
                   "settings_line") &&
              target == panel,
          "postfx deserialize bad tonemap mode named");
    check(contains(pfx::deserialize_panel(
                       replaced(text.text,
                                "active_preset_id=night",
                                "active_preset_id=ghost"),
                       &target),
                   "PostFxActivePresetUnknown") &&
              target == panel,
          "postfx deserialize unknown active preset named");
    check(contains(pfx::deserialize_panel(text.text + "extra\n",
                                          &target),
                   "trailing_lines") &&
              target == panel,
          "postfx deserialize trailing lines named");
  }
  const pfx::SerializeResult empty_text =
      pfx::serialize_panel(pfx::PostFxPanel{});
  pfx::PostFxPanel empty_restored = panel;
  check(empty_text.ok() &&
            contains(empty_text.text, "active_preset_id=~\n") &&
            pfx::deserialize_panel(empty_text.text,
                                   &empty_restored)
                .empty() &&
            empty_restored == pfx::PostFxPanel{},
        "empty postfx round-trip");
  {
    pfx::PostFxPanel bad = panel;
    bad.settings.gamma = 2.2f;
    const pfx::SerializeResult refused =
        pfx::serialize_panel(bad);
    check(!refused.ok() && refused.text.empty() &&
              !refused.applied,
          "postfx serialize refused on invalid panel");
  }
}

}  // namespace

int main() {
  test_terrain_field_validation();
  test_terrain_panel_validation();
  test_terrain_transactions_report_serialize();
  test_water_field_validation();
  test_water_panel_validation();
  test_water_transactions_report_serialize();
  test_postfx_field_validation();
  test_postfx_panel_validation();
  test_postfx_transactions_report_serialize();
  std::printf("editor68 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
