// AI behavior/nav/perception CPU-layer tests (2026-12-25).
// Deterministic software only; no ECS/scene wiring, no
// navmesh from meshes, real gameplay NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <limits>
#include <queue>
#include <set>

#include "weftforge/framework/ai_behavior.h"

using namespace wf;
using namespace wf::ai;

namespace {
physics::HeightfieldGrid flat_terrain(std::int32_t n = 21,
                                      float cell = 1.0f) {
  return physics::HeightfieldGrid(
      {0.0f, 0.0f, 0.0f}, cell, n, n,
      std::vector<float>(static_cast<std::size_t>(n) * n, 0.0f));
}
// Independent Dijkstra over the public walkable() view,
// flat terrain so step cost = cell * euclidean step.
double brute_cost(const NavGrid& nav, std::int32_t n,
                  std::pair<std::int32_t, std::int32_t> s,
                  std::pair<std::int32_t, std::int32_t> g) {
  const double inf = std::numeric_limits<double>::infinity();
  std::vector<double> dist(static_cast<std::size_t>(n) * n, inf);
  using Item = std::pair<double, std::size_t>;
  std::priority_queue<Item, std::vector<Item>, std::greater<Item>> pq;
  auto idx = [&](std::int32_t x, std::int32_t z) {
    return static_cast<std::size_t>(z) * n + x;
  };
  dist[idx(s.first, s.second)] = 0.0;
  pq.push({0.0, idx(s.first, s.second)});
  static constexpr std::int32_t kDirs[8][2] = {
      {1, 0}, {-1, 0}, {0, 1},  {0, -1},
      {1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
  while (!pq.empty()) {
    auto [d, i] = pq.top();
    pq.pop();
    if (d > dist[i]) continue;
    const auto x = static_cast<std::int32_t>(i % n);
    const auto z = static_cast<std::int32_t>(i / n);
    for (auto [dx, dz] : kDirs) {
      const std::int32_t jx = x + dx, jz = z + dz;
      if (!nav.walkable(jx, jz)) continue;
      if (dx != 0 && dz != 0 &&
          (!nav.walkable(x + dx, z) || !nav.walkable(x, z + dz)))
        continue;
      const double nd =
          d + std::sqrt(static_cast<double>(dx * dx + dz * dz));
      if (nd < dist[idx(jx, jz)]) {
        dist[idx(jx, jz)] = nd;
        pq.push({nd, idx(jx, jz)});
      }
    }
  }
  return dist[idx(g.first, g.second)];
}
}  // namespace

TEST_CASE("blackboard typed values and observers", "[ai]") {
  Blackboard bb;
  int notices = 0;
  BbValue last = false;
  bb.observe("target_visible", [&](const std::string&,
                                   const BbValue* v) {
    ++notices;
    if (v) last = *v;
  });
  bb.set("target_visible", true);
  bb.set("target_visible", true);  // unchanged: no notice
  bb.set("target_visible", false);
  REQUIRE(notices == 2);
  REQUIRE(std::get<bool>(last) == false);
  bb.set("hp", std::int64_t{42});
  REQUIRE(bb.get_as<std::int64_t>("hp") == 42);
  REQUIRE_FALSE(bb.get_as<double>("hp").has_value());
  REQUIRE_FALSE(bb.get_as<bool>("missing").has_value());
  bb.set("pos", Vec3{1.0f, 2.0f, 3.0f});
  REQUIRE(bb.get_as<Vec3>("pos")->y == 2.0f);
  REQUIRE(bb.erase("hp"));
  REQUIRE_FALSE(bb.has("hp"));
}

TEST_CASE("behavior tree selector sequence parallel cooldown",
          "[ai]") {
  Blackboard bb;
  int patrols = 0, attacks = 0;
  auto make_tree = [&]() {
    BtNode parallel;
    parallel.kind = BtNode::Kind::Parallel;
    parallel.success_threshold = 1;
    parallel.children = {
        bt_action([](double, Blackboard&) {
          return BtStatus::Failure;
        }),
        bt_action([](double, Blackboard&) {
          return BtStatus::Success;
        })};
    BtNode inverter;
    inverter.kind = BtNode::Kind::Inverter;
    inverter.children = {bt_condition("dead", true)};
    return bt_selector({
        bt_sequence({bt_condition("enemy_seen", true),
                     bt_cooldown(1.0, bt_action(
                                          [&](double, Blackboard&) {
                                            ++attacks;
                                            return BtStatus::
                                                Success;
                                          }))}),
        bt_sequence({inverter, parallel,
                     bt_action([&](double, Blackboard&) {
                       ++patrols;
                       return BtStatus::Success;
                     })}),
    });
  };
  BtNode tree = make_tree();
  // No enemy: patrol branch.
  REQUIRE(tree.tick(0.1, bb) == BtStatus::Success);
  REQUIRE(patrols == 1);
  REQUIRE(attacks == 0);
  // Enemy seen: attack once, then cooldown blocks and
  // selector falls through to patrol.
  bb.set("enemy_seen", true);
  REQUIRE(tree.tick(0.1, bb) == BtStatus::Success);
  REQUIRE(attacks == 1);
  REQUIRE(tree.tick(0.1, bb) == BtStatus::Success);
  REQUIRE(attacks == 1);  // cooling down
  REQUIRE(patrols == 2);
  for (int i = 0; i < 10; ++i) tree.tick(0.1, bb);
  REQUIRE(attacks >= 2);  // cooldown expired, attacks resume
  // Dead: inverter fails patrol branch; enemy branch may
  // still fire, so clear enemy too -> whole tree fails.
  bb.set("enemy_seen", false);
  bb.set("dead", true);
  // Drain any running cooldown state deterministically.
  tree.reset();
  REQUIRE(tree.tick(0.1, bb) == BtStatus::Failure);
}

TEST_CASE("behavior tree wait running and memory sequence",
          "[ai]") {
  Blackboard bb;
  int steps = 0;
  BtNode tree = bt_sequence({
      bt_action([&](double, Blackboard&) {
        ++steps;
        return BtStatus::Success;
      }),
      bt_wait(0.3),
      bt_action([&](double, Blackboard&) {
        ++steps;
        return BtStatus::Success;
      }),
  });
  REQUIRE(tree.tick(0.1, bb) == BtStatus::Running);
  REQUIRE(steps == 1);
  REQUIRE(tree.tick(0.1, bb) == BtStatus::Running);
  REQUIRE(steps == 1);  // memory: first action not re-run
  REQUIRE(tree.tick(0.1, bb) == BtStatus::Success);
  REQUIRE(steps == 2);
  // Greater-than condition on numeric blackboard value.
  bb.set("threat", 0.8);
  BtNode cond;
  cond.kind = BtNode::Kind::Condition;
  cond.key = "threat";
  cond.expected = 0.5;
  cond.greater_than = true;
  REQUIRE(cond.tick(0.0, bb) == BtStatus::Success);
  bb.set("threat", std::int64_t{0});
  REQUIRE(cond.tick(0.0, bb) == BtStatus::Failure);
}

TEST_CASE("navgrid astar optimal vs brute force", "[ai][nav]") {
  NavGrid nav(flat_terrain(21), 0.9f);
  REQUIRE(nav.valid());
  // Deterministic obstacle pattern with a guaranteed gap.
  for (std::int32_t z = 0; z < 18; ++z) nav.set_blocked(10, z, true);
  for (std::int32_t x = 3; x < 8; ++x) nav.set_blocked(x, 5, true);
  nav.block_circle(15.0f, 15.0f, 2.0f);
  NavPath p = nav.find_path(0.0f, 0.0f, 20.0f, 20.0f);
  REQUIRE(p.result == NavResult::Ok);
  const double brute = brute_cost(nav, 21, {0, 0}, {20, 20});
  REQUIRE(std::abs(p.cost - brute) < 1e-9);
  REQUIRE(p.points.front().x == 0.0f);
  REQUIRE(p.points.back().x == 20.0f);
  REQUIRE(p.points.back().z == 20.0f);
  // Smoothed path stays on walkable cells.
  for (const Vec3& pt : p.points) {
    auto c = nav.cell_at(pt.x, pt.z);
    REQUIRE(c.has_value());
    REQUIRE(nav.walkable(c->first, c->second));
  }
  // Unsmoothed has at least as many points.
  NavPath raw = nav.find_path(0.0f, 0.0f, 20.0f, 20.0f, false);
  REQUIRE(raw.points.size() >= p.points.size());
  REQUIRE(raw.cost == p.cost);
}

TEST_CASE("navgrid named failures corner cutting dynamic",
          "[ai][nav]") {
  NavGrid nav(flat_terrain(5), 0.9f);
  REQUIRE(nav.find_path(-5.0f, 0.0f, 4.0f, 4.0f).result ==
          NavResult::OutOfBounds);
  nav.set_blocked(4, 4, true);
  REQUIRE(nav.find_path(0.0f, 0.0f, 4.0f, 4.0f).result ==
          NavResult::GoalBlocked);
  nav.set_blocked(4, 4, false);
  nav.set_blocked(0, 0, true);
  REQUIRE(nav.find_path(0.0f, 0.0f, 4.0f, 4.0f).result ==
          NavResult::StartBlocked);
  nav.set_blocked(0, 0, false);
  // Corner cutting: both orthogonal neighbors blocked
  // seals the diagonal, start is trapped.
  nav.set_blocked(1, 0, true);
  nav.set_blocked(0, 1, true);
  REQUIRE(nav.find_path(0.0f, 0.0f, 4.0f, 4.0f).result ==
          NavResult::Unreachable);
  const std::uint64_t v = nav.version();
  nav.set_blocked(1, 0, false);  // dynamic obstacle opens
  REQUIRE(nav.version() == v + 1);
  REQUIRE(nav.find_path(0.0f, 0.0f, 4.0f, 4.0f).result ==
          NavResult::Ok);
  // Wall the goal in completely -> Unreachable (not fake).
  for (std::int32_t x = 3; x < 5; ++x)
    for (std::int32_t z = 3; z < 5; ++z)
      if (!(x == 4 && z == 4)) nav.set_blocked(x, z, true);
  REQUIRE(nav.find_path(0.0f, 0.0f, 4.0f, 4.0f).result ==
          NavResult::Unreachable);
  // Steep terrain: slope 2.0 > 0.9 everywhere.
  const std::int32_t n = 11;
  std::vector<float> h(static_cast<std::size_t>(n) * n);
  for (std::int32_t iz = 0; iz < n; ++iz)
    for (std::int32_t ix = 0; ix < n; ++ix)
      h[static_cast<std::size_t>(iz) * n + ix] = 2.0f * ix;
  NavGrid steep(
      physics::HeightfieldGrid({0, 0, 0}, 1.0f, n, n, h), 0.9f);
  REQUIRE(steep.find_path(5.0f, 5.0f, 9.0f, 5.0f).result ==
          NavResult::StartBlocked);
}

TEST_CASE("perception cone range occlusion hearing memory",
          "[ai]") {
  Sensor s;
  s.position = {0, 0, 0};
  s.forward = {0, 0, 1};
  s.fov_degrees = 90.0f;
  s.sight_range = 30.0f;
  s.hearing_range = 20.0f;
  auto at_angle = [](float deg, float dist) {
    const float r = deg * 3.14159265f / 180.0f;
    return Stimulus{{dist * std::sin(r), 0, dist * std::cos(r)},
                    0.0f};  // silent: sight only
  };
  REQUIRE(perceive(s, at_angle(44.0f, 10.0f), nullptr).seen);
  REQUIRE_FALSE(perceive(s, at_angle(46.0f, 10.0f), nullptr).seen);
  REQUIRE(perceive(s, at_angle(0.0f, 30.0f), nullptr).seen);
  REQUIRE_FALSE(perceive(s, at_angle(0.0f, 30.1f), nullptr).seen);
  REQUIRE_FALSE(perceive(s, at_angle(180.0f, 5.0f), nullptr).seen);
  // Occlusion callback blocks sight, not hearing.
  Stimulus loud{{0, 0, 10}, 1.0f};
  auto blocked = [](Vec3, Vec3) { return true; };
  PerceptionResult r = perceive(s, loud, blocked);
  REQUIRE_FALSE(r.seen);
  REQUIRE(r.heard);
  REQUIRE(std::abs(r.strength - 0.5f) < 1e-6f);
  // Quiet stimulus behind: effective hearing range 2m.
  Stimulus quiet{{0, 0, -10}, 0.1f};
  REQUIRE_FALSE(perceive(s, quiet, nullptr).heard);
  // Memory: observe, decay, forget.
  PerceptionMemory mem;
  mem.observe(perceive(s, Stimulus{{0, 0, 5}, 1.0f}, nullptr),
              {0, 0, 5});
  REQUIRE(mem.aware());
  REQUIRE(mem.has_last_known);
  const float before = mem.confidence;
  mem.update(1.0);
  REQUIRE(mem.confidence < before);
  REQUIRE(mem.aware());
  mem.update(60.0);
  REQUIRE_FALSE(mem.aware());
  REQUIRE_FALSE(mem.has_last_known);
}

TEST_CASE("ai determinism double run", "[ai]") {
  auto run = []() {
    Blackboard bb;
    bb.set("enemy_seen", true);
    std::uint64_t hash = 1469598103934665603ull;
    auto mix = [&](std::uint64_t v) {
      hash ^= v;
      hash *= 1099511628211ull;
    };
    int actions = 0;
    BtNode tree = bt_selector({
        bt_sequence({bt_condition("enemy_seen", true),
                     bt_cooldown(0.25, bt_action(
                                           [&](double,
                                               Blackboard& b) {
                                             ++actions;
                                             b.set("shots",
                                                   std::int64_t{
                                                       actions});
                                             return BtStatus::
                                                 Success;
                                           }))}),
        bt_wait(0.1),
    });
    NavGrid nav(flat_terrain(15), 0.9f);
    for (std::int32_t z = 0; z < 12; ++z)
      nav.set_blocked(7, z, true);
    for (int i = 0; i < 100; ++i) {
      mix(static_cast<std::uint64_t>(tree.tick(0.05, bb)));
      if (i == 50) nav.set_blocked(7, 3, false);
      NavPath p = nav.find_path(0, 0, 14, 14);
      mix(static_cast<std::uint64_t>(p.cost * 1000.0));
      mix(p.points.size());
    }
    mix(static_cast<std::uint64_t>(actions));
    return hash;
  };
  REQUIRE(run() == run());
}
