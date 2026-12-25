#pragma once

// Shuttleforge survival state + daily schedule + world
// clock advance layer (2026-12-25, clean-room data
// layer). Wires to existing interfaces only: weather.h
// WeatherKind/WeatherParams (ambient temperature, wind,
// precip), ai_behavior.h Blackboard (schedule writes
// goal keys), save_versioning.h SaveValue (transactional
// save), gameplay_data.h freshness/quality semantics
// (spoiled == freshness < 0.05, same threshold), and
// the ecosystem layer through a caller day-step callback
// (this header does not include ecosystem.h).
//
// The multi-clock engine already exists in
// world/time_system.h (8 domains, default 12x = 5 real
// minutes per game hour, Game pause). This header does
// NOT duplicate it: WorldClock here is the gameplay
// calendar layer on top of absolute game hours --
// per-domain rate multipliers (world/player/ecology),
// single-player pause freeze, and sleep time-skip that
// fires one callback per crossed day boundary so
// ecology/weather advance exactly as if stepped day by
// day. Feed it game hours from TimeSystem in a real
// game; tests drive it directly.
//
// Owner game decision note: the owner's game ships with
// infinite satiety/health. That is a GAME-side choice;
// the engine layer therefore makes every need
// individually disable-able (needs_enabled /
// health_enabled / stamina_enabled). Disabled needs are
// pinned at max, never drain, and never fire events or
// damage. Defaults here are survival-on; a game that
// wants infinite needs flips the flags.
//
// Scope honesty: CPU data layer with deterministic
// tests. No scene/ECS/animation/UI wiring, no NPC
// movement execution (schedule writes blackboard goals
// only), body-temperature and drain numbers are game
// tuning placeholders, not medical/ecological data.
// Real GPU NOT_VERIFIED (unchanged).

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/framework/ai_behavior.h"
#include "weftforge/world/save_versioning.h"
#include "weftforge/world/weather.h"

namespace wf::survival {

enum class SurvivalError : std::uint8_t {
  None,
  InvalidConfig,
  InvalidDt,
  InvalidInput,
  BadSaveData,
};

inline const char* to_string(SurvivalError e) {
  switch (e) {
    case SurvivalError::None: return "None";
    case SurvivalError::InvalidConfig: return "InvalidConfig";
    case SurvivalError::InvalidDt: return "InvalidDt";
    case SurvivalError::InvalidInput: return "InvalidInput";
    case SurvivalError::BadSaveData: return "BadSaveData";
  }
  return "?";
}

namespace detail {
inline bool finite(double x) { return std::isfinite(x); }
inline double clampd(double x, double lo, double hi) {
  return std::min(hi, std::max(lo, x));
}
// splitmix64: deterministic across platforms/runs.
inline std::uint64_t splitmix64(std::uint64_t& state) {
  std::uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
inline double unit_from_u64(std::uint64_t x) {
  return static_cast<double>(x >> 11) *
         (1.0 / 9007199254740992.0);  // [0,1)
}
}  // namespace detail

// ---- Survival state ------------------------------------

enum class DamageSource : std::uint8_t {
  Generic,
  Fall,
  Combat,
  Fire,
  Drowning,
  Starvation,
  Dehydration,
  Cold,
  Heat,
  Poison,
};

enum class SurvivalEventKind : std::uint8_t {
  StarvingStarted,
  StarvingEnded,
  DehydratedStarted,
  DehydratedEnded,
  ExhaustedStarted,   // rest hit 0
  ExhaustedEnded,
  FrostbiteRisk,      // core temp crossed below threshold
  FrostbiteCleared,
  HeatstrokeRisk,
  HeatstrokeCleared,
  Poisoned,
  EffectExpired,
  Died,
  Revived,
};

struct SurvivalEvent {
  SurvivalEventKind kind;
  std::string detail;  // effect id for EffectExpired
};

struct SurvivalConfig {
  // Game-side switches (see header note). All default on.
  bool needs_enabled = true;    // satiety/hydration/rest
  bool health_enabled = true;   // damage/death
  bool stamina_enabled = true;

  double satiety_max = 100.0;
  double hydration_max = 100.0;
  double stamina_max = 100.0;
  double rest_max = 100.0;
  double health_max = 100.0;

  // Drains per game hour at activity 0; scaled by
  // (1 + activity_drain_scale * activity).
  double satiety_drain_per_h = 100.0 / 16.0;
  double hydration_drain_per_h = 100.0 / 10.0;
  double rest_drain_per_h = 100.0 / 18.0;
  double activity_drain_scale = 1.0;
  // Stamina is per-second (moment-to-moment pool).
  double stamina_drain_per_s_at_full = 12.0;
  double stamina_regen_per_s = 10.0;

  // Health consequences per game hour while a need is 0.
  double starvation_damage_per_h = 4.0;
  double dehydration_damage_per_h = 6.0;
  double cold_damage_per_h = 8.0;   // below cold_damage_below_c
  double heat_damage_per_h = 8.0;   // above heat_damage_above_c
  double health_regen_per_h = 3.0;
  double regen_delay_h = 0.25;      // after last damage
  double regen_min_satiety_frac = 0.5;
  double regen_min_hydration_frac = 0.5;

  // Body temperature model (game tuning).
  double core_temp_normal_c = 37.0;
  double comfort_ambient_c = 20.0;
  double temp_tau_s = 1800.0;       // approach time constant
  double frostbite_below_c = 35.0;
  double cold_damage_below_c = 34.5;
  double heatstroke_above_c = 39.5;
  double heat_damage_above_c = 40.0;

  bool valid() const {
    using detail::finite;
    return finite(satiety_max) && satiety_max > 0 &&
           finite(hydration_max) && hydration_max > 0 &&
           finite(stamina_max) && stamina_max > 0 &&
           finite(rest_max) && rest_max > 0 &&
           finite(health_max) && health_max > 0 &&
           finite(satiety_drain_per_h) &&
           satiety_drain_per_h >= 0 &&
           finite(hydration_drain_per_h) &&
           hydration_drain_per_h >= 0 &&
           finite(rest_drain_per_h) && rest_drain_per_h >= 0 &&
           finite(activity_drain_scale) &&
           activity_drain_scale >= 0 &&
           finite(stamina_drain_per_s_at_full) &&
           stamina_drain_per_s_at_full >= 0 &&
           finite(stamina_regen_per_s) &&
           stamina_regen_per_s >= 0 &&
           finite(temp_tau_s) && temp_tau_s > 0 &&
           finite(core_temp_normal_c) &&
           finite(comfort_ambient_c) &&
           frostbite_below_c < core_temp_normal_c &&
           cold_damage_below_c <= frostbite_below_c &&
           heatstroke_above_c > core_temp_normal_c &&
           heat_damage_above_c >= heatstroke_above_c;
  }
};

// One environment sample per tick, supplied by the game
// (weather system + clothing + shelter/fire queries).
struct EnvironmentSample {
  double ambient_c = 20.0;
  double wind_ms = 0.0;
  double wetness = 0.0;            // 0 dry .. 1 soaked
  double clothing_insulation = 0.0;  // 0 none .. 1 heavy
  // Distance to nearest fire/heat source; infinity = none.
  double fire_distance_m =
      std::numeric_limits<double>::infinity();
  double activity = 0.0;  // 0 idle .. 1 sprinting/working
  bool sleeping = false;

  bool valid() const {
    using detail::finite;
    return finite(ambient_c) && finite(wind_ms) &&
           wind_ms >= 0 && finite(wetness) && wetness >= 0 &&
           wetness <= 1 && finite(clothing_insulation) &&
           clothing_insulation >= 0 &&
           clothing_insulation <= 1 &&
           (fire_distance_m >= 0) &&  // inf allowed, NaN not
           finite(activity) && activity >= 0 && activity <= 1;
  }
};

// Adapter from the weather layer; wetness/clothing/fire
// stay caller-supplied (shelter and gear are game state).
inline EnvironmentSample env_from_weather(
    const world::WeatherParams& w, double wetness,
    double clothing_insulation, double fire_distance_m,
    double activity, bool sleeping = false) {
  EnvironmentSample e;
  e.ambient_c = w.temperature_c;
  e.wind_ms = w.wind_speed_ms;
  e.wetness = wetness;
  e.clothing_insulation = clothing_insulation;
  e.fire_distance_m = fire_distance_m;
  e.activity = activity;
  e.sleeping = sleeping;
  return e;
}

// Effective ambient the body feels, then equilibrium core
// temperature. Pure functions so tests can check the
// analytic approach curve exactly.
inline double effective_ambient_c(
    const SurvivalConfig& cfg, const EnvironmentSample& e) {
  const double comfort = cfg.comfort_ambient_c;
  double eff = e.ambient_c;
  if (e.ambient_c < comfort) {
    // Insulation closes 70% of the gap at full gear.
    eff += e.clothing_insulation * (comfort - e.ambient_c) *
           0.7;
    eff -= e.wetness * 8.0;  // evaporative chill
    eff -= e.wind_ms * 0.4 * (1.0 - e.clothing_insulation);
  } else {
    // Heavy clothing traps heat; wetness cools.
    eff += e.clothing_insulation * (e.ambient_c - comfort) *
           0.3;
    eff -= e.wetness * 3.0;
  }
  if (std::isfinite(e.fire_distance_m)) {
    eff += 25.0 * std::exp(-e.fire_distance_m / 2.0);
  }
  eff += e.activity * 6.0;  // exertion heat
  return detail::clampd(eff, -60.0, 60.0);
}

inline double equilibrium_core_temp_c(
    const SurvivalConfig& cfg, const EnvironmentSample& e) {
  const double eff = effective_ambient_c(cfg, e);
  return detail::clampd(
      cfg.core_temp_normal_c +
          0.12 * (eff - cfg.comfort_ambient_c),
      30.0, 42.0);
}

struct StatusEffect {
  std::string id;
  double remaining_h = 1.0;
  // Multiplicative/additive modifiers while active.
  double drain_mult = 1.0;          // needs drain
  double stamina_regen_mult = 1.0;
  double health_per_h = 0.0;        // +regen / -poison DoT
  double temp_offset_c = 0.0;       // fever / chill
  bool stackable = false;
  int max_stacks = 1;
  int stacks = 1;
};

struct FoodItem {
  double satiety_restore = 0.0;
  double hydration_restore = 0.0;
  double health_restore = 0.0;
  double quality = 1.0;    // 0..1, cooking quality
  double freshness = 1.0;  // 0..1, gameplay_data semantics
  bool valid() const {
    using detail::finite;
    return finite(satiety_restore) && satiety_restore >= 0 &&
           finite(hydration_restore) &&
           hydration_restore >= 0 && finite(health_restore) &&
           health_restore >= 0 && finite(quality) &&
           quality >= 0 && quality <= 1 && finite(freshness) &&
           freshness >= 0 && freshness <= 1;
  }
};

struct EatResult {
  SurvivalError error = SurvivalError::None;
  double satiety_applied = 0.0;
  double hydration_applied = 0.0;
  double health_applied = 0.0;
  bool spoiled = false;
  bool poisoned = false;
  bool ok() const { return error == SurvivalError::None; }
};

class SurvivalState {
 public:
  explicit SurvivalState(SurvivalConfig cfg = {},
                         std::uint64_t rng_seed = 0x5eedULL)
      : cfg_(cfg), rng_state_(rng_seed) {
    satiety_ = cfg_.satiety_max;
    hydration_ = cfg_.hydration_max;
    stamina_ = cfg_.stamina_max;
    rest_ = cfg_.rest_max;
    health_ = cfg_.health_max;
    core_temp_c_ = cfg_.core_temp_normal_c;
  }

  const SurvivalConfig& config() const { return cfg_; }
  // Disabled pools read as full, always.
  double satiety() const {
    return cfg_.needs_enabled ? satiety_ : cfg_.satiety_max;
  }
  double hydration() const {
    return cfg_.needs_enabled ? hydration_
                               : cfg_.hydration_max;
  }
  double rest() const {
    return cfg_.needs_enabled ? rest_ : cfg_.rest_max;
  }
  double stamina() const {
    return cfg_.stamina_enabled ? stamina_
                                 : cfg_.stamina_max;
  }
  double health() const {
    return cfg_.health_enabled ? health_ : cfg_.health_max;
  }
  double core_temp_c() const { return core_temp_c_; }
  bool dead() const { return cfg_.health_enabled && dead_; }
  const std::vector<StatusEffect>& effects() const {
    return effects_;
  }
  std::vector<SurvivalEvent> drain_events() {
    std::vector<SurvivalEvent> out = std::move(events_);
    events_.clear();
    return out;
  }

  // Advance by game hours (dt_h >= 0). Environment is
  // held constant over the step; temperature integration
  // is the exact exponential, so one big step equals the
  // analytic curve for constant environment.
  SurvivalError tick(double dt_h,
                     const EnvironmentSample& env) {
    if (!cfg_.valid()) return SurvivalError::InvalidConfig;
    if (!detail::finite(dt_h) || dt_h < 0)
      return SurvivalError::InvalidDt;
    if (!env.valid()) return SurvivalError::InvalidInput;
    if (dt_h == 0) return SurvivalError::None;
    if (dead()) return SurvivalError::None;

    // Substep at <=0.25h so threshold crossings (need
    // hits 0, temp crosses damage line, effect expires)
    // take effect near when they happen instead of for
    // the whole span. Temperature integration is exact
    // per substep, so this does not change its curve.
    double remaining = dt_h;
    while (remaining > 0 && !dead()) {
      const double step = std::min(remaining, 0.25);
      tick_effects(step);
      tick_temperature(step, env);
      tick_needs(step, env);
      tick_stamina(step, env);
      since_damage_h_ += step;
      tick_health(step);  // damage here resets the timer
      remaining -= step;
    }
    return SurvivalError::None;
  }

  // Damage/heal. With health disabled both are no-ops
  // reporting 0 applied (infinite-health game choice).
  double apply_damage(double amount, DamageSource /*src*/) {
    if (!cfg_.health_enabled || dead() ||
        !detail::finite(amount) || amount <= 0)
      return 0.0;
    const double applied = std::min(amount, health_);
    health_ -= applied;
    since_damage_h_ = 0.0;
    if (health_ <= 0) {
      health_ = 0;
      dead_ = true;
      events_.push_back({SurvivalEventKind::Died, ""});
    }
    return applied;
  }
  double heal(double amount) {
    if (!cfg_.health_enabled || dead() ||
        !detail::finite(amount) || amount <= 0)
      return 0.0;
    const double applied =
        std::min(amount, cfg_.health_max - health_);
    health_ += applied;
    return applied;
  }
  void revive(double health_frac = 0.5) {
    if (!dead_) return;
    dead_ = false;
    health_ = cfg_.health_max *
              detail::clampd(health_frac, 0.01, 1.0);
    events_.push_back({SurvivalEventKind::Revived, ""});
  }

  // Eat/drink one item. Restore scales with quality
  // (0.5x at quality 0 .. 1x at quality 1). Spoiled food
  // (freshness < 0.05, gameplay_data threshold) risks
  // food poisoning: probability rises as freshness falls
  // below 0.2, rolled on the seeded deterministic RNG so
  // replays reproduce the outcome.
  EatResult eat(const FoodItem& food) {
    EatResult r;
    if (!food.valid()) {
      r.error = SurvivalError::InvalidInput;
      return r;
    }
    const double scale = 0.5 + 0.5 * food.quality;
    if (cfg_.needs_enabled) {
      r.satiety_applied = std::min(
          food.satiety_restore * scale,
          cfg_.satiety_max - satiety_);
      satiety_ += r.satiety_applied;
      r.hydration_applied = std::min(
          food.hydration_restore * scale,
          cfg_.hydration_max - hydration_);
      hydration_ += r.hydration_applied;
      refresh_need_flags();
    }
    r.health_applied = heal(food.health_restore * scale);
    r.spoiled = food.freshness < 0.05;
    if (cfg_.health_enabled && food.freshness < 0.2) {
      const double p =
          detail::clampd((0.2 - food.freshness) / 0.2, 0, 1) *
          0.8;
      const double roll =
          detail::unit_from_u64(detail::splitmix64(rng_state_));
      if (roll < p) {
        r.poisoned = true;
        StatusEffect poison;
        poison.id = "food_poisoning";
        poison.remaining_h = 4.0;
        poison.health_per_h = -2.0;
        poison.drain_mult = 1.5;
        add_effect(poison);
        events_.push_back({SurvivalEventKind::Poisoned, ""});
      }
    }
    return r;
  }

  // Add/refresh an effect. Non-stackable same-id refreshes
  // to the longer remaining duration (magnitude from the
  // new application); stackable increments stacks up to
  // max_stacks and refreshes duration.
  SurvivalError add_effect(StatusEffect e) {
    if (e.id.empty() || !detail::finite(e.remaining_h) ||
        e.remaining_h <= 0 || e.max_stacks < 1)
      return SurvivalError::InvalidInput;
    for (auto& cur : effects_) {
      if (cur.id != e.id) continue;
      if (e.stackable) {
        cur.stacks = std::min(e.max_stacks, cur.stacks + 1);
        cur.max_stacks = e.max_stacks;
        cur.stackable = true;
      } else {
        cur.stacks = 1;
      }
      cur.remaining_h =
          std::max(cur.remaining_h, e.remaining_h);
      cur.drain_mult = e.drain_mult;
      cur.stamina_regen_mult = e.stamina_regen_mult;
      cur.health_per_h = e.health_per_h;
      cur.temp_offset_c = e.temp_offset_c;
      return SurvivalError::None;
    }
    e.stacks = 1;
    effects_.push_back(std::move(e));
    return SurvivalError::None;
  }
  bool remove_effect(const std::string& id) {
    for (auto it = effects_.begin(); it != effects_.end();
         ++it) {
      if (it->id == id) {
        effects_.erase(it);
        return true;
      }
    }
    return false;
  }
  bool has_effect(const std::string& id) const {
    for (const auto& e : effects_)
      if (e.id == id) return true;
    return false;
  }

  // Sleep recovery for a time-skip: rest refills by
  // quality (0..1 bed/shelter quality), stamina full,
  // needs drain at sleeping rate, health regen applies
  // if conditions allow. Returns rest restored.
  double apply_sleep(double hours, double quality) {
    if (!detail::finite(hours) || hours <= 0 || dead())
      return 0.0;
    quality = detail::clampd(quality, 0.0, 1.0);
    double restored = 0.0;
    if (cfg_.needs_enabled) {
      const double rate = cfg_.rest_max / 8.0;  // 8h full
      restored = std::min(hours * rate * (0.4 + 0.6 * quality),
                          cfg_.rest_max - rest_);
      rest_ += restored;
      // Sleeping metabolism: 40% of idle drain.
      satiety_ = std::max(
          0.0, satiety_ - cfg_.satiety_drain_per_h * 0.4 *
                              hours);
      hydration_ = std::max(
          0.0, hydration_ -
                   cfg_.hydration_drain_per_h * 0.4 * hours);
      refresh_need_flags();
    }
    if (cfg_.stamina_enabled) stamina_ = cfg_.stamina_max;
    // Core temp drifts back to normal indoors/under cover.
    const double k = 1.0 - std::exp(-hours * 3600.0 /
                                    cfg_.temp_tau_s);
    core_temp_c_ += (cfg_.core_temp_normal_c - core_temp_c_) *
                    k * (0.3 + 0.7 * quality);
    refresh_temp_flags();
    if (cfg_.health_enabled && regen_allowed()) {
      heal(cfg_.health_regen_per_h * hours *
           (0.5 + 0.5 * quality));
    }
    return restored;
  }

  // Transactional save/load (SaveValue document; wrap in
  // pack_save envelope at the call site if wanted).
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#endif
  world::SaveValue to_save() const {
    world::SaveObject o;
    o["version"] = world::SaveValue(std::int64_t{1});
    o["satiety"] = world::SaveValue(satiety_);
    o["hydration"] = world::SaveValue(hydration_);
    o["stamina"] = world::SaveValue(stamina_);
    o["rest"] = world::SaveValue(rest_);
    o["health"] = world::SaveValue(health_);
    o["core_temp_c"] = world::SaveValue(core_temp_c_);
    o["dead"] = world::SaveValue(dead_);
    o["rng_state"] = world::SaveValue(
        static_cast<std::int64_t>(rng_state_));
    world::SaveArray fx;
    for (const auto& e : effects_) {
      world::SaveObject eo;
      eo["id"] = world::SaveValue(e.id);
      eo["remaining_h"] = world::SaveValue(e.remaining_h);
      eo["drain_mult"] = world::SaveValue(e.drain_mult);
      eo["stamina_regen_mult"] =
          world::SaveValue(e.stamina_regen_mult);
      eo["health_per_h"] = world::SaveValue(e.health_per_h);
      eo["temp_offset_c"] = world::SaveValue(e.temp_offset_c);
      eo["stackable"] = world::SaveValue(e.stackable);
      eo["max_stacks"] =
          world::SaveValue(std::int64_t{e.max_stacks});
      eo["stacks"] = world::SaveValue(std::int64_t{e.stacks});
      // Copy, not move: GCC 13 -O1 false-positive
      // -Wmaybe-uninitialized on recursive SaveValue moves
      // (same family noted in ecosystem/gameplay batches).
      fx.push_back(world::SaveValue(eo));
    }
    o["effects"] = world::SaveValue(fx);
    return world::SaveValue(o);
  }
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif

  SurvivalError from_save(const world::SaveValue& doc) {
    auto num = [](const world::SaveValue& d,
                  const char* key) -> std::optional<double> {
      const world::SaveValue* v = d.find(key);
      if (!v) return std::nullopt;
      if (const double* x = std::get_if<double>(&v->v))
        return *x;
      if (const std::int64_t* i =
              std::get_if<std::int64_t>(&v->v))
        return static_cast<double>(*i);
      return std::nullopt;
    };
    const auto version = num(doc, "version");
    const auto satiety = num(doc, "satiety");
    const auto hydration = num(doc, "hydration");
    const auto stamina = num(doc, "stamina");
    const auto rest = num(doc, "rest");
    const auto health = num(doc, "health");
    const auto temp = num(doc, "core_temp_c");
    const world::SaveValue* dead_v = doc.find("dead");
    const world::SaveValue* rng_v = doc.find("rng_state");
    const world::SaveValue* fx_v = doc.find("effects");
    if (!version || *version != 1.0 || !satiety ||
        !hydration || !stamina || !rest || !health ||
        !temp || !dead_v ||
        !std::holds_alternative<bool>(dead_v->v) || !rng_v ||
        !std::holds_alternative<std::int64_t>(rng_v->v) ||
        !fx_v || !std::holds_alternative<world::SaveArray>(
                     fx_v->v)) {
      return SurvivalError::BadSaveData;
    }
    auto in_range = [](double x, double hi) {
      return detail::finite(x) && x >= 0 && x <= hi;
    };
    if (!in_range(*satiety, cfg_.satiety_max) ||
        !in_range(*hydration, cfg_.hydration_max) ||
        !in_range(*stamina, cfg_.stamina_max) ||
        !in_range(*rest, cfg_.rest_max) ||
        !in_range(*health, cfg_.health_max) ||
        !detail::finite(*temp) || *temp < 25 || *temp > 45) {
      return SurvivalError::BadSaveData;
    }
    std::vector<StatusEffect> fx;
    for (const auto& item :
         std::get<world::SaveArray>(fx_v->v)) {
      const world::SaveValue* id = item.find("id");
      const auto rem = num(item, "remaining_h");
      if (!id ||
          !std::holds_alternative<std::string>(id->v) ||
          !rem || !detail::finite(*rem) || *rem <= 0) {
        return SurvivalError::BadSaveData;
      }
      StatusEffect e;
      e.id = std::get<std::string>(id->v);
      e.remaining_h = *rem;
      e.drain_mult = num(item, "drain_mult").value_or(1.0);
      e.stamina_regen_mult =
          num(item, "stamina_regen_mult").value_or(1.0);
      e.health_per_h = num(item, "health_per_h").value_or(0.0);
      e.temp_offset_c =
          num(item, "temp_offset_c").value_or(0.0);
      if (const world::SaveValue* s = item.find("stackable"))
        if (const bool* b = std::get_if<bool>(&s->v))
          e.stackable = *b;
      e.max_stacks = static_cast<int>(
          num(item, "max_stacks").value_or(1.0));
      e.stacks =
          static_cast<int>(num(item, "stacks").value_or(1.0));
      if (e.max_stacks < 1 || e.stacks < 1 ||
          e.stacks > e.max_stacks)
        return SurvivalError::BadSaveData;
      fx.push_back(std::move(e));
    }
    // All validated: commit.
    satiety_ = *satiety;
    hydration_ = *hydration;
    stamina_ = *stamina;
    rest_ = *rest;
    health_ = *health;
    core_temp_c_ = *temp;
    dead_ = std::get<bool>(dead_v->v);
    rng_state_ = static_cast<std::uint64_t>(
        std::get<std::int64_t>(rng_v->v));
    effects_ = std::move(fx);
    events_.clear();
    starving_ = cfg_.needs_enabled && satiety_ <= 0;
    dehydrated_ = cfg_.needs_enabled && hydration_ <= 0;
    exhausted_ = cfg_.needs_enabled && rest_ <= 0;
    frostbite_ = core_temp_c_ < cfg_.frostbite_below_c;
    heatstroke_ = core_temp_c_ > cfg_.heatstroke_above_c;
    return SurvivalError::None;
  }

 private:
  double effect_drain_mult() const {
    double m = 1.0;
    for (const auto& e : effects_)
      m *= std::pow(e.drain_mult, e.stacks);
    return m;
  }
  double effect_stamina_regen_mult() const {
    double m = 1.0;
    for (const auto& e : effects_)
      m *= std::pow(e.stamina_regen_mult, e.stacks);
    return m;
  }
  double effect_temp_offset() const {
    double s = 0.0;
    for (const auto& e : effects_)
      s += e.temp_offset_c * e.stacks;
    return s;
  }
  bool regen_allowed() const {
    if (since_damage_h_ < cfg_.regen_delay_h) return false;
    // Active poison/DoT blocks natural regen outright
    // (otherwise regen rate silently out-heals poison).
    for (const auto& e : effects_)
      if (e.health_per_h < 0) return false;
    if (core_temp_c_ < cfg_.frostbite_below_c ||
        core_temp_c_ > cfg_.heatstroke_above_c)
      return false;
    if (cfg_.needs_enabled) {
      if (satiety_ < cfg_.regen_min_satiety_frac *
                         cfg_.satiety_max)
        return false;
      if (hydration_ < cfg_.regen_min_hydration_frac *
                           cfg_.hydration_max)
        return false;
    }
    return true;
  }
  void refresh_need_flags() {
    if (!cfg_.needs_enabled) return;
    const bool st = satiety_ <= 0;
    if (st != starving_) {
      starving_ = st;
      events_.push_back(
          {st ? SurvivalEventKind::StarvingStarted
              : SurvivalEventKind::StarvingEnded,
           ""});
    }
    const bool de = hydration_ <= 0;
    if (de != dehydrated_) {
      dehydrated_ = de;
      events_.push_back(
          {de ? SurvivalEventKind::DehydratedStarted
              : SurvivalEventKind::DehydratedEnded,
           ""});
    }
    const bool ex = rest_ <= 0;
    if (ex != exhausted_) {
      exhausted_ = ex;
      events_.push_back(
          {ex ? SurvivalEventKind::ExhaustedStarted
              : SurvivalEventKind::ExhaustedEnded,
           ""});
    }
  }
  void refresh_temp_flags() {
    // Infinite-health game choice: temperature still
    // simulates (games may display it) but risk events
    // and damage stay silent.
    if (!cfg_.health_enabled) {
      frostbite_ = core_temp_c_ < cfg_.frostbite_below_c;
      heatstroke_ = core_temp_c_ > cfg_.heatstroke_above_c;
      return;
    }
    const bool fr = core_temp_c_ < cfg_.frostbite_below_c;
    if (fr != frostbite_) {
      frostbite_ = fr;
      events_.push_back(
          {fr ? SurvivalEventKind::FrostbiteRisk
              : SurvivalEventKind::FrostbiteCleared,
           ""});
    }
    const bool he = core_temp_c_ > cfg_.heatstroke_above_c;
    if (he != heatstroke_) {
      heatstroke_ = he;
      events_.push_back(
          {he ? SurvivalEventKind::HeatstrokeRisk
              : SurvivalEventKind::HeatstrokeCleared,
           ""});
    }
  }
  void tick_effects(double dt_h) {
    for (auto& e : effects_) {
      e.remaining_h -= dt_h;
      if (cfg_.health_enabled && e.health_per_h != 0) {
        const double delta =
            e.health_per_h * e.stacks * dt_h;
        if (delta < 0)
          apply_damage(-delta, DamageSource::Poison);
        else
          heal(delta);
      }
    }
    for (auto it = effects_.begin(); it != effects_.end();) {
      if (it->remaining_h <= 0) {
        events_.push_back(
            {SurvivalEventKind::EffectExpired, it->id});
        it = effects_.erase(it);
      } else {
        ++it;
      }
    }
  }
  void tick_temperature(double dt_h,
                        const EnvironmentSample& env) {
    const double teq = equilibrium_core_temp_c(cfg_, env) +
                       effect_temp_offset();
    // Insulation also slows core change.
    const double tau =
        cfg_.temp_tau_s * (1.0 + env.clothing_insulation);
    const double k = 1.0 - std::exp(-dt_h * 3600.0 / tau);
    core_temp_c_ += (teq - core_temp_c_) * k;
    core_temp_c_ = detail::clampd(core_temp_c_, 28.0, 43.0);
    refresh_temp_flags();
  }
  void tick_needs(double dt_h, const EnvironmentSample& env) {
    if (!cfg_.needs_enabled) return;
    const double act = env.sleeping ? 0.0 : env.activity;
    const double scale =
        (1.0 + cfg_.activity_drain_scale * act) *
        effect_drain_mult() * (env.sleeping ? 0.4 : 1.0);
    satiety_ = std::max(
        0.0, satiety_ - cfg_.satiety_drain_per_h * scale *
                            dt_h);
    hydration_ = std::max(
        0.0, hydration_ - cfg_.hydration_drain_per_h * scale *
                              dt_h);
    if (!env.sleeping) {
      rest_ = std::max(0.0, rest_ - cfg_.rest_drain_per_h *
                                        scale * dt_h);
    }
    refresh_need_flags();
  }
  void tick_stamina(double dt_h,
                    const EnvironmentSample& env) {
    if (!cfg_.stamina_enabled) return;
    const double dt_s = dt_h * 3600.0;
    // Exertion above 0.3 drains; below regenerates.
    // Starving/dehydrated halves regen.
    double regen = cfg_.stamina_regen_per_s *
                   effect_stamina_regen_mult();
    if (cfg_.needs_enabled && (satiety_ <= 0 || hydration_ <= 0))
      regen *= 0.5;
    if (env.activity > 0.3) {
      const double drain =
          cfg_.stamina_drain_per_s_at_full *
          (env.activity - 0.3) / 0.7;
      stamina_ = std::max(0.0, stamina_ - drain * dt_s);
    } else {
      stamina_ = std::min(cfg_.stamina_max,
                          stamina_ + regen * dt_s);
    }
  }
  void tick_health(double dt_h) {
    if (!cfg_.health_enabled || dead_) return;
    if (cfg_.needs_enabled) {
      if (satiety_ <= 0)
        apply_damage(cfg_.starvation_damage_per_h * dt_h,
                     DamageSource::Starvation);
      if (hydration_ <= 0)
        apply_damage(cfg_.dehydration_damage_per_h * dt_h,
                     DamageSource::Dehydration);
    }
    if (core_temp_c_ < cfg_.cold_damage_below_c)
      apply_damage(cfg_.cold_damage_per_h * dt_h,
                   DamageSource::Cold);
    if (core_temp_c_ > cfg_.heat_damage_above_c)
      apply_damage(cfg_.heat_damage_per_h * dt_h,
                   DamageSource::Heat);
    if (!dead_ && regen_allowed())
      heal(cfg_.health_regen_per_h * dt_h);
  }

  SurvivalConfig cfg_;
  std::uint64_t rng_state_;
  double satiety_ = 0, hydration_ = 0, stamina_ = 0;
  double rest_ = 0, health_ = 0, core_temp_c_ = 37.0;
  double since_damage_h_ = 1e9;
  bool dead_ = false;
  bool starving_ = false, dehydrated_ = false;
  bool exhausted_ = false, frostbite_ = false;
  bool heatstroke_ = false;
  std::vector<StatusEffect> effects_;
  std::vector<SurvivalEvent> events_;
};

// ---- Daily schedule ------------------------------------

enum class ActivityKind : std::uint8_t {
  Sleep,
  Forage,
  Drink,
  Patrol,
  Work,
  ReturnHome,
  Shelter,
  Idle,
};

inline const char* to_string(ActivityKind a) {
  switch (a) {
    case ActivityKind::Sleep: return "sleep";
    case ActivityKind::Forage: return "forage";
    case ActivityKind::Drink: return "drink";
    case ActivityKind::Patrol: return "patrol";
    case ActivityKind::Work: return "work";
    case ActivityKind::ReturnHome: return "return_home";
    case ActivityKind::Shelter: return "shelter";
    case ActivityKind::Idle: return "idle";
  }
  return "?";
}

inline bool activity_is_outdoor(ActivityKind a) {
  return a == ActivityKind::Forage ||
         a == ActivityKind::Drink ||
         a == ActivityKind::Patrol || a == ActivityKind::Work;
}

struct ScheduleEntry {
  double start_h = 0.0;  // [0,24)
  double end_h = 0.0;    // (0,24]; end <= start wraps
                         // past midnight (night sleep)
  ActivityKind activity = ActivityKind::Idle;
  std::string anchor;    // named place, may be empty
  int priority = 0;      // higher wins on overlap
  bool weather_sensitive = true;

  bool covers(double hour) const {
    if (end_h > start_h)
      return hour >= start_h && hour < end_h;
    return hour >= start_h || hour < end_h;  // wraps
  }
  double duration_h() const {
    double d = end_h - start_h;
    if (d <= 0) d += 24.0;
    return d;
  }
  bool valid() const {
    return detail::finite(start_h) && start_h >= 0 &&
           start_h < 24 && detail::finite(end_h) &&
           end_h > 0 && end_h <= 24 && end_h != start_h;
  }
};

struct ResolvedActivity {
  ActivityKind activity = ActivityKind::Idle;
  ActivityKind scheduled = ActivityKind::Idle;
  std::string anchor;
  bool weather_modified = false;
  bool slowed = false;  // light rain / fog / snow forage
  const ScheduleEntry* entry = nullptr;
};

class DailySchedule {
 public:
  // Anchors used by weather modification fallbacks.
  std::string home_anchor = "home";
  std::string shelter_anchor = "shelter";

  SurvivalError add_entry(ScheduleEntry e) {
    if (!e.valid()) return SurvivalError::InvalidInput;
    entries_.push_back(std::move(e));
    std::stable_sort(entries_.begin(), entries_.end(),
                     [](const ScheduleEntry& a,
                        const ScheduleEntry& b) {
                       return a.start_h < b.start_h;
                     });
    return SurvivalError::None;
  }
  const std::vector<ScheduleEntry>& entries() const {
    return entries_;
  }
  void set_anchor_pos(const std::string& name, Vec3 pos) {
    anchors_[name] = pos;
  }
  std::optional<Vec3> anchor_pos(
      const std::string& name) const {
    auto it = anchors_.find(name);
    if (it == anchors_.end()) return std::nullopt;
    return it->second;
  }

  // Highest-priority entry covering `hour` (ties: the
  // one starting latest, i.e. most specific), then
  // weather modification for outdoor activities:
  //   Thunderstorm/HeavyRain -> Shelter at shelter anchor
  //   Snow -> Patrol/Work reduced to Idle at home;
  //           Forage/Drink continue, slowed
  //   LightRain/Fog -> continue, slowed
  // Sleep/ReturnHome/Shelter/Idle are never modified.
  std::optional<ResolvedActivity> resolve(
      double hour, world::WeatherKind weather) const {
    if (!detail::finite(hour)) return std::nullopt;
    hour = std::fmod(hour, 24.0);
    if (hour < 0) hour += 24.0;
    const ScheduleEntry* best = nullptr;
    for (const auto& e : entries_) {
      if (!e.covers(hour)) continue;
      if (!best || e.priority > best->priority ||
          (e.priority == best->priority &&
           e.start_h > best->start_h))
        best = &e;
    }
    if (!best) return std::nullopt;
    ResolvedActivity r;
    r.activity = best->activity;
    r.scheduled = best->activity;
    r.anchor = best->anchor;
    r.entry = best;
    if (best->weather_sensitive &&
        activity_is_outdoor(best->activity)) {
      using world::WeatherKind;
      if (weather == WeatherKind::Thunderstorm ||
          weather == WeatherKind::HeavyRain) {
        r.activity = ActivityKind::Shelter;
        r.anchor = shelter_anchor;
        r.weather_modified = true;
      } else if (weather == WeatherKind::Snow) {
        if (best->activity == ActivityKind::Patrol ||
            best->activity == ActivityKind::Work) {
          r.activity = ActivityKind::Idle;
          r.anchor = home_anchor;
          r.weather_modified = true;
        } else {
          r.slowed = true;
        }
      } else if (weather == WeatherKind::LightRain ||
                 weather == WeatherKind::Fog) {
        r.slowed = true;
      }
    }
    return r;
  }

 private:
  std::vector<ScheduleEntry> entries_;
  std::map<std::string, Vec3> anchors_;
};

enum class MissedPolicy : std::uint8_t {
  Skip,           // jump straight to current activity
  CatchUpReport,  // also report fully-skipped entries
};

struct ScheduleEvent {
  enum class Kind : std::uint8_t {
    ActivityChanged,
    ActivityMissed,
  } kind;
  ActivityKind from = ActivityKind::Idle;
  ActivityKind to = ActivityKind::Idle;
  std::string anchor;
  double at_abs_hours = 0.0;
};

// Drives one agent's schedule: resolves the current
// activity, emits transitions, writes blackboard goal
// keys for the behavior tree ("schedule.activity",
// "schedule.anchor", "schedule.target" when the anchor
// has a position, "schedule.slowed").
class ScheduleRunner {
 public:
  explicit ScheduleRunner(const DailySchedule& schedule,
                          MissedPolicy policy =
                              MissedPolicy::Skip)
      : schedule_(schedule), policy_(policy) {}

  const std::optional<ResolvedActivity>& current() const {
    return current_;
  }

  std::vector<ScheduleEvent> update(
      double abs_hours, world::WeatherKind weather,
      ai::Blackboard* blackboard = nullptr) {
    std::vector<ScheduleEvent> events;
    if (!detail::finite(abs_hours)) return events;
    auto resolved = schedule_.resolve(abs_hours, weather);

    if (policy_ == MissedPolicy::CatchUpReport &&
        primed_ && abs_hours > last_abs_hours_) {
      collect_missed(last_abs_hours_, abs_hours, weather,
                     resolved, events);
    }
    last_abs_hours_ = abs_hours;
    primed_ = true;

    const bool changed =
        resolved.has_value() != current_.has_value() ||
        (resolved && current_ &&
         (resolved->activity != current_->activity ||
          resolved->anchor != current_->anchor));
    if (changed && resolved) {
      ScheduleEvent ev;
      ev.kind = ScheduleEvent::Kind::ActivityChanged;
      ev.from = current_ ? current_->activity
                         : ActivityKind::Idle;
      ev.to = resolved->activity;
      ev.anchor = resolved->anchor;
      ev.at_abs_hours = abs_hours;
      events.push_back(ev);
    }
    current_ = resolved;
    if (blackboard && current_) {
      blackboard->set("schedule.activity",
                      std::string(to_string(
                          current_->activity)));
      blackboard->set("schedule.anchor", current_->anchor);
      blackboard->set("schedule.slowed", current_->slowed);
      if (auto pos = schedule_.anchor_pos(current_->anchor)) {
        blackboard->set("schedule.target", *pos);
      } else {
        blackboard->erase("schedule.target");
      }
    }
    return events;
  }

 private:
  void collect_missed(
      double from_abs, double to_abs,
      world::WeatherKind weather,
      const std::optional<ResolvedActivity>& now_resolved,
      std::vector<ScheduleEvent>& events) {
    // Enumerate entry starts in (from, to]; an entry whose
    // whole window elapsed before `to` and which is not
    // the now-active entry was missed. Cap the scan at
    // 31 days of jump; beyond that report nothing extra
    // (documented bound, avoids unbounded event floods).
    if (to_abs - from_abs > 31.0 * 24.0) return;
    const double first_day = std::floor(from_abs / 24.0);
    const double last_day = std::floor(to_abs / 24.0);
    for (double day = first_day; day <= last_day; day += 1) {
      for (const auto& e : schedule_.entries()) {
        const double start_abs = day * 24.0 + e.start_h;
        if (start_abs <= from_abs || start_abs > to_abs)
          continue;
        const double end_abs = start_abs + e.duration_h();
        if (end_abs > to_abs) continue;  // still running
        if (now_resolved && now_resolved->entry == &e &&
            start_abs + e.duration_h() > to_abs)
          continue;
        // Weather would have modified it anyway; still a
        // missed scheduled activity, reported as scheduled.
        (void)weather;
        ScheduleEvent ev;
        ev.kind = ScheduleEvent::Kind::ActivityMissed;
        ev.to = e.activity;
        ev.anchor = e.anchor;
        ev.at_abs_hours = start_abs;
        events.push_back(ev);
      }
    }
    std::stable_sort(events.begin(), events.end(),
                     [](const ScheduleEvent& a,
                        const ScheduleEvent& b) {
                       return a.at_abs_hours < b.at_abs_hours;
                     });
  }

  const DailySchedule& schedule_;
  MissedPolicy policy_;
  std::optional<ResolvedActivity> current_;
  double last_abs_hours_ = 0.0;
  bool primed_ = false;
};

// ---- World clock / sleep advance -----------------------
//
// Gameplay calendar over absolute game hours. Rates are
// multipliers on game time per domain so ecology can run
// slower than the player's needs clock etc. Default game
// rate 12x matches world/time_system.h kDefaultGameRate
// (5 real minutes = 1 game hour); that system owns the
// real-time domains, this layer owns day boundaries.

struct WorldClockConfig {
  double game_rate = 12.0;    // game s per real s
  double world_mult = 1.0;    // weather/seasons
  double player_mult = 1.0;   // needs/schedule
  double ecology_mult = 1.0;  // ecosystem day steps
  bool valid() const {
    using detail::finite;
    return finite(game_rate) && game_rate > 0 &&
           finite(world_mult) && world_mult >= 0 &&
           finite(player_mult) && player_mult >= 0 &&
           finite(ecology_mult) && ecology_mult >= 0;
  }
};

struct AdvanceResult {
  SurvivalError error = SurvivalError::None;
  double game_hours = 0.0;     // base game hours advanced
  double player_hours = 0.0;   // x player_mult
  int ecology_days = 0;        // day callbacks fired
  bool paused = false;
  bool ok() const { return error == SurvivalError::None; }
};

class WorldClock {
 public:
  explicit WorldClock(WorldClockConfig cfg = {},
                      double start_abs_hours = 0.0)
      : cfg_(cfg), abs_hours_(start_abs_hours) {}

  const WorldClockConfig& config() const { return cfg_; }
  double abs_hours() const { return abs_hours_; }
  double hour_of_day() const {
    double h = std::fmod(abs_hours_, 24.0);
    return h < 0 ? h + 24.0 : h;
  }
  std::int64_t day_index() const {
    return static_cast<std::int64_t>(
        std::floor(abs_hours_ / 24.0));
  }
  // Single-player pause freezes every domain (ESC pause
  // semantics); multiplayer hosts simply never pause.
  void set_paused(bool p) { paused_ = p; }
  bool paused() const { return paused_; }

  // Advance by real seconds. Ecology day callback fires
  // once per ecology day boundary crossed (ecology time
  // = abs_hours * ecology_mult), in order, so a sleep
  // skip produces exactly the same ecology evolution as
  // stepping those days one by one.
  AdvanceResult advance_real(
      double real_seconds,
      const std::function<void(std::int64_t eco_day)>&
          on_ecology_day = nullptr) {
    AdvanceResult r;
    if (!cfg_.valid()) {
      r.error = SurvivalError::InvalidConfig;
      return r;
    }
    if (!detail::finite(real_seconds) || real_seconds < 0) {
      r.error = SurvivalError::InvalidDt;
      return r;
    }
    if (paused_) {
      r.paused = true;
      return r;
    }
    return advance_game_hours(
        real_seconds * cfg_.game_rate / 3600.0,
        on_ecology_day);
  }

  // Advance directly in game hours (sleep skip, debug,
  // cutscene). Same day-boundary semantics as above.
  AdvanceResult advance_game_hours(
      double game_hours,
      const std::function<void(std::int64_t eco_day)>&
          on_ecology_day = nullptr) {
    AdvanceResult r;
    if (!cfg_.valid()) {
      r.error = SurvivalError::InvalidConfig;
      return r;
    }
    if (!detail::finite(game_hours) || game_hours < 0) {
      r.error = SurvivalError::InvalidDt;
      return r;
    }
    if (paused_) {
      r.paused = true;
      return r;
    }
    const double eco_before = abs_hours_ * cfg_.ecology_mult;
    abs_hours_ += game_hours;
    const double eco_after = abs_hours_ * cfg_.ecology_mult;
    const std::int64_t first = static_cast<std::int64_t>(
        std::floor(eco_before / 24.0));
    const std::int64_t last = static_cast<std::int64_t>(
        std::floor(eco_after / 24.0));
    for (std::int64_t d = first + 1; d <= last; ++d) {
      if (on_ecology_day) on_ecology_day(d);
      ++r.ecology_days;
    }
    r.game_hours = game_hours;
    r.player_hours = game_hours * cfg_.player_mult;
    return r;
  }

  // Hours from now until the next occurrence of
  // `target_hour` (0..24), strictly in the future
  // (sleeping at exactly wake time sleeps a full day
  // only if min_hours demands it).
  double hours_until(double target_hour,
                     double min_hours = 0.0) const {
    double delta = target_hour - hour_of_day();
    while (delta <= 0) delta += 24.0;
    while (delta < min_hours) delta += 24.0;
    return delta;
  }

 private:
  WorldClockConfig cfg_;
  double abs_hours_;
  bool paused_ = false;
};

// Sleep through to a wake hour: advances the clock
// (firing ecology day callbacks), applies survival sleep
// recovery, returns hours slept. Weather during the skip
// is the caller's to advance per ecology day callback.
struct SleepResult {
  SurvivalError error = SurvivalError::None;
  double hours_slept = 0.0;
  double rest_restored = 0.0;
  int ecology_days = 0;
  bool ok() const { return error == SurvivalError::None; }
};

inline SleepResult sleep_until(
    WorldClock& clock, SurvivalState& survival,
    double wake_hour, double bed_quality,
    const std::function<void(std::int64_t eco_day)>&
        on_ecology_day = nullptr,
    double min_hours = 1.0) {
  SleepResult r;
  if (!detail::finite(wake_hour) || wake_hour < 0 ||
      wake_hour >= 24 || !detail::finite(bed_quality)) {
    r.error = SurvivalError::InvalidInput;
    return r;
  }
  if (clock.paused()) {
    r.error = SurvivalError::InvalidInput;
    return r;
  }
  const double hours = clock.hours_until(wake_hour, min_hours);
  AdvanceResult adv =
      clock.advance_game_hours(hours, on_ecology_day);
  if (!adv.ok()) {
    r.error = adv.error;
    return r;
  }
  r.hours_slept = hours;
  r.ecology_days = adv.ecology_days;
  r.rest_restored = survival.apply_sleep(
      hours * clock.config().player_mult, bed_quality);
  return r;
}

}  // namespace wf::survival
