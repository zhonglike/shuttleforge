// WF-WORLD-001 Phase D tests: PhysicsTeleportAdapter (003
// spatial-index adaptation) + PhysicsLandingProvider skeleton.
// Covers the stage verdict contract (docs/reviews/
// WORLD_001_C_STAGE_VERDICT.md): prepare/commit/abort two-phase
// semantics, index follows the body at the step boundary with
// no stale pairs, contact invalidation rides the WF-M5-004
// TeleportCommitted hook (prepare never breaks contacts),
// region unload/restore rebuild, shape-revision currency, the
// five distinguishable provider outcomes, and end-to-end
// TeleportService integration. Deterministic: fixed scenes, no
// wall-clock assertions.

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "weftforge/physics/collision_shape.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/physics/teleport_adapter.h"
#include "weftforge/world/heightfield_landing.h"
#include "weftforge/world/partition.h"
#include "weftforge/world/teleport_service.h"
#include "weftforge/world/world_instance.h"

using namespace wf::physics;
using wf::ErrorCode;
using wf::JobSystem;
using wf::Quat;
using wf::Vec3;
namespace w = wf::world;

namespace {

ShapeDesc sphere_desc(float radius) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Sphere;
  desc.radius = radius;
  return desc;
}
ShapeDesc box_desc(Vec3 half) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Box;
  desc.half_extents = half;
  return desc;
}
ShapeDesc capsule_desc(float radius, float half_height) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Capsule;
  desc.radius = radius;
  desc.half_height = half_height;
  return desc;
}
ShapeDesc plane_desc() {
  ShapeDesc desc;
  desc.kind = ShapeKind::Plane;
  desc.plane_normal = Vec3{0, 1, 0};
  desc.plane_offset = 0.0f;
  return desc;
}

BodyId body_id(std::uint64_t counter) { return BodyId{77, counter}; }

void activate_ready(PhysicsWorld& world, w::ChunkCoord coord) {
  REQUIRE(world.activate_region(coord).ok());
  REQUIRE(world.mark_region_static_ready(coord).ok());
}

bool contains_id(const std::vector<BodyId>& ids, BodyId id) {
  return std::find(ids.begin(), ids.end(), id) != ids.end();
}

bool pair_present(const std::vector<BroadphasePair>& pairs, BodyId a, BodyId b) {
  auto pair = make_broadphase_pair(a, b);
  if (!pair) return false;
  return std::binary_search(pairs.begin(), pairs.end(), pair.value());
}

// Physics world with regions (0,0),(1,0),(2,0) active+ready, a
// kinematic character capsule (id 1) at (250,0.9,250) with a
// known velocity, and helpers to add bodies.
struct PhysicsFixture {
  // actor/home are declared before adapter: make_world() runs
  // during adapter's member initialization and uses both.
  const BodyId actor = body_id(1);
  const w::WorldPosition home{250.0, 0.9, 250.0};
  std::unique_ptr<PhysicsWorld> world;
  ShapeHandle capsule;
  ShapeHandle box;
  ShapeHandle sphere;
  PhysicsTeleportAdapter adapter;

  PhysicsFixture() : adapter(make_world()) {}

  PhysicsWorld& make_world() {
    auto created = PhysicsWorld::create(PhysicsWorldConfig{});
    REQUIRE(created.ok());
    world = std::move(created.value());
    capsule = world->request_shape(capsule_desc(0.35f, 0.55f)).value();
    box = world->request_shape(box_desc(Vec3{0.5f, 0.5f, 0.5f})).value();
    sphere = world->request_shape(sphere_desc(0.5f)).value();
    activate_ready(*world, w::ChunkCoord{0, 0});
    activate_ready(*world, w::ChunkCoord{1, 0});
    activate_ready(*world, w::ChunkCoord{2, 0});
    BodyDesc desc;
    desc.id = actor;
    desc.type = BodyType::Kinematic;
    desc.character = true;
    desc.position = home;
    desc.shape = capsule;
    desc.collider_half_extents = Vec3{0.35f, 0.9f, 0.35f};
    desc.linear_velocity = Vec3{1.0f, 2.0f, 3.0f};
    auto registered = world->register_body(desc);
    INFO("register_body error: "
         << (registered ? std::string("none") : registered.error().message));
    REQUIRE(registered.ok());
    return *world;
  }

  BodyId add_box(std::uint64_t counter, BodyType type, w::WorldPosition pos) {
    BodyDesc desc;
    desc.id = body_id(counter);
    desc.type = type;
    desc.position = pos;
    desc.shape = box;
    desc.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
    REQUIRE(world->register_body(desc).ok());
    return desc.id;
  }

  w::TeleportRequest request_to(w::WorldPosition dest) {
    w::TeleportRequest request;
    request.actor = actor;
    request.destination = dest;
    request.target_orientation = Quat::identity();
    request.velocity_policy = w::VelocityPolicyKind::ClearVelocity;
    request.source = "test";
    return request;
  }

  std::vector<BodyId> overlap_ids(w::WorldPosition center, double half = 2.0) {
    OverlapQuery query;
    query.bounds.min = w::WorldPosition{center.x - half, center.y - half,
                                        center.z - half};
    query.bounds.max = w::WorldPosition{center.x + half, center.y + half,
                                        center.z + half};
    auto result = world->query_overlap(query);
    REQUIRE(result.ok());
    std::vector<BodyId> ids;
    for (const SpatialQueryHit& hit : result.value().hits) ids.push_back(hit.body);
    return ids;
  }
};

}  // namespace

TEST_CASE("screening error classification keeps the five classes distinct",
          "[unit][teleport][physics]") {
  REQUIRE(classify_screening_error(ErrorCode::NotFound) ==
          PhysicsScreeningOutcome::GeometryMissing);
  REQUIRE(classify_screening_error(ErrorCode::ParseError) ==
          PhysicsScreeningOutcome::GeometryMissing);
  REQUIRE(classify_screening_error(ErrorCode::Unavailable) ==
          PhysicsScreeningOutcome::GeometryMissing);
  REQUIRE(classify_screening_error(ErrorCode::CapacityExceeded) ==
          PhysicsScreeningOutcome::CapacityExceeded);
  REQUIRE(classify_screening_error(ErrorCode::AllocationFailed) ==
          PhysicsScreeningOutcome::AllocationFailed);
  REQUIRE(classify_screening_error(ErrorCode::InvalidArgument) ==
          PhysicsScreeningOutcome::QueryFailed);
  REQUIRE(classify_screening_error(ErrorCode::Internal) ==
          PhysicsScreeningOutcome::QueryFailed);
  REQUIRE(classify_screening_error(ErrorCode::ShutDown) ==
          PhysicsScreeningOutcome::QueryFailed);
  // Names are distinct and machine-readable.
  const PhysicsScreeningOutcome all[] = {
      PhysicsScreeningOutcome::ClearAtBoundsLevel,
      PhysicsScreeningOutcome::CandidatesPresent,
      PhysicsScreeningOutcome::GeometryMissing,
      PhysicsScreeningOutcome::QueryFailed,
      PhysicsScreeningOutcome::CapacityExceeded,
      PhysicsScreeningOutcome::AllocationFailed};
  std::vector<std::string> names;
  for (PhysicsScreeningOutcome outcome : all) {
    names.emplace_back(to_string(outcome));
    REQUIRE(!names.back().empty());
  }
  std::sort(names.begin(), names.end());
  REQUIRE(std::adjacent_find(names.begin(), names.end()) == names.end());
}

TEST_CASE("adapter prepare screens the destination and mutates nothing",
          "[unit][teleport][physics]") {
  PhysicsFixture fx;
  fx.world->step_once();
  // WF-M5-005: the kinematic actor integrates its velocity each
  // step; zero-side-effect baselines are taken after the step.
  const w::WorldPosition pos_before =
      fx.world->body_state(fx.actor).value().position;
  const std::uint64_t generation = fx.world->broadphase_generation().generation;
  const auto pairs_before = fx.world->broadphase_pairs();

  auto prepared = fx.adapter.prepare(fx.request_to({750.0, 0.9, 250.0}),
                                     w::WorldPosition{750.0, 0.9, 250.0});
  REQUIRE(prepared.ok());
  // Velocity policies resolve against the body's real velocity.
  REQUIRE(prepared.value()->current_velocity.has_value());
  const Vec3 velocity = prepared.value()->current_velocity.value();
  CHECK(velocity.x == 1.0f);
  CHECK(velocity.y == 2.0f);
  CHECK(velocity.z == 3.0f);

  const auto& screening = fx.adapter.last_screening();
  REQUIRE(screening.has_value());
  REQUIRE(screening.value().outcome == PhysicsScreeningOutcome::ClearAtBoundsLevel);
  REQUIRE(screening.value().generation == generation);
  REQUIRE(screening.value().candidate_count == 0);
  REQUIRE(screening.value().destination_region_active);

  // Zero side effects: position, generation, pairs unchanged.
  REQUIRE(fx.world->body_state(fx.actor).value().position == pos_before);
  REQUIRE(fx.world->broadphase_generation().generation == generation);
  REQUIRE(fx.world->broadphase_pairs() == pairs_before);
  REQUIRE(fx.adapter.stats().prepares == 1);
  REQUIRE(fx.adapter.stats().prepare_rejections == 0);
  REQUIRE(fx.adapter.stats().screenings_clear == 1);
}

TEST_CASE("adapter prepare rejects missing body and stale shape revision",
          "[unit][teleport][physics]") {
  PhysicsFixture fx;
  fx.world->step_once();
  const w::WorldPosition pos_before =
      fx.world->body_state(fx.actor).value().position;

  w::TeleportRequest ghost = fx.request_to({750.0, 0.9, 250.0});
  ghost.actor = body_id(99);
  auto missing = fx.adapter.prepare(ghost, ghost.destination);
  REQUIRE(!missing.ok());
  REQUIRE(missing.error().code == ErrorCode::NotFound);
  REQUIRE(fx.adapter.last_screening().value().outcome ==
          PhysicsScreeningOutcome::GeometryMissing);
  REQUIRE(fx.world->body_state(fx.actor).value().position == pos_before);

  // Cook-version bump makes the body's shape revision stale:
  // prepare must reject by name, never screen on stale geometry.
  REQUIRE(fx.world->set_shape_cook_version(kCollisionCookVersion + 1).ok());
  auto stale = fx.adapter.prepare(fx.request_to({750.0, 0.9, 250.0}),
                                  w::WorldPosition{750.0, 0.9, 250.0});
  REQUIRE(!stale.ok());
  REQUIRE(stale.error().code == ErrorCode::ParseError);
  REQUIRE(fx.adapter.last_screening().value().outcome ==
          PhysicsScreeningOutcome::GeometryMissing);
  REQUIRE(fx.adapter.stats().prepare_rejections == 2);

  // Recovery path: recook + re-register at the current revision.
  auto recooked = fx.world->recook_shape(fx.capsule);
  REQUIRE(recooked.ok());
  REQUIRE(fx.world->unregister_body(fx.actor).ok());
  BodyDesc desc;
  desc.id = fx.actor;
  desc.type = BodyType::Kinematic;
  desc.character = true;
  desc.position = fx.home;
  desc.shape = recooked.value();
  desc.collider_half_extents = Vec3{0.35f, 0.9f, 0.35f};
  REQUIRE(fx.world->register_body(desc).ok());
  fx.world->step_once();
  auto recovered = fx.adapter.prepare(fx.request_to({750.0, 0.9, 250.0}),
                                      w::WorldPosition{750.0, 0.9, 250.0});
  REQUIRE(recovered.ok());
}

TEST_CASE("adapter screens no-shape bodies on declared bounds",
          "[unit][teleport][physics]") {
  PhysicsFixture fx;
  BodyDesc desc;
  desc.id = body_id(5);
  desc.type = BodyType::Kinematic;  // exact landing check (005 dynamics)
  desc.position = w::WorldPosition{250.0, 5.0, 250.0};
  desc.collider_half_extents = Vec3{1.0f, 1.0f, 1.0f};  // no shape
  REQUIRE(fx.world->register_body(desc).ok());
  fx.world->step_once();

  w::TeleportRequest request = fx.request_to({750.0, 5.0, 250.0});
  request.actor = body_id(5);
  auto prepared = fx.adapter.prepare(request, request.destination);
  REQUIRE(prepared.ok());
  REQUIRE(fx.adapter.last_screening().value().detail.find("declared bounds") !=
          std::string::npos);
  fx.adapter.commit(*prepared.value(), std::nullopt, std::nullopt, Quat::identity());
  fx.world->step_once();  // WF-M5-005: commit applies at the step boundary
  REQUIRE(fx.world->body_state(body_id(5)).value().position ==
          w::WorldPosition{750.0, 5.0, 250.0});
}

TEST_CASE("bounds candidates at destination do not reject prepare",
          "[unit][teleport][physics]") {
  PhysicsFixture fx;
  // Diagonal occupant: AABBs overlap (bounds candidate) but the
  // exact capsule-box separation is positive (0.424 > r 0.35).
  const BodyId occupant = fx.add_box(2, BodyType::Static, {750.8, 0.5, 250.8});
  fx.world->step_once();

  auto prepared = fx.adapter.prepare(fx.request_to({750.0, 0.9, 250.0}),
                                     w::WorldPosition{750.0, 0.9, 250.0});
  // Bounds candidates are not proof of collision: WF-WORLD-001
  // E-004 exact validation finds no penetration, so prepare
  // succeeds and records occupancy. (Exact penetration rejects;
  // see test_teleport_landing_validation.cpp.)
  REQUIRE(prepared.ok());
  const auto& screening = fx.adapter.last_screening().value();
  REQUIRE(screening.outcome == PhysicsScreeningOutcome::CandidatesPresent);
  REQUIRE(screening.candidate_count >= 1);
  REQUIRE(contains_id(screening.candidates, occupant));
  REQUIRE(!contains_id(screening.candidates, fx.actor));  // self excluded
  REQUIRE(fx.adapter.stats().screenings_candidates == 1);
}

TEST_CASE("commit moves the body and the index follows at the step boundary",
          "[unit][teleport][physics]") {
  PhysicsFixture fx;
  // Dynamic neighbors: K-S pairs are excluded from solver
  // candidacy (003 participation), D-K pairs participate.
  const BodyId origin_neighbor = fx.add_box(2, BodyType::Dynamic, {250.4, 0.5, 250.0});
  const BodyId dest_neighbor = fx.add_box(3, BodyType::Dynamic, {750.8, 0.5, 250.8});
  fx.world->step_once();
  REQUIRE(pair_present(fx.world->broadphase_pairs(), fx.actor, origin_neighbor));
  const std::uint64_t generation_before =
      fx.world->broadphase_generation().generation;

  const w::WorldPosition dest{750.0, 0.9, 250.0};
  auto prepared = fx.adapter.prepare(fx.request_to(dest), dest);
  REQUIRE(prepared.ok());
  const Quat yaw90 = Quat::from_axis_angle(Vec3{0, 1, 0}, 1.5707963f);
  fx.adapter.commit(*prepared.value(), Vec3{0, 0, 0}, std::nullopt, yaw90);

  // WF-M5-005: commit queues; the published generation still
  // describes the pre-commit step until the boundary applies it.
  REQUIRE(fx.world->broadphase_generation().generation == generation_before);
  REQUIRE(!contains_id(fx.overlap_ids(dest), fx.actor));

  fx.world->step_once();
  const BodyState moved = fx.world->body_state(fx.actor).value();
  REQUIRE(moved.position == dest);
  const Quat expected_q = yaw90.normalized();
  CHECK(std::abs(moved.orientation.x - expected_q.x) < 1e-6f);
  CHECK(std::abs(moved.orientation.y - expected_q.y) < 1e-6f);
  CHECK(std::abs(moved.orientation.z - expected_q.z) < 1e-6f);
  CHECK(std::abs(moved.orientation.w - expected_q.w) < 1e-6f);
  REQUIRE(fx.world->broadphase_generation().generation > generation_before);
  // New position queryable, old position clean, pairs rebuilt.
  REQUIRE(contains_id(fx.overlap_ids(dest), fx.actor));
  REQUIRE(!contains_id(fx.overlap_ids(fx.home), fx.actor));
  const auto pairs = fx.world->broadphase_pairs();
  REQUIRE(pair_present(pairs, fx.actor, dest_neighbor));
  REQUIRE(!pair_present(pairs, fx.actor, origin_neighbor));
  REQUIRE(fx.adapter.stats().commits == 1);
  REQUIRE(fx.adapter.stats().consistency_errors == 0);
  REQUIRE(fx.adapter.applies_orientation());
  REQUIRE(fx.adapter.applies_velocity());  // WF-M5-005 step-boundary commit
}

TEST_CASE("prepare keeps contacts; commit invalidates via TeleportCommitted",
          "[unit][teleport][physics]") {
  PhysicsFixture fx;
  // Overlapping dynamic box at the actor's home: D-K resting
  // contact (K-S pairs generate no solver contacts).
  fx.add_box(2, BodyType::Dynamic, {250.0, 0.5, 250.0});
  fx.world->step_once();
  REQUIRE(fx.world->contact_manifolds()->size() == 1);
  const auto invalidations_before =
      fx.world->narrowphase_metrics().invalidations_teleport;

  auto prepared = fx.adapter.prepare(fx.request_to({750.0, 0.9, 250.0}),
                                     w::WorldPosition{750.0, 0.9, 250.0});
  REQUIRE(prepared.ok());
  // prepare must not break current contacts.
  REQUIRE(fx.world->contact_manifolds()->size() == 1);

  fx.adapter.commit(*prepared.value(), std::nullopt, std::nullopt, Quat::identity());
  // WF-M5-005: the commit applies at the step boundary; the
  // TeleportCommitted invalidation fires there.
  fx.world->step_once();
  REQUIRE(fx.world->contact_manifolds()->empty());
  const auto invalidations_after =
      fx.world->narrowphase_metrics().invalidations_teleport;
  REQUIRE(invalidations_after > invalidations_before);
}

TEST_CASE("abort leaves physics untouched", "[unit][teleport][physics]") {
  PhysicsFixture fx;
  fx.add_box(2, BodyType::Dynamic, {250.0, 0.5, 250.0});
  fx.world->step_once();
  const w::WorldPosition pos_before =
      fx.world->body_state(fx.actor).value().position;
  const auto pairs_before = fx.world->broadphase_pairs();
  REQUIRE(fx.world->contact_manifolds()->size() == 1);

  auto prepared = fx.adapter.prepare(fx.request_to({750.0, 0.9, 250.0}),
                                     w::WorldPosition{750.0, 0.9, 250.0});
  REQUIRE(prepared.ok());
  fx.adapter.abort(*prepared.value());
  REQUIRE(fx.world->body_state(fx.actor).value().position == pos_before);
  REQUIRE(fx.world->broadphase_pairs() == pairs_before);
  REQUIRE(fx.world->contact_manifolds()->size() == 1);
  REQUIRE(fx.adapter.stats().aborts == 1);
  REQUIRE(fx.adapter.stats().commits == 0);
}

TEST_CASE("commit after unregister counts a consistency error, never crashes",
          "[unit][teleport][physics]") {
  PhysicsFixture fx;
  fx.world->step_once();
  auto prepared = fx.adapter.prepare(fx.request_to({750.0, 0.9, 250.0}),
                                     w::WorldPosition{750.0, 0.9, 250.0});
  REQUIRE(prepared.ok());
  REQUIRE(fx.world->unregister_body(fx.actor).ok());
  fx.adapter.commit(*prepared.value(), std::nullopt, std::nullopt, Quat::identity());
  REQUIRE(fx.adapter.stats().consistency_errors == 1);
  REQUIRE(!fx.adapter.last_consistency_error().empty());
  REQUIRE(!fx.world->body_state(fx.actor));
}

TEST_CASE("revision drift at commit is observable; stale screening not reusable",
          "[unit][teleport][physics]") {
  PhysicsFixture fx;
  fx.world->step_once();
  auto prepared = fx.adapter.prepare(fx.request_to({750.0, 0.9, 250.0}),
                                     w::WorldPosition{750.0, 0.9, 250.0});
  REQUIRE(prepared.ok());
  const auto& credential =
      dynamic_cast<PhysicsPreparedTeleport&>(*prepared.value());
  REQUIRE(screening_current(*fx.world, credential.screening));

  // A new step publishes a new generation: the old screening is
  // stale and must not be reused.
  fx.world->step_once();
  REQUIRE(!screening_current(*fx.world, credential.screening));

  // Commit still applies the position (the world layer already
  // committed in service flows) but records the drift.
  fx.adapter.commit(*prepared.value(), std::nullopt, std::nullopt, Quat::identity());
  REQUIRE(fx.adapter.stats().revision_drifts >= 1);
  fx.world->step_once();  // WF-M5-005 step-boundary application
  REQUIRE(fx.world->body_state(fx.actor).value().position ==
          w::WorldPosition{750.0, 0.9, 250.0});

  // Hard-failure screenings are never current.
  PhysicsScreeningResult failed;
  failed.outcome = PhysicsScreeningOutcome::GeometryMissing;
  failed.body = fx.actor;
  REQUIRE(!screening_current(*fx.world, failed));
}

TEST_CASE("region unload captures the teleported body; restore rebuilds the index",
          "[unit][teleport][physics]") {
  PhysicsFixture fx;
  fx.world->step_once();
  const w::WorldPosition dest{1250.0, 0.9, 250.0};  // region (2,0)
  auto prepared = fx.adapter.prepare(fx.request_to(dest), dest);
  REQUIRE(prepared.ok());
  fx.adapter.commit(*prepared.value(), std::nullopt, std::nullopt, Quat::identity());
  fx.world->step_once();
  REQUIRE(contains_id(fx.overlap_ids(dest), fx.actor));

  auto captured = fx.world->deactivate_region(w::ChunkCoord{2, 0});
  REQUIRE(captured.ok());
  REQUIRE(!fx.world->body_state(fx.actor));  // unregistered by deactivation
  bool captured_at_dest = false;
  for (const auto& record : captured.value().bodies) {
    if (record.id == fx.actor) captured_at_dest = record.position == dest;
  }
  REQUIRE(captured_at_dest);

  activate_ready(*fx.world, w::ChunkCoord{2, 0});
  // WF-M5-007 P1: activation auto-restored the captured state.
  REQUIRE(fx.world->body_state(fx.actor).value().position == dest);
  fx.world->step_once();
  REQUIRE(contains_id(fx.overlap_ids(dest), fx.actor));
  REQUIRE(!contains_id(fx.overlap_ids(fx.home), fx.actor));
}

TEST_CASE("capacity trip classifies CapacityExceeded and rejects prepare",
          "[unit][teleport][physics]") {
  PhysicsFixture fx;
  fx.add_box(2, BodyType::Dynamic, {250.4, 0.5, 250.0});
  fx.add_box(3, BodyType::Dynamic, {250.8, 0.5, 250.0});
  BroadphaseConfig config = fx.world->broadphase_config();
  config.max_pairs = 1;
  REQUIRE(fx.world->set_broadphase_config(config).ok());
  fx.world->step_once();
  const w::WorldPosition pos_before =
      fx.world->body_state(fx.actor).value().position;
  REQUIRE(!fx.world->broadphase_status());
  REQUIRE(fx.world->broadphase_status().error().code ==
          ErrorCode::CapacityExceeded);

  auto prepared = fx.adapter.prepare(fx.request_to({750.0, 0.9, 250.0}),
                                     w::WorldPosition{750.0, 0.9, 250.0});
  REQUIRE(!prepared.ok());
  REQUIRE(prepared.error().code == ErrorCode::CapacityExceeded);
  REQUIRE(fx.adapter.last_screening().value().outcome ==
          PhysicsScreeningOutcome::CapacityExceeded);
  REQUIRE(fx.world->body_state(fx.actor).value().position == pos_before);
}

namespace {

struct StubGroundProvider final : w::ILandingSafetyProvider {
  w::LandingGrade grade = w::LandingGrade::GroundOnly;
  w::LandingAssessment assess(const w::TeleportRequest& /*request*/,
                              const w::WorldPosition& destination) override {
    w::LandingAssessment out;
    out.grade = grade;
    out.landing = destination;
    out.detail = "ground_only";
    return out;
  }
};

}  // namespace

TEST_CASE("physics landing provider: E-004 exact grades and vetoes",
          "[unit][teleport][physics]") {
  PhysicsFixture fx;
  fx.world->step_once();
  StubGroundProvider ground;
  PhysicsLandingProvider provider(*fx.world, &ground);

  // Clear + inner GroundOnly + complete region coverage:
  // E-004 grants PhysicsValidated (exact overlap clear, inner
  // ground support, fresh generation-bound proof).
  auto clear = provider.assess(fx.request_to({750.0, 0.9, 250.0}),
                               w::WorldPosition{750.0, 0.9, 250.0});
  REQUIRE(clear.grade == w::LandingGrade::PhysicsValidated);
  REQUIRE(clear.detail.find("physics_validated") != std::string::npos);
  REQUIRE(provider.screenings(PhysicsScreeningOutcome::ClearAtBoundsLevel) == 1);

  // Candidates veto the inner determination.
  fx.add_box(2, BodyType::Static, {750.0, 0.5, 250.0});
  fx.world->step_once();
  auto vetoed = provider.assess(fx.request_to({750.0, 0.9, 250.0}),
                                w::WorldPosition{750.0, 0.9, 250.0});
  REQUIRE(vetoed.grade == w::LandingGrade::Unknown);
  REQUIRE(vetoed.detail.find("landing_blocked") != std::string::npos);
  REQUIRE(provider.screenings(PhysicsScreeningOutcome::CandidatesPresent) == 1);

  // Missing body: geometry missing class.
  w::TeleportRequest ghost = fx.request_to({750.0, 0.9, 250.0});
  ghost.actor = body_id(99);
  auto missing = provider.assess(ghost, ghost.destination);
  REQUIRE(missing.grade == w::LandingGrade::Unknown);
  REQUIRE(missing.detail.find("physics_validation_geometry_missing") !=
          std::string::npos);
  REQUIRE(provider.screenings(PhysicsScreeningOutcome::GeometryMissing) == 1);

  // Non-finite destination: query failed class.
  const double nan = std::numeric_limits<double>::quiet_NaN();
  auto bad = provider.assess(fx.request_to({nan, 0.9, 250.0}),
                             w::WorldPosition{nan, 0.9, 250.0});
  REQUIRE(bad.grade == w::LandingGrade::Unknown);
  REQUIRE(bad.detail.find("physics_validation_query_failed") != std::string::npos);
  REQUIRE(provider.screenings(PhysicsScreeningOutcome::QueryFailed) == 1);

  // Without an inner provider and without physics ground, no
  // support proof exists: never PhysicsValidated.
  PhysicsLandingProvider bare(*fx.world, nullptr);
  auto bare_clear = bare.assess(fx.request_to({1250.0, 0.9, 250.0}),
                                w::WorldPosition{1250.0, 0.9, 250.0});
  REQUIRE(bare_clear.grade == w::LandingGrade::Unknown);
  REQUIRE(bare_clear.grade != w::LandingGrade::PhysicsValidated);
  REQUIRE(vetoed.grade != w::LandingGrade::PhysicsValidated);
  REQUIRE(missing.grade != w::LandingGrade::PhysicsValidated);
}

TEST_CASE("default footprint is shape-true", "[unit][teleport][physics]") {
  PhysicsFixture fx;
  fx.world->step_once();
  auto capsule_fp = fx.adapter.default_footprint_m(fx.actor);
  REQUIRE(capsule_fp.has_value());
  REQUIRE(capsule_fp.value() == Catch::Approx(0.35).margin(1e-6));

  const BodyId wide = fx.add_box(2, BodyType::Static, {250.0, 0.5, 250.0});
  // box half extents (0.5,0.5,0.5) -> 0.5
  REQUIRE(fx.adapter.default_footprint_m(wide).value() ==
          Catch::Approx(0.5).margin(1e-6));

  REQUIRE(!fx.adapter.default_footprint_m(body_id(99)).has_value());

  // Plane bodies have no finite shape-true footprint.
  auto plane = fx.world->request_shape(plane_desc()).value();
  BodyDesc desc;
  desc.id = body_id(3);
  desc.type = BodyType::Static;
  desc.position = w::WorldPosition{250.0, 0.0, 250.0};
  desc.shape = plane;
  desc.collider_half_extents = Vec3{10, 1, 10};
  REQUIRE(fx.world->register_body(desc).ok());
  REQUIRE(!fx.adapter.default_footprint_m(body_id(3)).has_value());
}

// --- End-to-end: TeleportService + PhysicsTeleportAdapter -------------

namespace {

struct ServiceFixture {
  JobSystem jobs{2};
  std::unique_ptr<w::WorldPartition> partition;
  std::unique_ptr<w::WorldInstance> instance;
  std::unique_ptr<w::TeleportService> service;
  std::unique_ptr<PhysicsWorld> physics;
  std::unique_ptr<PhysicsTeleportAdapter> adapter;
  std::unique_ptr<w::HeightfieldLandingProvider> ground;
  std::unique_ptr<PhysicsLandingProvider> provider;
  w::WorldObjectId actor;
  bool all_waits_idle = true;

  explicit ServiceFixture(w::TeleportServiceConfig service_config = {}) {
    jobs.start();
    w::PartitionConfig config;
    config.max_loaded_chunks = 100000;
    config.max_bytes = 1ull << 30;
    source_ = std::make_unique<w::ProceduralChunkSource>(11);
    partition = std::make_unique<w::WorldPartition>(jobs, *source_, config);
    instance = w::WorldInstance::create("world001d-test", 42);
    instance->time().set_max_simulation_steps(1000000);
    auto created = w::TeleportService::create(*instance, *partition, service_config);
    REQUIRE(created.ok());
    service = std::move(created.value());

    auto physics_created = PhysicsWorld::create(PhysicsWorldConfig{});
    REQUIRE(physics_created.ok());
    physics = std::move(physics_created.value());
    adapter = std::make_unique<PhysicsTeleportAdapter>(*physics);
    ground = std::make_unique<w::HeightfieldLandingProvider>(*partition);
    provider = std::make_unique<PhysicsLandingProvider>(*physics, ground.get());
    service->set_physics_adapter(adapter.get());
    service->set_landing_provider(provider.get());

    auto obj = instance->create_object(w::WorldPosition{250.0, 0.0, 250.0});
    REQUIRE(obj.ok());
    actor = obj.value();
    auto capsule = physics->request_shape(capsule_desc(0.35f, 0.55f)).value();
    BodyDesc desc;
    desc.id = actor;
    desc.type = BodyType::Kinematic;
    desc.character = true;
    desc.position = w::WorldPosition{250.0, 0.9, 250.0};
    desc.shape = capsule;
    desc.collider_half_extents = Vec3{0.35f, 0.9f, 0.35f};
    desc.linear_velocity = Vec3{4.0f, 0.0f, -2.0f};
    REQUIRE(physics->register_body(desc).ok());

    w::LoadCenter home;
    home.id = 1;
    home.kind = w::LoadCenterKind::Player;
    home.position = w::WorldPosition{250.0, 0.0, 250.0};
    home.radius_m = 600.0;
    home.priority = 50;
    partition->upsert_load_center(home);
    REQUIRE(service->bind_actor_center(actor, 1).ok());
    settle();
    drive(1);
  }

  // Host loop: partition -> service safe boundary -> physics
  // region sync (marking shape-less regions static-ready, the
  // documented manual path until WF-M5-007) -> physics step.
  void drive(int rounds = 1) {
    for (int i = 0; i < rounds; ++i) {
      partition->update();
      all_waits_idle = jobs.wait_idle(30.0) && all_waits_idle;
      partition->poll_completions();
      partition->update();
      instance->time().advance(0.1);
      service->update();
      physics->sync_regions(*partition);
      for (w::ChunkCoord coord : physics->active_regions()) {
        auto state = physics->region_state(coord);
        if (state && state.value() == RegionState::StaticPending) {
          (void)physics->mark_region_static_ready(coord);
        }
      }
      physics->step_once();
    }
  }

  void settle() {
    bool settled = false;
    for (int round = 0; round < 40; ++round) {
      partition->update();
      all_waits_idle = jobs.wait_idle(30.0) && all_waits_idle;
      partition->poll_completions();
      if (partition->stats().loading == 0) {
        settled = true;
        break;
      }
    }
    REQUIRE(all_waits_idle);
    REQUIRE(settled);
  }

  w::TeleportStatus drive_until_terminal(w::TeleportHandle handle,
                                         int max_rounds = 300) {
    bool polls_ok = true;
    for (int round = 0; round < max_rounds; ++round) {
      auto status = service->poll(handle);
      polls_ok = status.ok() && polls_ok;
      if (status.ok() && w::is_terminal(status.value().state)) {
        REQUIRE(polls_ok);
        REQUIRE(all_waits_idle);
        return status.value();
      }
      drive(1);
    }
    auto status = service->poll(handle);
    REQUIRE(polls_ok);
    REQUIRE((status.ok() && w::is_terminal(status.value().state)));
    return status.value();
  }

  w::TeleportRequest make_request(w::WorldPosition destination) {
    w::TeleportRequest request;
    request.actor = actor;
    request.destination = destination;
    request.target_orientation = Quat::identity();
    request.velocity_policy = w::VelocityPolicyKind::PreserveWorldVelocity;
    request.timeout_seconds = 30.0;
    request.landing_policy = w::LandingPolicyKind::FindSafeLanding;
    request.landing_search_radius_m = 80.0;
    request.source = "test";
    return request;
  }

  w::WorldPosition actor_position() const {
    const w::WorldObject* obj = instance->find_object(actor);
    REQUIRE(obj != nullptr);
    return obj->position;
  }

 private:
  std::unique_ptr<w::IChunkContentSource> source_;
};

}  // namespace

TEST_CASE("service teleport with physics adapter moves world and body together",
          "[unit][teleport][physics]") {
  ServiceFixture fx;
  const w::WorldPosition dest{1750.0, 0.0, 250.0};  // chunk (3,0), unloaded
  auto handle = fx.service->request(fx.make_request(dest));
  REQUIRE(handle.ok());
  const w::TeleportStatus status = fx.drive_until_terminal(handle.value());
  REQUIRE(status.state == w::TeleportState::Completed);
  // GroundOnly: physics screening preserved the ground grade and
  // never upgraded it.
  REQUIRE(status.landing_grade == w::LandingGrade::GroundOnly);
  REQUIRE(status.footprint_source == w::FootprintSource::AdapterDefault);
  REQUIRE(status.footprint_radius_m == Catch::Approx(0.35).margin(1e-6));
  // Preserve resolved against the body's real velocity;
  // WF-M5-005 applies it at the step-boundary commit.
  REQUIRE(status.applied_velocity.has_value());
  CHECK(status.applied_velocity.value().x == 4.0f);
  CHECK(status.applied_velocity.value().y == 0.0f);
  CHECK(status.applied_velocity.value().z == -2.0f);
  REQUIRE(status.velocity_applied);
  REQUIRE(status.orientation_applied);

  const w::WorldPosition landed = fx.actor_position();
  REQUIRE(std::abs(landed.x - dest.x) <= 80.0);
  REQUIRE(std::abs(landed.z - dest.z) <= 80.0);
  const BodyState body = fx.physics->body_state(fx.actor).value();
  // WF-M5-005: the step-boundary commit applies, then the same
  // step integrates the preserved velocity (4,0,-2) once.
  REQUIRE(body.position.x == Catch::Approx(landed.x + 4.0 / 60.0).margin(1e-3));
  REQUIRE(body.position.y == Catch::Approx(landed.y).margin(1e-3));
  REQUIRE(body.position.z == Catch::Approx(landed.z - 2.0 / 60.0).margin(1e-3));
  REQUIRE(body.home_region == w::chunk_of(landed));
  REQUIRE(fx.adapter->stats().commits == 1);
  REQUIRE(fx.adapter->stats().consistency_errors == 0);

  // Index follows: body findable at the destination, gone from home.
  OverlapQuery at_dest;
  at_dest.bounds.min = w::WorldPosition{landed.x - 2, landed.y - 2, landed.z - 2};
  at_dest.bounds.max = w::WorldPosition{landed.x + 2, landed.y + 2, landed.z + 2};
  auto dest_hits = fx.physics->query_overlap(at_dest);
  REQUIRE(dest_hits.ok());
  bool found = false;
  for (const SpatialQueryHit& hit : dest_hits.value().hits) {
    found = found || hit.body == fx.actor;
  }
  REQUIRE(found);
  OverlapQuery at_home;
  at_home.bounds.min = w::WorldPosition{248.0, -2.0, 248.0};
  at_home.bounds.max = w::WorldPosition{252.0, 4.0, 252.0};
  auto home_hits = fx.physics->query_overlap(at_home);
  REQUIRE(home_hits.ok());
  for (const SpatialQueryHit& hit : home_hits.value().hits) {
    REQUIRE(hit.body != fx.actor);
  }
}

TEST_CASE("service prepare rejection leaves zero side effects",
          "[unit][teleport][physics]") {
  // Path 1: physics provider attached. The stale shape makes
  // screening report GeometryMissing, the provider vetoes to
  // Unknown, and the service fails LandingRejected before the
  // adapter's prepare is ever reached.
  {
    ServiceFixture fx;
    REQUIRE(fx.physics->set_shape_cook_version(kCollisionCookVersion + 1).ok());
    const w::WorldPosition before = fx.actor_position();
    auto handle = fx.service->request(fx.make_request({750.0, 0.0, 250.0}));
    REQUIRE(handle.ok());
    const w::TeleportStatus status = fx.drive_until_terminal(handle.value());
    REQUIRE(status.state == w::TeleportState::Failed);
    REQUIRE(status.reason == w::TeleportFailReason::LandingRejected);
    REQUIRE(fx.provider->screenings(PhysicsScreeningOutcome::GeometryMissing) >= 1);
    REQUIRE(fx.adapter->stats().prepares == 0);
    REQUIRE(fx.actor_position() == before);
    // WF-M5-005: the kinematic actor integrates its velocity
    // (4,0,-2) every step; zero side effects means the body
    // followed exactly that drift and nothing else.
    {
      const auto body_pos = fx.physics->body_state(fx.actor).value().position;
      const double drift =
          static_cast<double>(fx.physics->stats().steps_executed) / 60.0;
      REQUIRE(body_pos.x == Catch::Approx(250.0 + 4.0 * drift).margin(1e-3));
      REQUIRE(body_pos.y == Catch::Approx(0.9).margin(1e-3));
      REQUIRE(body_pos.z == Catch::Approx(250.0 - 2.0 * drift).margin(1e-3));
    }
    REQUIRE(fx.service->stats().protection_centers_active == 0);
    REQUIRE(fx.partition->state(w::chunk_of(before)) == w::ChunkState::Loaded);
  }
  // Path 2: ground-only provider with an explicitly
  // ground-limited RejectIfUnsafe. Landing passes at GroundOnly,
  // then the adapter's prepare rejects the stale shape:
  // Failed(AdapterRejected), still zero side effects.
  {
    ServiceFixture fx;
    fx.service->set_landing_provider(fx.ground.get());
    REQUIRE(fx.physics->set_shape_cook_version(kCollisionCookVersion + 1).ok());
    const w::WorldPosition before = fx.actor_position();
    w::TeleportRequest request = fx.make_request({750.0, 0.0, 250.0});
    request.landing_policy = w::LandingPolicyKind::RejectIfUnsafe;
    request.ground_only_satisfies_reject_if_unsafe = true;
    auto handle = fx.service->request(request);
    REQUIRE(handle.ok());
    const w::TeleportStatus status = fx.drive_until_terminal(handle.value());
    REQUIRE(status.state == w::TeleportState::Failed);
    REQUIRE(status.reason == w::TeleportFailReason::AdapterRejected);
    REQUIRE(fx.adapter->stats().prepare_rejections >= 1);
    REQUIRE(fx.actor_position() == before);
    // WF-M5-005: the kinematic actor integrates its velocity
    // (4,0,-2) every step; zero side effects means the body
    // followed exactly that drift and nothing else.
    {
      const auto body_pos = fx.physics->body_state(fx.actor).value().position;
      const double drift =
          static_cast<double>(fx.physics->stats().steps_executed) / 60.0;
      REQUIRE(body_pos.x == Catch::Approx(250.0 + 4.0 * drift).margin(1e-3));
      REQUIRE(body_pos.y == Catch::Approx(0.9).margin(1e-3));
      REQUIRE(body_pos.z == Catch::Approx(250.0 - 2.0 * drift).margin(1e-3));
    }
    REQUIRE(fx.service->stats().protection_centers_active == 0);
    REQUIRE(fx.partition->state(w::chunk_of(before)) == w::ChunkState::Loaded);
  }
}

TEST_CASE("service cancel during streaming wait never reaches the adapter",
          "[unit][teleport][physics]") {
  ServiceFixture fx;
  auto handle = fx.service->request(fx.make_request({10250.0, 0.0, 250.0}));
  REQUIRE(handle.ok());
  fx.drive(1);
  REQUIRE(fx.service->cancel(handle.value()).ok());
  const w::TeleportStatus status = fx.service->poll(handle.value()).value();
  REQUIRE(status.state == w::TeleportState::Cancelled);
  // prepare runs only at commit; a cancelled wait never prepares.
  REQUIRE(fx.adapter->stats().prepares == 0);
  REQUIRE(fx.actor_position() == w::WorldPosition{250.0, 0.0, 250.0});
  {
    const auto body_pos = fx.physics->body_state(fx.actor).value().position;
    const double drift =
        static_cast<double>(fx.physics->stats().steps_executed) / 60.0;
    REQUIRE(body_pos.x == Catch::Approx(250.0 + 4.0 * drift).margin(1e-3));
    REQUIRE(body_pos.y == Catch::Approx(0.9).margin(1e-3));
    REQUIRE(body_pos.z == Catch::Approx(250.0 - 2.0 * drift).margin(1e-3));
  }
}
