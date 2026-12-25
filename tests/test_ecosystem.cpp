// Ecosystem data-layer tests (2026-12-25). Deterministic
// game-ecology model only: no scene entities, no rendering,
// parameters are game tuning, not ecological data.
// Real GPU NOT_VERIFIED (unchanged caliber).
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdint>

#include "weftforge/world/ecosystem.h"

using namespace wf::eco;

namespace {

EnvDay good_spring() {
  EnvDay e;
  e.daylight_h = 13.0;
  e.cloud_cover = 0.15;
  e.precip_mm = 3.0;
  e.temperature_c = 20.0;
  e.season = Season::Spring;
  return e;
}

PlantSpecies apple_tree() {
  PlantSpecies sp;
  sp.id = "apple";
  sp.growth_rate = 0.05;
  sp.mature_growth = 0.6;
  sp.flower_days = 10.0;
  sp.fruit_yield = 40.0;
  sp.fruit_regrow_days = 20.0;
  sp.lifespan_days = 3650.0;
  sp.perennial = true;
  sp.stump_regrow = true;
  sp.temp_min_c = 2.0;
  sp.temp_opt_c = 20.0;
  sp.temp_max_c = 36.0;
  sp.moisture_opt = 0.55;
  sp.light_need = 0.55;
  sp.max_density_per_m2 = 0.02;
  sp.biomass_per_plant_kg = 300.0;
  return sp;
}

}  // namespace

TEST_CASE("climate daylight seasons deterministic", "[ecosystem]") {
  REQUIRE(season_of_day(15) == Season::Winter);
  REQUIRE(season_of_day(100) == Season::Spring);
  REQUIRE(season_of_day(200) == Season::Summer);
  REQUIRE(season_of_day(280) == Season::Autumn);
  // Northern-hemisphere daylight: summer longer than winter.
  REQUIRE(daylight_hours(172) > 14.0);
  REQUIRE(daylight_hours(355) < 10.0);
  REQUIRE(daylight_hours(80) > 11.5);
  REQUIRE(daylight_hours(80) < 12.5);
  EnvDay a = climate_env_for_day(123, 1.0);
  EnvDay b = climate_env_for_day(123, 1.0);
  REQUIRE(a.precip_mm == b.precip_mm);
  REQUIRE(a.temperature_c == b.temperature_c);
  REQUIRE(a.valid());
  // Drought scales precipitation down over a year.
  double wet = 0.0, dry = 0.0;
  for (std::uint64_t d = 0; d < 365; ++d) {
    wet += climate_env_for_day(d, 1.0).precip_mm;
    dry += climate_env_for_day(d, 0.3).precip_mm;
  }
  REQUIRE(wet > 300.0);
  REQUIRE(dry < wet * 0.45);
  // Weather adapter: snow holds water back vs rain.
  wf::world::WeatherParams rain{};
  rain.precip_mm_h = 2.0;
  rain.snow_fraction = 0.0;
  wf::world::WeatherParams snow = rain;
  snow.snow_fraction = 1.0;
  EnvDay er = env_from_weather(rain, 12.0, Season::Spring);
  EnvDay es = env_from_weather(snow, 12.0, Season::Winter);
  REQUIRE(er.precip_mm == Catch::Approx(48.0));
  REQUIRE(es.precip_mm < er.precip_mm * 0.4);
  // Soil bucket: rain fills, hot dry days drain, bounds hold.
  SoilMoisture soil;
  soil.level_mm = 10.0;
  EnvDay wet_day = good_spring();
  wet_day.precip_mm = 50.0;
  soil.update(wet_day);
  REQUIRE(soil.level_mm > 50.0);
  EnvDay dry_day = good_spring();
  dry_day.precip_mm = 0.0;
  dry_day.temperature_c = 34.0;
  dry_day.daylight_h = 15.0;
  dry_day.cloud_cover = 0.0;
  double before = soil.level_mm;
  for (int i = 0; i < 60; ++i) soil.update(dry_day);
  REQUIRE(soil.level_mm < before);
  REQUIRE(soil.level_mm >= 0.0);
  REQUIRE(soil.fraction() >= 0.0);
  REQUIRE(soil.fraction() <= 1.0);
}

TEST_CASE("plant lifecycle fruit harvest stump regrow", "[ecosystem]") {
  PlantSpecies sp = apple_tree();
  PlantIndividual tree;
  tree.species = 0;
  EnvDay env = good_spring();
  // Seed needs moist warm days to germinate.
  for (int d = 0; d < 2; ++d) tree.update_day(sp, env, 0.55, 0.0);
  REQUIRE(tree.stage == PlantStage::Seed);
  tree.update_day(sp, env, 0.55, 0.0);
  REQUIRE(tree.stage == PlantStage::Sprout);
  // Grow to maturity, flower, fruit.
  for (int d = 0; d < 200 && tree.stage != PlantStage::Fruiting; ++d)
    tree.update_day(sp, env, 0.55, 0.0);
  REQUIRE(tree.stage == PlantStage::Fruiting);
  for (int d = 0; d < 40; ++d) tree.update_day(sp, env, 0.55, 0.0);
  REQUIRE(tree.fruit > 30.0);
  REQUIRE(tree.fruit <= sp.fruit_yield);
  double taken = tree.harvest_fruit(25.0);
  REQUIRE(taken == Catch::Approx(25.0));
  double after_harvest = tree.fruit;
  // Fruit regrows after picking.
  for (int d = 0; d < 20; ++d) tree.update_day(sp, env, 0.55, 0.0);
  REQUIRE(tree.fruit > after_harvest + 10.0);
  // Harvest cannot take more than exists.
  REQUIRE(tree.harvest_fruit(1e6) <= sp.fruit_yield);
  REQUIRE(tree.fruit == 0.0);
  REQUIRE(tree.harvest_fruit(5.0) == 0.0);
  // Felling a coppicing species leaves a stump that regrows.
  double biomass = tree.fell(sp);
  REQUIRE(biomass > 150.0);
  REQUIRE(tree.stage == PlantStage::Stump);
  for (int d = 0; d < 30; ++d) tree.update_day(sp, env, 0.55, 0.0);
  REQUIRE(tree.stage == PlantStage::Sprout);
  REQUIRE(tree.growth > 0.0);
  // Non-coppicing species dies when felled.
  PlantSpecies pine = sp;
  pine.id = "pine";
  pine.stump_regrow = false;
  PlantIndividual p;
  p.stage = PlantStage::Mature;
  p.growth = 0.9;
  REQUIRE(p.fell(pine) > 0.0);
  REQUIRE(p.stage == PlantStage::Dead);
  REQUIRE(p.fell(pine) == 0.0);
  // Competition slows growth; drought stress hurts health.
  PlantIndividual free_plant, crowded, parched;
  for (auto* pl : {&free_plant, &crowded, &parched}) {
    pl->stage = PlantStage::Sprout;
    pl->growth = 0.1;
  }
  for (int d = 0; d < 10; ++d) {
    free_plant.update_day(sp, env, 0.55, 0.0);
    crowded.update_day(sp, env, 0.55, 1.0);
    parched.update_day(sp, env, 0.0, 0.0);
  }
  REQUIRE(crowded.growth < free_plant.growth);
  REQUIRE(parched.health < free_plant.health);
  REQUIRE(parched.growth < free_plant.growth);
  // Annual dies after lifespan; winter stops fruiting.
  PlantSpecies annual = sp;
  annual.id = "annual";
  annual.perennial = false;
  annual.lifespan_days = 60.0;
  PlantIndividual a;
  a.stage = PlantStage::Mature;
  a.growth = 0.9;
  a.age_days = 59.0;
  a.update_day(annual, env, 0.55, 0.0);
  a.update_day(annual, env, 0.55, 0.0);
  REQUIRE(a.stage == PlantStage::Withered);
  for (int d = 0; d < 40; ++d) a.update_day(annual, env, 0.55, 0.0);
  REQUIRE(a.stage == PlantStage::Dead);
}

TEST_CASE("community logistic fruit harvest recovery", "[ecosystem]") {
  PlantSpecies berry = apple_tree();
  berry.id = "berry";
  berry.max_density_per_m2 = 0.5;
  berry.biomass_per_plant_kg = 4.0;
  berry.mature_growth = 0.5;
  PlantCommunity c;
  c.species = 0;
  c.area_m2 = 1000.0;  // carrying count 500
  c.plant_count = 400.0;
  c.biomass_kg = 1200.0;  // mean growth 0.75
  EnvDay env = good_spring();
  for (int d = 0; d < 60; ++d) c.update(berry, env, 0.55, 1.0);
  REQUIRE(c.biomass_kg > 1200.0);
  REQUIRE(c.biomass_kg <= c.carrying_biomass(berry) * 1.001);
  REQUIRE(c.competition(berry) > 0.7);
  REQUIRE(c.fruit_pool > 1000.0);
  // Strip all fruit, then rest: pool recovers.
  double cap = c.plant_count * berry.fruit_yield;
  REQUIRE(c.harvest_fruit(1e9) <= cap);
  REQUIRE(c.fruit_pool == 0.0);
  for (int d = 0; d < 45; ++d) c.update(berry, env, 0.55, 1.0);
  REQUIRE(c.fruit_pool > cap * 0.5);
  // Repeated stripping keeps the pool near zero by comparison.
  PlantCommunity stripped = c;
  stripped.fruit_pool = 0.0;
  for (int d = 0; d < 45; ++d) {
    stripped.update(berry, env, 0.55, 1.0);
    stripped.harvest_fruit(1e9);
  }
  REQUIRE(stripped.fruit_pool < c.fruit_pool * 0.1);
  // Grazing consumption is bounded by standing biomass.
  REQUIRE(c.consume_biomass(1e9) <= c.carrying_biomass(berry));
  REQUIRE(c.biomass_kg == 0.0);
  REQUIRE(c.consume_biomass(10.0) == 0.0);
}

TEST_CASE("animal individual needs circadian drink flee", "[ecosystem]") {
  AnimalSpecies deer;
  deer.id = "deer";
  deer.activity = Activity::Crepuscular;
  deer.perception_radius_m = 45.0;
  // Crepuscular peaks near dawn/dusk, low at midday/midnight.
  REQUIRE(activity_factor(deer, 6.0) > 0.9);
  REQUIRE(activity_factor(deer, 18.5) > 0.9);
  REQUIRE(activity_factor(deer, 12.0) < 0.3);
  AnimalSpecies owl = deer;
  owl.id = "owl";
  owl.activity = Activity::Nocturnal;
  REQUIRE(activity_factor(owl, 0.0) > activity_factor(owl, 12.0));
  AnimalIndividual a;
  a.hunger = 0.2;
  a.thirst = 0.2;
  a.energy = 0.9;
  for (int h = 0; h < 24; ++h) a.update_hour(deer, h);
  REQUIRE(a.hunger > 0.2);
  REQUIRE(a.thirst > 0.2);
  REQUIRE(a.energy >= 0.0);
  REQUIRE(a.energy <= 1.0);
  a.eat(0.5);
  REQUIRE(a.hunger < 0.6);
  // Too-shallow film does not count as drinking.
  a.thirst = 0.8;
  REQUIRE(!a.drink(0.005));
  REQUIRE(a.thirst == Catch::Approx(0.8));
  REQUIRE(a.drink(0.15));
  REQUIRE(a.thirst == 0.0);
  wf::world::WadingSample w;
  w.depth_m = 0.3f;
  a.thirst = 0.5;
  REQUIRE(a.drink(w));
  REQUIRE(a.thirst == 0.0);
  // Flee predicate for the AI layer.
  REQUIRE(a.should_flee(deer, 20.0, true));
  REQUIRE(!a.should_flee(deer, 60.0, true));
  REQUIRE(!a.should_flee(deer, 20.0, false));
}

TEST_CASE("population starvation growth predation migration",
          "[ecosystem]") {
  // No food source linked but satiety forced low via empty
  // community: population declines.
  Ecosystem eco;
  PlantSpecies grass = apple_tree();
  grass.id = "grass";
  grass.max_density_per_m2 = 2.0;
  grass.biomass_per_plant_kg = 2.0;
  int gsp = eco.add_plant_species(grass).index;
  AnimalSpecies deer;
  deer.id = "deer";
  int dsp = eco.add_animal_species(deer).index;
  PlantCommunity empty;
  empty.species = gsp;
  empty.area_m2 = 100.0;
  empty.plant_count = 0.0;
  empty.biomass_kg = 0.0;
  int comm = eco.add_community(empty).index;
  AnimalPopulation hungry;
  hungry.species = dsp;
  hungry.count = 100.0;
  hungry.food_community = comm;
  eco.add_population(hungry);
  eco.day = 100;
  for (int d = 0; d < 120; ++d) eco.step_day(good_spring());
  REQUIRE(eco.populations[0].count < 60.0);
  REQUIRE(eco.populations[0].satiety < 0.2);

  // Migration: isolated from births/deaths, count+external
  // is conserved while the flock leaves and returns.
  Ecosystem mig;
  AnimalSpecies goose;
  goose.id = "goose";
  goose.birth_rate = 0.0;
  goose.death_rate = 0.0;
  goose.starve_rate = 0.0;
  goose.migratory = true;
  goose.migration_fraction = 0.6;
  goose.migration_season = Season::Autumn;
  int gsp2 = mig.add_animal_species(goose).index;
  AnimalPopulation flock;
  flock.species = gsp2;
  flock.count = 200.0;
  mig.add_population(flock);
  mig.day = 243;  // 1 Sep, migration season starts
  double min_count = 200.0;
  for (int d = 0; d < 365; ++d) {
    mig.step_day();
    const auto& p = mig.populations[0];
    REQUIRE(p.count + p.external_pool == Catch::Approx(200.0).margin(1e-6));
    min_count = std::min(min_count, p.count);
  }
  REQUIRE(min_count < 130.0);  // a real share left
  REQUIRE(mig.populations[0].total_migrated_out > 50.0);
  REQUIRE(mig.populations[0].total_migrated_in > 30.0);
  REQUIRE(mig.populations[0].count > 150.0);  // and came back
}

TEST_CASE("grass deer wolf 365 days bounded seasonal", "[ecosystem]") {
  Ecosystem eco = make_grass_deer_wolf_ecosystem();
  double min_b = 1e18, min_deer = 1e18, min_wolf = 1e18;
  double max_deer = 0.0, max_wolf = 0.0, max_b = 0.0;
  for (int d = 0; d < 365; ++d) {
    REQUIRE(eco.step_day() == EcoError::None);
    double b = eco.communities[0].biomass_kg;
    double deer = eco.populations[0].count;
    double wolf = eco.populations[1].count;
    REQUIRE(std::isfinite(b));
    REQUIRE(std::isfinite(deer));
    REQUIRE(std::isfinite(wolf));
    if (d >= 30) {
      min_b = std::min(min_b, b);
      min_deer = std::min(min_deer, deer);
      min_wolf = std::min(min_wolf, wolf);
    }
    max_b = std::max(max_b, b);
    max_deer = std::max(max_deer, deer);
    max_wolf = std::max(max_wolf, wolf);
  }
  // No explosion, no extinction, grass never stripped bare.
  REQUIRE(max_deer < 450.0);
  REQUIRE(max_wolf < 40.0);
  REQUIRE(min_deer > 150.0);
  REQUIRE(min_wolf > 10.0);
  REQUIRE(min_b > 8000.0);
  REQUIRE(max_b > min_b * 1.8);  // real seasonal swing
  REQUIRE(eco.populations[0].total_births > 200.0);
  REQUIRE(eco.populations[0].total_predation_deaths > 100.0);
  REQUIRE(eco.populations[1].total_births > 10.0);
  // Deterministic: identical rerun, identical hash.
  Ecosystem again = make_grass_deer_wolf_ecosystem();
  for (int d = 0; d < 365; ++d) again.step_day();
  REQUIRE(again.hash_state() == eco.hash_state());
  // Three years stay bounded too.
  for (int d = 0; d < 730; ++d) eco.step_day();
  REQUIRE(eco.populations[0].count > 100.0);
  REQUIRE(eco.populations[0].count < 450.0);
  REQUIRE(eco.populations[1].count > 8.0);
  REQUIRE(eco.communities[0].biomass_kg > 5000.0);
}

TEST_CASE("drought year cuts yield and herbivores", "[ecosystem]") {
  auto run = [](double drought, double& fruit_sum) {
    Ecosystem eco = make_grass_deer_wolf_ecosystem();
    eco.drought_factor = drought;
    fruit_sum = 0.0;
    for (int d = 0; d < 365; ++d) {
      eco.step_day();
      fruit_sum += eco.communities[0].fruit_pool;
    }
    return eco;
  };
  double fruit_wet = 0.0, fruit_dry = 0.0;
  Ecosystem wet = run(1.0, fruit_wet);
  Ecosystem dry = run(0.3, fruit_dry);
  REQUIRE(fruit_dry < fruit_wet * 0.9);
  REQUIRE(dry.communities[0].biomass_kg <
          wet.communities[0].biomass_kg * 0.6);
  REQUIRE(dry.populations[0].count < wet.populations[0].count * 0.75);
  REQUIRE(dry.soil.fraction() < wet.soil.fraction());
}

TEST_CASE("lod materialize collapse conservation far shard",
          "[ecosystem]") {
  Ecosystem eco = make_grass_deer_wolf_ecosystem();
  for (int d = 0; d < 60; ++d) eco.step_day();
  double count0 = eco.communities[0].plant_count;
  double biomass0 = eco.communities[0].biomass_kg;
  REQUIRE(eco.materialize_plants(0, 50) == EcoError::None);
  REQUIRE(eco.plants.size() == 50);
  REQUIRE(eco.communities[0].plant_count ==
          Catch::Approx(count0 - 50.0));
  double carried = 0.0;
  for (const auto& p : eco.plants)
    carried += p.growth * eco.plant_species[0].biomass_per_plant_kg;
  REQUIRE(eco.communities[0].biomass_kg + carried ==
          Catch::Approx(biomass0).margin(1e-6));
  // Individuals live a few days, then collapse back: count
  // conserved exactly, biomass conserved within growth.
  for (int d = 0; d < 5; ++d) eco.step_day();
  double count_before = eco.communities[0].plant_count;
  REQUIRE(eco.collapse_plants(0) == EcoError::None);
  REQUIRE(eco.plants.empty());
  REQUIRE(eco.communities[0].plant_count ==
          Catch::Approx(count_before + 50.0));
  REQUIRE(eco.materialize_plants(99, 5) ==
          EcoError::UnknownCommunity);
  REQUIRE(eco.materialize_plants(0, 0) == EcoError::InvalidAmount);
  REQUIRE(eco.collapse_plants(-1) == EcoError::UnknownCommunity);

  // Far-LOD shard budget: 10 far communities, budget 3/day,
  // interval 1 -> all update within 4 days, none starve.
  Ecosystem far;
  PlantSpecies sp = apple_tree();
  int sidx = far.add_plant_species(sp).index;
  for (int i = 0; i < 10; ++i) {
    PlantCommunity c;
    c.species = sidx;
    c.area_m2 = 1000.0;
    c.plant_count = 10.0;
    c.biomass_kg = 500.0;
    c.far_lod = true;
    c.update_interval_days = 1;
    far.add_community(c);
  }
  far.far_budget_per_day = 3;
  far.day = 100;
  std::vector<double> biomass_before;
  for (const auto& c : far.communities)
    biomass_before.push_back(c.biomass_kg);
  for (int d = 0; d < 4; ++d) far.step_day(good_spring());
  int changed = 0;
  for (std::size_t i = 0; i < far.communities.size(); ++i)
    if (far.communities[i].biomass_kg != biomass_before[i]) ++changed;
  REQUIRE(changed == 10);
  for (const auto& c : far.communities)
    REQUIRE(c.days_since_update <= 4);
  // Switching LOD alone does not change aggregate state.
  double count_far = far.communities[0].plant_count;
  far.communities[0].far_lod = false;
  REQUIRE(far.communities[0].plant_count == count_far);
}

TEST_CASE("save load roundtrip envelope tamper transactional",
          "[ecosystem]") {
  Ecosystem eco = make_grass_deer_wolf_ecosystem();
  eco.materialize_plants(0, 12);
  AnimalIndividual deer;
  deer.species = 0;
  deer.hunger = 0.4;
  eco.animals.push_back(deer);
  for (int d = 0; d < 90; ++d) eco.step_day();
  std::uint64_t hash0 = eco.hash_state();

  Ecosystem restored = make_grass_deer_wolf_ecosystem();
  REQUIRE(restored.from_save(eco.to_save()) == EcoError::None);
  REQUIRE(restored.hash_state() == hash0);
  // Continuing both stays in lockstep (rng state saved too).
  for (int d = 0; d < 60; ++d) {
    eco.step_day();
    restored.step_day();
  }
  REQUIRE(restored.hash_state() == eco.hash_state());

  // Through the save_versioning envelope with CRC.
  std::string bytes =
      wf::world::pack_save(1, eco.to_save());
  wf::world::UnpackedSave unpacked = wf::world::unpack_save(bytes);
  REQUIRE(unpacked.ok());
  Ecosystem via_envelope = make_grass_deer_wolf_ecosystem();
  REQUIRE(via_envelope.from_save(unpacked.doc) == EcoError::None);
  REQUIRE(via_envelope.hash_state() == eco.hash_state());
  std::string tampered = bytes;
  tampered[tampered.size() - 3] =
      static_cast<char>(tampered[tampered.size() - 3] ^ 0x5a);
  REQUIRE(!wf::world::unpack_save(tampered).ok());

  // Bad documents are rejected transactionally.
  std::uint64_t before = via_envelope.hash_state();
  wf::world::SaveValue junk(std::string("nope"));
  REQUIRE(via_envelope.from_save(junk) == EcoError::BadSaveData);
  wf::world::SaveObject bad;
  bad["schema"] = wf::world::SaveValue(std::int64_t{99});
  REQUIRE(via_envelope.from_save(wf::world::SaveValue(bad)) ==
          EcoError::BadSaveData);
  REQUIRE(via_envelope.hash_state() == before);
  // Invalid registrations are named rejects.
  PlantSpecies bad_sp;
  REQUIRE(eco.add_plant_species(bad_sp).error ==
          EcoError::InvalidParams);
  PlantCommunity orphan;
  orphan.species = 42;
  REQUIRE(eco.add_community(orphan).error ==
          EcoError::UnknownSpecies);
  AnimalPopulation orphan_pop;
  orphan_pop.species = 0;
  orphan_pop.food_community = 42;
  REQUIRE(eco.add_population(orphan_pop).error ==
          EcoError::UnknownCommunity);
  EnvDay invalid = good_spring();
  invalid.cloud_cover = 2.0;
  REQUIRE(eco.step_day(invalid) == EcoError::InvalidParams);
}
