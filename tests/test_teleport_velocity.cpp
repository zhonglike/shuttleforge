// WF-WORLD-001 E-005 tests: velocity and motion-state continuity
// across teleport (design section 19; GPT stage verdict
// 2026-12-09: E-005 APPROVED FOR IMPLEMENTATION, inheriting the
// E-004 contracts). Covers E5-G1..G8: four velocity policies
// end-to-end through TeleportService -> PhysicsTeleportAdapter
// -> WF-M5-005 step-boundary commit, Transform rotation
// correctness against an independent double-precision Rodrigues
// reference, step-boundary timing (no mid-step application),
// island wake + contact invalidation, region unload interleave
// (sync_regions deferral), fault injection with zero partial
// writes, determinism, and PhysicsValidated + velocity-policy
// combination scenes (snow slide). Deterministic: fixed scenes,
// no wall-clock assertions.

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "weftforge/physics/collision_shape.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/physics/surface_material.h"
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

BodyId body_id(std::uint64_t counter) { return BodyId{91, counter}; }

bool near_vec(const Vec3& a, const Vec3& b, float eps) {
  return std::abs(a.x - b.x) <= eps && std::abs(a.y - b.y) <= eps &&
         std::abs(a.z - b.z) <= eps;
}

// Independent reference: rotate v by unit quaternion q using
// double-precision Rodrigues form v + 2*cross(q.xyz, cross(q.xyz,
// v) + q.w*v). Deliberately not the production Quat::rotate path.
Vec3 ref_rotate(const Quat& q, const Vec3& v) {
  const double qx = q.x, qy = q.y, qz = q.z, qw = q.w;
  const double vx = v.x, vy = v.y, vz = v.z;
  const double cx = qy * vz - qz * vy + qw * vx;
  const double cy = qz * vx - qx * vz + qw * vy;
  const double cz = qx * vy - qy * vx + qw * vz;
  return Vec3{static_cast<float>(vx + 2.0 * (qy * cz - qz * cy)),
              static_cast<float>(vy + 2.0 * (qz * cx - qx * cz)),
              static_cast<float>(vz + 2.0 * (qx * cy - qy * cx))};
}

Vec3 ref_transform_velocity(const Vec3& v, const Quat& from, const Quat& to) {
  // delta = to * inverse(from), computed in double precision.
  const double fx = from.x, fy = from.y, fz = from.z, fw = from.w;
  const double tx = to.x, ty = to.y, tz = to.z, tw = to.w;
  Quat delta;
  delta.x = static_cast<float>(tw * -fx + tx * fw + ty * -fz - tz * -fy);
  delta.y = static_cast<float>(tw * -fy - tx * -fz + ty * fw + tz * -fx);
  delta.z = static_cast<float>(tw * -fz + tx * -fy - ty * -fx + tz * fw);
  delta.w = static_cast<float>(tw * fw - tx * -fx - ty * -fy - tz * -fz);
  return ref_rotate(delta.normalized(), v);
}

void activate_ready(PhysicsWorld& world, w::ChunkCoord coord) {
  REQUIRE(world.activate_region(coord).ok());
  REQUIRE(world.mark_region_static_ready(coord).ok());
}

// Service-level fixture: dynamic capsule actor with known
// linear+angular velocity; zero-gravity by default so policy
// application is exactly observable (gravity case opts in).
struct VelocityFixture {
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

  explicit VelocityFixture(double gravity_y = 0.0,
                           Vec3 angular_velocity = Vec3{0.0f, 1.5f, 0.0f}) {
    jobs.start();
    w::PartitionConfig config;
    config.max_loaded_chunks = 100000;
    config.max_bytes = 1ull << 30;
    source_ = std::make_unique<w::ProceduralChunkSource>(11);
    partition = std::make_unique<w::WorldPartition>(jobs, *source_, config);
    instance = w::WorldInstance::create("world001e005-test", 42);
    instance->time().set_max_simulation_steps(1000000);
    auto created = w::TeleportService::create(*instance, *partition, {});
    REQUIRE(created.ok());
    service = std::move(created.value());

    PhysicsWorldConfig physics_config;
    physics_config.gravity_y = gravity_y;
    auto physics_created = PhysicsWorld::create(physics_config);
    REQUIRE(physics_created.ok());
    physics = std::move(physics_created.value());
    adapter = std::make_unique<PhysicsTeleportAdapter>(*physics);
    ground = std::make_unique<w::HeightfieldLandingProvider>(*partition);
    provider = std::make_unique<PhysicsLandingProvider>(*physics, ground.get());
    service->set_physics_adapter(adapter.get());
    service->set_landing_provider(provider.get());

    // WF-M5-007 P1: regions now derive real terrain collision
    // (procedural heights up to ~46 m); the actor flies at
    // y=60 m so velocity policies are judged in free space.
    auto obj = instance->create_object(w::WorldPosition{250.0, 60.0, 250.0});
    REQUIRE(obj.ok());
    actor = obj.value();
    // Regions must exist before body registration: settle the
    // partition, sync physics regions, mark them static-ready.
    w::LoadCenter home;
    home.id = 1;
    home.kind = w::LoadCenterKind::Player;
    home.position = w::WorldPosition{250.0, 0.0, 250.0};
    home.radius_m = 600.0;
    home.priority = 50;
    partition->upsert_load_center(home);
    settle();
    physics->sync_regions(*partition);
    for (w::ChunkCoord coord : physics->active_regions()) {
      (void)physics->mark_region_static_ready(coord);
    }
    auto capsule = physics->request_shape(capsule_desc(0.35f, 0.55f)).value();
    BodyDesc desc;
    desc.id = actor;
    desc.type = BodyType::Dynamic;
    desc.position = w::WorldPosition{250.0, 60.0, 250.0};
    desc.shape = capsule;
    desc.collider_half_extents = Vec3{0.35f, 0.9f, 0.35f};
    desc.linear_velocity = Vec3{4.0f, 0.0f, -2.0f};
    desc.angular_velocity = angular_velocity;
    auto registered = physics->register_body(desc);
    INFO("register_body: "
         << (registered.ok() ? "ok" : registered.error().message));
    REQUIRE(registered.ok());

    REQUIRE(service->bind_actor_center(actor, 1).ok());
    drive(1);
  }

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
    for (int round = 0; round < max_rounds; ++round) {
      auto status = service->poll(handle);
      REQUIRE(status.ok());
      if (w::is_terminal(status.value().state)) {
        REQUIRE(all_waits_idle);
        return status.value();
      }
      drive(1);
    }
    FAIL("teleport did not reach a terminal state");
    return {};
  }

  w::TeleportRequest make_request(w::WorldPosition destination,
                                  w::VelocityPolicyKind policy) {
    w::TeleportRequest request;
    request.actor = actor;
    request.destination = destination;
    request.target_orientation = Quat::identity();
    request.velocity_policy = policy;
    request.timeout_seconds = 30.0;
    request.landing_policy = w::LandingPolicyKind::CallerAcceptsRisk;
    request.source = "e005-test";
    return request;
  }

  BodyState body() const { return physics->body_state(actor).value(); }

  std::vector<w::TeleportEvent> drain_events() {
    return service->drain_events();
  }

 private:
  std::unique_ptr<w::IChunkContentSource> source_;
};

bool has_teleported_event(PhysicsWorld& world, BodyId body,
                          TeleportVelocityPolicy policy) {
  for (const PhysicsEvent& event : world.drain_events()) {
    if (event.kind == PhysicsEventKind::BodyTeleported && event.body == body &&
        event.teleport_policy == static_cast<int>(policy)) {
      return true;
    }
  }
  return false;
}

}  // namespace

// --- E5-G1/G2 pure policy resolution --------------------------------

TEST_CASE("velocity policy resolution covers all four policies",
          "[unit][teleport][velocity]") {
  const Vec3 current{4.0f, -1.0f, -2.0f};
  const Vec3 set{1.0f, 2.0f, 3.0f};
  const Quat yaw90 = Quat::from_axis_angle(Vec3{0, 1, 0}, 1.5707963f);

  CHECK(near_vec(w::resolve_velocity(w::VelocityPolicyKind::PreserveWorldVelocity,
                                     current, set, Quat::identity(), yaw90),
                 current, 1e-6f));
  CHECK(near_vec(w::resolve_velocity(w::VelocityPolicyKind::ClearVelocity,
                                     current, set, Quat::identity(), yaw90),
                 Vec3{}, 1e-6f));
  CHECK(near_vec(w::resolve_velocity(w::VelocityPolicyKind::SetVelocity,
                                     current, set, Quat::identity(), yaw90),
                 set, 1e-6f));
  // Transform: independent double-precision reference.
  const Vec3 expected =
      ref_transform_velocity(current, Quat::identity(), yaw90);
  CHECK(near_vec(w::resolve_velocity(w::VelocityPolicyKind::TransformVelocity,
                                     current, set, Quat::identity(), yaw90),
                 expected, 1e-4f));
  // Yaw +90 about Y maps +X to -Z.
  CHECK(expected.x == Catch::Approx(-2.0).margin(1e-3));
  CHECK(expected.z == Catch::Approx(-4.0).margin(1e-3));
  // Non-identity source orientation: delta = to * inverse(from).
  const Quat from = Quat::from_axis_angle(Vec3{0, 1, 0}, 0.7f);
  const Quat to = Quat::from_axis_angle(Vec3{1, 0, 0}, -1.1f);
  CHECK(near_vec(w::resolve_velocity(w::VelocityPolicyKind::TransformVelocity,
                                     current, set, from, to),
                 ref_transform_velocity(current, from, to), 1e-4f));
  // Magnitude preserved by Transform (rotation, no impulse).
  const Vec3 rotated = w::resolve_velocity(
      w::VelocityPolicyKind::TransformVelocity, current, set, from, to);
  const double before = std::sqrt(21.0);
  const double after = std::sqrt(static_cast<double>(rotated.x) * rotated.x +
                                 static_cast<double>(rotated.y) * rotated.y +
                                 static_cast<double>(rotated.z) * rotated.z);
  CHECK(after == Catch::Approx(before).margin(1e-3));
  // Policy names are stable audit strings.
  CHECK(std::string(w::to_string(w::VelocityPolicyKind::TransformVelocity)) ==
        "transform_velocity");
}

TEST_CASE("teleport request validation rejects illegal velocity policies",
          "[unit][teleport][velocity]") {
  w::TeleportRequest request;
  request.actor = w::WorldObjectId{1};
  request.destination = w::WorldPosition{0, 0, 0};
  w::TeleportValidationContext ctx;
  ctx.actor_exists = true;

  request.velocity_policy = static_cast<w::VelocityPolicyKind>(99);
  auto bad_policy = w::validate_teleport_request(request, ctx);
  REQUIRE(!bad_policy.ok());
  CHECK(bad_policy.error().code == ErrorCode::InvalidArgument);

  request.velocity_policy = w::VelocityPolicyKind::SetVelocity;
  request.set_angular_velocity = Vec3{0.0f,
                                      std::numeric_limits<float>::quiet_NaN(),
                                      0.0f};
  auto bad_angular = w::validate_teleport_request(request, ctx);
  REQUIRE(!bad_angular.ok());
  CHECK(bad_angular.error().code == ErrorCode::InvalidArgument);

  request.set_angular_velocity = Vec3{0.0f, 1.0f, 0.0f};
  request.velocity_policy = w::VelocityPolicyKind::TransformVelocity;
  CHECK(w::validate_teleport_request(request, ctx).ok());
}

// --- E5-G1 service end-to-end policies ------------------------------

TEST_CASE("service Preserve keeps linear and angular velocity",
          "[unit][teleport][velocity]") {
  VelocityFixture fx;
  auto handle = fx.service->request(fx.make_request(
      w::WorldPosition{750.0, 60.0, 250.0},
      w::VelocityPolicyKind::PreserveWorldVelocity));
  REQUIRE(handle.ok());
  const w::TeleportStatus status = fx.drive_until_terminal(handle.value());
  REQUIRE(status.state == w::TeleportState::Completed);
  CHECK(status.velocity_policy ==
        w::VelocityPolicyKind::PreserveWorldVelocity);
  REQUIRE(status.applied_velocity.has_value());
  CHECK(near_vec(*status.applied_velocity, Vec3{4, 0, -2}, 1e-4f));
  REQUIRE(status.applied_angular_velocity.has_value());
  CHECK(near_vec(*status.applied_angular_velocity, Vec3{0, 1.5f, 0}, 1e-4f));
  const BodyState body = fx.body();
  // Zero gravity, no contacts: velocity survives the step intact.
  CHECK(near_vec(body.linear_velocity, Vec3{4, 0, -2}, 1e-3f));
  CHECK(near_vec(body.angular_velocity, Vec3{0, 1.5f, 0}, 1e-3f));
  CHECK(has_teleported_event(*fx.physics, fx.actor,
                             TeleportVelocityPolicy::Preserve));
  // Event audit names the policy.
  bool audited = false;
  for (const w::TeleportEvent& event : fx.drain_events()) {
    if (event.kind == w::TeleportEventKind::Completed) {
      audited = event.velocity_policy ==
                    w::VelocityPolicyKind::PreserveWorldVelocity &&
                event.applied_angular_velocity.has_value();
    }
  }
  CHECK(audited);
}

TEST_CASE("service Clear zeroes linear and angular velocity",
          "[unit][teleport][velocity]") {
  VelocityFixture fx;
  auto handle = fx.service->request(fx.make_request(
      w::WorldPosition{750.0, 60.0, 250.0},
      w::VelocityPolicyKind::ClearVelocity));
  REQUIRE(handle.ok());
  const w::TeleportStatus status = fx.drive_until_terminal(handle.value());
  REQUIRE(status.state == w::TeleportState::Completed);
  const BodyState body = fx.body();
  CHECK(near_vec(body.linear_velocity, Vec3{}, 1e-4f));
  CHECK(near_vec(body.angular_velocity, Vec3{}, 1e-4f));
  // No self-propulsion afterwards.
  const w::WorldPosition before = body.position;
  fx.drive(5);
  const BodyState after = fx.body();
  CHECK(std::abs(after.position.x - before.x) < 1e-3);
  CHECK(std::abs(after.position.z - before.z) < 1e-3);
}

TEST_CASE("service Set applies caller linear and angular velocity",
          "[unit][teleport][velocity]") {
  VelocityFixture fx;
  w::TeleportRequest request = fx.make_request(
      w::WorldPosition{750.0, 60.0, 250.0}, w::VelocityPolicyKind::SetVelocity);
  request.set_velocity = Vec3{-3.0f, 1.0f, 2.0f};
  request.set_angular_velocity = Vec3{0.5f, 0.0f, -0.25f};
  auto handle = fx.service->request(request);
  REQUIRE(handle.ok());
  const w::TeleportStatus status = fx.drive_until_terminal(handle.value());
  REQUIRE(status.state == w::TeleportState::Completed);
  const BodyState body = fx.body();
  CHECK(near_vec(body.linear_velocity, Vec3{-3, 1, 2}, 1e-3f));
  CHECK(near_vec(body.angular_velocity, Vec3{0.5f, 0, -0.25f}, 1e-3f));
  CHECK(has_teleported_event(*fx.physics, fx.actor,
                             TeleportVelocityPolicy::Set));
}

TEST_CASE("service Transform rotates velocity with orientation change",
          "[unit][teleport][velocity]") {
  // Zero spin: the orientation delta is exactly the request yaw.
  VelocityFixture fx(0.0, Vec3{});
  const Quat yaw90 = Quat::from_axis_angle(Vec3{0, 1, 0}, 1.5707963f);
  w::TeleportRequest request = fx.make_request(
      w::WorldPosition{750.0, 60.0, 250.0},
      w::VelocityPolicyKind::TransformVelocity);
  request.target_orientation = yaw90;
  auto handle = fx.service->request(request);
  REQUIRE(handle.ok());
  const w::TeleportStatus status = fx.drive_until_terminal(handle.value());
  REQUIRE(status.state == w::TeleportState::Completed);
  const Vec3 expected =
      ref_transform_velocity(Vec3{4, 0, -2}, Quat::identity(), yaw90);
  REQUIRE(status.applied_velocity.has_value());
  CHECK(near_vec(*status.applied_velocity, expected, 1e-3f));
  const BodyState body = fx.body();
  CHECK(near_vec(body.linear_velocity, expected, 1e-2f));
  // Zero spin in, zero spin out; orientation took the yaw.
  CHECK(near_vec(body.angular_velocity, Vec3{}, 1e-2f));
  CHECK(body.orientation.y == Catch::Approx(0.7071068).margin(1e-3));
  CHECK(has_teleported_event(*fx.physics, fx.actor,
                             TeleportVelocityPolicy::Transform));
  // Preserve contrast: same yaw with Preserve keeps world velocity.
  VelocityFixture fx2(0.0, Vec3{});
  w::TeleportRequest preserve = fx2.make_request(
      w::WorldPosition{750.0, 60.0, 250.0},
      w::VelocityPolicyKind::PreserveWorldVelocity);
  preserve.target_orientation = yaw90;
  auto handle2 = fx2.service->request(preserve);
  REQUIRE(handle2.ok());
  REQUIRE(fx2.drive_until_terminal(handle2.value()).state ==
          w::TeleportState::Completed);
  CHECK(near_vec(fx2.body().linear_velocity, Vec3{4, 0, -2}, 1e-2f));
}

// --- E5-G3 step boundary ---------------------------------------------

TEST_CASE("physics commit applies only at the step boundary",
          "[unit][teleport][velocity]") {
  auto created = PhysicsWorld::create(PhysicsWorldConfig{});
  REQUIRE(created.ok());
  auto world = std::move(created.value());
  auto sphere = world->request_shape(sphere_desc(0.5f)).value();
  activate_ready(*world, w::ChunkCoord{0, 0});
  activate_ready(*world, w::ChunkCoord{1, 0});
  BodyDesc desc;
  desc.id = body_id(1);
  desc.type = BodyType::Dynamic;
  desc.position = w::WorldPosition{250.0, 60.0, 250.0};
  desc.shape = sphere;
  desc.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
  desc.linear_velocity = Vec3{1.0f, 0.0f, 0.0f};
  REQUIRE(world->register_body(desc).ok());
  world->step_once();

  TeleportCommitRequest commit;
  commit.body = body_id(1);
  commit.position = w::WorldPosition{750.0, 60.0, 250.0};
  commit.orientation = Quat::identity();
  commit.velocity_policy = TeleportVelocityPolicy::Set;
  commit.set_velocity = Vec3{0.0f, 3.0f, 0.0f};
  REQUIRE(world->queue_teleport_commit(commit).ok());
  // Queued, not applied: no mid-step mutation.
  const BodyState queued = world->body_state(body_id(1)).value();
  CHECK(queued.position.x == Catch::Approx(250.0).margin(1.0));
  // One gravity step already integrated; the queued Set has not.
  CHECK(near_vec(queued.linear_velocity,
                 Vec3{1.0f, static_cast<float>(-9.81 / 60.0), 0.0f}, 0.05f));
  world->step_once();
  const BodyState applied = world->body_state(body_id(1)).value();
  CHECK(applied.position.x == Catch::Approx(750.0).margin(1.0));
  // Set velocity + one gravity step, no teleport-injected impulse:
  // vy = 3 - 9.81/60 within solver tolerance.
  CHECK(applied.linear_velocity.y == Catch::Approx(3.0 - 9.81 / 60.0).margin(0.05));
  CHECK(world->solver_metrics().teleport_commits_applied == 1);
}

TEST_CASE("service commit leaves physics untouched until the step",
          "[unit][teleport][velocity]") {
  VelocityFixture fx;
  // Destination in an already-loaded chunk: service commits on
  // update without waiting; physics must lag exactly one step.
  auto handle = fx.service->request(fx.make_request(
      w::WorldPosition{300.0, 60.0, 250.0},
      w::VelocityPolicyKind::SetVelocity));
  REQUIRE(handle.ok());
  fx.instance->time().advance(0.1);
  fx.service->update();
  auto status = fx.service->poll(handle.value());
  REQUIRE(status.ok());
  REQUIRE(status.value().state == w::TeleportState::Completed);
  // World actor moved; physics body not yet (step-boundary queue).
  const BodyState before_step = fx.body();
  CHECK(std::abs(before_step.position.x - 250.0) < 2.0);
  fx.physics->step_once();
  const BodyState after_step = fx.body();
  CHECK(std::abs(after_step.position.x - 300.0) < 2.0);
}

// --- E5-G4 wake + contact invalidation -------------------------------

TEST_CASE("teleport wakes a sleeping body and invalidates contacts",
          "[unit][teleport][velocity]") {
  PhysicsWorldConfig config;
  config.gravity_y = -9.81;
  auto created = PhysicsWorld::create(config);
  REQUIRE(created.ok());
  auto world = std::move(created.value());
  auto box = world->request_shape(box_desc(Vec3{0.5f, 0.5f, 0.5f})).value();
  auto ground_shape =
      world->request_shape(box_desc(Vec3{50.0f, 0.5f, 50.0f})).value();
  activate_ready(*world, w::ChunkCoord{0, 0});
  activate_ready(*world, w::ChunkCoord{1, 0});
  BodyDesc ground;
  ground.id = body_id(2);
  ground.type = BodyType::Static;
  ground.position = w::WorldPosition{250.0, -0.5, 250.0};
  ground.shape = ground_shape;
  ground.collider_half_extents = Vec3{50, 0.5f, 50};
  REQUIRE(world->register_body(ground).ok());
  BodyDesc desc;
  desc.id = body_id(1);
  desc.type = BodyType::Dynamic;
  desc.position = w::WorldPosition{250.0, 0.51, 250.0};
  desc.shape = box;
  desc.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
  REQUIRE(world->register_body(desc).ok());
  bool slept = false;
  for (int i = 0; i < 900 && !slept; ++i) {
    world->step_once();
    slept = world->body_state(body_id(1)).value().sleeping;
  }
  REQUIRE(slept);
  auto manifolds = world->contact_manifolds();
  REQUIRE(manifolds != nullptr);
  bool resting_contact = false;
  for (const ContactManifold& m : *manifolds) {
    if (m.pair.a == body_id(1) || m.pair.b == body_id(1)) resting_contact = true;
  }
  CHECK(resting_contact);

  TeleportCommitRequest commit;
  commit.body = body_id(1);
  commit.position = w::WorldPosition{750.0, 3.0, 250.0};
  commit.orientation = Quat::identity();
  commit.velocity_policy = TeleportVelocityPolicy::Set;
  commit.set_velocity = Vec3{2.0f, 0.0f, 0.0f};
  REQUIRE(world->queue_teleport_commit(commit).ok());
  world->step_once();
  const BodyState body = world->body_state(body_id(1)).value();
  CHECK(!body.sleeping);
  CHECK(body.position.x == Catch::Approx(750.0).margin(1.0));
  CHECK(body.linear_velocity.x == Catch::Approx(2.0).margin(0.05));
  // Old resting contact invalidated: no manifold references the
  // body at the new mid-air position.
  auto after = world->contact_manifolds();
  REQUIRE(after != nullptr);
  for (const ContactManifold& m : *after) {
    CHECK(m.pair.a != body_id(1));
    CHECK(m.pair.b != body_id(1));
  }
  CHECK(has_teleported_event(*world, body_id(1), TeleportVelocityPolicy::Set));
}

// --- E5-G5/G6 region interleave + faults -----------------------------

TEST_CASE("body destroyed between queue and boundary drops cleanly",
          "[unit][teleport][velocity]") {
  auto created = PhysicsWorld::create(PhysicsWorldConfig{});
  REQUIRE(created.ok());
  auto world = std::move(created.value());
  auto sphere = world->request_shape(sphere_desc(0.5f)).value();
  activate_ready(*world, w::ChunkCoord{0, 0});
  BodyDesc desc;
  desc.id = body_id(1);
  desc.type = BodyType::Dynamic;
  desc.position = w::WorldPosition{250.0, 60.0, 250.0};
  desc.shape = sphere;
  desc.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
  desc.linear_velocity = Vec3{1.0f, 0.0f, 0.0f};
  REQUIRE(world->register_body(desc).ok());
  TeleportCommitRequest commit;
  commit.body = body_id(1);
  commit.position = w::WorldPosition{300.0, 60.0, 250.0};
  commit.velocity_policy = TeleportVelocityPolicy::Reset;
  REQUIRE(world->queue_teleport_commit(commit).ok());
  REQUIRE(world->unregister_body(body_id(1)).ok());
  world->step_once();
  CHECK(world->solver_metrics().teleport_commits_dropped == 1);
  CHECK(world->solver_metrics().teleport_commits_applied == 0);
  CHECK(!world->body_state(body_id(1)).ok());
}

TEST_CASE("sync_regions defers unload of a region with queued commit",
          "[unit][teleport][velocity]") {
  JobSystem jobs{2};
  jobs.start();
  w::PartitionConfig config;
  config.max_loaded_chunks = 100000;
  config.max_bytes = 1ull << 30;
  w::ProceduralChunkSource source(11);
  w::WorldPartition partition(jobs, source, config);
  auto created = PhysicsWorld::create(PhysicsWorldConfig{});
  REQUIRE(created.ok());
  auto world = std::move(created.value());
  auto sphere = world->request_shape(sphere_desc(0.5f)).value();

  w::LoadCenter center;
  center.id = 1;
  center.kind = w::LoadCenterKind::Player;
  center.position = w::WorldPosition{250.0, 0.0, 250.0};
  center.radius_m = 600.0;
  center.priority = 50;
  partition.upsert_load_center(center);
  auto settle = [&]() {
    for (int round = 0; round < 40; ++round) {
      partition.update();
      REQUIRE(jobs.wait_idle(30.0));
      partition.poll_completions();
      if (partition.stats().loading == 0) break;
    }
  };
  settle();
  world->sync_regions(partition);
  for (w::ChunkCoord coord : world->active_regions()) {
    (void)world->mark_region_static_ready(coord);
  }
  BodyDesc desc;
  desc.id = body_id(1);
  desc.type = BodyType::Dynamic;
  desc.position = w::WorldPosition{250.0, 60.0, 250.0};
  desc.shape = sphere;
  desc.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
  REQUIRE(world->register_body(desc).ok());
  world->step_once();

  TeleportCommitRequest commit;
  commit.body = body_id(1);
  commit.position = w::WorldPosition{750.0, 60.0, 250.0};
  commit.velocity_policy = TeleportVelocityPolicy::Preserve;
  REQUIRE(world->queue_teleport_commit(commit).ok());

  // Move the only center away: chunk (0,0) unloads from the
  // partition, but sync_regions must defer deactivating it while
  // the queued commit still needs the body registered.
  center.position = w::WorldPosition{2250.0, 0.0, 250.0};
  partition.upsert_load_center(center);
  settle();
  bool source_resident = false;
  for (w::ChunkCoord coord : partition.loaded_chunks()) {
    if (coord == w::ChunkCoord{0, 0}) source_resident = true;
  }
  REQUIRE(!source_resident);
  world->sync_regions(partition);
  auto deferred = world->region_state(w::ChunkCoord{0, 0});
  REQUIRE(deferred.ok());
  // Step applies the commit; next sync may deactivate (0,0).
  world->step_once();
  const BodyState body = world->body_state(body_id(1)).value();
  CHECK(body.position.x == Catch::Approx(750.0).margin(2.0));
  world->sync_regions(partition);
  CHECK(!world->region_state(w::ChunkCoord{0, 0}).ok());
  CHECK(world->body_state(body_id(1)).ok());
}

TEST_CASE("cancelled teleport leaves velocity untouched",
          "[unit][teleport][velocity]") {
  VelocityFixture fx;
  auto handle = fx.service->request(fx.make_request(
      w::WorldPosition{4750.0, 60.0, 250.0},
      w::VelocityPolicyKind::SetVelocity));
  REQUIRE(handle.ok());
  fx.drive(1);
  REQUIRE(fx.service->cancel(handle.value()).ok());
  const w::TeleportStatus status = fx.drive_until_terminal(handle.value());
  REQUIRE(status.state == w::TeleportState::Cancelled);
  const BodyState body = fx.body();
  CHECK(near_vec(body.linear_velocity, Vec3{4, 0, -2}, 0.05f));
  CHECK(near_vec(body.angular_velocity, Vec3{0, 1.5f, 0}, 0.05f));
  CHECK(fx.physics->solver_metrics().teleport_commits_applied == 0);
}

TEST_CASE("service rejects illegal policy and NaN set velocity",
          "[unit][teleport][velocity]") {
  VelocityFixture fx;
  w::TeleportRequest bad = fx.make_request(
      w::WorldPosition{750.0, 60.0, 250.0},
      static_cast<w::VelocityPolicyKind>(42));
  auto rejected = fx.service->request(bad);
  REQUIRE(!rejected.ok());
  CHECK(rejected.error().code == ErrorCode::InvalidArgument);

  w::TeleportRequest nan_request = fx.make_request(
      w::WorldPosition{750.0, 60.0, 250.0}, w::VelocityPolicyKind::SetVelocity);
  nan_request.set_velocity =
      Vec3{std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f};
  auto nan_rejected = fx.service->request(nan_request);
  REQUIRE(!nan_rejected.ok());
  CHECK(nan_rejected.error().code == ErrorCode::InvalidArgument);
  CHECK(near_vec(fx.body().linear_velocity, Vec3{4, 0, -2}, 0.05f));
}

// --- E5-G7 determinism ------------------------------------------------

TEST_CASE("transform teleport is deterministic across runs",
          "[unit][teleport][velocity]") {
  auto run_once = []() {
    VelocityFixture fx;
    const Quat to = Quat::from_axis_angle(Vec3{0, 1, 0}, 2.1f);
    w::TeleportRequest request = fx.make_request(
        w::WorldPosition{750.0, 60.0, 250.0},
        w::VelocityPolicyKind::TransformVelocity);
    request.target_orientation = to;
    auto handle = fx.service->request(request);
    REQUIRE(handle.ok());
    REQUIRE(fx.drive_until_terminal(handle.value()).state ==
            w::TeleportState::Completed);
    fx.drive(10);
    return fx.body();
  };
  const BodyState a = run_once();
  const BodyState b = run_once();
  CHECK(a.position.x == b.position.x);
  CHECK(a.position.y == b.position.y);
  CHECK(a.position.z == b.position.z);
  CHECK(a.linear_velocity.x == b.linear_velocity.x);
  CHECK(a.linear_velocity.y == b.linear_velocity.y);
  CHECK(a.linear_velocity.z == b.linear_velocity.z);
  CHECK(a.angular_velocity.x == b.angular_velocity.x);
  CHECK(a.angular_velocity.y == b.angular_velocity.y);
  CHECK(a.angular_velocity.z == b.angular_velocity.z);
}

// --- E5-G8 combination: PhysicsValidated + velocity + snow -----------

namespace {

struct FixedSurfaceProvider final : SurfaceMaterialProvider {
  SurfaceMaterial sample;
  std::optional<SurfaceMaterial> material_at(
      BodyId, const w::WorldPosition&, const Vec3&) override {
    return sample;
  }
};

}  // namespace

TEST_CASE("validated landing with set velocity slides on snow surface",
          "[unit][teleport][velocity]") {
  auto slide_distance = [](float friction_dynamic) {
    VelocityFixture fx(-9.81);
    // Static ground slab with top surface at y=0 spanning the
    // destination chunk (1,0).
    auto ground_shape =
        fx.physics->request_shape(box_desc(Vec3{240.0f, 0.5f, 240.0f})).value();
    BodyDesc ground;
    ground.id = body_id(50);
    ground.type = BodyType::Static;
    ground.position = w::WorldPosition{750.0, -0.5, 250.0};
    ground.shape = ground_shape;
    ground.collider_half_extents = Vec3{240, 0.5f, 240};
    REQUIRE(fx.physics->register_body(ground).ok());
    FixedSurfaceProvider provider;
    provider.sample.type = SurfaceType::Snow;
    provider.sample.friction_static = friction_dynamic;
    provider.sample.friction_dynamic = friction_dynamic;
    provider.sample.restitution = 0.0f;
    // Isolate friction: no sinkage/deformation drag in either run.
    provider.sample.surface_depth_m = 0.0f;
    provider.sample.compaction = 1.0f;
    provider.sample.support_strength = 1.0f;
    provider.sample.deformation_response = 0.0f;
    fx.physics->set_surface_material_provider(&provider);

    w::TeleportRequest request = fx.make_request(
        w::WorldPosition{750.0, 2.0, 250.0},
        w::VelocityPolicyKind::SetVelocity);
    request.set_velocity = Vec3{5.0f, 0.0f, 0.0f};
    request.set_angular_velocity = Vec3{};
    request.landing_policy = w::LandingPolicyKind::FindSafeLanding;
    request.landing_search_radius_m = 10.0;
    auto handle = fx.service->request(request);
    REQUIRE(handle.ok());
    const w::TeleportStatus status = fx.drive_until_terminal(handle.value());
    REQUIRE(status.state == w::TeleportState::Completed);
    CHECK(status.landing_grade == w::LandingGrade::PhysicsValidated);
    const double start_x = fx.body().position.x;
    fx.drive(150);
    const BodyState body = fx.body();
    return body.position.x - start_x;
  };
  const double snow = slide_distance(0.02f);
  const double stone = slide_distance(1.2f);
  INFO("snow slide=" << snow << " stone slide=" << stone);
  CHECK(snow > 1.0);
  CHECK(snow > stone + 0.5);
}
