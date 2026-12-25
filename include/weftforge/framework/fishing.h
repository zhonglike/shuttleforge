#pragma once

// Shuttleforge fishing data layer (2026-12-25): cast
// ballistics, bobber state machine, species table with
// habitat/time/weather/bait weights, line-tension fight,
// catch -> gameplay inventory. Clean-room generic
// mechanics; deterministic from an explicit seed (no
// hidden rand/time). Species numbers are game tuning,
// not ichthyology. No animation, rendering, input device
// or scene wiring; feel is NOT_VERIFIED.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "weftforge/core/math.h"
#include "weftforge/framework/gameplay_data.h"
#include "weftforge/world/weather.h"

namespace wf::fishing {

enum class FishError : std::uint8_t {
  None,
  InvalidDt,
  InvalidInput,
  InvalidSpecies,
  DuplicateSpecies,
  NoSpeciesHere,   // table filters to empty in this env
  BadState,        // action not valid in current bobber state
  UnknownItem,     // catch item_id not in registry
};

inline const char* to_string(FishError e) {
  switch (e) {
    case FishError::None: return "None";
    case FishError::InvalidDt: return "InvalidDt";
    case FishError::InvalidInput: return "InvalidInput";
    case FishError::InvalidSpecies: return "InvalidSpecies";
    case FishError::DuplicateSpecies: return "DuplicateSpecies";
    case FishError::NoSpeciesHere: return "NoSpeciesHere";
    case FishError::BadState: return "BadState";
    case FishError::UnknownItem: return "UnknownItem";
  }
  return "?";
}

namespace detail {
inline std::uint64_t splitmix64(std::uint64_t& s) {
  std::uint64_t z = (s += 0x9e3779b97f4a7c15ULL);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// Uniform double in [0,1).
inline double unit(std::uint64_t& s) {
  return static_cast<double>(splitmix64(s) >> 11) *
         (1.0 / 9007199254740992.0);
}
inline double range(std::uint64_t& s, double lo, double hi) {
  return lo + (hi - lo) * unit(s);
}
}  // namespace detail

// ---- Cast ballistics --------------------------------------------------

struct CastResult {
  Vec3 landing{};        // at water surface height
  float flight_time_s = 0.0f;
  float distance_m = 0.0f;
};

// Analytic projectile to the water plane. yaw 0 = +z,
// pitch above horizontal. power scales launch speed
// between min/max. Named rejects for nonsense input and
// for casts that never reach the surface plane (thrown
// from below it, or straight down into the bank).
inline FishError cast_lure(Vec3 origin, float yaw_rad,
                           float pitch_rad, float power01,
                           float water_surface_y,
                           CastResult* out,
                           float min_speed_ms = 6.0f,
                           float max_speed_ms = 22.0f,
                           float gravity = 9.81f) {
  if (!out || !std::isfinite(yaw_rad) ||
      !std::isfinite(pitch_rad) || !std::isfinite(power01) ||
      power01 < 0.0f || power01 > 1.0f ||
      pitch_rad <= -1.4f || pitch_rad >= 1.5f ||
      !(min_speed_ms > 0.0f) || !(max_speed_ms >= min_speed_ms) ||
      !(gravity > 0.0f))
    return FishError::InvalidInput;
  const float speed =
      min_speed_ms + (max_speed_ms - min_speed_ms) * power01;
  const float vy = speed * std::sin(pitch_rad);
  const float vh = speed * std::cos(pitch_rad);
  const float dy = origin.y - water_surface_y;
  if (dy < 0.0f) return FishError::InvalidInput;
  // Solve dy + vy t - g/2 t^2 = 0 for the descending root.
  const float disc = vy * vy + 2.0f * gravity * dy;
  const float t = (vy + std::sqrt(disc)) / gravity;
  if (!(t > 0.0f)) return FishError::InvalidInput;
  const float dist = vh * t;
  out->landing = {origin.x + std::sin(yaw_rad) * dist,
                  water_surface_y,
                  origin.z + std::cos(yaw_rad) * dist};
  out->flight_time_s = t;
  out->distance_m = dist;
  return FishError::None;
}

// ---- Species table ----------------------------------------------------

enum class WaterBody : std::uint8_t { River, Lake, Pond, Sea };

struct FishSpecies {
  std::string id;
  std::string item_id;  // gameplay item granted on catch
  std::set<WaterBody> habitats;
  double base_weight = 1.0;      // relative abundance
  // Active hours [start,end) in game time; wraps midnight
  // when start > end. Equal start/end = always active.
  float active_start_h = 0.0f;
  float active_end_h = 0.0f;
  // Multipliers; missing entries mean 1.0. A 0.0 entry
  // hard-excludes the species in that condition.
  std::map<world::WeatherKind, double> weather_mult;
  std::map<std::string, double> bait_mult;
  double min_weight_kg = 0.1;
  double max_weight_kg = 1.0;
  double strength = 1.0;    // fight force scale, ~0.3..3
  double wariness = 0.5;    // 0 bold .. 1 shy (bite window)

  FishError validate() const {
    if (id.empty() || item_id.empty() || habitats.empty() ||
        !(base_weight > 0.0) || !(min_weight_kg > 0.0) ||
        !(max_weight_kg >= min_weight_kg) || !(strength > 0.0) ||
        wariness < 0.0 || wariness > 1.0 ||
        active_start_h < 0.0f || active_start_h >= 24.0f ||
        active_end_h < 0.0f || active_end_h >= 24.0f)
      return FishError::InvalidSpecies;
    for (const auto& [k, v] : weather_mult)
      if (!(v >= 0.0) || !std::isfinite(v))
        return FishError::InvalidSpecies;
    for (const auto& [k, v] : bait_mult)
      if (k.empty() || !(v >= 0.0) || !std::isfinite(v))
        return FishError::InvalidSpecies;
    return FishError::None;
  }
  bool active_at(float hour) const {
    if (active_start_h == active_end_h) return true;
    if (active_start_h < active_end_h)
      return hour >= active_start_h && hour < active_end_h;
    return hour >= active_start_h || hour < active_end_h;
  }
};

struct FishingEnvironment {
  WaterBody water = WaterBody::Lake;
  float hour = 12.0f;  // game time 0..24
  world::WeatherKind weather = world::WeatherKind::Clear;
  std::string bait_id;  // empty = bare hook
  // Water quality / spot richness 0..2, scales bite rate
  // only, not species mix.
  double spot_quality = 1.0;
};

class SpeciesTable {
 public:
  FishError define(FishSpecies species) {
    if (FishError e = species.validate(); e != FishError::None)
      return e;
    if (species_.count(species.id))
      return FishError::DuplicateSpecies;
    species_.emplace(species.id, std::move(species));
    return FishError::None;
  }
  const FishSpecies* find(const std::string& id) const {
    auto it = species_.find(id);
    return it == species_.end() ? nullptr : &it->second;
  }
  std::size_t size() const { return species_.size(); }

  // Effective weight of one species in an environment;
  // 0 means impossible here/now. Off-hours fish are rare,
  // not impossible (x0.05), unless weather/bait zero them.
  static double effective_weight(const FishSpecies& s,
                                 const FishingEnvironment& env) {
    if (s.habitats.count(env.water) == 0) return 0.0;
    double w = s.base_weight;
    if (!s.active_at(env.hour)) w *= 0.05;
    auto wit = s.weather_mult.find(env.weather);
    if (wit != s.weather_mult.end()) w *= wit->second;
    if (!env.bait_id.empty()) {
      auto bit = s.bait_mult.find(env.bait_id);
      if (bit != s.bait_mult.end()) w *= bit->second;
    }
    return w;
  }

  // Weighted pick; rng state advances deterministically.
  const FishSpecies* pick(const FishingEnvironment& env,
                          std::uint64_t& rng) const {
    double total = 0.0;
    for (const auto& [id, s] : species_)
      total += effective_weight(s, env);
    if (!(total > 0.0)) return nullptr;
    double roll = detail::unit(rng) * total;
    for (const auto& [id, s] : species_) {
      roll -= effective_weight(s, env);
      if (roll < 0.0) return &s;
    }
    // Floating-point tail: last positive-weight species.
    for (auto it = species_.rbegin(); it != species_.rend(); ++it)
      if (effective_weight(it->second, env) > 0.0)
        return &it->second;
    return nullptr;
  }

 private:
  std::map<std::string, FishSpecies> species_;  // id order
};

// A small default freshwater/sea set so games have
// something to tune from. Numbers are placeholders.
inline FishError define_default_species(SpeciesTable& table) {
  auto add = [&](FishSpecies s) { return table.define(std::move(s)); };
  FishSpecies crucian;
  crucian.id = "crucian_carp";
  crucian.item_id = "fish_crucian";
  crucian.habitats = {WaterBody::Pond, WaterBody::Lake,
                      WaterBody::River};
  crucian.base_weight = 10.0;
  crucian.min_weight_kg = 0.1;
  crucian.max_weight_kg = 0.8;
  crucian.strength = 0.5;
  crucian.wariness = 0.4;
  crucian.bait_mult = {{"worm", 2.0}, {"dough", 1.5}};
  if (FishError e = add(crucian); e != FishError::None) return e;

  FishSpecies bass;
  bass.id = "largemouth_bass";
  bass.item_id = "fish_bass";
  bass.habitats = {WaterBody::Lake, WaterBody::River};
  bass.base_weight = 4.0;
  bass.active_start_h = 5.0f;
  bass.active_end_h = 10.0f;  // dawn feeder
  bass.min_weight_kg = 0.4;
  bass.max_weight_kg = 3.5;
  bass.strength = 1.4;
  bass.wariness = 0.6;
  bass.weather_mult = {{world::WeatherKind::Overcast, 1.6},
                       {world::WeatherKind::LightRain, 1.4},
                       {world::WeatherKind::Snow, 0.2}};
  bass.bait_mult = {{"lure", 2.5}, {"worm", 0.7}};
  if (FishError e = add(bass); e != FishError::None) return e;

  FishSpecies catfish;
  catfish.id = "catfish";
  catfish.item_id = "fish_catfish";
  catfish.habitats = {WaterBody::River, WaterBody::Lake};
  catfish.base_weight = 2.0;
  catfish.active_start_h = 19.0f;
  catfish.active_end_h = 4.0f;  // nocturnal, wraps midnight
  catfish.min_weight_kg = 0.8;
  catfish.max_weight_kg = 8.0;
  catfish.strength = 2.2;
  catfish.wariness = 0.3;
  catfish.bait_mult = {{"worm", 1.8}, {"liver", 3.0}};
  if (FishError e = add(catfish); e != FishError::None) return e;

  FishSpecies mackerel;
  mackerel.id = "mackerel";
  mackerel.item_id = "fish_mackerel";
  mackerel.habitats = {WaterBody::Sea};
  mackerel.base_weight = 8.0;
  mackerel.min_weight_kg = 0.2;
  mackerel.max_weight_kg = 1.2;
  mackerel.strength = 0.9;
  mackerel.wariness = 0.2;
  if (FishError e = add(mackerel); e != FishError::None) return e;
  return FishError::None;
}

// ---- Bobber / fight session ------------------------------------------

enum class BobberState : std::uint8_t {
  Idle,     // no cast in the water
  Waiting,  // lure soaking, bite scheduled
  Nibbling, // teasing tugs; striking now usually spooks
  Biting,   // strike window open
  Fighting, // hooked, tension game
  Done,     // caught / escaped / broken; read outcome
};

enum class FishOutcome : std::uint8_t {
  None,
  Caught,
  Spooked,     // struck during nibble / too early
  Missed,      // window expired or strike too late
  Escaped,     // ran too far or slack too long
  LineBroken,  // tension over line strength
};

enum class StrikeQuality : std::uint8_t {
  Perfect,  // centre of the window: deep hook
  Good,
  Poor,     // edge of the window: shallow hook, escape risk
};

enum class FishEvent : std::uint8_t {
  CastLanded,
  Nibble,
  BiteStarted,
  Hooked,
  Spooked,
  Missed,
  FishRun,      // burst phase begins
  LineBroken,
  Escaped,
  Caught,
};

struct CatchRecord {
  std::string species_id;
  std::string item_id;
  double weight_kg = 0.0;
  double size_percentile = 0.0;  // 0 small .. 1 trophy
  StrikeQuality strike = StrikeQuality::Good;
};

struct FishingParams {
  double base_wait_s = 14.0;    // mean wait at spot_quality 1
  double nibble_lead_s = 2.5;   // nibbling before the bite
  double bite_window_s = 1.2;   // at wariness 0; shrinks shy
  double line_strength = 30.0;  // tension units
  double max_distance_m = 60.0;
  double slack_escape_s = 4.0;  // near-zero tension budget
  bool valid() const {
    return base_wait_s > 0.0 && nibble_lead_s >= 0.0 &&
           bite_window_s > 0.2 && line_strength > 0.0 &&
           max_distance_m > 5.0 && slack_escape_s > 0.0;
  }
};

class FishingSession {
 public:
  FishingSession(const SpeciesTable& table,
                 FishingParams params = {})
      : table_(&table), params_(params) {}

  BobberState state() const { return state_; }
  FishOutcome outcome() const { return outcome_; }
  const std::optional<CatchRecord>& catch_record() const {
    return catch_;
  }
  double tension() const { return tension_; }
  double fish_distance_m() const { return distance_m_; }
  double state_time_s() const { return state_time_; }
  const FishSpecies* hooked_species() const { return species_; }

  // Cast into an environment; schedules the bite from the
  // seed. The species is rolled at cast time (the fish
  // that will bite), which keeps distribution tests and
  // replays exact.
  FishError cast(const FishingEnvironment& env,
                 std::uint64_t seed, float cast_distance_m,
                 std::vector<FishEvent>* events = nullptr) {
    if (!params_.valid()) return FishError::InvalidInput;
    if (state_ == BobberState::Fighting)
      return FishError::BadState;
    if (!(cast_distance_m > 0.0f) ||
        cast_distance_m > params_.max_distance_m ||
        env.hour < 0.0f || env.hour >= 24.0f ||
        !(env.spot_quality > 0.0))
      return FishError::InvalidInput;
    rng_ = seed;
    species_ = table_->pick(env, rng_);
    if (!species_) return FishError::NoSpeciesHere;
    env_ = env;
    // Exponential-ish wait: mean base/quality, seeded.
    const double u = detail::unit(rng_);
    const double mean = params_.base_wait_s / env.spot_quality;
    wait_total_ = std::max(1.0, -std::log(1.0 - u * 0.999) * mean);
    nibble_at_ = std::max(0.5, wait_total_ - params_.nibble_lead_s);
    bite_window_ = params_.bite_window_s *
                   (1.0 - 0.55 * species_->wariness);
    burst_offset_ = detail::range(rng_, 0.0, 7.0);
    state_ = BobberState::Waiting;
    outcome_ = FishOutcome::None;
    catch_.reset();
    state_time_ = 0.0;
    distance_m_ = cast_distance_m;
    tension_ = 0.0;
    slack_time_ = 0.0;
    fight_time_ = 0.0;
    fish_stamina_ = 1.0;
    if (events) events->push_back(FishEvent::CastLanded);
    return FishError::None;
  }

  // Player strikes (sets the hook). Timing quality is
  // judged against the bite window centre.
  FishError strike(std::vector<FishEvent>* events = nullptr) {
    auto emit = [&](FishEvent e) {
      if (events) events->push_back(e);
    };
    switch (state_) {
      case BobberState::Waiting:
      case BobberState::Nibbling:
        state_ = BobberState::Done;
        outcome_ = FishOutcome::Spooked;
        emit(FishEvent::Spooked);
        return FishError::None;
      case BobberState::Biting: {
        const double centre = bite_window_ * 0.5;
        const double off =
            std::fabs(state_time_ - centre) / centre;  // 0..1
        strike_quality_ = off < 0.35 ? StrikeQuality::Perfect
                          : off < 0.75 ? StrikeQuality::Good
                                       : StrikeQuality::Poor;
        // Hook security: poor strikes start with escape
        // pressure (shorter slack budget, livelier fish).
        slack_budget_ = params_.slack_escape_s *
                        (strike_quality_ == StrikeQuality::Poor
                             ? 0.45
                             : strike_quality_ == StrikeQuality::Good
                                   ? 0.75
                                   : 1.0);
        state_ = BobberState::Fighting;
        state_time_ = 0.0;
        emit(FishEvent::Hooked);
        return FishError::None;
      }
      default:
        return FishError::BadState;
    }
  }

  // reel01: retrieve input; drag01: drag setting (higher
  // drag = more braking force on the fish, more tension).
  FishError step(double dt, double reel01, double drag01,
                 std::vector<FishEvent>* events = nullptr) {
    if (!(dt > 0.0) || dt > 1.0 || !std::isfinite(dt))
      return FishError::InvalidDt;
    if (!(reel01 >= 0.0 && reel01 <= 1.0) ||
        !(drag01 >= 0.0 && drag01 <= 1.0))
      return FishError::InvalidInput;
    auto emit = [&](FishEvent e) {
      if (events) events->push_back(e);
    };
    state_time_ += dt;
    switch (state_) {
      case BobberState::Idle:
      case BobberState::Done:
        return FishError::None;
      case BobberState::Waiting:
        if (state_time_ >= nibble_at_) {
          state_ = BobberState::Nibbling;
          emit(FishEvent::Nibble);
        }
        return FishError::None;
      case BobberState::Nibbling:
        if (state_time_ >= wait_total_) {
          state_ = BobberState::Biting;
          state_time_ = 0.0;
          emit(FishEvent::BiteStarted);
        }
        return FishError::None;
      case BobberState::Biting:
        if (state_time_ > bite_window_) {
          state_ = BobberState::Done;
          outcome_ = FishOutcome::Missed;
          emit(FishEvent::Missed);
        }
        return FishError::None;
      case BobberState::Fighting:
        return step_fight(dt, reel01, drag01, events);
    }
    return FishError::None;
  }

  // Grant the catch into a gameplay inventory. Quality
  // encodes size percentile; freshness starts full. The
  // per-fish weight lives in CatchRecord (inventory stack
  // weight is the item def's, by design of that layer).
  gameplay::GameplayError grant_catch(
      gameplay::Inventory& inventory,
      double game_hours_now) const {
    if (outcome_ != FishOutcome::Caught || !catch_)
      return gameplay::GameplayError::InvalidArgument;
    gameplay::ItemStack stack;
    stack.item_id = catch_->item_id;
    stack.count = 1;
    stack.freshness = 1.0;
    stack.quality = std::clamp(catch_->size_percentile, 0.0, 1.0);
    stack.created_game_hours = game_hours_now;
    return inventory.add(stack);
  }

 private:
  FishError step_fight(double dt, double reel01, double drag01,
                       std::vector<FishEvent>* events) {
    auto emit = [&](FishEvent e) {
      if (events) events->push_back(e);
    };
    fight_time_ += dt;
    // Fish force: base pull + struggle oscillation +
    // seeded burst windows. Deterministic function of
    // fight time and the session seed.
    const double phase = fight_time_ * (1.6 + species_->strength);
    double struggle = 0.65 + 0.35 * std::sin(phase);
    const double burst_cycle =
        std::fmod(fight_time_ + burst_offset_, 7.0);
    const bool bursting = burst_cycle < 1.6 && fish_stamina_ > 0.25;
    if (bursting && !was_bursting_) emit(FishEvent::FishRun);
    was_bursting_ = bursting;
    if (bursting) struggle *= 1.9;
    const double fish_force = species_->strength * 9.0 * struggle *
                              (0.35 + 0.65 * fish_stamina_);
    // Drag braking + reeling load vs fish pull set tension.
    const double drag_force = drag01 * params_.line_strength * 0.85;
    const double reel_load = reel01 * 6.0;
    const double target_tension =
        std::max(0.0, std::min(fish_force, drag_force) + reel_load *
                           (fish_force > 1.0 ? 1.0 : 0.3));
    // Tension chases target fast; spikes come from bursts
    // against a tight drag.
    tension_ += (target_tension - tension_) *
                std::min(1.0, dt * 6.0);
    if (bursting && drag01 > 0.85)
      tension_ += species_->strength * 14.0 * dt * 6.0;

    if (tension_ > params_.line_strength) {
      state_ = BobberState::Done;
      outcome_ = FishOutcome::LineBroken;
      emit(FishEvent::LineBroken);
      return FishError::None;
    }

    // Distance: fish runs out against light drag, player
    // gains line by reeling when tension is manageable.
    double d_distance = 0.0;
    if (bursting)
      d_distance += species_->strength * 2.2 *
                    (1.0 - drag01 * 0.8) * dt;
    else
      d_distance += species_->strength * 0.35 *
                    (1.0 - drag01) * fish_stamina_ * dt;
    if (reel01 > 0.0) {
      const double gain =
          reel01 * 1.6 *
          (tension_ > params_.line_strength * 0.8 ? 0.25 : 1.0);
      d_distance -= gain * dt;
    }
    distance_m_ += d_distance;

    // Fish tires faster under sustained tension.
    fish_stamina_ = std::max(
        0.0, fish_stamina_ -
                 dt * 0.02 * (0.5 + tension_ / params_.line_strength));

    // Slack line lets a shallow hook fall out.
    if (tension_ < 1.5 && reel01 < 0.1) {
      slack_time_ += dt;
      if (slack_time_ > slack_budget_) {
        state_ = BobberState::Done;
        outcome_ = FishOutcome::Escaped;
        emit(FishEvent::Escaped);
        return FishError::None;
      }
    } else {
      slack_time_ = std::max(0.0, slack_time_ - dt * 2.0);
    }

    if (distance_m_ > params_.max_distance_m) {
      state_ = BobberState::Done;
      outcome_ = FishOutcome::Escaped;
      emit(FishEvent::Escaped);
      return FishError::None;
    }
    if (distance_m_ <= 0.5) {
      distance_m_ = 0.5;
      state_ = BobberState::Done;
      outcome_ = FishOutcome::Caught;
      CatchRecord rec;
      rec.species_id = species_->id;
      rec.item_id = species_->item_id;
      // Size roll skews small: percentile = u^1.6 mapped
      // through the species weight range (log-ish feel).
      const double u = detail::unit(rng_);
      rec.size_percentile = std::pow(u, 1.6);
      rec.weight_kg =
          species_->min_weight_kg +
          (species_->max_weight_kg - species_->min_weight_kg) *
              rec.size_percentile;
      rec.strike = strike_quality_;
      catch_ = rec;
      emit(FishEvent::Caught);
    }
    return FishError::None;
  }

  const SpeciesTable* table_;
  FishingParams params_;
  FishingEnvironment env_{};
  BobberState state_ = BobberState::Idle;
  FishOutcome outcome_ = FishOutcome::None;
  const FishSpecies* species_ = nullptr;
  std::uint64_t rng_ = 0;
  double wait_total_ = 0.0;
  double nibble_at_ = 0.0;
  double bite_window_ = 1.0;
  double state_time_ = 0.0;
  double distance_m_ = 0.0;
  double tension_ = 0.0;
  double fish_stamina_ = 1.0;
  double fight_time_ = 0.0;
  double burst_offset_ = 2.0;
  bool was_bursting_ = false;
  double slack_time_ = 0.0;
  double slack_budget_ = 4.0;
  StrikeQuality strike_quality_ = StrikeQuality::Good;
  std::optional<CatchRecord> catch_;
};

}  // namespace wf::fishing
