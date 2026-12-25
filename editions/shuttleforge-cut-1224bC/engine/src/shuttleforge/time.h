#pragma once

// WEFTFORGE core: time system (WEFT TIME foundation).
//
// Multiple independent clocks: real (wall/monotonic), game world time and
// simulation time. Default game rate: 5 real minutes = 1 game hour, i.e.
// game time runs 12x real time. The rate is configurable, never hard-coded
// as the only option. Later milestones add animation/audio/network/cinematic
// clocks on this foundation.

#include <chrono>
#include <cstdint>

namespace wf {

// Default game-time rate: game seconds per real second (12x).
inline constexpr double kDefaultGameRate = 12.0;

class MonotonicClock {
 public:
  MonotonicClock() : epoch_(std::chrono::steady_clock::now()) {}

  // Seconds since this clock was constructed (monotonic, never goes back).
  double now_seconds() const {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - epoch_).count();
  }

 private:
  std::chrono::steady_clock::time_point epoch_;
};

class GameClock {
 public:
  explicit GameClock(double rate = kDefaultGameRate) : rate_(rate) {}

  double rate() const { return rate_; }
  void set_rate(double rate) { rate_ = rate; }

  bool paused() const { return paused_; }
  void pause() { paused_ = true; }
  void resume() { paused_ = false; }

  double game_seconds() const { return game_seconds_; }
  void set_game_seconds(double seconds) { game_seconds_ = seconds; }

  // Advances game time by a real-time delta scaled by the current rate.
  // No-op while paused.
  void advance(double real_dt_seconds) {
    if (!paused_) {
      game_seconds_ += real_dt_seconds * rate_;
    }
  }

  // Jumps game time forward (or backward with a negative delta) by an exact
  // amount, regardless of pause state. Used for fast-forward by hours/years.
  void fast_forward(double game_seconds_delta) { game_seconds_ += game_seconds_delta; }

 private:
  double rate_;
  double game_seconds_ = 0.0;
  bool paused_ = false;
};

struct WorldDateTime {
  int year = 2026;
  int month = 1;    // 1-12
  int day = 1;      // 1-31
  int hour = 0;     // 0-23
  int minute = 0;   // 0-59
  double second = 0.0;
};

// Converts accumulated game seconds (0 = start_year-01-01 00:00:00) into a
// civil date/time using the proleptic Gregorian calendar.
WorldDateTime game_seconds_to_datetime(double game_seconds, int start_year = 2026);

class TimeSystem {
 public:
  TimeSystem() = default;

  // Advances all clocks by the real time elapsed since the previous tick.
  void tick();

  double real_dt() const { return last_real_dt_; }
  double real_seconds() const { return real_.now_seconds(); }

  GameClock& game() { return game_; }
  const GameClock& game() const { return game_; }

  GameClock& simulation() { return simulation_; }
  const GameClock& simulation() const { return simulation_; }

  WorldDateTime world_datetime(int start_year = 2026) const {
    return game_seconds_to_datetime(game_.game_seconds(), start_year);
  }

 private:
  MonotonicClock real_;
  GameClock game_;
  GameClock simulation_{1.0};
  double last_tick_real_ = 0.0;
  double last_real_dt_ = 0.0;
  bool first_tick_ = true;
};

}  // namespace wf
