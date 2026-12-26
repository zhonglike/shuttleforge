#pragma once

// Shuttleforge editor step 15 (sixty-fifth cut,
// 2026-12-26): ecology / vegetation panel, data
// layer. Species (tree / shrub / grass / flower /
// aquatic) carry density, minimum spacing, growth
// parameters (mature height, growth rate, lifespan),
// moisture / elevation / temperature tolerances,
// sunlight need, active season and foliage kind;
// distribution zones place one species in an axis
// aligned rectangle with its own elevation band,
// moisture, season and density scale. Every field
// is range-checked and cross-field contradictions
// are refused by name (density above what the
// spacing allows, a grass taller than a shrub, a
// flower active in winter, a deciduous species
// active all year, growth that cannot reach mature
// height within the lifespan, a zone outside its
// species' moisture / elevation / season envelope,
// a zone referencing a missing species). Edits are
// transactional: a refused edit leaves the panel
// untouched, and removing a species still used by
// a zone is refused by name. preview_scatter gives
// a deterministic instance count and position
// checksum for one zone from a seed, for authoring
// preview only.
//
// Caliber, in plain fields: applied_to_scene=false
// everywhere. Nothing here scatters instances into
// a scene, runs an ecology simulation, or writes
// files; apply_to_scene is refused by name.
// Header-only; real-window panel rendering and
// real ecology simulation NOT_VERIFIED.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace wf::editor::ecology65 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealEcologySimulationVerified = false;
inline constexpr std::size_t kMaxSpecies = 512;
inline constexpr std::size_t kMaxZones = 1024;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr float kMaxDensityPerHectare = 1000000.0f;
inline constexpr float kMaxSpacingM = 1000.0f;
inline constexpr float kMaxHeightM = 150.0f;
inline constexpr float kMaxGrowthRateMPerYear = 20.0f;
inline constexpr float kMaxLifespanYears = 10000.0f;
inline constexpr float kMinElevationM = -500.0f;
inline constexpr float kMaxElevationM = 9000.0f;
inline constexpr float kMinTemperatureC = -80.0f;
inline constexpr float kMaxTemperatureC = 80.0f;
inline constexpr float kMaxZoneSideM = 100000.0f;
inline constexpr float kMaxDensityScale = 4.0f;
inline constexpr float kAquaticMinMoisture = 0.7f;
inline constexpr std::uint64_t kMaxPreviewInstances = 1000000;

enum class SpeciesKind { Tree, Shrub, Grass, Flower, Aquatic };

inline const char* species_kind_name(SpeciesKind kind) {
  switch (kind) {
    case SpeciesKind::Tree: return "tree";
    case SpeciesKind::Shrub: return "shrub";
    case SpeciesKind::Grass: return "grass";
    case SpeciesKind::Flower: return "flower";
    case SpeciesKind::Aquatic: return "aquatic";
  }
  return "unknown";
}

// Per-kind mature-height authoring caps, metres. A
// "grass" authored taller than the cap is a kind
// typo, refused rather than scattered as authored.
inline float height_cap_m(SpeciesKind kind) {
  switch (kind) {
    case SpeciesKind::Tree: return 120.0f;
    case SpeciesKind::Shrub: return 8.0f;
    case SpeciesKind::Grass: return 3.0f;
    case SpeciesKind::Flower: return 3.0f;
    case SpeciesKind::Aquatic: return 6.0f;
  }
  return 0.0f;
}

enum class Season { Spring, Summer, Autumn, Winter, AllYear };

inline const char* season_name(Season season) {
  switch (season) {
    case Season::Spring: return "spring";
    case Season::Summer: return "summer";
    case Season::Autumn: return "autumn";
    case Season::Winter: return "winter";
    case Season::AllYear: return "all_year";
  }
  return "unknown";
}

enum class Foliage { Evergreen, Deciduous, None };

inline const char* foliage_name(Foliage foliage) {
  switch (foliage) {
    case Foliage::Evergreen: return "evergreen";
    case Foliage::Deciduous: return "deciduous";
    case Foliage::None: return "none";
  }
  return "unknown";
}

struct Species {
  std::string id;
  SpeciesKind kind = SpeciesKind::Tree;
  // Authored scatter density before zone scaling.
  float density_per_hectare = 400.0f;
  float min_spacing_m = 4.0f;
  float mature_height_m = 18.0f;
  float growth_rate_m_per_year = 0.6f;
  float lifespan_years = 120.0f;
  // Tolerated moisture fraction band in [0, 1].
  float moisture_min = 0.3f;
  float moisture_max = 0.8f;
  float elevation_min_m = 0.0f;
  float elevation_max_m = 1500.0f;
  float temperature_min_c = -20.0f;
  float temperature_max_c = 35.0f;
  // Sunlight need fraction in [0, 1].
  float sunlight_need = 0.7f;
  // Season the species is active / in bloom.
  Season season = Season::Summer;
  Foliage foliage = Foliage::Deciduous;
  bool operator==(const Species& o) const {
    return id == o.id && kind == o.kind &&
           density_per_hectare == o.density_per_hectare &&
           min_spacing_m == o.min_spacing_m &&
           mature_height_m == o.mature_height_m &&
           growth_rate_m_per_year == o.growth_rate_m_per_year &&
           lifespan_years == o.lifespan_years &&
           moisture_min == o.moisture_min &&
           moisture_max == o.moisture_max &&
           elevation_min_m == o.elevation_min_m &&
           elevation_max_m == o.elevation_max_m &&
           temperature_min_c == o.temperature_min_c &&
           temperature_max_c == o.temperature_max_c &&
           sunlight_need == o.sunlight_need &&
           season == o.season && foliage == o.foliage;
  }
};

struct DistributionZone {
  std::string id;
  std::string species_id;
  // Axis-aligned rectangle, metres. min < max on
  // both axes; area drives the scatter preview.
  float min_x_m = 0.0f;
  float max_x_m = 100.0f;
  float min_z_m = 0.0f;
  float max_z_m = 100.0f;
  float elevation_min_m = 10.0f;
  float elevation_max_m = 200.0f;
  // Zone moisture fraction in [0, 1].
  float moisture = 0.5f;
  Season season = Season::AllYear;
  // Multiplier on the species density, in (0, 4].
  float density_scale = 1.0f;
  bool operator==(const DistributionZone& o) const {
    return id == o.id && species_id == o.species_id &&
           min_x_m == o.min_x_m && max_x_m == o.max_x_m &&
           min_z_m == o.min_z_m && max_z_m == o.max_z_m &&
           elevation_min_m == o.elevation_min_m &&
           elevation_max_m == o.elevation_max_m &&
           moisture == o.moisture && season == o.season &&
           density_scale == o.density_scale;
  }
};

struct EcologyPanel {
  std::vector<Species> species;
  std::vector<DistributionZone> zones;
  // Plain caliber: authoring data only, never
  // scattered into scene rendering by this layer.
  bool applied_to_scene = false;
  const Species* find_species(const std::string& id) const {
    for (const Species& entry : species)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  const DistributionZone* find_zone(
      const std::string& id) const {
    for (const DistributionZone& entry : zones)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  bool operator==(const EcologyPanel& o) const {
    return species == o.species && zones == o.zones &&
           applied_to_scene == o.applied_to_scene;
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
}  // namespace detail

// Densest packing the spacing allows, per hectare:
// one instance per spacing-by-spacing square.
inline float density_cap_per_hectare(const Species& species) {
  if (!(species.min_spacing_m > 0.0f) ||
      !std::isfinite(species.min_spacing_m))
    return 0.0f;
  return 10000.0f /
         (species.min_spacing_m * species.min_spacing_m);
}

inline float years_to_mature(const Species& species) {
  if (!(species.growth_rate_m_per_year > 0.0f) ||
      !std::isfinite(species.growth_rate_m_per_year) ||
      !std::isfinite(species.mature_height_m))
    return 0.0f;
  return species.mature_height_m /
         species.growth_rate_m_per_year;
}

inline std::string validate_species(const Species& species) {
  if (!detail::valid_id(species.id))
    return "EcologySpeciesIdInvalid:id=" + species.id;
  const std::string where = "id=" + species.id;
  const auto range = [&where](const char* name, float value,
                              float lo, float hi,
                              bool exclusive_lo = false) {
    const bool bad =
        !std::isfinite(value) ||
        (exclusive_lo ? value <= lo : value < lo) || value > hi;
    if (!bad) return std::string();
    return std::string("EcologyFieldOutOfRange:") + where +
           ":" + name + "=" + detail::fmt(value) +
           ":range=" + detail::fmt(lo) + ".." +
           detail::fmt(hi) +
           (exclusive_lo ? ":exclusive_low=true" : "");
  };
  std::string err;
  if (!(err = range("density_per_hectare",
                    species.density_per_hectare, 0.0f,
                    kMaxDensityPerHectare, true))
           .empty())
    return err;
  if (!(err = range("min_spacing_m", species.min_spacing_m,
                    0.0f, kMaxSpacingM, true))
           .empty())
    return err;
  if (!(err = range("mature_height_m", species.mature_height_m,
                    0.0f, kMaxHeightM, true))
           .empty())
    return err;
  if (!(err = range("growth_rate_m_per_year",
                    species.growth_rate_m_per_year, 0.0f,
                    kMaxGrowthRateMPerYear, true))
           .empty())
    return err;
  if (!(err = range("lifespan_years", species.lifespan_years,
                    0.0f, kMaxLifespanYears, true))
           .empty())
    return err;
  if (!(err = range("moisture_min", species.moisture_min, 0.0f,
                    1.0f))
           .empty())
    return err;
  if (!(err = range("moisture_max", species.moisture_max, 0.0f,
                    1.0f))
           .empty())
    return err;
  if (!(err = range("elevation_min_m", species.elevation_min_m,
                    kMinElevationM, kMaxElevationM))
           .empty())
    return err;
  if (!(err = range("elevation_max_m", species.elevation_max_m,
                    kMinElevationM, kMaxElevationM))
           .empty())
    return err;
  if (!(err = range("temperature_min_c",
                    species.temperature_min_c, kMinTemperatureC,
                    kMaxTemperatureC))
           .empty())
    return err;
  if (!(err = range("temperature_max_c",
                    species.temperature_max_c, kMinTemperatureC,
                    kMaxTemperatureC))
           .empty())
    return err;
  if (!(err = range("sunlight_need", species.sunlight_need,
                    0.0f, 1.0f))
           .empty())
    return err;
  // Cross-field contradictions, refused by name.
  const std::string kind =
      std::string(":kind=") + species_kind_name(species.kind);
  if (species.moisture_min > species.moisture_max)
    return "EcologyBandInverted:" + where + ":band=moisture" +
           ":min=" + detail::fmt(species.moisture_min) +
           ":max=" + detail::fmt(species.moisture_max);
  if (species.elevation_min_m > species.elevation_max_m)
    return "EcologyBandInverted:" + where + ":band=elevation" +
           ":min=" + detail::fmt(species.elevation_min_m) +
           ":max=" + detail::fmt(species.elevation_max_m);
  if (species.temperature_min_c >= species.temperature_max_c)
    return "EcologyBandInverted:" + where +
           ":band=temperature:min=" +
           detail::fmt(species.temperature_min_c) + ":max=" +
           detail::fmt(species.temperature_max_c);
  if (species.mature_height_m > height_cap_m(species.kind))
    return "EcologyHeightOverKindCap:" + where + kind +
           ":mature_height_m=" +
           detail::fmt(species.mature_height_m) + ":cap_m=" +
           detail::fmt(height_cap_m(species.kind));
  const float cap = density_cap_per_hectare(species);
  if (species.density_per_hectare > cap)
    return "EcologyDensityOverSpacingCap:" + where +
           ":density_per_hectare=" +
           detail::fmt(species.density_per_hectare) +
           ":min_spacing_m=" +
           detail::fmt(species.min_spacing_m) +
           ":cap_per_hectare=" + detail::fmt(cap);
  if (years_to_mature(species) > species.lifespan_years)
    return "EcologyGrowthExceedsLifespan:" + where +
           ":years_to_mature=" +
           detail::fmt(years_to_mature(species)) +
           ":lifespan_years=" +
           detail::fmt(species.lifespan_years);
  if (species.kind == SpeciesKind::Aquatic &&
      species.moisture_min < kAquaticMinMoisture)
    return "EcologyAquaticMoistureTooLow:" + where + kind +
           ":moisture_min=" + detail::fmt(species.moisture_min) +
           ":min=" + detail::fmt(kAquaticMinMoisture);
  if (species.kind == SpeciesKind::Flower &&
      species.season == Season::Winter)
    return "EcologySeasonContradiction:" + where + kind +
           ":season=winter:expected=spring_or_summer";
  const bool woody = species.kind == SpeciesKind::Tree ||
                     species.kind == SpeciesKind::Shrub;
  if (woody && species.foliage == Foliage::None)
    return "EcologyFoliageContradiction:" + where + kind +
           ":foliage=none:expected=evergreen_or_deciduous";
  if (!woody && species.foliage != Foliage::None)
    return "EcologyFoliageContradiction:" + where + kind +
           ":foliage=" + foliage_name(species.foliage) +
           ":expected=none";
  if (species.foliage == Foliage::Deciduous &&
      species.season == Season::AllYear)
    return "EcologySeasonContradiction:" + where +
           ":foliage=deciduous:season=all_year"
           ":expected=spring_or_summer_or_autumn";
  return "";
}

// Single-zone fields only; the species envelope is
// checked in validate_panel.
inline std::string validate_zone(const DistributionZone& zone) {
  if (!detail::valid_id(zone.id))
    return "EcologyZoneIdInvalid:id=" + zone.id;
  const std::string where = "zone_id=" + zone.id;
  if (!detail::valid_id(zone.species_id))
    return "EcologyZoneSpeciesIdInvalid:" + where +
           ":species_id=" + zone.species_id;
  const auto finite = [&where](const char* name, float value) {
    if (std::isfinite(value)) return std::string();
    return std::string("EcologyFieldOutOfRange:") + where +
           ":" + name + "=" + detail::fmt(value);
  };
  std::string err;
  if (!(err = finite("min_x_m", zone.min_x_m)).empty())
    return err;
  if (!(err = finite("max_x_m", zone.max_x_m)).empty())
    return err;
  if (!(err = finite("min_z_m", zone.min_z_m)).empty())
    return err;
  if (!(err = finite("max_z_m", zone.max_z_m)).empty())
    return err;
  const float width = zone.max_x_m - zone.min_x_m;
  const float depth = zone.max_z_m - zone.min_z_m;
  if (!(width > 0.0f) || width > kMaxZoneSideM)
    return "EcologyZoneExtentInvalid:" + where + ":axis=x" +
           ":width_m=" + detail::fmt(width) + ":range=0.." +
           detail::fmt(kMaxZoneSideM);
  if (!(depth > 0.0f) || depth > kMaxZoneSideM)
    return "EcologyZoneExtentInvalid:" + where + ":axis=z" +
           ":depth_m=" + detail::fmt(depth) + ":range=0.." +
           detail::fmt(kMaxZoneSideM);
  if (!std::isfinite(zone.elevation_min_m) ||
      zone.elevation_min_m < kMinElevationM ||
      zone.elevation_min_m > kMaxElevationM)
    return "EcologyFieldOutOfRange:" + where +
           ":elevation_min_m=" +
           detail::fmt(zone.elevation_min_m);
  if (!std::isfinite(zone.elevation_max_m) ||
      zone.elevation_max_m < kMinElevationM ||
      zone.elevation_max_m > kMaxElevationM)
    return "EcologyFieldOutOfRange:" + where +
           ":elevation_max_m=" +
           detail::fmt(zone.elevation_max_m);
  if (zone.elevation_min_m > zone.elevation_max_m)
    return "EcologyBandInverted:" + where + ":band=elevation" +
           ":min=" + detail::fmt(zone.elevation_min_m) +
           ":max=" + detail::fmt(zone.elevation_max_m);
  if (!std::isfinite(zone.moisture) || zone.moisture < 0.0f ||
      zone.moisture > 1.0f)
    return "EcologyFieldOutOfRange:" + where +
           ":moisture=" + detail::fmt(zone.moisture) +
           ":range=0..1";
  if (!std::isfinite(zone.density_scale) ||
      zone.density_scale <= 0.0f ||
      zone.density_scale > kMaxDensityScale)
    return "EcologyFieldOutOfRange:" + where +
           ":density_scale=" + detail::fmt(zone.density_scale) +
           ":range=0.." + detail::fmt(kMaxDensityScale) +
           ":exclusive_low=true";
  return "";
}

inline double zone_area_m2(const DistributionZone& zone) {
  return static_cast<double>(zone.max_x_m - zone.min_x_m) *
         static_cast<double>(zone.max_z_m - zone.min_z_m);
}

// Whole-panel validation: every species and zone,
// duplicate ids, dangling zone -> species references
// and the zone-inside-species-envelope rules.
inline std::string validate_panel(const EcologyPanel& panel) {
  if (panel.applied_to_scene)
    return "EcologyAppliedToSceneInDataLayer:"
           "applied_to_scene=true:expected=false";
  if (panel.species.size() > kMaxSpecies)
    return "EcologySpeciesCountInvalid:count=" +
           std::to_string(panel.species.size()) + ":max=" +
           std::to_string(kMaxSpecies);
  if (panel.zones.size() > kMaxZones)
    return "EcologyZoneCountInvalid:count=" +
           std::to_string(panel.zones.size()) + ":max=" +
           std::to_string(kMaxZones);
  for (std::size_t i = 0; i < panel.species.size(); ++i) {
    const std::string err = validate_species(panel.species[i]);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.species.size(); ++j)
      if (panel.species[j].id == panel.species[i].id)
        return "EcologySpeciesIdDuplicate:id=" +
               panel.species[i].id;
  }
  for (std::size_t i = 0; i < panel.zones.size(); ++i) {
    const DistributionZone& zone = panel.zones[i];
    const std::string err = validate_zone(zone);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.zones.size(); ++j)
      if (panel.zones[j].id == zone.id)
        return "EcologyZoneIdDuplicate:id=" + zone.id;
    const Species* species = panel.find_species(zone.species_id);
    if (species == nullptr)
      return "EcologyZoneSpeciesUnknown:zone_id=" + zone.id +
             ":species_id=" + zone.species_id;
    const std::string where = "zone_id=" + zone.id +
                              ":species_id=" + zone.species_id;
    if (zone.moisture < species->moisture_min ||
        zone.moisture > species->moisture_max)
      return "EcologyZoneMoistureOutsideSpecies:" + where +
             ":moisture=" + detail::fmt(zone.moisture) +
             ":species_range=" +
             detail::fmt(species->moisture_min) + ".." +
             detail::fmt(species->moisture_max);
    if (zone.elevation_min_m < species->elevation_min_m ||
        zone.elevation_max_m > species->elevation_max_m)
      return "EcologyZoneElevationOutsideSpecies:" + where +
             ":zone_range=" +
             detail::fmt(zone.elevation_min_m) + ".." +
             detail::fmt(zone.elevation_max_m) +
             ":species_range=" +
             detail::fmt(species->elevation_min_m) + ".." +
             detail::fmt(species->elevation_max_m);
    if (species->season != Season::AllYear &&
        zone.season != Season::AllYear &&
        zone.season != species->season)
      return "EcologyZoneSeasonMismatch:" + where +
             ":zone_season=" + season_name(zone.season) +
             ":species_season=" + season_name(species->season);
    const float effective =
        species->density_per_hectare * zone.density_scale;
    const float cap = density_cap_per_hectare(*species);
    if (effective > cap)
      return "EcologyZoneDensityOverSpacingCap:" + where +
             ":effective_density_per_hectare=" +
             detail::fmt(effective) +
             ":cap_per_hectare=" + detail::fmt(cap);
  }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string add_species(EcologyPanel* panel,
                               const Species& species) {
  EcologyPanel next = *panel;
  next.species.push_back(species);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_species(EcologyPanel* panel,
                                  const Species& species) {
  EcologyPanel next = *panel;
  bool found = false;
  for (Species& entry : next.species)
    if (entry.id == species.id) {
      entry = species;
      found = true;
    }
  if (!found) return "EcologySpeciesUnknown:id=" + species.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_species(EcologyPanel* panel,
                                  const std::string& id) {
  if (panel->find_species(id) == nullptr)
    return "EcologySpeciesUnknown:id=" + id;
  for (const DistributionZone& zone : panel->zones)
    if (zone.species_id == id)
      return "EcologySpeciesInUseByZone:id=" + id +
             ":zone_id=" + zone.id;
  EcologyPanel next = *panel;
  std::vector<Species> kept;
  for (const Species& entry : next.species)
    if (entry.id != id) kept.push_back(entry);
  next.species = kept;
  *panel = next;
  return "";
}
inline std::string add_zone(EcologyPanel* panel,
                            const DistributionZone& zone) {
  EcologyPanel next = *panel;
  next.zones.push_back(zone);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_zone(EcologyPanel* panel,
                               const DistributionZone& zone) {
  EcologyPanel next = *panel;
  bool found = false;
  for (DistributionZone& entry : next.zones)
    if (entry.id == zone.id) {
      entry = zone;
      found = true;
    }
  if (!found) return "EcologyZoneUnknown:id=" + zone.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_zone(EcologyPanel* panel,
                               const std::string& id) {
  if (panel->find_zone(id) == nullptr)
    return "EcologyZoneUnknown:id=" + id;
  EcologyPanel next = *panel;
  std::vector<DistributionZone> kept;
  for (const DistributionZone& entry : next.zones)
    if (entry.id != id) kept.push_back(entry);
  next.zones = kept;
  *panel = next;
  return "";
}

struct ScatterPreview {
  std::string error;
  std::uint64_t instance_count = 0;
  // FNV-1a over the quantised deterministic preview
  // positions; same panel + zone + seed, same value.
  std::uint64_t position_checksum = 0;
  double area_m2 = 0.0;
  float effective_density_per_hectare = 0.0f;
  // Preview only: no instance is placed in a scene.
  bool applied_to_scene = false;
  bool ok() const { return error.empty(); }
};

// Deterministic scatter preview for one zone: count
// is floor(area_hectares * effective density); the
// checksum walks a seeded LCG over the rectangle so
// two previews of the same authoring agree exactly
// and a seed change is visible. Counts above the
// preview cap are refused by name, never truncated.
inline ScatterPreview preview_scatter(const EcologyPanel& panel,
                                      const std::string& zone_id,
                                      std::uint64_t seed) {
  ScatterPreview preview;
  const std::string err = validate_panel(panel);
  if (!err.empty()) {
    preview.error = err;
    return preview;
  }
  const DistributionZone* zone = panel.find_zone(zone_id);
  if (zone == nullptr) {
    preview.error = "EcologyZoneUnknown:id=" + zone_id;
    return preview;
  }
  const Species* species = panel.find_species(zone->species_id);
  preview.area_m2 = zone_area_m2(*zone);
  preview.effective_density_per_hectare =
      species->density_per_hectare * zone->density_scale;
  const double raw = preview.area_m2 / 10000.0 *
                     static_cast<double>(
                         preview.effective_density_per_hectare);
  if (!(raw >= 0.0) ||
      raw > static_cast<double>(kMaxPreviewInstances)) {
    preview.error =
        "EcologyScatterPreviewTooLarge:zone_id=" + zone_id +
        ":instances=" +
        std::to_string(static_cast<std::uint64_t>(
            raw > 0.0 ? raw : 0.0)) +
        ":max=" + std::to_string(kMaxPreviewInstances);
    return preview;
  }
  preview.instance_count =
      static_cast<std::uint64_t>(std::floor(raw));
  std::uint64_t state = seed ^ 0x9e3779b97f4a7c15ull;
  std::uint64_t hash = 1469598103934665603ull;
  const auto mix = [&hash](std::uint64_t value) {
    for (int byte = 0; byte < 8; ++byte) {
      hash ^= (value >> (byte * 8)) & 0xffull;
      hash *= 1099511628211ull;
    }
  };
  const double width =
      static_cast<double>(zone->max_x_m - zone->min_x_m);
  const double depth =
      static_cast<double>(zone->max_z_m - zone->min_z_m);
  for (std::uint64_t i = 0; i < preview.instance_count; ++i) {
    state = state * 6364136223846793005ull +
            1442695040888963407ull;
    const double ux =
        static_cast<double>(state >> 11) / 9007199254740992.0;
    state = state * 6364136223846793005ull +
            1442695040888963407ull;
    const double uz =
        static_cast<double>(state >> 11) / 9007199254740992.0;
    const double x = static_cast<double>(zone->min_x_m) +
                     ux * width;
    const double z = static_cast<double>(zone->min_z_m) +
                     uz * depth;
    mix(static_cast<std::uint64_t>(
        static_cast<std::int64_t>(std::llround(x * 1000.0))));
    mix(static_cast<std::uint64_t>(
        static_cast<std::int64_t>(std::llround(z * 1000.0))));
  }
  preview.position_checksum = hash;
  return preview;
}

// Scattering into a scene / simulating ecology is
// outside the data layer and is refused by name.
inline std::string apply_to_scene(const EcologyPanel& panel) {
  return "EcologyApplyToSceneRefused:applied_to_scene=" +
         std::string(panel.applied_to_scene ? "true" : "false") +
         ":species=" + std::to_string(panel.species.size()) +
         ":zones=" + std::to_string(panel.zones.size()) +
         ":real_ecology_simulation=NOT_VERIFIED";
}

inline std::string describe_panel(const EcologyPanel& panel) {
  std::size_t trees = 0, shrubs = 0, grass = 0, flowers = 0,
              aquatic = 0;
  for (const Species& species : panel.species) {
    switch (species.kind) {
      case SpeciesKind::Tree: ++trees; break;
      case SpeciesKind::Shrub: ++shrubs; break;
      case SpeciesKind::Grass: ++grass; break;
      case SpeciesKind::Flower: ++flowers; break;
      case SpeciesKind::Aquatic: ++aquatic; break;
    }
  }
  return "EcologyPanel species=" +
         std::to_string(panel.species.size()) +
         " trees=" + std::to_string(trees) +
         " shrubs=" + std::to_string(shrubs) +
         " grass=" + std::to_string(grass) +
         " flowers=" + std::to_string(flowers) +
         " aquatic=" + std::to_string(aquatic) +
         " zones=" + std::to_string(panel.zones.size()) +
         " applied_to_scene=false"
         " real_window=NOT_VERIFIED"
         " real_ecology_simulation=NOT_VERIFIED";
}

}  // namespace wf::editor::ecology65
