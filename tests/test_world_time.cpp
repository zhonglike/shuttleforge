// WEFT TIME tests (WF-M4-002): default 12x conversion, pause semantics
// (Game pause never freezes Real), smooth rate transitions, simulation
// fixed steps decoupled from Game rate, audio real-rate, network
// monotonicity, editor independence, calendar, save/restore, 30-day
// drift bound, determinism via injectable time source.

#include <cmath>

#include "catch_amalgamated.hpp"
#include "weftforge/world/time_system.h"

using namespace wf::world;

TEST_CASE("default game rate is 12x: 5 real minutes = 1 game hour", "[unit][world]") {
  TimeSystem time;
  REQUIRE(time.game_rate() == Catch::Approx(12.0));
  time.advance(60.0);
  REQUIRE(time.game_seconds() == Catch::Approx(720.0));
  REQUIRE(time.seconds(ClockDomain::Real) == Catch::Approx(60.0));
  time.advance(240.0);  // 5 real minutes total
  REQUIRE(time.game_seconds() == Catch::Approx(3600.0));
  const wf::WorldDateTime dt = time.game_datetime();
  REQUIRE(dt.hour == 1);
  REQUIRE(dt.minute == 0);
  REQUIRE(dt.day == 1);
}

TEST_CASE("pausing Game never freezes Real; Real cannot pause", "[unit][world]") {
  TimeSystem time;
  time.pause_game();
  time.advance(10.0);
  REQUIRE(time.game_seconds() == Catch::Approx(0.0));
  REQUIRE(time.seconds(ClockDomain::Real) == Catch::Approx(10.0));
  REQUIRE(time.seconds(ClockDomain::Network) == Catch::Approx(10.0));
  REQUIRE(!time.set_paused(ClockDomain::Real, true).ok());
  REQUIRE(!time.set_rate(ClockDomain::Real, 2.0).ok());
  time.resume_game();
  time.advance(10.0);
  REQUIRE(time.game_seconds() == Catch::Approx(120.0));
}

TEST_CASE("rate transitions are smooth and integrated time never jumps", "[unit][world]") {
  TimeSystem time;
  REQUIRE(time.set_game_rate(24.0, 2.0).ok());  // ramp 12 -> 24 over 2 s
  double previous = time.game_seconds();
  for (int i = 0; i < 40; ++i) {
    time.advance(0.1);
    const double now = time.game_seconds();
    REQUIRE(now >= previous);  // monotonic, no jumps backward
    previous = now;
  }
  // Integral of the 2 s ramp (avg 18) + 2 s at 24 = 36 + 48 = 84.
  REQUIRE(time.game_seconds() == Catch::Approx(84.0).epsilon(1e-9));
  REQUIRE(time.game_rate() == Catch::Approx(24.0));
  // Slow motion and custom rates.
  REQUIRE(time.set_game_rate(0.5).ok());
  time.advance(10.0);
  REQUIRE(time.game_seconds() == Catch::Approx(89.0));
  REQUIRE(!time.set_game_rate(-1.0).ok());
}

TEST_CASE("simulation fixed steps are decoupled from the Game rate", "[unit][world]") {
  TimeSystem time;
  time.set_simulation_step(1.0 / 60.0);
  time.set_max_simulation_steps(1000);
  int callbacks = 0;
  time.set_simulation_step_callback(
      [&](std::uint64_t, double step) {
        ++callbacks;
        REQUIRE(step == Catch::Approx(1.0 / 60.0));
      });
  // Game at 12x must not multiply simulation steps.
  const std::uint64_t steps = time.advance(1.0);
  REQUIRE(steps == 60);
  REQUIRE(callbacks == 60);
  REQUIRE(time.seconds(ClockDomain::Simulation) == Catch::Approx(1.0));
  REQUIRE(time.game_seconds() == Catch::Approx(12.0));

  // Spiral protection: a huge delta clamps steps and accounts drops.
  time.set_max_simulation_steps(8);
  const std::uint64_t clamped = time.advance(10.0);
  REQUIRE(clamped == 8);
  REQUIRE(time.simulation_dropped_seconds() > 9.0);
  REQUIRE(time.simulation_accumulator() < time.simulation_step() + 1e-9);
}

TEST_CASE("audio advances at real rate; only event scheduling scales", "[unit][world]") {
  TimeSystem time;
  REQUIRE(!time.set_rate(ClockDomain::Audio, 12.0).ok());
  time.advance(60.0);
  REQUIRE(time.seconds(ClockDomain::Audio) == Catch::Approx(60.0));
  REQUIRE(time.audio_event_time_scale() == Catch::Approx(12.0));
  REQUIRE(time.set_game_rate(1.0).ok());
  REQUIRE(time.audio_event_time_scale() == Catch::Approx(1.0));
}

TEST_CASE("network clock is monotonic and independent", "[unit][world]") {
  TimeSystem time;
  double previous = 0.0;
  time.pause_game();
  REQUIRE(time.set_paused(ClockDomain::Editor, true).ok());
  for (int i = 0; i < 100; ++i) {
    time.advance(0.37);
    const double network = time.seconds(ClockDomain::Network);
    REQUIRE(network >= previous);
    previous = network;
  }
  REQUIRE(previous == Catch::Approx(37.0));
}

TEST_CASE("editor pause is independent of game pause", "[unit][world]") {
  TimeSystem time;
  REQUIRE(time.set_paused(ClockDomain::Editor, true).ok());
  time.advance(5.0);
  REQUIRE(time.seconds(ClockDomain::Editor) == Catch::Approx(0.0));
  REQUIRE(time.game_seconds() == Catch::Approx(60.0));
  REQUIRE(time.set_paused(ClockDomain::Editor, false).ok());
  time.pause_game();
  time.advance(5.0);
  REQUIRE(time.seconds(ClockDomain::Editor) == Catch::Approx(5.0));
  REQUIRE(time.game_seconds() == Catch::Approx(60.0));
}

TEST_CASE("calendar conversion and day fraction", "[unit][world]") {
  TimeSystem time;
  REQUIRE(time.set_game_rate(1.0).ok());
  time.advance(86400.0 * 2.0 + 3600.0 * 13.0 + 60.0 * 30.0 + 15.0);
  const wf::WorldDateTime dt = time.game_datetime();
  REQUIRE(dt.day == 3);
  REQUIRE(dt.hour == 13);
  REQUIRE(dt.minute == 30);
  REQUIRE(dt.second == Catch::Approx(15.0));
  REQUIRE(time.game_day_fraction() ==
          Catch::Approx((13.0 * 3600.0 + 30.0 * 60.0 + 15.0) / 86400.0));
  // Leap year: 2028 is a leap year; day 60 of 2028 is Feb 29.
  TimeSystem leap;
  leap.set_start_year(2028);
  REQUIRE(leap.set_game_rate(1.0).ok());
  leap.advance(86400.0 * 59.0);
  const wf::WorldDateTime feb29 = leap.game_datetime();
  REQUIRE(feb29.month == 2);
  REQUIRE(feb29.day == 29);
}

TEST_CASE("time snapshot save/restore is consistent", "[unit][world]") {
  TimeSystem time;
  REQUIRE(time.set_game_rate(24.0, 4.0).ok());
  time.advance(3.0);
  const TimeSnapshot snapshot = time.snapshot();
  const double game_at_snapshot = time.game_seconds();

  TimeSystem restored;
  REQUIRE(restored.restore(snapshot).ok());
  REQUIRE(restored.game_seconds() == Catch::Approx(game_at_snapshot));
  REQUIRE(restored.target_rate(ClockDomain::Game) == Catch::Approx(24.0));
  // Both continue identically from the snapshot point: the rate ramp
  // state is persisted, so restored time evolution matches exactly.
  time.advance(10.0);
  restored.advance(10.0);
  REQUIRE(restored.game_seconds() == Catch::Approx(time.game_seconds()).epsilon(1e-12));
  REQUIRE(restored.seconds(ClockDomain::Real) ==
          Catch::Approx(time.seconds(ClockDomain::Real)));

  TimeSnapshot invalid = snapshot;
  invalid.clocks[1].rate = -3.0;
  REQUIRE(!restored.restore(invalid).ok());
}

TEST_CASE("30 game days of 12x time accumulate without drift", "[unit][world]") {
  TimeSystem time;
  // 30 game days at 12x = 216000 real seconds; step in 0.1 s slices
  // (inexact binary fraction) to stress accumulation.
  for (int i = 0; i < 2160000; ++i) {
    time.advance(0.1);
  }
  const double expected = 30.0 * 86400.0;
  REQUIRE(std::abs(time.game_seconds() - expected) / expected < 1e-9);
  const wf::WorldDateTime dt = time.game_datetime();
  REQUIRE(dt.day == 31);
  REQUIRE(dt.month == 1);
}

TEST_CASE("injectable time source makes advance deterministic", "[unit][world]") {
  ManualTimeSource source;
  TimeSystem a;
  TimeSystem b;
  REQUIRE(a.tick(source) == 0);  // priming tick
  REQUIRE(b.tick(source) == 0);
  for (int i = 0; i < 500; ++i) {
    source.advance(0.016);
    a.tick(source);
    b.tick(source);
  }
  REQUIRE(a.game_seconds() == b.game_seconds());
  REQUIRE(a.simulation_steps_total() == b.simulation_steps_total());
  REQUIRE(a.game_seconds() == Catch::Approx(500.0 * 0.016 * 12.0));
}
