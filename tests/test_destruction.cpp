// Destruction tests (2026-12-25). Pre-fractured graph
// layer only; rendering/solver wiring NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <set>

#include "weftforge/physics/destruction.h"

using namespace wf::physics;

namespace {
// Tower: anchored base 0, column 1,2,3 stacked, each
// 100 kg; links generous unless overridden.
StructureGraph make_tower(float link_capacity) {
  StructureGraph g;
  REQUIRE(g.add_node({0, {0, 0, 0}, 100.0f, true, 1.0f}) ==
          DestructionError::None);
  for (std::uint32_t i = 1; i <= 3; ++i)
    REQUIRE(g.add_node({i, {0, static_cast<float>(i), 0}, 100.0f,
                        false, 1.0f}) == DestructionError::None);
  for (std::uint32_t i = 0; i < 3; ++i)
    REQUIRE(g.add_link({i, i + 1, link_capacity}) ==
            DestructionError::None);
  return g;
}
bool has_event(const ImpactResult& r, DestructionEventKind k) {
  for (const auto& e : r.events)
    if (e.kind == k) return true;
  return false;
}
}  // namespace

TEST_CASE("destruction builder named rejects", "[destruction]") {
  StructureGraph g;
  REQUIRE(g.add_node({1, {0, 0, 0}, -5.0f, true, 1.0f}) ==
          DestructionError::InvalidNode);
  REQUIRE(g.add_node({1, {0, 0, 0}, 10.0f, true, 1.0f}) ==
          DestructionError::None);
  REQUIRE(g.add_node({1, {0, 0, 0}, 10.0f, true, 1.0f}) ==
          DestructionError::DuplicateNode);
  REQUIRE(g.add_link({1, 1, 100.0f}) ==
          DestructionError::SelfLink);
  REQUIRE(g.add_link({1, 99, 100.0f}) ==
          DestructionError::UnknownNode);
  REQUIRE(g.add_node({2, {0, 1, 0}, 10.0f, false, 1.0f}) ==
          DestructionError::None);
  REQUIRE(g.add_link({1, 2, 0.0f}) ==
          DestructionError::InvalidLink);
  REQUIRE(g.add_link({1, 2, 100.0f}) == DestructionError::None);
  REQUIRE(g.add_link({2, 1, 100.0f}) ==
          DestructionError::DuplicateLink);
  REQUIRE(g.apply_damage(99, 0.5f).error ==
          DestructionError::UnknownNode);
  REQUIRE(g.apply_damage(2, -1.0f).error ==
          DestructionError::InvalidDamage);
  REQUIRE(g.apply_impact({0, 0, 0}, -10.0f, 2.0f, {1, 0, 0})
              .error == DestructionError::InvalidImpact);
  REQUIRE(g.apply_impact({0, 0, 0}, 10.0f, 0.0f, {1, 0, 0})
              .error == DestructionError::InvalidImpact);
}

TEST_CASE("destruction load propagation and overload cascade",
          "[destruction]") {
  // Strong links: base link carries 3 nodes * 100kg * g.
  StructureGraph g = make_tower(100000.0f);
  ImpactResult r = g.evaluate_now();
  REQUIRE(r.error == DestructionError::None);
  REQUIRE(r.events.empty());
  REQUIRE(std::fabs(g.link_load_n(0, 1) - 3 * 100 * 9.81f) < 1.0f);
  REQUIRE(std::fabs(g.link_load_n(2, 3) - 100 * 9.81f) < 1.0f);
  REQUIRE(g.standing_nodes() == 4);

  // Weak base link (capacity < 2943N, > 1962N): breaks,
  // whole column above falls as one component; cascade
  // terminates in bounded rounds.
  StructureGraph weak = make_tower(100000.0f);
  // rebuild with weak base via fresh graph
  StructureGraph g2;
  g2.add_node({0, {0, 0, 0}, 100.0f, true, 1.0f});
  for (std::uint32_t i = 1; i <= 3; ++i)
    g2.add_node({i, {0, static_cast<float>(i), 0}, 100.0f, false,
                 1.0f});
  g2.add_link({0, 1, 2500.0f});
  g2.add_link({1, 2, 100000.0f});
  g2.add_link({2, 3, 100000.0f});
  ImpactResult r2 = g2.evaluate_now();
  REQUIRE(has_event(r2, DestructionEventKind::LinkBroken));
  REQUIRE(has_event(r2, DestructionEventKind::ComponentFalling));
  REQUIRE(r2.cascade_rounds <= 4 + 3 + 2);
  REQUIRE(g2.stage_of(0) == NodeStage::Intact);
  REQUIRE(g2.stage_of(1) == NodeStage::Fallen);
  REQUIRE(g2.stage_of(3) == NodeStage::Fallen);
  REQUIRE(g2.standing_nodes() == 1);
  (void)weak;
}

TEST_CASE("destruction removing support drops upper structure",
          "[destruction]") {
  // Two anchored pillars, beam node 3 on both, roof 4 on 3.
  StructureGraph g;
  g.add_node({0, {-1, 0, 0}, 100.0f, true, 1.0f});
  g.add_node({1, {1, 0, 0}, 100.0f, true, 1.0f});
  g.add_node({2, {-1, 1, 0}, 50.0f, false, 1.0f});
  g.add_node({3, {1, 1, 0}, 50.0f, false, 1.0f});
  g.add_node({4, {0, 2, 0}, 80.0f, false, 1.0f});
  g.add_link({0, 2, 100000.0f});
  g.add_link({1, 3, 100000.0f});
  g.add_link({2, 4, 100000.0f});
  g.add_link({3, 4, 100000.0f});
  REQUIRE(g.evaluate_now().events.empty());

  // Break one pillar: roof still held by the other side.
  ImpactResult r1 = g.apply_damage(2, 1.0f);
  REQUIRE(has_event(r1, DestructionEventKind::NodeBroken));
  REQUIRE(g.stage_of(4) == NodeStage::Intact);
  REQUIRE(g.standing_nodes() == 4);  // anchors 0,1 + pillar 3 + roof 4

  // Break the other pillar: roof loses all support.
  ImpactResult r2 = g.apply_damage(3, 1.0f);
  REQUIRE(has_event(r2, DestructionEventKind::ComponentFalling));
  REQUIRE(g.stage_of(4) == NodeStage::Fallen);
  // Damaging fallen node is a named reject.
  REQUIRE(g.apply_damage(4, 0.1f).error ==
          DestructionError::NodeGone);
}

TEST_CASE("destruction damage stages and impact thresholds",
          "[destruction]") {
  StructureGraph g = make_tower(100000.0f);
  ImpactResult r = g.apply_damage(3, 0.4f);  // health 0.6
  REQUIRE(has_event(r, DestructionEventKind::NodeCracked));
  REQUIRE(g.stage_of(3) == NodeStage::Cracked);
  REQUIRE(g.standing_nodes() == 4);

  // Small impact far away: nothing happens.
  StructureGraph g2 = make_tower(100000.0f);
  ImpactResult far =
      g2.apply_impact({50, 50, 50}, 100000.0f, 2.0f, {1, 0, 0});
  REQUIRE(far.events.empty());
  REQUIRE(g2.standing_nodes() == 4);

  // Weak impact at top node: cracks at most, stands.
  // damage = E*falloff/(m*400); E=8000, falloff~1 -> 0.2
  ImpactResult weak_hit =
      g2.apply_impact({0, 3, 0}, 8000.0f, 0.6f, {1, 0, 0});
  REQUIRE(g2.stage_of(3) == NodeStage::Intact);
  (void)weak_hit;

  // Huge impact at top: node breaks, rest stands.
  ImpactResult big =
      g2.apply_impact({0, 3, 0}, 400000.0f, 0.6f, {1, 0, 0});
  REQUIRE(has_event(big, DestructionEventKind::NodeBroken));
  REQUIRE(g2.stage_of(3) == NodeStage::Broken);
  REQUIRE(g2.stage_of(2) == NodeStage::Intact);
  REQUIRE(g2.standing_nodes() == 3);
}

TEST_CASE("destruction chain cascade terminates finite",
          "[destruction]") {
  // Long chain where every link is overloaded once the
  // one below is gone is impossible (load decreases up),
  // so instead: capacities graded so base breaks, then
  // the falling component is one piece; rounds bounded.
  // Also a wide slab: many nodes on one weak link.
  StructureGraph g;
  g.add_node({0, {0, 0, 0}, 10.0f, true, 1.0f});
  for (std::uint32_t i = 1; i <= 40; ++i) {
    g.add_node({i, {static_cast<float>(i), 1, 0}, 100.0f, false,
                1.0f});
    g.add_link({i - 1, i, i == 1 ? 5000.0f : 100000.0f});
  }
  ImpactResult r = g.evaluate_now();
  REQUIRE(r.cascade_rounds <= 41 + 40 + 2);
  REQUIRE(g.standing_nodes() == 1);
  int falling = 0;
  for (const auto& e : r.events)
    if (e.kind == DestructionEventKind::ComponentFalling) {
      ++falling;
      REQUIRE(e.node_ids.size() == 40);
    }
  REQUIRE(falling == 1);
}

TEST_CASE("destruction prefracture chunks detach as rigid desc",
          "[destruction]") {
  // Wall of 6 nodes on anchored base row; two seeds.
  StructureGraph g;
  for (std::uint32_t i = 0; i < 3; ++i)
    g.add_node({i, {static_cast<float>(i), 0, 0}, 50.0f, true,
                1.0f});
  for (std::uint32_t i = 0; i < 3; ++i)
    g.add_node({3 + i, {static_cast<float>(i), 1, 0}, 50.0f,
                false, 1.0f});
  for (std::uint32_t i = 0; i < 3; ++i)
    g.add_link({i, 3 + i, 100000.0f});
  g.add_link({3, 4, 100000.0f});
  g.add_link({4, 5, 100000.0f});
  REQUIRE(g.prefracture_by_seeds({{0, 1, 0}, {2, 1, 0}}, 0.4f) ==
          DestructionError::None);
  REQUIRE(g.evaluate_now().events.empty());

  // Destroy left top node: its chunk (nodes nearest seed0
  // among top row + base?) -- only assert a detach happens
  // once every node of some chunk is gone, with sane desc.
  // Chunk 0 (nearest seed 0) = nodes {0,1,3,4}; break all
  // of them and it must detach as one rigid description.
  std::vector<DestructionEvent> all;
  for (std::uint32_t id : {3u, 0u, 1u, 4u}) {
    ImpactResult r = g.apply_damage(id, 1.0f);
    all.insert(all.end(), r.events.begin(), r.events.end());
  }
  bool detached = false;
  for (const auto& e : all)
    if (e.kind == DestructionEventKind::ChunkDetached) {
      detached = true;
      REQUIRE(e.desc.mass_kg > 0.0f);
      REQUIRE(e.desc.half_extents.x > 0.0f);
    }
  REQUIRE(detached);
}

TEST_CASE("destruction deterministic double run hash",
          "[destruction]") {
  auto run = [] {
    StructureGraph g = make_tower(100000.0f);
    g.add_chunk({7, {3}, {0.3f, 0.3f, 0.3f}});
    g.apply_impact({0, 2, 0}, 60000.0f, 1.5f, {1, 0, 0});
    g.apply_damage(1, 0.3f);
    return g.state_hash();
  };
  REQUIRE(run() == run());
}
