#pragma once

// Shuttleforge editor, 165th cut B group
// (2026-12-27): editor ecology / biome definition
// upgrade (biome climate definitions and species
// table diagnostics data layer), mounted as a
// section of the existing Ecology / Foliage panel
// (panels79 draw_ecology over ecology65, below the
// ecology65 species rows / selected species editor
// / distribution zones / zone map and the
// encounter157 section), not a new panel: the
// Ecology panel already authors ecology65 species
// and zones, so the upgraded biome definitions
// live beside them. Registry stays 68, the editor
// i18n table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 (which authors
// flat species rows and distribution zones with
// structural refusals only, no biome definitions,
// no diet / activity table and no diversity
// figure):
//   - biome definitions: id / name / category
//     (rainforest, temperate_forest, grassland,
//     desert, tundra, wetland, alpine or coastal)
//     with authored climate parameters in stated
//     legal domains, all integer milli-units --
//     temperature in milli deg C [-60000, 60000],
//     humidity in milli percent [0, 100000],
//     elevation in milli m [-500000, 9000000],
//     precipitation in milli mm per year
//     [0, 12000000], vegetation cover in permille
//     [0, 1000] and carrying density in milli
//     individuals per km^2 [1000, 200000000]. A
//     parameter outside its legal domain is a
//     ParameterOutOfRange diagnostic, never
//     clamped silently; an edit that would author
//     one is refused by name. The category must
//     also agree with the climate numbers that
//     define it (each category states a legal
//     temperature / humidity / precipitation /
//     elevation / vegetation-cover window, see
//     category_range165), else CategoryConflict;
//   - a species table per biome: species id,
//     common name, diet (producer / herbivore /
//     carnivore / omnivore / detritivore), activity
//     period (diurnal / nocturnal / crepuscular /
//     cathemeral / sessile) and milli parameters
//     with stated legal domains -- density in
//     milli individuals per km^2 [0, 100000000],
//     temperature tolerance in milli deg C
//     [-60000, 60000], humidity tolerance in milli
//     percent [0, 100000], body mass in milli kg
//     [1, 200000000] and group size [1, 100000].
//     Diet / activity contradictions (a producer
//     that is not sessile, a consumer authored
//     sessile, an inverted temperature or humidity
//     tolerance window) are SpeciesConflict; a
//     biome temperature or humidity outside a
//     species tolerance window is
//     ToleranceConflict; a species density over
//     its diet cap, or a biome total density over
//     its authored carrying density, is
//     DensityOverLimit; duplicate species ids and
//     duplicate species signatures (same diet,
//     activity, density, body mass and group size
//     under a second id) are named; a biome with
//     species but no producer is NoProducer, one
//     with only producers is NoConsumer, and one
//     with a carnivore but no herbivore or
//     omnivore prey is ApexWithoutPrey;
//   - pure-function ecology summary: species
//     total, mean density, producer / consumer
//     density, density ratio in permille (total
//     density over carrying density), distinct
//     diet / activity counts and a diversity
//     index in permille (species richness plus
//     diet and activity breadth, capped), plus a
//     health figure (diversity minus half the
//     density ratio, capped), withheld by name
//     under a diagnostic that makes the figure
//     untrustworthy, never guessed. An empty name
//     does not withhold a figure. This is authored
//     -data arithmetic, not an ecology simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / shop158 /
//     craft159 / loot160 / buff161 / weather162 /
//     vehicle163 / building164 paradigm), 13
//     kinds: duplicate biome id, empty biome
//     name, parameter out of range, category
//     conflict, duplicate species id, duplicate
//     species, species conflict, tolerance
//     conflict, density over limit, no producer,
//     no consumer, apex without prey and authored
//     capacity exceeded (biome rows, species per
//     biome, total density per biome). Each is
//     named and can be healed one at a time,
//     strictly reducing the count, until summary
//     ok; placeholder heals are disclosed in the
//     healed line;
//   - every edit transactional: the candidate is
//     validated whole and refused by name if it
//     would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize165). Pre-existing
//     diagnostics never block unrelated edits or
//     heals; category and every climate parameter
//     are authored atomically, and a species'
//     diet, activity and parameters are authored
//     atomically, so no intermediate diagnostic
//     is created;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings /
//     count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: runtime ecology simulation
// NOT_DONE (nothing here simulates populations,
// predation, migration, seasons or growth, spawns
// a species or touches a game world; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize165 is canonical
// in-memory text, not a saved format), real
// window / real click / GPU NOT_VERIFIED. A3
// unauthorized, no AiPolicy widened, no claim of
// surpassing UE.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

namespace wf::editor::ecology165 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeEcologySimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredBiomeOnly = true;
inline constexpr std::size_t kAppPanelCount165 = 68;
inline constexpr std::size_t kI18nEntryCount165 = 114;
inline constexpr std::size_t kCjkMergeCount165 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxBiomes165 = 256;
inline constexpr std::size_t kMaxSpeciesPerBiome165 = 512;
inline constexpr std::size_t kMaxIdLength165 = 64;
inline constexpr std::size_t kMaxSpeciesIdLength165 = 48;
inline constexpr std::size_t kMaxNameLength165 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinTemperatureMilliC165 = -60000;
inline constexpr std::int64_t kMaxTemperatureMilliC165 = 60000;
inline constexpr std::int64_t kMaxHumidityMilliPercent165 =
    100000;
inline constexpr std::int64_t kMinElevationMilliM165 = -500000;
inline constexpr std::int64_t kMaxElevationMilliM165 = 9000000;
inline constexpr std::int64_t kMaxPrecipitationMilliMm165 =
    12000000;
inline constexpr std::int64_t kMaxVegetationCoverPermille165 =
    1000;
inline constexpr std::int64_t kMinCarryingDensity165 = 1000;
inline constexpr std::int64_t kMaxCarryingDensity165 =
    200000000;
inline constexpr std::int64_t kMaxDensity165 = 100000000;
inline constexpr std::int64_t kMaxBodyMassMilliKg165 =
    200000000;
inline constexpr std::int64_t kMaxGroupSize165 = 100000;

enum class Category165 {
  Rainforest,
  TemperateForest,
  Grassland,
  Desert,
  Tundra,
  Wetland,
  Alpine,
  Coastal,
};

inline const char* category_name165(Category165 category) {
  switch (category) {
    case Category165::Rainforest: return "rainforest";
    case Category165::TemperateForest:
      return "temperate_forest";
    case Category165::Grassland: return "grassland";
    case Category165::Desert: return "desert";
    case Category165::Tundra: return "tundra";
    case Category165::Wetland: return "wetland";
    case Category165::Alpine: return "alpine";
    case Category165::Coastal: return "coastal";
  }
  return "grassland";
}

// Climate window that defines a category. A biome
// authored outside its window is a
// CategoryConflict; heal clamps every broken
// field back into the window (disclosed).
struct CategoryRange165 {
  std::int64_t temperature_lo;
  std::int64_t temperature_hi;
  std::int64_t humidity_lo;
  std::int64_t humidity_hi;
  std::int64_t precipitation_lo;
  std::int64_t precipitation_hi;
  std::int64_t elevation_lo;
  std::int64_t elevation_hi;
  std::int64_t vegetation_lo;
  std::int64_t vegetation_hi;
};

inline CategoryRange165 category_range165(
    Category165 category) {
  switch (category) {
    case Category165::Rainforest:
      return {18000, 35000, 70000, 100000, 1500000, 12000000,
              -500000, 3000000, 600, 1000};
    case Category165::TemperateForest:
      return {-10000, 30000, 40000, 90000, 500000, 2500000,
              -500000, 3000000, 300, 900};
    case Category165::Grassland:
      return {-20000, 35000, 20000, 70000, 200000, 1200000,
              -500000, 4000000, 100, 800};
    case Category165::Desert:
      return {-20000, 55000, 0, 35000, 0, 300000, -500000,
              4000000, 0, 300};
    case Category165::Tundra:
      return {-50000, 10000, 20000, 90000, 0, 600000, -500000,
              4000000, 0, 600};
    case Category165::Wetland:
      return {-10000, 35000, 60000, 100000, 800000, 6000000,
              -500000, 2000000, 300, 1000};
    case Category165::Alpine:
      return {-40000, 15000, 10000, 90000, 200000, 3000000,
              1500000, 9000000, 0, 700};
    case Category165::Coastal:
      return {-20000, 40000, 40000, 100000, 300000, 4000000,
              -500000, 500000, 100, 900};
  }
  return {-20000, 35000, 20000, 70000, 200000, 1200000,
          -500000, 4000000, 100, 800};
}

enum class Diet165 {
  Producer,
  Herbivore,
  Carnivore,
  Omnivore,
  Detritivore,
};

inline const char* diet_name165(Diet165 diet) {
  switch (diet) {
    case Diet165::Producer: return "producer";
    case Diet165::Herbivore: return "herbivore";
    case Diet165::Carnivore: return "carnivore";
    case Diet165::Omnivore: return "omnivore";
    case Diet165::Detritivore: return "detritivore";
  }
  return "herbivore";
}

// Per-diet density cap, milli individuals per
// km^2. Producers stand dense; apex carnivores
// never do. Over the cap is DensityOverLimit.
inline std::int64_t density_cap165(Diet165 diet) {
  switch (diet) {
    case Diet165::Producer: return 80000000;
    case Diet165::Herbivore: return 20000000;
    case Diet165::Carnivore: return 500000;
    case Diet165::Omnivore: return 5000000;
    case Diet165::Detritivore: return 10000000;
  }
  return 20000000;
}

enum class Activity165 {
  Diurnal,
  Nocturnal,
  Crepuscular,
  Cathemeral,
  Sessile,
};

inline const char* activity_name165(Activity165 activity) {
  switch (activity) {
    case Activity165::Diurnal: return "diurnal";
    case Activity165::Nocturnal: return "nocturnal";
    case Activity165::Crepuscular: return "crepuscular";
    case Activity165::Cathemeral: return "cathemeral";
    case Activity165::Sessile: return "sessile";
  }
  return "diurnal";
}

enum class DiagnosticKind165 {
  DuplicateBiomeId,
  EmptyBiomeName,
  ParameterOutOfRange,
  CategoryConflict,
  DuplicateSpeciesId,
  DuplicateSpecies,
  SpeciesConflict,
  ToleranceConflict,
  DensityOverLimit,
  NoProducer,
  NoConsumer,
  ApexWithoutPrey,
  CapacityExceeded,
};

inline const char* diagnostic_kind_name165(
    DiagnosticKind165 kind) {
  switch (kind) {
    case DiagnosticKind165::DuplicateBiomeId:
      return "DuplicateBiomeId";
    case DiagnosticKind165::EmptyBiomeName:
      return "EmptyBiomeName";
    case DiagnosticKind165::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind165::CategoryConflict:
      return "CategoryConflict";
    case DiagnosticKind165::DuplicateSpeciesId:
      return "DuplicateSpeciesId";
    case DiagnosticKind165::DuplicateSpecies:
      return "DuplicateSpecies";
    case DiagnosticKind165::SpeciesConflict:
      return "SpeciesConflict";
    case DiagnosticKind165::ToleranceConflict:
      return "ToleranceConflict";
    case DiagnosticKind165::DensityOverLimit:
      return "DensityOverLimit";
    case DiagnosticKind165::NoProducer: return "NoProducer";
    case DiagnosticKind165::NoConsumer: return "NoConsumer";
    case DiagnosticKind165::ApexWithoutPrey:
      return "ApexWithoutPrey";
    case DiagnosticKind165::CapacityExceeded:
      return "CapacityExceeded";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err165(const char* name,
                          const std::string& detail) {
  return std::string("Ecology165") + name + ":" + detail;
}
inline bool valid_id165(const std::string& id,
                        std::size_t max_length) {
  if (id.empty() || id.size() > max_length) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline bool blank165(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free165(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp165(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Species165 {
  std::string id;
  std::string common_name;
  Diet165 diet = Diet165::Herbivore;
  Activity165 activity = Activity165::Diurnal;
  // Milli individuals per km^2.
  std::int64_t density_milli_per_km2 = 100000;
  std::int64_t temp_min_milli_c = -20000;
  std::int64_t temp_max_milli_c = 40000;
  std::int64_t humidity_min_milli_percent = 0;
  std::int64_t humidity_max_milli_percent = 100000;
  std::int64_t body_mass_milli_kg = 10000;
  std::int64_t group_size = 1;
  bool operator==(const Species165& o) const {
    return id == o.id && common_name == o.common_name &&
           diet == o.diet && activity == o.activity &&
           density_milli_per_km2 == o.density_milli_per_km2 &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c &&
           humidity_min_milli_percent ==
               o.humidity_min_milli_percent &&
           humidity_max_milli_percent ==
               o.humidity_max_milli_percent &&
           body_mass_milli_kg == o.body_mass_milli_kg &&
           group_size == o.group_size;
  }
};

struct Biome165 {
  std::string id;
  std::string name;
  Category165 category = Category165::Grassland;
  std::int64_t temperature_milli_c = 20000;
  std::int64_t humidity_milli_percent = 45000;
  std::int64_t elevation_milli_m = 500000;
  std::int64_t precipitation_milli_mm = 600000;
  std::int64_t vegetation_cover_permille = 500;
  // Authored carrying density, milli individuals
  // per km^2; total species density over it is
  // DensityOverLimit.
  std::int64_t carrying_density_milli_per_km2 = 10000000;
  std::vector<Species165> species;
  const Species165* find_species(
      const std::string& species_id) const {
    for (const Species165& entry : species)
      if (entry.id == species_id) return &entry;
    return nullptr;
  }
  bool operator==(const Biome165& o) const {
    return id == o.id && name == o.name &&
           category == o.category &&
           temperature_milli_c == o.temperature_milli_c &&
           humidity_milli_percent == o.humidity_milli_percent &&
           elevation_milli_m == o.elevation_milli_m &&
           precipitation_milli_mm == o.precipitation_milli_mm &&
           vegetation_cover_permille ==
               o.vegetation_cover_permille &&
           carrying_density_milli_per_km2 ==
               o.carrying_density_milli_per_km2 &&
           species == o.species;
  }
};

struct State165 {
  std::size_t capacity = 64;  // authored biome rows
  // Authored species bound per biome.
  std::size_t max_species_per_biome = 64;
  // Authored total-density bound per biome, milli
  // individuals per km^2.
  std::int64_t max_total_density_per_biome = 200000000;
  std::vector<Biome165> biomes;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateBiomeId diagnostic, never used.
  const Biome165* find_biome(const std::string& id) const {
    for (const Biome165& biome : biomes)
      if (biome.id == id) return &biome;
    return nullptr;
  }
  bool operator==(const State165& o) const {
    return capacity == o.capacity &&
           max_species_per_biome == o.max_species_per_biome &&
           max_total_density_per_biome ==
               o.max_total_density_per_biome &&
           biomes == o.biomes && authored_only == o.authored_only;
  }
};

inline State165 make_default_state165() { return State165(); }

inline Species165 make_species165(
    const std::string& id, const std::string& common_name,
    Diet165 diet, Activity165 activity,
    std::int64_t density_milli_per_km2,
    std::int64_t temp_min_milli_c,
    std::int64_t temp_max_milli_c,
    std::int64_t humidity_min_milli_percent,
    std::int64_t humidity_max_milli_percent,
    std::int64_t body_mass_milli_kg, std::int64_t group_size) {
  Species165 species;
  species.id = id;
  species.common_name = common_name;
  species.diet = diet;
  species.activity = activity;
  species.density_milli_per_km2 = density_milli_per_km2;
  species.temp_min_milli_c = temp_min_milli_c;
  species.temp_max_milli_c = temp_max_milli_c;
  species.humidity_min_milli_percent =
      humidity_min_milli_percent;
  species.humidity_max_milli_percent =
      humidity_max_milli_percent;
  species.body_mass_milli_kg = body_mass_milli_kg;
  species.group_size = group_size;
  return species;
}

inline Biome165 make_biome165(
    const std::string& id, const std::string& name,
    Category165 category, std::int64_t temperature_milli_c,
    std::int64_t humidity_milli_percent,
    std::int64_t elevation_milli_m,
    std::int64_t precipitation_milli_mm,
    std::int64_t vegetation_cover_permille,
    std::int64_t carrying_density_milli_per_km2) {
  Biome165 biome;
  biome.id = id;
  biome.name = name;
  biome.category = category;
  biome.temperature_milli_c = temperature_milli_c;
  biome.humidity_milli_percent = humidity_milli_percent;
  biome.elevation_milli_m = elevation_milli_m;
  biome.precipitation_milli_mm = precipitation_milli_mm;
  biome.vegetation_cover_permille = vegetation_cover_permille;
  biome.carrying_density_milli_per_km2 =
      carrying_density_milli_per_km2;
  return biome;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Distinct
// species are first rows per species id; duplicate
// species rows never contribute.
inline std::vector<const Species165*> distinct_species165(
    const Biome165& biome) {
  std::vector<const Species165*> out;
  std::set<std::string> seen;
  for (const Species165& species : biome.species)
    if (seen.insert(species.id).second) out.push_back(&species);
  return out;
}

inline std::size_t diet_count165(const Biome165& biome,
                                 Diet165 diet) {
  std::size_t count = 0;
  for (const Species165* species : distinct_species165(biome))
    if (species->diet == diet) ++count;
  return count;
}

inline std::size_t distinct_diet_count165(
    const Biome165& biome) {
  std::set<int> seen;
  for (const Species165* species : distinct_species165(biome))
    seen.insert(static_cast<int>(species->diet));
  return seen.size();
}

inline std::size_t distinct_activity_count165(
    const Biome165& biome) {
  std::set<int> seen;
  for (const Species165* species : distinct_species165(biome))
    seen.insert(static_cast<int>(species->activity));
  return seen.size();
}

inline std::int64_t total_density165(const Biome165& biome) {
  std::int64_t total = 0;
  for (const Species165* species : distinct_species165(biome))
    total += species->density_milli_per_km2;
  return total;
}

inline std::int64_t producer_density165(
    const Biome165& biome) {
  std::int64_t total = 0;
  for (const Species165* species : distinct_species165(biome))
    if (species->diet == Diet165::Producer)
      total += species->density_milli_per_km2;
  return total;
}

inline std::int64_t consumer_density165(
    const Biome165& biome) {
  return total_density165(biome) - producer_density165(biome);
}

// Mean species density in the biome, milli
// individuals per km^2; zero with no species.
inline std::int64_t mean_density165(const Biome165& biome) {
  const std::size_t count = distinct_species165(biome).size();
  if (count == 0) return 0;
  return total_density165(biome) /
         static_cast<std::int64_t>(count);
}

// Total density over carrying density, in
// permille; zero when no carrying density is
// authored (that absence is diagnosed, not a
// ratio).
inline std::int64_t density_ratio_permille165(
    const Biome165& biome) {
  if (biome.carrying_density_milli_per_km2 <= 0) return 0;
  return total_density165(biome) * 1000 /
         biome.carrying_density_milli_per_km2;
}

// Diversity index in permille: species richness
// (30 per distinct species) plus diet breadth (90
// per distinct diet) plus activity breadth (50
// per distinct activity period), capped at 1000.
// Authored arithmetic only, not a measured
// ecological index.
inline std::int64_t diversity_permille165(
    const Biome165& biome) {
  const std::int64_t score =
      static_cast<std::int64_t>(
          distinct_species165(biome).size()) *
          30 +
      static_cast<std::int64_t>(distinct_diet_count165(biome)) *
          90 +
      static_cast<std::int64_t>(
          distinct_activity_count165(biome)) *
          50;
  return score > 1000 ? 1000 : score;
}

// Health figure in permille: diversity minus half
// the density ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille165(
    const Biome165& biome) {
  const std::int64_t penalty =
      std::min<std::int64_t>(
          400, density_ratio_permille165(biome) / 2);
  const std::int64_t score =
      diversity_permille165(biome) - penalty;
  return score < 0 ? 0 : score;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state165(const State165& state) {
  if (!state.authored_only)
    return detail::err165("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxBiomes165)
    return detail::err165(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_species_per_biome < 1 ||
      state.max_species_per_biome > kMaxSpeciesPerBiome165)
    return detail::err165(
        "MaxSpeciesInvalid",
        "max_species_per_biome=" +
            std::to_string(state.max_species_per_biome));
  if (state.max_total_density_per_biome < 1 ||
      state.max_total_density_per_biome > 2000000000LL)
    return detail::err165(
        "MaxTotalDensityInvalid",
        "max_total_density_per_biome=" +
            std::to_string(state.max_total_density_per_biome));
  if (state.biomes.size() > kMaxBiomes165)
    return detail::err165(
        "BiomeCountOverCap",
        "count=" + std::to_string(state.biomes.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -2000000000LL && value <= 2000000000LL;
  };
  for (const Biome165& biome : state.biomes) {
    if (!detail::valid_id165(biome.id, kMaxIdLength165))
      return detail::err165("BiomeIdInvalid", "id=" + biome.id);
    if (biome.name.size() > kMaxNameLength165 ||
        !detail::control_free165(biome.name))
      return detail::err165("BiomeNameInvalid",
                            "id=" + biome.id);
    if (!wide(biome.temperature_milli_c) ||
        !wide(biome.humidity_milli_percent) ||
        !wide(biome.elevation_milli_m) ||
        !wide(biome.precipitation_milli_mm) ||
        !wide(biome.vegetation_cover_permille) ||
        !wide(biome.carrying_density_milli_per_km2))
      return detail::err165("BiomeParameterInvalid",
                            "id=" + biome.id);
    if (biome.species.size() > kMaxSpeciesPerBiome165)
      return detail::err165(
          "SpeciesCountOverCap",
          "id=" + biome.id +
              ":count=" + std::to_string(biome.species.size()));
    for (const Species165& species : biome.species) {
      if (!detail::valid_id165(species.id,
                               kMaxSpeciesIdLength165))
        return detail::err165(
            "SpeciesIdInvalid",
            "biome=" + biome.id + ":species=" + species.id);
      if (species.common_name.size() > kMaxNameLength165 ||
          !detail::control_free165(species.common_name))
        return detail::err165(
            "SpeciesNameInvalid",
            "biome=" + biome.id + ":species=" + species.id);
      if (!wide(species.density_milli_per_km2) ||
          !wide(species.temp_min_milli_c) ||
          !wide(species.temp_max_milli_c) ||
          !wide(species.humidity_min_milli_percent) ||
          !wide(species.humidity_max_milli_percent) ||
          !wide(species.body_mass_milli_kg) ||
          !wide(species.group_size))
        return detail::err165(
            "SpeciesParameterInvalid",
            "biome=" + biome.id + ":species=" + species.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic165 {
  DiagnosticKind165 kind =
      DiagnosticKind165::ParameterOutOfRange;
  std::string entity;     // biome / species / biomes
  std::string subject;    // biome id (or biomes)
  std::string reference;  // defect field / species:field
  std::size_t index = 0;      // biome row
  std::size_t sub_index = 0;  // species row, when relevant
  std::string detail;         // full named line
};

namespace detail {
inline Diagnostic165 make_diagnostic165(
    DiagnosticKind165 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic165 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err165(diagnostic_kind_name165(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain165 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain165> biome_domains165(
    const Biome165& biome) {
  std::vector<ParamDomain165> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain165 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("temperature_milli_c", biome.temperature_milli_c,
      kMinTemperatureMilliC165, kMaxTemperatureMilliC165);
  add("humidity_milli_percent", biome.humidity_milli_percent, 0,
      kMaxHumidityMilliPercent165);
  add("elevation_milli_m", biome.elevation_milli_m,
      kMinElevationMilliM165, kMaxElevationMilliM165);
  add("precipitation_milli_mm", biome.precipitation_milli_mm, 0,
      kMaxPrecipitationMilliMm165);
  add("vegetation_cover_permille",
      biome.vegetation_cover_permille, 0,
      kMaxVegetationCoverPermille165);
  add("carrying_density_milli_per_km2",
      biome.carrying_density_milli_per_km2,
      kMinCarryingDensity165, kMaxCarryingDensity165);
  return domains;
}
inline std::vector<ParamDomain165> species_domains165(
    const Species165& species) {
  std::vector<ParamDomain165> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain165 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("density_milli_per_km2", species.density_milli_per_km2,
      0, kMaxDensity165);
  add("temp_min_milli_c", species.temp_min_milli_c,
      kMinTemperatureMilliC165, kMaxTemperatureMilliC165);
  add("temp_max_milli_c", species.temp_max_milli_c,
      kMinTemperatureMilliC165, kMaxTemperatureMilliC165);
  add("humidity_min_milli_percent",
      species.humidity_min_milli_percent, 0,
      kMaxHumidityMilliPercent165);
  add("humidity_max_milli_percent",
      species.humidity_max_milli_percent, 0,
      kMaxHumidityMilliPercent165);
  add("body_mass_milli_kg", species.body_mass_milli_kg, 1,
      kMaxBodyMassMilliKg165);
  add("group_size", species.group_size, 1, kMaxGroupSize165);
  return domains;
}
// First category rule the biome breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string category_conflict165(const Biome165& biome,
                                        std::string* field) {
  const CategoryRange165 range =
      category_range165(biome.category);
  const auto check = [field](const char* name,
                             std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) -> std::string {
    if (value >= lo && value <= hi) return "";
    *field = name;
    return std::string(name) + "=" + std::to_string(value) +
           ":category_range=" + std::to_string(lo) + ".." +
           std::to_string(hi);
  };
  std::string conflict = check(
      "temperature_milli_c", biome.temperature_milli_c,
      range.temperature_lo, range.temperature_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("humidity_milli_percent",
                   biome.humidity_milli_percent,
                   range.humidity_lo, range.humidity_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("precipitation_milli_mm",
                   biome.precipitation_milli_mm,
                   range.precipitation_lo, range.precipitation_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("elevation_milli_m", biome.elevation_milli_m,
                   range.elevation_lo, range.elevation_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("vegetation_cover_permille",
                   biome.vegetation_cover_permille,
                   range.vegetation_lo, range.vegetation_hi);
  if (!conflict.empty()) return conflict;
  field->clear();
  return "";
}
// First diet / activity contradiction of a
// species; empty when it agrees. Heal fixes every
// broken rule of the species at once.
inline std::string species_conflict165(
    const Species165& species, std::string* field) {
  const auto conflict = [field](const char* name,
                                const std::string& extra) {
    *field = name;
    return extra;
  };
  if (species.diet == Diet165::Producer &&
      species.activity != Activity165::Sessile)
    return conflict(
        "activity",
        std::string("diet=producer:activity=") +
            activity_name165(species.activity) +
            ":expected=sessile:producer_rooted");
  if (species.diet != Diet165::Producer &&
      species.activity == Activity165::Sessile)
    return conflict(
        "activity",
        std::string("diet=") + diet_name165(species.diet) +
            ":activity=sessile:expected=mobile_consumer");
  if (species.temp_min_milli_c > species.temp_max_milli_c)
    return conflict(
        "temp_min_milli_c",
        "temp_min_milli_c=" +
            std::to_string(species.temp_min_milli_c) +
            ":temp_max_milli_c=" +
            std::to_string(species.temp_max_milli_c) +
            ":expected=min_not_above_max");
  if (species.humidity_min_milli_percent >
      species.humidity_max_milli_percent)
    return conflict(
        "humidity_min_milli_percent",
        "humidity_min_milli_percent=" +
            std::to_string(species.humidity_min_milli_percent) +
            ":humidity_max_milli_percent=" +
            std::to_string(species.humidity_max_milli_percent) +
            ":expected=min_not_above_max");
  field->clear();
  return "";
}
// Why the biome climate sits outside a species
// tolerance window; empty when it tolerates the
// biome. An inverted window is SpeciesConflict
// and is not repeated here.
inline std::string tolerance_conflict165(
    const Biome165& biome, const Species165& species,
    std::string* field) {
  if (species.temp_min_milli_c <= species.temp_max_milli_c &&
      (biome.temperature_milli_c < species.temp_min_milli_c ||
       biome.temperature_milli_c > species.temp_max_milli_c)) {
    *field = "temperature_milli_c";
    return "temperature_milli_c=" +
           std::to_string(biome.temperature_milli_c) +
           ":tolerance=" +
           std::to_string(species.temp_min_milli_c) + ".." +
           std::to_string(species.temp_max_milli_c);
  }
  if (species.humidity_min_milli_percent <=
          species.humidity_max_milli_percent &&
      (biome.humidity_milli_percent <
           species.humidity_min_milli_percent ||
       biome.humidity_milli_percent >
           species.humidity_max_milli_percent)) {
    *field = "humidity_milli_percent";
    return "humidity_milli_percent=" +
           std::to_string(biome.humidity_milli_percent) +
           ":tolerance=" +
           std::to_string(species.humidity_min_milli_percent) +
           ".." +
           std::to_string(species.humidity_max_milli_percent);
  }
  field->clear();
  return "";
}
}  // namespace detail

inline std::vector<Diagnostic165> diagnostics165(
    const State165& state) {
  std::vector<Diagnostic165> out;
  if (state.biomes.size() > state.capacity) {
    out.push_back(detail::make_diagnostic165(
        DiagnosticKind165::CapacityExceeded, "biomes",
        "biomes", "capacity", state.biomes.size(), 0,
        "biomes=" + std::to_string(state.biomes.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_biomes;
  for (std::size_t i = 0; i < state.biomes.size(); ++i) {
    const Biome165& biome = state.biomes[i];
    if (!seen_biomes.insert(biome.id).second) {
      out.push_back(detail::make_diagnostic165(
          DiagnosticKind165::DuplicateBiomeId, "biome",
          biome.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank165(biome.name)) {
      out.push_back(detail::make_diagnostic165(
          DiagnosticKind165::EmptyBiomeName, "biome", biome.id,
          "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain165& domain :
         detail::biome_domains165(biome)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic165(
          DiagnosticKind165::ParameterOutOfRange, "biome",
          biome.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::category_conflict165(biome, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic165(
          DiagnosticKind165::CategoryConflict, "biome",
          biome.id, conflict_field, i, 0,
          std::string("category=") +
              category_name165(biome.category) + ":" + conflict));
    }
    std::set<std::string> seen_species;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < biome.species.size(); ++s) {
      const Species165& species = biome.species[s];
      if (!seen_species.insert(species.id).second) {
        out.push_back(detail::make_diagnostic165(
            DiagnosticKind165::DuplicateSpeciesId, "species",
            biome.id, species.id + ":id", i, s,
            "species=" + species.id +
                ":row=" + std::to_string(s)));
        continue;  // duplicate species not re-diagnosed
      }
      const std::string signature =
          std::string(diet_name165(species.diet)) + "|" +
          activity_name165(species.activity) + "|" +
          std::to_string(species.density_milli_per_km2) + "|" +
          std::to_string(species.body_mass_milli_kg) + "|" +
          std::to_string(species.group_size);
      if (!seen_signatures.insert(signature).second) {
        out.push_back(detail::make_diagnostic165(
            DiagnosticKind165::DuplicateSpecies, "species",
            biome.id, species.id + ":signature", i, s,
            "species=" + species.id + ":diet=" +
                diet_name165(species.diet) + ":activity=" +
                activity_name165(species.activity) +
                ":duplicate_signature"));
      }
      for (const detail::ParamDomain165& domain :
           detail::species_domains165(species)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic165(
            DiagnosticKind165::ParameterOutOfRange, "species",
            biome.id,
            species.id + ":" + std::string(domain.field), i, s,
            "species=" + species.id + ":" +
                std::string(domain.field) + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string species_field;
      const std::string species_conflict =
          detail::species_conflict165(species, &species_field);
      if (!species_conflict.empty()) {
        out.push_back(detail::make_diagnostic165(
            DiagnosticKind165::SpeciesConflict, "species",
            biome.id, species.id + ":" + species_field, i, s,
            "species=" + species.id + ":" + species_conflict));
      }
      std::string tolerance_field;
      const std::string tolerance = detail::tolerance_conflict165(
          biome, species, &tolerance_field);
      if (!tolerance.empty()) {
        out.push_back(detail::make_diagnostic165(
            DiagnosticKind165::ToleranceConflict, "species",
            biome.id, species.id + ":" + tolerance_field, i, s,
            "species=" + species.id + ":" + tolerance));
      }
      const std::int64_t cap = density_cap165(species.diet);
      if (species.density_milli_per_km2 > cap) {
        out.push_back(detail::make_diagnostic165(
            DiagnosticKind165::DensityOverLimit, "species",
            biome.id, species.id + ":density_milli_per_km2", i,
            s,
            "species=" + species.id + ":diet=" +
                diet_name165(species.diet) +
                ":density_milli_per_km2=" +
                std::to_string(species.density_milli_per_km2) +
                ":diet_cap=" + std::to_string(cap)));
      }
    }
    if (!biome.species.empty() &&
        diet_count165(biome, Diet165::Producer) == 0) {
      out.push_back(detail::make_diagnostic165(
          DiagnosticKind165::NoProducer, "biome", biome.id,
          "producer", i, 0,
          "producers=0:expected>=1:species=" +
              std::to_string(biome.species.size())));
    }
    if (!biome.species.empty() &&
        diet_count165(biome, Diet165::Herbivore) == 0 &&
        diet_count165(biome, Diet165::Carnivore) == 0 &&
        diet_count165(biome, Diet165::Omnivore) == 0 &&
        diet_count165(biome, Diet165::Detritivore) == 0) {
      out.push_back(detail::make_diagnostic165(
          DiagnosticKind165::NoConsumer, "biome", biome.id,
          "consumer", i, 0,
          "consumers=0:expected>=1:species=" +
              std::to_string(biome.species.size())));
    }
    if (diet_count165(biome, Diet165::Carnivore) > 0 &&
        diet_count165(biome, Diet165::Herbivore) == 0 &&
        diet_count165(biome, Diet165::Omnivore) == 0) {
      out.push_back(detail::make_diagnostic165(
          DiagnosticKind165::ApexWithoutPrey, "biome", biome.id,
          "prey", i, 0,
          "carnivores=" +
              std::to_string(
                  diet_count165(biome, Diet165::Carnivore)) +
              ":prey=0:expected>=1"));
    }
    const std::int64_t total = total_density165(biome);
    if (total > biome.carrying_density_milli_per_km2) {
      out.push_back(detail::make_diagnostic165(
          DiagnosticKind165::DensityOverLimit, "biome",
          biome.id, "carrying_density_milli_per_km2", i, 0,
          "total_density_milli_per_km2=" +
              std::to_string(total) +
              ":carrying_density_milli_per_km2=" +
              std::to_string(
                  biome.carrying_density_milli_per_km2)));
    }
    if (biome.species.size() > state.max_species_per_biome) {
      out.push_back(detail::make_diagnostic165(
          DiagnosticKind165::CapacityExceeded, "biome",
          biome.id, "species", i, biome.species.size(),
          "species=" + std::to_string(biome.species.size()) +
              ":max_species_per_biome=" +
              std::to_string(state.max_species_per_biome)));
    }
    if (total > state.max_total_density_per_biome) {
      out.push_back(detail::make_diagnostic165(
          DiagnosticKind165::CapacityExceeded, "biome",
          biome.id, "total_density", i, 0,
          "total_density_milli_per_km2=" +
              std::to_string(total) +
              ":max_total_density_per_biome=" +
              std::to_string(state.max_total_density_per_biome)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count165(const State165& state) {
  return diagnostics165(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, category conflict, any species defect,
// tolerance or density defect, missing producer /
// consumer / prey, authored species / density
// bound); it is never guessed. An empty name does
// not withhold.
namespace detail {
inline std::string withheld_reason165(
    const State165& state, const std::string& biome_id) {
  std::size_t rows = 0;
  for (const Biome165& row : state.biomes)
    if (row.id == biome_id) ++rows;
  if (rows > 1) return "DuplicateBiomeId";
  for (const Diagnostic165& diagnostic : diagnostics165(state)) {
    if (diagnostic.subject != biome_id) continue;
    if (diagnostic.kind == DiagnosticKind165::EmptyBiomeName)
      continue;
    if (diagnostic.kind == DiagnosticKind165::DuplicateBiomeId)
      continue;
    return diagnostic_kind_name165(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct BiomeEvaluation165 {
  std::string biome_id;
  bool known = false;
  bool withheld = true;
  Category165 category = Category165::Grassland;
  std::size_t species_count = 0;  // distinct species
  std::size_t producer_count = 0;
  std::size_t distinct_diet_count = 0;
  std::size_t distinct_activity_count = 0;
  std::int64_t total_density_milli_per_km2 = 0;
  std::int64_t mean_density_milli_per_km2 = 0;
  std::int64_t producer_density_milli_per_km2 = 0;
  std::int64_t consumer_density_milli_per_km2 = 0;
  std::int64_t density_ratio_permille = 0;
  std::int64_t diversity_permille = 0;
  std::int64_t health_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline BiomeEvaluation165 evaluate_biome165(
    const State165& state, const std::string& biome_id) {
  BiomeEvaluation165 evaluation;
  evaluation.biome_id = biome_id;
  const Biome165* biome = state.find_biome(biome_id);
  if (biome == nullptr) {
    evaluation.status = detail::err165(
        "EvaluationWithheld",
        "biome=" + biome_id + ":reason=UnknownBiome");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.category = biome->category;
  evaluation.species_count = distinct_species165(*biome).size();
  evaluation.producer_count =
      diet_count165(*biome, Diet165::Producer);
  evaluation.distinct_diet_count =
      distinct_diet_count165(*biome);
  evaluation.distinct_activity_count =
      distinct_activity_count165(*biome);
  evaluation.total_density_milli_per_km2 =
      total_density165(*biome);
  evaluation.mean_density_milli_per_km2 =
      mean_density165(*biome);
  evaluation.producer_density_milli_per_km2 =
      producer_density165(*biome);
  evaluation.consumer_density_milli_per_km2 =
      consumer_density165(*biome);
  evaluation.density_ratio_permille =
      density_ratio_permille165(*biome);
  evaluation.diversity_permille = diversity_permille165(*biome);
  evaluation.health_permille = health_permille165(*biome);
  const std::string reason =
      detail::withheld_reason165(state, biome_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err165(
        "EvaluationWithheld",
        "biome=" + biome_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct BiomeRow165 {
  std::string biome_id;
  std::string name;
  std::string category;
  std::int64_t temperature_milli_c = 0;
  std::int64_t humidity_milli_percent = 0;
  std::int64_t precipitation_milli_mm = 0;
  std::size_t species_count = 0;
  std::int64_t diversity_permille = 0;
  std::int64_t density_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<BiomeRow165> biome_rows165(
    const State165& state) {
  const std::vector<Diagnostic165> diagnostics =
      diagnostics165(state);
  std::vector<BiomeRow165> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.biomes.size(); ++i) {
    const Biome165& biome = state.biomes[i];
    BiomeRow165 row;
    row.biome_id = biome.id;
    row.name = biome.name;
    row.category = category_name165(biome.category);
    row.temperature_milli_c = biome.temperature_milli_c;
    row.humidity_milli_percent = biome.humidity_milli_percent;
    row.precipitation_milli_mm = biome.precipitation_milli_mm;
    row.species_count = distinct_species165(biome).size();
    row.diversity_permille = diversity_permille165(biome);
    row.density_ratio_permille = density_ratio_permille165(biome);
    row.status = "ok";
    for (const Diagnostic165& diagnostic : diagnostics) {
      if (diagnostic.subject == biome.id &&
          diagnostic.index == i && diagnostic.entity != "biomes") {
        row.status = diagnostic_kind_name165(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(biome.id).second && row.status == "ok")
      row.status = "DuplicateBiomeId";
    rows.push_back(row);
  }
  return rows;
}

struct SpeciesRow165 {
  std::string biome_id;
  std::string species_id;
  std::string diet;
  std::string activity;
  std::int64_t density_milli_per_km2 = 0;
  std::int64_t body_mass_milli_kg = 0;
  std::int64_t group_size = 0;
  std::string status;
};

inline std::vector<SpeciesRow165> species_rows165(
    const State165& state) {
  const std::vector<Diagnostic165> diagnostics =
      diagnostics165(state);
  std::vector<SpeciesRow165> rows;
  std::set<std::string> seen_biomes;
  for (std::size_t i = 0; i < state.biomes.size(); ++i) {
    const Biome165& biome = state.biomes[i];
    const bool duplicate_biome =
        !seen_biomes.insert(biome.id).second;
    for (std::size_t s = 0; s < biome.species.size(); ++s) {
      const Species165& species = biome.species[s];
      SpeciesRow165 row;
      row.biome_id = biome.id;
      row.species_id = species.id;
      row.diet = diet_name165(species.diet);
      row.activity = activity_name165(species.activity);
      row.density_milli_per_km2 = species.density_milli_per_km2;
      row.body_mass_milli_kg = species.body_mass_milli_kg;
      row.group_size = species.group_size;
      row.status = duplicate_biome ? "DuplicateBiomeId" : "ok";
      if (!duplicate_biome) {
        for (const Diagnostic165& diagnostic : diagnostics) {
          if (diagnostic.entity == "species" &&
              diagnostic.subject == biome.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status = diagnostic_kind_name165(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary165 {
  std::size_t biome_count = 0;
  std::size_t distinct_biome_count = 0;
  std::size_t species_count = 0;  // distinct biomes/species
  // Known contributions of distinct biomes (a
  // withheld biome still contributes its authored
  // numbers here, as in building164; the per-biome
  // evaluation is what withholds).
  std::int64_t total_density_milli_per_km2 = 0;
  std::int64_t mean_density_milli_per_km2 = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_precipitation_milli_mm = 0;
  std::int64_t mean_diversity_permille = 0;
  std::size_t withheld_biome_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t biome_diag_count = 0;
  std::size_t species_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary165 summary165(const State165& state) {
  Summary165 summary;
  summary.biome_count = state.biomes.size();
  std::int64_t temperature_sum = 0;
  std::int64_t precipitation_sum = 0;
  std::int64_t diversity_sum = 0;
  std::set<std::string> seen;
  for (const Biome165& biome : state.biomes) {
    if (!seen.insert(biome.id).second) continue;
    ++summary.distinct_biome_count;
    summary.species_count += distinct_species165(biome).size();
    summary.total_density_milli_per_km2 +=
        total_density165(biome);
    temperature_sum += biome.temperature_milli_c;
    precipitation_sum += biome.precipitation_milli_mm;
    diversity_sum += diversity_permille165(biome);
    if (evaluate_biome165(state, biome.id).withheld)
      ++summary.withheld_biome_count;
  }
  if (summary.species_count > 0)
    summary.mean_density_milli_per_km2 =
        summary.total_density_milli_per_km2 /
        static_cast<std::int64_t>(summary.species_count);
  if (summary.distinct_biome_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_biome_count);
    summary.mean_temperature_milli_c = temperature_sum / distinct;
    summary.mean_precipitation_milli_mm =
        precipitation_sum / distinct;
    summary.mean_diversity_permille = diversity_sum / distinct;
  }
  const std::vector<Diagnostic165> diagnostics =
      diagnostics165(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic165& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind165::CapacityExceeded)
      ++summary.capacity_count;
    else if (diagnostic.entity == "species")
      ++summary.species_diag_count;
    else
      ++summary.biome_diag_count;
  }
  summary.status = diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Eleven biome rows / ten distinct, 67 distinct
// species, exactly six diagnostics:
// cracked_badlands authors a zero group size on
// its grazer (ParameterOutOfRange); dry_rainforest
// authors rainforest humidity and precipitation
// far under the category window (CategoryConflict
// ); cold_snap authors a grazer whose temperature
// tolerance starts above the biome temperature
// (ToleranceConflict); crowded_savanna authors a
// carrying density under its total species density
// (DensityOverLimit); barren_rookery has consumers
// but no producer (NoProducer); a duplicate
// temperate_forest row stands last
// (DuplicateBiomeId). rainforest_canopy,
// temperate_forest, open_grassland, sand_sea and
// frozen_tundra are clean. Known total density
// 48400000 milli per km^2, mean density 722388,
// mean temperature 16400 milli deg C and mean
// diversity 837 permille over the ten distinct
// biomes; six evaluations are withheld by name.
// Healing clamps the group size to the legal
// minimum, clamps humidity and precipitation into
// the rainforest window, widens the grazer
// tolerance to include the biome temperature,
// raises the carrying density to the total density,
// adds a placeholder producer and drops the
// duplicate row (all disclosed): summary ok, ten
// biomes, 68 species, total density 49400000,
// mean density 726470, mean diversity 854.
inline State165 make_demo_state165() {
  State165 state;
  state.capacity = 64;
  state.max_species_per_biome = 64;
  state.max_total_density_per_biome = 200000000;

  // Standard seven-species community: two
  // producers, two herbivores, a carnivore, an
  // omnivore and a detritivore. Densities sum to
  // 5220000 milli per km^2 against a carrying
  // density of 10000000 (density ratio 522
  // permille, diversity 860 permille, health 599).
  // Tolerances are wide so the community tolerates
  // every demo climate unless a defect narrows one.
  const auto community = [](Biome165* biome) {
    biome->species.push_back(make_species165(
        "canopy_producer", "Canopy producer",
        Diet165::Producer, Activity165::Sessile, 2000000,
        -50000, 50000, 0, 100000, 150000000, 1));
    biome->species.push_back(make_species165(
        "understory_producer", "Understory producer",
        Diet165::Producer, Activity165::Sessile, 1500000,
        -50000, 50000, 0, 100000, 20000000, 40));
    biome->species.push_back(make_species165(
        "grazer", "Grazer", Diet165::Herbivore,
        Activity165::Diurnal, 500000, -50000, 50000, 0, 100000,
        80000, 12));
    biome->species.push_back(make_species165(
        "night_browser", "Night browser", Diet165::Herbivore,
        Activity165::Nocturnal, 300000, -50000, 50000, 0,
        100000, 25000, 3));
    biome->species.push_back(make_species165(
        "apex_hunter", "Apex hunter", Diet165::Carnivore,
        Activity165::Nocturnal, 20000, -50000, 50000, 0, 100000,
        60000, 1));
    biome->species.push_back(make_species165(
        "opportunist", "Opportunist", Diet165::Omnivore,
        Activity165::Cathemeral, 100000, -50000, 50000, 0,
        100000, 15000, 6));
    biome->species.push_back(make_species165(
        "litter_recycler", "Litter recycler",
        Diet165::Detritivore, Activity165::Nocturnal, 800000,
        -50000, 50000, 0, 100000, 500, 200));
  };

  Biome165 rainforest = make_biome165(
      "rainforest_canopy", "Rainforest canopy",
      Category165::Rainforest, 27000, 85000, 200000, 3000000,
      900, 10000000);
  community(&rainforest);

  Biome165 temperate = make_biome165(
      "temperate_forest", "Temperate forest",
      Category165::TemperateForest, 15000, 60000, 300000,
      1000000, 700, 10000000);
  community(&temperate);

  Biome165 grassland = make_biome165(
      "open_grassland", "Open grassland",
      Category165::Grassland, 20000, 45000, 500000, 600000, 500,
      10000000);
  community(&grassland);

  Biome165 desert = make_biome165(
      "sand_sea", "Sand sea", Category165::Desert, 35000, 20000,
      400000, 100000, 100, 10000000);
  community(&desert);

  Biome165 tundra = make_biome165(
      "frozen_tundra", "Frozen tundra", Category165::Tundra,
      -10000, 60000, 800000, 300000, 300, 10000000);
  community(&tundra);

  Biome165 badlands = make_biome165(
      "cracked_badlands", "Cracked badlands",
      Category165::Grassland, 22000, 40000, 600000, 500000, 400,
      10000000);
  community(&badlands);
  badlands.species[2].group_size = 0;  // grazer

  Biome165 dry = make_biome165(
      "dry_rainforest", "Dry rainforest",
      Category165::Rainforest, 28000, 30000, 200000, 200000,
      900, 10000000);
  community(&dry);

  Biome165 cold = make_biome165(
      "cold_snap", "Cold snap", Category165::Tundra, -15000,
      55000, 900000, 250000, 250, 10000000);
  community(&cold);
  cold.species[2].temp_min_milli_c = 20000;  // grazer

  Biome165 crowded = make_biome165(
      "crowded_savanna", "Crowded savanna",
      Category165::Grassland, 24000, 50000, 700000, 700000, 600,
      1000000);
  community(&crowded);

  // Consumers only: no producer row at all.
  Biome165 rookery = make_biome165(
      "barren_rookery", "Barren rookery", Category165::Coastal,
      18000, 65000, 100000, 900000, 400, 10000000);
  rookery.species.push_back(make_species165(
      "grazer", "Grazer", Diet165::Herbivore,
      Activity165::Diurnal, 500000, -50000, 50000, 0, 100000,
      80000, 12));
  rookery.species.push_back(make_species165(
      "apex_hunter", "Apex hunter", Diet165::Carnivore,
      Activity165::Nocturnal, 20000, -50000, 50000, 0, 100000,
      60000, 1));
  rookery.species.push_back(make_species165(
      "opportunist", "Opportunist", Diet165::Omnivore,
      Activity165::Cathemeral, 100000, -50000, 50000, 0, 100000,
      15000, 6));
  rookery.species.push_back(make_species165(
      "litter_recycler", "Litter recycler",
      Diet165::Detritivore, Activity165::Nocturnal, 800000,
      -50000, 50000, 0, 100000, 500, 200));

  state.biomes.push_back(rainforest);
  state.biomes.push_back(temperate);
  state.biomes.push_back(grassland);
  state.biomes.push_back(desert);
  state.biomes.push_back(tundra);
  state.biomes.push_back(badlands);
  state.biomes.push_back(dry);
  state.biomes.push_back(cold);
  state.biomes.push_back(crowded);
  state.biomes.push_back(rookery);
  state.biomes.push_back(temperate);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte165(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text165(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte165(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text165(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte165(static_cast<unsigned char>(c)))
        return false;
      decoded += c;
      ++i;
      continue;
    }
    if (i + 2 >= encoded.size()) return false;
    const auto hex_value = [](char h) -> int {
      if (h >= '0' && h <= '9') return h - '0';
      if (h >= 'A' && h <= 'F') return h - 'A' + 10;
      return -1;  // lowercase escape: non-canonical
    };
    const int hi = hex_value(encoded[i + 1]);
    const int lo = hex_value(encoded[i + 2]);
    if (hi < 0 || lo < 0) return false;
    const unsigned char byte =
        static_cast<unsigned char>(hi * 16 + lo);
    if (safe_byte165(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines165(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t nl = text.find('\n', begin);
    if (nl == std::string::npos) {
      lines.push_back(text.substr(begin));
      break;
    }
    lines.push_back(text.substr(begin, nl - begin));
    begin = nl + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields165(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin <= line.size()) {
    const std::size_t space = line.find(' ', begin);
    if (space == std::string::npos) {
      fields.push_back(line.substr(begin));
      break;
    }
    fields.push_back(line.substr(begin, space - begin));
    begin = space + 1;
  }
  return fields;
}
inline bool field_value165(
    const std::vector<std::string>& fields, std::size_t at,
    const char* key, std::string* value) {
  if (at >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[at].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[at].substr(prefix.size());
  return true;
}
// Canonical unsigned decimal: no sign, no leading
// zeros, bounded digits.
inline bool parse_u64_165(const std::string& text,
                          std::uint64_t* out) {
  if (text.empty() || text.size() > 19) return false;
  std::uint64_t value = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    value = value * 10 + static_cast<std::uint64_t>(c - '0');
  }
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_i64_165(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_165(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag165(const std::string& text, bool* out) {
  if (text == "0") {
    *out = false;
    return true;
  }
  if (text == "1") {
    *out = true;
    return true;
  }
  return false;
}
inline std::string malformed165(const std::string& where) {
  return err165("Malformed", where);
}
inline bool category_from165(const std::string& name,
                             Category165* out) {
  const Category165 all[] = {
      Category165::Rainforest, Category165::TemperateForest,
      Category165::Grassland,  Category165::Desert,
      Category165::Tundra,     Category165::Wetland,
      Category165::Alpine,     Category165::Coastal};
  for (Category165 value : all)
    if (name == category_name165(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool diet_from165(const std::string& name, Diet165* out) {
  const Diet165 all[] = {Diet165::Producer, Diet165::Herbivore,
                         Diet165::Carnivore, Diet165::Omnivore,
                         Diet165::Detritivore};
  for (Diet165 value : all)
    if (name == diet_name165(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool activity_from165(const std::string& name,
                             Activity165* out) {
  const Activity165 all[] = {Activity165::Diurnal,
                             Activity165::Nocturnal,
                             Activity165::Crepuscular,
                             Activity165::Cathemeral,
                             Activity165::Sessile};
  for (Activity165 value : all)
    if (name == activity_name165(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_line165(const std::string& line,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (line.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed165(std::string(head) + "_count_line");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_165(line.substr(prefix.size()), &parsed)) {
    *error = malformed165(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed165(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize165(const State165& state) {
  std::string out = "weftforge-ecology165 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_species_per_biome=" +
         std::to_string(state.max_species_per_biome);
  out += " max_total_density_per_biome=" +
         std::to_string(state.max_total_density_per_biome);
  out += "\n";
  out += "biomes count=" + std::to_string(state.biomes.size()) +
         "\n";
  for (const Biome165& biome : state.biomes) {
    out += "biome id=" + biome.id;
    out += " name=" + detail::encode_text165(biome.name);
    out += " category=";
    out += category_name165(biome.category);
    out += " temperature_milli_c=" +
           std::to_string(biome.temperature_milli_c);
    out += " humidity_milli_percent=" +
           std::to_string(biome.humidity_milli_percent);
    out += " elevation_milli_m=" +
           std::to_string(biome.elevation_milli_m);
    out += " precipitation_milli_mm=" +
           std::to_string(biome.precipitation_milli_mm);
    out += " vegetation_cover_permille=" +
           std::to_string(biome.vegetation_cover_permille);
    out += " carrying_density_milli_per_km2=" +
           std::to_string(biome.carrying_density_milli_per_km2);
    out += " species=" + std::to_string(biome.species.size());
    out += "\n";
    for (const Species165& species : biome.species) {
      out += "species id=" + species.id;
      out += " common_name=" +
             detail::encode_text165(species.common_name);
      out += " diet=";
      out += diet_name165(species.diet);
      out += " activity=";
      out += activity_name165(species.activity);
      out += " density_milli_per_km2=" +
             std::to_string(species.density_milli_per_km2);
      out += " temp_min_milli_c=" +
             std::to_string(species.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(species.temp_max_milli_c);
      out += " humidity_min_milli_percent=" +
             std::to_string(species.humidity_min_milli_percent);
      out += " humidity_max_milli_percent=" +
             std::to_string(species.humidity_max_milli_percent);
      out += " body_mass_milli_kg=" +
             std::to_string(species.body_mass_milli_kg);
      out += " group_size=" + std::to_string(species.group_size);
      out += "\n";
    }
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, out-of-range parameters,
// species defects) round-trip as diagnostics.
inline std::string deserialize165(const std::string& text,
                                  State165* target) {
  if (target == nullptr)
    return detail::err165("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines165(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-ecology165 1")
    return detail::malformed165("header");
  State165 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields165(next());
    std::string authored;
    std::string capacity;
    std::string max_species;
    std::string max_density;
    if (fields.size() != 5 || fields[0] != "settings" ||
        !detail::field_value165(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value165(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value165(fields, 3,
                                "max_species_per_biome",
                                &max_species) ||
        !detail::field_value165(
            fields, 4, "max_total_density_per_biome",
            &max_density))
      return detail::malformed165("settings");
    bool authored_only = false;
    if (!detail::parse_flag165(authored, &authored_only))
      return detail::malformed165("settings_authored_only");
    if (!authored_only)
      return detail::err165("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_165(capacity, &parsed) ||
        parsed > kMaxBiomes165)
      return detail::malformed165("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_165(max_species, &parsed) ||
        parsed > kMaxSpeciesPerBiome165)
      return detail::malformed165("settings_max_species");
    candidate.max_species_per_biome =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_165(
            max_density, &candidate.max_total_density_per_biome))
      return detail::malformed165("settings_max_density");
  }
  std::size_t biome_count = 0;
  {
    std::string error;
    if (!detail::parse_count_line165(next(), "biomes",
                                     kMaxBiomes165, &biome_count,
                                     &error))
      return error;
  }
  for (std::size_t i = 0; i < biome_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields165(next());
    if (fields.size() != 11 || fields[0] != "biome")
      return detail::malformed165("biome_shape");
    Biome165 biome;
    std::string value;
    if (!detail::field_value165(fields, 1, "id", &biome.id))
      return detail::malformed165("biome_id_field");
    if (!detail::field_value165(fields, 2, "name", &value) ||
        !detail::decode_text165(value, &biome.name))
      return detail::malformed165("biome_name_escape");
    if (!detail::field_value165(fields, 3, "category", &value) ||
        !detail::category_from165(value, &biome.category))
      return detail::malformed165("biome_category");
    const auto number = [&fields, &value](
                            std::size_t at_field, const char* key,
                            std::int64_t* out) {
      return detail::field_value165(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_165(value, out);
    };
    if (!number(4, "temperature_milli_c",
                &biome.temperature_milli_c))
      return detail::malformed165("biome_temperature");
    if (!number(5, "humidity_milli_percent",
                &biome.humidity_milli_percent))
      return detail::malformed165("biome_humidity");
    if (!number(6, "elevation_milli_m", &biome.elevation_milli_m))
      return detail::malformed165("biome_elevation");
    if (!number(7, "precipitation_milli_mm",
                &biome.precipitation_milli_mm))
      return detail::malformed165("biome_precipitation");
    if (!number(8, "vegetation_cover_permille",
                &biome.vegetation_cover_permille))
      return detail::malformed165("biome_vegetation");
    if (!number(9, "carrying_density_milli_per_km2",
                &biome.carrying_density_milli_per_km2))
      return detail::malformed165("biome_carrying_density");
    std::uint64_t species_count = 0;
    if (!detail::field_value165(fields, 10, "species", &value) ||
        !detail::parse_u64_165(value, &species_count) ||
        species_count > kMaxSpeciesPerBiome165)
      return detail::malformed165("biome_species_count");
    for (std::uint64_t s = 0; s < species_count; ++s) {
      const std::vector<std::string> species_fields =
          detail::split_fields165(next());
      if (species_fields.size() != 12 ||
          species_fields[0] != "species")
        return detail::malformed165("species_shape");
      Species165 species;
      if (!detail::field_value165(species_fields, 1, "id",
                                  &species.id))
        return detail::malformed165("species_id_field");
      if (!detail::field_value165(species_fields, 2,
                                  "common_name", &value) ||
          !detail::decode_text165(value, &species.common_name))
        return detail::malformed165("species_name_escape");
      if (!detail::field_value165(species_fields, 3, "diet",
                                  &value) ||
          !detail::diet_from165(value, &species.diet))
        return detail::malformed165("species_diet");
      if (!detail::field_value165(species_fields, 4, "activity",
                                  &value) ||
          !detail::activity_from165(value, &species.activity))
        return detail::malformed165("species_activity");
      const auto species_number =
          [&species_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value165(species_fields,
                                          at_field, key, &value) &&
                   detail::parse_i64_165(value, out);
          };
      if (!species_number(5, "density_milli_per_km2",
                          &species.density_milli_per_km2))
        return detail::malformed165("species_density");
      if (!species_number(6, "temp_min_milli_c",
                          &species.temp_min_milli_c))
        return detail::malformed165("species_temp_min");
      if (!species_number(7, "temp_max_milli_c",
                          &species.temp_max_milli_c))
        return detail::malformed165("species_temp_max");
      if (!species_number(8, "humidity_min_milli_percent",
                          &species.humidity_min_milli_percent))
        return detail::malformed165("species_humidity_min");
      if (!species_number(9, "humidity_max_milli_percent",
                          &species.humidity_max_milli_percent))
        return detail::malformed165("species_humidity_max");
      if (!species_number(10, "body_mass_milli_kg",
                          &species.body_mass_milli_kg))
        return detail::malformed165("species_body_mass");
      if (!species_number(11, "group_size", &species.group_size))
        return detail::malformed165("species_group_size");
      biome.species.push_back(species);
    }
    candidate.biomes.push_back(biome);
  }
  if (next() != "end") return detail::malformed165("missing_end");
  if (at != lines.size()) return detail::malformed165("trailing");
  const std::string error = validate_state165(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity165(
    const Diagnostic165& diagnostic) {
  return std::string(diagnostic_kind_name165(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit165(State165* state,
                             State165 candidate) {
  const std::string error = validate_state165(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic165& diagnostic : diagnostics165(*state))
    ++before[diagnostic_identity165(diagnostic)];
  for (const Diagnostic165& diagnostic :
       diagnostics165(candidate)) {
    const std::string identity =
        diagnostic_identity165(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err165("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Biome165* mutable_biome165(State165* state,
                                  const std::string& id) {
  for (Biome165& biome : state->biomes)
    if (biome.id == id) return &biome;
  return nullptr;
}
inline Species165* mutable_species165(
    Biome165* biome, const std::string& species_id) {
  for (Species165& species : biome->species)
    if (species.id == species_id) return &species;
  return nullptr;
}
inline std::string biome_unknown165(const std::string& id) {
  return err165("BiomeUnknown", "biome=" + id);
}
inline std::string species_unknown165(
    const std::string& id, const std::string& species_id) {
  return err165("SpeciesUnknown",
                "biome=" + id + ":species=" + species_id);
}
}  // namespace detail

inline std::string add_biome165(State165* state,
                                const Biome165& biome) {
  if (state == nullptr)
    return detail::err165("NullTarget", "add_biome");
  State165 candidate = *state;
  candidate.biomes.push_back(biome);
  return detail::commit165(state, std::move(candidate));
}

inline std::string remove_biome165(State165* state,
                                   const std::string& id) {
  if (state == nullptr)
    return detail::err165("NullTarget", "remove_biome");
  if (state->find_biome(id) == nullptr)
    return detail::biome_unknown165(id);
  State165 candidate = *state;
  candidate.biomes.erase(
      std::remove_if(candidate.biomes.begin(),
                     candidate.biomes.end(),
                     [&id](const Biome165& biome) {
                       return biome.id == id;
                     }),
      candidate.biomes.end());
  return detail::commit165(state, std::move(candidate));
}

inline std::string rename_biome_id165(State165* state,
                                      const std::string& id,
                                      const std::string& new_id) {
  if (state == nullptr)
    return detail::err165("NullTarget", "rename_biome_id");
  if (state->find_biome(id) == nullptr)
    return detail::biome_unknown165(id);
  State165 candidate = *state;
  detail::mutable_biome165(&candidate, id)->id = new_id;
  return detail::commit165(state, std::move(candidate));
}

inline std::string set_biome_name165(State165* state,
                                     const std::string& id,
                                     const std::string& name) {
  if (state == nullptr)
    return detail::err165("NullTarget", "set_biome_name");
  if (state->find_biome(id) == nullptr)
    return detail::biome_unknown165(id);
  State165 candidate = *state;
  detail::mutable_biome165(&candidate, id)->name = name;
  return detail::commit165(state, std::move(candidate));
}

// Category and every climate parameter atomically,
// so no intermediate CategoryConflict is created.
inline std::string set_biome_params165(
    State165* state, const std::string& id, Category165 category,
    std::int64_t temperature_milli_c,
    std::int64_t humidity_milli_percent,
    std::int64_t elevation_milli_m,
    std::int64_t precipitation_milli_mm,
    std::int64_t vegetation_cover_permille,
    std::int64_t carrying_density_milli_per_km2) {
  if (state == nullptr)
    return detail::err165("NullTarget", "set_biome_params");
  if (state->find_biome(id) == nullptr)
    return detail::biome_unknown165(id);
  State165 candidate = *state;
  Biome165* biome = detail::mutable_biome165(&candidate, id);
  biome->category = category;
  biome->temperature_milli_c = temperature_milli_c;
  biome->humidity_milli_percent = humidity_milli_percent;
  biome->elevation_milli_m = elevation_milli_m;
  biome->precipitation_milli_mm = precipitation_milli_mm;
  biome->vegetation_cover_permille = vegetation_cover_permille;
  biome->carrying_density_milli_per_km2 =
      carrying_density_milli_per_km2;
  return detail::commit165(state, std::move(candidate));
}

inline std::string add_species165(State165* state,
                                  const std::string& biome_id,
                                  const Species165& species) {
  if (state == nullptr)
    return detail::err165("NullTarget", "add_species");
  if (state->find_biome(biome_id) == nullptr)
    return detail::biome_unknown165(biome_id);
  State165 candidate = *state;
  detail::mutable_biome165(&candidate, biome_id)
      ->species.push_back(species);
  return detail::commit165(state, std::move(candidate));
}

inline std::string remove_species165(
    State165* state, const std::string& biome_id,
    const std::string& species_id) {
  if (state == nullptr)
    return detail::err165("NullTarget", "remove_species");
  const Biome165* biome = state->find_biome(biome_id);
  if (biome == nullptr) return detail::biome_unknown165(biome_id);
  if (biome->find_species(species_id) == nullptr)
    return detail::species_unknown165(biome_id, species_id);
  State165 candidate = *state;
  Biome165* target = detail::mutable_biome165(&candidate, biome_id);
  target->species.erase(
      std::remove_if(target->species.begin(),
                     target->species.end(),
                     [&species_id](const Species165& species) {
                       return species.id == species_id;
                     }),
      target->species.end());
  return detail::commit165(state, std::move(candidate));
}

inline std::string rename_species_id165(
    State165* state, const std::string& biome_id,
    const std::string& species_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err165("NullTarget", "rename_species_id");
  const Biome165* biome = state->find_biome(biome_id);
  if (biome == nullptr) return detail::biome_unknown165(biome_id);
  if (biome->find_species(species_id) == nullptr)
    return detail::species_unknown165(biome_id, species_id);
  State165 candidate = *state;
  detail::mutable_species165(
      detail::mutable_biome165(&candidate, biome_id), species_id)
      ->id = new_id;
  return detail::commit165(state, std::move(candidate));
}

// Diet, activity and every species parameter
// atomically, so no intermediate SpeciesConflict
// or ToleranceConflict is created.
inline std::string set_species165(State165* state,
                                  const std::string& biome_id,
                                  const Species165& species) {
  if (state == nullptr)
    return detail::err165("NullTarget", "set_species");
  const Biome165* biome = state->find_biome(biome_id);
  if (biome == nullptr) return detail::biome_unknown165(biome_id);
  if (biome->find_species(species.id) == nullptr)
    return detail::species_unknown165(biome_id, species.id);
  State165 candidate = *state;
  *detail::mutable_species165(
      detail::mutable_biome165(&candidate, biome_id),
      species.id) = species;
  return detail::commit165(state, std::move(candidate));
}

inline std::string swap_species165(State165* state,
                                   const std::string& biome_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err165("NullTarget", "swap_species");
  const Biome165* biome = state->find_biome(biome_id);
  if (biome == nullptr) return detail::biome_unknown165(biome_id);
  if (biome->find_species(first_id) == nullptr)
    return detail::species_unknown165(biome_id, first_id);
  if (biome->find_species(second_id) == nullptr)
    return detail::species_unknown165(biome_id, second_id);
  State165 candidate = *state;
  Biome165* target = detail::mutable_biome165(&candidate, biome_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->species.size(); ++s) {
    if (target->species[s].id == first_id) first = s;
    if (target->species[s].id == second_id) second = s;
  }
  std::swap(target->species[first], target->species[second]);
  return detail::commit165(state, std::move(candidate));
}

inline std::string set_capacity165(State165* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err165("NullTarget", "set_capacity");
  State165 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit165(state, std::move(candidate));
}

inline std::string set_limits165(
    State165* state, std::size_t max_species_per_biome,
    std::int64_t max_total_density_per_biome) {
  if (state == nullptr)
    return detail::err165("NullTarget", "set_limits");
  State165 candidate = *state;
  candidate.max_species_per_biome = max_species_per_biome;
  candidate.max_total_density_per_biome =
      max_total_density_per_biome;
  return detail::commit165(state, std::move(candidate));
}

inline std::string load_demo165(State165* state) {
  if (state == nullptr)
    return detail::err165("NullTarget", "load_demo");
  State165 candidate = make_demo_state165();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear165(State165* state) {
  if (state == nullptr)
    return detail::err165("NullTarget", "clear");
  State165 candidate = *state;
  candidate.biomes.clear();
  return detail::commit165(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// line. Fixes that would create a knock-on
// diagnostic (a category clamp pushing the
// climate outside a species tolerance, a
// placeholder species over a bound) widen / raise
// the affected authored bound in the same heal,
// disclosed, so the count still strictly drops.
namespace detail {
inline std::int64_t* biome_field165(Biome165* biome,
                                    const std::string& field) {
  if (field == "temperature_milli_c")
    return &biome->temperature_milli_c;
  if (field == "humidity_milli_percent")
    return &biome->humidity_milli_percent;
  if (field == "elevation_milli_m")
    return &biome->elevation_milli_m;
  if (field == "precipitation_milli_mm")
    return &biome->precipitation_milli_mm;
  if (field == "vegetation_cover_permille")
    return &biome->vegetation_cover_permille;
  if (field == "carrying_density_milli_per_km2")
    return &biome->carrying_density_milli_per_km2;
  return nullptr;
}
inline std::int64_t* species_field165(Species165* species,
                                      const std::string& field) {
  if (field == "density_milli_per_km2")
    return &species->density_milli_per_km2;
  if (field == "temp_min_milli_c")
    return &species->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &species->temp_max_milli_c;
  if (field == "humidity_min_milli_percent")
    return &species->humidity_min_milli_percent;
  if (field == "humidity_max_milli_percent")
    return &species->humidity_max_milli_percent;
  if (field == "body_mass_milli_kg")
    return &species->body_mass_milli_kg;
  if (field == "group_size") return &species->group_size;
  return nullptr;
}
inline std::string unique_species_id165(const Biome165& biome,
                                        const std::string& base) {
  if (biome.find_species(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (biome.find_species(id) == nullptr) return id;
  }
  return base + "_x";
}
// Widen every species tolerance in the biome to
// include the biome climate, so a climate heal
// creates no ToleranceConflict.
inline void widen_tolerances165(Biome165* biome) {
  for (Species165& species : biome->species) {
    if (species.temp_min_milli_c > species.temp_max_milli_c)
      std::swap(species.temp_min_milli_c,
                species.temp_max_milli_c);
    if (species.humidity_min_milli_percent >
        species.humidity_max_milli_percent)
      std::swap(species.humidity_min_milli_percent,
                species.humidity_max_milli_percent);
    species.temp_min_milli_c =
        std::min(species.temp_min_milli_c,
                 biome->temperature_milli_c);
    species.temp_max_milli_c =
        std::max(species.temp_max_milli_c,
                 biome->temperature_milli_c);
    species.humidity_min_milli_percent =
        std::min(species.humidity_min_milli_percent,
                 biome->humidity_milli_percent);
    species.humidity_max_milli_percent =
        std::max(species.humidity_max_milli_percent,
                 biome->humidity_milli_percent);
  }
}
// Raise authored bounds so a placeholder species
// creates no CapacityExceeded / DensityOverLimit.
inline void raise_bounds_for_species165(State165* candidate,
                                        Biome165* biome) {
  if (biome->species.size() > candidate->max_species_per_biome)
    candidate->max_species_per_biome = std::min<std::size_t>(
        kMaxSpeciesPerBiome165, biome->species.size());
  const std::int64_t total = total_density165(*biome);
  if (total > candidate->max_total_density_per_biome)
    candidate->max_total_density_per_biome =
        std::min<std::int64_t>(2000000000LL, total);
  if (total > biome->carrying_density_milli_per_km2)
    biome->carrying_density_milli_per_km2 =
        std::min<std::int64_t>(kMaxCarryingDensity165, total);
}
inline Species165 placeholder_species165(const Biome165& biome,
                                         Diet165 diet) {
  const bool producer = diet == Diet165::Producer;
  Species165 species = make_species165(
      unique_species_id165(
          biome, producer ? "placeholder_producer"
                          : "placeholder_herbivore"),
      producer ? "Placeholder producer"
               : "Placeholder herbivore",
      diet,
      producer ? Activity165::Sessile : Activity165::Diurnal,
      1000000, -50000, 50000, 0, 100000,
      producer ? 10000000 : 50000, producer ? 10 : 8);
  // Tolerate the biome climate as authored.
  species.temp_min_milli_c =
      std::min(species.temp_min_milli_c,
               biome.temperature_milli_c);
  species.temp_max_milli_c =
      std::max(species.temp_max_milli_c,
               biome.temperature_milli_c);
  species.humidity_min_milli_percent =
      std::min(species.humidity_min_milli_percent,
               biome.humidity_milli_percent);
  species.humidity_max_milli_percent =
      std::max(species.humidity_max_milli_percent,
               biome.humidity_milli_percent);
  return species;
}
}  // namespace detail

inline std::string heal_first165(State165* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err165("NullTarget", "heal_first");
  const std::vector<Diagnostic165> diagnostics =
      diagnostics165(*state);
  if (diagnostics.empty())
    return detail::err165("NoDiagnostic", "heal_first");
  const Diagnostic165 first = diagnostics.front();
  State165 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind165::CapacityExceeded: {
      if (first.entity == "biomes") {
        candidate.capacity = std::min<std::size_t>(
            kMaxBiomes165, candidate.biomes.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.reference == "species") {
        candidate.max_species_per_biome =
            std::min<std::size_t>(
                kMaxSpeciesPerBiome165,
                candidate.biomes[first.index].species.size());
        action = "raised authored max_species_per_biome to " +
                 std::to_string(
                     candidate.max_species_per_biome) +
                 " (disclosed placeholder)";
      } else {
        const std::int64_t total =
            total_density165(candidate.biomes[first.index]);
        candidate.max_total_density_per_biome =
            std::min<std::int64_t>(2000000000LL, total);
        action =
            "raised authored max_total_density_per_biome to " +
            std::to_string(
                candidate.max_total_density_per_biome) +
            " (disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind165::DuplicateBiomeId: {
      action = "dropped duplicate biome row " + first.subject +
               " (disclosed placeholder)";
      candidate.biomes.erase(candidate.biomes.begin() +
                             static_cast<std::ptrdiff_t>(
                                 first.index));
      break;
    }
    case DiagnosticKind165::EmptyBiomeName: {
      Biome165& biome = candidate.biomes[first.index];
      biome.name = "Unnamed biome";
      action = "authored placeholder biome name for " + biome.id +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind165::ParameterOutOfRange: {
      Biome165& biome = candidate.biomes[first.index];
      if (first.entity == "biome") {
        for (const detail::ParamDomain165& domain :
             detail::biome_domains165(biome)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::biome_field165(&biome, domain.field);
          const std::int64_t placeholder = detail::clamp165(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for " +
                   biome.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        // A clamped climate can still break the
        // category window or a tolerance; settle
        // both in the same heal.
        const CategoryRange165 range =
            category_range165(biome.category);
        biome.temperature_milli_c = detail::clamp165(
            biome.temperature_milli_c, range.temperature_lo,
            range.temperature_hi);
        biome.humidity_milli_percent = detail::clamp165(
            biome.humidity_milli_percent, range.humidity_lo,
            range.humidity_hi);
        biome.precipitation_milli_mm = detail::clamp165(
            biome.precipitation_milli_mm, range.precipitation_lo,
            range.precipitation_hi);
        biome.elevation_milli_m = detail::clamp165(
            biome.elevation_milli_m, range.elevation_lo,
            range.elevation_hi);
        biome.vegetation_cover_permille = detail::clamp165(
            biome.vegetation_cover_permille, range.vegetation_lo,
            range.vegetation_hi);
        detail::widen_tolerances165(&biome);
        if (total_density165(biome) >
            biome.carrying_density_milli_per_km2)
          biome.carrying_density_milli_per_km2 =
              std::min<std::int64_t>(
                  kMaxCarryingDensity165,
                  total_density165(biome));
      } else {
        Species165& species =
            biome.species[first.sub_index];
        const std::string field = first.reference.substr(
            species.id.size() + 1);
        for (const detail::ParamDomain165& domain :
             detail::species_domains165(species)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::species_field165(&species, domain.field);
          const std::int64_t placeholder = detail::clamp165(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for species " +
                   species.id + " in " + biome.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
      }
      break;
    }
    case DiagnosticKind165::CategoryConflict: {
      Biome165& biome = candidate.biomes[first.index];
      const CategoryRange165 range =
          category_range165(biome.category);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp165(*target, lo, hi);
        if (placeholder == *target) return;
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(name) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      fix("temperature_milli_c", &biome.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      fix("humidity_milli_percent",
          &biome.humidity_milli_percent, range.humidity_lo,
          range.humidity_hi);
      fix("precipitation_milli_mm",
          &biome.precipitation_milli_mm, range.precipitation_lo,
          range.precipitation_hi);
      fix("elevation_milli_m", &biome.elevation_milli_m,
          range.elevation_lo, range.elevation_hi);
      fix("vegetation_cover_permille",
          &biome.vegetation_cover_permille, range.vegetation_lo,
          range.vegetation_hi);
      detail::widen_tolerances165(&biome);
      action = "authored placeholder " + fixes + " for " +
               biome.id + " category " +
               category_name165(biome.category) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind165::DuplicateSpeciesId: {
      Biome165& biome = candidate.biomes[first.index];
      action = "dropped duplicate species row " +
               biome.species[first.sub_index].id + " in " +
               biome.id + " (disclosed placeholder)";
      biome.species.erase(biome.species.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind165::DuplicateSpecies: {
      Biome165& biome = candidate.biomes[first.index];
      Species165& species = biome.species[first.sub_index];
      // Group size is part of the signature and
      // touches no density bound.
      const std::int64_t placeholder =
          species.group_size < kMaxGroupSize165
              ? species.group_size + 1
              : species.group_size - 1;
      action = "authored placeholder group_size " +
               std::to_string(placeholder) + " for species " +
               species.id + " in " + biome.id + " (was " +
               std::to_string(species.group_size) +
               ", disclosed placeholder)";
      species.group_size = placeholder;
      break;
    }
    case DiagnosticKind165::SpeciesConflict: {
      Biome165& biome = candidate.biomes[first.index];
      Species165& species = biome.species[first.sub_index];
      std::string fixes;
      if (species.diet == Diet165::Producer &&
          species.activity != Activity165::Sessile) {
        species.activity = Activity165::Sessile;
        fixes = "activity sessile";
      }
      if (species.diet != Diet165::Producer &&
          species.activity == Activity165::Sessile) {
        species.activity = Activity165::Diurnal;
        if (!fixes.empty()) fixes += ", ";
        fixes += "activity diurnal";
      }
      if (species.temp_min_milli_c > species.temp_max_milli_c) {
        std::swap(species.temp_min_milli_c,
                  species.temp_max_milli_c);
        if (!fixes.empty()) fixes += ", ";
        fixes += "temperature tolerance window ordered";
      }
      if (species.humidity_min_milli_percent >
          species.humidity_max_milli_percent) {
        std::swap(species.humidity_min_milli_percent,
                  species.humidity_max_milli_percent);
        if (!fixes.empty()) fixes += ", ";
        fixes += "humidity tolerance window ordered";
      }
      // Ordering a window can expose a tolerance
      // conflict; widen to the biome in the same
      // heal.
      species.temp_min_milli_c =
          std::min(species.temp_min_milli_c,
                   biome.temperature_milli_c);
      species.temp_max_milli_c =
          std::max(species.temp_max_milli_c,
                   biome.temperature_milli_c);
      species.humidity_min_milli_percent =
          std::min(species.humidity_min_milli_percent,
                   biome.humidity_milli_percent);
      species.humidity_max_milli_percent =
          std::max(species.humidity_max_milli_percent,
                   biome.humidity_milli_percent);
      action = "authored placeholder " + fixes +
               " for species " + species.id + " in " + biome.id +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind165::ToleranceConflict: {
      Biome165& biome = candidate.biomes[first.index];
      Species165& species = biome.species[first.sub_index];
      species.temp_min_milli_c =
          std::min(species.temp_min_milli_c,
                   biome.temperature_milli_c);
      species.temp_max_milli_c =
          std::max(species.temp_max_milli_c,
                   biome.temperature_milli_c);
      species.humidity_min_milli_percent =
          std::min(species.humidity_min_milli_percent,
                   biome.humidity_milli_percent);
      species.humidity_max_milli_percent =
          std::max(species.humidity_max_milli_percent,
                   biome.humidity_milli_percent);
      action = "widened placeholder tolerance window of "
               "species " +
               species.id + " in " + biome.id +
               " to include the biome climate (disclosed "
               "placeholder)";
      break;
    }
    case DiagnosticKind165::DensityOverLimit: {
      Biome165& biome = candidate.biomes[first.index];
      if (first.entity == "species") {
        Species165& species = biome.species[first.sub_index];
        const std::int64_t placeholder =
            density_cap165(species.diet);
        action = "authored placeholder "
                 "density_milli_per_km2 " +
                 std::to_string(placeholder) + " for species " +
                 species.id + " in " + biome.id + " (was " +
                 std::to_string(species.density_milli_per_km2) +
                 ", disclosed placeholder)";
        species.density_milli_per_km2 = placeholder;
      } else {
        const std::int64_t total = total_density165(biome);
        const std::int64_t placeholder =
            std::min<std::int64_t>(kMaxCarryingDensity165,
                                   total);
        action = "raised placeholder "
                 "carrying_density_milli_per_km2 to " +
                 std::to_string(placeholder) + " for " +
                 biome.id + " (was " +
                 std::to_string(
                     biome.carrying_density_milli_per_km2) +
                 ", disclosed placeholder)";
        biome.carrying_density_milli_per_km2 = placeholder;
        // A total beyond the carrying cap itself is
        // settled by trimming the densest species.
        while (total_density165(biome) >
               biome.carrying_density_milli_per_km2) {
          Species165* densest = nullptr;
          for (Species165& species : biome.species)
            if (densest == nullptr ||
                species.density_milli_per_km2 >
                    densest->density_milli_per_km2)
              densest = &species;
          if (densest == nullptr ||
              densest->density_milli_per_km2 <= 0)
            break;
          const std::int64_t excess =
              total_density165(biome) -
              biome.carrying_density_milli_per_km2;
          densest->density_milli_per_km2 -=
              std::min(excess, densest->density_milli_per_km2);
        }
      }
      break;
    }
    case DiagnosticKind165::NoProducer:
    case DiagnosticKind165::NoConsumer:
    case DiagnosticKind165::ApexWithoutPrey: {
      Biome165& biome = candidate.biomes[first.index];
      const Diet165 diet =
          first.kind == DiagnosticKind165::NoProducer
              ? Diet165::Producer
              : Diet165::Herbivore;
      const Species165 placeholder =
          detail::placeholder_species165(biome, diet);
      action = "added placeholder " +
               std::string(diet_name165(diet)) + " species " +
               placeholder.id + " to " + biome.id +
               " (disclosed placeholder)";
      biome.species.push_back(placeholder);
      detail::raise_bounds_for_species165(&candidate, &biome);
      break;
    }
  }
  const std::string error = validate_state165(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count165(candidate) >= diagnostics.size())
    return detail::err165(
        "HealNotReducing",
        std::string(diagnostic_kind_name165(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name165(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_ecology_simulation165() {
  return detail::err165(
      "RuntimeEcologySimulationRefused",
      "authored_only=true:runtime_ecology_simulation=NOT_DONE");
}
inline std::string claim_persistence165() {
  return detail::err165("PersistenceRefused",
                        "serialize165=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window165() {
  return detail::err165("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe165(const State165& state) {
  const Summary165 summary = summary165(state);
  return "Ecology165 biomes=" +
         std::to_string(summary.biome_count) + " distinct=" +
         std::to_string(summary.distinct_biome_count) +
         " species=" + std::to_string(summary.species_count) +
         " total_density_milli_per_km2=" +
         std::to_string(summary.total_density_milli_per_km2) +
         " mean_density_milli_per_km2=" +
         std::to_string(summary.mean_density_milli_per_km2) +
         " mean_diversity_permille=" +
         std::to_string(summary.mean_diversity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_ecology_simulation="
         "NOT_DONE persistence=NOT_DONE real_window="
         "NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology / Foliage panel;
// not registered as a panel. English copy only, so
// the i18n table and CJK atlas merge are unchanged.
struct Probe165 {
  bool drawn = false;
  std::string title;
  std::vector<BiomeRow165> biome_rows;
  std::vector<SpeciesRow165> species_rows;
  std::vector<Diagnostic165> diagnostics;
  Summary165 summary;
  std::size_t biome_count = 0;
  std::size_t species_count = 0;
  std::int64_t total_density_milli_per_km2 = 0;
  std::int64_t mean_density_milli_per_km2 = 0;
  std::int64_t mean_diversity_permille = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult165 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t diversity_bars_shown = 0;
  std::size_t species_strips_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t biome_rows_shown = 0;
  std::size_t species_rows_shown = 0;
};

namespace detail {
inline void apply_edit165(State165* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text165(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_biome_id165(const State165& state,
                                      const std::string& base) {
  if (state.find_biome(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_biome(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note165(
    const BiomeEvaluation165& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateBiomeId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult165 render_section165(
    State165* state, Probe165* probe = nullptr) {
  SectionResult165 result;
  Probe165 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe165();
  if (state == nullptr) {
    result.error = detail::err165("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Biome definitions / species & diversity (165)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Biome definitions / species & diversity (165)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology / Foliage below ecology65 and "
      "encounter157; authored_only, runtime ecology "
      "simulation NOT_DONE, real window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##165"))
    detail::apply_edit165(
        state, load_demo165(state),
        "loaded authored demo (11 biome rows, 10 distinct, "
        "67 species, 6 named diagnostics; authored data "
        "only, nothing is simulated)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##165"))
    detail::apply_edit165(state, clear165(state),
                          "cleared to no biome definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##165")) {
    std::string healed;
    const std::string error = heal_first165(state, &healed);
    detail::apply_edit165(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Biome##165")) {
    const std::string id =
        detail::unique_biome_id165(*state, "biome");
    Biome165 biome = make_biome165(
        id, id, Category165::Grassland, 20000, 45000, 500000,
        600000, 500, 10000000);
    biome.species.push_back(make_species165(
        "producer", "Producer", Diet165::Producer,
        Activity165::Sessile, 2000000, -50000, 50000, 0, 100000,
        10000000, 10));
    biome.species.push_back(make_species165(
        "grazer", "Grazer", Diet165::Herbivore,
        Activity165::Diurnal, 500000, -50000, 50000, 0, 100000,
        80000, 12));
    detail::apply_edit165(
        state, add_biome165(state, biome),
        "added grassland biome " + id +
            " (producer + grazer species)");
  }

  const std::vector<BiomeRow165> biome_rows =
      biome_rows165(*state);
  const std::vector<SpeciesRow165> species_rows =
      species_rows165(*state);
  const std::vector<Diagnostic165> diagnostics =
      diagnostics165(*state);
  const Summary165 summary = summary165(*state);
  probe->biome_rows = biome_rows;
  probe->species_rows = species_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->biome_count = summary.biome_count;
  probe->species_count = summary.species_count;
  probe->total_density_milli_per_km2 =
      summary.total_density_milli_per_km2;
  probe->mean_density_milli_per_km2 =
      summary.mean_density_milli_per_km2;
  probe->mean_diversity_permille =
      summary.mean_diversity_permille;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu biome definitions (%zu distinct, known total "
      "density %lld milli per km2, mean density %lld, mean "
      "temperature %lld milli C, mean diversity %lld "
      "permille, %zu withheld), %zu species, capacity %zu, "
      "%zu diagnostics (%zu biome, %zu species, %zu "
      "capacity), summary %s",
      summary.biome_count, summary.distinct_biome_count,
      static_cast<long long>(summary.total_density_milli_per_km2),
      static_cast<long long>(summary.mean_density_milli_per_km2),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(summary.mean_diversity_permille),
      summary.withheld_biome_count, summary.species_count,
      state->capacity, summary.diagnostic_count,
      summary.biome_diag_count, summary.species_diag_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Diversity bars: diversity permille per
  // authored biome row, density ratio as a marker.
  // Withheld rows are grey and named, never shown
  // as a value.
  if (!state->biomes.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->biomes.size()) + 8.0f;
    if (ImGui::BeginChild(
            "##ecology165_diversity", ImVec2(0.0f, canvas_h),
            true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float bar_x = origin.x + label_w;
      const float bar_w = std::max(
          80.0f,
          ImGui::GetContentRegionAvail().x - label_w - 500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "biome (category, temperature, humidity)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "diversity permille (marker: density "
                    "ratio)");
      const ImU32 category_colors[8] = {
          IM_COL32(60, 170, 90, 255),   IM_COL32(90, 150, 80, 255),
          IM_COL32(200, 190, 90, 255),  IM_COL32(240, 170, 80, 255),
          IM_COL32(200, 220, 235, 255), IM_COL32(70, 190, 170, 255),
          IM_COL32(160, 160, 175, 255), IM_COL32(80, 150, 230, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->biomes.size(); ++i) {
        const Biome165& biome = state->biomes[i];
        const bool duplicate = !seen.insert(biome.id).second;
        const BiomeEvaluation165 evaluation =
            evaluate_biome165(*state, biome.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, temp %lld, humidity %lld)", biome.id.c_str(),
            category_name165(biome.category),
            static_cast<long long>(biome.temperature_milli_c),
            static_cast<long long>(biome.humidity_milli_percent));
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w, y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld) {
          const float fraction =
              static_cast<float>(evaluation.diversity_permille) /
              1000.0f;
          const int color_index =
              static_cast<int>(biome.category);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * std::min(fraction, 1.0f),
                     bar_max.y),
              category_colors[color_index]);
          const float ratio_fraction = std::min(
              1.0f, static_cast<float>(
                        evaluation.density_ratio_permille) /
                        1000.0f);
          const float ratio_x = bar_x + bar_w * ratio_fraction;
          draw->AddLine(ImVec2(ratio_x, bar_min.y),
                        ImVec2(ratio_x, bar_max.y),
                        IM_COL32(250, 210, 90, 255), 2.0f);
        }
        draw->AddRect(bar_min, bar_max, IM_COL32(20, 22, 28, 255),
                      0.0f, 0, 1.0f);
        std::string note_text;
        if (duplicate || evaluation.withheld) {
          note_text =
              detail::withheld_note165(evaluation, duplicate);
        } else {
          note_text =
              std::to_string(evaluation.diversity_permille) +
              " permille, density ratio " +
              std::to_string(evaluation.density_ratio_permille) +
              ", health " +
              std::to_string(evaluation.health_permille) + ", " +
              std::to_string(evaluation.species_count) +
              " species";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s", note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.diversity_bars_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Diversity bars: authored rows only; withheld "
        "biomes are grey and named, nothing is simulated.");
  }

  // Species strips: one block per distinct
  // species, width by density, coloured by diet.
  // Withheld biomes are grey and named.
  if (!state->biomes.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->biomes.size()) + 8.0f;
    if (ImGui::BeginChild(
            "##ecology165_species", ImVec2(0.0f, canvas_h), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float plot_x = origin.x + label_w;
      const float plot_w = std::max(
          80.0f,
          ImGui::GetContentRegionAvail().x - label_w - 500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "biome (species, producers, diets)");
      draw->AddText(ImVec2(plot_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "species blocks by diet, width = density");
      const ImU32 diet_colors[5] = {
          IM_COL32(90, 190, 90, 255),  IM_COL32(200, 190, 90, 255),
          IM_COL32(220, 90, 90, 255),  IM_COL32(240, 150, 80, 255),
          IM_COL32(150, 120, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->biomes.size(); ++i) {
        const Biome165& biome = state->biomes[i];
        const bool duplicate = !seen.insert(biome.id).second;
        const BiomeEvaluation165 evaluation =
            evaluate_biome165(*state, biome.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu species, %zu producers, %zu diets)",
            biome.id.c_str(), evaluation.species_count,
            evaluation.producer_count,
            evaluation.distinct_diet_count);
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 plot_min(plot_x, y + 4.0f);
        const ImVec2 plot_max(plot_x + plot_w, y + strip_h - 6.0f);
        draw->AddRectFilled(plot_min, plot_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.total_density_milli_per_km2 > 0) {
          float cursor = plot_x;
          for (const Species165* species :
               distinct_species165(biome)) {
            const float block_w =
                plot_w *
                static_cast<float>(
                    species->density_milli_per_km2) /
                static_cast<float>(
                    evaluation.total_density_milli_per_km2);
            const int color_index =
                static_cast<int>(species->diet);
            draw->AddRectFilled(
                ImVec2(cursor, plot_min.y),
                ImVec2(cursor + block_w, plot_max.y),
                diet_colors[color_index]);
            draw->AddRect(ImVec2(cursor, plot_min.y),
                          ImVec2(cursor + block_w, plot_max.y),
                          IM_COL32(20, 22, 28, 255), 0.0f, 0, 1.0f);
            if (block_w > 44.0f)
              draw->AddText(ImVec2(cursor + 3.0f, y + 7.0f),
                            IM_COL32(20, 22, 28, 255),
                            species->id.c_str());
            cursor += block_w;
          }
        }
        draw->AddRect(plot_min, plot_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0, 1.0f);
        std::string note_text;
        if (duplicate || evaluation.withheld) {
          note_text =
              detail::withheld_note165(evaluation, duplicate);
        } else {
          note_text = std::to_string(evaluation.species_count) +
                      " species, total density " +
                      std::to_string(
                          evaluation
                              .total_density_milli_per_km2) +
                      " milli per km2";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s", note_text.c_str());
        draw->AddText(ImVec2(plot_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.species_strips_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Species strips: authored species only (producer "
        "green, herbivore straw, carnivore red, omnivore "
        "orange, detritivore brown); withheld biomes are "
        "grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic165& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!biome_rows.empty() &&
      ImGui::BeginTable("##ecology165_biomes_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Biome",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Category",
                            ImGuiTableColumnFlags_WidthFixed,
                            150.0f);
    ImGui::TableSetupColumn("Temp / humidity",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Precipitation",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Diversity",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Species",
                            ImGuiTableColumnFlags_WidthFixed,
                            110.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const BiomeRow165& row : biome_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.biome_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.category.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld milli C, %lld milli pct",
                  static_cast<long long>(row.temperature_milli_c),
                  static_cast<long long>(
                      row.humidity_milli_percent));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli mm",
          static_cast<long long>(row.precipitation_milli_mm));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.diversity_permille),
          static_cast<long long>(row.density_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu species", row.species_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text165(row.status);
      ++result.biome_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!species_rows.empty() &&
      ImGui::BeginTable("##ecology165_species_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Biome",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Species",
                            ImGuiTableColumnFlags_WidthFixed,
                            150.0f);
    ImGui::TableSetupColumn("Diet / activity",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Density",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Mass / group",
                            ImGuiTableColumnFlags_WidthFixed,
                            230.0f);
    ImGui::TableSetupColumn("Group",
                            ImGuiTableColumnFlags_WidthFixed,
                            80.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const SpeciesRow165& row : species_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.biome_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.species_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%s / %s", row.diet.c_str(),
                  row.activity.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli per km2",
          static_cast<long long>(row.density_milli_per_km2));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld milli kg / group %lld",
          static_cast<long long>(row.body_mass_milli_kg),
          static_cast<long long>(row.group_size));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%lld", static_cast<long long>(row.group_size));
      ImGui::TableSetColumnIndex(6);
      detail::status_text165(row.status);
      ++result.species_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!state->last_error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", state->last_error.c_str());
    ImGui::PopStyleColor();
  } else if (!state->last_status.empty()) {
    ImGui::PushStyleColor(
        ImGuiCol_Text,
        ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("%s", state->last_status.c_str());
    ImGui::PopStyleColor();
  }
  probe->footer = describe165(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::ecology165
