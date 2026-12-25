// Shallow-water data layer tests (2026-12-25).
// Diffusive-wave simplification; rendering/GPU/swimming
// NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <vector>

#include "weftforge/world/shallow_water.h"

using namespace wf::world;

namespace {
std::vector<float> flat_bed(int nx, int nz, float h) {
  return std::vector<float>(static_cast<std::size_t>(nx) * nz, h);
}
bool finite_nonneg(const ShallowWater& w) {
  for (int iz = 0; iz < w.nz(); ++iz)
    for (int ix = 0; ix < w.nx(); ++ix) {
      float d = w.depth_at_index(ix, iz);
      if (!std::isfinite(d) || d < 0.0f) return false;
    }
  return true;
}
}  // namespace

TEST_CASE("pond in a bowl levels out and conserves volume",
          "[water]") {
  const int n = 21;
  std::vector<float> bed(n * n);
  for (int iz = 0; iz < n; ++iz)
    for (int ix = 0; ix < n; ++ix) {
      float dx = ix - 10.0f, dz = iz - 10.0f;
      bed[iz * n + ix] = 0.02f * (dx * dx + dz * dz);
    }
  ShallowWater w(0, 0, 1.0f, n, n, bed);
  REQUIRE(w.valid());
  // Dump water in one corner of the bowl.
  for (int iz = 8; iz <= 12; ++iz)
    for (int ix = 8; ix <= 10; ++ix)
      REQUIRE(w.set_depth(ix, iz, 0.8f) == WaterError::None);
  double v0 = w.total_volume_m3();
  REQUIRE(v0 > 0.0);
  for (int i = 0; i < 3000; ++i)
    REQUIRE(w.step(1.0f / 30.0f) == WaterError::None);
  REQUIRE(finite_nonneg(w));
  // Closed system: volume conserved to float dust.
  REQUIRE(std::fabs(w.total_volume_m3() - v0) < 1e-3);
  REQUIRE(std::fabs(w.accounting().balance_residual_m3) < 1e-3);
  // Wet cells share one surface level (spread < 2 cm).
  float lo = 1e9f, hi = -1e9f;
  int wet = 0;
  for (int iz = 0; iz < n; ++iz)
    for (int ix = 0; ix < n; ++ix)
      if (w.depth_at_index(ix, iz) > 0.01f) {
        float s = w.surface_at_index(ix, iz);
        lo = std::min(lo, s);
        hi = std::max(hi, s);
        ++wet;
      }
  REQUIRE(wet > 20);
  REQUIRE(hi - lo < 0.02f);
}

TEST_CASE("slope flow runs downhill, spring feeds a stream",
          "[water]") {
  const int nx = 40, nz = 9;
  std::vector<float> bed(nx * nz);
  for (int iz = 0; iz < nz; ++iz)
    for (int ix = 0; ix < nx; ++ix)
      // Slope down +x with a shallow channel at iz=4.
      bed[iz * nx + ix] =
          4.0f - 0.1f * ix + 0.15f * std::abs(iz - 4);
  ShallowWater w(0, 0, 1.0f, nx, nz, bed,
                 /*open_boundary=*/true);
  REQUIRE(w.add_source({1, 4, 0.2f}) == WaterError::None);
  REQUIRE(w.add_source({-1, 4, 0.05f}) ==
          WaterError::InvalidSource);
  REQUIRE(w.add_source({1, 4, -1.0f}) ==
          WaterError::InvalidSource);
  for (int i = 0; i < 3600; ++i) w.step(1.0f / 30.0f);
  REQUIRE(finite_nonneg(w));
  // Water reached the low end and left through the edge.
  REQUIRE(w.accounting().spring_in_m3 > 5.0);
  REQUIRE(w.accounting().boundary_out_m3 > 0.0);
  REQUIRE(std::fabs(w.accounting().balance_residual_m3) < 1e-2);
  // Channel carries water mid-slope, flowing +x.
  auto mid = w.wading_at(20.0f, 4.0f);
  REQUIRE(mid.has_value());
  REQUIRE(mid->depth_m > 0.005f);
  auto vel = w.flow_velocity(20.0f, 4.0f);
  REQUIRE(vel.has_value());
  REQUIRE(vel->x > 0.0f);
  // Banks above the channel stay (nearly) dry.
  REQUIRE(w.depth_at_index(20, 0) < mid->depth_m);
}

TEST_CASE("rain evaporation accounting closes", "[water]") {
  ShallowWater w(0, 0, 2.0f, 10, 10, flat_bed(10, 10, 0.0f));
  // 36 mm/h for 100 s over 20x20 m = 0.001m * 400m2.
  for (int i = 0; i < 100; ++i)
    REQUIRE(w.step(1.0f, 36.0f, 0.0f) == WaterError::None);
  auto a = w.accounting();
  REQUIRE(std::fabs(a.rain_in_m3 - 0.4) < 0.01);
  REQUIRE(std::fabs(w.total_volume_m3() - 0.4) < 0.01);
  REQUIRE(std::fabs(a.balance_residual_m3) < 1e-3);
  // Evaporation removes, floors at dry, still accounted.
  for (int i = 0; i < 200; ++i) w.step(1.0f, 0.0f, 36.0f);
  REQUIRE(w.max_depth_m() == 0.0f);
  a = w.accounting();
  REQUIRE(std::fabs(a.evaporation_out_m3 - 0.4) < 0.01);
  REQUIRE(std::fabs(a.balance_residual_m3) < 1e-3);
  REQUIRE(w.step(0.0f) == WaterError::InvalidDt);
  REQUIRE(w.step(1.0f, -1.0f) == WaterError::InvalidRate);
}

TEST_CASE("extreme rain stays stable, 600-step hash stable",
          "[water]") {
  auto run = [] {
    const int n = 24;
    std::vector<float> bed(n * n);
    for (int iz = 0; iz < n; ++iz)
      for (int ix = 0; ix < n; ++ix)
        bed[iz * n + ix] =
            0.3f * std::sin(ix * 0.4f) * std::cos(iz * 0.3f);
    ShallowWater w(0, 0, 1.0f, n, n, bed, true);
    w.add_source({2, 2, 2.0f});  // violent spring
    for (int i = 0; i < 600; ++i)
      w.step(1.0f / 60.0f, 500.0f, 0.0f);  // absurd rain
    return w;
  };
  ShallowWater a = run();
  ShallowWater b = run();
  REQUIRE(finite_nonneg(a));
  REQUIRE(a.max_depth_m() < 5.0f);
  REQUIRE(a.state_hash() == b.state_hash());
  REQUIRE(std::fabs(a.accounting().balance_residual_m3) < 0.05);
}

TEST_CASE("wading buoyancy queries and off-grid honesty",
          "[water]") {
  ShallowWater w(0, 0, 1.0f, 8, 8, flat_bed(8, 8, 1.0f));
  for (int iz = 0; iz < 8; ++iz)
    for (int ix = 0; ix < 8; ++ix) w.set_depth(ix, iz, 0.5f);
  auto wad = w.wading_at(3.5f, 3.5f);
  REQUIRE(wad.has_value());
  REQUIRE(std::fabs(wad->depth_m - 0.5f) < 1e-4f);
  REQUIRE(wad->passable);
  REQUIRE(wad->drag_factor > 0.3f);
  auto surf = w.surface_at(3.5f, 3.5f);
  REQUIRE(surf.has_value());
  REQUIRE(std::fabs(*surf - 1.5f) < 1e-4f);
  // Light body half-submerged floats up harder than g.
  auto buoy = w.buoyancy_at(3.5f, 3.5f, 1.0f, 0.4f);
  REQUIRE(buoy.has_value());
  REQUIRE(std::fabs(buoy->submerged_fraction - 0.5f) < 1e-4f);
  REQUIRE(buoy->buoyancy_accel_ms2 > 9.81f);
  // Deep water is not passable wading.
  for (int iz = 0; iz < 8; ++iz)
    for (int ix = 0; ix < 8; ++ix) w.set_depth(ix, iz, 1.6f);
  REQUIRE(!w.wading_at(3.5f, 3.5f)->passable);
  // Off-grid: nullopt, never fake dry ground.
  REQUIRE(!w.depth_at(-5.0f, 3.0f).has_value());
  REQUIRE(!w.wading_at(100.0f, 3.0f).has_value());
  REQUIRE(!w.buoyancy_at(3.0f, 3.0f, 0.0f).has_value());
  // Invalid config rejected by name.
  ShallowWater bad(0, 0, 0.0f, 4, 4, flat_bed(4, 4, 0.0f));
  REQUIRE(!bad.valid());
  REQUIRE(bad.step(0.1f) == WaterError::InvalidConfig);
  ShallowWater mismatch(0, 0, 1.0f, 4, 4, flat_bed(3, 3, 0.0f));
  REQUIRE(!mismatch.valid());
}

TEST_CASE("water adopts P3 heightfield bed", "[water]") {
  std::vector<float> heights(16 * 16);
  for (int iz = 0; iz < 16; ++iz)
    for (int ix = 0; ix < 16; ++ix)
      heights[iz * 16 + ix] = 0.05f * ix;
  wf::physics::HeightfieldGrid ground({10.0f, 0.0f, 20.0f},
                                      2.0f, 16, 16, heights);
  REQUIRE(ground.valid());
  ShallowWater w = ShallowWater::from_heightfield(ground, true);
  REQUIRE(w.valid());
  REQUIRE(w.nx() == 16);
  REQUIRE(w.cell_size() == 2.0f);
  w.set_depth(14, 8, 0.6f);  // high side
  for (int i = 0; i < 1800; ++i) w.step(1.0f / 30.0f);
  REQUIRE(finite_nonneg(w));
  // Water migrated toward the low (-x) side.
  REQUIRE(w.depth_at_index(2, 8) > 0.0f);
  REQUIRE(w.depth_at(12.0f, 36.0f).has_value());
  REQUIRE(!w.depth_at(0.0f, 0.0f).has_value());
}
