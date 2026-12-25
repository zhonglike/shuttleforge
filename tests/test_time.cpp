#include "catch_amalgamated.hpp"
#include "weftforge/core/time.h"

TEST_CASE("game clock default rate is twelve", "[unit]") {
  wf::GameClock clock;
  REQUIRE(clock.rate() == Catch::Approx(12.0));
  clock.advance(300.0);  // 5 real minutes
  REQUIRE(clock.game_seconds() == Catch::Approx(3600.0));  // = 1 game hour
}

TEST_CASE("game clock pause and custom rate", "[unit]") {
  wf::GameClock clock(2.0);
  clock.advance(10.0);
  REQUIRE(clock.game_seconds() == Catch::Approx(20.0));
  clock.pause();
  REQUIRE(clock.paused());
  clock.advance(10.0);
  REQUIRE(clock.game_seconds() == Catch::Approx(20.0));
  clock.resume();
  clock.set_rate(0.5);
  clock.advance(10.0);
  REQUIRE(clock.game_seconds() == Catch::Approx(25.0));
}

TEST_CASE("game clock fast forward years", "[unit]") {
  wf::GameClock clock;
  clock.fast_forward(86400.0 * 365.0);
  REQUIRE(clock.game_seconds() == Catch::Approx(86400.0 * 365.0));
}

TEST_CASE("datetime epoch and day rollover", "[unit]") {
  const auto epoch = wf::game_seconds_to_datetime(0.0);
  REQUIRE(epoch.year == 2026);
  REQUIRE(epoch.month == 1);
  REQUIRE(epoch.day == 1);
  REQUIRE(epoch.hour == 0);
  REQUIRE(epoch.minute == 0);

  const auto next_day = wf::game_seconds_to_datetime(86400.0);
  REQUIRE(next_day.year == 2026);
  REQUIRE(next_day.month == 1);
  REQUIRE(next_day.day == 2);

  const auto noon = wf::game_seconds_to_datetime(12.0 * 3600.0 + 30.0 * 60.0 + 15.0);
  REQUIRE(noon.hour == 12);
  REQUIRE(noon.minute == 30);
  REQUIRE(noon.second == Catch::Approx(15.0));
}

TEST_CASE("datetime leap year", "[unit]") {
  const auto leap = wf::game_seconds_to_datetime(789.0 * 86400.0);
  REQUIRE(leap.year == 2028);
  REQUIRE(leap.month == 2);
  REQUIRE(leap.day == 29);

  const auto new_year = wf::game_seconds_to_datetime(365.0 * 86400.0);
  REQUIRE(new_year.year == 2027);
  REQUIRE(new_year.month == 1);
  REQUIRE(new_year.day == 1);
}

TEST_CASE("time system tick advances game clock", "[unit]") {
  wf::TimeSystem time;
  time.tick();
  REQUIRE(time.real_dt() == Catch::Approx(0.0));
  REQUIRE(time.game().game_seconds() == Catch::Approx(0.0));
  time.game().advance(1.0);
  REQUIRE(time.game().game_seconds() == Catch::Approx(12.0));
  const auto dt = time.world_datetime();
  REQUIRE(dt.year == 2026);
  REQUIRE(dt.hour == 0);
  REQUIRE(dt.minute == 0);
  REQUIRE(dt.second == Catch::Approx(12.0));
}
