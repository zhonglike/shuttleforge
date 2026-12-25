// WF-M5-003 production tests: ProductionBroadphaseIndex +
// PhysicsWorld broadphase stage, gated against brute-force
// references. Covers the design-review closing gates: exactly-once
// completeness invariant (incl. the permanent home-region
// counterexample regression), shared-registration ownership,
// capacity circuit breaker, generation publication safety, the
// five spatial queries, worker-count invariance, filters,
// participation rules, region churn, fat margins, and the
// TD-M5-002-02/03 production implementations (tiled heightfield
// bounds + bounded extents cache; SAH BVH with median fallback).

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <set>
#include <vector>

#include "benchmarks/broadphase_candidates.h"
#include "weftforge/core/job_system.h"
#include "weftforge/physics/collision_shape.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/physics/production_broadphase.h"

using namespace wf;
using namespace wf::physics;

namespace {

BroadphaseBodyInput make_body(std::uint64_t counter, BodyType type, double x, double y, double z,
                              double half = 0.5) {
  BroadphaseBodyInput body;
  body.id = BodyId{21, counter};
  body.shape = bench::bench_shape_handle(counter);
  body.type = type;
  body.aabb = bench::aabb_from_center_half(world::WorldPosition{x, y, z}, half, half, half);
  body.home_region = world::chunk_of(world::WorldPosition{x, y, z});
  body.registered_regions =
      regions_overlapped_by(world::WorldPosition{x, y, z},
                            Vec3{static_cast<float>(half), static_cast<float>(half),
                                 static_cast<float>(half)});
  body.shape_ready = true;
  body.region_active = true;
  return body;
}

BroadphaseBodyInput make_box_body(std::uint64_t counter, BodyType type,
                                  const world::WorldPosition& center, double hx, double hy,
                                  double hz) {
  BroadphaseBodyInput body;
  body.id = BodyId{21, counter};
  body.shape = bench::bench_shape_handle(counter);
  body.type = type;
  body.aabb = bench::aabb_from_center_half(center, hx, hy, hz);
  body.home_region = world::chunk_of(center);
  body.registered_regions =
      regions_overlapped_by(center, Vec3{static_cast<float>(hx), static_cast<float>(hy),
                                         static_cast<float>(hz)});
  body.shape_ready = true;
  body.region_active = true;
  return body;
}

bool contains_pair(const std::vector<BroadphasePair>& pairs, BodyId a, BodyId b) {
  auto pair = make_broadphase_pair(a, b);
  if (!pair) return false;
  return std::binary_search(pairs.begin(), pairs.end(), pair.value());
}

std::vector<BodyId> hit_ids(const SpatialQueryResult& result) {
  std::vector<BodyId> ids;
  for (const SpatialQueryHit& hit : result.hits) ids.push_back(hit.body);
  return ids;
}

// Builds a generation and asserts the completeness invariant:
// emitted == brute-force eligible tight reference, canonical.
std::vector<BroadphasePair> build_and_check(ProductionBroadphaseIndex& index,
                                            const BroadphaseInputSnapshot& snapshot,
                                            const BroadphaseConfig& config,
                                            const BroadphaseFilterContext& context) {
  auto pairs = index.build_generation(snapshot, config, context);
  REQUIRE(pairs.ok());
  const std::vector<BroadphasePair> reference = bench::brute_force_pairs(snapshot.bodies, context);
  REQUIRE(pairs.value() == reference);
  REQUIRE(std::is_sorted(pairs.value().begin(), pairs.value().end()));
  REQUIRE(std::adjacent_find(pairs.value().begin(), pairs.value().end()) == pairs.value().end());
  const BroadphaseMetrics metrics = index.metrics();
  REQUIRE(metrics.candidate_pairs == reference.size());
  REQUIRE(metrics.candidate_pairs_raw >= metrics.candidate_pairs);
  REQUIRE(metrics.candidate_pairs_eligible - metrics.false_positive_pairs ==
          metrics.candidate_pairs);
  return pairs.value();
}

BroadphaseInputSnapshot random_scene(std::uint64_t seed, int statics, int dynamics,
                                     int kinematics, double spread = 600.0) {
  std::mt19937_64 rng(seed);
  std::uniform_real_distribution<double> pos(-spread, spread);
  std::uniform_real_distribution<double> half_dist(0.2, 3.0);
  BroadphaseInputSnapshot snapshot;
  snapshot.step_index = 1;
  std::uint64_t counter = 1;
  snapshot.bodies.push_back(bench::make_ground_plane(counter++));
  auto add = [&](BodyType type, int count) {
    for (int i = 0; i < count; ++i) {
      const double h = half_dist(rng);
      snapshot.bodies.push_back(make_box_body(counter++, type,
                                              world::WorldPosition{pos(rng), h, pos(rng)}, h, h, h));
    }
  };
  add(BodyType::Static, statics);
  add(BodyType::Dynamic, dynamics);
  add(BodyType::Kinematic, kinematics);
  canonicalize_broadphase_snapshot(snapshot);
  return snapshot;
}

std::unique_ptr<PhysicsWorld> make_world(std::uint32_t broadphase_workers = 0,
                                         std::size_t extents_cache = 256) {
  PhysicsWorldConfig config;
  config.step_seconds = 1.0 / 60.0;
  config.broadphase_workers = broadphase_workers;
  config.heightfield_extents_cache_capacity = extents_cache;
  auto world = PhysicsWorld::create(config);
  REQUIRE(world.ok());
  return std::move(world.value());
}

ShapeDesc box_desc(Vec3 half) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Box;
  desc.half_extents = half;
  return desc;
}

BodyDesc world_body(std::uint64_t counter, BodyType type, const world::WorldPosition& position,
                    ShapeHandle shape, Vec3 half) {
  BodyDesc desc;
  desc.id = BodyId{31, counter};
  desc.type = type;
  desc.position = position;
  desc.shape = shape;
  desc.collider_half_extents = half;
  return desc;
}

void activate_ready(PhysicsWorld& world, world::ChunkCoord coord) {
  REQUIRE(world.activate_region(coord).ok());
  REQUIRE(world.mark_region_static_ready(coord).ok());
}

}  // namespace

TEST_CASE("production broadphase matches brute force on randomized scenes",
          "[unit][physics][broadphase]") {
  BroadphaseConfig config;
  BroadphaseFilterContext context;
  for (std::uint64_t seed : {1ull, 7ull, 42ull, 99ull}) {
    ProductionBroadphaseIndex index;
    build_and_check(index, random_scene(seed, 60, 60, 20), config, context);
  }
  // Larger scale.
  ProductionBroadphaseIndex index;
  build_and_check(index, random_scene(1234, 400, 400, 100), config, context);
}

TEST_CASE("home-region ownership counterexample is a permanent regression",
          "[unit][physics][broadphase]") {
  // Smaller BodyId body is homed in region (0,0) but extends into
  // region (1,0); the other body is homed in (1,0) and the AABBs
  // overlap ONLY inside (1,0). The original WF-M5-001 home-region
  // owner rule would look for the pair in (0,0), where the second
  // body is not registered, and miss it. Shared-registration
  // ownership must emit it exactly once, owned by (1,0).
  BroadphaseInputSnapshot snapshot;
  snapshot.step_index = 1;
  // Body A (smaller id): center x=499, half x=4 -> spans 495..503.
  snapshot.bodies.push_back(make_box_body(1, BodyType::Dynamic,
                                          world::WorldPosition{499.0, 1.0, 250.0}, 4.0, 1.0, 1.0));
  // Body B: center x=504, half x=2 -> spans 502..506, home (1,0).
  snapshot.bodies.push_back(make_box_body(2, BodyType::Dynamic,
                                          world::WorldPosition{504.0, 1.0, 250.0}, 2.0, 1.0, 1.0));
  canonicalize_broadphase_snapshot(snapshot);
  const BroadphaseBodyInput& a = snapshot.bodies[0];
  const BroadphaseBodyInput& b = snapshot.bodies[1];
  REQUIRE(a.home_region == world::ChunkCoord{0, 0});
  REQUIRE(b.home_region == world::ChunkCoord{1, 0});
  REQUIRE(shared_pair_owner_region(a, b) == world::ChunkCoord{1, 0});

  ProductionBroadphaseIndex index;
  BroadphaseConfig config;
  BroadphaseFilterContext context;
  const auto pairs = build_and_check(index, snapshot, config, context);
  REQUIRE(pairs.size() == 1);
  REQUIRE(contains_pair(pairs, a.id, b.id));
}

TEST_CASE("shared multi-region and large-small pairs are emitted exactly once",
          "[unit][physics][broadphase]") {
  BroadphaseInputSnapshot snapshot;
  snapshot.step_index = 1;
  // Large static spanning 3x3 regions (1200m wide would exceed the
  // 2000m static cap in the world path; the index itself only
  // needs coverage registration).
  snapshot.bodies.push_back(make_box_body(1, BodyType::Static,
                                          world::WorldPosition{500.0, 1.0, 500.0}, 600.0, 1.0, 600.0));
  // Small dynamics in three different covered regions.
  snapshot.bodies.push_back(make_body(2, BodyType::Dynamic, 10.0, 1.0, 10.0));
  snapshot.bodies.push_back(make_body(3, BodyType::Dynamic, 700.0, 1.0, 700.0));
  snapshot.bodies.push_back(make_body(4, BodyType::Dynamic, 1050.0, 1.0, 1050.0));
  // Cross-boundary pair at x=500.
  snapshot.bodies.push_back(make_body(5, BodyType::Dynamic, 499.8, 1.0, 250.0));
  snapshot.bodies.push_back(make_body(6, BodyType::Dynamic, 500.2, 1.0, 250.0));
  canonicalize_broadphase_snapshot(snapshot);
  ProductionBroadphaseIndex index;
  BroadphaseConfig config;
  BroadphaseFilterContext context;
  const auto pairs = build_and_check(index, snapshot, config, context);
  REQUIRE(contains_pair(pairs, BodyId{21, 1}, BodyId{21, 2}));
  REQUIRE(contains_pair(pairs, BodyId{21, 1}, BodyId{21, 3}));
  REQUIRE(contains_pair(pairs, BodyId{21, 1}, BodyId{21, 4}));
  REQUIRE(contains_pair(pairs, BodyId{21, 5}, BodyId{21, 6}));
}

TEST_CASE("registration-set changes keep ownership unique and complete",
          "[unit][physics][broadphase]") {
  ProductionBroadphaseIndex index;
  BroadphaseConfig config;
  BroadphaseFilterContext context;
  // Two bodies straddling the x=500 boundary.
  BroadphaseInputSnapshot snapshot;
  snapshot.step_index = 1;
  snapshot.bodies.push_back(make_body(1, BodyType::Dynamic, 499.0, 1.0, 250.0, 3.0));
  snapshot.bodies.push_back(make_body(2, BodyType::Dynamic, 501.0, 1.0, 250.0, 3.0));
  canonicalize_broadphase_snapshot(snapshot);
  build_and_check(index, snapshot, config, context);
  // Move body 2 fully into region (0,0); registration set shrinks.
  snapshot.step_index = 2;
  snapshot.bodies[1] = make_body(2, BodyType::Dynamic, 498.0, 1.0, 250.0, 3.0);
  canonicalize_broadphase_snapshot(snapshot);
  build_and_check(index, snapshot, config, context);
  // Move body 1 away entirely: pair disappears.
  snapshot.step_index = 3;
  snapshot.bodies[0] = make_body(1, BodyType::Dynamic, 100.0, 1.0, 250.0, 3.0);
  canonicalize_broadphase_snapshot(snapshot);
  const auto pairs = build_and_check(index, snapshot, config, context);
  REQUIRE(pairs.empty());
  // Destroy body 2 (snapshot without it): no residue.
  snapshot.step_index = 4;
  snapshot.bodies.erase(snapshot.bodies.begin() + 1);
  canonicalize_broadphase_snapshot(snapshot);
  build_and_check(index, snapshot, config, context);
  OverlapQuery huge;
  huge.bounds = bench::aabb_from_center_half(world::WorldPosition{250.0, 0.0, 250.0}, 10000.0,
                                             10000.0, 10000.0);
  auto hits = index.query_overlap(huge);
  REQUIRE(hits.ok());
  REQUIRE(hits.value().hits.size() == 1);
}

TEST_CASE("participation table: D-K included, K-S/K-K/S-S excluded but queryable",
          "[unit][physics][broadphase]") {
  BroadphaseInputSnapshot snapshot;
  snapshot.step_index = 1;
  auto add_pair = [&](std::uint64_t base, BodyType ta, BodyType tb, double x) {
    snapshot.bodies.push_back(make_body(base, ta, x, 1.0, 250.0));
    snapshot.bodies.push_back(make_body(base + 1, tb, x + 0.4, 1.0, 250.0));
  };
  add_pair(1, BodyType::Dynamic, BodyType::Dynamic, 100.0);
  add_pair(3, BodyType::Dynamic, BodyType::Kinematic, 200.0);
  add_pair(5, BodyType::Dynamic, BodyType::Static, 300.0);
  add_pair(7, BodyType::Kinematic, BodyType::Static, 400.0);
  add_pair(9, BodyType::Kinematic, BodyType::Kinematic, 600.0);
  add_pair(11, BodyType::Static, BodyType::Static, 700.0);
  canonicalize_broadphase_snapshot(snapshot);
  ProductionBroadphaseIndex index;
  BroadphaseConfig config;
  BroadphaseFilterContext context;
  const auto pairs = build_and_check(index, snapshot, config, context);
  REQUIRE(contains_pair(pairs, BodyId{21, 1}, BodyId{21, 2}));    // D-D
  REQUIRE(contains_pair(pairs, BodyId{21, 3}, BodyId{21, 4}));    // D-K (character pushes crate)
  REQUIRE(contains_pair(pairs, BodyId{21, 5}, BodyId{21, 6}));    // D-S
  REQUIRE_FALSE(contains_pair(pairs, BodyId{21, 7}, BodyId{21, 8}));    // K-S
  REQUIRE_FALSE(contains_pair(pairs, BodyId{21, 9}, BodyId{21, 10}));   // K-K
  REQUIRE_FALSE(contains_pair(pairs, BodyId{21, 11}, BodyId{21, 12}));  // S-S
  // K-S and K-K reach generation and are excluded by participation;
  // S-S never becomes a raw candidate (no static-static pass).
  REQUIRE(index.metrics().pairs_excluded_participation == 2);
  // Excluded-from-solver bodies remain queryable (WEFT BODY sweeps).
  OverlapQuery query;
  query.bounds = bench::aabb_from_center_half(world::WorldPosition{400.2, 1.0, 250.0}, 2.0, 2.0, 2.0);
  auto hits = index.query_overlap(query);
  REQUIRE(hits.ok());
  REQUIRE(hit_ids(hits.value()).size() == 2);
}

TEST_CASE("filters: layer/mask, class mask, forbidden pairs, body exclusions",
          "[unit][physics][broadphase]") {
  BroadphaseInputSnapshot snapshot;
  snapshot.step_index = 1;
  auto d1 = make_body(1, BodyType::Dynamic, 100.0, 1.0, 250.0);
  auto d2 = make_body(2, BodyType::Dynamic, 100.4, 1.0, 250.0);
  auto d3 = make_body(3, BodyType::Dynamic, 200.0, 1.0, 250.0);
  auto d4 = make_body(4, BodyType::Dynamic, 200.4, 1.0, 250.0);
  auto d5 = make_body(5, BodyType::Dynamic, 300.0, 1.0, 250.0);
  auto d6 = make_body(6, BodyType::Dynamic, 300.4, 1.0, 250.0);
  // Layer/mask: d3 on layer 2 only collides with mask bit 2.
  d3.filter = CollisionFilter{0x2u, 0x2u};
  d4.filter = CollisionFilter{0x1u, 0x1u};
  // No shape / not ready / inactive region exclusions.
  auto no_shape = make_body(7, BodyType::Dynamic, 100.2, 1.0, 250.0);
  no_shape.shape = kInvalidShapeHandle;
  auto not_ready = make_body(8, BodyType::Dynamic, 100.2, 1.0, 250.0);
  not_ready.shape_ready = false;
  auto inactive = make_body(9, BodyType::Dynamic, 100.2, 1.0, 250.0);
  inactive.region_active = false;
  snapshot.bodies = {d1, d2, d3, d4, d5, d6, no_shape, not_ready, inactive};
  canonicalize_broadphase_snapshot(snapshot);

  ProductionBroadphaseIndex index;
  BroadphaseConfig config;
  BroadphaseFilterContext context =
      make_broadphase_filter_context(kCollisionClassAll,
                                     {make_broadphase_pair(d5.id, d6.id).value()});
  const auto pairs = build_and_check(index, snapshot, config, context);
  REQUIRE(contains_pair(pairs, d1.id, d2.id));
  REQUIRE_FALSE(contains_pair(pairs, d3.id, d4.id));  // layer/mask
  REQUIRE_FALSE(contains_pair(pairs, d5.id, d6.id));  // forbidden
  const BroadphaseMetrics metrics = index.metrics();
  REQUIRE(metrics.excluded_no_shape == 1);
  REQUIRE(metrics.excluded_not_ready == 1);
  REQUIRE(metrics.excluded_region_inactive == 1);
  REQUIRE(metrics.pairs_excluded_layer_mask >= 1);
  REQUIRE(metrics.pairs_excluded_forbidden >= 1);
  // Class mask excluding Dynamics empties the pair set.
  BroadphaseFilterContext static_only =
      make_broadphase_filter_context(collision_class_bit(BodyType::Static), {});
  auto pairs2 = index.build_generation(snapshot, config, static_only);
  REQUIRE(pairs2.ok());
  REQUIRE(pairs2.value().empty());
}

TEST_CASE("capacity circuit breaker: named failure, old generation preserved",
          "[unit][physics][broadphase]") {
  ProductionBroadphaseIndex index;
  BroadphaseFilterContext context;
  BroadphaseConfig config;
  BroadphaseInputSnapshot small = random_scene(5, 10, 10, 0);
  const auto good_pairs = build_and_check(index, small, config, context);
  const std::uint64_t good_generation = index.generation_info().generation;

  // Dense scene with a tiny budget must fail with CapacityExceeded.
  BroadphaseInputSnapshot dense;
  dense.step_index = 2;
  for (int i = 0; i < 40; ++i) {
    dense.bodies.push_back(make_body(static_cast<std::uint64_t>(i + 1), BodyType::Dynamic,
                                     100.0, 1.0, 250.0));
  }
  canonicalize_broadphase_snapshot(dense);
  BroadphaseConfig tight = config;
  tight.max_pairs = 10;
  auto failed = index.build_generation(dense, tight, context);
  REQUIRE_FALSE(failed.ok());
  REQUIRE(failed.error().code == ErrorCode::CapacityExceeded);
  // Exact count: C(40,2) = 780.
  const BroadphaseCapacityReport report = index.last_capacity_report();
  REQUIRE(report.exceeded);
  REQUIRE(report.pair_count == 780);
  REQUIRE(report.max_pairs == 10);
  REQUIRE(report.generation == good_generation);
  REQUIRE_FALSE(report.regions.empty());
  // Old generation fully intact: pairs and queries unchanged.
  REQUIRE(index.published_pairs() == good_pairs);
  REQUIRE(index.generation_info().generation == good_generation);
  REQUIRE(index.metrics().capacity_exceeded_count == 1);
  REQUIRE(index.metrics().peak_candidate_pairs == good_pairs.size());
  // Budget expansion takes effect on the next generation.
  BroadphaseConfig expanded = config;
  expanded.max_pairs = 1000;
  const auto pairs = build_and_check(index, dense, expanded, context);
  REQUIRE(pairs.size() == 780);
  REQUIRE(index.metrics().peak_candidate_pairs == 780);
}

TEST_CASE("generation failure and cancellation never publish half-updates",
          "[unit][physics][broadphase]") {
  ProductionBroadphaseIndex index;
  BroadphaseConfig config;
  BroadphaseFilterContext context;
  const auto good_pairs = build_and_check(index, random_scene(11, 20, 20, 5), config, context);
  const std::uint64_t good_generation = index.generation_info().generation;

  // Invalid snapshot (non-finite AABB) fails; old generation stays.
  BroadphaseInputSnapshot bad = random_scene(11, 5, 5, 0);
  bad.bodies[1].aabb.min.x = std::numeric_limits<double>::quiet_NaN();
  canonicalize_broadphase_snapshot(bad);
  auto failed = index.build_generation(bad, config, context);
  REQUIRE_FALSE(failed.ok());
  REQUIRE(index.published_pairs() == good_pairs);
  REQUIRE(index.generation_info().generation == good_generation);
  REQUIRE(index.metrics().generation_failures >= 1);

  // Cancellation fails; old generation stays; flag self-clears.
  index.request_build_cancellation();
  auto cancelled = index.build_generation(random_scene(12, 20, 20, 5), config, context);
  REQUIRE_FALSE(cancelled.ok());
  REQUIRE(cancelled.error().code == ErrorCode::Unavailable);
  REQUIRE(index.published_pairs() == good_pairs);
  // Next build succeeds (cancellation did not stick).
  build_and_check(index, random_scene(12, 20, 20, 5), config, context);
  REQUIRE(index.generation_info().generation > good_generation);
}

TEST_CASE("queries bind one published generation and report it",
          "[unit][physics][broadphase]") {
  ProductionBroadphaseIndex index;
  BroadphaseConfig config;
  BroadphaseFilterContext context;
  BroadphaseInputSnapshot snapshot;
  snapshot.step_index = 1;
  snapshot.bodies.push_back(make_body(1, BodyType::Dynamic, 100.0, 1.0, 250.0));
  canonicalize_broadphase_snapshot(snapshot);
  build_and_check(index, snapshot, config, context);
  const std::uint64_t gen1 = index.generation_info().generation;

  OverlapQuery at_old;
  at_old.bounds = bench::aabb_from_center_half(world::WorldPosition{100.0, 1.0, 250.0}, 2.0, 2.0, 2.0);
  auto hits1 = index.query_overlap(at_old);
  REQUIRE(hits1.ok());
  REQUIRE(hits1.value().generation == gen1);
  REQUIRE(hits1.value().hits.size() == 1);

  // Move the body and publish generation 2: the old location is
  // empty, the new one hits, and results carry generation 2.
  snapshot.step_index = 2;
  snapshot.bodies[0] = make_body(1, BodyType::Dynamic, 300.0, 1.0, 250.0);
  canonicalize_broadphase_snapshot(snapshot);
  build_and_check(index, snapshot, config, context);
  auto hits_old = index.query_overlap(at_old);
  REQUIRE(hits_old.ok());
  REQUIRE(hits_old.value().hits.empty());
  REQUIRE(hits_old.value().generation == gen1 + 1);
  OverlapQuery at_new;
  at_new.bounds = bench::aabb_from_center_half(world::WorldPosition{300.0, 1.0, 250.0}, 2.0, 2.0, 2.0);
  auto hits_new = index.query_overlap(at_new);
  REQUIRE(hits_new.ok());
  REQUIRE(hits_new.value().hits.size() == 1);
}

TEST_CASE("five queries match brute-force references", "[unit][physics][broadphase]") {
  ProductionBroadphaseIndex index;
  BroadphaseConfig config;
  BroadphaseFilterContext context;
  BroadphaseInputSnapshot snapshot = random_scene(77, 80, 80, 20);
  build_and_check(index, snapshot, config, context);
  const SpatialQueryFilter filter;

  auto brute_overlap = [&](const BroadphaseAabb& bounds) {
    std::vector<BodyId> out;
    for (const BroadphaseBodyInput& body : snapshot.bodies) {
      if (spatial_query_body_exclusion(body, filter) != BroadphaseExclusion::None) continue;
      const bool hit = body.unbounded_plane
                           ? plane_aabb_candidate(body.plane_normal, body.plane_offset, bounds)
                           : body.aabb.overlaps(bounds);
      if (hit) out.push_back(body.id);
    }
    std::sort(out.begin(), out.end());
    return out;
  };

  std::mt19937_64 rng(2024);
  std::uniform_real_distribution<double> pos(-500.0, 500.0);
  for (int q = 0; q < 30; ++q) {
    const BroadphaseAabb bounds = bench::aabb_from_center_half(
        world::WorldPosition{pos(rng), 2.0, pos(rng)}, 30.0, 10.0, 30.0);
    // AABB screening is a superset of tight overlap hits.
    AabbQuery aabb_query;
    aabb_query.bounds = bounds;
    auto aabb_hits = index.query_aabb(aabb_query);
    REQUIRE(aabb_hits.ok());
    const std::vector<BodyId> aabb_ids = hit_ids(aabb_hits.value());
    for (BodyId id : brute_overlap(bounds)) {
      REQUIRE(std::binary_search(aabb_ids.begin(), aabb_ids.end(), id));
    }
    // Overlap equals the tight reference exactly.
    OverlapQuery overlap_query;
    overlap_query.bounds = bounds;
    auto overlap_hits = index.query_overlap(overlap_query);
    REQUIRE(overlap_hits.ok());
    REQUIRE(hit_ids(overlap_hits.value()) == brute_overlap(bounds));
    // Sphere equals its reference.
    SphereQuery sphere_query;
    sphere_query.center = world::WorldPosition{pos(rng), 2.0, pos(rng)};
    sphere_query.radius_m = 25.0;
    auto sphere_hits = index.query_sphere(sphere_query);
    REQUIRE(sphere_hits.ok());
    std::vector<BodyId> sphere_reference;
    for (const BroadphaseBodyInput& body : snapshot.bodies) {
      if (spatial_query_body_exclusion(body, filter) != BroadphaseExclusion::None) continue;
      const bool hit = body.unbounded_plane
                           ? plane_aabb_candidate(body.plane_normal, body.plane_offset,
                                                  bench::aabb_from_center_half(sphere_query.center, 25.0, 25.0, 25.0)) &&
                                 (static_cast<double>(body.plane_normal.normalized().x) * sphere_query.center.x +
                                      static_cast<double>(body.plane_normal.normalized().y) * sphere_query.center.y +
                                      static_cast<double>(body.plane_normal.normalized().z) * sphere_query.center.z -
                                      body.plane_offset -
                                      sphere_query.radius_m <=
                                  0.0)
                           : aabb_sphere_intersects(body.aabb, sphere_query.center,
                                                    sphere_query.radius_m);
      if (hit) sphere_reference.push_back(body.id);
    }
    std::sort(sphere_reference.begin(), sphere_reference.end());
    REQUIRE(hit_ids(sphere_hits.value()) == sphere_reference);
    // Ray candidates: tight set equal, sorted by entry distance.
    RayCandidateQuery ray_query;
    ray_query.origin = world::WorldPosition{pos(rng), 2.0, pos(rng)};
    ray_query.direction = Vec3{1.0f, 0.0f, 0.3f};
    ray_query.max_distance_m = 300.0;
    auto ray_hits = index.query_ray_candidates(ray_query);
    REQUIRE(ray_hits.ok());
    std::vector<std::pair<double, BodyId>> ray_reference;
    for (const BroadphaseBodyInput& body : snapshot.bodies) {
      if (body.unbounded_plane) continue;
      if (spatial_query_body_exclusion(body, filter) != BroadphaseExclusion::None) continue;
      if (auto entry = ray_aabb_entry_distance(ray_query.origin, ray_query.direction,
                                               ray_query.max_distance_m, body.aabb)) {
        ray_reference.emplace_back(entry.value(), body.id);
      }
    }
    std::sort(ray_reference.begin(), ray_reference.end());
    std::vector<BodyId> ray_finite_ids;
    for (const SpatialQueryHit& hit : ray_hits.value().hits) {
      const BroadphaseBodyInput* body = nullptr;
      for (const auto& candidate : snapshot.bodies) {
        if (candidate.id == hit.body) body = &candidate;
      }
      REQUIRE(body != nullptr);
      if (!body->unbounded_plane) ray_finite_ids.push_back(hit.body);
    }
    std::vector<BodyId> ray_reference_ids;
    for (const auto& [entry, id] : ray_reference) ray_reference_ids.push_back(id);
    REQUIRE(ray_finite_ids == ray_reference_ids);
    // Sort order: non-decreasing sort keys.
    const auto& hits = ray_hits.value().hits;
    for (std::size_t i = 1; i < hits.size(); ++i) {
      REQUIRE(hits[i - 1].sort_key <= hits[i].sort_key);
    }
  }
  // Truncation is explicit.
  OverlapQuery huge;
  huge.bounds = bench::aabb_from_center_half(world::WorldPosition{0.0, 0.0, 0.0}, 100000.0,
                                             100000.0, 100000.0);
  huge.max_results = 5;
  auto truncated = index.query_overlap(huge);
  REQUIRE(truncated.ok());
  REQUIRE(truncated.value().hits.size() == 5);
  REQUIRE(truncated.value().truncated);
  // Self-exclusion.
  OverlapQuery self_query;
  self_query.bounds = huge.bounds;
  self_query.filter.exclude_body = snapshot.bodies[1].id;
  auto self_hits = index.query_overlap(self_query);
  REQUIRE(self_hits.ok());
  const std::vector<BodyId> self_ids = hit_ids(self_hits.value());
  REQUIRE_FALSE(std::binary_search(self_ids.begin(), self_ids.end(), snapshot.bodies[1].id));
}

TEST_CASE("shape candidate query: finite and plane shapes", "[unit][physics][broadphase]") {
  auto world = make_world();
  activate_ready(*world, world::ChunkCoord{0, 0});
  ShapeDesc sphere_desc;
  sphere_desc.kind = ShapeKind::Sphere;
  sphere_desc.radius = 2.0f;
  auto sphere2 = world->request_shape(sphere_desc);
  REQUIRE(sphere2.ok());
  REQUIRE(world->register_body(world_body(1, BodyType::Dynamic,
                                         world::WorldPosition{100.0, 2.0, 250.0}, sphere2.value(),
                                         Vec3{2.0f, 2.0f, 2.0f}))
              .ok());
  REQUIRE(world->register_body(world_body(2, BodyType::Dynamic,
                                         world::WorldPosition{300.0, 2.0, 250.0}, sphere2.value(),
                                         Vec3{2.0f, 2.0f, 2.0f}))
              .ok());
  world->step_once();
  ShapeCandidateQuery query;
  query.shape = sphere2.value();
  query.position = world::WorldPosition{101.0, 2.0, 250.0};
  auto hits = world->query_shape_candidates(query);
  REQUIRE(hits.ok());
  REQUIRE(hits.value().hits.size() == 1);
  REQUIRE(hits.value().hits[0].body == BodyId{31, 1});
  // Plane shape query: ground half-space candidates include both
  // resting spheres but not a body floating above reach... plane
  // candidacy is half-space vs AABB: both bodies' AABBs reach y=0.
  ShapeDesc plane_desc;
  plane_desc.kind = ShapeKind::Plane;
  plane_desc.plane_normal = Vec3{0.0f, 1.0f, 0.0f};
  plane_desc.plane_offset = 0.0f;
  auto plane = world->request_shape(plane_desc);
  REQUIRE(plane.ok());
  ShapeCandidateQuery plane_query;
  plane_query.shape = plane.value();
  plane_query.position = world::WorldPosition{0.0, 0.0, 0.0};
  auto plane_hits = world->query_shape_candidates(plane_query);
  REQUIRE(plane_hits.ok());
  REQUIRE(plane_hits.value().hits.size() == 2);
}

TEST_CASE("worker counts 1/2/4/8 produce identical pairs and queries",
          "[unit][physics][broadphase]") {
  BroadphaseInputSnapshot snapshot = random_scene(314, 150, 150, 40);
  BroadphaseConfig config;
  BroadphaseFilterContext context;
  std::vector<BroadphasePair> baseline;
  std::vector<BodyId> baseline_query;
  for (std::uint32_t workers : {1u, 2u, 4u, 8u}) {
    ProductionBroadphaseIndex index;
    index.set_worker_count(workers);
    auto pairs = index.build_generation(snapshot, config, context);
    REQUIRE(pairs.ok());
    OverlapQuery query;
    query.bounds = bench::aabb_from_center_half(world::WorldPosition{0.0, 2.0, 0.0}, 200.0,
                                                50.0, 200.0);
    auto hits = index.query_overlap(query);
    REQUIRE(hits.ok());
    if (workers == 1) {
      baseline = pairs.value();
      baseline_query = hit_ids(hits.value());
    } else {
      INFO("workers " << workers);
      REQUIRE(pairs.value() == baseline);
      REQUIRE(hit_ids(hits.value()) == baseline_query);
    }
  }
  // External JobSystem path agrees too.
  JobSystem jobs(4);
  jobs.start();
  ProductionBroadphaseIndex index;
  index.set_job_system(&jobs);
  auto pairs = index.build_generation(snapshot, config, context);
  REQUIRE(pairs.ok());
  REQUIRE(pairs.value() == baseline);
  jobs.stop();
}

TEST_CASE("degenerate scenes: identical AABBs, extreme aspect, dense stack",
          "[unit][physics][broadphase]") {
  BroadphaseConfig config;
  BroadphaseFilterContext context;
  {
    // 30 bodies at the exact same AABB: C(30,2)=435 pairs.
    BroadphaseInputSnapshot snapshot;
    snapshot.step_index = 1;
    for (int i = 0; i < 30; ++i) {
      snapshot.bodies.push_back(
          make_body(static_cast<std::uint64_t>(i + 1), BodyType::Dynamic, 100.0, 1.0, 250.0));
    }
    canonicalize_broadphase_snapshot(snapshot);
    ProductionBroadphaseIndex index;
    const auto pairs = build_and_check(index, snapshot, config, context);
    REQUIRE(pairs.size() == 435);
  }
  {
    // Extreme aspect: long thin statics crossing thin dynamics.
    BroadphaseInputSnapshot snapshot;
    snapshot.step_index = 1;
    for (int i = 0; i < 20; ++i) {
      snapshot.bodies.push_back(make_box_body(
          static_cast<std::uint64_t>(i + 1), BodyType::Static,
          world::WorldPosition{250.0, 1.0, 10.0 + i * 20.0}, 400.0, 0.05, 0.05));
      snapshot.bodies.push_back(make_box_body(
          static_cast<std::uint64_t>(100 + i), BodyType::Dynamic,
          world::WorldPosition{10.0 + i * 20.0, 1.0, 250.0}, 0.05, 0.05, 400.0));
    }
    canonicalize_broadphase_snapshot(snapshot);
    ProductionBroadphaseIndex index;
    build_and_check(index, snapshot, config, context);
  }
  {
    // Dense stack: grid of touching boxes.
    BroadphaseInputSnapshot snapshot;
    snapshot.step_index = 1;
    std::uint64_t counter = 1;
    for (int x = 0; x < 8; ++x) {
      for (int y = 0; y < 8; ++y) {
        for (int z = 0; z < 8; ++z) {
          snapshot.bodies.push_back(make_body(counter++, BodyType::Dynamic, 100.0 + x * 1.01,
                                              0.5 + y * 1.01, 250.0 + z * 1.01));
        }
      }
    }
    canonicalize_broadphase_snapshot(snapshot);
    ProductionBroadphaseIndex index;
    build_and_check(index, snapshot, config, context);
  }
}

TEST_CASE("fat margins never change the emitted pair set", "[unit][physics][broadphase]") {
  BroadphaseInputSnapshot snapshot = random_scene(2718, 60, 60, 10);
  BroadphaseFilterContext context;
  for (double margin : {0.0, 0.02, 0.05, 0.1, 1.0}) {
    BroadphaseConfig config;
    config.fatten_margin_m = margin;
    ProductionBroadphaseIndex index;
    INFO("margin " << margin);
    build_and_check(index, snapshot, config, context);
  }
  // Per-body margins (velocity-derived path) also complete.
  for (BroadphaseBodyInput& body : snapshot.bodies) body.fatten_margin_m = 0.3;
  BroadphaseConfig config;
  ProductionBroadphaseIndex index;
  build_and_check(index, snapshot, config, context);
}

TEST_CASE("rebuild determinism: same snapshot, same pairs, twice",
          "[unit][physics][broadphase]") {
  BroadphaseInputSnapshot snapshot = random_scene(999, 80, 80, 20);
  BroadphaseConfig config;
  BroadphaseFilterContext context;
  ProductionBroadphaseIndex index;
  auto first = index.build_generation(snapshot, config, context);
  REQUIRE(first.ok());
  snapshot.step_index = 2;
  auto second = index.build_generation(snapshot, config, context);
  REQUIRE(second.ok());
  REQUIRE(first.value() == second.value());
  REQUIRE(index.generation_info().generation == 2);
}

TEST_CASE("PhysicsWorld: character pushes dynamic crate (D-K pair present)",
          "[unit][physics][broadphase]") {
  auto world = make_world();
  activate_ready(*world, world::ChunkCoord{0, 0});
  auto box = world->request_shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  REQUIRE(box.ok());
  BodyDesc character = world_body(1, BodyType::Kinematic,
                                  world::WorldPosition{100.0, 1.0, 250.0}, box.value(),
                                  Vec3{0.5f, 0.5f, 0.5f});
  character.character = true;
  REQUIRE(world->register_body(character).ok());
  REQUIRE(world->register_body(world_body(2, BodyType::Dynamic,
                                          world::WorldPosition{100.4, 1.0, 250.0}, box.value(),
                                          Vec3{0.5f, 0.5f, 0.5f}))
              .ok());
  world->step_once();
  REQUIRE(world->broadphase_status().ok());
  const auto pairs = world->broadphase_pairs();
  REQUIRE(contains_pair(pairs, BodyId{31, 1}, BodyId{31, 2}));
  // Query generation binding: moving before the step does not
  // change query results until the step publishes a new generation.
  const std::uint64_t gen_before = world->broadphase_generation().generation;
  REQUIRE(world->set_body_position(BodyId{31, 2}, world::WorldPosition{300.0, 1.0, 250.0}).ok());
  OverlapQuery at_old;
  at_old.bounds = bench::aabb_from_center_half(world::WorldPosition{100.4, 1.0, 250.0}, 2.0, 2.0, 2.0);
  auto before_step = world->query_overlap(at_old);
  REQUIRE(before_step.ok());
  REQUIRE(before_step.value().generation == gen_before);
  REQUIRE(before_step.value().hits.size() == 2);
  world->step_once();
  auto after_step = world->query_overlap(at_old);
  REQUIRE(after_step.ok());
  REQUIRE(after_step.value().generation == gen_before + 1);
  REQUIRE(after_step.value().hits.size() == 1);
  REQUIRE(world->broadphase_pairs().empty());
}

TEST_CASE("PhysicsWorld: region churn leaves no index residue",
          "[unit][physics][broadphase]") {
  auto world = make_world();
  activate_ready(*world, world::ChunkCoord{0, 0});
  activate_ready(*world, world::ChunkCoord{1, 0});
  auto box = world->request_shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  REQUIRE(box.ok());
  REQUIRE(world->register_body(world_body(1, BodyType::Dynamic,
                                          world::WorldPosition{100.0, 1.0, 250.0}, box.value(),
                                          Vec3{0.5f, 0.5f, 0.5f}))
              .ok());
  REQUIRE(world->register_body(world_body(2, BodyType::Dynamic,
                                          world::WorldPosition{600.0, 1.0, 250.0}, box.value(),
                                          Vec3{0.5f, 0.5f, 0.5f}))
              .ok());
  world->step_once();
  OverlapQuery huge;
  huge.bounds = bench::aabb_from_center_half(world::WorldPosition{500.0, 0.0, 250.0}, 100000.0,
                                             100000.0, 100000.0);
  auto both = world->query_overlap(huge);
  REQUIRE(both.ok());
  REQUIRE(both.value().hits.size() == 2);
  // Deactivate region (1,0): body 2 is captured+unregistered; the
  // next generation must contain no trace of it.
  REQUIRE(world->deactivate_region(world::ChunkCoord{1, 0}).ok());
  world->step_once();
  auto after = world->query_overlap(huge);
  REQUIRE(after.ok());
  REQUIRE(after.value().hits.size() == 1);
  REQUIRE(after.value().hits[0].body == BodyId{31, 1});
  // Churn: reactivate (WF-M5-007 P1 auto-restores body 2),
  // register a third body: exactly {1,2,3}, no duplicates.
  activate_ready(*world, world::ChunkCoord{1, 0});
  REQUIRE(world->body_state(BodyId{31, 2}).ok());  // auto-restored
  REQUIRE(world->register_body(world_body(3, BodyType::Dynamic,
                                          world::WorldPosition{600.0, 1.0, 250.0}, box.value(),
                                          Vec3{0.5f, 0.5f, 0.5f}))
              .ok());
  world->step_once();
  auto again = world->query_overlap(huge);
  REQUIRE(again.ok());
  REQUIRE(again.value().hits.size() == 3);
  // Destroy body 1: gone after the step, no duplicates ever.
  REQUIRE(world->unregister_body(BodyId{31, 1}).ok());
  world->step_once();
  auto final_hits = world->query_overlap(huge);
  REQUIRE(final_hits.ok());
  REQUIRE(final_hits.value().hits.size() == 2);
  REQUIRE(final_hits.value().hits[0].body == BodyId{31, 2});
  REQUIRE(final_hits.value().hits[1].body == BodyId{31, 3});
}

TEST_CASE("PhysicsWorld: StaticPending region and stale shapes are excluded",
          "[unit][physics][broadphase]") {
  auto world = make_world();
  // Region activated but NOT static-ready: bodies are excluded.
  REQUIRE(world->activate_region(world::ChunkCoord{0, 0}).ok());
  auto box = world->request_shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  REQUIRE(box.ok());
  REQUIRE(world->register_body(world_body(1, BodyType::Dynamic,
                                          world::WorldPosition{100.0, 1.0, 250.0}, box.value(),
                                          Vec3{0.5f, 0.5f, 0.5f}))
              .ok());
  world->step_once();
  REQUIRE(world->broadphase_metrics().excluded_region_inactive == 1);
  REQUIRE(world->broadphase_metrics().bodies_indexed == 0);
  // Mark ready: body enters the index next step.
  REQUIRE(world->mark_region_static_ready(world::ChunkCoord{0, 0}).ok());
  world->step_once();
  REQUIRE(world->broadphase_metrics().bodies_indexed == 1);
  // Cook-version bump makes the body's handle stale: excluded as
  // not ready (never silently substituted).
  REQUIRE(world->set_shape_cook_version(world->shape_cook_version() + 1).ok());
  world->step_once();
  REQUIRE(world->broadphase_metrics().bodies_indexed == 0);
  REQUIRE(world->broadphase_metrics().excluded_not_ready == 1);
}

TEST_CASE("PhysicsWorld: staged capacity budget applies at step boundary",
          "[unit][physics][broadphase]") {
  auto world = make_world();
  activate_ready(*world, world::ChunkCoord{0, 0});
  // Freeze dynamics separation (WF-M5-005): six coincident boxes
  // would be pushed apart by position correction and change the
  // pair count; broadphase capacity staging is under test here.
  SolverSettings frozen = world->solver_settings();
  frozen.position_correction_beta = 0.001f;
  frozen.position_iterations = 1;
  REQUIRE(world->set_solver_settings(frozen).ok());
  auto box = world->request_shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  REQUIRE(box.ok());
  for (int i = 0; i < 6; ++i) {
    REQUIRE(world->register_body(world_body(static_cast<std::uint64_t>(i + 1),
                                            BodyType::Dynamic,
                                            world::WorldPosition{100.0, 1.0, 250.0}, box.value(),
                                            Vec3{0.5f, 0.5f, 0.5f}))
                .ok());
  }
  world->step_once();
  REQUIRE(world->broadphase_pairs().size() == 15);
  const std::uint64_t gen = world->broadphase_generation().generation;
  // Stage a tiny budget: applies next step, fails named, old pairs stay.
  BroadphaseConfig tight = world->broadphase_config();
  tight.max_pairs = 3;
  REQUIRE(world->set_broadphase_config(tight).ok());
  world->step_once();
  REQUIRE_FALSE(world->broadphase_status().ok());
  REQUIRE(world->broadphase_status().error().code == ErrorCode::CapacityExceeded);
  REQUIRE(world->broadphase_pairs().size() == 15);
  REQUIRE(world->broadphase_generation().generation == gen);
  REQUIRE(world->last_broadphase_capacity_report().pair_count == 15);
  bool saw_capacity_event = false;
  bool saw_config_event = false;
  for (const PhysicsEvent& event : world->drain_events()) {
    if (event.kind == PhysicsEventKind::BroadphaseCapacityExceeded) saw_capacity_event = true;
    if (event.kind == PhysicsEventKind::BroadphaseConfigChanged) saw_config_event = true;
  }
  REQUIRE(saw_capacity_event);
  REQUIRE(saw_config_event);
  // Expand the budget: next step publishes again.
  BroadphaseConfig expanded = world->broadphase_config();
  expanded.max_pairs = 100;
  REQUIRE(world->set_broadphase_config(expanded).ok());
  world->step_once();
  REQUIRE(world->broadphase_status().ok());
  REQUIRE(world->broadphase_pairs().size() == 15);
  REQUIRE(world->broadphase_generation().generation == gen + 1);
  // Stats surface carries the broadphase observability.
  const PhysicsStats stats = world->stats();
  REQUIRE(stats.broadphase_pairs_emitted == 15);
  REQUIRE(stats.broadphase_capacity_failures == 1);
  REQUIRE(stats.broadphase_peak_pairs == 15);
}

TEST_CASE("PhysicsWorld: ground plane pairs with resting and floating bodies",
          "[unit][physics][broadphase]") {
  auto world = make_world();
  activate_ready(*world, world::ChunkCoord{0, 0});
  ShapeDesc plane_desc;
  plane_desc.kind = ShapeKind::Plane;
  plane_desc.plane_normal = Vec3{0.0f, 1.0f, 0.0f};
  plane_desc.plane_offset = 0.0f;
  auto plane = world->request_shape(plane_desc);
  REQUIRE(plane.ok());
  auto box = world->request_shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  REQUIRE(box.ok());
  BodyDesc ground = world_body(1, BodyType::Static, world::WorldPosition{250.0, 0.0, 250.0},
                               plane.value(), Vec3{0.0f, 0.0f, 0.0f});
  REQUIRE(world->register_body(ground).ok());
  // Resting: AABB touches y=0.
  REQUIRE(world->register_body(world_body(2, BodyType::Dynamic,
                                          world::WorldPosition{100.0, 0.5, 250.0}, box.value(),
                                          Vec3{0.5f, 0.5f, 0.5f}))
              .ok());
  // Floating: AABB entirely above the plane solid? Plane solid is
  // y<=0; a body at y=10 does not intersect the solid, so no pair.
  REQUIRE(world->register_body(world_body(3, BodyType::Dynamic,
                                          world::WorldPosition{200.0, 10.0, 250.0}, box.value(),
                                          Vec3{0.5f, 0.5f, 0.5f}))
              .ok());
  world->step_once();
  const auto pairs = world->broadphase_pairs();
  REQUIRE(contains_pair(pairs, BodyId{31, 1}, BodyId{31, 2}));
  REQUIRE_FALSE(contains_pair(pairs, BodyId{31, 1}, BodyId{31, 3}));
  // Ray downward hits the plane candidate.
  RayCandidateQuery ray;
  ray.origin = world::WorldPosition{200.0, 20.0, 250.0};
  ray.direction = Vec3{0.0f, -1.0f, 0.0f};
  ray.max_distance_m = 100.0;
  auto hits = world->query_ray_candidates(ray);
  REQUIRE(hits.ok());
  const std::vector<BodyId> ids = hit_ids(hits.value());
  REQUIRE(std::find(ids.begin(), ids.end(), BodyId{31, 1}) != ids.end());
  REQUIRE(std::find(ids.begin(), ids.end(), BodyId{31, 3}) != ids.end());
}

// --- TD-M5-002-02: tiled heightfield bounds + extents cache -------------------

namespace {

ShapeDesc heightfield_desc(std::uint32_t nx, std::uint32_t nz, float cell, std::uint64_t seed) {
  ShapeDesc desc;
  desc.kind = ShapeKind::HeightField;
  desc.grid_nx = nx;
  desc.grid_nz = nz;
  desc.cell_size = cell;
  std::mt19937_64 rng(seed);
  std::uniform_real_distribution<float> height(-5.0f, 5.0f);
  desc.heights.resize(static_cast<std::size_t>(nx) * nz);
  for (float& h : desc.heights) h = height(rng);
  return desc;
}

// Independent full-scan reference for heightfield world bounds.
ShapeBounds heightfield_full_scan(const CookedShape& shape, const Vec3& position,
                                  const Quat& orientation) {
  const Mat4 m = orientation.normalized().to_mat4();
  auto apply = [&](double x, double y, double z, double& ox, double& oy, double& oz) {
    ox = m.m[0] * x + m.m[4] * y + m.m[8] * z + position.x;
    oy = m.m[1] * x + m.m[5] * y + m.m[9] * z + position.y;
    oz = m.m[2] * x + m.m[6] * y + m.m[10] * z + position.z;
  };
  double lox = 1e300, loy = 1e300, loz = 1e300, hix = -1e300, hiy = -1e300, hiz = -1e300;
  for (std::uint32_t gz = 0; gz < shape.grid_nz; ++gz) {
    for (std::uint32_t gx = 0; gx < shape.grid_nx; ++gx) {
      double wx, wy, wz;
      apply(static_cast<double>(gx) * shape.cell_size,
            shape.heights[static_cast<std::size_t>(gz) * shape.grid_nx + gx],
            static_cast<double>(gz) * shape.cell_size_z, wx, wy, wz);
      lox = std::min(lox, wx);
      loy = std::min(loy, wy);
      loz = std::min(loz, wz);
      hix = std::max(hix, wx);
      hiy = std::max(hiy, wy);
      hiz = std::max(hiz, wz);
    }
  }
  ShapeBounds bounds;
  bounds.min = Vec3{static_cast<float>(lox), static_cast<float>(loy), static_cast<float>(loz)};
  bounds.max = Vec3{static_cast<float>(hix), static_cast<float>(hiy), static_cast<float>(hiz)};
  return bounds;
}

Quat random_quat(std::mt19937_64& rng) {
  std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
  Quat q{dist(rng), dist(rng), dist(rng), dist(rng)};
  if (q.normalized().w == 0.0f && q.normalized().x == 0.0f) q = Quat::identity();
  return q.normalized();
}

}  // namespace

TEST_CASE("TD-M5-002-02: tiled heightfield bounds equal full scan under rotation",
          "[unit][physics][broadphase]") {
  auto world = make_world();
  std::mt19937_64 rng(424242);
  for (auto [nx, nz] : {std::pair{17u, 17u}, std::pair{33u, 21u}, std::pair{64u, 64u},
                        std::pair{2u, 2u}, std::pair{100u, 37u}}) {
    auto handle = world->request_shape(heightfield_desc(nx, nz, 1.5f, nx * 1000 + nz));
    REQUIRE(handle.ok());
    auto cooked = world->cooked_shape(handle.value());
    REQUIRE(cooked.ok());
    REQUIRE_FALSE(cooked.value()->heightfield_tiles.empty());
    for (int trial = 0; trial < 12; ++trial) {
      const Quat orientation = random_quat(rng);
      const Vec3 position{10.0f, -3.0f, 7.0f};
      auto bounds = shape_world_bounds(*cooked.value(), position, orientation);
      REQUIRE(bounds.ok());
      const ShapeBounds reference = heightfield_full_scan(*cooked.value(), position, orientation);
      const double tol = 1e-3;
      INFO("grid " << nx << "x" << nz << " trial " << trial);
      REQUIRE(std::abs(bounds.value().min.x - reference.min.x) <= tol);
      REQUIRE(std::abs(bounds.value().min.y - reference.min.y) <= tol);
      REQUIRE(std::abs(bounds.value().min.z - reference.min.z) <= tol);
      REQUIRE(std::abs(bounds.value().max.x - reference.max.x) <= tol);
      REQUIRE(std::abs(bounds.value().max.y - reference.max.y) <= tol);
      REQUIRE(std::abs(bounds.value().max.z - reference.max.z) <= tol);
      // Never under-covers: production min <= reference min + tol etc.
      REQUIRE(bounds.value().min.x <= reference.min.x + tol);
      REQUIRE(bounds.value().max.x >= reference.max.x - tol);
    }
  }
}

TEST_CASE("TD-M5-002-02: extents cache is bounded LRU with counted evictions",
          "[unit][physics][broadphase]") {
  auto world = make_world(0, 8);
  auto handle = world->request_shape(heightfield_desc(48, 48, 2.0f, 7));
  REQUIRE(handle.ok());
  std::mt19937_64 rng(13);
  // 40 distinct orientations into a capacity-8 cache.
  for (int i = 0; i < 40; ++i) {
    auto extents = world->shape_required_half_extents(handle.value(), random_quat(rng));
    REQUIRE(extents.ok());
  }
  PhysicsStats stats = world->stats();
  REQUIRE(stats.extents_cache_size <= 8);
  REQUIRE(stats.extents_cache_evictions > 0);
  REQUIRE(stats.extents_cache_misses >= 40);
  // Repeat one orientation: hit, and the value matches direct compute.
  const Quat fixed = Quat::from_axis_angle(Vec3{0.0f, 1.0f, 0.0f}, 0.7f);
  auto first = world->shape_required_half_extents(handle.value(), fixed);
  REQUIRE(first.ok());
  const std::uint64_t hits_before = world->stats().extents_cache_hits;
  auto second = world->shape_required_half_extents(handle.value(), fixed);
  REQUIRE(second.ok());
  REQUIRE(world->stats().extents_cache_hits == hits_before + 1);
  REQUIRE(first.value().x == second.value().x);
  auto cooked = world->cooked_shape(handle.value());
  REQUIRE(cooked.ok());
  auto direct = shape_required_half_extents(*cooked.value(), fixed);
  REQUIRE(direct.ok());
  REQUIRE(std::abs(first.value().x - direct.value().x) < 1e-4f);
  REQUIRE(std::abs(first.value().y - direct.value().y) < 1e-4f);
  REQUIRE(std::abs(first.value().z - direct.value().z) < 1e-4f);
}

// --- TD-M5-002-03: SAH BVH with median fallback --------------------------------

namespace {

ShapeDesc grid_mesh_desc(std::uint32_t cells, float spacing, std::uint64_t seed, bool sliver) {
  ShapeDesc desc;
  desc.kind = ShapeKind::TriangleMesh;
  std::mt19937_64 rng(seed);
  std::uniform_real_distribution<float> jitter(-0.1f, 0.1f);
  const std::uint32_t n = cells + 1;
  desc.vertices.reserve(static_cast<std::size_t>(n) * n);
  for (std::uint32_t z = 0; z < n; ++z) {
    for (std::uint32_t x = 0; x < n; ++x) {
      float y = jitter(rng);
      if (sliver) y = (x % 2 == 0) ? 0.0f : 30.0f;  // tall thin slivers
      desc.vertices.push_back(Vec3{x * spacing, y, z * spacing});
    }
  }
  for (std::uint32_t z = 0; z < cells; ++z) {
    for (std::uint32_t x = 0; x < cells; ++x) {
      const std::uint32_t a = z * n + x;
      const std::uint32_t b = a + 1;
      const std::uint32_t c = a + n;
      const std::uint32_t d = c + 1;
      desc.triangles.push_back({a, c, b});
      desc.triangles.push_back({b, c, d});
    }
  }
  return desc;
}

// Triangle-bounds candidate set by BVH traversal (AABB query).
std::set<std::uint32_t> bvh_aabb_candidates(const std::vector<Vec3>& vertices,
                                            const std::vector<std::array<std::uint32_t, 3>>& triangles,
                                            const std::vector<MeshBvhNode>& nodes,
                                            const std::vector<std::uint32_t>& order,
                                            const Vec3& qmin, const Vec3& qmax) {
  std::set<std::uint32_t> out;
  if (nodes.empty()) return out;
  auto overlaps = [](const Vec3& amin, const Vec3& amax, const Vec3& bmin, const Vec3& bmax) {
    return amin.x <= bmax.x && amax.x >= bmin.x && amin.y <= bmax.y && amax.y >= bmin.y &&
           amin.z <= bmax.z && amax.z >= bmin.z;
  };
  std::vector<std::uint32_t> stack{0};
  while (!stack.empty()) {
    const std::uint32_t node_index = stack.back();
    stack.pop_back();
    const MeshBvhNode& node = nodes[node_index];
    if (!overlaps(node.min, node.max, qmin, qmax)) continue;
    if (node.count > 0) {
      for (std::uint32_t i = node.first; i < node.first + node.count; ++i) {
        const std::uint32_t tri = order[i];
        Vec3 tmin = vertices[triangles[tri][0]];
        Vec3 tmax = tmin;
        for (int v = 1; v < 3; ++v) {
          const Vec3& p = vertices[triangles[tri][v]];
          tmin = Vec3{std::min(tmin.x, p.x), std::min(tmin.y, p.y), std::min(tmin.z, p.z)};
          tmax = Vec3{std::max(tmax.x, p.x), std::max(tmax.y, p.y), std::max(tmax.z, p.z)};
        }
        if (overlaps(tmin, tmax, qmin, qmax)) out.insert(tri);
      }
    } else {
      stack.push_back(node.left);
      stack.push_back(node.right);
    }
  }
  return out;
}

std::set<std::uint32_t> brute_triangle_candidates(
    const std::vector<Vec3>& vertices,
    const std::vector<std::array<std::uint32_t, 3>>& triangles, const Vec3& qmin,
    const Vec3& qmax) {
  std::set<std::uint32_t> out;
  for (std::uint32_t tri = 0; tri < triangles.size(); ++tri) {
    Vec3 tmin = vertices[triangles[tri][0]];
    Vec3 tmax = tmin;
    for (int v = 1; v < 3; ++v) {
      const Vec3& p = vertices[triangles[tri][v]];
      tmin = Vec3{std::min(tmin.x, p.x), std::min(tmin.y, p.y), std::min(tmin.z, p.z)};
      tmax = Vec3{std::max(tmax.x, p.x), std::max(tmax.y, p.y), std::max(tmax.z, p.z)};
    }
    if (tmin.x <= qmax.x && tmax.x >= qmin.x && tmin.y <= qmax.y && tmax.y >= qmin.y &&
        tmin.z <= qmax.z && tmax.z >= qmin.z) {
      out.insert(tri);
    }
  }
  return out;
}

}  // namespace

TEST_CASE("TD-M5-002-03: cooked meshes use SAH BVH, valid and depth-capped",
          "[unit][physics][broadphase]") {
  auto world = make_world();
  for (bool sliver : {false, true}) {
    auto handle = world->request_shape(grid_mesh_desc(24, 2.0f, sliver ? 5 : 3, sliver));
    REQUIRE(handle.ok());
    auto cooked = world->cooked_shape(handle.value());
    REQUIRE(cooked.ok());
    const CookedShape& shape = *cooked.value();
    REQUIRE(shape.mesh_bvh_builder == MeshBvhBuilder::BinnedSah);
    REQUIRE(shape.mesh_bvh_depth <= kMeshBvhMaxDepth);
    REQUIRE(shape.mesh_bvh_depth > 0);
    detail::MeshBvhBuildResult cooked_bvh;
    cooked_bvh.nodes = shape.mesh_bvh;
    cooked_bvh.triangle_order = shape.mesh_bvh_triangles;
    cooked_bvh.builder = shape.mesh_bvh_builder;
    cooked_bvh.max_depth = shape.mesh_bvh_depth;
    cooked_bvh.fallback_count = shape.mesh_bvh_fallback_count;
    REQUIRE(detail::validate_mesh_bvh(shape.mesh_vertices, shape.mesh_triangles, cooked_bvh)
                .ok());
    // SAH and median candidate sets agree with brute force.
    auto sah = detail::build_mesh_bvh_sah(shape.mesh_vertices, shape.mesh_triangles, nullptr);
    REQUIRE(sah.ok());
    auto median =
        detail::build_mesh_bvh_median(shape.mesh_vertices, shape.mesh_triangles, nullptr);
    REQUIRE(median.ok());
    std::mt19937_64 rng(9);
    std::uniform_real_distribution<float> pos(0.0f, 48.0f);
    for (int q = 0; q < 40; ++q) {
      const Vec3 center{pos(rng), 0.0f, pos(rng)};
      const Vec3 qmin{center.x - 5.0f, -40.0f, center.z - 5.0f};
      const Vec3 qmax{center.x + 5.0f, 40.0f, center.z + 5.0f};
      const auto reference =
          brute_triangle_candidates(shape.mesh_vertices, shape.mesh_triangles, qmin, qmax);
      const auto sah_set = bvh_aabb_candidates(shape.mesh_vertices, shape.mesh_triangles,
                                               sah.value().nodes, sah.value().triangle_order,
                                               qmin, qmax);
      const auto median_set = bvh_aabb_candidates(
          shape.mesh_vertices, shape.mesh_triangles, median.value().nodes,
          median.value().triangle_order, qmin, qmax);
      REQUIRE(sah_set == reference);
      REQUIRE(median_set == reference);
    }
  }
}

TEST_CASE("TD-M5-002-03: degenerate centroids fall back safely and stay valid",
          "[unit][physics][broadphase]") {
  // All triangles share one centroid: SAH cannot split by centroid
  // bins; the build must still produce a valid BVH (median
  // fallback / leaf) with the fallback recorded, never an invalid
  // structure.
  std::vector<Vec3> vertices;
  std::vector<std::array<std::uint32_t, 3>> triangles;
  for (int i = 0; i < 64; ++i) {
    const float r = 1.0f + static_cast<float>(i) * 0.01f;
    const std::uint32_t base = static_cast<std::uint32_t>(vertices.size());
    vertices.push_back(Vec3{-r, 0.0f, 0.0f});
    vertices.push_back(Vec3{r, 0.0f, 0.0f});
    vertices.push_back(Vec3{0.0f, r, 0.0f});
    triangles.push_back({base, base + 1, base + 2});
  }
  auto sah = detail::build_mesh_bvh_sah(vertices, triangles, nullptr);
  REQUIRE(sah.ok());
  REQUIRE(sah.value().max_depth <= kMeshBvhMaxDepth);
  REQUIRE(detail::validate_mesh_bvh(vertices, triangles, sah.value()).ok());
  const auto reference = brute_triangle_candidates(vertices, triangles, Vec3{-10, -10, -10},
                                                   Vec3{10, 10, 10});
  const auto got = bvh_aabb_candidates(vertices, triangles, sah.value().nodes,
                                       sah.value().triangle_order, Vec3{-10, -10, -10},
                                       Vec3{10, 10, 10});
  REQUIRE(got == reference);
  REQUIRE(got.size() == triangles.size());
}
