#pragma once

// Shuttleforge ecosystem simulation, CPU data layer
// (2026-12-25, clean-room; serves natural worlds).
//
// Scope honesty: a deterministic game-ecology model, not
// ecology. Parameters are plausible game values chosen for
// bounded, readable dynamics over a game year; nothing here
// is measured field data and no population curve from this
// layer is a claim about real grass/deer/wolves. Plants and
// animals exist as individuals (near LOD) and as aggregate
// communities/populations (far LOD); materialize/collapse
// converts between the two conserving count. Weather input
// is an EnvDay value (adapter from weather.h WeatherParams
// included); soil moisture is a one-bucket data layer.
// Drinking takes a shallow-water depth / WadingSample.
// Fleeing itself lives in the AI layer (ai_behavior.h
// perception + behaviour tree); this layer only exposes the
// species perception/flee parameters and a should_flee
// predicate. No scene entities are spawned, nothing is
// rendered, no RHI/GPU. Real GPU NOT_VERIFIED (unchanged
// caliber: carrier 0/4, template 0/7, READY NONE).

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/world/save_versioning.h"
#include "weftforge/world/shallow_water.h"
#include "weftforge/world/weather.h"

namespace wf::eco {

enum class EcoError : std::uint8_t {
  None,
  InvalidParams,
  InvalidAmount,
  UnknownSpecies,
  UnknownCommunity,
  UnknownPopulation,
  AlreadyDead,
  BadSaveData,
};

struct EcoResult {
  EcoError error = EcoError::None;
  int index = -1;
  bool ok() const { return error == EcoError::None; }
};

enum class Season : std::uint8_t { Spring, Summer, Autumn, Winter };

inline Season season_of_day(int day_of_year) {
  int d = ((day_of_year % 365) + 365) % 365;
  if (d >= 59 && d < 151) return Season::Spring;   // Mar-May
  if (d >= 151 && d < 243) return Season::Summer;  // Jun-Aug
  if (d >= 243 && d < 334) return Season::Autumn;  // Sep-Nov
  return Season::Winter;
}

// Astronomical daylight approximation (declination model).
inline double daylight_hours(int day_of_year, double latitude_deg = 40.0) {
  const double pi = 3.14159265358979323846;
  double decl = -23.44 * std::cos(2.0 * pi * (day_of_year + 10) / 365.0);
  double lat = latitude_deg * pi / 180.0;
  double dec = decl * pi / 180.0;
  double cos_h = -std::tan(lat) * std::tan(dec);
  cos_h = std::clamp(cos_h, -1.0, 1.0);
  return 2.0 * std::acos(cos_h) * 180.0 / pi / 15.0;
}

namespace detail {
inline std::uint64_t splitmix64(std::uint64_t& s) {
  s += 0x9e3779b97f4a7c15ULL;
  std::uint64_t z = s;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
inline double unit_from(std::uint64_t v) {
  return static_cast<double>(v >> 11) *
         (1.0 / 9007199254740992.0);  // [0,1)
}
inline double clamp01(double v) { return std::clamp(v, 0.0, 1.0); }
}  // namespace detail

// One day of environment forcing for the ecosystem.
struct EnvDay {
  double daylight_h = 12.0;
  double cloud_cover = 0.2;   // 0..1
  double precip_mm = 0.0;     // liquid-equivalent this day
  double temperature_c = 15.0;
  Season season = Season::Spring;
  bool valid() const {
    return std::isfinite(daylight_h) && daylight_h >= 0.0 &&
           daylight_h <= 24.0 && std::isfinite(cloud_cover) &&
           cloud_cover >= 0.0 && cloud_cover <= 1.0 &&
           std::isfinite(precip_mm) && precip_mm >= 0.0 &&
           std::isfinite(temperature_c);
  }
};

// Adapter: weather.h hourly params -> one ecosystem day.
// Snow contributes less immediate soil water than rain.
inline EnvDay env_from_weather(const world::WeatherParams& w,
                               double daylight_h, Season season) {
  EnvDay e;
  e.daylight_h = daylight_h;
  e.cloud_cover = w.cloud_cover;
  e.precip_mm = w.precip_mm_h * 24.0 * (1.0 - 0.7 * w.snow_fraction);
  e.temperature_c = w.temperature_c;
  e.season = season;
  return e;
}

// Deterministic synthetic climate for a day index (game
// values). drought_factor scales precipitation (1 = normal,
// 0.35 = drought year). Same (day, drought, seed) -> same env.
inline EnvDay climate_env_for_day(std::uint64_t day_index,
                                  double drought_factor = 1.0,
                                  std::uint64_t seed = 0xEC05ULL) {
  const double pi = 3.14159265358979323846;
  int doy = static_cast<int>(day_index % 365);
  EnvDay e;
  e.season = season_of_day(doy);
  e.daylight_h = daylight_hours(doy);
  e.temperature_c =
      11.0 + 13.0 * std::sin(2.0 * pi * (doy - 100) / 365.0);
  std::uint64_t s = seed ^ (day_index * 0x9e3779b97f4a7c15ULL);
  double u1 = detail::unit_from(detail::splitmix64(s));
  double u2 = detail::unit_from(detail::splitmix64(s));
  double seasonal_rain =
      0.75 + 0.45 * std::sin(2.0 * pi * (doy - 60) / 365.0);
  if (u1 < 0.42 * seasonal_rain) {
    e.precip_mm = (2.5 + 17.0 * u2 * u2) * seasonal_rain *
                  std::max(0.0, drought_factor);
    e.cloud_cover = 0.65 + 0.35 * u2;
    e.temperature_c -= 2.0;
  } else {
    e.precip_mm = 0.0;
    e.cloud_cover = 0.08 + 0.35 * u2;
  }
  if (e.temperature_c < 0.0) e.precip_mm *= 0.4;  // snow holds water back
  return e;
}

// One-bucket soil moisture (mm of stored water).
struct SoilMoisture {
  double capacity_mm = 120.0;
  double level_mm = 75.0;
  double fraction() const {
    return capacity_mm > 0.0
               ? detail::clamp01(level_mm / capacity_mm)
               : 0.0;
  }
  void update(const EnvDay& env, double dt_days = 1.0) {
    double evap = (0.5 + 0.13 * std::max(0.0, env.temperature_c)) *
                  (env.daylight_h / 12.0) *
                  (1.0 - 0.5 * env.cloud_cover);
    level_mm += env.precip_mm * dt_days - evap * dt_days;
    level_mm = std::clamp(level_mm, 0.0, capacity_mm);
  }
};

// ---- Plants ---------------------------------------------------

struct PlantSpecies {
  std::string id;
  double growth_rate = 0.02;    // growth 0..1 per day at optimum
  double mature_growth = 0.6;   // growth at which it can flower
  double flower_days = 14.0;
  double fruit_yield = 10.0;    // fruit units at full crop
  double fruit_regrow_days = 20.0;
  double lifespan_days = 3650.0;
  bool perennial = true;
  bool stump_regrow = true;     // coppicing after felling
  double temp_min_c = 0.0;
  double temp_opt_c = 20.0;
  double temp_max_c = 38.0;
  double moisture_opt = 0.5;    // soil fraction optimum
  double light_need = 0.55;     // fraction of a bright day needed
  double max_density_per_m2 = 0.1;
  double biomass_per_plant_kg = 50.0;
  bool valid() const {
    return !id.empty() && growth_rate > 0.0 && mature_growth > 0.0 &&
           mature_growth <= 1.0 && flower_days > 0.0 &&
           fruit_yield >= 0.0 && fruit_regrow_days > 0.0 &&
           lifespan_days > 0.0 && temp_min_c < temp_opt_c &&
           temp_opt_c < temp_max_c && moisture_opt >= 0.0 &&
           moisture_opt <= 1.0 && light_need > 0.0 &&
           max_density_per_m2 > 0.0 && biomass_per_plant_kg > 0.0;
  }
};

// Growth multipliers in [0,1] (game model).
inline double light_factor(const PlantSpecies& sp, const EnvDay& env) {
  double avail = (env.daylight_h / 14.0) * (1.0 - 0.7 * env.cloud_cover);
  return detail::clamp01(avail / sp.light_need);
}
inline double temp_factor(const PlantSpecies& sp, const EnvDay& env) {
  double t = env.temperature_c;
  if (t <= sp.temp_min_c || t >= sp.temp_max_c) return 0.0;
  if (t < sp.temp_opt_c)
    return (t - sp.temp_min_c) / (sp.temp_opt_c - sp.temp_min_c);
  return (sp.temp_max_c - t) / (sp.temp_max_c - sp.temp_opt_c);
}
inline double moisture_factor(const PlantSpecies& sp, double soil_frac) {
  // Asymmetric: drought limits hard, excess water only mildly
  // (waterlogging), so a wet year is not worse than a dry one.
  if (soil_frac < sp.moisture_opt)
    return detail::clamp01(soil_frac / std::max(0.05, sp.moisture_opt));
  return detail::clamp01(1.0 - (soil_frac - sp.moisture_opt) * 0.45);
}
inline double env_growth_factor(const PlantSpecies& sp, const EnvDay& env,
                                double soil_frac) {
  // Geometric-mean style combination: one poor factor limits
  // growth hard, but three mediocre factors do not multiply
  // to near-zero. Any zero factor still means no growth.
  double p = light_factor(sp, env) * temp_factor(sp, env) *
             moisture_factor(sp, soil_frac);
  return p <= 0.0 ? 0.0 : std::pow(p, 0.6);
}

enum class PlantStage : std::uint8_t {
  Seed,
  Sprout,
  Mature,
  Flowering,
  Fruiting,
  Withered,
  Stump,
  Dead,
};

struct PlantIndividual {
  int species = -1;
  int community = -1;  // owning community index, -1 = standalone
  PlantStage stage = PlantStage::Seed;
  double age_days = 0.0;
  double growth = 0.01;  // 0..1 size
  double health = 1.0;   // 0..1
  double fruit = 0.0;    // fruit units available
  double stage_days = 0.0;
  double x = 0.0, z = 0.0;

  bool alive() const { return stage != PlantStage::Dead; }

  void update_day(const PlantSpecies& sp, const EnvDay& env,
                  double soil_frac, double competition = 0.0,
                  double dt_days = 1.0) {
    if (stage == PlantStage::Dead || dt_days <= 0.0) return;
    age_days += dt_days;
    stage_days += dt_days;
    double f = env_growth_factor(sp, env, soil_frac);
    double stress = (moisture_factor(sp, soil_frac) < 0.15 ||
                     env.temperature_c < sp.temp_min_c - 5.0 ||
                     env.temperature_c > sp.temp_max_c + 5.0)
                        ? 1.0
                        : 0.0;
    health = detail::clamp01(health + (stress > 0.0 ? -0.012 : 0.006) *
                                           dt_days);
    if (health <= 0.0 && stage != PlantStage::Withered &&
        stage != PlantStage::Stump) {
      set_stage(PlantStage::Withered);
      fruit = 0.0;
      return;
    }
    switch (stage) {
      case PlantStage::Seed:
        if (soil_frac > 0.25 && temp_factor(sp, env) > 0.2 &&
            stage_days >= 3.0)
          set_stage(PlantStage::Sprout);
        break;
      case PlantStage::Stump:
        // Coppice regrowth once conditions allow.
        if (stage_days >= 20.0 && soil_frac > 0.1 &&
            env.temperature_c > sp.temp_min_c) {
          growth = 0.05;
          health = std::max(health, 0.6);
          set_stage(PlantStage::Sprout);
        }
        break;
      case PlantStage::Withered:
        if (stage_days >= 30.0) set_stage(PlantStage::Dead);
        break;
      default: {
        double comp = 1.0 - 0.7 * detail::clamp01(competition);
        growth = std::min(1.0, growth + sp.growth_rate * f * comp *
                                            dt_days);
        if (!sp.perennial && age_days > sp.lifespan_days) {
          set_stage(PlantStage::Withered);
          fruit = 0.0;
          break;
        }
        if (stage == PlantStage::Sprout &&
            growth >= sp.mature_growth) {
          set_stage(PlantStage::Mature);
        } else if (stage == PlantStage::Mature &&
                   (env.season == Season::Spring ||
                    env.season == Season::Summer) &&
                   temp_factor(sp, env) > 0.4 && sp.fruit_yield > 0.0) {
          set_stage(PlantStage::Flowering);
        } else if (stage == PlantStage::Flowering) {
          if (env.season == Season::Winter)
            set_stage(PlantStage::Mature);
          else if (stage_days >= sp.flower_days)
            set_stage(PlantStage::Fruiting);
        } else if (stage == PlantStage::Fruiting) {
          fruit = std::min(sp.fruit_yield,
                           fruit + sp.fruit_yield /
                                       sp.fruit_regrow_days * f *
                                       dt_days);
          if (env.season == Season::Winter) {
            fruit *= std::max(0.0, 1.0 - 0.1 * dt_days);
            if (fruit < 0.01) {
              fruit = 0.0;
              set_stage(PlantStage::Mature);
            }
          }
        }
        break;
      }
    }
  }

  // Harvest up to `want` fruit units; returns units taken.
  double harvest_fruit(double want) {
    if (want <= 0.0 || fruit <= 0.0) return 0.0;
    double taken = std::min(want, fruit);
    fruit -= taken;
    return taken;
  }

  // Fell the plant; returns harvested biomass kg. Coppicing
  // species leave a stump that can regrow, others die.
  double fell(const PlantSpecies& sp) {
    if (!alive() || stage == PlantStage::Stump ||
        stage == PlantStage::Seed)
      return 0.0;
    double biomass = growth * sp.biomass_per_plant_kg;
    growth = 0.0;
    fruit = 0.0;
    set_stage(sp.stump_regrow ? PlantStage::Stump : PlantStage::Dead);
    return biomass;
  }

 private:
  void set_stage(PlantStage s) {
    stage = s;
    stage_days = 0.0;
  }
};

// Aggregate plant stand (far LOD / grazing pool).
struct PlantCommunity {
  int species = -1;
  double area_m2 = 10000.0;
  double plant_count = 100.0;   // fractional: aggregate
  double biomass_kg = 1000.0;
  double fruit_pool = 0.0;
  bool far_lod = false;
  int update_interval_days = 7;  // far LOD cadence
  int days_since_update = 0;

  double carrying_count(const PlantSpecies& sp) const {
    return area_m2 * sp.max_density_per_m2;
  }
  double carrying_biomass(const PlantSpecies& sp) const {
    return carrying_count(sp) * sp.biomass_per_plant_kg;
  }
  double competition(const PlantSpecies& sp) const {
    double k = carrying_count(sp);
    return k > 0.0 ? detail::clamp01(plant_count / k) : 1.0;
  }
  double mean_growth(const PlantSpecies& sp) const {
    double denom = plant_count * sp.biomass_per_plant_kg;
    return denom > 0.0 ? detail::clamp01(biomass_kg / denom) : 0.0;
  }

  void update(const PlantSpecies& sp, const EnvDay& env,
              double soil_frac, double dt_days) {
    if (dt_days <= 0.0) return;
    double f = env_growth_factor(sp, env, soil_frac);
    double kb = carrying_biomass(sp);
    // Logistic biomass; seed rain keeps a grazed-out stand
    // recoverable instead of stuck at exactly zero.
    double r = sp.growth_rate * 2.5;
    double db = r * f * biomass_kg *
                std::max(-1.0, 1.0 - biomass_kg / kb) * dt_days;
    biomass_kg = std::max(0.0, biomass_kg + db);
    if (biomass_kg < 1.0 && f > 0.1)
      biomass_kg += 2.0 * f * dt_days;  // seed rain / rhizomes
    double kc = carrying_count(sp);
    double dn = 0.004 * f * plant_count *
                std::max(-1.0, 1.0 - plant_count / kc) * dt_days;
    plant_count = std::max(0.0, plant_count + dn);
    if (moisture_factor(sp, soil_frac) < 0.1)
      plant_count *= std::max(0.0, 1.0 - 0.002 * dt_days);  // drought die-off
    // Fruit pool: produced in season by mature stands,
    // decays in winter.
    double cap = plant_count * sp.fruit_yield;
    if (env.season != Season::Winter &&
        mean_growth(sp) >= sp.mature_growth * 0.8) {
      fruit_pool = std::min(
          cap, fruit_pool + cap / sp.fruit_regrow_days * f * dt_days);
    } else {
      fruit_pool *= std::max(0.0, 1.0 - 0.05 * dt_days);
    }
    fruit_pool = std::min(fruit_pool, cap);
  }

  double consume_biomass(double want_kg) {
    double eaten = std::clamp(want_kg, 0.0, biomass_kg);
    biomass_kg -= eaten;
    return eaten;
  }
  double harvest_fruit(double want) {
    double taken = std::clamp(want, 0.0, fruit_pool);
    fruit_pool -= taken;
    return taken;
  }
};

// ---- Animals --------------------------------------------------

enum class Diet : std::uint8_t { Herbivore, Carnivore, Omnivore };
enum class Activity : std::uint8_t { Diurnal, Nocturnal, Crepuscular };

struct AnimalSpecies {
  std::string id;
  Diet diet = Diet::Herbivore;
  double birth_rate = 0.008;    // per day at full satiety
  double death_rate = 0.003;    // per day baseline
  double starve_rate = 0.01;    // extra per day at zero satiety
  double carrying_capacity = 300.0;
  // Herbivore: kg forage/day. Carnivore: kills/day needed.
  double food_need_per_day = 1.5;
  double half_saturation = 5000.0;  // food pool at half intake
  double kill_rate_max = 0.05;      // kills/day/predator at prey>>half
  double perception_radius_m = 40.0;
  double flee_speed_ms = 8.0;
  Activity activity = Activity::Diurnal;
  bool migratory = false;
  double migration_fraction = 0.3;  // share leaving each year
  Season migration_season = Season::Autumn;
  double migration_dir_rad = 3.141592653589793;  // heading when leaving
  bool valid() const {
    return !id.empty() && birth_rate >= 0.0 && death_rate >= 0.0 &&
           starve_rate >= 0.0 && carrying_capacity > 0.0 &&
           food_need_per_day > 0.0 && half_saturation > 0.0 &&
           kill_rate_max >= 0.0 && perception_radius_m > 0.0 &&
           flee_speed_ms > 0.0 && migration_fraction >= 0.0 &&
           migration_fraction <= 1.0;
  }
};

// Circadian activity 0..1 at an hour of day.
inline double activity_factor(const AnimalSpecies& sp, double hour) {
  const double pi = 3.14159265358979323846;
  double h = std::fmod(std::fmod(hour, 24.0) + 24.0, 24.0);
  auto bump = [&](double center, double width) {
    double d = std::abs(h - center);
    d = std::min(d, 24.0 - d);
    return std::exp(-(d * d) / (2.0 * width * width));
  };
  switch (sp.activity) {
    case Activity::Diurnal:
      return detail::clamp01(0.5 + 0.5 * std::sin(pi * (h - 6.0) / 12.0));
    case Activity::Nocturnal:
      return detail::clamp01(0.5 - 0.5 * std::sin(pi * (h - 6.0) / 12.0));
    case Activity::Crepuscular:
      return detail::clamp01(std::max(bump(6.0, 1.8), bump(18.5, 1.8)));
  }
  return 0.5;
}

struct AnimalPopulation {
  int species = -1;
  double count = 50.0;      // fractional: aggregate
  double satiety = 1.0;     // last day's food intake / need, 0..1
  int food_community = -1;  // herbivore forage source
  int prey_population = -1; // carnivore prey
  double external_pool = 0.0;  // migrated away, may return
  bool far_lod = false;
  int update_interval_days = 7;
  int days_since_update = 0;
  double total_births = 0.0, total_deaths = 0.0;
  double total_predation_deaths = 0.0;
  double total_migrated_out = 0.0, total_migrated_in = 0.0;
};

// Near-LOD individual needs state. Movement/perception
// decisions live in the AI layer; this is the body clock.
struct AnimalIndividual {
  int species = -1;
  double hunger = 0.2;  // 0 fed .. 1 starving
  double thirst = 0.2;
  double energy = 0.8;  // 0 exhausted .. 1 rested
  double x = 0.0, z = 0.0;

  void update_hour(const AnimalSpecies& sp, double hour,
                   double dt_hours = 1.0) {
    if (dt_hours <= 0.0) return;
    double act = activity_factor(sp, hour);
    hunger = detail::clamp01(
        hunger + dt_hours / 24.0 * (0.55 + 0.45 * act));
    thirst = detail::clamp01(
        thirst + dt_hours / 24.0 * (0.8 + 0.5 * act));
    energy = detail::clamp01(
        energy + dt_hours / 24.0 * (act > 0.5 ? -0.9 : 1.4));
  }
  void eat(double satiety_amount) {  // 1.0 = a full day's food
    hunger = detail::clamp01(hunger - std::max(0.0, satiety_amount));
  }
  // Drink from shallow water; too-shallow film does not count.
  bool drink(double water_depth_m) {
    if (water_depth_m < 0.02) return false;
    thirst = 0.0;
    return true;
  }
  bool drink(const world::WadingSample& w) { return drink(w.depth_m); }
  // Predicate for the AI layer: flee decision parameters come
  // from the species; pathing/steering is AI's job.
  bool should_flee(const AnimalSpecies& sp, double threat_dist_m,
                   bool threat_visible) const {
    return threat_visible && threat_dist_m < sp.perception_radius_m;
  }
};

// ---- Ecosystem ------------------------------------------------

struct Ecosystem {
  std::vector<PlantSpecies> plant_species;
  std::vector<AnimalSpecies> animal_species;
  std::vector<PlantCommunity> communities;
  std::vector<AnimalPopulation> populations;
  std::vector<PlantIndividual> plants;    // near-LOD individuals
  std::vector<AnimalIndividual> animals;  // near-LOD individuals
  SoilMoisture soil;
  std::uint64_t day = 0;
  std::uint64_t rng_state = 0xEC051234ULL;
  double drought_factor = 1.0;
  // Far-LOD shard budget: at most this many due far
  // communities+populations update per day (round-robin);
  // the rest accumulate days and update with larger dt.
  int far_budget_per_day = 64;
  std::size_t far_cursor = 0;

  EcoResult add_plant_species(PlantSpecies sp) {
    if (!sp.valid()) return {EcoError::InvalidParams, -1};
    for (const auto& s : plant_species)
      if (s.id == sp.id) return {EcoError::InvalidParams, -1};
    plant_species.push_back(std::move(sp));
    return {EcoError::None, static_cast<int>(plant_species.size()) - 1};
  }
  EcoResult add_animal_species(AnimalSpecies sp) {
    if (!sp.valid()) return {EcoError::InvalidParams, -1};
    for (const auto& s : animal_species)
      if (s.id == sp.id) return {EcoError::InvalidParams, -1};
    animal_species.push_back(std::move(sp));
    return {EcoError::None, static_cast<int>(animal_species.size()) - 1};
  }
  EcoResult add_community(PlantCommunity c) {
    if (c.species < 0 ||
        c.species >= static_cast<int>(plant_species.size()))
      return {EcoError::UnknownSpecies, -1};
    if (c.area_m2 <= 0.0 || c.plant_count < 0.0 || c.biomass_kg < 0.0 ||
        c.fruit_pool < 0.0 || c.update_interval_days < 1)
      return {EcoError::InvalidParams, -1};
    communities.push_back(c);
    return {EcoError::None, static_cast<int>(communities.size()) - 1};
  }
  EcoResult add_population(AnimalPopulation p) {
    if (p.species < 0 ||
        p.species >= static_cast<int>(animal_species.size()))
      return {EcoError::UnknownSpecies, -1};
    if (p.count < 0.0 || p.update_interval_days < 1)
      return {EcoError::InvalidParams, -1};
    if (p.food_community >= static_cast<int>(communities.size()))
      return {EcoError::UnknownCommunity, -1};
    if (p.prey_population >= static_cast<int>(populations.size()))
      return {EcoError::UnknownPopulation, -1};
    populations.push_back(p);
    return {EcoError::None, static_cast<int>(populations.size()) - 1};
  }

  // Advance one game day under explicit environment forcing.
  EcoError step_day(const EnvDay& env) {
    if (!env.valid()) return EcoError::InvalidParams;
    soil.update(env, 1.0);
    double soil_frac = soil.fraction();

    // Far-LOD sharding: decide which due far aggregates run
    // today. Near aggregates and individuals run daily.
    auto due_far = [&](bool far, int interval, int since) {
      return far && since + 1 >= interval;
    };
    std::vector<int> far_comm, far_pop;
    for (int i = 0; i < static_cast<int>(communities.size()); ++i)
      if (due_far(communities[i].far_lod,
                  communities[i].update_interval_days,
                  communities[i].days_since_update))
        far_comm.push_back(i);
    for (int i = 0; i < static_cast<int>(populations.size()); ++i)
      if (due_far(populations[i].far_lod,
                  populations[i].update_interval_days,
                  populations[i].days_since_update))
        far_pop.push_back(i);
    int budget = std::max(0, far_budget_per_day);
    auto take_shard = [&](std::vector<int>& due) {
      std::vector<char> run(communities.size() + populations.size(), 0);
      (void)run;
      if (static_cast<int>(due.size()) <= budget) {
        budget -= static_cast<int>(due.size());
        return due;
      }
      std::vector<int> out;
      for (int k = 0; k < budget; ++k)
        out.push_back(due[(far_cursor + k) % due.size()]);
      far_cursor += static_cast<std::size_t>(budget);
      budget = 0;
      return out;
    };
    std::vector<int> run_comm = take_shard(far_comm);
    std::vector<int> run_pop = take_shard(far_pop);
    auto in_list = [](const std::vector<int>& v, int i) {
      return std::find(v.begin(), v.end(), i) != v.end();
    };

    for (int i = 0; i < static_cast<int>(communities.size()); ++i) {
      PlantCommunity& c = communities[i];
      if (!c.far_lod) {
        c.update(plant_species[c.species], env, soil_frac, 1.0);
        c.days_since_update = 0;
      } else if (in_list(run_comm, i)) {
        c.update(plant_species[c.species], env, soil_frac,
                 c.days_since_update + 1.0);
        c.days_since_update = 0;
      } else {
        ++c.days_since_update;
      }
    }
    // Near-LOD plant individuals; competition from their
    // community when tagged, else a mild default.
    for (auto& p : plants) {
      double comp = 0.3;
      if (p.community >= 0 &&
          p.community < static_cast<int>(communities.size()))
        comp = communities[p.community].competition(
            plant_species[p.species]);
      p.update_day(plant_species[p.species], env, soil_frac, comp, 1.0);
    }

    // Feeding. Herbivores graze their community (fruit first
    // for omnivores is a caller choice; aggregate model eats
    // biomass, fruit pool is the harvestable surplus).
    for (auto& pop : populations) {
      const AnimalSpecies& sp = animal_species[pop.species];
      pop.satiety = 1.0;
      if (pop.count <= 0.0) continue;
      if (sp.diet != Diet::Carnivore && pop.food_community >= 0) {
        PlantCommunity& c = communities[pop.food_community];
        double demand = pop.count * sp.food_need_per_day;
        double pool = c.biomass_kg;
        double want = demand * pool / (pool + sp.half_saturation);
        // Never strip more than 1.2% of standing biomass/day:
        // roots and seed bank survive grazing pressure.
        want = std::min(want, pool * 0.012);
        double eaten = c.consume_biomass(want);
        pop.satiety = demand > 0.0 ? detail::clamp01(eaten / demand)
                                   : 1.0;
      }
      if (sp.diet != Diet::Herbivore && pop.prey_population >= 0) {
        AnimalPopulation& prey = populations[pop.prey_population];
        double jitter =
            0.9 + 0.2 * detail::unit_from(detail::splitmix64(rng_state));
        double kills = pop.count * sp.kill_rate_max *
                       prey.count / (prey.count + sp.half_saturation) *
                       jitter;
        kills = std::min(kills, prey.count * 0.5);
        prey.count -= kills;
        prey.total_predation_deaths += kills;
        prey.total_deaths += kills;
        double need = pop.count * sp.food_need_per_day;
        pop.satiety = need > 0.0 ? detail::clamp01(kills / need) : 1.0;
      }
    }

    // Population dynamics + seasonal migration.
    int doy = static_cast<int>(day % 365);
    for (int i = 0; i < static_cast<int>(populations.size()); ++i) {
      AnimalPopulation& pop = populations[i];
      const AnimalSpecies& sp = animal_species[pop.species];
      double dt = 1.0;
      if (pop.far_lod) {
        if (!in_list(run_pop, i)) {
          ++pop.days_since_update;
          continue;
        }
        dt = pop.days_since_update + 1.0;
        pop.days_since_update = 0;
      }
      if (pop.count > 0.0) {
        double logistic =
            std::max(0.0, 1.0 - pop.count / sp.carrying_capacity);
        double births =
            sp.birth_rate * pop.satiety * logistic * pop.count * dt;
        double deaths =
            (sp.death_rate +
             sp.starve_rate * std::max(0.0, 0.5 - pop.satiety)) *
            pop.count * dt;
        deaths = std::min(deaths, pop.count + births);
        pop.count = std::max(0.0, pop.count + births - deaths);
        pop.total_births += births;
        pop.total_deaths += deaths;
      }
      if (sp.migratory) {
        // Leave over the first 30 days of the migration
        // season; return over the first 30 days two seasons
        // later. Direction is species data for the AI layer.
        Season s = season_of_day(doy);
        int season_start = (s == Season::Spring)   ? 59
                           : (s == Season::Summer) ? 151
                           : (s == Season::Autumn) ? 243
                                                   : 334;
        int into_season = (doy - season_start + 365) % 365;
        Season return_season =
            static_cast<Season>((static_cast<int>(sp.migration_season) +
                                 2) %
                                4);
        if (s == sp.migration_season && into_season < 30 &&
            pop.count > 0.0) {
          double out = pop.count * (sp.migration_fraction / 30.0) * dt;
          out = std::min(out, pop.count);
          pop.count -= out;
          pop.external_pool += out;
          pop.total_migrated_out += out;
        } else if (s == return_season && into_season < 30 &&
                   pop.external_pool > 0.0) {
          double back = pop.external_pool * (1.0 / 30.0) * dt * 3.0;
          back = std::min(back, pop.external_pool);
          pop.external_pool -= back;
          pop.count += back;
          pop.total_migrated_in += back;
        }
      }
    }
    ++day;
    return EcoError::None;
  }

  // Advance one game day under the synthetic climate.
  EcoError step_day() {
    return step_day(climate_env_for_day(day, drought_factor));
  }

  // Convert aggregate plants to near-LOD individuals.
  // Count and biomass are conserved: the community loses
  // exactly what the individuals carry.
  EcoError materialize_plants(int community_idx, int n) {
    if (community_idx < 0 ||
        community_idx >= static_cast<int>(communities.size()))
      return EcoError::UnknownCommunity;
    if (n <= 0) return EcoError::InvalidAmount;
    PlantCommunity& c = communities[community_idx];
    const PlantSpecies& sp = plant_species[c.species];
    int take = static_cast<int>(std::min<double>(n, c.plant_count));
    if (take <= 0) return EcoError::InvalidAmount;
    double mean_g = c.mean_growth(sp);
    double side = std::sqrt(c.area_m2);
    for (int i = 0; i < take; ++i) {
      PlantIndividual p;
      p.species = c.species;
      p.community = community_idx;
      p.growth = mean_g;
      p.stage = mean_g >= sp.mature_growth ? PlantStage::Mature
                                           : PlantStage::Sprout;
      p.age_days = mean_g * 365.0;
      p.x = detail::unit_from(detail::splitmix64(rng_state)) * side;
      p.z = detail::unit_from(detail::splitmix64(rng_state)) * side;
      plants.push_back(p);
    }
    c.plant_count -= take;
    c.biomass_kg =
        std::max(0.0, c.biomass_kg -
                          take * mean_g * sp.biomass_per_plant_kg);
    return EcoError::None;
  }

  // Fold a community's individuals back into the aggregate.
  EcoError collapse_plants(int community_idx) {
    if (community_idx < 0 ||
        community_idx >= static_cast<int>(communities.size()))
      return EcoError::UnknownCommunity;
    PlantCommunity& c = communities[community_idx];
    const PlantSpecies& sp = plant_species[c.species];
    std::vector<PlantIndividual> keep;
    for (const auto& p : plants) {
      if (p.community == community_idx) {
        if (p.alive()) {
          c.plant_count += 1.0;
          c.biomass_kg += p.growth * sp.biomass_per_plant_kg;
          c.fruit_pool += p.fruit;
        }
      } else {
        keep.push_back(p);
      }
    }
    plants = std::move(keep);
    return EcoError::None;
  }

  std::uint64_t hash_state() const {
    std::uint64_t h = 1469598103934665603ULL;
    auto mix = [&](std::uint64_t v) {
      h ^= v;
      h *= 1099511628211ULL;
    };
    auto mix_d = [&](double v) {
      mix(static_cast<std::uint64_t>(std::llround(v * 1e6)));
    };
    mix(day);
    mix(rng_state);
    mix_d(soil.level_mm);
    for (const auto& c : communities) {
      mix_d(c.plant_count);
      mix_d(c.biomass_kg);
      mix_d(c.fruit_pool);
    }
    for (const auto& p : populations) {
      mix_d(p.count);
      mix_d(p.external_pool);
      mix_d(p.satiety);
    }
    mix(plants.size());
    for (const auto& p : plants) {
      mix(static_cast<std::uint64_t>(p.stage));
      mix_d(p.growth);
      mix_d(p.fruit);
      mix_d(p.health);
    }
    mix(animals.size());
    for (const auto& a : animals) {
      mix_d(a.hunger);
      mix_d(a.thirst);
      mix_d(a.energy);
    }
    return h;
  }

  // ---- Save document (world::SaveValue, envelope-ready) ----
  world::SaveValue to_save() const {
    // Copies, not moves, into the document: GCC 13 -O1 emits
    // -Wmaybe-uninitialized false positives moving the
    // recursive SaveValue variant (same family logged in the
    // gameplay-data batch).
    using world::SaveArray;
    using world::SaveObject;
    using world::SaveValue;
    SaveObject root;
    root["schema"] = SaveValue(std::int64_t{1});
    root["day"] = SaveValue(static_cast<std::int64_t>(day));
    root["rng"] = SaveValue(static_cast<std::int64_t>(rng_state));
    root["drought"] = SaveValue(drought_factor);
    root["soil_level"] = SaveValue(soil.level_mm);
    root["soil_capacity"] = SaveValue(soil.capacity_mm);
    SaveArray comms;
    for (const auto& c : communities) {
      SaveObject o;
      o["species"] = SaveValue(std::int64_t{c.species});
      o["area"] = SaveValue(c.area_m2);
      o["count"] = SaveValue(c.plant_count);
      o["biomass"] = SaveValue(c.biomass_kg);
      o["fruit"] = SaveValue(c.fruit_pool);
      o["far"] = SaveValue(c.far_lod);
      o["interval"] = SaveValue(std::int64_t{c.update_interval_days});
      o["since"] = SaveValue(std::int64_t{c.days_since_update});
      { SaveValue entry(o); comms.push_back(entry); }
    }
    root["communities"] = SaveValue(comms);
    SaveArray pops;
    for (const auto& p : populations) {
      SaveObject o;
      o["species"] = SaveValue(std::int64_t{p.species});
      o["count"] = SaveValue(p.count);
      o["satiety"] = SaveValue(p.satiety);
      o["food_community"] = SaveValue(std::int64_t{p.food_community});
      o["prey"] = SaveValue(std::int64_t{p.prey_population});
      o["external"] = SaveValue(p.external_pool);
      o["far"] = SaveValue(p.far_lod);
      o["interval"] = SaveValue(std::int64_t{p.update_interval_days});
      o["since"] = SaveValue(std::int64_t{p.days_since_update});
      o["births"] = SaveValue(p.total_births);
      o["deaths"] = SaveValue(p.total_deaths);
      o["predation"] = SaveValue(p.total_predation_deaths);
      o["mig_out"] = SaveValue(p.total_migrated_out);
      o["mig_in"] = SaveValue(p.total_migrated_in);
      { SaveValue entry(o); pops.push_back(entry); }
    }
    root["populations"] = SaveValue(pops);
    SaveArray pls;
    for (const auto& p : plants) {
      SaveObject o;
      o["species"] = SaveValue(std::int64_t{p.species});
      o["community"] = SaveValue(std::int64_t{p.community});
      o["stage"] = SaveValue(std::int64_t{static_cast<int>(p.stage)});
      o["age"] = SaveValue(p.age_days);
      o["growth"] = SaveValue(p.growth);
      o["health"] = SaveValue(p.health);
      o["fruit"] = SaveValue(p.fruit);
      o["stage_days"] = SaveValue(p.stage_days);
      o["x"] = SaveValue(p.x);
      o["z"] = SaveValue(p.z);
      { SaveValue entry(o); pls.push_back(entry); }
    }
    root["plants"] = SaveValue(pls);
    SaveArray ans;
    for (const auto& a : animals) {
      SaveObject o;
      o["species"] = SaveValue(std::int64_t{a.species});
      o["hunger"] = SaveValue(a.hunger);
      o["thirst"] = SaveValue(a.thirst);
      o["energy"] = SaveValue(a.energy);
      o["x"] = SaveValue(a.x);
      o["z"] = SaveValue(a.z);
      { SaveValue entry(o); ans.push_back(entry); }
    }
    root["animals"] = SaveValue(ans);
    return SaveValue(root);
  }

  // Transactional load: species definitions are configuration
  // (registered by the game, not saved); dynamic state is
  // replaced only if the whole document validates.
  EcoError from_save(const world::SaveValue& doc) {
    namespace sv = world;
    const sv::SaveObject* root = doc.as_object();
    if (!root) return EcoError::BadSaveData;
    auto get_d = [](const sv::SaveValue& o, const char* k,
                    double& out) {
      const sv::SaveValue* v = o.find(k);
      if (!v) return false;
      if (const double* d = std::get_if<double>(&v->v)) {
        out = *d;
        return std::isfinite(out);
      }
      if (const std::int64_t* i = std::get_if<std::int64_t>(&v->v)) {
        out = static_cast<double>(*i);
        return true;
      }
      return false;
    };
    auto get_i = [](const sv::SaveValue& o, const char* k,
                    std::int64_t& out) {
      const sv::SaveValue* v = o.find(k);
      if (!v) return false;
      if (const std::int64_t* i = std::get_if<std::int64_t>(&v->v)) {
        out = *i;
        return true;
      }
      return false;
    };
    auto get_b = [](const sv::SaveValue& o, const char* k, bool& out) {
      const sv::SaveValue* v = o.find(k);
      if (!v) return false;
      if (const bool* b = std::get_if<bool>(&v->v)) {
        out = *b;
        return true;
      }
      return false;
    };
    std::int64_t schema = 0;
    if (!get_i(doc, "schema", schema) || schema != 1)
      return EcoError::BadSaveData;
    Ecosystem tmp;
    tmp.plant_species = plant_species;
    tmp.animal_species = animal_species;
    std::int64_t day_i = 0, rng_i = 0;
    if (!get_i(doc, "day", day_i) || day_i < 0 ||
        !get_i(doc, "rng", rng_i) ||
        !get_d(doc, "drought", tmp.drought_factor) ||
        !get_d(doc, "soil_level", tmp.soil.level_mm) ||
        !get_d(doc, "soil_capacity", tmp.soil.capacity_mm) ||
        tmp.soil.capacity_mm <= 0.0 || tmp.soil.level_mm < 0.0)
      return EcoError::BadSaveData;
    tmp.day = static_cast<std::uint64_t>(day_i);
    tmp.rng_state = static_cast<std::uint64_t>(rng_i);
    const sv::SaveValue* comms_v = doc.find("communities");
    const sv::SaveValue* pops_v = doc.find("populations");
    const sv::SaveValue* plants_v = doc.find("plants");
    const sv::SaveValue* animals_v = doc.find("animals");
    if (!comms_v || !pops_v || !plants_v || !animals_v)
      return EcoError::BadSaveData;
    const sv::SaveArray* comms =
        std::get_if<sv::SaveArray>(&comms_v->v);
    const sv::SaveArray* pops = std::get_if<sv::SaveArray>(&pops_v->v);
    const sv::SaveArray* pls = std::get_if<sv::SaveArray>(&plants_v->v);
    const sv::SaveArray* ans = std::get_if<sv::SaveArray>(&animals_v->v);
    if (!comms || !pops || !pls || !ans) return EcoError::BadSaveData;
    for (const auto& cv : *comms) {
      PlantCommunity c;
      std::int64_t species = -1, interval = 7, since = 0;
      if (!get_i(cv, "species", species) ||
          !get_d(cv, "area", c.area_m2) ||
          !get_d(cv, "count", c.plant_count) ||
          !get_d(cv, "biomass", c.biomass_kg) ||
          !get_d(cv, "fruit", c.fruit_pool) ||
          !get_b(cv, "far", c.far_lod) ||
          !get_i(cv, "interval", interval) ||
          !get_i(cv, "since", since))
        return EcoError::BadSaveData;
      c.species = static_cast<int>(species);
      c.update_interval_days = static_cast<int>(interval);
      c.days_since_update = static_cast<int>(since);
      if (!tmp.add_community(c).ok()) return EcoError::BadSaveData;
    }
    for (const auto& pv : *pops) {
      AnimalPopulation p;
      std::int64_t species = -1, food = -1, prey = -1, interval = 7,
                   since = 0;
      if (!get_i(pv, "species", species) ||
          !get_d(pv, "count", p.count) ||
          !get_d(pv, "satiety", p.satiety) ||
          !get_i(pv, "food_community", food) ||
          !get_i(pv, "prey", prey) ||
          !get_d(pv, "external", p.external_pool) ||
          !get_b(pv, "far", p.far_lod) ||
          !get_i(pv, "interval", interval) ||
          !get_i(pv, "since", since) ||
          !get_d(pv, "births", p.total_births) ||
          !get_d(pv, "deaths", p.total_deaths) ||
          !get_d(pv, "predation", p.total_predation_deaths) ||
          !get_d(pv, "mig_out", p.total_migrated_out) ||
          !get_d(pv, "mig_in", p.total_migrated_in))
        return EcoError::BadSaveData;
      p.species = static_cast<int>(species);
      p.food_community = static_cast<int>(food);
      p.prey_population = static_cast<int>(prey);
      p.update_interval_days = static_cast<int>(interval);
      p.days_since_update = static_cast<int>(since);
      if (p.count < 0.0 || p.external_pool < 0.0)
        return EcoError::BadSaveData;
      // Prey may reference a population later in the list;
      // validate range after all are in.
      int saved_prey = p.prey_population;
      p.prey_population = -1;
      if (!tmp.add_population(p).ok()) return EcoError::BadSaveData;
      tmp.populations.back().prey_population = saved_prey;
    }
    for (const auto& p : tmp.populations)
      if (p.prey_population >=
          static_cast<int>(tmp.populations.size()))
        return EcoError::BadSaveData;
    for (const auto& pv : *pls) {
      PlantIndividual p;
      std::int64_t species = -1, community = -1, stage = 0;
      if (!get_i(pv, "species", species) ||
          !get_i(pv, "community", community) ||
          !get_i(pv, "stage", stage) || !get_d(pv, "age", p.age_days) ||
          !get_d(pv, "growth", p.growth) ||
          !get_d(pv, "health", p.health) ||
          !get_d(pv, "fruit", p.fruit) ||
          !get_d(pv, "stage_days", p.stage_days) ||
          !get_d(pv, "x", p.x) || !get_d(pv, "z", p.z))
        return EcoError::BadSaveData;
      if (species < 0 ||
          species >= static_cast<std::int64_t>(plant_species.size()) ||
          community >= static_cast<std::int64_t>(tmp.communities.size()) ||
          stage < 0 || stage > 7 || p.growth < 0.0 || p.growth > 1.0 ||
          p.health < 0.0 || p.health > 1.0 || p.fruit < 0.0)
        return EcoError::BadSaveData;
      p.species = static_cast<int>(species);
      p.community = static_cast<int>(community);
      p.stage = static_cast<PlantStage>(stage);
      tmp.plants.push_back(p);
    }
    for (const auto& av : *ans) {
      AnimalIndividual a;
      std::int64_t species = -1;
      if (!get_i(av, "species", species) ||
          !get_d(av, "hunger", a.hunger) ||
          !get_d(av, "thirst", a.thirst) ||
          !get_d(av, "energy", a.energy) || !get_d(av, "x", a.x) ||
          !get_d(av, "z", a.z))
        return EcoError::BadSaveData;
      if (species < 0 ||
          species >= static_cast<std::int64_t>(animal_species.size()))
        return EcoError::BadSaveData;
      a.species = static_cast<int>(species);
      tmp.animals.push_back(a);
    }
    // Commit (keep this instance's shard settings).
    int budget = far_budget_per_day;
    *this = std::move(tmp);
    far_budget_per_day = budget;
    return EcoError::None;
  }
};

// Reference three-trophic-level scenario shared by the test
// and the CSV evidence tool: grass stand -> deer -> wolves.
// Parameters are game tuning for bounded dynamics, not data.
inline Ecosystem make_grass_deer_wolf_ecosystem() {
  Ecosystem eco;
  PlantSpecies grass;
  grass.id = "grass";
  grass.growth_rate = 0.03;
  grass.mature_growth = 0.5;
  grass.fruit_yield = 0.2;
  grass.fruit_regrow_days = 30.0;
  grass.lifespan_days = 730.0;
  grass.perennial = true;
  grass.stump_regrow = true;
  grass.temp_min_c = -2.0;
  grass.temp_opt_c = 20.0;
  grass.temp_max_c = 38.0;
  grass.moisture_opt = 0.55;
  grass.light_need = 0.5;
  grass.max_density_per_m2 = 2.0;
  grass.biomass_per_plant_kg = 2.0;
  int grass_sp = eco.add_plant_species(grass).index;

  AnimalSpecies deer;
  deer.id = "deer";
  deer.diet = Diet::Herbivore;
  deer.birth_rate = 0.012;
  deer.death_rate = 0.0015;
  deer.starve_rate = 0.012;
  deer.carrying_capacity = 600.0;
  deer.food_need_per_day = 1.6;
  deer.half_saturation = 4000.0;
  deer.perception_radius_m = 45.0;
  deer.flee_speed_ms = 11.0;
  deer.activity = Activity::Crepuscular;
  int deer_sp = eco.add_animal_species(deer).index;

  AnimalSpecies wolf;
  wolf.id = "wolf";
  wolf.diet = Diet::Carnivore;
  wolf.birth_rate = 0.007;
  wolf.death_rate = 0.003;
  wolf.starve_rate = 0.01;
  wolf.carrying_capacity = 48.0;
  wolf.food_need_per_day = 0.045;  // kills/day
  wolf.half_saturation = 60.0;     // prey count at half kill rate
  wolf.kill_rate_max = 0.06;
  wolf.perception_radius_m = 70.0;
  wolf.flee_speed_ms = 10.0;
  wolf.activity = Activity::Nocturnal;
  int wolf_sp = eco.add_animal_species(wolf).index;

  PlantCommunity stand;
  stand.species = grass_sp;
  stand.area_m2 = 20000.0;
  stand.plant_count = 30000.0;
  stand.biomass_kg = 45000.0;
  int stand_idx = eco.add_community(stand).index;

  AnimalPopulation deer_pop;
  deer_pop.species = deer_sp;
  deer_pop.count = 240.0;
  deer_pop.food_community = stand_idx;
  int deer_idx = eco.add_population(deer_pop).index;

  AnimalPopulation wolf_pop;
  wolf_pop.species = wolf_sp;
  wolf_pop.count = 18.0;
  wolf_pop.prey_population = deer_idx;
  eco.add_population(wolf_pop);
  eco.day = 59;  // start 1 Mar: spring growth first, winter last
  return eco;
}

}  // namespace wf::eco
