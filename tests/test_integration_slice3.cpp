// Shuttleforge software-layer integration slice 3
// (2026-12-25): gameplay systems composed in one
// deterministic day -- touch joystick walk to the lake,
// fishing (bite/strike/fight/grant into inventory),
// gathering + cabin building (material spend, stability),
// campfire cooking (flip quality) + eating (satiety),
// evening heavy rain (shallow-water accumulation, wetness
// core-temp drop, schedule weather-modifies Patrol ->
// Shelter, deer perception + behavior-tree flee), night
// sleep skip (ecology day step, fruit regrowth, fish
// freshness decay), and a mid-run save envelope ->
// restore into a fresh Sim -> continue bit-compatibly
// (quantized hash) with the straight run.
//
// Honesty bounds: CPU data-layer composition only, NOT a
// playable game. No scene/ECS/rendering/RHI/GPU/editor,
// no real touch device, no animation or feel claim;
// character/animal motion is harness integration of the
// data-layer outputs (joystick vector, flee action), not
// the character controller. Rain accumulation uses a
// stated time compression (60 sim seconds at 90x precip
// rate = 1.5 weather hours) like slice 2. Tuning numbers
// are placeholders. M7 delivery gate untouched;
// carrier 0/4, template 0/7, READY NONE, real GPU
// NOT_VERIFIED unchanged.
#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/framework/ai_behavior.h"
#include "weftforge/framework/building.h"
#include "weftforge/framework/fishing.h"
#include "weftforge/framework/gameplay_data.h"
#include "weftforge/framework/input_actions.h"
#include "weftforge/framework/survival_schedule.h"
#include "weftforge/physics/terrain_collision.h"
#include "weftforge/world/ecosystem.h"
#include "weftforge/world/save_versioning.h"
#include "weftforge/world/shallow_water.h"
#include "weftforge/world/weather.h"

using wf::Vec3;
namespace ai = wf::ai;
namespace build = wf::build;
namespace eco = wf::eco;
namespace fish = wf::fishing;
namespace gp = wf::gameplay;
namespace inp = wf::input;
namespace phys = wf::physics;
namespace surv = wf::survival;
namespace world = wf::world;

namespace {

constexpr double kStartAbsH = 100.0 * 24.0 + 8.0;  // day 100, 08:00

phys::HeightfieldGrid flat_terrain() {
  const std::int32_t n = 33;
  return phys::HeightfieldGrid(
      Vec3{-16.0f, 0.0f, -16.0f}, 1.0f, n, n,
      std::vector<float>(static_cast<std::size_t>(n * n), 0.0f));
}

struct Metrics {
  double satiety_before_eat = 0, satiety_after_eat = 0;
  double cook_quality = 0, cook_doneness = 0;
  double stability = 0;
  std::int64_t plank_left = 0, nail_left = 0, stone_left = 0;
  double core_before_rain = 0, core_after_rain = 0;
  double core_after_shelter = 0, core_morning = 0;
  double pond_depth_m = 0;
  double deer_start_x = 0, deer_end_x = 0;
  int graze_ticks = 0, flee_ticks = 0;
  double fruit_pool_before_sleep = 0, fruit_pool_morning = 0;
  double tree_fruit_after_harvest = 0, tree_fruit_morning = 0;
  double fish_freshness_at_save = 0, fish_freshness_morning = 0;
  double rest_before_sleep = 0, rest_morning = 0;
  double hours_slept = 0;
  int ecology_days_slept = 0;
  std::uint64_t eco_day_morning = 0;
  std::size_t standing_morning = 0;
  double final_satiety = 0, final_hour = 0;
};

class Sim {
 public:
  Sim()
      : terrain_(flat_terrain()),
        water_(world::ShallowWater::from_heightfield(terrain_)),
        clock_(surv::WorldClockConfig{}, kStartAbsH),
        survival_(surv::SurvivalConfig{}, 0x5eedULL),
        weather_(world::WeatherKind::Clear),
        joystick_(inp::JoystickConfig{}),
        switcher_(true),
        inv_(items_, gp::InventoryConfig{}),
        building_(piece_reg_, build::BuildingConfig{}),
        runner_(schedule_) {
    // Items.
    auto def_item = [&](const char* id, std::int64_t stack,
                        double half_life_h) {
      gp::ItemDef d;
      d.id = id;
      d.name_key = std::string("item.") + id;
      d.max_stack = stack;
      d.weight_kg = 0.5;
      d.freshness_half_life_hours = half_life_h;
      REQUIRE(items_.define(d) == gp::GameplayError::None);
    };
    def_item("wood_plank", 999, 0.0);
    def_item("nail", 999, 0.0);
    def_item("stone", 999, 0.0);
    def_item("fish_crucian", 20, 12.0);
    def_item("cooked_fish", 20, 24.0);
    def_item("apple", 50, 48.0);
    REQUIRE(build::define_default_catalog(piece_reg_) ==
            build::BuildError::None);
    REQUIRE(fish::define_default_species(species_) ==
            fish::FishError::None);
    REQUIRE(terrain_.valid());
    REQUIRE(water_.valid());

    // Ecosystem: apple community + one fruiting tree + deer.
    eco::PlantSpecies apple;
    apple.id = "apple";
    apple.growth_rate = 0.05;
    apple.mature_growth = 0.6;
    apple.flower_days = 10.0;
    apple.fruit_yield = 40.0;
    apple.fruit_regrow_days = 20.0;
    apple.lifespan_days = 3650.0;
    apple.perennial = true;
    apple.stump_regrow = true;
    apple.temp_min_c = 2.0;
    apple.temp_opt_c = 20.0;
    apple.temp_max_c = 36.0;
    apple.moisture_opt = 0.55;
    apple.light_need = 0.55;
    apple.max_density_per_m2 = 0.02;
    apple.biomass_per_plant_kg = 300.0;
    REQUIRE(eco_.add_plant_species(apple).ok());
    eco::AnimalSpecies deer;
    deer.id = "deer";
    deer.diet = eco::Diet::Herbivore;
    deer.carrying_capacity = 300.0;
    REQUIRE(eco_.add_animal_species(deer).ok());
    eco::PlantCommunity grove;
    grove.species = 0;
    grove.area_m2 = 10000.0;
    grove.plant_count = 50.0;
    grove.biomass_kg = 50.0 * 300.0 * 0.7;  // mean growth 0.7
    grove.fruit_pool = 20.0;
    REQUIRE(eco_.add_community(grove).ok());
    eco::AnimalPopulation herd;
    herd.species = 0;
    herd.count = 40.0;
    herd.food_community = 0;
    REQUIRE(eco_.add_population(herd).ok());
    eco::PlantIndividual tree;
    tree.species = 0;
    tree.community = 0;
    tree.stage = eco::PlantStage::Fruiting;
    tree.growth = 0.9;
    tree.fruit = 10.0;
    tree.health = 1.0;
    eco_.plants.push_back(tree);
    eco_.day = 100;  // spring
    eco_.soil.level_mm = 55.0;

    // Daily schedule (player-facing example): forage ->
    // work -> patrol (outdoor, weather-sensitive) -> idle
    // -> sleep. Shelter anchor is the cabin.
    schedule_.home_anchor = "cabin";
    schedule_.shelter_anchor = "cabin";
    auto entry = [&](double s, double e, surv::ActivityKind a,
                     const char* anchor) {
      surv::ScheduleEntry en;
      en.start_h = s;
      en.end_h = e;
      en.activity = a;
      en.anchor = anchor;
      REQUIRE(schedule_.add_entry(en) ==
              surv::SurvivalError::None);
    };
    entry(6, 12, surv::ActivityKind::Forage, "lake");
    entry(12, 17, surv::ActivityKind::Work, "cabin");
    entry(17, 20, surv::ActivityKind::Patrol, "yard");
    entry(20, 22, surv::ActivityKind::Idle, "cabin");
    entry(22, 6, surv::ActivityKind::Sleep, "cabin");
    schedule_.set_anchor_pos("cabin", Vec3{0, 0, 0});
    schedule_.set_anchor_pos("lake", Vec3{8, 0, 0});
    schedule_.set_anchor_pos("yard", Vec3{4, 0, 4});

    // Deer behavior tree: alert -> flee east, else graze.
    blackboard_.set("alert", ai::BbValue(false));
    bt_ = ai::bt_selector({
        ai::bt_sequence({
            ai::bt_condition("alert", ai::BbValue(true)),
            ai::bt_action([this](double dt, ai::Blackboard&) {
              deer_.x += 8.0f * static_cast<float>(dt);
              ++m_.flee_ticks;
              return ai::BtStatus::Running;
            }),
        }),
        ai::bt_action([this](double, ai::Blackboard&) {
          ++m_.graze_ticks;
          return ai::BtStatus::Success;
        }),
    });
    m_.deer_start_x = deer_.x;
  }

  Sim(const Sim&) = delete;
  Sim& operator=(const Sim&) = delete;

  const Metrics& metrics() const { return m_; }
  const std::vector<std::string>& events() const { return events_; }

  // Advance game time in 0.25h chunks: clock, survival
  // needs/temp, inventory freshness, weather transition.
  // Wetness/fire/clothing are caller-sampled game state.
  void advance_hours(double hours, double wetness,
                     double clothing, double fire_m,
                     double activity) {
    double remaining = hours;
    while (remaining > 1e-9) {
      const double chunk = std::min(remaining, 0.25);
      REQUIRE(clock_.advance_game_hours(chunk).ok());
      REQUIRE(weather_.update(
                  static_cast<float>(chunk * 3600.0)) ==
              world::WeatherError::None);
      auto env = surv::env_from_weather(weather_.params(),
                                        wetness, clothing,
                                        fire_m, activity);
      REQUIRE(survival_.tick(chunk, env) ==
              surv::SurvivalError::None);
      REQUIRE(inv_.advance_time(chunk) ==
              gp::GameplayError::None);
      remaining -= chunk;
    }
  }

  void update_schedule() {
    auto evs = runner_.update(clock_.abs_hours(),
                              weather_.kind(), &blackboard_);
    for (const auto& e : evs)
      if (e.kind == surv::ScheduleEvent::Kind::ActivityChanged)
        events_.push_back(std::string("activity:") +
                          surv::to_string(e.to));
  }

  // ---- Phase 1: morning walk + fishing -----------------
  void phase_morning() {
    events_.push_back("walk_start");
    REQUIRE(switcher_.touch_controls_visible());
    REQUIRE(joystick_.touch_down(
        1, inp::Vec2{190.0f, 520.0f}));  // full east
    switcher_.on_touch_activity(0.0);
    for (int i = 0; i < 200; ++i) {
      const inp::Vec2 out = joystick_.output();
      REQUIRE(out.x > 0.99f);
      switcher_.set_move(out);
      player_.x += out.x * 1.4f * 0.1f;  // harness motion
      // Deer perception of the approaching player.
      ai::Sensor sensor;
      sensor.position = deer_;
      sensor.forward = Vec3{-1, 0, 0};
      sensor.fov_degrees = 90.0f;
      sensor.sight_range = 30.0f;
      sensor.hearing_range = 0.0f;
      ai::Stimulus stim;
      stim.position = player_;
      stim.loudness = 0.0f;
      const auto seen = ai::perceive(sensor, stim, nullptr);
      const float dist = deer_.x - player_.x;
      blackboard_.set("alert",
                      ai::BbValue(seen.seen && dist < 35.0f));
      bt_.tick(0.1, blackboard_);
    }
    REQUIRE(joystick_.touch_up(1));
    REQUIRE(std::fabs(player_.x - 8.0f) < 0.1f);  // lake edge
    m_.deer_end_x = deer_.x;
    REQUIRE(m_.graze_ticks > 0);
    REQUIRE(m_.flee_ticks > 0);
    REQUIRE(deer_.x > m_.deer_start_x + 10.0);
    events_.push_back("deer_fled");
    advance_hours(1.0, 0.0, 0.3, 1e18, 0.6);  // -> 09:00
    update_schedule();  // Forage at lake

    for (int c = 0; c < 2; ++c) {
      fish::FishingEnvironment pond;
      pond.water = fish::WaterBody::Pond;
      pond.hour = static_cast<float>(clock_.hour_of_day());
      pond.bait_id = "worm";
      fish::FishingSession s(species_);
      std::vector<fish::FishEvent> fev;
      REQUIRE(s.cast(pond, 20261225ULL + c, 12.0f, &fev) ==
              fish::FishError::None);
      for (int i = 0; i < 4000 &&
                      s.state() != fish::BobberState::Biting;
           ++i) {
        REQUIRE(s.state() != fish::BobberState::Done);
        REQUIRE(s.step(0.05, 0.0, 0.5, &fev) ==
                fish::FishError::None);
      }
      REQUIRE(s.state() == fish::BobberState::Biting);
      for (int i = 0; i < 9; ++i)  // strike near window centre
        REQUIRE(s.step(0.05, 0.0, 0.5, &fev) ==
                fish::FishError::None);
      REQUIRE(s.strike(&fev) == fish::FishError::None);
      for (int i = 0; i < 4000 &&
                      s.state() != fish::BobberState::Done;
           ++i)
        REQUIRE(s.step(0.05, 0.8, 0.45, &fev) ==
                fish::FishError::None);
      REQUIRE(s.outcome() == fish::FishOutcome::Caught);
      REQUIRE(s.grant_catch(inv_, clock_.abs_hours()) ==
              gp::GameplayError::None);
      events_.push_back("fish_caught");
    }
    REQUIRE(inv_.count_of("fish_crucian") == 2);
  }

  // ---- Phase 2: gather + build + cook + eat ------------
  void phase_day() {
    REQUIRE(inv_.add("wood_plank", 90) ==
            gp::GameplayError::None);
    REQUIRE(inv_.add("nail", 55) == gp::GameplayError::None);
    REQUIRE(inv_.add("stone", 10) == gp::GameplayError::None);
    const double pool_taken =
        eco_.communities[0].harvest_fruit(5.0);
    const double tree_taken = eco_.plants[0].harvest_fruit(6.0);
    REQUIRE(pool_taken == 5.0);
    REQUIRE(tree_taken == 6.0);
    m_.tree_fruit_after_harvest = eco_.plants[0].fruit;
    REQUIRE(m_.tree_fruit_after_harvest == 4.0);
    REQUIRE(inv_.add("apple", 11) == gp::GameplayError::None);
    events_.push_back("gathered");
    advance_hours(2.0, 0.0, 0.3, 1e18, 0.8);  // -> 11:00

    auto place = [&](const char* def, float x, float y,
                     float z, float yaw = 0.0f) {
      build::PlacementRequest r;
      r.def_id = def;
      r.position = Vec3{x, y, z};
      r.yaw_deg = yaw;
      r.mode = build::PlacementMode::Free;
      auto res = building_.place(r, &inv_, &terrain_);
      REQUIRE(res.error == build::BuildError::None);
      return res.piece_id;
    };
    for (float sx : {-1.0f, 1.0f})
      for (float sz : {-1.0f, 1.0f})
        place("foundation_wood", sx, 0.25f, sz);
    place("door_frame_wood", -1.0f, 1.75f, -1.9f);
    place("wall_wood", 1.0f, 1.75f, -1.9f);
    place("wall_wood", -1.0f, 1.75f, 1.9f);
    place("wall_wood", 1.0f, 1.75f, 1.9f);
    place("wall_wood", -1.9f, 1.75f, -1.0f, 90.0f);
    place("wall_wood", -1.9f, 1.75f, 1.0f, 90.0f);
    place("window_frame_wood", 1.9f, 1.75f, -1.0f, 90.0f);
    place("wall_wood", 1.9f, 1.75f, 1.0f, 90.0f);
    place("roof_wood", -1.0f, 3.075f, 0.0f);
    place("roof_wood", 1.0f, 3.075f, 0.0f);
    place("stairs_wood", -1.0f, 0.25f, -3.0f);
    const auto stab = building_.stability();
    m_.stability = stab.score;
    REQUIRE(stab.standing == 15);
    REQUIRE(stab.score > 0.9);
    m_.plank_left = inv_.count_of("wood_plank");
    m_.nail_left = inv_.count_of("nail");
    m_.stone_left = inv_.count_of("stone");
    // Material conservation: gathered = spent + leftover,
    // cabin spend is the known 78/47/8 from the building
    // batch.
    REQUIRE(90 - m_.plank_left == 78);
    REQUIRE(55 - m_.nail_left == 47);
    REQUIRE(10 - m_.stone_left == 8);
    events_.push_back("cabin_built");
    advance_hours(1.0, 0.0, 0.3, 1e18, 0.8);  // -> 12:00
    update_schedule();  // Work at cabin

    // Campfire cooking: 65 s per side at 180 C with a flip.
    gp::CookSession cook("fish_crucian");
    REQUIRE(cook.advance(65.0, 180.0) ==
            gp::GameplayError::None);
    cook.flip();
    REQUIRE(cook.advance(65.0, 180.0) ==
            gp::GameplayError::None);
    const gp::CookResult cr = cook.result();
    m_.cook_quality = cr.quality;
    m_.cook_doneness = cr.doneness;
    REQUIRE(cr.state == gp::CookState::Done);
    REQUIRE(cr.quality > 0.95);
    REQUIRE(inv_.remove("fish_crucian", 1) ==
            gp::GameplayError::None);
    gp::ItemStack cooked;
    cooked.item_id = "cooked_fish";
    cooked.count = 1;
    cooked.freshness = 1.0;
    cooked.quality = cr.quality;
    cooked.created_game_hours = clock_.abs_hours();
    REQUIRE(inv_.add(cooked) == gp::GameplayError::None);
    events_.push_back("cooked");

    m_.satiety_before_eat = survival_.satiety();
    REQUIRE(m_.satiety_before_eat < 85.0);  // morning drain
    REQUIRE(inv_.remove("cooked_fish", 1) ==
            gp::GameplayError::None);
    surv::FoodItem food;
    food.satiety_restore = 35.0;
    food.hydration_restore = 5.0;
    food.quality = cr.quality;
    food.freshness = 1.0;
    const auto eat = survival_.eat(food);
    REQUIRE(eat.ok());
    REQUIRE(!eat.spoiled);
    REQUIRE(!eat.poisoned);
    const double expected = std::min(
        35.0 * (0.5 + 0.5 * cr.quality),
        100.0 - m_.satiety_before_eat);
    REQUIRE(std::fabs(eat.satiety_applied - expected) < 1e-9);
    m_.satiety_after_eat = survival_.satiety();
    REQUIRE(m_.satiety_after_eat > m_.satiety_before_eat + 15.0);
    events_.push_back("ate");
    // Drink at the lake (hydration drains faster than
    // satiety; one fish alone does not cover the day --
    // first run starved/dehydrated to exactly 0 by
    // morning, scenario fixed with real meals, assertion
    // not relaxed).
    surv::FoodItem water;
    water.hydration_restore = 70.0;
    REQUIRE(survival_.eat(water).ok());
    advance_hours(5.0, 0.0, 0.3, 1e18, 0.5);  // -> 17:00
    update_schedule();  // Patrol (clear)
    REQUIRE(runner_.current().has_value());
    REQUIRE(runner_.current()->activity ==
            surv::ActivityKind::Patrol);
  }

  // ---- Phase 3: evening rain + shelter -----------------
  void phase_evening() {
    m_.core_before_rain = survival_.core_temp_c();
    REQUIRE(weather_.transition_to(
                world::WeatherKind::HeavyRain, 300.0f) ==
            world::WeatherError::None);
    events_.push_back("rain_start");
    // 1.5 h outside in the rain: wetness soaks up, core
    // temp falls toward the wet/windy equilibrium.
    double remaining = 1.5;
    while (remaining > 1e-9) {
      const double chunk = std::min(remaining, 0.25);
      REQUIRE(clock_.advance_game_hours(chunk).ok());
      REQUIRE(weather_.update(
                  static_cast<float>(chunk * 3600.0)) ==
              world::WeatherError::None);
      const float precip = weather_.params().precip_mm_h;
      wetness_ = std::min(
          1.0, wetness_ + 0.55 * chunk * (precip / 18.0));
      auto env = surv::env_from_weather(weather_.params(),
                                        wetness_, 0.3, 1e18,
                                        0.3);
      REQUIRE(survival_.tick(chunk, env) ==
              surv::SurvivalError::None);
      REQUIRE(inv_.advance_time(chunk) ==
              gp::GameplayError::None);
      remaining -= chunk;
    }
    REQUIRE(wetness_ > 0.7);
    REQUIRE(weather_.kind() == world::WeatherKind::HeavyRain);
    REQUIRE(weather_.params().precip_mm_h > 17.0f);
    // Rain accumulation on the flat yard (stated 90x
    // compression: 60 sim s at 90x rate = 1.5 weather h,
    // ~27 mm standing water).
    REQUIRE(water_.step(60.0f,
                        weather_.params().precip_mm_h * 90.0f,
                        0.0f) == world::WaterError::None);
    auto depth = water_.depth_at(0.0f, 0.0f);
    REQUIRE(depth.has_value());
    m_.pond_depth_m = *depth;
    REQUIRE(m_.pond_depth_m > 0.015);
    REQUIRE(m_.pond_depth_m < 0.045);
    m_.core_after_rain = survival_.core_temp_c();
    REQUIRE(m_.core_after_rain < m_.core_before_rain - 0.3);

    // Schedule weather-modifies Patrol -> Shelter (cabin).
    update_schedule();  // 18:30, HeavyRain
    REQUIRE(runner_.current().has_value());
    REQUIRE(runner_.current()->activity ==
            surv::ActivityKind::Shelter);
    REQUIRE(runner_.current()->scheduled ==
            surv::ActivityKind::Patrol);
    REQUIRE(runner_.current()->weather_modified);
    REQUIRE(runner_.current()->anchor == "cabin");
    auto bb_act = blackboard_.get_as<std::string>(
        "schedule.activity");
    REQUIRE(bb_act.has_value());
    REQUIRE(*bb_act == "shelter");
    events_.push_back("shelter");

    // One hour indoors by the fire: wetness dries, core
    // temp recovers.
    advance_hours(1.0, 0.3, 0.3, 1.5, 0.1);  // -> 19:30
    wetness_ = 0.3;
    // Supper indoors: four gathered apples + water.
    REQUIRE(inv_.remove("apple", 4) ==
            gp::GameplayError::None);
    surv::FoodItem apples;
    apples.satiety_restore = 48.0;
    apples.hydration_restore = 10.0;
    apples.quality = 0.9;
    apples.freshness = 0.95;
    REQUIRE(survival_.eat(apples).ok());
    surv::FoodItem drink;
    drink.hydration_restore = 70.0;
    REQUIRE(survival_.eat(drink).ok());
    events_.push_back("supper");
    m_.core_after_shelter = survival_.core_temp_c();
    REQUIRE(m_.core_after_shelter > m_.core_after_rain + 0.5);
    m_.fish_freshness_at_save = fish_freshness();
    REQUIRE(m_.fish_freshness_at_save > 0.3);
    REQUIRE(m_.fish_freshness_at_save < 0.9);
  }

  // ---- Phase 4: night sleep -> morning -----------------
  void phase_night() {
    advance_hours(2.5, 0.1, 0.3, 1.5, 0.1);  // -> 22:00
    wetness_ = 0.1;
    update_schedule();  // Sleep (never weather-modified)
    REQUIRE(runner_.current()->activity ==
            surv::ActivityKind::Sleep);
    m_.fruit_pool_before_sleep = eco_.communities[0].fruit_pool;
    m_.rest_before_sleep = survival_.rest();
    events_.push_back("sleep");
    const auto slept = surv::sleep_until(
        clock_, survival_, 6.5, 0.9,
        [this](std::int64_t) {
          REQUIRE(eco_.step_day() == eco::EcoError::None);
        });
    REQUIRE(slept.ok());
    m_.hours_slept = slept.hours_slept;
    m_.ecology_days_slept = slept.ecology_days;
    REQUIRE(slept.hours_slept > 8.0);
    REQUIRE(slept.hours_slept < 9.0);
    REQUIRE(slept.ecology_days == 1);
    REQUIRE(inv_.advance_time(slept.hours_slept) ==
            gp::GameplayError::None);
    wetness_ = 0.0;
    events_.push_back("wake");
    REQUIRE(std::fabs(clock_.hour_of_day() - 6.5) < 1e-9);
    m_.final_hour = clock_.hour_of_day();
    m_.eco_day_morning = eco_.day;
    REQUIRE(eco_.day == 101);
    m_.fruit_pool_morning = eco_.communities[0].fruit_pool;
    REQUIRE(m_.fruit_pool_morning >
            m_.fruit_pool_before_sleep);
    m_.tree_fruit_morning = eco_.plants[0].fruit;
    REQUIRE(m_.tree_fruit_morning >
            m_.tree_fruit_after_harvest);
    m_.fish_freshness_morning = fish_freshness();
    REQUIRE(m_.fish_freshness_morning <
            m_.fish_freshness_at_save);
    // Half-life 12 h over the sleep span, on top of the
    // evening decay already applied before the save.
    const double expect_ratio =
        std::pow(0.5, (2.5 + slept.hours_slept) / 12.0);
    REQUIRE(std::fabs(m_.fish_freshness_morning /
                          m_.fish_freshness_at_save -
                      expect_ratio) < 0.02);
    m_.rest_morning = survival_.rest();
    REQUIRE(m_.rest_morning > m_.rest_before_sleep);
    m_.core_morning = survival_.core_temp_c();
    REQUIRE(std::fabs(m_.core_morning - 37.0) < 0.6);
    const auto stab = building_.stability();
    m_.standing_morning = stab.standing;
    REQUIRE(stab.standing == 15);  // roof still standing
    REQUIRE(stab.score > 0.9);
    m_.final_satiety = survival_.satiety();
    REQUIRE(m_.final_satiety > 0.0);
    REQUIRE(!survival_.dead());
  }

  double fish_freshness() const {
    for (std::size_t i = 0; i < inv_.slot_count(); ++i)
      if (inv_.slot(i) &&
          inv_.slot(i)->item_id == "fish_crucian")
        return inv_.slot(i)->freshness;
    return -1.0;
  }

  // ---- Save / restore (mid-run, after shelter) ---------
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#endif
  // (GCC 13 -O1 false positive on recursive SaveValue
  // moves; same family logged in ecosystem/gameplay/
  // survival batches. Copies used throughout below.)
  std::string save_bytes() const {
    using world::SaveArray;
    using world::SaveObject;
    using world::SaveValue;
    SaveObject root;
    root["schema"] = SaveValue(std::int64_t{1});
    { SaveValue v = survival_.to_save(); root["survival"] = v; }
    { SaveValue v = eco_.to_save(); root["ecosystem"] = v; }
    root["abs_hours"] = SaveValue(clock_.abs_hours());
    root["weather_kind"] =
        SaveValue(static_cast<std::int64_t>(weather_.kind()));
    root["wetness"] = SaveValue(wetness_);
    root["player_x"] = SaveValue(static_cast<double>(player_.x));
    root["deer_x"] = SaveValue(static_cast<double>(deer_.x));
    auto depth = water_.depth_at(0.0f, 0.0f);
    root["water_depth"] =
        SaveValue(depth ? static_cast<double>(*depth) : 0.0);
    SaveArray slots;
    for (const auto& s : inv_.slots()) {
      if (!s) {
        slots.push_back(SaveValue());
        continue;
      }
      SaveObject o;
      o["item"] = SaveValue(s->item_id);
      o["count"] = SaveValue(s->count);
      o["durability"] = SaveValue(s->durability);
      o["freshness"] = SaveValue(s->freshness);
      o["quality"] = SaveValue(s->quality);
      o["created"] = SaveValue(s->created_game_hours);
      { SaveValue v(o); slots.push_back(v); }
    }
    root["inventory"] = SaveValue(slots);
    root["selected"] =
        SaveValue(static_cast<std::int64_t>(
            inv_.selected_hotbar()));
    SaveArray pieces;
    for (const auto& [pid, piece] : building_.pieces()) {
      (void)pid;
      if (!piece.standing) continue;
      SaveObject o;
      o["def"] = SaveValue(piece.def_id);
      o["x"] = SaveValue(static_cast<double>(piece.position.x));
      o["y"] = SaveValue(static_cast<double>(piece.position.y));
      o["z"] = SaveValue(static_cast<double>(piece.position.z));
      o["yaw"] = SaveValue(static_cast<double>(piece.yaw_deg));
      { SaveValue v(o); pieces.push_back(v); }
    }
    root["building"] = SaveValue(pieces);
    return world::pack_save(world::kSaveDocCurrentVersion,
                            SaveValue(root));
  }
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif

  void restore_bytes(const std::string& bytes) {
    const auto unpacked = world::unpack_save(bytes);
    REQUIRE(unpacked.ok());
    const world::SaveValue& doc = unpacked.doc;
    auto get_d = [](const world::SaveValue& o, const char* k) {
      const world::SaveValue* v = o.find(k);
      REQUIRE(v != nullptr);
      if (const double* d = std::get_if<double>(&v->v))
        return *d;
      const std::int64_t* i = std::get_if<std::int64_t>(&v->v);
      REQUIRE(i != nullptr);
      return static_cast<double>(*i);
    };
    const world::SaveValue* surv_doc = doc.find("survival");
    const world::SaveValue* eco_doc = doc.find("ecosystem");
    REQUIRE(surv_doc != nullptr);
    REQUIRE(eco_doc != nullptr);
    REQUIRE(survival_.from_save(*surv_doc) ==
            surv::SurvivalError::None);
    REQUIRE(eco_.from_save(*eco_doc) == eco::EcoError::None);
    clock_ = surv::WorldClock(surv::WorldClockConfig{},
                              get_d(doc, "abs_hours"));
    const auto kind = static_cast<world::WeatherKind>(
        static_cast<std::int64_t>(get_d(doc, "weather_kind")));
    weather_ = world::WeatherSystem(kind);
    wetness_ = get_d(doc, "wetness");
    player_.x = static_cast<float>(get_d(doc, "player_x"));
    deer_.x = static_cast<float>(get_d(doc, "deer_x"));
    m_.deer_start_x = deer_.x;
    const float depth =
        static_cast<float>(get_d(doc, "water_depth"));
    for (std::int32_t iz = 0; iz < terrain_.nz(); ++iz)
      for (std::int32_t ix = 0; ix < terrain_.nx(); ++ix)
        REQUIRE(water_.set_depth(ix, iz, depth) ==
                world::WaterError::None);
    // Inventory slots.
    const world::SaveValue* inv_v = doc.find("inventory");
    REQUIRE(inv_v != nullptr);
    const auto* arr =
        std::get_if<world::SaveArray>(&inv_v->v);
    REQUIRE(arr != nullptr);
    std::vector<std::optional<gp::ItemStack>> slots;
    for (const auto& sv : *arr) {
      if (!sv.as_object()) {
        slots.push_back(std::nullopt);
        continue;
      }
      gp::ItemStack st;
      const world::SaveValue* item = sv.find("item");
      REQUIRE(item != nullptr);
      st.item_id = std::get<std::string>(item->v);
      st.count = static_cast<std::int64_t>(get_d(sv, "count"));
      st.durability = get_d(sv, "durability");
      st.freshness = get_d(sv, "freshness");
      st.quality = get_d(sv, "quality");
      st.created_game_hours = get_d(sv, "created");
      slots.push_back(st);
    }
    REQUIRE(inv_.restore_slots(
                slots,
                static_cast<std::size_t>(get_d(doc, "selected"))) ==
            gp::GameplayError::None);
    // Building via blueprint (creative: materials already
    // spent in the saved inventory).
    const world::SaveValue* b_v = doc.find("building");
    REQUIRE(b_v != nullptr);
    const auto* barr = std::get_if<world::SaveArray>(&b_v->v);
    REQUIRE(barr != nullptr);
    build::Blueprint bp;
    bp.name = "cabin";
    for (const auto& pv : *barr) {
      build::BlueprintPiece p;
      const world::SaveValue* def = pv.find("def");
      REQUIRE(def != nullptr);
      p.def_id = std::get<std::string>(def->v);
      p.rel_position = Vec3{
          static_cast<float>(get_d(pv, "x")),
          static_cast<float>(get_d(pv, "y")),
          static_cast<float>(get_d(pv, "z"))};
      p.rel_yaw_deg = static_cast<float>(get_d(pv, "yaw"));
      bp.pieces.push_back(p);
    }
    const auto placed = build::place_blueprint(
        building_, piece_reg_, bp, Vec3{0, 0, 0}, 0.0f,
        nullptr, &terrain_);
    REQUIRE(placed.error == build::BuildError::None);
    REQUIRE(building_.stability().standing == 15);
    // Prime the schedule runner at the saved instant
    // (transition event discarded: it already fired in
    // the pre-save leg).
    runner_.update(clock_.abs_hours(), weather_.kind(),
                   &blackboard_);
    m_.fish_freshness_at_save = fish_freshness();
    m_.tree_fruit_after_harvest = eco_.plants[0].fruit;
  }

  std::uint64_t state_hash() {
    std::uint64_t h = 1469598103934665603ULL;
    auto mix = [&](std::uint64_t v) {
      h ^= v;
      h *= 1099511628211ULL;
    };
    auto mix_d = [&](double v, double scale) {
      mix(static_cast<std::uint64_t>(
          std::llround(v * scale)));
    };
    mix_d(clock_.abs_hours(), 1e6);
    mix_d(survival_.satiety(), 1e6);
    mix_d(survival_.hydration(), 1e6);
    mix_d(survival_.rest(), 1e6);
    mix_d(survival_.health(), 1e6);
    mix_d(survival_.core_temp_c(), 1e6);
    mix_d(wetness_, 1e6);
    mix_d(player_.x, 1e4);
    mix_d(deer_.x, 1e4);
    mix_d(weather_.params().precip_mm_h, 1e4);
    mix_d(weather_.params().temperature_c, 1e4);
    auto depth = water_.depth_at(0.0f, 0.0f);
    mix_d(depth ? *depth : 0.0, 1e6);
    for (std::size_t i = 0; i < inv_.slot_count(); ++i) {
      const auto& s = inv_.slot(i);
      if (!s) {
        mix(0);
        continue;
      }
      for (char c : s->item_id)
        mix(static_cast<std::uint64_t>(
            static_cast<unsigned char>(c)));
      mix(static_cast<std::uint64_t>(s->count));
      mix_d(s->freshness, 1e9);
      mix_d(s->quality, 1e9);
    }
    // Building pieces order-insensitively (blueprint
    // restore may assign ids in height order).
    std::vector<std::string> keys;
    for (const auto& [pid, piece] : building_.pieces()) {
      (void)pid;
      if (!piece.standing) continue;
      keys.push_back(
          piece.def_id + "@" +
          std::to_string(std::llround(piece.position.x * 1000)) +
          "," +
          std::to_string(std::llround(piece.position.y * 1000)) +
          "," +
          std::to_string(std::llround(piece.position.z * 1000)) +
          "," +
          std::to_string(std::llround(piece.yaw_deg * 1000)));
    }
    std::sort(keys.begin(), keys.end());
    mix(keys.size());
    for (const auto& k : keys)
      for (char c : k)
        mix(static_cast<std::uint64_t>(
            static_cast<unsigned char>(c)));
    mix_d(building_.stability().score, 1e9);
    mix(eco_.hash_state());
    return h;
  }

 private:
  gp::ItemRegistry items_;
  build::PieceRegistry piece_reg_;
  fish::SpeciesTable species_;
  surv::DailySchedule schedule_;
  phys::HeightfieldGrid terrain_;
  world::ShallowWater water_;
  surv::WorldClock clock_;
  surv::SurvivalState survival_;
  world::WeatherSystem weather_;
  inp::VirtualJoystick joystick_;
  inp::SourceSwitcher switcher_;
  gp::Inventory inv_;
  build::Building building_;
  surv::ScheduleRunner runner_;
  eco::Ecosystem eco_;
  ai::Blackboard blackboard_;
  ai::BtNode bt_;
  Vec3 player_{-20.0f, 0.0f, 0.0f};
  Vec3 deer_{14.0f, 0.0f, 0.0f};
  double wetness_ = 0.0;
  Metrics m_;
  std::vector<std::string> events_;
};

struct RunResult {
  std::uint64_t hash = 0;
  Metrics metrics;
  std::vector<std::string> events;
};

RunResult run_straight() {
  auto sim = std::make_unique<Sim>();
  sim->phase_morning();
  sim->phase_day();
  sim->phase_evening();
  sim->phase_night();
  return {sim->state_hash(), sim->metrics(), sim->events()};
}

}  // namespace

TEST_CASE("integration slice 3: gameplay day composition",
          "[integration][slice3]") {
  RunResult straight = run_straight();

  // Event order across the whole day.
  auto idx = [&](const std::string& name) {
    for (std::size_t i = 0; i < straight.events.size(); ++i)
      if (straight.events[i] == name)
        return static_cast<int>(i);
    return -1;
  };
  const char* order[] = {"walk_start", "deer_fled",
                         "fish_caught", "gathered",
                         "cabin_built", "cooked",
                         "ate",         "rain_start",
                         "shelter",     "sleep",
                         "wake"};
  for (int i = 1; i < 11; ++i) {
    REQUIRE(idx(order[i - 1]) >= 0);
    REQUIRE(idx(order[i]) > idx(order[i - 1]));
  }
  REQUIRE(idx("activity:forage") >= 0);
  REQUIRE(idx("activity:patrol") > idx("ate"));
  REQUIRE(idx("activity:shelter") > idx("activity:patrol"));
  REQUIRE(idx("activity:sleep") > idx("shelter"));

  // Determinism: identical rerun, identical hash/events.
  RunResult again = run_straight();
  REQUIRE(again.hash == straight.hash);
  REQUIRE(again.events == straight.events);
  REQUIRE(again.metrics.final_satiety ==
          straight.metrics.final_satiety);
  REQUIRE(again.metrics.core_morning ==
          straight.metrics.core_morning);

  // Mid-run save (after shelter, 19:30) -> fresh Sim ->
  // restore -> continue: final hash and the event suffix
  // must match the straight run.
  std::string bytes;
  std::vector<std::string> prefix_events;
  {
    auto sim = std::make_unique<Sim>();
    sim->phase_morning();
    sim->phase_day();
    sim->phase_evening();
    bytes = sim->save_bytes();
    prefix_events = sim->events();
  }
  REQUIRE(!bytes.empty());
  // Tampered envelope is rejected by CRC.
  {
    std::string bad = bytes;
    bad[bad.size() / 2] =
        static_cast<char>(bad[bad.size() / 2] ^ 0x01);
    REQUIRE(!world::unpack_save(bad).ok());
  }
  auto restored = std::make_unique<Sim>();
  restored->restore_bytes(bytes);
  restored->phase_night();
  REQUIRE(restored->state_hash() == straight.hash);
  std::vector<std::string> joined = prefix_events;
  joined.insert(joined.end(), restored->events().begin(),
                restored->events().end());
  REQUIRE(joined == straight.events);
  REQUIRE(restored->metrics().eco_day_morning == 101);
  REQUIRE(restored->metrics().standing_morning == 15);
  REQUIRE(restored->metrics().fish_freshness_morning ==
          straight.metrics.fish_freshness_morning);
  REQUIRE(restored->metrics().tree_fruit_morning ==
          straight.metrics.tree_fruit_morning);
}
