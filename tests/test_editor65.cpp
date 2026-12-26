// Sixty-fifth cut B group: editor step 15 data layers --
// ecology / vegetation panel data (species tree/shrub/
// grass/flower/aquatic, density vs spacing cap, growth
// vs lifespan, moisture/elevation/temperature bands,
// season and foliage contradictions, distribution zones
// inside the species envelope with dangling species
// refusal, deterministic scatter preview count and
// checksum, applied_to_scene=false), building panel
// data (components on a snap grid, kind/material
// contradictions, cell overlap, support alignment and
// dangling support refusal, foundation presence and
// slenderness gate, deterministic material bill and
// stability report, built=false), replay / photo panel
// data (timeline duration/tick/trim/speed, bookmarks,
// exposure triangle vs scene light, focal length and
// focus minimum, composition grid opacity, aspect vs
// resolution, deterministic timeline preview,
// executed=false, captured=false).
// Own main, single TU, header-only. Real-window GUI /
// real ecology simulation / real building placement /
// real replay execution / real photo capture
// NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_editor65.cpp -o /tmp/t65editor
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/editor/editor_building65.h"
#include "weftforge/editor/editor_ecology65.h"
#include "weftforge/editor/editor_replay65.h"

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
const float kNan = std::numeric_limits<float>::quiet_NaN();
const float kInf = std::numeric_limits<float>::infinity();

// ---- Ecology -------------------------------------------------------
namespace eco = wf::editor::ecology65;

eco::Species pine() {
  eco::Species s;
  s.id = "pine";
  return s;
}
eco::Species grass() {
  eco::Species s;
  s.id = "meadow-grass";
  s.kind = eco::SpeciesKind::Grass;
  s.density_per_hectare = 50000.0f;
  s.min_spacing_m = 0.1f;
  s.mature_height_m = 0.5f;
  s.growth_rate_m_per_year = 0.5f;
  s.lifespan_years = 5.0f;
  s.moisture_min = 0.2f;
  s.moisture_max = 0.7f;
  s.foliage = eco::Foliage::None;
  return s;
}
eco::Species flower() {
  eco::Species s = grass();
  s.id = "harbour-aster";
  s.kind = eco::SpeciesKind::Flower;
  s.density_per_hectare = 2000.0f;
  s.min_spacing_m = 0.5f;
  s.mature_height_m = 0.4f;
  s.growth_rate_m_per_year = 0.4f;
  s.lifespan_years = 2.0f;
  s.moisture_min = 0.4f;
  s.moisture_max = 0.9f;
  s.season = eco::Season::Spring;
  return s;
}
eco::Species aquatic() {
  eco::Species s = grass();
  s.id = "reed";
  s.kind = eco::SpeciesKind::Aquatic;
  s.density_per_hectare = 1000.0f;
  s.min_spacing_m = 1.0f;
  s.mature_height_m = 1.0f;
  s.growth_rate_m_per_year = 1.0f;
  s.lifespan_years = 3.0f;
  s.moisture_min = 0.8f;
  s.moisture_max = 1.0f;
  return s;
}
eco::DistributionZone zone(const std::string& id,
                           const std::string& species_id) {
  eco::DistributionZone z;
  z.id = id;
  z.species_id = species_id;
  return z;
}
eco::EcologyPanel sample_ecology_panel() {
  eco::EcologyPanel panel;
  (void)eco::add_species(&panel, pine());
  (void)eco::add_species(&panel, grass());
  (void)eco::add_zone(&panel, zone("north-woods", "pine"));
  eco::DistributionZone meadow = zone("meadow", "meadow-grass");
  meadow.min_x_m = 200.0f;
  meadow.max_x_m = 250.0f;
  meadow.max_z_m = 40.0f;  // 50x40 m = 0.2 ha
  meadow.moisture = 0.45f;
  meadow.density_scale = 0.5f;
  (void)eco::add_zone(&panel, meadow);
  return panel;
}

void test_ecology_species_validation() {
  check(eco::validate_species(pine()).empty(), "pine ok");
  check(eco::validate_species(grass()).empty(), "grass ok");
  check(eco::validate_species(flower()).empty(), "flower ok");
  check(eco::validate_species(aquatic()).empty(), "aquatic ok");
  eco::Species s = pine();
  s.id = "bad id!";
  check(contains(eco::validate_species(s),
                 "EcologySpeciesIdInvalid"),
        "species id named");
  s = pine();
  s.density_per_hectare = 0.0f;
  check(contains(eco::validate_species(s),
                 "EcologyFieldOutOfRange") &&
            contains(eco::validate_species(s),
                     "density_per_hectare") &&
            contains(eco::validate_species(s), "id=pine"),
        "density zero named with id and field");
  s = pine();
  s.min_spacing_m = kNan;
  check(contains(eco::validate_species(s), "min_spacing_m"),
        "spacing nan named");
  s = pine();
  s.sunlight_need = 1.5f;
  check(contains(eco::validate_species(s), "sunlight_need"),
        "sunlight over one named");
  s = pine();
  s.elevation_max_m = kInf;
  check(contains(eco::validate_species(s), "elevation_max_m"),
        "elevation inf named");
  check(near(eco::density_cap_per_hectare(pine()), 625.0),
        "density cap from spacing arithmetic");
  check(near(eco::years_to_mature(pine()), 30.0),
        "years to mature arithmetic");
  check(std::string(eco::species_kind_name(
            eco::SpeciesKind::Aquatic)) == "aquatic" &&
            std::string(eco::season_name(eco::Season::AllYear)) ==
                "all_year" &&
            std::string(eco::foliage_name(
                eco::Foliage::Deciduous)) == "deciduous",
        "ecology enum names");
}

void test_ecology_species_contradictions() {
  eco::Species s = pine();
  s.moisture_min = 0.9f;  // max still 0.8
  check(contains(eco::validate_species(s),
                 "EcologyBandInverted") &&
            contains(eco::validate_species(s), "band=moisture"),
        "inverted moisture band named");
  s = pine();
  s.elevation_min_m = 2000.0f;
  check(contains(eco::validate_species(s), "band=elevation"),
        "inverted elevation band named");
  s = pine();
  s.temperature_min_c = 35.0f;  // == max
  check(contains(eco::validate_species(s), "band=temperature"),
        "empty temperature band named");
  s = grass();
  s.mature_height_m = 9.0f;
  check(contains(eco::validate_species(s),
                 "EcologyHeightOverKindCap") &&
            contains(eco::validate_species(s), "kind=grass") &&
            contains(eco::validate_species(s), "cap_m=3"),
        "grass taller than kind cap named");
  s = pine();
  s.density_per_hectare = 700.0f;  // cap 625 at 4 m spacing
  check(contains(eco::validate_species(s),
                 "EcologyDensityOverSpacingCap") &&
            contains(eco::validate_species(s),
                     "cap_per_hectare=625"),
        "density over spacing cap named");
  s = pine();
  s.lifespan_years = 20.0f;  // needs 30 years to mature
  check(contains(eco::validate_species(s),
                 "EcologyGrowthExceedsLifespan"),
        "growth beyond lifespan named");
  s = aquatic();
  s.moisture_min = 0.3f;
  check(contains(eco::validate_species(s),
                 "EcologyAquaticMoistureTooLow"),
        "aquatic dry tolerance named");
  s = flower();
  s.season = eco::Season::Winter;
  check(contains(eco::validate_species(s),
                 "EcologySeasonContradiction") &&
            contains(eco::validate_species(s), "kind=flower"),
        "winter flower named");
  s = pine();
  s.foliage = eco::Foliage::None;
  check(contains(eco::validate_species(s),
                 "EcologyFoliageContradiction"),
        "tree without foliage kind named");
  s = grass();
  s.foliage = eco::Foliage::Evergreen;
  check(contains(eco::validate_species(s),
                 "EcologyFoliageContradiction") &&
            contains(eco::validate_species(s), "expected=none"),
        "grass with foliage kind named");
  s = pine();  // deciduous
  s.season = eco::Season::AllYear;
  check(contains(eco::validate_species(s),
                 "EcologySeasonContradiction") &&
            contains(eco::validate_species(s),
                     "foliage=deciduous"),
        "deciduous all-year named");
  s.foliage = eco::Foliage::Evergreen;
  check(eco::validate_species(s).empty(),
        "evergreen all-year ok");
}

void test_ecology_zone_validation() {
  eco::EcologyPanel panel = sample_ecology_panel();
  check(eco::validate_panel(panel).empty(),
        "sample ecology panel valid");
  check(panel.species.size() == 2 && panel.zones.size() == 2,
        "sample ecology counts");
  eco::DistributionZone z = zone("bad", "pine");
  z.max_x_m = z.min_x_m;
  check(contains(eco::validate_zone(z),
                 "EcologyZoneExtentInvalid") &&
            contains(eco::validate_zone(z), "axis=x"),
        "zero-width zone named");
  z = zone("bad", "pine");
  z.max_z_m = -5.0f;
  check(contains(eco::validate_zone(z), "axis=z"),
        "inverted zone depth named");
  z = zone("bad", "pine");
  z.moisture = 1.2f;
  check(contains(eco::validate_zone(z), "moisture"),
        "zone moisture over one named");
  z = zone("bad", "pine");
  z.density_scale = 0.0f;
  check(contains(eco::validate_zone(z), "density_scale"),
        "zone density scale zero named");
  z = zone("bad", "pine");
  z.elevation_min_m = 500.0f;
  z.elevation_max_m = 100.0f;
  check(contains(eco::validate_zone(z), "EcologyBandInverted"),
        "zone inverted elevation named");
  const eco::EcologyPanel before = panel;
  check(contains(eco::add_zone(&panel, zone("ghost-zone",
                                            "ghost")),
                 "EcologyZoneSpeciesUnknown") &&
            contains(eco::add_zone(&panel,
                                   zone("ghost-zone", "ghost")),
                     "species_id=ghost"),
        "dangling zone species named");
  z = zone("dry-woods", "pine");
  z.moisture = 0.1f;  // pine needs 0.3..0.8
  check(contains(eco::add_zone(&panel, z),
                 "EcologyZoneMoistureOutsideSpecies"),
        "zone moisture outside species named");
  z = zone("high-woods", "pine");
  z.elevation_max_m = 3000.0f;  // pine caps at 1500
  check(contains(eco::add_zone(&panel, z),
                 "EcologyZoneElevationOutsideSpecies"),
        "zone elevation outside species named");
  z = zone("winter-woods", "pine");  // pine active summer
  z.season = eco::Season::Winter;
  check(contains(eco::add_zone(&panel, z),
                 "EcologyZoneSeasonMismatch") &&
            contains(eco::add_zone(&panel, z),
                     "species_season=summer"),
        "zone season mismatch named");
  z = zone("dense-woods", "pine");
  z.density_scale = 2.0f;  // 800 > cap 625
  check(contains(eco::add_zone(&panel, z),
                 "EcologyZoneDensityOverSpacingCap"),
        "zone scaled density over cap named");
  check(panel == before,
        "refused zone adds leave panel untouched");
  check(near(eco::zone_area_m2(*panel.find_zone("north-woods")),
             10000.0),
        "zone area arithmetic");
}

void test_ecology_panel_transactions() {
  eco::EcologyPanel panel = sample_ecology_panel();
  const eco::EcologyPanel before = panel;
  check(contains(eco::add_species(&panel, pine()),
                 "EcologySpeciesIdDuplicate"),
        "duplicate species id named");
  check(contains(eco::add_zone(&panel,
                               zone("meadow", "pine")),
                 "EcologyZoneIdDuplicate"),
        "duplicate zone id named");
  eco::Species broken = pine();
  broken.id = "broken-pine";
  broken.density_per_hectare = 9999.0f;
  check(contains(eco::add_species(&panel, broken),
                 "EcologyDensityOverSpacingCap"),
        "add broken species named");
  check(panel == before,
        "refused species adds leave panel untouched");
  // Narrowing pine moisture strands the existing zone.
  eco::Species narrow = pine();
  narrow.moisture_min = 0.6f;  // zone moisture is 0.5
  check(contains(eco::update_species(&panel, narrow),
                 "EcologyZoneMoistureOutsideSpecies"),
        "update stranding zone named");
  check(panel == before, "refused species update leaves panel");
  eco::Species taller = pine();
  taller.mature_height_m = 24.0f;
  check(eco::update_species(&panel, taller).empty(),
        "update species ok");
  check(near(panel.find_species("pine")->mature_height_m, 24.0),
        "update species applied");
  check(contains(eco::update_species(&panel, flower()),
                 "EcologySpeciesUnknown"),
        "update unknown species named");
  check(contains(eco::remove_species(&panel, "pine"),
                 "EcologySpeciesInUseByZone") &&
            contains(eco::remove_species(&panel, "pine"),
                     "zone_id=north-woods"),
        "remove species in use named");
  check(eco::remove_zone(&panel, "north-woods").empty(),
        "remove zone ok");
  check(eco::remove_species(&panel, "pine").empty(),
        "remove species ok after zone gone");
  check(contains(eco::remove_species(&panel, "pine"),
                 "EcologySpeciesUnknown"),
        "remove missing species named");
  check(contains(eco::remove_zone(&panel, "north-woods"),
                 "EcologyZoneUnknown"),
        "remove missing zone named");
  eco::EcologyPanel applied = sample_ecology_panel();
  applied.applied_to_scene = true;
  check(contains(eco::validate_panel(applied),
                 "EcologyAppliedToSceneInDataLayer"),
        "applied-to-scene claim in data layer named");
  check(contains(eco::apply_to_scene(panel),
                 "EcologyApplyToSceneRefused") &&
            contains(eco::apply_to_scene(panel),
                     "applied_to_scene=false") &&
            contains(eco::apply_to_scene(panel), "NOT_VERIFIED"),
        "apply to scene refused in data layer");
  const eco::EcologyPanel sample = sample_ecology_panel();
  check(contains(eco::describe_panel(sample), "NOT_VERIFIED") &&
            contains(eco::describe_panel(sample),
                     "applied_to_scene=false") &&
            contains(eco::describe_panel(sample), "trees=1") &&
            contains(eco::describe_panel(sample), "zones=2"),
        "ecology describe carries caliber");
  check(!eco::kRealEcologySimulationVerified &&
            !eco::kRealWindowVerified,
        "ecology verified flags false");
}

void test_ecology_scatter_preview() {
  const eco::EcologyPanel panel = sample_ecology_panel();
  const eco::ScatterPreview woods =
      eco::preview_scatter(panel, "north-woods", 42);
  check(woods.ok() && !woods.applied_to_scene,
        "scatter preview ok, not applied");
  check(woods.instance_count == 400,
        "scatter count 1 ha at 400/ha");
  check(near(woods.area_m2, 10000.0) &&
            near(woods.effective_density_per_hectare, 400.0),
        "scatter preview area and density");
  const eco::ScatterPreview meadow =
      eco::preview_scatter(panel, "meadow", 42);
  check(meadow.instance_count == 5000,
        "scatter count 0.2 ha grass scaled half");
  const eco::ScatterPreview again =
      eco::preview_scatter(panel, "north-woods", 42);
  check(again.instance_count == woods.instance_count &&
            again.position_checksum == woods.position_checksum,
        "scatter preview deterministic");
  const eco::ScatterPreview reseeded =
      eco::preview_scatter(panel, "north-woods", 43);
  check(reseeded.instance_count == woods.instance_count &&
            reseeded.position_checksum != woods.position_checksum,
        "scatter seed changes positions not count");
  check(contains(eco::preview_scatter(panel, "nope", 1).error,
                 "EcologyZoneUnknown"),
        "scatter unknown zone named");
  // A huge grass zone previews over the cap: refused,
  // never truncated.
  eco::EcologyPanel big;
  (void)eco::add_species(&big, grass());
  eco::DistributionZone huge = zone("huge-meadow", "meadow-grass");
  huge.max_x_m = 10000.0f;
  huge.max_z_m = 10000.0f;  // 10000 ha at 50000/ha
  huge.moisture = 0.45f;
  check(eco::add_zone(&big, huge).empty(), "huge zone authored");
  const eco::ScatterPreview over =
      eco::preview_scatter(big, "huge-meadow", 1);
  check(contains(over.error, "EcologyScatterPreviewTooLarge") &&
            over.instance_count == 0,
        "scatter over preview cap named, not truncated");
  eco::EcologyPanel invalid = panel;
  invalid.species[0].density_per_hectare = 9999.0f;
  check(contains(
            eco::preview_scatter(invalid, "north-woods", 1).error,
            "EcologyDensityOverSpacingCap"),
        "scatter invalid panel named");
}

// ---- Building ------------------------------------------------------
namespace bld = wf::editor::building65;

bld::Component component(const std::string& id,
                         bld::ComponentKind kind,
                         bld::Material material, int x, int y,
                         int z, int sx, int sy, int sz,
                         const std::string& support = "") {
  bld::Component c;
  c.id = id;
  c.kind = kind;
  c.material = material;
  c.cell_x = x;
  c.cell_y = y;
  c.cell_z = z;
  c.size_x = sx;
  c.size_y = sy;
  c.size_z = sz;
  c.support_id = support;
  return c;
}
bld::Component foundation() {
  return component("base", bld::ComponentKind::Foundation,
                   bld::Material::Stone, 0, 0, 0, 4, 1, 4);
}
bld::BuildingPanel sample_building_panel() {
  bld::BuildingPanel panel;
  (void)bld::add_component(&panel, foundation());
  (void)bld::add_component(
      &panel, component("wall-north", bld::ComponentKind::Wall,
                        bld::Material::Wood, 0, 1, 0, 4, 2, 1,
                        "base"));
  (void)bld::add_component(
      &panel, component("wall-south", bld::ComponentKind::Wall,
                        bld::Material::Wood, 0, 1, 3, 4, 2, 1,
                        "base"));
  (void)bld::add_component(
      &panel, component("roof", bld::ComponentKind::Roof,
                        bld::Material::Thatch, 0, 3, 0, 4, 1, 4,
                        "wall-north"));
  return panel;
}

void test_building_component_validation() {
  check(bld::validate_component(foundation()).empty(),
        "foundation ok");
  bld::Component c = foundation();
  c.id = "bad id!";
  check(contains(bld::validate_component(c),
                 "BuildingComponentIdInvalid"),
        "component id named");
  c = foundation();
  c.material = bld::Material::Glass;
  check(contains(bld::validate_component(c),
                 "BuildingMaterialContradiction") &&
            contains(bld::validate_component(c),
                     "kind=foundation") &&
            contains(bld::validate_component(c),
                     "material=glass"),
        "glass foundation named");
  c = component("beam", bld::ComponentKind::Beam,
                bld::Material::Thatch, 0, 0, 0, 4, 1, 1);
  check(contains(bld::validate_component(c),
                 "BuildingMaterialContradiction"),
        "thatch beam named");
  c = component("window", bld::ComponentKind::Window,
                bld::Material::Glass, 0, 0, 0, 1, 1, 1);
  check(bld::validate_component(c).empty(), "glass window ok");
  c = foundation();
  c.cell_y = -1;
  check(contains(bld::validate_component(c),
                 "BuildingCellOutOfRange") &&
            contains(bld::validate_component(c), "cell_y"),
        "negative cell_y named");
  c = foundation();
  c.size_x = 0;
  check(contains(bld::validate_component(c),
                 "BuildingSizeOutOfRange"),
        "zero size named");
  c = foundation();
  c.rotation_deg = 45;
  check(contains(bld::validate_component(c),
                 "BuildingRotationNotQuarterTurn"),
        "45 degree rotation named");
  c = foundation();
  c.cell_y = 1;
  c.support_id = "other";
  check(contains(bld::validate_component(c),
                 "BuildingFoundationNotOnGround"),
        "raised foundation named");
  c = component("door", bld::ComponentKind::Door,
                bld::Material::Wood, 0, 0, 0, 1, 1, 1);
  check(contains(bld::validate_component(c),
                 "BuildingDoorTooShort"),
        "one-cell door named");
  c = component("stair", bld::ComponentKind::Stair,
                bld::Material::Wood, 0, 0, 0, 1, 1, 1);
  check(contains(bld::validate_component(c),
                 "BuildingStairTooShort"),
        "one-cell stair named");
  c = component("wall", bld::ComponentKind::Wall,
                bld::Material::Wood, 0, 2, 0, 4, 2, 1);
  check(contains(bld::validate_component(c),
                 "BuildingUnsupported"),
        "raised wall without support named");
  c = component("wall", bld::ComponentKind::Wall,
                bld::Material::Wood, 0, 0, 0, 4, 2, 1, "base");
  check(contains(bld::validate_component(c),
                 "BuildingGroundComponentHasSupport"),
        "ground wall with support named");
  c = component("wall", bld::ComponentKind::Wall,
                bld::Material::Wood, 0, 1, 0, 4, 2, 1, "wall");
  check(contains(bld::validate_component(c),
                 "BuildingSupportSelf"),
        "self support named");
  check(std::string(bld::component_kind_name(
            bld::ComponentKind::Roof)) == "roof" &&
            std::string(bld::material_name(bld::Material::Thatch)) ==
                "thatch",
        "building enum names");
  bld::Component rotated = component(
      "beam", bld::ComponentKind::Beam, bld::Material::Wood, 0, 0,
      0, 4, 1, 1);
  rotated.rotation_deg = 90;
  check(bld::footprint_x(rotated) == 1 &&
            bld::footprint_z(rotated) == 4 &&
            bld::top_cell(rotated) == 1 &&
            bld::volume_cells(rotated) == 4,
        "rotated footprint arithmetic");
}

void test_building_structure_validation() {
  bld::BuildingPanel panel = sample_building_panel();
  check(bld::validate_panel(panel).empty(),
        "sample building valid");
  check(panel.components.size() == 4, "sample building count");
  const bld::BuildingPanel before = panel;
  check(contains(bld::add_component(
                     &panel,
                     component("wall-north",
                               bld::ComponentKind::Wall,
                               bld::Material::Wood, 0, 1, 1, 4,
                               2, 1, "base")),
                 "BuildingComponentIdDuplicate"),
        "duplicate component id named");
  check(contains(bld::add_component(
                     &panel,
                     component("wall-mid",
                               bld::ComponentKind::Wall,
                               bld::Material::Wood, 0, 1, 0, 4,
                               2, 1, "base")),
                 "BuildingComponentOverlap") &&
            contains(bld::add_component(
                         &panel,
                         component("wall-mid",
                                   bld::ComponentKind::Wall,
                                   bld::Material::Wood, 0, 1, 0,
                                   4, 2, 1, "base")),
                     "id=wall-north:other_id=wall-mid"),
        "overlapping wall named with other id");
  check(contains(bld::add_component(
                     &panel,
                     component("attic",
                               bld::ComponentKind::Floor,
                               bld::Material::Wood, 0, 4, 0, 4,
                               1, 4, "ghost")),
                 "BuildingSupportUnknown") &&
            contains(bld::add_component(
                         &panel,
                         component("attic",
                                   bld::ComponentKind::Floor,
                                   bld::Material::Wood, 0, 4, 0,
                                   4, 1, 4, "ghost")),
                     "support_id=ghost"),
        "dangling support named");
  check(contains(bld::add_component(
                     &panel,
                     component("attic",
                               bld::ComponentKind::Floor,
                               bld::Material::Wood, 0, 5, 0, 4,
                               1, 4, "roof")),
                 "BuildingSupportTopMismatch"),
        "floating floor above support top named");
  check(contains(bld::add_component(
                     &panel,
                     component("balcony",
                               bld::ComponentKind::Floor,
                               bld::Material::Wood, 10, 1, 10,
                               2, 1, 2, "base")),
                 "BuildingSupportFootprintDisjoint"),
        "support footprint disjoint named");
  check(panel == before,
        "refused component adds leave panel untouched");
  // Roof resting on a door.
  bld::BuildingPanel door_panel;
  (void)bld::add_component(&door_panel, foundation());
  (void)bld::add_component(
      &door_panel,
      component("door", bld::ComponentKind::Door,
                 bld::Material::Wood, 0, 1, 0, 1, 2, 1, "base"));
  check(contains(bld::add_component(
                     &door_panel,
                     component("roof", bld::ComponentKind::Roof,
                               bld::Material::Thatch, 0, 3, 0, 4,
                               1, 4, "door")),
                 "BuildingRoofSupportContradiction"),
        "roof on door named");
  // Window resting on the sample roof.
  check(contains(bld::add_component(
                     &panel,
                     component("skylight",
                               bld::ComponentKind::Window,
                               bld::Material::Glass, 0, 4, 0, 1,
                               1, 1, "roof")),
                 "BuildingOpeningOnRoof"),
        "window on roof named");
  // No foundation at all.
  bld::BuildingPanel bare;
  check(contains(bld::add_component(
                     &bare,
                     component("wall", bld::ComponentKind::Wall,
                               bld::Material::Wood, 0, 0, 0, 4,
                               2, 1)),
                 "BuildingNoFoundation"),
        "building without foundation named");
  check(bare.components.empty(),
        "refused first wall leaves panel empty");
  // Slender tower on a one-cell foundation.
  bld::BuildingPanel tower;
  (void)bld::add_component(
      &tower, component("base", bld::ComponentKind::Foundation,
                        bld::Material::Concrete, 0, 0, 0, 1, 1,
                        1));
  check(contains(bld::add_component(
                     &tower,
                     component("spire",
                               bld::ComponentKind::Column,
                               bld::Material::Steel, 0, 1, 0, 1,
                               20, 1, "base")),
                 "BuildingTooSlender"),
        "slender tower named");
  // Rotated overlap: a 90-degree wall runs along z.
  bld::BuildingPanel rotated_panel;
  (void)bld::add_component(&rotated_panel, foundation());
  bld::Component turned = component(
      "wall-turned", bld::ComponentKind::Wall,
      bld::Material::Wood, 0, 1, 0, 4, 1, 1, "base");
  turned.rotation_deg = 90;
  check(bld::add_component(&rotated_panel, turned).empty(),
        "rotated wall ok");
  check(contains(bld::add_component(
                     &rotated_panel,
                     component("post", bld::ComponentKind::Column,
                               bld::Material::Wood, 0, 1, 3, 1,
                               1, 1, "base")),
                 "BuildingComponentOverlap"),
        "overlap through rotated footprint named");
}

void test_building_panel_transactions_and_report() {
  bld::BuildingPanel panel = sample_building_panel();
  check(contains(bld::set_snap_grid(&panel, 0.0f),
                 "BuildingSnapGridOutOfRange"),
        "snap grid zero named");
  check(contains(bld::set_snap_grid(&panel, kNan),
                 "BuildingSnapGridOutOfRange"),
        "snap grid nan named");
  check(bld::set_snap_grid(&panel, 0.5f).empty(),
        "set snap grid ok");
  const bld::BuildingReport report = bld::report_building(panel);
  check(report.ok() && !report.built,
        "building report ok, not built");
  check(report.component_count == 4 &&
            report.foundation_count == 1 &&
            report.foundation_footprint_cells == 16 &&
            report.max_top_cell == 4,
        "building report counts");
  check(near(report.height_m, 2.0) &&
            near(report.slenderness, 1.0) &&
            !report.slenderness_warning,
        "building report height and slenderness");
  check(report.material_bill.size() == 3 &&
            report.material_bill[0].material ==
                bld::Material::Wood &&
            report.material_bill[1].material ==
                bld::Material::Stone &&
            report.material_bill[2].material ==
                bld::Material::Thatch,
        "material bill deterministic order");
  check(report.material_bill[0].component_count == 2 &&
            report.material_bill[0].volume_cells == 16 &&
            near(report.material_bill[0].volume_m3, 2.0),
        "material bill wood volume at half-metre grid");
  check(report.material_bill[1].volume_cells == 16 &&
            report.material_bill[2].volume_cells == 16,
        "material bill stone and thatch volumes");
  float x = 0.0f, y = 0.0f, z = 0.0f;
  bld::world_position_m(panel, *panel.find_component("roof"), &x,
                        &y, &z);
  check(near(x, 0.0) && near(y, 1.5) && near(z, 0.0),
        "world position on snap grid");
  const bld::BuildingPanel before = panel;
  bld::Component moved = *panel.find_component("wall-south");
  moved.cell_z = 0;  // onto wall-north
  check(contains(bld::update_component(&panel, moved),
                 "BuildingComponentOverlap"),
        "update into overlap named");
  check(panel == before, "refused update leaves panel");
  bld::Component brick = *panel.find_component("wall-south");
  brick.material = bld::Material::Brick;
  check(bld::update_component(&panel, brick).empty(),
        "update component ok");
  check(panel.find_component("wall-south")->material ==
            bld::Material::Brick,
        "update component applied");
  check(contains(bld::update_component(
                     &panel,
                     component("ghost", bld::ComponentKind::Wall,
                               bld::Material::Wood, 0, 0, 0, 1,
                               1, 1)),
                 "BuildingComponentUnknown"),
        "update unknown component named");
  check(contains(bld::remove_component(&panel, "base"),
                 "BuildingComponentInUseAsSupport"),
        "remove supporting foundation named");
  check(contains(bld::remove_component(&panel, "wall-north"),
                 "BuildingComponentInUseAsSupport") &&
            contains(bld::remove_component(&panel, "wall-north"),
                     "component_id=roof"),
        "remove wall under roof named");
  check(bld::remove_component(&panel, "roof").empty(),
        "remove roof ok");
  check(contains(bld::remove_component(&panel, "roof"),
                 "BuildingComponentUnknown"),
        "remove missing component named");
  bld::BuildingPanel built = sample_building_panel();
  built.built = true;
  check(contains(bld::validate_panel(built),
                 "BuildingBuiltInDataLayer"),
        "built claim in data layer named");
  check(contains(bld::build(panel), "BuildingBuildRefused") &&
            contains(bld::build(panel), "built=false") &&
            contains(bld::build(panel), "NOT_VERIFIED"),
        "build refused in data layer");
  check(contains(bld::describe_panel(panel), "NOT_VERIFIED") &&
            contains(bld::describe_panel(panel), "built=false") &&
            contains(bld::describe_panel(panel), "walls=2"),
        "building describe carries caliber");
  check(!bld::kRealBuildingPlacementVerified &&
            !bld::kRealWindowVerified,
        "building verified flags false");
  const bld::BuildingReport empty =
      bld::report_building(bld::BuildingPanel{});
  check(empty.ok() && empty.material_bill.empty() &&
            empty.max_top_cell == 0,
        "empty building report ok");
}

// ---- Replay / photo ------------------------------------------------
namespace rpl = wf::editor::replay65;

rpl::Bookmark bookmark(const std::string& id, double time) {
  rpl::Bookmark entry;
  entry.id = id;
  entry.time_seconds = time;
  entry.label = "标记 " + id;
  return entry;
}
rpl::ReplayPanel sample_replay_panel() {
  rpl::ReplayPanel panel;
  panel.replay.trim_start_seconds = 10.0;
  panel.replay.trim_end_seconds = 110.0;
  panel.replay.playback_speed = 0.5f;
  panel.replay.loop = true;
  (void)rpl::add_bookmark(&panel, bookmark("start", 10.0));
  (void)rpl::add_bookmark(&panel, bookmark("peak", 60.0));
  (void)rpl::add_bookmark(&panel, bookmark("end", 110.0));
  return panel;
}

void test_replay_field_validation() {
  rpl::ReplaySettings replay;
  check(rpl::validate_replay(replay).empty(),
        "replay default ok");
  replay.duration_seconds = 0.0;
  check(contains(rpl::validate_replay(replay),
                 "ReplayFieldOutOfRange") &&
            contains(rpl::validate_replay(replay),
                     "duration_seconds"),
        "duration zero named");
  replay = rpl::ReplaySettings{};
  replay.tick_rate_hz = 0;
  check(contains(rpl::validate_replay(replay), "tick_rate_hz"),
        "tick rate zero named");
  replay = rpl::ReplaySettings{};
  replay.trim_start_seconds = 130.0;
  check(contains(rpl::validate_replay(replay),
                 "ReplayTrimOutOfRange"),
        "trim start past duration named");
  replay = rpl::ReplaySettings{};
  replay.trim_start_seconds = 60.0;
  replay.trim_end_seconds = 60.0;
  check(contains(rpl::validate_replay(replay),
                 "ReplayTrimInverted"),
        "empty trim range named");
  replay = rpl::ReplaySettings{};
  replay.playback_speed = 32.0f;
  check(contains(rpl::validate_replay(replay), "playback_speed"),
        "playback speed over cap named");
  replay = rpl::ReplaySettings{};
  replay.playback_speed = kNan;
  check(contains(rpl::validate_replay(replay), "playback_speed"),
        "playback speed nan named");
  replay = rpl::ReplaySettings{};
  replay.tick_rate_hz = 30;
  replay.playback_speed = 0.25f;
  check(contains(rpl::validate_replay(replay),
                 "ReplaySlowMotionTickRateTooLow"),
        "slow motion on low tick rate named");
  replay.tick_rate_hz = 120;
  check(rpl::validate_replay(replay).empty(),
        "slow motion on high tick rate ok");
  replay.playback_speed = 4.0f;
  replay.tick_rate_hz = 30;
  check(rpl::validate_replay(replay).empty(),
        "fast playback on low tick rate ok");
}

void test_replay_bookmark_transactions() {
  rpl::ReplayPanel panel = sample_replay_panel();
  check(rpl::validate_panel(panel).empty(),
        "sample replay panel valid");
  check(panel.bookmarks.size() == 3, "sample bookmark count");
  const rpl::ReplayPanel before = panel;
  check(contains(rpl::add_bookmark(&panel, bookmark("peak", 70.0)),
                 "ReplayBookmarkIdDuplicate"),
        "duplicate bookmark id named");
  check(contains(rpl::add_bookmark(&panel, bookmark("other", 60.0)),
                 "ReplayBookmarkTimeDuplicate"),
        "duplicate bookmark time named");
  check(contains(rpl::add_bookmark(&panel, bookmark("late", 121.0)),
                 "ReplayBookmarkTimeOutOfRange") &&
            contains(rpl::add_bookmark(&panel,
                                       bookmark("late", 121.0)),
                     "bookmark_id=late"),
        "bookmark past duration named");
  rpl::Bookmark unlabelled = bookmark("blank", 30.0);
  unlabelled.label.clear();
  check(contains(rpl::add_bookmark(&panel, unlabelled),
                 "ReplayBookmarkLabelInvalid"),
        "bookmark without label named");
  check(panel == before,
        "refused bookmark adds leave panel untouched");
  // Shrinking the duration strands existing bookmarks.
  rpl::ReplaySettings shorter = panel.replay;
  shorter.duration_seconds = 90.0;
  shorter.trim_end_seconds = 90.0;
  check(contains(rpl::set_replay(&panel, shorter),
                 "ReplayBookmarkTimeOutOfRange"),
        "set replay stranding bookmark named");
  check(panel == before, "refused set_replay leaves panel");
  rpl::ReplaySettings faster = panel.replay;
  faster.playback_speed = 2.0f;
  check(rpl::set_replay(&panel, faster).empty(),
        "set replay ok");
  check(near(panel.replay.playback_speed, 2.0),
        "set replay applied");
  rpl::Bookmark moved = bookmark("peak", 65.0);
  check(rpl::update_bookmark(&panel, moved).empty(),
        "update bookmark ok");
  check(near(panel.find_bookmark("peak")->time_seconds, 65.0),
        "update bookmark applied");
  check(contains(rpl::update_bookmark(&panel,
                                      bookmark("ghost", 1.0)),
                 "ReplayBookmarkUnknown"),
        "update unknown bookmark named");
  check(rpl::remove_bookmark(&panel, "end").empty(),
        "remove bookmark ok");
  check(contains(rpl::remove_bookmark(&panel, "end"),
                 "ReplayBookmarkUnknown"),
        "remove missing bookmark named");
}

void test_photo_field_validation() {
  rpl::PhotoSettings photo;
  check(rpl::validate_photo(photo).empty(), "photo default ok");
  check(near(rpl::exposure_value(photo), 13.97, 0.01),
        "exposure value arithmetic f8 1/250 iso100");
  photo.exposure_ev = 6.0f;
  check(contains(rpl::validate_photo(photo),
                 "PhotoFieldOutOfRange") &&
            contains(rpl::validate_photo(photo), "exposure_ev"),
        "exposure compensation over range named");
  photo = rpl::PhotoSettings{};
  photo.aperture_f = 0.5f;
  check(contains(rpl::validate_photo(photo), "aperture_f"),
        "aperture below lens floor named");
  photo = rpl::PhotoSettings{};
  photo.shutter_seconds = 120.0;
  check(contains(rpl::validate_photo(photo), "shutter_seconds"),
        "shutter too slow named");
  photo = rpl::PhotoSettings{};
  photo.iso = 10;
  check(contains(rpl::validate_photo(photo), "iso"),
        "iso below floor named");
  photo = rpl::PhotoSettings{};
  photo.focal_length_mm = kInf;
  check(contains(rpl::validate_photo(photo), "focal_length_mm"),
        "focal length inf named");
  photo = rpl::PhotoSettings{};
  photo.resolution_width_px = 8;
  check(contains(rpl::validate_photo(photo),
                 "resolution_width_px"),
        "resolution width too small named");
  check(std::string(rpl::scene_light_name(
            rpl::SceneLight::Night)) == "night" &&
            std::string(rpl::composition_grid_name(
                rpl::CompositionGrid::RuleOfThirds)) ==
                "rule_of_thirds" &&
            std::string(rpl::aspect_ratio_name(
                rpl::AspectRatio::SixteenNine)) == "16:9",
        "photo enum names");
}

void test_photo_contradictions() {
  // Daylight settings claimed as night.
  rpl::PhotoSettings photo;
  photo.scene_light = rpl::SceneLight::Night;
  check(contains(rpl::validate_photo(photo),
                 "PhotoExposureLightMismatch") &&
            contains(rpl::validate_photo(photo),
                     "scene_light=night") &&
            contains(rpl::validate_photo(photo), "ev_band="),
        "daylight triangle at night named");
  // A real night triangle.
  photo.aperture_f = 2.8f;
  photo.shutter_seconds = 1.0 / 30.0;
  photo.iso = 3200;
  check(rpl::validate_photo(photo).empty(), "night triangle ok");
  check(near(rpl::exposure_value(photo), 2.88, 0.01),
        "night exposure value arithmetic");
  // Exposure compensation moves the triangle.
  photo = rpl::PhotoSettings{};
  photo.exposure_ev = 3.0f;  // EV 13.97 - 3 = 10.97 < 11
  check(contains(rpl::validate_photo(photo),
                 "PhotoExposureLightMismatch"),
        "compensation pushing out of band named");
  photo.exposure_ev = 2.0f;
  check(rpl::validate_photo(photo).empty(),
        "compensation inside band ok");
  // Aspect vs resolution.
  photo = rpl::PhotoSettings{};
  photo.resolution_width_px = 3000;
  photo.resolution_height_px = 3000;
  check(contains(rpl::validate_photo(photo),
                 "PhotoAspectResolutionMismatch") &&
            contains(rpl::validate_photo(photo), "aspect=16:9"),
        "square resolution as 16:9 named");
  photo.aspect = rpl::AspectRatio::Square;
  check(rpl::validate_photo(photo).empty(), "square aspect ok");
  // Composition grid opacity.
  photo = rpl::PhotoSettings{};
  photo.grid = rpl::CompositionGrid::None;  // opacity still 0.5
  check(contains(rpl::validate_photo(photo),
                 "PhotoGridOpacityContradiction") &&
            contains(rpl::validate_photo(photo), "grid=none"),
        "opacity without grid named");
  photo.grid_opacity = 0.0f;
  check(rpl::validate_photo(photo).empty(), "no grid ok");
  photo.grid = rpl::CompositionGrid::GoldenRatio;
  check(contains(rpl::validate_photo(photo),
                 "PhotoGridOpacityContradiction") &&
            contains(rpl::validate_photo(photo),
                     "grid=golden_ratio"),
        "grid without opacity named");
  // Focus inside the lens minimum.
  photo = rpl::PhotoSettings{};
  photo.focal_length_mm = 600.0f;  // minimum focus 6 m
  photo.focus_distance_m = 2.0f;
  check(contains(rpl::validate_photo(photo),
                 "PhotoFocusInsideMinimum") &&
            contains(rpl::validate_photo(photo),
                     "min_focus_distance_m=6"),
        "focus inside minimum named");
  photo.focus_distance_m = 20.0f;
  check(rpl::validate_photo(photo).empty(),
        "telephoto focus beyond minimum ok");
  check(near(rpl::min_focus_distance_m(photo), 6.0),
        "minimum focus arithmetic");
}

void test_replay_preview_and_caliber() {
  const rpl::ReplayPanel panel = sample_replay_panel();
  const rpl::TimelinePreview mid = rpl::preview_at(panel, 60.0);
  check(mid.ok() && !mid.executed && !mid.captured,
        "preview ok, not executed or captured");
  check(mid.frame_index == 3600 && mid.total_frames == 7200,
        "preview frame index arithmetic");
  check(near(mid.trim_progress, 0.5),
        "preview trim progress arithmetic");
  check(near(mid.wall_seconds_from_trim_start, 100.0),
        "preview wall seconds at half speed");
  check(mid.nearest_bookmark_id == "peak" &&
            near(mid.nearest_bookmark_distance_seconds, 0.0),
        "preview nearest bookmark at peak");
  const rpl::TimelinePreview tie = rpl::preview_at(panel, 35.0);
  check(tie.nearest_bookmark_id == "start" &&
            near(tie.nearest_bookmark_distance_seconds, 25.0),
        "preview nearest tie breaks to earlier bookmark");
  const rpl::TimelinePreview again = rpl::preview_at(panel, 60.0);
  check(again.frame_index == mid.frame_index &&
            again.nearest_bookmark_id == mid.nearest_bookmark_id,
        "preview deterministic");
  check(contains(rpl::preview_at(panel, 5.0).error,
                 "ReplayPreviewOutsideTrim"),
        "preview before trim named");
  check(contains(rpl::preview_at(panel, 115.0).error,
                 "ReplayPreviewOutsideTrim"),
        "preview after trim named");
  check(contains(rpl::preview_at(panel, 121.0).error,
                 "ReplayPreviewTimeOutOfRange"),
        "preview past duration named");
  check(contains(
            rpl::preview_at(panel,
                            std::numeric_limits<double>::quiet_NaN())
                .error,
            "ReplayPreviewTimeOutOfRange"),
        "preview nan named");
  rpl::ReplayPanel no_bookmarks;
  const rpl::TimelinePreview bare =
      rpl::preview_at(no_bookmarks, 30.0);
  check(bare.ok() && bare.nearest_bookmark_id.empty() &&
            bare.frame_index == 1800,
        "preview without bookmarks ok");
  // Transactional photo edit + caliber refusals.
  rpl::ReplayPanel edited = panel;
  rpl::PhotoSettings night = edited.photo;
  night.scene_light = rpl::SceneLight::Night;
  const rpl::ReplayPanel edited_before = edited;
  check(contains(rpl::set_photo(&edited, night),
                 "PhotoExposureLightMismatch"),
        "set mismatched photo named");
  check(edited == edited_before, "refused set_photo leaves panel");
  night.aperture_f = 2.8f;
  night.shutter_seconds = 1.0 / 30.0;
  night.iso = 3200;
  night.grid = rpl::CompositionGrid::Diagonal;
  check(rpl::set_photo(&edited, night).empty(), "set photo ok");
  check(edited.photo.scene_light == rpl::SceneLight::Night &&
            !edited.captured,
        "set photo applied, not captured");
  rpl::ReplayPanel executed = panel;
  executed.executed = true;
  check(contains(rpl::validate_panel(executed),
                 "ReplayExecutedInDataLayer"),
        "executed claim in data layer named");
  rpl::ReplayPanel captured = panel;
  captured.captured = true;
  check(contains(rpl::validate_panel(captured),
                 "PhotoCapturedInDataLayer"),
        "captured claim in data layer named");
  check(contains(rpl::play(panel), "ReplayPlayRefused") &&
            contains(rpl::play(panel), "executed=false") &&
            contains(rpl::play(panel), "NOT_VERIFIED"),
        "play refused in data layer");
  check(contains(rpl::capture(panel), "PhotoCaptureRefused") &&
            contains(rpl::capture(panel), "captured=false") &&
            contains(rpl::capture(panel), "3840x2160"),
        "capture refused in data layer");
  check(contains(rpl::describe_panel(panel), "NOT_VERIFIED") &&
            contains(rpl::describe_panel(panel),
                     "executed=false") &&
            contains(rpl::describe_panel(panel),
                     "captured=false") &&
            contains(rpl::describe_panel(panel), "bookmarks=3"),
        "replay describe carries caliber");
  check(!rpl::kRealReplayVerified && !rpl::kRealCaptureVerified &&
            !rpl::kRealWindowVerified,
        "replay verified flags false");
}

}  // namespace

int main() {
  test_ecology_species_validation();
  test_ecology_species_contradictions();
  test_ecology_zone_validation();
  test_ecology_panel_transactions();
  test_ecology_scatter_preview();
  test_building_component_validation();
  test_building_structure_validation();
  test_building_panel_transactions_and_report();
  test_replay_field_validation();
  test_replay_bookmark_transactions();
  test_photo_field_validation();
  test_photo_contradictions();
  test_replay_preview_and_caliber();
  std::printf("editor65 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
