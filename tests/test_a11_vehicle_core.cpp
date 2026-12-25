// A11 vehicle skeleton V1-V10 subset (PROPOSED, not formal).
#include "catch_amalgamated.hpp"
#include <cmath>
#include "weftforge/framework/vehicle_core.h"
using namespace wf::framework;
namespace {
VehicleCore make(VehicleMedium m) {
  VehicleCoreState s; s.id = 7; s.medium = m; VehicleCore v(s);
  REQUIRE(v.enter(42, 1.0).ok()); return v;
}
VehicleInputExt throttle(double t) { VehicleInputExt i; i.base.throttle = t; return i; }
}  // namespace
TEST_CASE("a11 land moves, empty/paused frozen (V1/V5)", "[a11]") {
  auto v = make(VehicleMedium::Land);
  for (int i = 0; i < 240; ++i) REQUIRE(v.step(throttle(1), 1.0 / 60).ok());
  REQUIRE(v.state().x > 1.0);
  double x = v.state().x; v.set_paused(true);
  REQUIRE(v.step(throttle(1), 1.0 / 60).ok()); REQUIRE(v.state().x == x);
  v.set_paused(false); REQUIRE(v.exit_vehicle(42).ok());
  REQUIRE(v.step(throttle(1), 1.0 / 60).ok()); REQUIRE(v.state().x == x);
  REQUIRE(!v.enter(9, 99.0).ok()); REQUIRE(v.enter(9, 1.0).ok());
  REQUIRE(!v.enter(10, 1.0).ok());
}
TEST_CASE("a11 water settles, air climbs with lift (V3/V4)", "[a11]") {
  auto w = make(VehicleMedium::Water);
  for (int i = 0; i < 600; ++i) REQUIRE(w.step(throttle(0.5), 1.0 / 60, 0, 0, i / 60.0).ok());
  REQUIRE(std::abs(w.state().y) < 0.5); REQUIRE(w.state().x > 0.5);
  VehicleCoreState s; s.medium = VehicleMedium::Air; s.y = 10; s.vx = 30;
  VehicleCore a(s); REQUIRE(a.enter(1, 0).ok());
  auto in = throttle(1); in.lift = 1;
  for (int i = 0; i < 300; ++i) REQUIRE(a.step(in, 1.0 / 60).ok());
  REQUIRE(a.state().y > 10.0);
}
TEST_CASE("a11 save roundtrip + corrupt reject + camera (V6/V7/V8)", "[a11]") {
  auto v = make(VehicleMedium::Water);
  for (int i = 0; i < 60; ++i) v.step(throttle(1), 1.0 / 60, 0, 0, i / 60.0);
  auto bytes = v.serialize_save();
  VehicleCoreState s; VehicleCore u(s);
  REQUIRE(u.load_save(bytes).ok());
  REQUIRE(u.state().x == v.state().x); REQUIRE(u.state().medium == VehicleMedium::Water);
  auto bad = bytes; bad[20] ^= 0xff;
  double x = u.state().x; REQUIRE(!u.load_save(bad).ok()); REQUIRE(u.state().x == x);
  double cx, cy, cz; v.camera_anchor(VehicleCameraMode::Chase, cx, cy, cz);
  REQUIRE(cy > v.state().y);
  // determinism: same inputs twice
  auto w1 = make(VehicleMedium::Air), w2 = make(VehicleMedium::Air);
  for (int i = 0; i < 120; ++i) { w1.step(throttle(1), 1.0 / 60); w2.step(throttle(1), 1.0 / 60); }
  REQUIRE(w1.state().x == w2.state().x); REQUIRE(w1.state().y == w2.state().y);
}
