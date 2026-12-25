#include "weftforge/world/time_system.h"

#include <cmath>

namespace wf::world {

namespace {
std::size_t index_of(ClockDomain domain) { return static_cast<std::size_t>(domain); }
}  // namespace

TimeSystem::TimeSystem() {
  clocks_[index_of(ClockDomain::Game)].rate_from = kDefaultGameRate;
  clocks_[index_of(ClockDomain::Game)].rate_to = kDefaultGameRate;
}

std::uint64_t TimeSystem::advance(double real_dt_seconds) {
  if (!(real_dt_seconds > 0.0)) {
    return 0;
  }
  // Real always advances at rate 1 and can never pause.
  clocks_[index_of(ClockDomain::Real)].seconds += real_dt_seconds;

  std::uint64_t steps = 0;
  for (std::size_t i = 0; i < kClockDomainCount; ++i) {
    const auto domain = static_cast<ClockDomain>(i);
    if (domain == ClockDomain::Real) {
      continue;
    }
    Clock& clock = clocks_[i];
    if (clock.paused) {
      continue;
    }
    if (domain == ClockDomain::Simulation) {
      // Fixed-step accumulator, decoupled from the Game rate: the
      // simulation advances by its own rate, quantized into steps.
      const long double sim_dt = clock.integrate(real_dt_seconds);
      // The step size is re-read every iteration: a step callback may
      // perform a coordinated step-size change (ADR-0012 section 3
      // safe-switch flow), which takes effect from the next step
      // within this same advance. The accumulator runs in long double
      // during the loop so repeated subtraction cannot drift the
      // step count (1.0 s at 1/60 must yield exactly 60 steps); with
      // a constant step this is floor(accumulator / step), capped by
      // the spiral clamp.
      long double accumulator = static_cast<long double>(sim_accumulator_) + sim_dt;
      std::uint64_t executed = 0;
      while (executed < sim_max_steps_) {
        const long double step = static_cast<long double>(sim_step_);
        // MSVC long double is 64-bit, so repeated subtraction of a step
        // like 1/60 drifts below the step on the final iteration
        // (1.0 s would yield 59 steps). Tolerate sub-nanosecond drift.
        if (accumulator + 1e-9L < step) break;
        accumulator -= step;
        if (accumulator < 0.0L) accumulator = 0.0L;
        sim_accumulator_ = static_cast<double>(accumulator);
        clock.seconds += sim_step_;
        ++sim_steps_total_;
        ++steps;
        ++executed;
        if (sim_callback_) {
          sim_callback_(sim_steps_total_ - 1, sim_step_);
        }
      }
      sim_accumulator_ = static_cast<double>(accumulator);
      if (sim_accumulator_ >= sim_step_) {
        // Spiral clamp bound hit: account the excess as dropped time.
        sim_dropped_ += sim_accumulator_;
        sim_accumulator_ = 0.0;
      }
      continue;
    }
    clock.seconds += clock.integrate(real_dt_seconds);
  }
  return steps;
}

std::uint64_t TimeSystem::tick(const IRealTimeSource& source) {
  const double now = source.now_seconds();
  if (!source_primed_) {
    last_source_now_ = now;
    source_primed_ = true;
    return 0;
  }
  const double dt = now - last_source_now_;
  last_source_now_ = now;
  return advance(dt);
}

double TimeSystem::seconds(ClockDomain domain) const {
  return static_cast<double>(clocks_[index_of(domain)].seconds);
}

double TimeSystem::rate(ClockDomain domain) const {
  return clocks_[index_of(domain)].current_rate();
}

double TimeSystem::target_rate(ClockDomain domain) const {
  return clocks_[index_of(domain)].rate_to;
}

bool TimeSystem::paused(ClockDomain domain) const {
  return clocks_[index_of(domain)].paused;
}

Status TimeSystem::set_rate(ClockDomain domain, double rate, double transition_seconds) {
  if (domain == ClockDomain::Real) {
    return make_error(ErrorCode::InvalidArgument, "Real clock rate is locked to 1");
  }
  if (domain == ClockDomain::Audio) {
    return make_error(ErrorCode::InvalidArgument,
                      "Audio clock advances at real rate; sample playback is never scaled");
  }
  if (!std::isfinite(rate) || rate < 0.0) {
    return make_error(ErrorCode::InvalidArgument, "clock rate must be finite and >= 0");
  }
  if (!std::isfinite(transition_seconds) || transition_seconds < 0.0) {
    return make_error(ErrorCode::InvalidArgument, "transition must be finite and >= 0");
  }
  Clock& clock = clocks_[index_of(domain)];
  clock.rate_from = clock.current_rate();
  clock.rate_to = rate;
  clock.transition_elapsed = 0.0;
  clock.transition_duration = transition_seconds;
  if (transition_seconds <= 0.0) {
    clock.rate_from = rate;
  }
  return ok_status();
}

Status TimeSystem::set_paused(ClockDomain domain, bool paused) {
  if (domain == ClockDomain::Real) {
    return make_error(ErrorCode::InvalidArgument, "Real clock can never pause");
  }
  clocks_[index_of(domain)].paused = paused;
  return ok_status();
}

void TimeSystem::set_simulation_step(double step_seconds) {
  if (std::isfinite(step_seconds) && step_seconds > 0.0) {
    sim_step_ = step_seconds;
  }
}

WorldDateTime TimeSystem::game_datetime() const {
  return game_seconds_to_datetime(game_seconds(), start_year_);
}

double TimeSystem::game_day_fraction() const {
  const double day = 86400.0;
  double fraction = std::fmod(game_seconds(), day) / day;
  if (fraction < 0.0) {
    fraction += 1.0;
  }
  return fraction;
}

TimeSnapshot TimeSystem::snapshot() const {
  TimeSnapshot out;
  for (std::size_t i = 0; i < kClockDomainCount; ++i) {
    const Clock& clock = clocks_[i];
    out.clocks[i] = ClockSnapshot{static_cast<double>(clock.seconds), clock.current_rate(),
                                  clock.rate_to, clock.paused, clock.rate_from,
                                  clock.transition_elapsed, clock.transition_duration};
  }
  out.simulation_accumulator = sim_accumulator_;
  out.simulation_step = sim_step_;
  out.simulation_steps_total = sim_steps_total_;
  out.simulation_dropped = sim_dropped_;
  out.start_year = start_year_;
  return out;
}

Status TimeSystem::restore(const TimeSnapshot& snapshot) {
  for (std::size_t i = 0; i < kClockDomainCount; ++i) {
    const ClockSnapshot& saved = snapshot.clocks[i];
    if (!std::isfinite(saved.seconds) || !std::isfinite(saved.rate) ||
        !std::isfinite(saved.target_rate) || saved.rate < 0.0 || saved.target_rate < 0.0) {
      return make_error(ErrorCode::InvalidArgument,
                        "time snapshot has invalid clock values at domain " + std::to_string(i));
    }
  }
  if (!std::isfinite(snapshot.simulation_step) || snapshot.simulation_step <= 0.0 ||
      !std::isfinite(snapshot.simulation_accumulator) || snapshot.simulation_accumulator < 0.0) {
    return make_error(ErrorCode::InvalidArgument, "time snapshot has invalid simulation state");
  }
  for (std::size_t i = 0; i < kClockDomainCount; ++i) {
    const ClockSnapshot& saved = snapshot.clocks[i];
    Clock& clock = clocks_[i];
    clock.seconds = saved.seconds;
    clock.rate_from = saved.transition_from;
    clock.rate_to = saved.target_rate;
    clock.transition_elapsed = saved.transition_elapsed;
    clock.transition_duration = saved.transition_duration;
    clock.paused = saved.paused;
  }
  // Real and Audio are real-rate by construction, whatever the save says.
  clocks_[index_of(ClockDomain::Real)].paused = false;
  clocks_[index_of(ClockDomain::Real)].rate_from = 1.0;
  clocks_[index_of(ClockDomain::Real)].rate_to = 1.0;
  clocks_[index_of(ClockDomain::Audio)].rate_from = 1.0;
  clocks_[index_of(ClockDomain::Audio)].rate_to = 1.0;
  sim_accumulator_ = snapshot.simulation_accumulator;
  sim_step_ = snapshot.simulation_step;
  sim_steps_total_ = snapshot.simulation_steps_total;
  sim_dropped_ = snapshot.simulation_dropped;
  start_year_ = snapshot.start_year;
  return ok_status();
}

}  // namespace wf::world
