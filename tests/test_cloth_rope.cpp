// Cloth/rope Verlet CPU reference tests (2026-12-25).
// Deterministic fixed-step only; not wired into rigid
// solver/renderer, visual quality NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>

#include "weftforge/physics/cloth_rope.h"

using namespace wf;
using namespace wf::physics;

namespace {
constexpr float kDt = 1.0f / 60.0f;
void run(ClothRopeSim& sim, int steps) {
  for (int i = 0; i < steps; ++i) REQUIRE(sim.step(kDt).ok());
}
}  // namespace

TEST_CASE("cloth hanging steady state magnitude", "[cloth]") {
  // 11x11 cloth, 0.1 m spacing, top row pinned, hangs in
  // XZ? No: right=+x, down=-y so it starts already hanging.
  auto sim = make_cloth(11, 11, 0.1f, {0, 1.0f, 0}, {1, 0, 0}, {0, -1, 0},
                        true);
  REQUIRE(sim.ok());
  run(sim.value(), 600);  // 10 s
  const auto& ps = sim.value().particles();
  // Bottom row stays near y = 1.0 - 1.0 = 0 (stretch small),
  // nothing falls through or explodes.
  float min_y = 1e9f, max_y = -1e9f;
  for (const auto& p : ps) {
    min_y = std::min(min_y, p.pos.y);
    max_y = std::max(max_y, p.pos.y);
    REQUIRE(std::isfinite(p.pos.x + p.pos.y + p.pos.z));
  }
  REQUIRE(max_y <= 1.001f);
  REQUIRE(min_y > -0.15f);
  REQUIRE(min_y < 0.1f);
  // Settled: residual speed small.
  REQUIRE(sim.value().max_speed(kDt) < 0.5f);
  REQUIRE(sim.value().broken_count() == 0);
}

TEST_CASE("rope pendulum period magnitude", "[cloth]") {
  // 1 m rope (10 x 0.1 m), pinned at origin, released
  // horizontal along +x. Small-angle period of a rigid
  // 1 m pendulum = 2*pi*sqrt(1/9.81) ~= 2.0 s; a flexible
  // rope is same order. Measure sign changes of tip x
  // velocity direction via tip x extrema timing.
  ClothSettings settings;
  settings.damping = 0.0f;
  settings.iterations = 16;
  auto sim = make_rope(10, 0.1f, {0, 0, 0}, {1, 0, 0}, true, settings);
  REQUIRE(sim.ok());
  float prev_tip_x = sim.value().particles().back().pos.x;
  float prev_dx = 0.0f;
  std::vector<float> extrema_times;
  for (int i = 1; i <= 60 * 6; ++i) {
    REQUIRE(sim.value().step(kDt).ok());
    const float tip_x = sim.value().particles().back().pos.x;
    const float dx = tip_x - prev_tip_x;
    if (i > 5 && ((prev_dx > 0 && dx <= 0) || (prev_dx < 0 && dx >= 0)))
      extrema_times.push_back(i * kDt);
    if (dx != 0.0f) prev_dx = dx;
    prev_tip_x = tip_x;
  }
  REQUIRE(extrema_times.size() >= 3);
  // Half period between consecutive extrema ~1.0 s order.
  const float half = extrema_times[1] - extrema_times[0];
  REQUIRE(half > 0.6f);
  REQUIRE(half < 1.6f);
}

TEST_CASE("cloth collision sphere plane height no penetration", "[cloth]") {
  auto sim = make_cloth(9, 9, 0.1f, {-0.4f, 1.2f, -0.4f}, {1, 0, 0},
                        {0, 0, 1}, false);
  REQUIRE(sim.ok());
  sim.value().add_sphere({{0, 0.5f, 0}, 0.4f});
  sim.value().add_plane({{0, 1, 0}, 0.0f});
  run(sim.value(), 600);
  for (const auto& p : sim.value().particles()) {
    REQUIRE(p.pos.y >= -0.001f);  // plane (+radius 0.01)
    const float d = (p.pos - Vec3{0, 0.5f, 0}).length();
    REQUIRE(d >= 0.4f - 0.02f);   // sphere, small solver slack
  }
  // Height collider: flat 0.3 m terrain.
  auto rope = make_rope(8, 0.1f, {0, 1.0f, 0}, {1, 0, 0}, false);
  REQUIRE(rope.ok());
  HeightCollider hc;
  hc.origin = {-2, 0, -2};
  hc.cell = 0.5f;
  hc.nx = 9;
  hc.nz = 9;
  hc.heights.assign(81, 0.3f);
  REQUIRE(rope.value().set_height_collider(hc).ok());
  run(rope.value(), 600);
  for (const auto& p : rope.value().particles())
    REQUIRE(p.pos.y >= 0.3f - 0.001f);
}

TEST_CASE("cloth replay hash identical and energy bounded", "[cloth]") {
  auto build = [] {
    ClothSettings s;
    s.wind = {2.5f, 0.0f, 1.0f};
    s.wind_gust_amp = 0.6f;
    s.wind_gust_freq = 2.0f;
    auto sim = make_cloth(13, 9, 0.08f, {0, 1.0f, 0}, {1, 0, 0},
                          {0, -1, 0}, true, s);
    return sim;
  };
  auto a = build();
  auto b = build();
  REQUIRE(a.ok());
  REQUIRE(b.ok());
  float peak_speed = 0.0f;
  for (int i = 0; i < 600; ++i) {
    REQUIRE(a.value().step(kDt).ok());
    REQUIRE(b.value().step(kDt).ok());
    peak_speed = std::max(peak_speed, a.value().max_speed(kDt));
  }
  REQUIRE(a.value().state_hash() == b.value().state_hash());
  REQUIRE(peak_speed < 20.0f);  // bounded, no explosion
  REQUIRE(peak_speed > 0.1f);   // wind actually moved it
  // Invalid inputs named-rejected.
  REQUIRE(!a.value().step(0.0f).ok());
  REQUIRE(!make_cloth(1, 5, 0.1f, {}, {1, 0, 0}, {0, -1, 0}, true).ok());
  REQUIRE(!make_rope(0, 0.1f, {}, {1, 0, 0}, true).ok());
}

TEST_CASE("cloth tear threshold breaks overloaded constraints", "[cloth]") {
  // Corners-only pinned cloth with weak tear ratio under
  // strong downward wind: some constraints must break,
  // and broken count is monotone (never un-breaks).
  ClothSettings s;
  s.wind = {0.0f, -30.0f, 0.0f};
  auto sim = make_cloth(9, 9, 0.1f, {-0.4f, 1.0f, 0}, {1, 0, 0}, {0, -1, 0},
                        false, s, 1.0f, 0.9f, 0.5f, 1.35f);
  REQUIRE(sim.ok());
  std::size_t prev_broken = 0;
  for (int i = 0; i < 300; ++i) {
    REQUIRE(sim.value().step(kDt).ok());
    REQUIRE(sim.value().broken_count() >= prev_broken);
    prev_broken = sim.value().broken_count();
  }
  REQUIRE(sim.value().broken_count() > 0);
}
