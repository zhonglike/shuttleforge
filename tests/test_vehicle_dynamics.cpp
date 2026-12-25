// Vehicle dynamics tests (2026-12-25). Arcade four-wheel
// layer; driving feel / real terrain NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <vector>

#include "weftforge/physics/vehicle_dynamics.h"

using namespace wf::physics;

namespace {
constexpr float kDt = 1.0f / 120.0f;
VehicleDriveInput input(float throttle, float brake, float steer,
                        bool hand = false) {
  VehicleDriveInput in;
  in.throttle = throttle;
  in.brake = brake;
  in.steer = steer;
  in.handbrake = hand;
  return in;
}
void run(VehicleDynamics& v, const VehicleDriveInput& in,
         float seconds, const HeightfieldGrid* ground = nullptr) {
  int steps = static_cast<int>(seconds / kDt);
  for (int i = 0; i < steps; ++i)
    REQUIRE(v.step(in, kDt, ground) == VehicleError::None);
}
// Ramp rising toward +x with given slope (rise/run).
HeightfieldGrid make_ramp(float slope) {
  const int nx = 81, nz = 21;
  std::vector<float> h(nx * nz);
  for (int iz = 0; iz < nz; ++iz)
    for (int ix = 0; ix < nx; ++ix)
      h[iz * nx + ix] = slope * (ix - 40) * 1.0f;
  return HeightfieldGrid({-40.0f, 0.0f, -10.0f}, 1.0f, nx, nz, h);
}
}  // namespace

TEST_CASE("vehicle ackermann geometry", "[vehicle4]") {
  AckermannAngles a = ackermann(0.3f, 2.7f, 1.6f);
  REQUIRE(a.inner_rad > a.outer_rad);
  REQUIRE(a.outer_rad > 0.0f);
  float cot_diff = 1.0f / std::tan(a.outer_rad) -
                   1.0f / std::tan(a.inner_rad);
  REQUIRE(std::fabs(cot_diff - 1.6f / 2.7f) < 1e-4f);
  REQUIRE(std::fabs(a.turn_radius_m - 2.7f / std::tan(0.3f)) <
          1e-3f);
  AckermannAngles straight = ackermann(0.0f, 2.7f, 1.6f);
  REQUIRE(straight.inner_rad == 0.0f);
  REQUIRE(std::isinf(straight.turn_radius_m));
  AckermannAngles right = ackermann(-0.3f, 2.7f, 1.6f);
  REQUIRE(right.inner_rad < right.outer_rad);
  REQUIRE(right.inner_rad < 0.0f);
}

TEST_CASE("vehicle suspension static compression settles",
          "[vehicle4]") {
  VehicleParams p;
  // Analytic: front wheel carries cg_front share.
  float expect_f = 1200.0f * 9.81f * 0.52f / (2 * 30000.0f);
  float expect_r = 1200.0f * 9.81f * 0.48f / (2 * 30000.0f);
  REQUIRE(std::fabs(p.static_compression_front_m() - expect_f) <
          1e-6f);
  VehicleDynamics v(p);
  run(v, input(0, 0, 0), 3.0f);
  const auto& t = v.telemetry();
  for (int i = 0; i < 2; ++i) {
    REQUIRE(t.wheels[i].grounded);
    REQUIRE(std::fabs(t.wheels[i].compression_m - expect_f) <
            0.01f);
  }
  for (int i = 2; i < 4; ++i)
    REQUIRE(std::fabs(t.wheels[i].compression_m - expect_r) <
            0.01f);
  REQUIRE(std::fabs(v.velocity().y) < 0.05f);
  REQUIRE(std::fabs(v.position().y - p.rest_height_m()) < 0.02f);
  // Total suspension load balances weight.
  float total = 0.0f;
  for (const auto& w : t.wheels) total += w.load_n;
  REQUIRE(std::fabs(total - 1200.0f * 9.81f) < 300.0f);
}

TEST_CASE("vehicle flat accel and brake distance magnitude",
          "[vehicle4]") {
  VehicleDynamics v;
  run(v, input(0, 0, 0), 1.0f);  // settle
  float x0 = v.position().x;
  run(v, input(1, 0, 0), 5.0f);
  float speed = v.telemetry().forward_mps;
  // 9000N/1200kg = 7.5 m/s^2 gross; drag+rolling trim it.
  REQUIRE(speed > 18.0f);
  REQUIRE(speed < 40.0f);
  REQUIRE(v.position().x - x0 > 60.0f);
  REQUIRE(std::fabs(v.position().z) < 0.5f);
  // Load transfer: accelerating loads the rear axle.
  REQUIRE(v.telemetry().rear_axle_load_n >
          v.telemetry().front_axle_load_n);

  float brake_x0 = v.position().x;
  float brake_v0 = speed;
  run(v, input(0, 1, 0), 6.0f);
  float dist = v.position().x - brake_x0;
  REQUIRE(std::fabs(v.telemetry().forward_mps) < 0.5f);
  // v^2/(2a), a ~ brake 13.3 m/s^2 capped by grip ~9.8:
  // distance magnitude between v^2/40 and v^2/10.
  REQUIRE(dist > brake_v0 * brake_v0 / 40.0f);
  REQUIRE(dist < brake_v0 * brake_v0 / 10.0f);
  // Braking loads the front axle (checked mid-brake in a
  // fresh run).
  VehicleDynamics v2;
  run(v2, input(1, 0, 0), 4.0f);
  run(v2, input(0, 1, 0), 0.3f);
  REQUIRE(v2.telemetry().front_axle_load_n >
          v2.telemetry().rear_axle_load_n);
}

TEST_CASE("vehicle turn radius matches ackermann at low speed",
          "[vehicle4]") {
  VehicleDynamics v;
  run(v, input(0, 0, 0), 1.0f);
  // Gentle throttle + fixed steer; measure heading rate
  // and speed once settled into the turn.
  float steer = 0.5f;  // of max 0.55 rad
  run(v, input(0.25f, 0, steer), 4.0f);
  float vf = v.telemetry().forward_mps;
  float yaw_rate = v.telemetry().yaw_rate_rad_s;
  REQUIRE(vf > 3.0f);
  REQUIRE(yaw_rate > 0.05f);
  float measured_radius = vf / yaw_rate;
  float expected =
      ackermann(steer * 0.55f, 2.7f, 1.6f).turn_radius_m;
  REQUIRE(std::fabs(measured_radius - expected) / expected <
          0.15f);
  // Inner (left) front wheel steers more than outer.
  REQUIRE(v.telemetry().wheels[0].steer_rad >
          v.telemetry().wheels[1].steer_rad);
  REQUIRE(v.telemetry().wheels[2].steer_rad == 0.0f);
}

TEST_CASE("vehicle slope brake hold and rollback",
          "[vehicle4]") {
  HeightfieldGrid ramp = make_ramp(0.25f);  // ~14 degrees
  VehicleDynamics v;
  v.reset({0.0f, 0.25f * 0.0f + VehicleParams{}.rest_height_m(),
           0.0f},
          0.0f);  // facing uphill (+x)
  run(v, input(0, 1, 0), 3.0f, &ramp);
  REQUIRE(v.telemetry().brake_hold);
  REQUIRE(std::fabs(v.position().x) < 0.5f);
  REQUIRE(std::fabs(v.telemetry().forward_mps) < 0.1f);

  // Release brake, no throttle: rolls back downhill.
  VehicleDynamics v2;
  v2.reset({0.0f, VehicleParams{}.rest_height_m(), 0.0f}, 0.0f);
  run(v2, input(0, 1, 0), 1.0f, &ramp);
  run(v2, input(0, 0, 0), 2.0f, &ramp);
  REQUIRE(v2.telemetry().forward_mps < -0.5f);
  REQUIRE(v2.position().x < -0.5f);

  // Full throttle climbs.
  VehicleDynamics v3;
  v3.reset({0.0f, VehicleParams{}.rest_height_m(), 0.0f}, 0.0f);
  run(v3, input(1, 0, 0), 3.0f, &ramp);
  REQUIRE(v3.position().x > 5.0f);
  REQUIRE(v3.position().y > VehicleParams{}.rest_height_m() + 1.0f);
}

TEST_CASE("vehicle wading drag and drowned engine",
          "[vehicle4]") {
  auto drive = [](std::optional<wf::world::WadingSample> w) {
    VehicleDynamics v;
    for (int i = 0; i < 120; ++i) v.step(input(0, 0, 0), kDt);
    for (int i = 0; i < 600; ++i)
      v.step(input(1, 0, 0), kDt, nullptr, w);
    return v;
  };
  VehicleDynamics dry = drive(std::nullopt);
  wf::world::WadingSample shallow;
  shallow.depth_m = 0.4f;
  shallow.drag_factor = 0.6f;
  shallow.passable = true;
  VehicleDynamics wet = drive(shallow);
  REQUIRE(wet.telemetry().forward_mps <
          dry.telemetry().forward_mps - 2.0f);
  REQUIRE(!wet.telemetry().engine_drowned);

  wf::world::WadingSample deep;
  deep.depth_m = 0.9f;  // above intake 0.6
  deep.drag_factor = 1.0f;
  deep.passable = false;
  VehicleDynamics drowned = drive(deep);
  REQUIRE(drowned.telemetry().engine_drowned);
  REQUIRE(drowned.telemetry().forward_mps < 1.0f);
}

TEST_CASE("vehicle handbrake slide and invalid rejects",
          "[vehicle4]") {
  VehicleDynamics v;
  run(v, input(1, 0, 0), 4.0f);
  float speed_before = v.telemetry().speed_mps;
  run(v, input(0, 0, 0.8f, true), 1.0f);
  REQUIRE(v.telemetry().speed_mps < speed_before);
  REQUIRE(std::fabs(v.telemetry().lateral_mps) > 0.1f);

  VehicleDynamics bad;
  REQUIRE(bad.step(input(2, 0, 0), kDt) ==
          VehicleError::InvalidInput);
  REQUIRE(bad.step(input(0, 0, 0), 0.0f) ==
          VehicleError::InvalidDt);
  REQUIRE(bad.step(input(0, 0, 0), 0.5f) ==
          VehicleError::InvalidDt);
  VehicleParams p;
  p.mass_kg = -1.0f;
  VehicleDynamics invalid(p);
  REQUIRE(invalid.step(input(0, 0, 0), kDt) ==
          VehicleError::InvalidParams);
}

TEST_CASE("vehicle deterministic double run hash", "[vehicle4]") {
  auto run_hash = [] {
    HeightfieldGrid ramp = make_ramp(0.1f);
    VehicleDynamics v;
    v.reset({-10.0f, -1.0f + VehicleParams{}.rest_height_m(), 0},
            0.2f);
    for (int i = 0; i < 1200; ++i) {
      float steer = (i / 300) % 2 == 0 ? 0.4f : -0.4f;
      v.step(input(0.8f, 0.0f, steer, i > 900), kDt, &ramp);
    }
    return v.state_hash();
  };
  REQUIRE(run_hash() == run_hash());
}
