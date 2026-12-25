// WF-M5-003 design phase tests: broadphase/query contract pure
// functions (broadphase.h, spatial_query.h) and candidate spatial
// structures (benchmarks/broadphase_candidates.h) gated against a
// brute-force O(N^2) reference. Candidate completeness is the hard
// gate: raw candidates must cover every eligible tight-AABB pair,
// and tight-filtered candidates must equal the reference exactly.
//
// Also covers the TD-M5-002-02/03 re-review prototypes: tiled
// heightfield bounds must equal the full scan exactly, and the
// SAH BVH must cover every triangle exactly once.

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <set>
#include <vector>

#include "benchmarks/broadphase_candidates.h"
#include "benchmarks/bvh_sah.h"
#include "benchmarks/heightfield_bounds.h"
#include "weftforge/physics/broadphase.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/physics/spatial_query.h"

using namespace wf;
using namespace wf::physics;

namespace {

BroadphaseBodyInput make_body(std::uint64_t counter, BodyType type, double x, double y, double z,
                              double half = 0.5) {
  BroadphaseBodyInput body;
  body.id = BodyId{9, counter};
  body.shape = bench::bench_shape_handle(counter);
  body.type = type;
  body.aabb = bench::aabb_from_center_half(world::WorldPosition{x, y, z}, half, half, half);
  body.home_region = world::chunk_of(world::WorldPosition{x, y, z});
  body.registered_regions =
      regions_overlapped_by(world::WorldPosition{x, y, z}, Vec3{static_cast<float>(half),
                                                                 static_cast<float>(half),
                                                                 static_cast<float>(half)});
  body.shape_ready = true;
  body.region_active = true;
  return body;
}

bool contains_pair(const std::vector<BroadphasePair>& pairs, BodyId a, BodyId b) {
  auto pair = make_broadphase_pair(a, b);
  if (!pair) return false;
  return std::binary_search(pairs.begin(), pairs.end(), pair.value());
}

// Correctness gate shared by every candidate structure.
template <typename Structure>
void check_structure(const bench::BenchScene& scene, const char* label) {
  CAPTURE(label, scene.name);
  BroadphaseFilterContext context;
  const std::vector<BroadphasePair> reference = bench::brute_force_pairs(scene.bodies, context);

  bench::RegionedIndex<Structure> index;
  index.build(scene.bodies);
  std::vector<BroadphasePair> raw = index.generate_pairs(context, 1);
  // No duplicates, canonical order.
  REQUIRE(std::is_sorted(raw.begin(), raw.end()));
  REQUIRE(std::adjacent_find(raw.begin(), raw.end()) == raw.end());
  // Completeness: every reference pair is a raw candidate.
  for (const BroadphasePair& pair : reference) {
    INFO("missed candidate " << pair.a.low << "/" << pair.b.low);
    REQUIRE(contains_pair(raw, pair.a, pair.b));
  }
  // Tight-filtered candidates equal the reference exactly.
  const std::vector<BroadphasePair> tight =
      bench::tight_filter_pairs(raw, scene.bodies, context);
  REQUIRE(tight == reference);

  // Worker-count consistency on the query generation path.
  std::vector<BroadphasePair> by_query_1 = index.generate_pairs_by_query(1);
  bench::append_plane_pairs(scene.bodies, context, by_query_1);
  canonicalize_pairs(by_query_1);
  for (std::uint32_t workers : {2u, 4u, 8u}) {
    std::vector<BroadphasePair> by_query = index.generate_pairs_by_query(workers);
    bench::append_plane_pairs(scene.bodies, context, by_query);
    canonicalize_pairs(by_query);
    INFO("worker count " << workers);
    REQUIRE(by_query == by_query_1);
  }
  // Query path is also complete.
  const std::vector<BroadphasePair> tight_query =
      bench::tight_filter_pairs(by_query_1, scene.bodies, context);
  REQUIRE(tight_query == reference);

  // AABB queries: candidate superset of brute-force tight hits.
  std::mt19937_64 rng(4242);
  std::uniform_real_distribution<double> dist(-600.0, 600.0);
  for (int q = 0; q < 40; ++q) {
    const BroadphaseAabb bounds = bench::aabb_from_center_half(
        world::WorldPosition{dist(rng), 5.0, dist(rng)}, 25.0, 25.0, 25.0);
    std::vector<BodyId> hits;
    index.query_aabb(bounds, hits);
    std::sort(hits.begin(), hits.end());
    for (const BroadphaseBodyInput& body : scene.bodies) {
      if (body.unbounded_plane) continue;
      if (body.aabb.overlaps(bounds)) {
        INFO("query missed body " << body.id.low);
        REQUIRE(std::binary_search(hits.begin(), hits.end(), body.id));
      }
    }
  }
}

bench::BenchScene small_scene(std::uint64_t seed, int statics, int dynamics) {
  bench::BenchScene scene;
  scene.name = "small";
  std::mt19937_64 rng(seed);
  std::uniform_real_distribution<double> pos(-600.0, 600.0);
  std::uint64_t counter = 1;
  scene.bodies.push_back(bench::make_ground_plane(counter++));
  for (int i = 0; i < statics; ++i) {
    scene.bodies.push_back(bench::make_bench_body(
        counter++, BodyType::Static,
        bench::aabb_from_center_half(world::WorldPosition{pos(rng), 2.0, pos(rng)}, 1.5, 2.0,
                                     1.5)));
  }
  for (int i = 0; i < dynamics; ++i) {
    scene.bodies.push_back(bench::make_bench_body(
        counter++, i % 5 == 0 ? BodyType::Kinematic : BodyType::Dynamic,
        bench::aabb_from_center_half(world::WorldPosition{pos(rng), 1.0, pos(rng)}, 0.5, 0.5,
                                     0.5)));
  }
  bench::finish_scene(scene);
  return scene;
}

}  // namespace

TEST_CASE("broadphase pair normalization and canonicalization", "[physics][broadphase]") {
  const BodyId a{1, 5};
  const BodyId b{1, 9};
  auto pair = make_broadphase_pair(b, a);
  REQUIRE(pair.has_value());
  REQUIRE(pair->a == a);
  REQUIRE(pair->b == b);
  REQUIRE(!make_broadphase_pair(a, a).has_value());
  REQUIRE(!make_broadphase_pair(BodyId{}, b).has_value());

  std::vector<BroadphasePair> pairs = {{b, a}, {a, b}, {a, BodyId{1, 7}}, {BodyId{1, 7}, a}};
  const std::size_t removed = canonicalize_pairs(pairs);
  REQUIRE(removed == 2);
  REQUIRE(pairs.size() == 2);
  REQUIRE(std::is_sorted(pairs.begin(), pairs.end()));
}

TEST_CASE("broadphase AABB predicates are inclusive", "[physics][broadphase]") {
  const BroadphaseAabb a = bench::aabb_from_center_half(world::WorldPosition{0, 0, 0}, 1, 1, 1);
  const BroadphaseAabb touching =
      bench::aabb_from_center_half(world::WorldPosition{2, 0, 0}, 1, 1, 1);
  const BroadphaseAabb apart =
      bench::aabb_from_center_half(world::WorldPosition{2.1, 0, 0}, 1, 1, 1);
  REQUIRE(a.overlaps(touching));
  REQUIRE(!a.overlaps(apart));
  REQUIRE(a.contains(a));
  REQUIRE(a.expanded(0.5).contains(a));
  REQUIRE(a.united(apart).contains(apart));
  REQUIRE(a.valid());
  BroadphaseAabb invalid = a;
  invalid.max.x = -5.0;
  REQUIRE(!invalid.valid());
}

TEST_CASE("broadphase participation and filter rules", "[physics][broadphase]") {
  BroadphaseFilterContext context;
  const BroadphaseBodyInput dyn = make_body(1, BodyType::Dynamic, 0, 0, 0);
  const BroadphaseBodyInput dyn2 = make_body(2, BodyType::Dynamic, 0.5, 0, 0);
  const BroadphaseBodyInput stat = make_body(3, BodyType::Static, 0, 0, 0);
  const BroadphaseBodyInput stat2 = make_body(4, BodyType::Static, 0.5, 0, 0);
  const BroadphaseBodyInput kin = make_body(5, BodyType::Kinematic, 0, 0, 0);

  REQUIRE(broadphase_pair_exclusion(dyn, dyn2, context) == BroadphaseExclusion::None);
  REQUIRE(broadphase_pair_exclusion(dyn, stat, context) == BroadphaseExclusion::None);
  REQUIRE(broadphase_pair_exclusion(dyn, kin, context) == BroadphaseExclusion::None);
  REQUIRE(broadphase_pair_exclusion(stat, stat2, context) ==
          BroadphaseExclusion::StaticStaticPair);
  REQUIRE(broadphase_pair_exclusion(kin, stat, context) == BroadphaseExclusion::NonDynamicPair);
  REQUIRE(broadphase_pair_exclusion(kin, kin, context) == BroadphaseExclusion::SelfPair);
  REQUIRE(broadphase_pair_exclusion(dyn, dyn, context) == BroadphaseExclusion::SelfPair);

  // Symmetric layer/mask: both directions must admit.
  BroadphaseBodyInput layer2 = dyn;
  layer2.id = BodyId{9, 6};
  layer2.filter = CollisionFilter{2u, 1u};
  BroadphaseBodyInput rejects2 = dyn2;
  rejects2.filter = CollisionFilter{1u, 1u};  // mask excludes layer 2
  REQUIRE(broadphase_pair_exclusion(layer2, rejects2, context) ==
          BroadphaseExclusion::FilteredByLayerMask);
  BroadphaseBodyInput accepts2 = dyn2;
  accepts2.filter = CollisionFilter{1u, 0xFFFFFFFFu};
  REQUIRE(broadphase_pair_exclusion(layer2, accepts2, context) == BroadphaseExclusion::None);

  // Forbidden pairs.
  const BroadphaseFilterContext forbidden =
      make_broadphase_filter_context(kCollisionClassAll, {{dyn.id, dyn2.id}});
  REQUIRE(broadphase_pair_exclusion(dyn, dyn2, forbidden) == BroadphaseExclusion::ForbiddenPair);

  // Body-level exclusions.
  BroadphaseBodyInput not_ready = dyn;
  not_ready.shape_ready = false;
  REQUIRE(broadphase_body_exclusion(not_ready, context) == BroadphaseExclusion::ShapeNotReady);
  BroadphaseBodyInput inactive = dyn;
  inactive.region_active = false;
  REQUIRE(broadphase_body_exclusion(inactive, context) == BroadphaseExclusion::RegionInactive);
  BroadphaseBodyInput no_shape = dyn;
  no_shape.shape = ShapeHandle{};
  REQUIRE(broadphase_body_exclusion(no_shape, context) == BroadphaseExclusion::NoShape);
  BroadphaseBodyInput bad_id = dyn;
  bad_id.id = BodyId{};
  REQUIRE(broadphase_body_exclusion(bad_id, context) == BroadphaseExclusion::InvalidBodyId);
  BroadphaseFilterContext dynamics_only;
  dynamics_only.class_mask = kCollisionClassDynamic;
  REQUIRE(broadphase_body_exclusion(stat, dynamics_only) ==
          BroadphaseExclusion::FilteredByClass);
}

TEST_CASE("plane candidacy is an exact half-space test", "[physics][broadphase]") {
  const Vec3 up{0.0f, 1.0f, 0.0f};
  const BroadphaseAabb resting =
      bench::aabb_from_center_half(world::WorldPosition{0, 0.5, 0}, 0.5, 0.5, 0.5);
  const BroadphaseAabb floating =
      bench::aabb_from_center_half(world::WorldPosition{0, 5, 0}, 0.5, 0.5, 0.5);
  const BroadphaseAabb sunk =
      bench::aabb_from_center_half(world::WorldPosition{0, -2, 0}, 0.5, 0.5, 0.5);
  REQUIRE(plane_aabb_candidate(up, 0.0, resting));
  REQUIRE(!plane_aabb_candidate(up, 0.0, floating));
  REQUIRE(plane_aabb_candidate(up, 0.0, sunk));
  // Tilted plane: solid where x + y <= 0 (unnormalized normal).
  const Vec3 diagonal{1.0f, 1.0f, 0.0f};
  REQUIRE(plane_aabb_candidate(diagonal, 0.0,
                               bench::aabb_from_center_half(
                                   world::WorldPosition{-2, 0, 0}, 0.5, 0.5, 0.5)));
  REQUIRE(!plane_aabb_candidate(diagonal, 0.0,
                                bench::aabb_from_center_half(
                                    world::WorldPosition{2, 2, 0}, 0.5, 0.5, 0.5)));
}

TEST_CASE("snapshot canonicalization and validation", "[physics][broadphase]") {
  BroadphaseInputSnapshot snapshot;
  snapshot.step_index = 7;
  snapshot.bodies.push_back(make_body(2, BodyType::Dynamic, 10, 0, 0));
  snapshot.bodies.push_back(make_body(1, BodyType::Static, 0, 0, 0));
  snapshot.bodies.push_back(snapshot.bodies[0]);  // duplicate ID
  const std::size_t removed = canonicalize_broadphase_snapshot(snapshot);
  REQUIRE(removed == 1);
  REQUIRE(snapshot.bodies.size() == 2);
  REQUIRE(snapshot.bodies[0].id.low == 1);
  REQUIRE(validate_broadphase_snapshot(snapshot).ok());

  BroadphaseInputSnapshot bad = snapshot;
  bad.bodies[0].aabb.max.x = std::numeric_limits<double>::infinity();
  REQUIRE(!validate_broadphase_snapshot(bad).ok());
  BroadphaseInputSnapshot unsorted;
  unsorted.bodies.push_back(make_body(2, BodyType::Dynamic, 0, 0, 0));
  unsorted.bodies.push_back(make_body(1, BodyType::Dynamic, 0, 0, 0));
  REQUIRE(!validate_broadphase_snapshot(unsorted).ok());
}

TEST_CASE("spatial query predicates", "[physics][spatial_query]") {
  const BroadphaseAabb box =
      bench::aabb_from_center_half(world::WorldPosition{0, 0, 0}, 1, 1, 1);
  REQUIRE(aabb_sphere_intersects(box, world::WorldPosition{1.5, 0, 0}, 0.5));
  REQUIRE(!aabb_sphere_intersects(box, world::WorldPosition{2.0, 0, 0}, 0.5));
  REQUIRE(aabb_sphere_intersects(box, world::WorldPosition{0, 0, 0}, 0.1));

  // Ray entering the box.
  auto entry = ray_aabb_entry_distance(world::WorldPosition{-5, 0, 0}, Vec3{1, 0, 0}, 100.0, box);
  REQUIRE(entry.has_value());
  REQUIRE(entry.value() == Catch::Approx(4.0));
  // Origin inside: distance 0.
  auto inside = ray_aabb_entry_distance(world::WorldPosition{0, 0, 0}, Vec3{1, 0, 0}, 100.0, box);
  REQUIRE(inside.has_value());
  REQUIRE(inside.value() == Catch::Approx(0.0));
  // Parallel miss and pointing away.
  REQUIRE(!ray_aabb_entry_distance(world::WorldPosition{-5, 5, 0}, Vec3{1, 0, 0}, 100.0, box));
  REQUIRE(!ray_aabb_entry_distance(world::WorldPosition{5, 0, 0}, Vec3{1, 0, 0}, 100.0, box));
  // Unnormalized direction still yields world-space distance.
  auto scaled = ray_aabb_entry_distance(world::WorldPosition{-5, 0, 0}, Vec3{2, 0, 0}, 100.0, box);
  REQUIRE(scaled.has_value());
  REQUIRE(scaled.value() == Catch::Approx(4.0));
}

TEST_CASE("spatial query validation and hit canonicalization", "[physics][spatial_query]") {
  SphereQuery sphere;
  sphere.radius_m = -1.0;
  REQUIRE(!validate_sphere_query(sphere).ok());
  sphere.radius_m = 2.0;
  REQUIRE(validate_sphere_query(sphere).ok());

  RayCandidateQuery ray;
  ray.direction = Vec3{0, 0, 0};
  REQUIRE(!validate_ray_candidate_query(ray).ok());
  ray.direction = Vec3{0, 0, 1};
  REQUIRE(validate_ray_candidate_query(ray).ok());

  ShapeCandidateQuery shape_query;
  REQUIRE(!validate_shape_candidate_query(shape_query).ok());  // invalid handle

  std::vector<SpatialQueryHit> hits = {{BodyId{1, 3}, 5.0, SpatialQueryResultKind::Candidate},
                                       {BodyId{1, 1}, 9.0, SpatialQueryResultKind::Candidate},
                                       {BodyId{1, 3}, 2.0, SpatialQueryResultKind::Candidate},
                                       {BodyId{1, 2}, 7.0, SpatialQueryResultKind::Candidate}};
  REQUIRE(!canonicalize_query_hits(hits, SpatialQueryKind::RayCandidates, 0));
  REQUIRE(hits.size() == 3);
  REQUIRE(hits[0].body.low == 3);  // smallest sort key first
  REQUIRE(hits[0].sort_key == Catch::Approx(2.0));
  REQUIRE(canonicalize_query_hits(hits, SpatialQueryKind::RayCandidates, 2));
  REQUIRE(hits.size() == 2);

  std::vector<SpatialQueryHit> by_id = {{BodyId{1, 3}, 0.0, SpatialQueryResultKind::Candidate},
                                        {BodyId{1, 1}, 0.0, SpatialQueryResultKind::Candidate}};
  REQUIRE(!canonicalize_query_hits(by_id, SpatialQueryKind::Aabb, 0));
  REQUIRE(by_id[0].body.low == 1);
}

TEST_CASE("shape candidate bounds resolve through WF-M5-002 shapes", "[physics][spatial_query]") {
  PhysicsWorldConfig config;
  auto created = PhysicsWorld::create(config);
  REQUIRE(created.ok());
  PhysicsWorld& world = *created.value();
  ShapeDesc sphere_desc;
  sphere_desc.kind = ShapeKind::Sphere;
  sphere_desc.radius = 2.0f;
  auto handle = world.request_shape(sphere_desc);
  REQUIRE(handle.ok());
  auto cooked = world.cooked_shape(handle.value());
  REQUIRE(cooked.ok());
  auto bounds = shape_candidate_bounds(*cooked.value(), world::WorldPosition{10, 0, 0},
                                       Quat::identity());
  REQUIRE(bounds.ok());
  REQUIRE(bounds.value().min.x == Catch::Approx(8.0));
  REQUIRE(bounds.value().max.x == Catch::Approx(12.0));

  ShapeDesc plane_desc;
  plane_desc.kind = ShapeKind::Plane;
  plane_desc.plane_normal = Vec3{0, 1, 0};
  plane_desc.plane_offset = 0.0f;
  auto plane_handle = world.request_shape(plane_desc);
  REQUIRE(plane_handle.ok());
  auto plane_cooked = world.cooked_shape(plane_handle.value());
  REQUIRE(plane_cooked.ok());
  auto plane_bounds = shape_candidate_bounds(*plane_cooked.value(),
                                             world::WorldPosition{0, 0, 0}, Quat::identity());
  REQUIRE(!plane_bounds.ok());
  REQUIRE(plane_bounds.error().code == ErrorCode::Unavailable);
}

TEST_CASE("candidate structures match brute force on small scenes", "[physics][broadphase]") {
  const bench::BenchScene scene = small_scene(777, 150, 250);
  check_structure<bench::DynamicAabbTree>(scene, "dynamic_aabb_tree");
  check_structure<bench::SweepAndPrune>(scene, "sweep_and_prune");
  check_structure<bench::SpatialHashGrid>(scene, "spatial_hash_grid");
  check_structure<bench::HybridStaticDynamic>(scene, "hybrid");
}

TEST_CASE("candidate structures survive cross-region large bodies", "[physics][broadphase]") {
  bench::BenchScene scene;
  scene.name = "cross_region_small";
  std::uint64_t counter = 1;
  scene.bodies.push_back(bench::make_ground_plane(counter++));
  // Body centered exactly on the x=0 region border, spanning both.
  scene.bodies.push_back(bench::make_bench_body(
      counter++, BodyType::Dynamic,
      bench::aabb_from_center_half(world::WorldPosition{0, 5, 0}, 60.0, 5.0, 60.0)));
  scene.bodies.push_back(bench::make_bench_body(
      counter++, BodyType::Static,
      bench::aabb_from_center_half(world::WorldPosition{0, 2, 0}, 950.0, 2.0, 950.0)));
  std::mt19937_64 rng(99);
  std::uniform_real_distribution<double> pos(-550.0, 550.0);
  for (int i = 0; i < 120; ++i) {
    scene.bodies.push_back(bench::make_bench_body(
        counter++, i % 2 == 0 ? BodyType::Dynamic : BodyType::Static,
        bench::aabb_from_center_half(world::WorldPosition{pos(rng), 3.0, pos(rng)}, 2.0, 2.0,
                                     2.0)));
  }
  bench::finish_scene(scene);
  check_structure<bench::DynamicAabbTree>(scene, "dynamic_aabb_tree");
  check_structure<bench::SpatialHashGrid>(scene, "spatial_hash_grid");
  check_structure<bench::HybridStaticDynamic>(scene, "hybrid");
  check_structure<bench::SweepAndPrune>(scene, "sweep_and_prune");
}

TEST_CASE("candidate structures track moves, inserts, deletes", "[physics][broadphase]") {
  bench::BenchScene scene = small_scene(31337, 80, 120);
  BroadphaseFilterContext context;
  bench::DynamicAabbTree tree;
  std::vector<BroadphaseBodyInput> finite;
  for (const BroadphaseBodyInput& body : scene.bodies) {
    if (!body.unbounded_plane) finite.push_back(body);
  }
  tree.build(finite);
  // Move every dynamic body, delete some, insert new ones.
  std::mt19937_64 rng(5);
  std::uniform_real_distribution<double> shift(-30.0, 30.0);
  for (std::size_t i = 0; i < finite.size(); ++i) {
    if (finite[i].type == BodyType::Static) continue;
    const BroadphaseAabb moved = bench::aabb_from_center_half(
        world::WorldPosition{finite[i].aabb.center().x + shift(rng), 1.0,
                             finite[i].aabb.center().z + shift(rng)},
        0.5, 0.5, 0.5);
    finite[i].aabb = moved;
    tree.update_body(i, moved);
  }
  std::vector<BroadphaseBodyInput> alive_bodies;
  for (std::size_t i = 0; i < finite.size(); ++i) {
    if (i % 7 == 0) {
      tree.remove_body(i);
    } else {
      alive_bodies.push_back(finite[i]);
    }
  }
  for (int i = 0; i < 20; ++i) {
    BroadphaseBodyInput body = bench::make_bench_body(
        9000 + i, BodyType::Dynamic,
        bench::aabb_from_center_half(world::WorldPosition{shift(rng), 1.0, shift(rng)}, 0.5, 0.5,
                                     0.5));
    tree.insert_body(body);
    alive_bodies.push_back(body);
  }
  std::vector<BroadphasePair> raw = tree.generate_pairs_native();
  canonicalize_pairs(raw);
  std::vector<BroadphaseBodyInput> all_bodies = alive_bodies;
  all_bodies.push_back(bench::make_ground_plane(1));
  bench::append_plane_pairs(all_bodies, context, raw);
  canonicalize_pairs(raw);
  const std::vector<BroadphasePair> reference = bench::brute_force_pairs(all_bodies, context);
  for (const BroadphasePair& pair : reference) {
    REQUIRE(contains_pair(raw, pair.a, pair.b));
  }
  REQUIRE(bench::tight_filter_pairs(raw, all_bodies, context) == reference);
  // No deleted body remains queryable.
  std::vector<BodyId> hits;
  tree.query_aabb(bench::aabb_from_center_half(world::WorldPosition{0, 0, 0}, 2000, 100, 2000),
                  hits);
  std::set<BodyId> hit_set(hits.begin(), hits.end());
  for (std::size_t i = 0; i < finite.size(); ++i) {
    if (i % 7 == 0) REQUIRE(hit_set.count(finite[i].id) == 0);
  }
}

TEST_CASE("tiled heightfield bounds equal the full scan exactly", "[physics][heightfield]") {
  ShapeDesc desc;
  desc.kind = ShapeKind::HeightField;
  desc.grid_nx = 130;
  desc.grid_nz = 97;
  desc.cell_size = 2.0f;
  desc.heights.resize(static_cast<std::size_t>(desc.grid_nx) * desc.grid_nz);
  std::mt19937_64 rng(2024);
  std::uniform_real_distribution<float> heights(-8.0f, 25.0f);
  for (float& h : desc.heights) h = heights(rng);
  auto cooked = cook_shape(desc);
  REQUIRE(cooked.ok());

  bench::HeightfieldTileBounds tiled;
  tiled.build(*cooked.value());
  const Quat orientations[] = {Quat::identity(),
                               Quat::from_axis_angle(Vec3{0, 1, 0}, 0.7853981f),
                               Quat::from_axis_angle(Vec3{1, 0, 0}, 0.3f),
                               Quat::from_axis_angle(Vec3{1, 1, 1}, 1.1f)};
  for (const Quat& orientation : orientations) {
    auto expected = shape_world_bounds(*cooked.value(), Vec3{1000.0f, -5.0f, 2000.0f},
                                       orientation);
    REQUIRE(expected.ok());
    const ShapeBounds actual = tiled.bounds(Vec3{1000.0f, -5.0f, 2000.0f}, orientation);
    REQUIRE(actual.min.x == Catch::Approx(expected.value().min.x).margin(1e-4));
    REQUIRE(actual.min.y == Catch::Approx(expected.value().min.y).margin(1e-4));
    REQUIRE(actual.min.z == Catch::Approx(expected.value().min.z).margin(1e-4));
    REQUIRE(actual.max.x == Catch::Approx(expected.value().max.x).margin(1e-4));
    REQUIRE(actual.max.y == Catch::Approx(expected.value().max.y).margin(1e-4));
    REQUIRE(actual.max.z == Catch::Approx(expected.value().max.z).margin(1e-4));
  }
}

TEST_CASE("SAH BVH covers every triangle exactly once", "[physics][bvh]") {
  std::vector<Vec3> vertices;
  std::vector<std::array<std::uint32_t, 3>> triangles;
  std::mt19937_64 rng(8080);
  std::uniform_real_distribution<float> dist(-50.0f, 50.0f);
  for (int i = 0; i < 600; ++i) {
    const std::uint32_t base = static_cast<std::uint32_t>(vertices.size());
    vertices.push_back(Vec3{dist(rng), dist(rng), dist(rng)});
    vertices.push_back(Vec3{dist(rng), dist(rng), dist(rng)});
    vertices.push_back(Vec3{dist(rng), dist(rng), dist(rng)});
    triangles.push_back({base, base + 1, base + 2});
  }
  const bench::SahBvhResult sah = bench::build_sah_bvh(vertices, triangles);
  std::vector<std::uint32_t> covered = sah.triangle_order;
  std::sort(covered.begin(), covered.end());
  REQUIRE(covered.size() == triangles.size());
  for (std::uint32_t i = 0; i < covered.size(); ++i) REQUIRE(covered[i] == i);
  // Every leaf references a valid range; internal nodes have no count.
  for (const MeshBvhNode& node : sah.nodes) {
    if (node.count > 0) {
      REQUIRE(node.first + node.count <= sah.triangle_order.size());
    } else {
      REQUIRE(node.left < sah.nodes.size());
      REQUIRE(node.right < sah.nodes.size());
    }
  }
  // Candidate traversal finds at least the triangles a brute-force
  // bounds scan finds (candidate superset at bounds level).
  const BroadphaseAabb query =
      bench::aabb_from_center_half(world::WorldPosition{0, 0, 0}, 20, 20, 20);
  const bench::BvhTraversalStats stats =
      bench::bvh_aabb_candidates(sah.nodes, sah.triangle_order, vertices, triangles, query);
  std::uint64_t brute = 0;
  for (const auto& tri : triangles) {
    if (bench::triangle_bounds(vertices, tri).overlaps(query)) ++brute;
  }
  REQUIRE(stats.triangle_candidates == brute);
}
