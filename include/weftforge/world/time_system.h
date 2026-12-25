#pragma once

// WEFTFORGE world: WEFT TIME multi-clock system (WF-M4-002, ADR-0011).
//
// Eight independent clock domains. Game time defaults to 12x (5 real
// minutes = 1 game hour). Pausing Game never freezes Real; Simulation
// runs a fixed-step accumulator decoupled from the Game rate; Audio
// advances at real rate (the Game rate only scales in-game audio event
// scheduling semantics, never sample playback); Network is monotonic
// and independent; Editor pause is independent of Game pause. Rate
// changes ramp smoothly so integrated time never jumps. All advance is
// driven by caller-supplied real deltas (or an injectable time source),
// so behavior is deterministic and testable without a wall clock.

#include <array>
#include <cstdint>
#include <functional>

#include "weftforge/core/result.h"
#include "weftforge/core/time.h"

namespace wf::world {

enum class ClockDomain : std::size_t {
  Real = 0,
  Game,
  Simulation,
  Animation,
  Audio,
  Network,
  Cinematic,
  Editor,
  Count,
};

inline constexpr std::size_t kClockDomainCount = static_cast<std::size_t>(ClockDomain::Count);

// Default game rate: 5 real minutes = 1 game hour.
inline constexpr double kDefaultGameRate = 12.0;

struct ClockSnapshot {
  double seconds = 0.0;
  double rate = 1.0;         // current (possibly ramping) rate
  double target_rate = 1.0;  // rate after any transition completes
  bool paused = false;
  // Rate-transition state, persisted so a restored clock continues the
  // exact same ramp (save/restore must not change time evolution).
  double transition_from = 1.0;
  double transition_elapsed = 0.0;
  double transition_duration = 0.0;
};

struct TimeSnapshot {
  std::array<ClockSnapshot, kClockDomainCount> clocks{};
  double simulation_accumulator = 0.0;
  double simulation_step = 1.0 / 60.0;
  std::uint64_t simulation_steps_total = 0;
  double simulation_dropped = 0.0;
  int start_year = 2026;
};

// Injectable real-time source for deterministic tests and replays.
struct IRealTimeSource {
  virtual ~IRealTimeSource() = default;
  virtual double now_seconds() const = 0;
};

class ManualTimeSource final : public IRealTimeSource {
 public:
  double now_seconds() const override { return now_; }
  void advance(double dt) { now_ += dt; }
  void set(double now) { now_ = now; }

 private:
  double now_ = 0.0;
};

class TimeSystem {
 public:
  TimeSystem();

  // Advances every clock by a real-time delta (seconds, >= 0).
  // Returns the number of simulation fixed steps executed.
  std::uint64_t advance(double real_dt_seconds);

  // Advances using an injectable source (dt = source.now - last).
  std::uint64_t tick(const IRealTimeSource& source);

  // --- Clock access ------------------------------------------------------
  double seconds(ClockDomain domain) const;
  double rate(ClockDomain domain) const;         // current rate
  double target_rate(ClockDomain domain) const;  // post-transition rate
  bool paused(ClockDomain domain) const;

  // Sets a clock's rate. With transition_seconds > 0 the rate ramps
  // linearly from the current rate to the target; integrated time is
  // continuous (no jumps). Real and Audio rates are locked to 1:
  // setting them returns InvalidArgument. Negative rates are rejected.
  Status set_rate(ClockDomain domain, double rate, double transition_seconds = 0.0);

  // Pauses/resumes a clock. Real can never pause (InvalidArgument).
  Status set_paused(ClockDomain domain, bool paused);

  // Convenience wrappers for the Game clock.
  double game_seconds() const { return seconds(ClockDomain::Game); }
  double game_rate() const { return rate(ClockDomain::Game); }
  Status set_game_rate(double rate, double transition_seconds = 0.0) {
    return set_rate(ClockDomain::Game, rate, transition_seconds);
  }
  void pause_game() { (void)set_paused(ClockDomain::Game, true); }
  void resume_game() { (void)set_paused(ClockDomain::Game, false); }
  bool game_paused() const { return paused(ClockDomain::Game); }

  // Audio event scheduling scale: in-game audio events are scheduled
  // against game time, so their density scales with the Game rate,
  // while the Audio clock itself (sample playback) stays real-rate.
  double audio_event_time_scale() const { return rate(ClockDomain::Game); }

  // --- Simulation fixed steps ---------------------------------------------
  void set_simulation_step(double step_seconds);
  double simulation_step() const { return sim_step_; }
  void set_max_simulation_steps(std::uint64_t max_steps) { sim_max_steps_ = max_steps; }
  std::uint64_t simulation_steps_total() const { return sim_steps_total_; }
  double simulation_dropped_seconds() const { return sim_dropped_; }
  double simulation_accumulator() const { return sim_accumulator_; }
  // Registers the fixed-step callback (M5 physics seam: World Clock ->
  // Physics Fixed Step). Called once per executed step with the step
  // index and step duration.
  void set_simulation_step_callback(
      std::function<void(std::uint64_t step_index, double step_seconds)> callback) {
    sim_callback_ = std::move(callback);
  }

  // --- Calendar ------------------------------------------------------------
  void set_start_year(int year) { start_year_ = year; }
  int start_year() const { return start_year_; }
  WorldDateTime game_datetime() const;
  // Fraction of the current game day elapsed, in [0, 1). For future
  // astronomy/weather/city systems subscribing to unified game time.
  double game_day_fraction() const;

  // --- Persistence ----------------------------------------------------------
  TimeSnapshot snapshot() const;
  Status restore(const TimeSnapshot& snapshot);

 private:
  struct Clock {
    long double seconds = 0.0L;  // long double accumulation: drift-free
    double rate_from = 1.0;
    double rate_to = 1.0;
    double transition_elapsed = 0.0;
    double transition_duration = 0.0;
    bool paused = false;

    double current_rate() const {
      if (transition_duration <= 0.0) return rate_to;
      const double t = transition_elapsed / transition_duration;
      return rate_from + (rate_to - rate_from) * (t >= 1.0 ? 1.0 : t);
    }
    // Integrates rate over [0, dt] and advances the transition.
    long double integrate(double dt) {
      if (transition_duration <= 0.0) {
        return static_cast<long double>(rate_to) * dt;
      }
      const double remaining = transition_duration - transition_elapsed;
      long double integral = 0.0L;
      double consumed = 0.0;
      if (dt <= remaining) {
        const double r0 = current_rate();
        transition_elapsed += dt;
        const double r1 = current_rate();
        integral = static_cast<long double>((r0 + r1) * 0.5 * dt);
        consumed = dt;
      } else {
        const double r0 = current_rate();
        transition_elapsed = transition_duration;
        const double r1 = rate_to;
        integral = static_cast<long double>((r0 + r1) * 0.5 * remaining);
        consumed = remaining;
      }
      if (dt > consumed) {
        integral += static_cast<long double>(rate_to) * (dt - consumed);
      }
      if (transition_elapsed >= transition_duration) {
        rate_from = rate_to;
        transition_duration = 0.0;
        transition_elapsed = 0.0;
      }
      return integral;
    }
  };

  std::array<Clock, kClockDomainCount> clocks_{};
  double sim_step_ = 1.0 / 60.0;
  std::uint64_t sim_max_steps_ = 8;
  double sim_accumulator_ = 0.0;
  std::uint64_t sim_steps_total_ = 0;
  double sim_dropped_ = 0.0;
  std::function<void(std::uint64_t, double)> sim_callback_;
  double last_source_now_ = 0.0;
  bool source_primed_ = false;
  int start_year_ = 2026;
};

}  // namespace wf::world
