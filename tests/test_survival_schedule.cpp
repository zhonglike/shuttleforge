// Survival state + daily schedule + world clock tests
// (2026-12-25). CPU data layer only: no scene/ECS/UI
// wiring, tuning placeholders, real GPU NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/framework/survival_schedule.h"
#include "weftforge/world/ecosystem.h"

using Catch::Approx;
using namespace wf::survival;
namespace ww = wf::world;

namespace {
bool has_event(const std::vector<SurvivalEvent>& v,
               SurvivalEventKind k) {
  for (const auto& e : v)
    if (e.kind == k) return true;
  return false;
}
EnvironmentSample env_at(double ambient) {
  EnvironmentSample e;
  e.ambient_c = ambient;
  return e;
}
DailySchedule deer_schedule() {
  DailySchedule s;
  s.home_anchor = "thicket";
  s.shelter_anchor = "overhang";
  s.set_anchor_pos("thicket", wf::Vec3{10, 0, 20});
  s.set_anchor_pos("meadow", wf::Vec3{100, 0, 0});
  s.set_anchor_pos("river", wf::Vec3{50, 0, -80});
  s.set_anchor_pos("overhang", wf::Vec3{12, 0, 22});
  REQUIRE(s.add_entry({22, 5, ActivityKind::Sleep,
                       "thicket", 0, true}) ==
          SurvivalError::None);
  REQUIRE(s.add_entry({5, 9, ActivityKind::Forage,
                       "meadow", 0, true}) ==
          SurvivalError::None);
  REQUIRE(s.add_entry({9, 10, ActivityKind::Drink, "river",
                       0, true}) == SurvivalError::None);
  REQUIRE(s.add_entry({10, 16, ActivityKind::Patrol,
                       "meadow", 0, true}) ==
          SurvivalError::None);
  REQUIRE(s.add_entry({16, 19, ActivityKind::Forage,
                       "meadow", 0, true}) ==
          SurvivalError::None);
  REQUIRE(s.add_entry({19, 22, ActivityKind::ReturnHome,
                       "thicket", 0, true}) ==
          SurvivalError::None);
  return s;
}
}  // namespace

TEST_CASE("body temperature analytic approach and gear",
          "[survival]") {
  SurvivalConfig cfg;
  // Bare skin at -10C: eff=-10, Teq=37+0.12*(-30)=33.4.
  EnvironmentSample cold = env_at(-10);
  REQUIRE(effective_ambient_c(cfg, cold) == Approx(-10.0));
  REQUIRE(equilibrium_core_temp_c(cfg, cold) ==
          Approx(33.4));
  SurvivalState s(cfg);
  REQUIRE(s.tick(0.5, cold) == SurvivalError::None);
  // Exact exponential: 37 + (33.4-37)*(1-exp(-1800/1800)).
  const double expected =
      37.0 - 3.6 * (1.0 - std::exp(-1.0));
  REQUIRE(s.core_temp_c() == Approx(expected).margin(1e-9));
  REQUIRE(s.core_temp_c() < cfg.frostbite_below_c);
  REQUIRE(has_event(s.drain_events(),
                    SurvivalEventKind::FrostbiteRisk));
  // One big step equals many small steps (constant env).
  SurvivalState big(cfg), small(cfg);
  big.tick(2.0, cold);
  for (int i = 0; i < 120; ++i) small.tick(2.0 / 120, cold);
  REQUIRE(big.core_temp_c() ==
          Approx(small.core_temp_c()).margin(1e-9));

  // Full insulation closes 70% of the gap: eff=11.
  EnvironmentSample geared = cold;
  geared.clothing_insulation = 1.0;
  REQUIRE(effective_ambient_c(cfg, geared) ==
          Approx(11.0));
  REQUIRE(equilibrium_core_temp_c(cfg, geared) ==
          Approx(35.92));
  // Soaked and bare is far worse; fire at 1m rescues.
  EnvironmentSample soaked = cold;
  soaked.wetness = 1.0;
  REQUIRE(effective_ambient_c(cfg, soaked) ==
          Approx(-18.0));
  EnvironmentSample fireside = cold;
  fireside.fire_distance_m = 1.0;
  REQUIRE(effective_ambient_c(cfg, fireside) ==
          Approx(-10.0 + 25.0 * std::exp(-0.5)));
  REQUIRE(equilibrium_core_temp_c(cfg, fireside) > 35.0);
  // Wind chill only bites uninsulated.
  EnvironmentSample windy = cold;
  windy.wind_ms = 10.0;
  REQUIRE(effective_ambient_c(cfg, windy) == Approx(-14.0));
  windy.clothing_insulation = 1.0;
  REQUIRE(effective_ambient_c(cfg, windy) == Approx(11.0));
  // Heat: 42C bare -> Teq 39.64 heatstroke risk; wet
  // skin cools, heavy clothing traps heat.
  EnvironmentSample hot = env_at(42);
  REQUIRE(equilibrium_core_temp_c(cfg, hot) ==
          Approx(37.0 + 0.12 * 22.0));
  hot.wetness = 1.0;
  REQUIRE(effective_ambient_c(cfg, hot) == Approx(39.0));
  EnvironmentSample hot_geared = env_at(42);
  hot_geared.clothing_insulation = 1.0;
  REQUIRE(effective_ambient_c(cfg, hot_geared) >
          effective_ambient_c(cfg, env_at(42)));

  // Weather adapter carries temperature/wind through.
  ww::WeatherParams wp;
  wp.temperature_c = -5.0f;
  wp.wind_speed_ms = 3.0f;
  auto adapted = env_from_weather(
      wp, 0.0, 0.5, std::numeric_limits<double>::infinity(),
      0.0);
  REQUIRE(adapted.ambient_c == Approx(-5.0));
  REQUIRE(adapted.wind_ms == Approx(3.0));

  // Invalid inputs named-rejected, state untouched.
  SurvivalState s2(cfg);
  REQUIRE(s2.tick(-1, cold) == SurvivalError::InvalidDt);
  EnvironmentSample bad = cold;
  bad.wetness = 2.0;
  REQUIRE(s2.tick(1, bad) == SurvivalError::InvalidInput);
  REQUIRE(s2.core_temp_c() == Approx(37.0));
}

TEST_CASE("needs drain, starvation damage, regen gates",
          "[survival]") {
  SurvivalConfig cfg;
  SurvivalState s(cfg);
  EnvironmentSample mild = env_at(20);
  s.tick(8, mild);  // half the 16h satiety budget
  REQUIRE(s.satiety() == Approx(50.0));
  REQUIRE(s.hydration() == Approx(20.0));  // 10h budget
  REQUIRE(s.rest() == Approx(100.0 - 800.0 / 18.0));
  // Activity doubles drain at full exertion.
  SurvivalState runner(cfg);
  EnvironmentSample sprint = mild;
  sprint.activity = 1.0;
  runner.tick(1, sprint);
  REQUIRE(runner.satiety() ==
          Approx(100.0 - 2.0 * 100.0 / 16.0));
  REQUIRE(runner.stamina() == Approx(0.0));  // drained pool

  // Starve + dehydrate: events once, health drains.
  SurvivalState starved(cfg);
  starved.tick(20, mild);
  auto ev = starved.drain_events();
  REQUIRE(has_event(ev, SurvivalEventKind::StarvingStarted));
  REQUIRE(has_event(ev,
                    SurvivalEventKind::DehydratedStarted));
  const double hp0 = starved.health();
  REQUIRE(hp0 < 100.0);
  starved.tick(1, mild);
  REQUIRE(starved.health() ==
          Approx(hp0 - cfg.starvation_damage_per_h -
                 cfg.dehydration_damage_per_h));
  // Eating/drinking ends the states, regen resumes only
  // after the post-damage delay with needs above half.
  FoodItem feast;
  feast.satiety_restore = 100;
  feast.hydration_restore = 100;
  auto ate = starved.eat(feast);
  REQUIRE(ate.ok());
  REQUIRE(!ate.poisoned);
  ev = starved.drain_events();
  REQUIRE(has_event(ev, SurvivalEventKind::StarvingEnded));
  const double hp1 = starved.health();
  starved.tick(0.1, mild);  // inside regen delay
  REQUIRE(starved.health() == Approx(hp1));
  starved.tick(2, mild);
  REQUIRE(starved.health() > hp1);

  // Damage sources, death once, revive.
  SurvivalState mortal(cfg);
  REQUIRE(mortal.apply_damage(30, DamageSource::Fall) ==
          Approx(30.0));
  REQUIRE(mortal.health() == Approx(70.0));
  REQUIRE(mortal.heal(50) == Approx(30.0));  // capped
  mortal.apply_damage(1000, DamageSource::Combat);
  REQUIRE(mortal.dead());
  REQUIRE(has_event(mortal.drain_events(),
                    SurvivalEventKind::Died));
  REQUIRE(mortal.apply_damage(10, DamageSource::Fall) ==
          Approx(0.0));
  REQUIRE(mortal.heal(10) == Approx(0.0));
  mortal.revive(0.5);
  REQUIRE(!mortal.dead());
  REQUIRE(mortal.health() == Approx(50.0));
}

TEST_CASE("disabled needs stay pinned and silent",
          "[survival]") {
  // Owner-game choice: infinite satiety/health/stamina.
  SurvivalConfig cfg;
  cfg.needs_enabled = false;
  cfg.health_enabled = false;
  cfg.stamina_enabled = false;
  SurvivalState s(cfg, 42);
  EnvironmentSample brutal = env_at(-30);
  brutal.wetness = 1.0;
  brutal.activity = 1.0;
  s.tick(72, brutal);
  REQUIRE(s.satiety() == Approx(cfg.satiety_max));
  REQUIRE(s.hydration() == Approx(cfg.hydration_max));
  REQUIRE(s.rest() == Approx(cfg.rest_max));
  REQUIRE(s.stamina() == Approx(cfg.stamina_max));
  REQUIRE(s.health() == Approx(cfg.health_max));
  REQUIRE(!s.dead());
  REQUIRE(s.drain_events().empty());
  REQUIRE(s.apply_damage(999, DamageSource::Combat) ==
          Approx(0.0));
  // Spoiled food cannot poison an infinite-health game.
  FoodItem rotten;
  rotten.satiety_restore = 50;
  rotten.freshness = 0.0;
  auto r = s.eat(rotten);
  REQUIRE(r.ok());
  REQUIRE(r.spoiled);
  REQUIRE(!r.poisoned);
  REQUIRE(s.drain_events().empty());
}

TEST_CASE("food quality scaling and seeded poisoning",
          "[survival]") {
  SurvivalConfig cfg;
  SurvivalState s(cfg);
  s.tick(8, env_at(20));  // satiety 50
  FoodItem half_quality;
  half_quality.satiety_restore = 40;
  half_quality.quality = 0.0;  // 0.5x scale
  auto r = s.eat(half_quality);
  REQUIRE(r.satiety_applied == Approx(20.0));
  REQUIRE(s.satiety() == Approx(70.0));

  // Fresh food never poisons; fully spoiled rolls p=0.8
  // deterministically per seed.
  int poisoned_count = 0;
  for (std::uint64_t seed = 1; seed <= 200; ++seed) {
    SurvivalState a(cfg, seed), b(cfg, seed);
    FoodItem rotten;
    rotten.satiety_restore = 10;
    rotten.freshness = 0.0;
    auto ra = a.eat(rotten);
    auto rb = b.eat(rotten);
    REQUIRE(ra.poisoned == rb.poisoned);  // reproducible
    REQUIRE(ra.spoiled);
    if (ra.poisoned) {
      ++poisoned_count;
      REQUIRE(a.has_effect("food_poisoning"));
      REQUIRE(has_event(a.drain_events(),
                        SurvivalEventKind::Poisoned));
    }
    SurvivalState fresh(cfg, seed);
    FoodItem good;
    good.satiety_restore = 10;
    good.freshness = 1.0;
    REQUIRE(!fresh.eat(good).poisoned);
  }
  // p=0.8 over 200 seeds: wide sane band, not exact.
  REQUIRE(poisoned_count > 120);
  REQUIRE(poisoned_count < 190);

  // Poison DoT ticks and expires with an event.
  SurvivalState sick(cfg, 7);
  StatusEffect poison;
  poison.id = "food_poisoning";
  poison.remaining_h = 2.0;
  poison.health_per_h = -2.0;
  REQUIRE(sick.add_effect(poison) == SurvivalError::None);
  sick.tick(1, env_at(20));
  REQUIRE(sick.health() == Approx(98.0));
  sick.tick(1.5, env_at(20));
  REQUIRE(!sick.has_effect("food_poisoning"));
  REQUIRE(has_event(sick.drain_events(),
                    SurvivalEventKind::EffectExpired));
}

TEST_CASE("status effect stacking rules", "[survival]") {
  SurvivalState s;
  StatusEffect buff;
  buff.id = "well_fed";
  buff.remaining_h = 2.0;
  buff.drain_mult = 0.5;
  s.add_effect(buff);
  buff.remaining_h = 1.0;  // refresh keeps longer
  s.add_effect(buff);
  REQUIRE(s.effects().size() == 1);
  REQUIRE(s.effects()[0].remaining_h == Approx(2.0));
  REQUIRE(s.effects()[0].stacks == 1);
  // Drain halved while active.
  s.tick(1, env_at(20));
  REQUIRE(s.satiety() == Approx(100.0 - 100.0 / 32.0));

  StatusEffect stackable;
  stackable.id = "chill";
  stackable.remaining_h = 3.0;
  stackable.temp_offset_c = -0.5;
  stackable.stackable = true;
  stackable.max_stacks = 3;
  for (int i = 0; i < 5; ++i) s.add_effect(stackable);
  REQUIRE(s.effects().size() == 2);
  for (const auto& e : s.effects())
    if (e.id == "chill") REQUIRE(e.stacks == 3);
  REQUIRE(s.remove_effect("chill"));
  REQUIRE(!s.remove_effect("chill"));
  StatusEffect bad;
  bad.id = "";
  REQUIRE(s.add_effect(bad) ==
          SurvivalError::InvalidInput);
}

TEST_CASE("schedule resolve, wrap, priority, weather",
          "[schedule]") {
  DailySchedule s = deer_schedule();
  using ww::WeatherKind;
  // Night sleep wraps past midnight.
  auto night = s.resolve(23.5, WeatherKind::Clear);
  REQUIRE(night->activity == ActivityKind::Sleep);
  REQUIRE(s.resolve(2.0, WeatherKind::Clear)->activity ==
          ActivityKind::Sleep);
  REQUIRE(s.resolve(6.0, WeatherKind::Clear)->activity ==
          ActivityKind::Forage);
  REQUIRE(s.resolve(9.5, WeatherKind::Clear)->anchor ==
          "river");
  // Heavy rain / thunderstorm: outdoor -> shelter.
  auto storm = s.resolve(6.0, WeatherKind::Thunderstorm);
  REQUIRE(storm->activity == ActivityKind::Shelter);
  REQUIRE(storm->scheduled == ActivityKind::Forage);
  REQUIRE(storm->anchor == "overhang");
  REQUIRE(storm->weather_modified);
  REQUIRE(s.resolve(12.0, WeatherKind::HeavyRain)
              ->activity == ActivityKind::Shelter);
  // Snow reduces patrol to idle at home; forage continues
  // slowed. Light rain/fog only slow.
  auto snow_patrol = s.resolve(12.0, WeatherKind::Snow);
  REQUIRE(snow_patrol->activity == ActivityKind::Idle);
  REQUIRE(snow_patrol->anchor == "thicket");
  auto snow_forage = s.resolve(6.0, WeatherKind::Snow);
  REQUIRE(snow_forage->activity == ActivityKind::Forage);
  REQUIRE(snow_forage->slowed);
  REQUIRE(s.resolve(6.0, WeatherKind::LightRain)->slowed);
  REQUIRE(s.resolve(12.0, WeatherKind::Fog)->slowed);
  // Sleep is never weather-modified.
  auto storm_sleep =
      s.resolve(23.0, WeatherKind::Thunderstorm);
  REQUIRE(storm_sleep->activity == ActivityKind::Sleep);
  REQUIRE(!storm_sleep->weather_modified);
  // Priority override wins inside its window.
  REQUIRE(s.add_entry({12, 13, ActivityKind::Drink,
                       "river", 5, true}) ==
          SurvivalError::None);
  REQUIRE(s.resolve(12.5, WeatherKind::Clear)->activity ==
          ActivityKind::Drink);
  REQUIRE(s.resolve(13.5, WeatherKind::Clear)->activity ==
          ActivityKind::Patrol);
  // Invalid entries rejected; empty schedule resolves
  // to nothing rather than inventing an activity.
  DailySchedule empty;
  REQUIRE(empty.add_entry({5, 5, ActivityKind::Idle, "", 0,
                           true}) ==
          SurvivalError::InvalidInput);
  REQUIRE(!empty.resolve(6, WeatherKind::Clear).has_value());
}

TEST_CASE("schedule runner transitions, blackboard, missed",
          "[schedule]") {
  DailySchedule s = deer_schedule();
  using ww::WeatherKind;
  wf::ai::Blackboard bb;
  ScheduleRunner runner(s, MissedPolicy::CatchUpReport);
  auto ev = runner.update(4.0, WeatherKind::Clear, &bb);
  REQUIRE(ev.size() == 1);
  REQUIRE(ev[0].to == ActivityKind::Sleep);
  REQUIRE(bb.get_as<std::string>("schedule.activity") ==
          std::optional<std::string>("sleep"));
  // Normal advance into forage: one change, target set.
  ev = runner.update(6.0, WeatherKind::Clear, &bb);
  REQUIRE(ev.size() == 1);
  REQUIRE(ev[0].kind ==
          ScheduleEvent::Kind::ActivityChanged);
  REQUIRE(ev[0].from == ActivityKind::Sleep);
  REQUIRE(ev[0].to == ActivityKind::Forage);
  auto target = bb.get_as<wf::Vec3>("schedule.target");
  REQUIRE(target.has_value());
  REQUIRE(target->x == Approx(100.0));
  // Weather flip mid-activity is a transition too.
  ev = runner.update(6.5, WeatherKind::HeavyRain, &bb);
  REQUIRE(ev.size() == 1);
  REQUIRE(ev[0].to == ActivityKind::Shelter);
  REQUIRE(bb.get_as<std::string>("schedule.anchor") ==
          std::optional<std::string>("overhang"));
  // Big jump (sleep skip) 6.5 -> next day 7.0: drink,
  // patrol, evening forage, return, sleep fully skipped
  // and reported; lands on forage.
  ev = runner.update(24.0 + 7.0, WeatherKind::Clear, &bb);
  int missed = 0;
  bool saw_drink_missed = false;
  for (const auto& e : ev) {
    if (e.kind == ScheduleEvent::Kind::ActivityMissed) {
      ++missed;
      if (e.to == ActivityKind::Drink)
        saw_drink_missed = true;
    }
  }
  REQUIRE(missed >= 4);
  REQUIRE(saw_drink_missed);
  REQUIRE(runner.current()->activity ==
          ActivityKind::Forage);

  // Skip policy: same jump, no missed reports.
  ScheduleRunner skipper(s, MissedPolicy::Skip);
  skipper.update(4.0, WeatherKind::Clear);
  ev = skipper.update(24.0 + 7.0, WeatherKind::Clear);
  for (const auto& e : ev)
    REQUIRE(e.kind ==
            ScheduleEvent::Kind::ActivityChanged);
  REQUIRE(skipper.current()->activity ==
          ActivityKind::Forage);
}

TEST_CASE("world clock rates, pause, ecology boundaries",
          "[clock]") {
  WorldClock clock;  // default 12x
  auto r = clock.advance_real(300);  // 5 real minutes
  REQUIRE(r.ok());
  REQUIRE(r.game_hours == Approx(1.0));  // = 1 game hour
  REQUIRE(clock.hour_of_day() == Approx(1.0));
  // Pause freezes everything (single-player ESC).
  clock.set_paused(true);
  r = clock.advance_real(3600);
  REQUIRE(r.paused);
  REQUIRE(r.game_hours == Approx(0.0));
  REQUIRE(clock.abs_hours() == Approx(1.0));
  clock.set_paused(false);
  REQUIRE(clock.advance_real(-5).error ==
          SurvivalError::InvalidDt);

  // Ecology at half rate: 48 game hours = 1 ecology day.
  WorldClockConfig cfg;
  cfg.ecology_mult = 0.5;
  cfg.player_mult = 2.0;
  WorldClock slow(cfg, 0.0);
  int days = 0;
  r = slow.advance_game_hours(47, [&](std::int64_t) {
    ++days;
  });
  REQUIRE(r.ecology_days == 0);
  REQUIRE(r.player_hours == Approx(94.0));
  r = slow.advance_game_hours(1, [&](std::int64_t d) {
    ++days;
    REQUIRE(d == 1);
  });
  REQUIRE(r.ecology_days == 1);
  REQUIRE(days == 1);
  // hours_until wraps and respects minimum sleep.
  WorldClock evening({}, 18.0);
  REQUIRE(evening.hours_until(6.0) == Approx(12.0));
  REQUIRE(evening.hours_until(19.0, 8.0) == Approx(25.0));
}

TEST_CASE("sleep skip ecology equals day-by-day stepping",
          "[clock][ecosystem]") {
  // Reference ecosystem stepped manually 3 days.
  auto manual = wf::eco::make_grass_deer_wolf_ecosystem();
  for (int i = 0; i < 3; ++i) manual.step_day();
  // Same ecosystem advanced via a 72h clock skip.
  auto skipped = wf::eco::make_grass_deer_wolf_ecosystem();
  WorldClock clock({}, 18.0);
  SurvivalState player;
  player.tick(10, env_at(20));  // tired/hungry a bit
  const double rest_before = player.rest();
  const double satiety_before = player.satiety();
  auto adv = clock.advance_game_hours(
      72, [&](std::int64_t) { skipped.step_day(); });
  REQUIRE(adv.ecology_days == 3);
  REQUIRE(skipped.hash_state() == manual.hash_state());
  // Sleep recovery: rest up, satiety drains slower than
  // waking (0.4x), stamina full.
  auto slept = sleep_until(clock, player, 6.0, 1.0,
                           [&](std::int64_t) {
                             skipped.step_day();
                           });
  REQUIRE(slept.ok());
  REQUIRE(slept.hours_slept > 0);
  REQUIRE(player.rest() > rest_before);
  REQUIRE(player.stamina() == Approx(100.0));
  const double slept_satiety = player.satiety();
  REQUIRE(satiety_before - slept_satiety <
          slept.hours_slept * 100.0 / 16.0);
  // Paused clock refuses sleep.
  clock.set_paused(true);
  REQUIRE(!sleep_until(clock, player, 6.0, 1.0).ok());
}

TEST_CASE("survival save roundtrip and tamper rejection",
          "[survival]") {
  SurvivalConfig cfg;
  SurvivalState s(cfg, 1234);
  s.tick(5, env_at(-2));
  StatusEffect fever;
  fever.id = "fever";
  fever.remaining_h = 3.0;
  fever.temp_offset_c = 1.2;
  s.add_effect(fever);
  s.apply_damage(15, DamageSource::Fall);
  auto doc = s.to_save();
  SurvivalState restored(cfg, 999);
  REQUIRE(restored.from_save(doc) == SurvivalError::None);
  REQUIRE(restored.satiety() == Approx(s.satiety()));
  REQUIRE(restored.health() == Approx(s.health()));
  REQUIRE(restored.core_temp_c() ==
          Approx(s.core_temp_c()));
  REQUIRE(restored.has_effect("fever"));
  // Re-serialization byte-identical through the envelope.
  std::string packed1 = ww::pack_save(1, doc);
  auto unpacked = ww::unpack_save(packed1);
  REQUIRE(unpacked.ok());
  SurvivalState again(cfg, 1);
  REQUIRE(again.from_save(unpacked.doc) ==
          SurvivalError::None);
  REQUIRE(ww::pack_save(1, again.to_save()) == packed1);
  // Tampered envelope rejected by CRC.
  std::string tampered = packed1;
  tampered[tampered.size() / 2] ^= 0x01;
  REQUIRE(!ww::unpack_save(tampered).ok());
  // Bad document: transactional, live state untouched.
  ww::SaveObject bad;
  bad["version"] = ww::SaveValue(std::int64_t{99});
  const double hp = restored.health();
  REQUIRE(restored.from_save(ww::SaveValue(bad)) ==
          SurvivalError::BadSaveData);
  REQUIRE(restored.health() == Approx(hp));
  // Out-of-range values rejected too.
  auto doc2 = s.to_save();
  (*doc2.as_object())["health"] = ww::SaveValue(500.0);
  REQUIRE(restored.from_save(doc2) ==
          SurvivalError::BadSaveData);
  REQUIRE(restored.health() == Approx(hp));
}
