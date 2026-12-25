// P3 heightfield/BVH/character CPU reference tests
// (2026-12-25). Software layer only; not wired into the
// rigid solver step, gameplay feel NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <vector>

#include "weftforge/physics/terrain_collision.h"

using namespace wf;
using namespace wf::physics;

namespace {
bool near(float a, float b, float eps = 1e-4f) {
  return std::abs(a - b) <= eps;
}
// Plane h = 0.5*x over 21x21 grid, cell 1m, origin 0.
HeightfieldGrid ramp() {
  std::vector<float> h(21 * 21);
  for (int iz = 0; iz < 21; ++iz)
    for (int ix = 0; ix < 21; ++ix)
      h[iz * 21 + ix] = 0.5f * static_cast<float>(ix);
  return HeightfieldGrid({0, 0, 0}, 1.0f, 21, 21, h);
}
HeightfieldGrid flat(float height = 0.0f) {
  return HeightfieldGrid({0, 0, 0}, 1.0f, 21, 21,
                         std::vector<float>(21 * 21, height));
}
}  // namespace

TEST_CASE("heightfield bilinear height normal slope", "[terrain]") {
  const HeightfieldGrid g = ramp();
  REQUIRE(g.valid());
  const auto s = g.sample(4.5f, 10.0f);
  REQUIRE(s.has_value());
  REQUIRE(near(s->height, 2.25f));
  REQUIRE(near(s->slope, 0.5f));
  REQUIRE(near(s->slope_angle, std::atan(0.5f)));
  // Normal tilts against +x rise.
  REQUIRE(s->normal.x < 0.0f);
  REQUIRE(near(s->normal.length(), 1.0f));
  REQUIRE(near(s->normal.x, -0.5f / std::sqrt(1.25f)));
  // Outside grid is named absence, not fake flat ground.
  REQUIRE(!g.sample(-1.0f, 10.0f).has_value());
  REQUIRE(!g.sample(10.0f, 99.0f).has_value());
  const HeightfieldGrid bad({0, 0, 0}, 1.0f, 3, 3, {0, 0, 0});
  REQUIRE(!bad.valid());
  REQUIRE(!bad.sample(1.0f, 1.0f).has_value());
}

TEST_CASE("dig brush edits heights dirty rect and version", "[terrain]") {
  HeightfieldGrid g = flat(10.0f);
  const std::uint64_t v0 = g.version();
  const DirtyRect d = g.apply_brush(10.0f, 10.0f, 3.0f, -2.0f);
  REQUIRE(d.any);
  REQUIRE(g.version() == v0 + 1);
  REQUIRE(d.min_ix >= 7);
  REQUIRE(d.max_ix <= 13);
  REQUIRE(d.min_iz >= 7);
  REQUIRE(d.max_iz <= 13);
  const auto center = g.sample(10.0f, 10.0f);
  REQUIRE(center.has_value());
  REQUIRE(near(center->height, 8.0f, 1e-3f));  // full depth at center
  const auto rim = g.sample(13.0f, 10.0f);
  REQUIRE(rim.has_value());
  REQUIRE(near(rim->height, 10.0f, 1e-3f));  // falloff zero at rim
  const auto outside = g.sample(0.0f, 0.0f);
  REQUIRE(outside.has_value());
  REQUIRE(outside->height == 10.0f);
  // No-op edits do not bump version.
  REQUIRE(!g.apply_brush(10.0f, 10.0f, 3.0f, 0.0f).any);
  REQUIRE(g.version() == v0 + 1);
  // Collision sync: sampling sees dug depth immediately.
  CharacterController c(CharacterConfig{}, {10.0f, 20.0f, 10.0f});
  for (int i = 0; i < 240; ++i) c.step(1.0f / 60.0f, {}, g);
  REQUIRE(c.state().grounded);
  REQUIRE(near(c.state().position.y, 8.0f, 1e-3f));
}

TEST_CASE("BVH raycast nearest hit and miss", "[bvh]") {
  std::vector<Triangle> tris;
  // Floor quad y=0 (2 tris) + wall quad z=10 (2 tris) +
  // far decoy triangles to force BVH depth.
  tris.push_back({{-5, 0, -5}, {5, 0, -5}, {5, 0, 5}});
  tris.push_back({{-5, 0, -5}, {5, 0, 5}, {-5, 0, 5}});
  tris.push_back({{-5, 0, 10}, {5, 0, 10}, {5, 5, 10}});
  tris.push_back({{-5, 0, 10}, {5, 5, 10}, {-5, 5, 10}});
  for (int i = 0; i < 40; ++i) {
    const float x = 100.0f + static_cast<float>(i) * 3.0f;
    tris.push_back({{x, 0, 0}, {x + 1, 0, 0}, {x, 1, 0}});
  }
  const TriangleBvh bvh(tris);
  REQUIRE(bvh.triangle_count() == tris.size());
  REQUIRE(bvh.node_count() > 1);

  const auto down = bvh.raycast({0, 5, 0}, {0, -1, 0}, 100.0f);
  REQUIRE(down.has_value());
  REQUIRE(near(down->t, 5.0f));
  REQUIRE(near(down->point.y, 0.0f));
  REQUIRE(down->normal.y > 0.99f);

  const auto fwd = bvh.raycast({0, 2, 0}, {0, 0, 1}, 100.0f);
  REQUIRE(fwd.has_value());
  REQUIRE(near(fwd->t, 10.0f));
  REQUIRE(fwd->normal.z < -0.99f);

  REQUIRE(!bvh.raycast({0, 5, 0}, {0, 1, 0}, 100.0f).has_value());
  REQUIRE(!bvh.raycast({0, 5, 0}, {0, -1, 0}, 4.0f).has_value());
  REQUIRE(!bvh.raycast({0, 5, 0}, {0, 0, 0}, 100.0f).has_value());
}

TEST_CASE("BVH sphere overlap sorted and exact", "[bvh]") {
  std::vector<Triangle> tris;
  tris.push_back({{-5, 0, -5}, {5, 0, -5}, {5, 0, 5}});
  tris.push_back({{-5, 0, -5}, {5, 0, 5}, {-5, 0, 5}});
  tris.push_back({{50, 50, 50}, {51, 50, 50}, {50, 51, 50}});
  const TriangleBvh bvh(tris);
  const auto hit = bvh.sphere_overlap({0, 0.4f, 0}, 0.5f);
  REQUIRE(hit.size() == 2);
  REQUIRE(hit[0] < hit[1]);
  REQUIRE(bvh.sphere_overlap({0, 3.0f, 0}, 0.5f).empty());
  REQUIRE(bvh.sphere_overlap({50.2f, 50.2f, 50.0f}, 0.5f).size() == 1);
}

TEST_CASE("character falls lands walks and jumps", "[character]") {
  const HeightfieldGrid g = flat(0.0f);
  CharacterController c(CharacterConfig{}, {5.0f, 3.0f, 5.0f});
  for (int i = 0; i < 120; ++i) c.step(1.0f / 60.0f, {}, g);
  REQUIRE(c.state().grounded);
  REQUIRE(near(c.state().position.y, 0.0f));

  CharacterInput walk;
  walk.move_dir = {1.0f, 0.0f, 0.0f};
  walk.speed = 4.0f;
  for (int i = 0; i < 60; ++i) c.step(1.0f / 60.0f, walk, g);
  REQUIRE(near(c.state().position.x, 9.0f, 1e-3f));
  REQUIRE(c.state().grounded);

  CharacterInput jump;
  jump.jump = true;
  c.step(1.0f / 60.0f, jump, g);
  REQUIRE(!c.state().grounded);
  float peak = c.state().position.y;
  for (int i = 0; i < 180; ++i) {
    c.step(1.0f / 60.0f, {}, g);
    peak = std::max(peak, c.state().position.y);
  }
  REQUIRE(peak > 1.0f);  // 7.5^2/(2*22) ~= 1.28m
  REQUIRE(peak < 1.6f);
  REQUIRE(c.state().grounded);
  REQUIRE(near(c.state().position.y, 0.0f));
}

TEST_CASE("character steps up small ledge blocks cliff and steep slope",
          "[character]") {
  // Ledge: x<10 h=0, x>=10 h=0.4 (within step 0.45).
  std::vector<float> h(21 * 21, 0.0f);
  for (int iz = 0; iz < 21; ++iz)
    for (int ix = 10; ix < 21; ++ix) h[iz * 21 + ix] = 0.4f;
  const HeightfieldGrid ledge({0, 0, 0}, 1.0f, 21, 21, h);
  CharacterController c(CharacterConfig{}, {5.0f, 0.0f, 10.0f});
  c.step(1.0f / 60.0f, {}, ledge);
  CharacterInput walk;
  walk.move_dir = {1.0f, 0.0f, 0.0f};
  walk.speed = 2.0f;
  for (int i = 0; i < 240; ++i) c.step(1.0f / 60.0f, walk, ledge);
  REQUIRE(c.state().position.x > 11.0f);
  REQUIRE(near(c.state().position.y, 0.4f, 1e-3f));

  // Cliff: h=3 beyond x=10 blocks.
  for (int iz = 0; iz < 21; ++iz)
    for (int ix = 10; ix < 21; ++ix) h[iz * 21 + ix] = 3.0f;
  const HeightfieldGrid cliff({0, 0, 0}, 1.0f, 21, 21, h);
  CharacterController c2(CharacterConfig{}, {5.0f, 0.0f, 10.0f});
  c2.step(1.0f / 60.0f, {}, cliff);
  for (int i = 0; i < 240; ++i) c2.step(1.0f / 60.0f, walk, cliff);
  REQUIRE(c2.state().position.x < 10.0f);
  REQUIRE(near(c2.state().position.y, 0.0f, 1e-3f));

  // Steep ramp slope 2.0 > max_slope 0.9 blocks uphill.
  std::vector<float> rh(21 * 21);
  for (int iz = 0; iz < 21; ++iz)
    for (int ix = 0; ix < 21; ++ix)
      rh[iz * 21 + ix] = 2.0f * static_cast<float>(ix);
  const HeightfieldGrid steep({0, 0, 0}, 1.0f, 21, 21, rh);
  CharacterController c3(CharacterConfig{}, {2.0f, 4.0f, 10.0f});
  c3.step(1.0f / 60.0f, {}, steep);
  REQUIRE(c3.state().grounded);
  const float x0 = c3.state().position.x;
  for (int i = 0; i < 120; ++i) c3.step(1.0f / 60.0f, walk, steep);
  REQUIRE(near(c3.state().position.x, x0, 1e-3f));
}

TEST_CASE("character fixed-step replay is deterministic", "[character]") {
  const HeightfieldGrid g = ramp();
  auto run = [&g] {
    CharacterController c(CharacterConfig{}, {2.0f, 5.0f, 10.0f});
    std::vector<std::uint64_t> hashes;
    for (int i = 0; i < 600; ++i) {
      CharacterInput in;
      in.move_dir = {(i / 120) % 2 == 0 ? 1.0f : -0.5f, 0.0f,
                     (i / 200) % 2 == 0 ? 0.3f : -0.3f};
      in.speed = 3.5f;
      in.jump = (i == 200 || i == 420);
      c.step(1.0f / 60.0f, in, g);
      if (i % 60 == 0) hashes.push_back(character_state_hash(c.state()));
    }
    hashes.push_back(character_state_hash(c.state()));
    return hashes;
  };
  REQUIRE(run() == run());
}
