// WF-M7 batch5 framework tests: Racing basic loop (Q6).
#include "catch_amalgamated.hpp"

#include <chrono>
#include <cmath>
#include <vector>

#include "weftforge/framework/racing.h"

using namespace wf::framework;
namespace {
constexpr double kPi = 3.14159265358979323846;
Track circular_track(double radius, int gates) {
  std::vector<TrackGate> g;
  for (int i = 0; i < gates; ++i) {
    const double a = 2 * kPi * i / gates;
    g.push_back({radius * std::cos(a), radius * std::sin(a)});
  }
  return Track(g, 12.0);
}
// Pure-pursuit driver toward the next gate.
DriverInput drive_toward(const Vehicle& v, const TrackGate& gate,
                         double target_speed) {
  const VehicleState& s = v.state();
  const double desired = std::atan2(gate.z - s.z, gate.x - s.x);
  double err = desired - s.heading_rad;
  while (err > kPi) err -= 2 * kPi;
  while (err < -kPi) err += 2 * kPi;
  DriverInput in;
  in.steer = std::clamp(err * 1.5, -1.0, 1.0);
  const double speed = s.forward_speed_mps();
  in.throttle = speed < target_speed ? 1.0 : 0.0;
  in.brake = speed > target_speed + 4.0 ? 0.7 : 0.0;
  return in;
}
}  // namespace

TEST_CASE("racing vehicle accelerates brakes and reaches drag limit",
          "[framework][m7]") {
  Vehicle v(VehicleTuning{});
  DriverInput full;
  full.throttle = 1.0;
  double prev = 0.0;
  for (int i = 0; i < 600; ++i) {  // 10 s
    auto t = v.step(full, 1.0 / 60.0);
    REQUIRE(t.ok());
    REQUIRE(v.state().forward_speed_mps() >= prev - 1e-9);
    prev = v.state().forward_speed_mps();
  }
  const double speed_10s = prev;
  REQUIRE(speed_10s > 30.0);
  for (int i = 0; i < 3600; ++i) REQUIRE(v.step(full, 1.0 / 60.0).ok());
  const double top = v.state().forward_speed_mps();
  REQUIRE(top > speed_10s);
  REQUIRE(top < 90.0);  // drag-limited, not unbounded
  DriverInput brake;
  brake.brake = 1.0;
  for (int i = 0; i < 600; ++i) REQUIRE(v.step(brake, 1.0 / 60.0).ok());
  REQUIRE(v.state().forward_speed_mps() < 2.0);
}

TEST_CASE("racing steering turns and grip limit slides", "[framework][m7]") {
  Vehicle v(VehicleTuning{});
  DriverInput in;
  in.throttle = 1.0;
  for (int i = 0; i < 300; ++i) REQUIRE(v.step(in, 1.0 / 60.0).ok());
  in.steer = 1.0;
  bool slid = false;
  const double heading0 = v.state().heading_rad;
  for (int i = 0; i < 180; ++i) {
    auto t = v.step(in, 1.0 / 60.0);
    REQUIRE(t.ok());
    slid = slid || t.value().sliding;
  }
  REQUIRE(v.state().heading_rad > heading0 + 0.5);
  REQUIRE(slid);  // full lock at speed exceeds friction circle

  // More grip -> fewer sliding steps in the same maneuver
  // from the same initial speed.
  auto sliding_steps = [](double mu) {
    VehicleTuning tuning;
    tuning.grip_mu = mu;
    Vehicle car(tuning);
    VehicleState state;
    state.vx = 30.0;
    car.reset_state(state);
    DriverInput drive;
    drive.throttle = 0.5;
    drive.steer = 0.8;
    int steps = 0;
    for (int i = 0; i < 180; ++i) {
      auto t = car.step(drive, 1.0 / 60.0);
      if (t.ok() && t.value().sliding) ++steps;
    }
    return steps;
  };
  REQUIRE(sliding_steps(1.8) < sliding_steps(0.5));
}

TEST_CASE("racing tuning validation and effect", "[framework][m7]") {
  Vehicle v(VehicleTuning{});
  VehicleTuning bad;
  bad.grip_mu = 5.0;
  REQUIRE_FALSE(v.apply_tuning(bad).ok());
  REQUIRE(v.tuning().grip_mu == VehicleTuning{}.grip_mu);  // untouched
  DriverInput invalid;
  invalid.throttle = 2.0;
  REQUIRE_FALSE(v.step(invalid, 1.0 / 60.0).ok());
  REQUIRE_FALSE(v.step(DriverInput{}, 0.0).ok());

  auto speed_after = [](double force) {
    VehicleTuning tuning;
    tuning.engine_force_n = force;
    Vehicle car(tuning);
    DriverInput in;
    in.throttle = 1.0;
    for (int i = 0; i < 300; ++i) car.step(in, 1.0 / 60.0);
    return car.state().forward_speed_mps();
  };
  REQUIRE(speed_after(20000.0) > speed_after(5000.0) + 5.0);
  v.reset_tuning();
  REQUIRE(v.tuning().engine_force_n == VehicleTuning{}.engine_force_n);
}

TEST_CASE("racing lap loop completes with sector timing",
          "[framework][m7]") {
  Track track = circular_track(120.0, 8);
  REQUIRE(track.validate().ok());
  REQUIRE(track.length_m() > 700.0);
  REQUIRE(track.length_m() < 760.0);
  Vehicle v(VehicleTuning{});
  VehicleState start;
  start.x = 120.0;
  start.heading_rad = kPi / 2.0;
  v.reset_state(start);
  LapTimer timer(track);
  // Start on gate 0; first update crosses it.
  for (int i = 0; i < 60 * 180 && timer.progress().laps_completed < 1; ++i) {
    const TrackGate& gate = track.gate(timer.progress().next_gate);
    auto t = v.step(drive_toward(v, gate, 26.0), 1.0 / 60.0);
    REQUIRE(t.ok());
    timer.update(v.state().x, v.state().z, 1.0 / 60.0);
  }
  REQUIRE(timer.progress().laps_completed == 1);
  REQUIRE(timer.progress().best_lap_s > 15.0);
  REQUIRE(timer.progress().best_lap_s < 90.0);
  REQUIRE(timer.progress().sector_times_s.size() == 8);
  INFO("lap_s=" << timer.progress().best_lap_s);
}

TEST_CASE("racing determinism and step benchmark", "[framework][m7]") {
  auto run = []() {
    Vehicle v(VehicleTuning{});
    DriverInput in;
    in.throttle = 0.9;
    for (int i = 0; i < 10000; ++i) {
      in.steer = std::sin(i * 0.01) * 0.6;
      v.step(in, 1.0 / 60.0);
    }
    return v.state();
  };
  const auto started = std::chrono::steady_clock::now();
  const VehicleState a = run();
  const double ms = std::chrono::duration<double, std::milli>(
                        std::chrono::steady_clock::now() - started)
                        .count();
  const VehicleState b = run();
  REQUIRE(a.x == b.x);
  REQUIRE(a.z == b.z);
  REQUIRE(a.heading_rad == b.heading_rad);
  INFO("racing 10000 steps ms=" << ms << " (VM relative cost)");
  REQUIRE(ms < 5000.0);
}
