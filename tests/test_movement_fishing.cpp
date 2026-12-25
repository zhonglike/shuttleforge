// Movement modes (swim/climb/glide) + fishing data-layer
// tests (2026-12-25). CPU data layer only: no animation,
// no scene wiring, feel NOT_VERIFIED, real GPU
// NOT_VERIFIED (unchanged).
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "weftforge/framework/fishing.h"
#include "weftforge/framework/movement_modes.h"

using Catch::Approx;
using namespace wf::movement;
namespace fi = wf::fishing;
namespace gp = wf::gameplay;

namespace {
bool has_event(const std::vector<SwimEvent>& v, SwimEvent e) {
  for (auto x : v)
    if (x == e) return true;
  return false;
}
template <typename E>
int count_event(const std::vector<E>& v, E e) {
  int n = 0;
  for (auto x : v)
    if (x == e) ++n;
  return n;
}

// Drive a session to Biting; returns false on timeout.
bool drive_to_bite(fi::FishingSession& s,
                   std::vector<fi::FishEvent>& events) {
  for (int i = 0; i < 4000; ++i) {
    if (s.state() == fi::BobberState::Biting) return true;
    if (s.state() == fi::BobberState::Done) return false;
    REQUIRE(s.step(0.05, 0.0, 0.5, &events) == fi::FishError::None);
  }
  return false;
}
}  // namespace

TEST_CASE("swim buoyancy equilibrium and mode hysteresis",
          "[movement][swim]") {
  Swimmer swimmer;
  SwimEnvironment env;
  env.water_surface_y = 0.0f;
  env.bed_y = -5.0f;
  swimmer.mutable_state().position = {0.0f, -0.5f, 0.0f};
  SwimInput tread;
  tread.stroke = Stroke::Tread;
  std::vector<SwimEvent> events;
  for (int i = 0; i < 900; ++i)
    REQUIRE(swimmer.step(1.0f / 60.0f, tread, env, &events) ==
            MoveError::None);
  const auto& st = swimmer.state();
  REQUIRE(st.mode == SwimMode::Swimming);
  // Equilibrium feet = surface - density*height = -1.656.
  REQUIRE(std::fabs(st.position.y - (-1.656f)) < 0.05f);
  REQUIRE(!st.head_submerged);
  REQUIRE(st.oxygen == Approx(100.0f));
  REQUIRE(has_event(events, SwimEvent::StartedSwimming));

  // Hysteresis: depth 1.0 keeps swimming, 0.9 exits.
  env.bed_y = -1.0f;
  REQUIRE(swimmer.step(0.016f, tread, env) == MoveError::None);
  REQUIRE(swimmer.state().mode == SwimMode::Swimming);
  env.bed_y = -0.9f;
  events.clear();
  REQUIRE(swimmer.step(0.016f, tread, env, &events) ==
          MoveError::None);
  REQUIRE(swimmer.state().mode == SwimMode::Wading);
  REQUIRE(has_event(events, SwimEvent::StoppedSwimming));
  env.bed_y = -0.1f;
  REQUIRE(swimmer.step(0.016f, tread, env) == MoveError::None);
  REQUIRE(swimmer.state().mode == SwimMode::Dry);

  // Named rejects.
  REQUIRE(swimmer.step(0.0f, tread, env) == MoveError::InvalidDt);
  SwimInput bad;
  bad.dive = 2.0f;
  REQUIRE(swimmer.step(0.016f, bad, env) ==
          MoveError::InvalidInput);
}

TEST_CASE("swim strokes, current, stamina and oxygen",
          "[movement][swim]") {
  SwimEnvironment env;
  env.water_surface_y = 0.0f;
  env.bed_y = -5.0f;

  // Freestyle reaches stroke speed and drains stamina.
  Swimmer fast;
  fast.mutable_state().position = {0.0f, -1.656f, 0.0f};
  SwimInput free_in;
  free_in.move_dir = {0.0f, 0.0f, 1.0f};
  free_in.stroke = Stroke::Freestyle;
  for (int i = 0; i < 360; ++i)
    REQUIRE(fast.step(1.0f / 60.0f, free_in, env) ==
            MoveError::None);
  REQUIRE(fast.state().velocity.z > 2.0f);
  REQUIRE(fast.state().velocity.z < 2.35f);
  REQUIRE(fast.state().stamina < 70.0f);
  REQUIRE(fast.state().position.z > 8.0f);

  // Current carries a treading swimmer.
  Swimmer drifting;
  drifting.mutable_state().position = {0.0f, -1.656f, 0.0f};
  SwimEnvironment river = env;
  river.flow_velocity = {0.0f, 0.0f, 1.0f};
  SwimInput tread;
  tread.stroke = Stroke::Tread;
  for (int i = 0; i < 360; ++i)
    REQUIRE(drifting.step(1.0f / 60.0f, tread, river) ==
            MoveError::None);
  REQUIRE(drifting.state().velocity.z > 0.9f);

  // Exhaustion forces tread and reports once.
  Swimmer tired;
  tired.mutable_state().position = {0.0f, -1.656f, 0.0f};
  tired.mutable_state().stamina = 1.0f;
  std::vector<SwimEvent> events;
  for (int i = 0; i < 360; ++i)
    REQUIRE(tired.step(1.0f / 60.0f, free_in, env, &events) ==
            MoveError::None);
  REQUIRE(count_event(events, SwimEvent::StaminaEmpty) == 1);
  REQUIRE(tired.state().velocity.z < 1.0f);

  // Diving submerges the head; oxygen empties, then
  // suffocation damage ticks once per second.
  Swimmer diver;
  diver.mutable_state().position = {0.0f, -1.656f, 0.0f};
  diver.mutable_state().oxygen = 10.0f;
  SwimInput dive;
  dive.stroke = Stroke::Tread;
  dive.dive = 1.0f;
  events.clear();
  // Oxygen refills briefly while the head is still above
  // the surface, so empty lands around t=10 s; 18 s of
  // diving leaves several suffocation ticks.
  for (int i = 0; i < 60 * 18; ++i)
    REQUIRE(diver.step(1.0f / 60.0f, dive, env, &events) ==
            MoveError::None);
  REQUIRE(diver.state().head_submerged);
  REQUIRE(diver.state().mode == SwimMode::Diving);
  REQUIRE(count_event(events, SwimEvent::HeadSubmerged) == 1);
  REQUIRE(count_event(events, SwimEvent::OxygenEmpty) == 1);
  const int damage =
      count_event(events, SwimEvent::SuffocationDamage);
  REQUIRE(damage >= 5);
  REQUIRE(damage <= 9);
  // Rising restores oxygen and clears the empty latch.
  SwimInput rise;
  rise.stroke = Stroke::Tread;
  rise.dive = -1.0f;
  for (int i = 0; i < 60 * 6; ++i)
    REQUIRE(diver.step(1.0f / 60.0f, rise, env, &events) ==
            MoveError::None);
  REQUIRE(!diver.state().head_submerged);
  REQUIRE(diver.state().oxygen > 50.0f);

  // Shore exit judgement.
  Swimmer shore;
  REQUIRE(shore.can_exit_to_shore(0.5f, 0.3f) ==
          Swimmer::ShoreExit::Ok);
  REQUIRE(shore.can_exit_to_shore(1.4f, 0.3f) ==
          Swimmer::ShoreExit::LedgeTooHigh);
  REQUIRE(shore.can_exit_to_shore(0.5f, 1.5f) ==
          Swimmer::ShoreExit::GapTooWide);
  shore.mutable_state().stamina = 2.0f;
  REQUIRE(shore.can_exit_to_shore(0.5f, 0.3f) ==
          Swimmer::ShoreExit::TooExhausted);
}

TEST_CASE("climb attach rules, stamina, mantle and slip",
          "[movement][climb]") {
  Climber climber;
  ClimbSurface rock;
  rock.normal = {0.0f, 0.0f, 1.0f};
  rock.material = "rock";
  rock.width_m = 4.0f;
  rock.height_m = 6.0f;
  std::vector<ClimbEvent> events;
  REQUIRE(climber.attach(rock, {0.0f, 0.0f, -1.0f}, 2.0f, 0.5f,
                         &events) == MoveError::None);
  REQUIRE(climber.state().attached);

  // Five seconds straight up at 0.8 m/s.
  for (int i = 0; i < 300; ++i)
    REQUIRE(climber.step(1.0f / 60.0f, 0.0f, 1.0f, 0.8f) ==
            MoveError::None);
  REQUIRE(climber.state().v == Approx(4.5f).margin(0.05));
  // Drain (2 + 4) * 5 s = 30.
  REQUIRE(climber.state().stamina == Approx(70.0f).margin(1.0));

  // Lateral bound clamps and reports.
  climber.mutable_state().u = 3.95f;
  events.clear();
  for (int i = 0; i < 60; ++i)
    REQUIRE(climber.step(1.0f / 60.0f, 1.0f, 0.0f, 0.8f,
                         &events) == MoveError::None);
  REQUIRE(climber.state().u == Approx(4.0f));
  REQUIRE(count_event(events, ClimbEvent::HitBound) >= 1);

  // Mantle over the top with a walkable ledge.
  climber.mutable_state().v = 5.6f;
  events.clear();
  REQUIRE(climber.step(0.016f, 0.0f, 1.0f, 0.8f, &events) ==
          MoveError::None);
  REQUIRE(!climber.state().attached);
  REQUIRE(count_event(events, ClimbEvent::MantledTop) == 1);

  // Same spot, ledge too deep: stays attached at the top.
  Climber stuck;
  REQUIRE(stuck.attach(rock, {0.0f, 0.0f, -1.0f}, 2.0f, 5.6f) ==
          MoveError::None);
  events.clear();
  for (int i = 0; i < 120; ++i)
    REQUIRE(stuck.step(1.0f / 60.0f, 0.0f, 1.0f, 2.5f, &events) ==
            MoveError::None);
  REQUIRE(stuck.state().attached);
  REQUIRE(stuck.state().v == Approx(6.0f));

  // Rejects: ice material, wrong facing, designer tag off.
  Climber other;
  ClimbSurface ice = rock;
  ice.material = "ice";
  REQUIRE(other.attach(ice, {0.0f, 0.0f, -1.0f}, 0.0f, 0.0f) ==
          MoveError::SurfaceNotClimbable);
  REQUIRE(other.attach(rock, {0.0f, 0.0f, 1.0f}, 0.0f, 0.0f) ==
          MoveError::BadFacing);
  ClimbSurface tagged_off = rock;
  tagged_off.climbable = false;
  REQUIRE(other.attach(tagged_off, {0.0f, 0.0f, -1.0f}, 0.0f,
                       0.0f) == MoveError::SurfaceNotClimbable);

  // Wet rock drains fast; exhaustion slips.
  Climber wet;
  ClimbSurface soaked = rock;
  soaked.wetness = 1.0f;
  REQUIRE(wet.attach(soaked, {0.0f, 0.0f, -1.0f}, 2.0f, 3.0f) ==
          MoveError::None);
  wet.mutable_state().stamina = 3.0f;
  events.clear();
  for (int i = 0; i < 120 && wet.state().attached; ++i)
    REQUIRE(wet.step(1.0f / 60.0f, 0.0f, 1.0f, 0.8f, &events) ==
            MoveError::None);
  REQUIRE(!wet.state().attached);
  REQUIRE(count_event(events, ClimbEvent::Slipped) == 1);
  REQUIRE(wet.state().stamina == 0.0f);

  // Climbing down to the base auto-detaches.
  Climber down;
  REQUIRE(down.attach(rock, {0.0f, 0.0f, -1.0f}, 2.0f, 0.2f) ==
          MoveError::None);
  events.clear();
  for (int i = 0; i < 120 && down.state().attached; ++i)
    REQUIRE(down.step(1.0f / 60.0f, 0.0f, -1.0f, 0.8f,
                      &events) == MoveError::None);
  REQUIRE(count_event(events, ClimbEvent::ReachedBottom) == 1);
}

TEST_CASE("glide deploy rules, polar ratio, stall, landing",
          "[movement][glide]") {
  Glider glider;
  REQUIRE(glider.deploy(false, 50.0f, 5.0f, 8.0f) ==
          MoveError::NotAirborne);
  REQUIRE(glider.deploy(true, 1.0f, 0.5f, 8.0f) ==
          MoveError::TooLow);
  glider.mutable_state().stamina = 0.0f;
  REQUIRE(glider.deploy(true, 50.0f, 5.0f, 8.0f) ==
          MoveError::NoStamina);
  glider.mutable_state().stamina = 100.0f;

  // Steady glide at trim: distance/height ~ polar ratio.
  glider.mutable_state().position = {0.0f, 100.0f, 0.0f};
  std::vector<GlideEvent> events;
  REQUIRE(glider.deploy(true, 100.0f, 3.0f, 11.0f, &events) ==
          MoveError::None);
  REQUIRE(glider.deploy(true, 100.0f, 3.0f, 11.0f) ==
          MoveError::AlreadyDeployed);
  GlideInput level;
  float start_z = glider.state().position.z;
  // 40 m of descent: inside the stamina budget (drain
  // 3/s would collapse the wing around 46 m of descent).
  for (int i = 0; i < 60 * 60 && glider.state().position.y > 60.0f;
       ++i)
    REQUIRE(glider.step(1.0f / 60.0f, level, 0.0f, &events) ==
            MoveError::None);
  REQUIRE(glider.state().deployed);
  const float travelled = glider.state().position.z - start_z;
  const float ratio = travelled / 40.0f;
  REQUIRE(ratio > 7.4f);
  REQUIRE(ratio < 8.3f);
  REQUIRE(glider.current_sink_ms() == Approx(11.0f / 8.0f).margin(0.05));

  // Banking turns and bleeds speed.
  Glider turning;
  turning.mutable_state().position = {0.0f, 100.0f, 0.0f};
  REQUIRE(turning.deploy(true, 100.0f, 3.0f, 11.0f) ==
          MoveError::None);
  GlideInput bank;
  bank.bank = 1.0f;
  for (int i = 0; i < 120; ++i)
    REQUIRE(turning.step(1.0f / 60.0f, bank, 0.0f) ==
            MoveError::None);
  REQUIRE(turning.state().heading_rad > 1.0f);
  REQUIRE(turning.state().speed_ms < 11.0f);

  // Sustained climb input stalls; sink jumps.
  Glider stalling;
  stalling.mutable_state().position = {0.0f, 100.0f, 0.0f};
  REQUIRE(stalling.deploy(true, 100.0f, 3.0f, 11.0f) ==
          MoveError::None);
  GlideInput climb;
  climb.pitch = -1.0f;
  events.clear();
  for (int i = 0; i < 240 && !stalling.state().stalled; ++i)
    REQUIRE(stalling.step(1.0f / 60.0f, climb, 0.0f, &events) ==
            MoveError::None);
  REQUIRE(stalling.state().stalled);
  REQUIRE(count_event(events, GlideEvent::Stalled) == 1);
  REQUIRE(stalling.current_sink_ms() > 4.0f);

  // Landing judgement + safe arrival event.
  REQUIRE(Glider::judge_landing(1.4f, 10.9f) ==
          LandingQuality::Safe);
  REQUIRE(Glider::judge_landing(4.0f, 12.0f) ==
          LandingQuality::Hard);
  REQUIRE(Glider::judge_landing(7.0f, 10.0f) ==
          LandingQuality::Crash);
  Glider landing;
  landing.mutable_state().position = {0.0f, 3.0f, 0.0f};
  REQUIRE(landing.deploy(true, 3.0f, 3.0f, 11.0f) ==
          MoveError::None);
  events.clear();
  for (int i = 0; i < 600 && landing.state().deployed; ++i)
    REQUIRE(landing.step(1.0f / 60.0f, level, 0.0f, &events) ==
            MoveError::None);
  REQUIRE(count_event(events, GlideEvent::LandedSafe) == 1);
  REQUIRE(landing.state().position.y == 0.0f);

  // Stamina exhaustion collapses the wing.
  Glider tired;
  tired.mutable_state().position = {0.0f, 100.0f, 0.0f};
  REQUIRE(tired.deploy(true, 100.0f, 3.0f, 11.0f) ==
          MoveError::None);
  tired.mutable_state().stamina = 1.0f;
  events.clear();
  for (int i = 0; i < 120 && tired.state().deployed; ++i)
    REQUIRE(tired.step(1.0f / 60.0f, level, 0.0f, &events) ==
            MoveError::None);
  REQUIRE(count_event(events, GlideEvent::Collapsed) == 1);
}

TEST_CASE("fishing cast ballistics and species weights",
          "[fishing]") {
  fi::CastResult weak, strong;
  REQUIRE(fi::cast_lure({0.0f, 2.0f, 0.0f}, 0.0f, 0.6f, 0.3f,
                        0.0f, &weak) == fi::FishError::None);
  REQUIRE(fi::cast_lure({0.0f, 2.0f, 0.0f}, 0.0f, 0.6f, 1.0f,
                        0.0f, &strong) == fi::FishError::None);
  REQUIRE(strong.distance_m > weak.distance_m);
  REQUIRE(strong.landing.y == 0.0f);
  REQUIRE(strong.landing.z == Approx(strong.distance_m));
  REQUIRE(strong.flight_time_s > 1.0f);
  // Yaw rotates the landing point.
  fi::CastResult east;
  REQUIRE(fi::cast_lure({0.0f, 2.0f, 0.0f}, 1.5708f, 0.6f, 1.0f,
                        0.0f, &east) == fi::FishError::None);
  REQUIRE(east.landing.x > strong.distance_m * 0.99f);
  REQUIRE(std::fabs(east.landing.z) < 0.1f);
  // Named rejects.
  REQUIRE(fi::cast_lure({0.0f, 2.0f, 0.0f}, 0.0f, 0.6f, 1.5f,
                        0.0f, &weak) == fi::FishError::InvalidInput);
  REQUIRE(fi::cast_lure({0.0f, -1.0f, 0.0f}, 0.0f, 0.6f, 0.5f,
                        0.0f, &weak) == fi::FishError::InvalidInput);

  fi::SpeciesTable table;
  REQUIRE(fi::define_default_species(table) == fi::FishError::None);
  REQUIRE(fi::define_default_species(table) ==
          fi::FishError::DuplicateSpecies);

  // Distribution: dawn lake, overcast, lure -> bass heavy.
  fi::FishingEnvironment dawn;
  dawn.water = fi::WaterBody::Lake;
  dawn.hour = 7.0f;
  dawn.weather = wf::world::WeatherKind::Overcast;
  dawn.bait_id = "lure";
  std::map<std::string, int> counts;
  std::uint64_t rng = 12345;
  for (int i = 0; i < 20000; ++i) {
    const fi::FishSpecies* s = table.pick(dawn, rng);
    REQUIRE(s != nullptr);
    counts[s->id]++;
  }
  // Weights: crucian 10, bass 4*1.6*2.5=16, catfish 2*0.05=0.1
  REQUIRE(counts["largemouth_bass"] > 11000);
  REQUIRE(counts["largemouth_bass"] < 13500);
  REQUIRE(counts["crucian_carp"] > 6500);
  REQUIRE(counts["crucian_carp"] < 9000);
  REQUIRE(counts["catfish"] < 300);
  REQUIRE(counts["mackerel"] == 0);

  // Night river with worm: crucian dominates, catfish live.
  fi::FishingEnvironment night;
  night.water = fi::WaterBody::River;
  night.hour = 23.0f;
  night.bait_id = "worm";
  counts.clear();
  rng = 999;
  for (int i = 0; i < 20000; ++i)
    counts[table.pick(night, rng)->id]++;
  REQUIRE(counts["crucian_carp"] > 15000);
  REQUIRE(counts["catfish"] > 2000);
  REQUIRE(counts["largemouth_bass"] < 400);

  // Habitat hard filter + empty table.
  fi::SpeciesTable pond_only;
  fi::FishSpecies only;
  only.id = "pond_fish";
  only.item_id = "fish_pond";
  only.habitats = {fi::WaterBody::Pond};
  REQUIRE(pond_only.define(only) == fi::FishError::None);
  fi::FishingEnvironment sea;
  sea.water = fi::WaterBody::Sea;
  std::uint64_t r2 = 7;
  REQUIRE(pond_only.pick(sea, r2) == nullptr);
  fi::FishingSession nowhere(pond_only);
  REQUIRE(nowhere.cast(sea, 42, 10.0f) ==
          fi::FishError::NoSpeciesHere);
}

TEST_CASE("fishing session: bite timing, fight, catch, grant",
          "[fishing]") {
  fi::SpeciesTable table;
  REQUIRE(fi::define_default_species(table) == fi::FishError::None);
  fi::FishingEnvironment pond;
  pond.water = fi::WaterBody::Pond;  // crucian only
  pond.hour = 9.0f;
  pond.bait_id = "worm";

  auto run_session = [&](std::uint64_t seed) {
    fi::FishingSession s(table);
    std::vector<fi::FishEvent> events;
    REQUIRE(s.cast(pond, seed, 12.0f, &events) ==
            fi::FishError::None);
    REQUIRE(drive_to_bite(s, events));
    // Nibble precedes the bite.
    int nibble_idx = -1, bite_idx = -1;
    for (int i = 0; i < static_cast<int>(events.size()); ++i) {
      if (events[i] == fi::FishEvent::Nibble) nibble_idx = i;
      if (events[i] == fi::FishEvent::BiteStarted) bite_idx = i;
    }
    REQUIRE(nibble_idx >= 0);
    REQUIRE(bite_idx > nibble_idx);
    // Strike at window centre: crucian window =
    // 1.2*(1-0.55*0.4)=0.936, centre ~0.468 s.
    for (int i = 0; i < 9; ++i)
      REQUIRE(s.step(0.05, 0.0, 0.5, &events) ==
              fi::FishError::None);
    REQUIRE(s.strike(&events) == fi::FishError::None);
    REQUIRE(s.state() == fi::BobberState::Fighting);
    for (int i = 0; i < 4000 && s.state() != fi::BobberState::Done;
         ++i)
      REQUIRE(s.step(0.05, 0.8, 0.45, &events) ==
              fi::FishError::None);
    return s;
  };

  fi::FishingSession caught = run_session(20261225ULL);
  REQUIRE(caught.outcome() == fi::FishOutcome::Caught);
  REQUIRE(caught.catch_record().has_value());
  REQUIRE(caught.catch_record()->species_id == "crucian_carp");
  REQUIRE(caught.catch_record()->weight_kg >= 0.1);
  REQUIRE(caught.catch_record()->weight_kg <= 0.8);
  REQUIRE(caught.catch_record()->strike ==
          fi::StrikeQuality::Perfect);

  // Determinism: same seed + inputs, identical catch.
  fi::FishingSession again = run_session(20261225ULL);
  REQUIRE(again.outcome() == caught.outcome());
  REQUIRE(again.catch_record()->weight_kg ==
          caught.catch_record()->weight_kg);
  REQUIRE(again.catch_record()->size_percentile ==
          caught.catch_record()->size_percentile);

  // Grant into inventory with freshness/quality metadata.
  gp::ItemRegistry items;
  gp::ItemDef def;
  def.id = "fish_crucian";
  def.name_key = "item.fish_crucian";
  def.max_stack = 20;
  def.weight_kg = 0.5;
  def.freshness_half_life_hours = 12.0;
  REQUIRE(items.define(def) == gp::GameplayError::None);
  gp::Inventory inv(items, gp::InventoryConfig{});
  REQUIRE(caught.grant_catch(inv, 100.0) ==
          gp::GameplayError::None);
  REQUIRE(inv.count_of("fish_crucian") == 1);
  bool found = false;
  for (std::size_t i = 0; i < inv.slot_count(); ++i) {
    if (inv.slot(i)) {
      found = true;
      REQUIRE(inv.slot(i)->freshness == 1.0);
      REQUIRE(inv.slot(i)->quality ==
              Approx(caught.catch_record()->size_percentile));
      REQUIRE(inv.slot(i)->created_game_hours == 100.0);
    }
  }
  REQUIRE(found);
}

TEST_CASE("fishing failures: spook, miss, break, slack escape",
          "[fishing]") {
  fi::SpeciesTable table;
  REQUIRE(fi::define_default_species(table) == fi::FishError::None);
  fi::FishingEnvironment pond;
  pond.water = fi::WaterBody::Pond;
  pond.hour = 9.0f;

  // Striking during the wait spooks the fish.
  fi::FishingSession spooked(table);
  REQUIRE(spooked.cast(pond, 5, 10.0f) == fi::FishError::None);
  REQUIRE(spooked.strike() == fi::FishError::None);
  REQUIRE(spooked.outcome() == fi::FishOutcome::Spooked);
  REQUIRE(spooked.strike() == fi::FishError::BadState);

  // Ignoring the window misses.
  fi::FishingSession missed(table);
  std::vector<fi::FishEvent> events;
  REQUIRE(missed.cast(pond, 6, 10.0f, &events) ==
          fi::FishError::None);
  REQUIRE(drive_to_bite(missed, events));
  for (int i = 0; i < 100 && missed.state() != fi::BobberState::Done;
       ++i)
    REQUIRE(missed.step(0.05, 0.0, 0.5, &events) ==
            fi::FishError::None);
  REQUIRE(missed.outcome() == fi::FishOutcome::Missed);

  // Custom strong fish + max drag + hard reel = broken line.
  fi::SpeciesTable strong_table;
  fi::FishSpecies brute;
  brute.id = "brute";
  brute.item_id = "fish_brute";
  brute.habitats = {fi::WaterBody::Lake};
  brute.strength = 3.0;
  brute.min_weight_kg = 5.0;
  brute.max_weight_kg = 20.0;
  REQUIRE(strong_table.define(brute) == fi::FishError::None);
  fi::FishingEnvironment lake;
  lake.water = fi::WaterBody::Lake;
  fi::FishingSession broken(strong_table);
  events.clear();
  REQUIRE(broken.cast(lake, 77, 15.0f, &events) ==
          fi::FishError::None);
  REQUIRE(drive_to_bite(broken, events));
  REQUIRE(broken.strike(&events) == fi::FishError::None);
  for (int i = 0; i < 2000 && broken.state() != fi::BobberState::Done;
       ++i)
    REQUIRE(broken.step(0.05, 1.0, 1.0, &events) ==
            fi::FishError::None);
  REQUIRE(broken.outcome() == fi::FishOutcome::LineBroken);
  REQUIRE(count_event(events, fi::FishEvent::LineBroken) == 1);

  // Poor strike + slack line: hook falls out.
  fi::FishingSession slack(table);
  events.clear();
  REQUIRE(slack.cast(pond, 8, 10.0f, &events) ==
          fi::FishError::None);
  REQUIRE(drive_to_bite(slack, events));
  REQUIRE(slack.strike(&events) == fi::FishError::None);  // edge
  for (int i = 0; i < 400 && slack.state() != fi::BobberState::Done;
       ++i)
    REQUIRE(slack.step(0.05, 0.0, 0.0, &events) ==
            fi::FishError::None);
  REQUIRE(slack.outcome() == fi::FishOutcome::Escaped);

  // Same strong fish, patient drag management lands it or
  // at least does not break the line quickly: reel only
  // between bursts (tension-aware policy).
  fi::FishingSession patient(strong_table);
  events.clear();
  REQUIRE(patient.cast(lake, 77, 15.0f, &events) ==
          fi::FishError::None);
  REQUIRE(drive_to_bite(patient, events));
  for (int i = 0; i < 6; ++i)
    REQUIRE(patient.step(0.05, 0.0, 0.5, &events) ==
            fi::FishError::None);
  REQUIRE(patient.strike(&events) == fi::FishError::None);
  for (int i = 0; i < 8000 && patient.state() != fi::BobberState::Done;
       ++i) {
    const double reel = patient.tension() > 18.0 ? 0.0 : 0.85;
    const double drag = patient.tension() > 18.0 ? 0.35 : 0.55;
    REQUIRE(patient.step(0.05, reel, drag, &events) ==
            fi::FishError::None);
  }
  REQUIRE(patient.outcome() != fi::FishOutcome::LineBroken);
  REQUIRE(patient.outcome() == fi::FishOutcome::Caught);
  REQUIRE(patient.catch_record()->weight_kg >= 5.0);
  REQUIRE(patient.catch_record()->weight_kg <= 20.0);
}
