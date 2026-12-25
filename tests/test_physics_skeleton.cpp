// WEFTFORGE physics seam tests (WF-M5-001 + WF-M5-002 lifecycle,
// ADR-0012):
// fixed-step exactness under rate change/pause/clamp, rebase math,
// region lifecycle against partition residency, snapshot immutability,
// cross-region registration/migration, shape refcount lifecycle,
// capture/restore round-trip, named-error behavior. No dynamics are
// tested here because none exist yet (WF-M5-003..005).

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

#include "weftforge/core/job_system.h"
#include "weftforge/physics/fixed_step_driver.h"
#include "weftforge/physics/physics_region.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/world/partition.h"
#include "weftforge/world/time_system.h"

using namespace wf::physics;
using wf::Quat;
using wf::Vec3;
using wf::ErrorCode;
using wf::JobSystem;
namespace w = wf::world;

namespace {

BodyId body_id(std::uint64_t counter) { return BodyId{7, counter}; }

std::array<std::uint8_t, 32> hash_of(std::uint8_t seed) {
  std::array<std::uint8_t, 32> hash{};
  hash[0] = seed;
  hash[31] = static_cast<std::uint8_t>(seed * 3 + 1);
  return hash;
}

std::unique_ptr<PhysicsWorld> make_world(double step = 1.0 / 64.0) {
  PhysicsWorldConfig config;
  config.step_seconds = step;
  auto world = PhysicsWorld::create(config);
  REQUIRE(world.ok());
  return std::move(world.value());
}

BodyDesc desc_for(BodyId id, const w::WorldPosition& position) {
  BodyDesc desc;
  desc.id = id;
  desc.type = BodyType::Dynamic;
  desc.position = position;
  return desc;
}

void settle(JobSystem& jobs, w::WorldPartition& partition) {
  for (int round = 0; round < 40; ++round) {
    REQUIRE(jobs.wait_idle(60.0));
    partition.poll_completions();
    if (partition.stats().loading == 0) return;
  }
  REQUIRE(partition.stats().loading == 0);
}

// Drives residency to quiescence around a center: dependency chunks
// admit on later updates, so update+settle repeats until the loaded
// set stops changing.
void drive_to(w::WorldPartition& partition, JobSystem& jobs, const w::WorldPosition& center) {
  std::vector<w::ChunkCoord> previous;
  for (int round = 0; round < 12; ++round) {
    partition.update(center);
    settle(jobs, partition);
    std::vector<w::ChunkCoord> loaded = partition.loaded_chunks();
    if (loaded == previous) return;
    previous = std::move(loaded);
  }
}

bool snapshot_has(const TransformSnapshot& snapshot, BodyId id) {
  return std::any_of(snapshot.current.begin(), snapshot.current.end(),
                     [id](const BodyTransform& t) { return t.id == id; });
}

}  // namespace

TEST_CASE("physics world creation validates configuration", "[unit][physics]") {
  PhysicsWorldConfig config;
  config.step_seconds = 1.0 / 10.0;  // above 1/30 max
  REQUIRE(!PhysicsWorld::create(config).ok());
  REQUIRE(PhysicsWorld::create(config).error().code == ErrorCode::InvalidArgument);
  config.step_seconds = 1.0 / 480.0;  // below 1/240 min
  REQUIRE(!PhysicsWorld::create(config).ok());
  config.step_seconds = std::numeric_limits<double>::quiet_NaN();
  REQUIRE(!PhysicsWorld::create(config).ok());
  config.step_seconds = 1.0 / 60.0;
  config.gravity_y = std::numeric_limits<double>::infinity();
  REQUIRE(!PhysicsWorld::create(config).ok());
  config.gravity_y = -9.81;
  config.border_margin_m = -1.0;
  REQUIRE(!PhysicsWorld::create(config).ok());
  config.border_margin_m = 8.0;
  auto world = PhysicsWorld::create(config);
  REQUIRE(world.ok());
  REQUIRE(world.value()->step_seconds() == Catch::Approx(1.0 / 60.0));
  REQUIRE(world.value()->step_index() == 0);
  REQUIRE(world.value()->snapshot()->current.empty());
}

TEST_CASE("shape registry refcount lifecycle with deferred free", "[unit][physics]") {
  auto world = make_world();  // synchronous cooking (no JobSystem)
  ShapeDesc sphere;
  sphere.kind = ShapeKind::Sphere;
  sphere.radius = 1.0f;
  ShapeDesc bad = sphere;
  bad.radius = -1.0f;
  REQUIRE(world->request_shape(bad).error().code == ErrorCode::InvalidArgument);

  auto shape = world->request_shape(sphere);
  REQUIRE(shape.ok());
  REQUIRE(world->shape_state(shape.value()).value() == ShapeState::Ready);
  REQUIRE(world->shape_refcount(shape.value()).value() == 1);
  auto again = world->request_shape(sphere);  // dedup: no second cook
  REQUIRE(again.value() == shape.value());
  REQUIRE(world->shape_refcount(shape.value()).value() == 2);
  REQUIRE(world->shape_registry_stats().cooks_started == 1);
  REQUIRE(world->shape_registry_stats().dedup_hits == 1);

  REQUIRE(world->release_shape(shape.value()).ok());
  REQUIRE(world->release_shape(shape.value()).ok());
  REQUIRE(world->shape_refcount(shape.value()).value() == 0);
  REQUIRE(world->shape_registered(shape.value()));  // free deferred to step boundary
  REQUIRE(world->acquire_shape(shape.value()).ok());  // cancels the pending free
  world->step_once();
  REQUIRE(world->shape_registered(shape.value()));
  REQUIRE(world->release_shape(shape.value()).ok());
  world->step_once();
  REQUIRE(!world->shape_registered(shape.value()));  // freed into the cache
  REQUIRE(world->release_shape(shape.value()).error().code == ErrorCode::NotFound);
  REQUIRE(world->acquire_shape(shape.value()).error().code == ErrorCode::NotFound);

  // Cache: re-requesting the same source is Ready with no recook.
  auto cached = world->request_shape(sphere);
  REQUIRE(cached.value() == shape.value());
  REQUIRE(world->shape_state(cached.value()).value() == ShapeState::Ready);
  REQUIRE(world->shape_registry_stats().cache_hits == 1);
  REQUIRE(world->shape_registry_stats().cooks_started == 1);
  REQUIRE(world->release_shape(cached.value()).ok());
  world->step_once();

  // Bodies hold shape references.
  ShapeDesc box;
  box.kind = ShapeKind::Box;
  box.half_extents = Vec3{0.5f, 0.5f, 0.5f};
  auto shape2 = world->request_shape(box).value();
  BodyDesc desc = desc_for(body_id(1), w::WorldPosition{10.0, 0.0, 10.0});
  desc.shape = shape2;
  desc.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
  REQUIRE(world->register_body(desc).ok());
  REQUIRE(world->shape_refcount(shape2).value() == 2);
  REQUIRE(world->release_shape(shape2).ok());
  REQUIRE(world->unregister_body(body_id(1)).ok());
  REQUIRE(world->shape_refcount(shape2).value() == 0);
  world->step_once();
  REQUIRE(!world->shape_registered(shape2));
}

TEST_CASE("body registration named errors and shutdown", "[unit][physics]") {
  auto world = make_world();
  REQUIRE(world->register_body(desc_for(kInvalidBodyId, {})).error().code ==
          ErrorCode::InvalidArgument);
  BodyDesc desc = desc_for(body_id(1), w::WorldPosition{1.0, 2.0, 3.0});
  REQUIRE(world->register_body(desc).ok());
  REQUIRE(world->register_body(desc).error().code == ErrorCode::AlreadyExists);
  BodyDesc bad_shape = desc_for(body_id(2), {});
  bad_shape.shape = ShapeHandle{hash_of(9), 1};
  REQUIRE(world->register_body(bad_shape).error().code == ErrorCode::NotFound);
  REQUIRE(world->body_state(body_id(99)).error().code == ErrorCode::NotFound);
  REQUIRE(world->unregister_body(body_id(99)).error().code == ErrorCode::NotFound);
  REQUIRE(world->set_body_position(body_id(99), {}).error().code == ErrorCode::NotFound);

  world->shutdown();
  REQUIRE(world->is_shutdown());
  REQUIRE(world->register_body(desc_for(body_id(3), {})).error().code == ErrorCode::ShutDown);
  REQUIRE(world->activate_region(w::ChunkCoord{0, 0}).error().code == ErrorCode::ShutDown);
  const std::uint64_t steps = world->step_index();
  world->step_once();  // no-op after shutdown
  REQUIRE(world->step_index() == steps);
  REQUIRE(world->snapshot()->current.empty());
}

TEST_CASE("fixed-step driver: exact counts under rate, pause, clamp", "[unit][physics]") {
  auto world = make_world(1.0 / 64.0);
  w::TimeSystem time;
  time.set_max_simulation_steps(100000);
  FixedStepDriver driver(*world);
  REQUIRE(driver.attach(time).ok());
  REQUIRE(time.simulation_step() == Catch::Approx(1.0 / 64.0));

  REQUIRE(time.advance(1.0) == 64);
  REQUIRE(driver.steps_executed() == 64);
  REQUIRE(world->step_index() == 64);
  REQUIRE(world->snapshot()->step_index == 64);

  // Simulation rate 2x: twice the steps per real second, same step size.
  REQUIRE(time.set_rate(w::ClockDomain::Simulation, 2.0).ok());
  REQUIRE(time.advance(1.0) == 128);
  // Smooth ramp 2x -> 1x over 1 s integrates to exactly 1.5 sim-seconds.
  REQUIRE(time.set_rate(w::ClockDomain::Simulation, 1.0, 1.0).ok());
  REQUIRE(time.advance(1.0) == 96);
  // Game rate (12x calendar) never changes physics step counts.
  REQUIRE(time.set_game_rate(60.0).ok());
  REQUIRE(time.advance(1.0) == 64);
  // Pausing Simulation pauses physics; Game keeps running.
  REQUIRE(time.set_paused(w::ClockDomain::Simulation, true).ok());
  REQUIRE(time.advance(1.0) == 0);
  REQUIRE(time.game_seconds() > 0.0);
  REQUIRE(time.set_paused(w::ClockDomain::Simulation, false).ok());
  // Spiral clamp: 10 s in one advance executes only the capped steps.
  time.set_max_simulation_steps(8);
  REQUIRE(time.advance(10.0) == 8);
  REQUIRE(time.simulation_dropped_seconds() > 0.0);
  REQUIRE(world->step_index() == 64 + 128 + 96 + 64 + 8);

  // Injectable source path is equally exact.
  w::ManualTimeSource source;
  time.set_max_simulation_steps(100000);
  REQUIRE(time.tick(source) == 0);  // priming tick
  for (int i = 0; i < 4; ++i) {
    source.advance(0.25);
    REQUIRE(time.tick(source) == 16);
  }

  driver.detach();
  const std::uint64_t executed = driver.steps_executed();
  time.advance(1.0);
  REQUIRE(driver.steps_executed() == executed);
}

TEST_CASE("interpolation alpha is read-only and bounded", "[unit][physics]") {
  auto world = make_world(1.0 / 64.0);
  w::TimeSystem time;
  time.set_max_simulation_steps(100000);
  FixedStepDriver driver(*world);
  REQUIRE(driver.attach(time).ok());
  REQUIRE(time.advance(1.0 / 128.0) == 0);
  REQUIRE(driver.interpolation_alpha() == Catch::Approx(0.5));
  REQUIRE(time.advance(1.0 / 128.0) == 1);
  REQUIRE(driver.interpolation_alpha() == Catch::Approx(0.0));
  REQUIRE(world->snapshot()->interpolation_alpha == Catch::Approx(0.0));

  world->set_interpolation_alpha(0.25);
  world->step_once();
  REQUIRE(world->snapshot()->interpolation_alpha == Catch::Approx(0.25));
  world->set_interpolation_alpha(2.0);
  world->step_once();
  REQUIRE(world->snapshot()->interpolation_alpha < 1.0);
  world->set_interpolation_alpha(std::numeric_limits<double>::quiet_NaN());
  world->step_once();
  REQUIRE(world->snapshot()->interpolation_alpha == Catch::Approx(0.0));
}

TEST_CASE("rebase math round-trips at 100 km", "[unit][physics]") {
  const w::WorldPosition origin = region_origin(w::ChunkCoord{200, -200}, 0.0);
  REQUIRE(origin == w::WorldPosition{100000.0, 0.0, -100000.0});
  const w::WorldPosition body{100123.456, 3.0, -99987.654};
  const wf::Vec3 local = to_region_local(body, origin);
  REQUIRE(local.x == Catch::Approx(123.456f).margin(0.001f));
  REQUIRE(local.z == Catch::Approx(12.346f).margin(0.001f));
  const w::WorldPosition round_trip = to_world(local, origin);
  REQUIRE(std::abs(round_trip.x - body.x) < 0.001);
  REQUIRE(std::abs(round_trip.z - body.z) < 0.001);

  // Rebasing to a neighboring origin changes local coordinates but
  // not the world position (within float rounding).
  const w::WorldPosition origin2 = region_origin(w::ChunkCoord{201, -201}, 500.0);
  const wf::Vec3 local2 = to_region_local(body, origin2);
  const w::WorldPosition round_trip2 = to_world(local2, origin2);
  REQUIRE(std::abs(round_trip2.x - body.x) < 0.001);
  REQUIRE(std::abs(round_trip2.y - body.y) < 0.001);
  REQUIRE(std::abs(round_trip2.z - body.z) < 0.001);

  REQUIRE(snap_region_y_anchor(0.0) == 0.0);
  REQUIRE(snap_region_y_anchor(499.9) == 0.0);
  REQUIRE(snap_region_y_anchor(500.0) == 500.0);
  REQUIRE(snap_region_y_anchor(-1.0) == -500.0);

  PhysicsRegion region(w::ChunkCoord{0, 0}, 0.0);
  REQUIRE(region.rebase_y(1200.0) == Catch::Approx(1000.0));
  REQUIRE(region.origin().y == Catch::Approx(1000.0));
  const w::WorldPosition probe{10.0, 1234.5, 20.0};
  const w::WorldPosition back = region.to_world_position(region.to_local(probe));
  REQUIRE(std::abs(back.y - probe.y) < 0.001);
}

TEST_CASE("pair ownership is deterministic and symmetric", "[unit][physics]") {
  const BodyId a{7, 10};
  const BodyId b{7, 9};
  REQUIRE(pair_owner_body(a, b) == b);
  REQUIRE(pair_owner_body(b, a) == b);
  REQUIRE(pair_owner_region(a, w::ChunkCoord{1, 0}, b, w::ChunkCoord{0, 0}) ==
          w::ChunkCoord{0, 0});
  REQUIRE(pair_owner_region(b, w::ChunkCoord{0, 0}, a, w::ChunkCoord{1, 0}) ==
          w::ChunkCoord{0, 0});
  const BodyId c{8, 1};  // higher salt loses to lower salt
  REQUIRE(pair_owner_body(a, c) == a);
}

TEST_CASE("snapshots are immutable, sorted, and carry previous transforms",
          "[unit][physics]") {
  auto world = make_world();
  REQUIRE(world->activate_region(w::ChunkCoord{0, 0}).ok());
  REQUIRE(world->activate_region(w::ChunkCoord{0, 0}).error().code == ErrorCode::AlreadyExists);
  REQUIRE(world->register_body(desc_for(body_id(3), w::WorldPosition{30.0, 0.0, 10.0})).ok());
  REQUIRE(world->register_body(desc_for(body_id(1), w::WorldPosition{10.0, 0.0, 10.0})).ok());
  REQUIRE(world->register_body(desc_for(body_id(2), w::WorldPosition{20.0, 0.0, 10.0})).ok());
  world->step_once();
  const auto first = world->snapshot();
  REQUIRE(first->current.size() == 3);
  REQUIRE(first->current[0].id == body_id(1));
  REQUIRE(first->current[1].id == body_id(2));
  REQUIRE(first->current[2].id == body_id(3));
  REQUIRE(first->current[0].position.x == Catch::Approx(10.0));

  REQUIRE(world->set_body_position(body_id(1), w::WorldPosition{15.0, 0.0, 10.0}).ok());
  world->step_once();
  const auto second = world->snapshot();
  REQUIRE(first->current[0].position.x == Catch::Approx(10.0));  // old snapshot unchanged
  REQUIRE(second->current[0].position.x == Catch::Approx(15.0));
  REQUIRE(second->previous.size() == 3);
  REQUIRE(second->previous[0].position.x == Catch::Approx(10.0));
  REQUIRE(second->step_index == first->step_index + 1);
}

TEST_CASE("dormant bodies join snapshots on region activation", "[unit][physics]") {
  auto world = make_world();
  REQUIRE(world->register_body(desc_for(body_id(1), w::WorldPosition{2500.0, 0.0, 250.0})).ok());
  world->step_once();
  REQUIRE(world->snapshot()->current.empty());
  const auto state = world->body_state(body_id(1));
  REQUIRE(state.ok());
  REQUIRE(!state.value().active);
  REQUIRE(state.value().home_region == w::ChunkCoord{5, 0});
  REQUIRE(world->stats().bodies_active == 0);

  REQUIRE(world->activate_region(w::ChunkCoord{5, 0}).ok());
  REQUIRE(world->region_state(w::ChunkCoord{5, 0}).value() == RegionState::StaticPending);
  REQUIRE(world->mark_region_static_ready(w::ChunkCoord{5, 0}).ok());
  REQUIRE(world->region_state(w::ChunkCoord{5, 0}).value() == RegionState::Active);
  world->step_once();
  REQUIRE(snapshot_has(*world->snapshot(), body_id(1)));
  REQUIRE(world->stats().bodies_active == 1);
}

TEST_CASE("cross-region migration at step boundaries", "[unit][physics]") {
  auto world = make_world();
  REQUIRE(world->activate_region(w::ChunkCoord{0, 0}).ok());
  REQUIRE(world->activate_region(w::ChunkCoord{1, 0}).ok());
  REQUIRE(world->register_body(desc_for(body_id(1), w::WorldPosition{499.9, 0.0, 250.0})).ok());
  world->step_once();
  REQUIRE(world->body_home_region(body_id(1)).value() == w::ChunkCoord{0, 0});

  REQUIRE(world->set_body_position(body_id(1), w::WorldPosition{500.1, 0.0, 250.0}).ok());
  REQUIRE(world->stats().bodies_migrated == 0);  // migration waits for the step boundary
  world->step_once();
  REQUIRE(world->stats().bodies_migrated == 1);
  REQUIRE(world->body_home_region(body_id(1)).value() == w::ChunkCoord{1, 0});
  REQUIRE(snapshot_has(*world->snapshot(), body_id(1)));

  const auto events = world->drain_events();
  const bool migrated = std::any_of(events.begin(), events.end(), [](const PhysicsEvent& e) {
    return e.kind == PhysicsEventKind::BodyMigrated && e.region == w::ChunkCoord{1, 0};
  });
  REQUIRE(migrated);
  REQUIRE(world->drain_events().empty());

  REQUIRE(world->set_body_position(body_id(1), w::WorldPosition{499.9, 0.0, 250.0}).ok());
  world->step_once();
  REQUIRE(world->stats().bodies_migrated == 2);
  REQUIRE(world->body_home_region(body_id(1)).value() == w::ChunkCoord{0, 0});
}

TEST_CASE("region lifecycle follows partition residency with capture", "[unit][physics]") {
  JobSystem jobs(2);
  jobs.start();
  w::ProceduralChunkSource source(42);
  w::PartitionConfig config;
  config.load_radius_m = 600.0;
  config.hysteresis_m = 250.0;
  w::WorldPartition partition(jobs, source, config);
  auto world = make_world();

  drive_to(partition, jobs, w::WorldPosition{250.0, 0.0, 250.0});
  world->sync_regions(partition);
  const std::vector<w::ChunkCoord> loaded = partition.loaded_chunks();
  REQUIRE(!loaded.empty());
  REQUIRE(world->active_regions() == loaded);

  // Static body: lifecycle identity is under test; a dynamic body
  // would fall under WF-M5-005 dynamics and change position.
  BodyDesc lifecycle_body = desc_for(body_id(1), w::WorldPosition{250.0, 5.0, 250.0});
  lifecycle_body.type = BodyType::Static;
  REQUIRE(world->register_body(lifecycle_body).ok());
  world->step_once();
  REQUIRE(snapshot_has(*world->snapshot(), body_id(1)));

  // Move the load center far away: regions deactivate, state is
  // captured first, bodies unregister (never silently dropped).
  drive_to(partition, jobs, w::WorldPosition{100000.0, 0.0, 100000.0});
  world->sync_regions(partition);
  REQUIRE(!world->region_active(w::ChunkCoord{0, 0}));
  REQUIRE(world->body_state(body_id(1)).error().code == ErrorCode::NotFound);
  const auto captured = world->take_captured_state(w::ChunkCoord{0, 0});
  REQUIRE(captured.has_value());
  REQUIRE(captured.value().bodies.size() == 1);
  REQUIRE(captured.value().bodies[0].id == body_id(1));
  REQUIRE(!world->take_captured_state(w::ChunkCoord{0, 0}).has_value());

  // Restore brings the body back dormant; reactivating the region
  // makes it snapshot-visible again with the same identity.
  REQUIRE(world->restore_chunk_state(captured.value()).ok());
  REQUIRE(world->body_state(body_id(1)).ok());
  REQUIRE(!world->body_state(body_id(1)).value().active);
  REQUIRE(world->activate_region(w::ChunkCoord{0, 0}).ok());
  world->step_once();
  REQUIRE(snapshot_has(*world->snapshot(), body_id(1)));
  const auto transform = world->snapshot()->current[0];
  REQUIRE(transform.position == w::WorldPosition{250.0, 5.0, 250.0});
  jobs.stop();
}

TEST_CASE("capture/restore round-trip and version discipline", "[unit][physics]") {
  auto world = make_world();
  REQUIRE(world->activate_region(w::ChunkCoord{0, 0}).ok());
  REQUIRE(world->register_body(desc_for(body_id(1), w::WorldPosition{10.0, 1.0, 10.0})).ok());
  BodyDesc transient = desc_for(body_id(2), w::WorldPosition{20.0, 1.0, 10.0});
  transient.persistent = false;
  REQUIRE(world->register_body(transient).ok());
  REQUIRE(world->register_body(desc_for(body_id(3), w::WorldPosition{700.0, 1.0, 10.0})).ok());

  const auto captured = world->capture_chunk_state(w::ChunkCoord{0, 0});
  REQUIRE(captured.ok());
  REQUIRE(captured.value().version == kPhysicsStateVersion);
  REQUIRE(captured.value().bodies.size() == 1);  // persistent only, chunk-local only
  REQUIRE(captured.value().bodies[0].id == body_id(1));

  auto fresh = make_world();
  REQUIRE(fresh->restore_chunk_state(captured.value()).ok());
  const auto restored = fresh->body_state(body_id(1));
  REQUIRE(restored.ok());
  REQUIRE(restored.value().position == w::WorldPosition{10.0, 1.0, 10.0});
  REQUIRE(fresh->restore_chunk_state(captured.value()).error().code == ErrorCode::AlreadyExists);

  PhysicsChunkState bad_version = captured.value();
  bad_version.version = 99;
  REQUIRE(fresh->restore_chunk_state(bad_version).error().code == ErrorCode::ParseError);

  PhysicsChunkState bad_shape = captured.value();
  bad_shape.bodies[0].id = body_id(50);
  bad_shape.bodies[0].shape = ShapeHandle{hash_of(77), 1};
  REQUIRE(fresh->restore_chunk_state(bad_shape).error().code == ErrorCode::NotFound);
  REQUIRE(!fresh->body_state(body_id(50)).ok());  // atomic: nothing registered

  const auto empty = world->capture_chunk_state(w::ChunkCoord{40, 40});
  REQUIRE(empty.ok());
  REQUIRE(empty.value().bodies.empty());
}

TEST_CASE("events are deterministically ordered and drain once", "[unit][physics]") {
  auto world = make_world();
  REQUIRE(world->activate_region(w::ChunkCoord{0, 0}).ok());
  REQUIRE(world->register_body(desc_for(body_id(2), w::WorldPosition{5.0, 0.0, 5.0})).ok());
  REQUIRE(world->register_body(desc_for(body_id(1), w::WorldPosition{6.0, 0.0, 5.0})).ok());
  world->step_once();
  REQUIRE(world->unregister_body(body_id(1)).ok());
  const auto events = world->drain_events();
  REQUIRE(events.size() == 4);
  // Step 0: region event (invalid body sorts first), then bodies by ID.
  REQUIRE(events[0].kind == PhysicsEventKind::RegionActivated);
  REQUIRE(events[1].body == body_id(1));
  REQUIRE(events[2].body == body_id(2));
  REQUIRE(events[3].kind == PhysicsEventKind::BodyUnregistered);
  REQUIRE(events[3].step_index == 1);
  REQUIRE(world->drain_events().empty());
  REQUIRE(world->stats().events_pending == 0);
}

// --- ADR revision seams (GPT ADR review closure conditions) -----------

TEST_CASE("solver settings are configurable, validated, applied at step boundary",
          "[unit][physics]") {
  auto world = make_world();
  REQUIRE(world->solver_settings() == solver_settings_default());
  REQUIRE(world->solver_settings().contact_slop_m == Catch::Approx(0.005f));
  REQUIRE(world->solver_settings().position_correction_beta == Catch::Approx(0.3f));
  // WF-M5-005 tuned defaults: velocity solve iterates to a
  // 2e-5 m/s correction tolerance with 64 as the cap; position
  // solve uses 7 iterations at beta 0.3 (see
  // M5_005_SOLVER_DESIGN.md).
  REQUIRE(world->solver_settings().velocity_iterations == 64);
  REQUIRE(world->solver_settings().position_iterations == 7);
  REQUIRE(world->solver_settings_applied_step() == 0);

  SolverSettings bad = solver_settings_default();
  bad.position_correction_beta = 0.0f;
  REQUIRE(world->set_solver_settings(bad).error().code == ErrorCode::InvalidArgument);
  bad = solver_settings_default();
  bad.contact_slop_m = -0.1f;
  REQUIRE(world->set_solver_settings(bad).error().code == ErrorCode::InvalidArgument);
  bad = solver_settings_default();
  bad.velocity_iterations = 0;
  REQUIRE(world->set_solver_settings(bad).error().code == ErrorCode::InvalidArgument);
  bad = solver_settings_default();
  bad.max_linear_speed_mps = std::numeric_limits<float>::quiet_NaN();
  REQUIRE(world->set_solver_settings(bad).error().code == ErrorCode::InvalidArgument);
  REQUIRE(validate_solver_settings(solver_settings_high_precision()).ok());
  REQUIRE(validate_solver_settings(solver_settings_performance()).ok());

  // Creation rejects an invalid solver configuration.
  PhysicsWorldConfig config;
  config.solver.position_iterations = 0;
  REQUIRE(!PhysicsWorld::create(config).ok());

  // Staged settings do not leak into the active set before the step.
  const SolverSettings precise = solver_settings_high_precision();
  REQUIRE(world->set_solver_settings(precise).ok());
  REQUIRE(world->pending_solver_settings().has_value());
  REQUIRE(world->solver_settings() == solver_settings_default());
  world->step_once();
  REQUIRE(world->solver_settings() == precise);
  REQUIRE(!world->pending_solver_settings().has_value());
  REQUIRE(world->solver_settings_applied_step() == 1);
  REQUIRE(world->stats().solver_settings_changes == 1);
  const auto events = world->drain_events();
  REQUIRE(std::any_of(events.begin(), events.end(), [](const PhysicsEvent& e) {
    return e.kind == PhysicsEventKind::SolverSettingsChanged && e.step_index == 1;
  }));
}

TEST_CASE("step-size safe switch applies at the step boundary", "[unit][physics]") {
  auto world = make_world(1.0 / 64.0);
  REQUIRE(world->request_step_change(1.0 / 10.0).error().code == ErrorCode::InvalidArgument);
  REQUIRE(world->request_step_change(std::numeric_limits<double>::quiet_NaN()).error().code ==
          ErrorCode::InvalidArgument);
  REQUIRE(!world->pending_step_seconds().has_value());

  REQUIRE(world->request_step_change(1.0 / 32.0).ok());
  REQUIRE(world->pending_step_seconds().value() == Catch::Approx(1.0 / 32.0));
  REQUIRE(world->step_seconds() == Catch::Approx(1.0 / 64.0));  // not yet effective
  world->step_once();  // this step still runs at the old dt
  REQUIRE(world->step_seconds() == Catch::Approx(1.0 / 32.0));
  REQUIRE(world->last_step_change_step() == 1);
  REQUIRE(!world->pending_step_seconds().has_value());
  REQUIRE(world->stats().step_changes_applied == 1);
  const auto events = world->drain_events();
  REQUIRE(std::any_of(events.begin(), events.end(), [](const PhysicsEvent& e) {
    return e.kind == PhysicsEventKind::StepSizeChanged && e.step_index == 1;
  }));

  // A second request replaces a still-pending one.
  REQUIRE(world->request_step_change(1.0 / 32.0).ok());
  REQUIRE(world->request_step_change(1.0 / 128.0).ok());
  world->step_once();
  REQUIRE(world->step_seconds() == Catch::Approx(1.0 / 128.0));
  REQUIRE(world->stats().step_changes_applied == 2);
}

TEST_CASE("simulation clock step ownership across worlds", "[unit][physics]") {
  w::TimeSystem time;
  time.set_max_simulation_steps(100000);
  auto world_a = make_world(1.0 / 64.0);
  auto world_b = make_world(1.0 / 32.0);
  auto world_c = make_world(1.0 / 64.0);
  FixedStepDriver driver_a(*world_a);
  FixedStepDriver driver_b(*world_b);
  FixedStepDriver driver_c(*world_c);

  REQUIRE(driver_a.attach(time).ok());
  REQUIRE(world_a->step_coordinated());
  // Mismatched step size on an owned clock: named rejection, no override.
  const auto conflict = driver_b.attach(time);
  REQUIRE(!conflict.ok());
  REQUIRE(conflict.error().code == ErrorCode::AlreadyExists);
  REQUIRE(!driver_b.attached());
  REQUIRE(time.simulation_step() == Catch::Approx(1.0 / 64.0));
  // Matching step size co-attaches; both worlds step together.
  REQUIRE(driver_c.attach(time).ok());
  REQUIRE(driver_a.worlds_on_clock() == 2);
  REQUIRE(time.advance(1.0) == 64);
  REQUIRE(world_a->step_index() == 64);
  REQUIRE(world_c->step_index() == 64);

  // While coordinated, world-direct step changes are rejected.
  REQUIRE(world_a->request_step_change(1.0 / 32.0).error().code == ErrorCode::Unavailable);

  // Coordinated change: staged on all worlds, applies at the first
  // step boundary, clock step syncs before further accounting.
  REQUIRE(driver_a.request_step_change(1.0 / 10.0).error().code ==
          ErrorCode::InvalidArgument);
  REQUIRE(!world_a->pending_step_seconds().has_value());
  REQUIRE(driver_a.request_step_change(1.0 / 32.0).ok());
  REQUIRE(world_c->pending_step_seconds().has_value());
  // 1 s at 1/64: step 1 consumes 1/64 and applies 1/32; the
  // remaining 63/64 s yields 31 steps of 1/32 (remainder 1/64 s).
  REQUIRE(time.advance(1.0) == 32);
  REQUIRE(world_a->step_seconds() == Catch::Approx(1.0 / 32.0));
  REQUIRE(world_c->step_seconds() == Catch::Approx(1.0 / 32.0));
  REQUIRE(time.simulation_step() == Catch::Approx(1.0 / 32.0));
  REQUIRE(world_a->step_index() == 96);
  REQUIRE(world_c->step_index() == 96);
  // Remainder 1/64 + 1 s = 65/64 s -> 32 steps of 1/32.
  REQUIRE(time.advance(1.0) == 32);
  REQUIRE(world_a->step_index() == 128);

  // Detaching one world leaves the other stepping; the detached
  // world regains direct step-change rights.
  driver_a.detach();
  REQUIRE(!world_a->step_coordinated());
  REQUIRE(driver_c.worlds_on_clock() == 1);
  REQUIRE(time.advance(1.0) == 32);
  REQUIRE(world_a->step_index() == 128);
  REQUIRE(world_c->step_index() == 160);
  REQUIRE(world_a->request_step_change(1.0 / 64.0).ok());

  // The previously rejected world can now attach if it matches.
  REQUIRE(world_b->request_step_change(1.0 / 32.0).ok());
  world_b->step_once();
  REQUIRE(driver_b.attach(time).ok());
  REQUIRE(driver_b.worlds_on_clock() == 2);
}

TEST_CASE("1/120 high-precision step profile", "[unit][physics]") {
  auto world = make_world(kStepSecondsHighPrecision);
  w::TimeSystem time;
  time.set_max_simulation_steps(100000);
  FixedStepDriver driver(*world);
  REQUIRE(driver.attach(time).ok());
  REQUIRE(time.simulation_step() == Catch::Approx(kStepSecondsHighPrecision));
  const std::uint64_t steps = time.advance(2.0);
  REQUIRE(steps >= 239);
  REQUIRE(steps <= 240);
  REQUIRE(driver.steps_executed() == steps);
  REQUIRE(world->step_index() == steps);
  REQUIRE(world->snapshot()->step_index == steps);
}

TEST_CASE("large-object registration rules and unique identity", "[unit][physics]") {
  auto world = make_world();
  // Dynamic extent limit: 250 m per axis (half extents 125 m).
  BodyDesc too_big = desc_for(body_id(1), w::WorldPosition{100.0, 0.0, 100.0});
  too_big.collider_half_extents = wf::Vec3{160.0f, 1.0f, 1.0f};
  REQUIRE(world->register_body(too_big).error().code == ErrorCode::InvalidArgument);
  BodyDesc at_limit = desc_for(body_id(1), w::WorldPosition{100.0, 0.0, 100.0});
  at_limit.collider_half_extents = wf::Vec3{125.0f, 1.0f, 1.0f};
  REQUIRE(world->register_body(at_limit).ok());
  REQUIRE(world->unregister_body(body_id(1)).ok());

  // Static large-object path: up to 2000 m extent.
  BodyDesc big_static = desc_for(body_id(2), w::WorldPosition{1000.0, 0.0, 1000.0});
  big_static.type = BodyType::Static;
  big_static.collider_half_extents = wf::Vec3{1000.0f, 10.0f, 1000.0f};
  REQUIRE(world->register_body(big_static).ok());
  REQUIRE(world->body_state(body_id(2)).value().registered_region_count == 25);
  REQUIRE(world->unregister_body(body_id(2)).ok());
  big_static.collider_half_extents = wf::Vec3{1001.0f, 10.0f, 10.0f};
  REQUIRE(world->register_body(big_static).error().code == ErrorCode::InvalidArgument);

  // Invalid declarations are named errors.
  BodyDesc negative = desc_for(body_id(3), {});
  negative.collider_half_extents = wf::Vec3{-1.0f, 0.0f, 0.0f};
  REQUIRE(world->register_body(negative).error().code == ErrorCode::InvalidArgument);
  BodyDesc nan_extent = desc_for(body_id(3), {});
  nan_extent.collider_half_extents = wf::Vec3{std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f};
  REQUIRE(world->register_body(nan_extent).error().code == ErrorCode::InvalidArgument);
  BodyDesc nan_pos = desc_for(body_id(3), w::WorldPosition{std::numeric_limits<double>::quiet_NaN(), 0.0, 0.0});
  REQUIRE(world->register_body(nan_pos).error().code == ErrorCode::InvalidArgument);

  // Overlap computation, including negative coordinates.
  const auto overlapped = regions_overlapped_by(w::WorldPosition{-1.0, 0.0, -1.0},
                                                wf::Vec3{2.0f, 0.0f, 2.0f});
  REQUIRE(overlapped.size() == 4);
  REQUIRE(overlapped[0] == w::ChunkCoord{-1, -1});
  REQUIRE(overlapped[3] == w::ChunkCoord{0, 0});
  REQUIRE(regions_overlapped_by(w::WorldPosition{10.0, 0.0, 10.0}, wf::Vec3{}).size() == 1);

  // Multi-region body: one identity, home-region capture only.
  for (w::ChunkCoord coord : {w::ChunkCoord{0, 0}, w::ChunkCoord{1, 0}, w::ChunkCoord{0, 1},
                              w::ChunkCoord{1, 1}}) {
    REQUIRE(world->activate_region(coord).ok());
  }
  BodyDesc straddler = desc_for(body_id(4), w::WorldPosition{499.0, 0.0, 499.0});
  straddler.collider_half_extents = wf::Vec3{2.0f, 1.0f, 2.0f};
  REQUIRE(world->register_body(straddler).ok());
  const auto regions = world->body_registered_regions(body_id(4));
  REQUIRE(regions.ok());
  REQUIRE(regions.value().size() == 4);
  REQUIRE(world->body_home_region(body_id(4)).value() == w::ChunkCoord{0, 0});
  REQUIRE(world->stats().bodies_multi_region == 1);

  REQUIRE(world->capture_chunk_state(w::ChunkCoord{0, 0}).value().bodies.size() == 1);
  REQUIRE(world->capture_chunk_state(w::ChunkCoord{1, 1}).value().bodies.empty());
  // Deactivating an overlap (non-home) region keeps the body.
  REQUIRE(world->deactivate_region(w::ChunkCoord{1, 1}).ok());
  REQUIRE(world->body_state(body_id(4)).ok());
  // Deactivating the home region captures and unregisters it.
  const auto captured = world->deactivate_region(w::ChunkCoord{0, 0});
  REQUIRE(captured.ok());
  REQUIRE(captured.value().bodies.size() == 1);
  REQUIRE(captured.value().bodies[0].collider_half_extents.x == Catch::Approx(2.0f));
  REQUIRE(world->body_state(body_id(4)).error().code == ErrorCode::NotFound);
}

TEST_CASE("character interaction policy resolution and configuration", "[unit][physics]") {
  // Pure resolution table.
  const CharacterInteractionPolicy push_policy{CharacterInteractionMode::Push, 50.0f, true};
  REQUIRE(resolve_character_interaction(BodyType::Static, false, push_policy).mode ==
          CharacterInteractionMode::Block);
  REQUIRE(resolve_character_interaction(BodyType::Kinematic, false, push_policy).mode ==
          CharacterInteractionMode::Block);
  const auto vs_character = resolve_character_interaction(BodyType::Kinematic, true, push_policy);
  REQUIRE(vs_character.mode == CharacterInteractionMode::Block);
  REQUIRE(vs_character.emit_event);
  const auto vs_dynamic = resolve_character_interaction(BodyType::Dynamic, false, push_policy);
  REQUIRE(vs_dynamic.mode == CharacterInteractionMode::Push);
  REQUIRE(vs_dynamic.impulse_limit_ns == Catch::Approx(50.0f));
  const CharacterInteractionPolicy event_policy{CharacterInteractionMode::GameplayEvent, 50.0f,
                                                true};
  const auto vs_event = resolve_character_interaction(BodyType::Dynamic, false, event_policy);
  REQUIRE(vs_event.mode == CharacterInteractionMode::GameplayEvent);
  REQUIRE(vs_event.impulse_limit_ns == Catch::Approx(0.0f));
  REQUIRE(vs_event.emit_event);

  auto world = make_world();
  // Characters must be kinematic.
  BodyDesc bad_character = desc_for(body_id(1), w::WorldPosition{10.0, 0.0, 10.0});
  bad_character.character = true;  // type Dynamic from desc_for
  REQUIRE(world->register_body(bad_character).error().code == ErrorCode::InvalidArgument);
  BodyDesc character = desc_for(body_id(1), w::WorldPosition{10.0, 0.0, 10.0});
  character.type = BodyType::Kinematic;
  character.character = true;
  REQUIRE(world->register_body(character).ok());

  REQUIRE(world->register_body(desc_for(body_id(2), w::WorldPosition{20.0, 0.0, 10.0})).ok());
  REQUIRE(world->resolve_character_interaction_for(body_id(2)).value().mode ==
          CharacterInteractionMode::Push);
  REQUIRE(world->resolve_character_interaction_for(body_id(1)).value().mode ==
          CharacterInteractionMode::Block);

  // World default change flows into resolution.
  REQUIRE(world->set_character_interaction_default(
                   CharacterInteractionPolicy{CharacterInteractionMode::Push, 10.0f, true})
              .ok());
  REQUIRE(world->resolve_character_interaction_for(body_id(2)).value().impulse_limit_ns ==
          Catch::Approx(10.0f));
  // Per-body override wins; clearing restores the default.
  REQUIRE(world->set_body_character_interaction(
                   body_id(2),
                   CharacterInteractionPolicy{CharacterInteractionMode::Block, 0.0f, false})
              .ok());
  const auto blocked = world->resolve_character_interaction_for(body_id(2)).value();
  REQUIRE(blocked.mode == CharacterInteractionMode::Block);
  REQUIRE(!blocked.emit_event);
  REQUIRE(world->set_body_character_interaction(body_id(2), std::nullopt).ok());
  REQUIRE(world->resolve_character_interaction_for(body_id(2)).value().mode ==
          CharacterInteractionMode::Push);

  // Invalid policies and unknown bodies are named errors.
  REQUIRE(world->set_character_interaction_default(
                   CharacterInteractionPolicy{CharacterInteractionMode::Push, -1.0f, true})
              .error()
              .code == ErrorCode::InvalidArgument);
  REQUIRE(world->set_body_character_interaction(body_id(99), std::nullopt).error().code ==
          ErrorCode::NotFound);
  REQUIRE(world->resolve_character_interaction_for(body_id(99)).error().code ==
          ErrorCode::NotFound);
  BodyDesc bad_policy = desc_for(body_id(3), {});
  bad_policy.character_interaction =
      CharacterInteractionPolicy{CharacterInteractionMode::Push,
                                 std::numeric_limits<float>::quiet_NaN(), true};
  REQUIRE(world->register_body(bad_policy).error().code == ErrorCode::InvalidArgument);
}

TEST_CASE("physics state v3 round-trip and v1 migration", "[unit][physics]") {
  auto world = make_world();
  REQUIRE(world->activate_region(w::ChunkCoord{0, 0}).ok());
  BodyDesc desc = desc_for(body_id(1), w::WorldPosition{10.0, 1.0, 10.0});
  desc.type = BodyType::Kinematic;
  desc.character = true;
  desc.linear_velocity = wf::Vec3{1.0f, 2.0f, 3.0f};
  desc.angular_velocity = wf::Vec3{0.1f, 0.2f, 0.3f};
  desc.sleeping = true;
  desc.sleep_timer_seconds = 0.4;
  desc.collider_half_extents = wf::Vec3{2.0f, 1.0f, 2.0f};
  desc.character_interaction =
      CharacterInteractionPolicy{CharacterInteractionMode::GameplayEvent, 5.0f, true};
  REQUIRE(world->register_body(desc).ok());

  const auto captured = world->capture_chunk_state(w::ChunkCoord{0, 0});
  REQUIRE(captured.ok());
  REQUIRE(captured.value().version == kPhysicsStateVersion);
  REQUIRE(captured.value().bodies.size() == 1);

  auto fresh = make_world();
  REQUIRE(fresh->restore_chunk_state(captured.value()).ok());
  const auto restored = fresh->body_state(body_id(1));
  REQUIRE(restored.ok());
  REQUIRE(restored.value().sleeping);  // sleeping restores asleep
  REQUIRE(restored.value().linear_velocity.x == Catch::Approx(1.0f));
  REQUIRE(restored.value().angular_velocity.z == Catch::Approx(0.3f));
  REQUIRE(restored.value().character);
  REQUIRE(restored.value().collider_half_extents.x == Catch::Approx(2.0f));
  REQUIRE(fresh->body_character_interaction(body_id(1)).value().mode ==
          CharacterInteractionMode::GameplayEvent);

  // Version 1 migrates explicitly: velocities/sleep/bounds reset.
  PhysicsChunkState v1 = captured.value();
  v1.version = 1;
  auto migrated_world = make_world();
  REQUIRE(migrated_world->restore_chunk_state(v1).ok());
  const auto migrated = migrated_world->body_state(body_id(1));
  REQUIRE(migrated.ok());
  REQUIRE(!migrated.value().sleeping);
  REQUIRE(migrated.value().linear_velocity.x == Catch::Approx(0.0f));
  REQUIRE(migrated.value().collider_half_extents.x == Catch::Approx(0.0f));
  REQUIRE(!migrated.value().character);

  // Unsupported versions are ParseError.
  PhysicsChunkState future = captured.value();
  future.version = kPhysicsStateVersion + 1;
  REQUIRE(make_world()->restore_chunk_state(future).error().code ==
          ErrorCode::ParseError);
  PhysicsChunkState v0 = captured.value();
  v0.version = 0;
  REQUIRE(make_world()->restore_chunk_state(v0).error().code == ErrorCode::ParseError);

  // Oversize v2 records are rejected atomically.
  PhysicsChunkState oversize = captured.value();
  oversize.bodies[0].id = body_id(77);
  oversize.bodies[0].type = BodyType::Dynamic;
  oversize.bodies[0].character = false;
  oversize.bodies[0].collider_half_extents = wf::Vec3{200.0f, 1.0f, 1.0f};
  auto atomic_world = make_world();
  REQUIRE(atomic_world->restore_chunk_state(oversize).error().code ==
          ErrorCode::InvalidArgument);
  REQUIRE(!atomic_world->body_state(body_id(77)).ok());
}
