// WF-WORLD-001 E-006 tests: WEFT BODY character teleport
// integration (design docs/design/WORLD_001_TELEPORT_DESIGN.md
// section 20; WF-M5-006 VERIFIED gate satisfied 2026-12-09,
// docs/reviews/M5_006_CLOSING_REVIEW.md). Covers E6-G1..G8:
// character-shape landing grades with the actor-relative
// support strategy, post-teleport state rebuild against
// analytic references (ballistics, slope slide, snow sinkage,
// platform carry), character velocity audit semantics (own
// velocity), dynamic-scene landings (sleeping stacks, push,
// character pairs), streaming/protection interleave, lifecycle
// and fault paths, determinism, and metrics. Deterministic:
// fixed scenes, no wall-clock assertions.

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/core/job_system.h"
#include "weftforge/physics/landing_validation.h"
#include "weftforge/physics/physics_region.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/physics/surface_material.h"
#include "weftforge/physics/teleport_adapter.h"
#include "weftforge/physics/weft_body.h"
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

constexpr double kPi = 3.14159265358979323846;
constexpr double kDt = 1.0 / 60.0;
constexpr double kG = 9.81;
// Default character capsule: radius 0.4, half_height 0.5.
// Validation resting center (touching) = 0.90; controller rest
// center (skin separation) = 0.91.
constexpr double kTouchY = 0.90;
constexpr double kRestY = 0.91;

bool approx(double a, double b, double tol) { return std::abs(a - b) <= tol; }
double horiz_speed(const Vec3& v) {
  return std::sqrt(static_cast<double>(v.x) * v.x +
                   static_cast<double>(v.z) * v.z);
}
bool vec_exact(const Vec3& a, const Vec3& b) {
  return a.x == b.x && a.y == b.y && a.z == b.z;
}
bool vec_near(const Vec3& a, const Vec3& b, float eps) {
  return std::abs(a.x - b.x) <= eps && std::abs(a.y - b.y) <= eps &&
         std::abs(a.z - b.z) <= eps;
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
ShapeDesc plane_desc(Vec3 normal, float offset) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Plane;
  desc.plane_normal = normal;
  desc.plane_offset = offset;
  return desc;
}

PhysicsMaterial material(float mu_s, float mu_d, float restitution = 0.0f,
                         float density = 1000.0f) {
  PhysicsMaterial m;
  m.static_friction = mu_s;
  m.dynamic_friction = mu_d;
  m.restitution = restitution;
  m.density = density;
  return m;
}

// Analytic capsule touching-center Y on a slope plane through
// (250,0,250) with normal (-sin, cos, 0): the capsule support
// function gives n.center = 0.5*cos + 0.4 at contact.
double slope_touch_y(double theta_deg, double x) {
  const double t = theta_deg * kPi / 180.0;
  return 0.5 + (0.4 + std::sin(t) * (x - 250.0)) / std::cos(t);
}

// Independent rotation reference (double-precision Rodrigues),
// deliberately not the production Quat::rotate path.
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

bool has_char_event(const std::vector<CharacterContactEvent>& events,
                    CharacterEventKind kind) {
  return std::any_of(events.begin(), events.end(),
                     [&](const auto& e) { return e.kind == kind; });
}
const CharacterContactEvent* find_char_event(
    const std::vector<CharacterContactEvent>& events,
    CharacterEventKind kind) {
  for (const auto& e : events) {
    if (e.kind == kind) return &e;
  }
  return nullptr;
}

// ---------------------------------------------------------------------------
// Physics-only fixture: direct step-boundary commits +
// validation/provider assessment without the streaming service.
// ---------------------------------------------------------------------------
struct PhysFixture {
  PhysicsWorldConfig config;
  std::unique_ptr<PhysicsWorld> world;
  std::uint64_t next_counter = 1;

  explicit PhysFixture(double gravity_y = -kG) {
    config.step_seconds = kDt;
    config.gravity_y = gravity_y;
    auto created = PhysicsWorld::create(config);
    REQUIRE(created.ok());
    world = std::move(created.value());
  }
  ShapeHandle shape(const ShapeDesc& desc) {
    auto handle = world->request_shape(desc);
    REQUIRE(handle.ok());
    REQUIRE(world->wait_shape_ready(handle.value(), 5.0).ok());
    return handle.value();
  }
  BodyId add(BodyType type, w::WorldPosition position, ShapeHandle shape,
             Vec3 half, PhysicsMaterial mat = PhysicsMaterial{},
             Quat orientation = Quat{}, Vec3 velocity = Vec3{}) {
    BodyDesc desc;
    desc.id = BodyId{44, next_counter++};
    desc.type = type;
    desc.position = position;
    desc.orientation = orientation;
    desc.shape = shape;
    desc.material = mat;
    desc.collider_half_extents = half;
    desc.linear_velocity = velocity;
    const wf::Status reg = world->register_body(desc);
    INFO("register_body: " << (reg.ok() ? "ok" : reg.error().message));
    REQUIRE(reg.ok());
    return desc.id;
  }
  BodyId add_character(w::WorldPosition position, ShapeHandle shape, Vec3 half,
                       CharacterConfig cfg = CharacterConfig{},
                       Quat orientation = Quat{}) {
    BodyDesc desc;
    desc.id = BodyId{44, next_counter++};
    desc.type = BodyType::Kinematic;
    desc.character = true;
    desc.position = position;
    desc.orientation = orientation;
    desc.shape = shape;
    desc.collider_half_extents = half;
    REQUIRE(world->register_body(desc).ok());
    REQUIRE(world->attach_character(desc.id, cfg).ok());
    return desc.id;
  }
  BodyId add_capsule_character(w::WorldPosition pos,
                               CharacterConfig cfg = CharacterConfig{}) {
    auto capsule = shape(capsule_desc(0.4f, 0.5f));
    return add_character(pos, capsule, Vec3{0.4f, 0.9f, 0.4f}, cfg);
  }
  BodyId add_ground(w::WorldPosition at = w::WorldPosition{250, 0, 250},
                    PhysicsMaterial mat = material(0.6f, 0.6f)) {
    auto plane = shape(plane_desc(Vec3{0, 1, 0}, 0.0f));
    return add(BodyType::Static, at, plane, Vec3{10, 1, 10}, mat);
  }
  BodyId add_slope(double theta_deg, PhysicsMaterial mat) {
    const double t = theta_deg * kPi / 180.0;
    auto plane = shape(plane_desc(
        Vec3{static_cast<float>(-std::sin(t)), static_cast<float>(std::cos(t)),
             0.0f},
        0.0f));
    return add(BodyType::Static, w::WorldPosition{250, 0, 250}, plane,
               Vec3{10, 1, 10}, mat);
  }
  void activate(w::ChunkCoord coord) {
    REQUIRE(world->activate_region(coord).ok());
    REQUIRE(world->mark_region_static_ready(coord).ok());
  }
  void activate_around(w::WorldPosition center) {
    const w::ChunkCoord c = w::chunk_of(center);
    for (int dx = -1; dx <= 1; ++dx)
      for (int dz = -1; dz <= 1; ++dz)
        activate(w::ChunkCoord{c.cx + dx, c.cz + dz});
  }
  BodyState state(BodyId id) {
    auto s = world->body_state(id);
    REQUIRE(s.ok());
    return s.value();
  }
  CharacterState cstate(BodyId id) {
    auto s = world->character_state(id);
    REQUIRE(s.ok());
    return s.value();
  }
  void steps(int n) {
    for (int i = 0; i < n; ++i) world->step_once();
  }
  void input(BodyId id, Vec3 wish, bool jump = false) {
    CharacterInput in;
    in.wish_velocity = wish;
    in.jump_requested = jump;
    REQUIRE(world->set_character_input(id, in).ok());
  }
  void teleport(BodyId id, w::WorldPosition pos,
                TeleportVelocityPolicy policy = TeleportVelocityPolicy::Reset,
                Vec3 set_velocity = Vec3{}, Quat orientation = Quat{}) {
    TeleportCommitRequest request;
    request.body = id;
    request.position = pos;
    request.orientation = orientation;
    request.velocity_policy = policy;
    request.set_velocity = set_velocity;
    REQUIRE(world->queue_teleport_commit(request).ok());
  }
  std::vector<CharacterContactEvent> drain() {
    return world->drain_character_events();
  }
};

// ---------------------------------------------------------------------------
// Service-level fixture: TeleportService + PhysicsTeleportAdapter
// + PhysicsLandingProvider (physics-only inner) + character.
// ---------------------------------------------------------------------------

// Merge integration (E-006 x WF-M5-007 P1): sync_regions now
// derives real HeightField terrain bodies from chunk height
// grids. The E6 analytic scenes (flat plane, platform, slope,
// snow) require controlled ground, so the default fixture world
// carries no height-grid data: derivation registers zero
// statics and the host-registered plane is the only ground
// (the fixture's mark_ready host path). The procedural-terrain
// variant exercises the merged derivation path end to end.
class FlatChunkSource final : public w::IChunkContentSource {
 public:
  wf::Result<w::ChunkContent> load(w::ChunkCoord coord) override {
    w::ChunkContent content;
    content.coord = coord;
    content.byte_size = 64;
    return content;
  }
};

struct CharServiceFixture {
  JobSystem jobs{2};
  std::unique_ptr<w::WorldPartition> partition;
  std::unique_ptr<w::WorldInstance> instance;
  std::unique_ptr<w::TeleportService> service;
  std::unique_ptr<PhysicsWorld> physics;
  std::unique_ptr<PhysicsTeleportAdapter> adapter;
  std::unique_ptr<PhysicsLandingProvider> provider;
  w::WorldObjectId actor;
  bool all_waits_idle = true;
  std::uint64_t next_counter = 5000;

  explicit CharServiceFixture(double home_radius_m = 600.0,
                              bool procedural_terrain = false) {
    jobs.start();
    w::PartitionConfig config;
    config.max_loaded_chunks = 100000;
    config.max_bytes = 1ull << 30;
    if (procedural_terrain) {
      source_ = std::make_unique<w::ProceduralChunkSource>(11);
    } else {
      source_ = std::make_unique<FlatChunkSource>();
    }
    partition = std::make_unique<w::WorldPartition>(jobs, *source_, config);
    instance = w::WorldInstance::create("world001e006-test", 42);
    instance->time().set_max_simulation_steps(1000000);
    auto created = w::TeleportService::create(*instance, *partition, {});
    REQUIRE(created.ok());
    service = std::move(created.value());

    PhysicsWorldConfig physics_config;
    physics_config.step_seconds = kDt;
    physics_config.gravity_y = -kG;
    auto physics_created = PhysicsWorld::create(physics_config);
    REQUIRE(physics_created.ok());
    physics = std::move(physics_created.value());
    adapter = std::make_unique<PhysicsTeleportAdapter>(*physics);
    provider = std::make_unique<PhysicsLandingProvider>(*physics, nullptr);
    provider->set_partition(partition.get());
    service->set_physics_adapter(adapter.get());
    service->set_landing_provider(provider.get());

    w::LoadCenter home;
    home.id = 1;
    home.kind = w::LoadCenterKind::Player;
    home.position = w::WorldPosition{250.0, 0.0, 250.0};
    home.radius_m = home_radius_m;
    home.priority = 50;
    partition->upsert_load_center(home);
    settle();
    physics->sync_regions(*partition);
    mark_ready();
    // Spawn rests on the local ground: the flat plane for the
    // analytic scenes, the derived terrain surface for the
    // procedural variant (grid height from chunk content).
    const double spawn_y = grid_height(250.0, 250.0) + kRestY;
    auto obj = instance->create_object(w::WorldPosition{250.0, spawn_y, 250.0});
    REQUIRE(obj.ok());
    actor = obj.value();
    // Flat physics ground (below any derived terrain).
    auto plane = shape(plane_desc(Vec3{0, 1, 0}, 0.0f));
    add_body(BodyType::Static, w::WorldPosition{250, 0, 250}, plane,
             Vec3{600, 1, 600}, material(0.6f, 0.6f));
    auto capsule = shape(capsule_desc(0.4f, 0.5f));
    BodyDesc desc;
    desc.id = actor;
    desc.type = BodyType::Kinematic;
    desc.character = true;
    desc.position = w::WorldPosition{250.0, spawn_y, 250.0};
    desc.shape = capsule;
    desc.collider_half_extents = Vec3{0.4f, 0.9f, 0.4f};
    REQUIRE(physics->register_body(desc).ok());
    REQUIRE(physics->attach_character(actor, CharacterConfig{}).ok());
    REQUIRE(service->bind_actor_center(actor, 1).ok());
    drive(procedural_terrain ? 15 : 5);
  }

  // Independent terrain reference: bilinear height from the
  // resident chunk content grid (0 when the chunk carries no
  // height data). Deliberately not the physics HeightField
  // query path.
  double grid_height(double x, double z) {
    const w::ChunkCoord coord = w::chunk_of(w::WorldPosition{x, 0.0, z});
    auto content = partition->chunk_content(coord);
    if (!content.has_value() || content->height_grid.empty()) return 0.0;
    const w::WorldPosition origin = w::chunk_origin(coord);
    const double cell =
        w::kChunkSizeMeters / static_cast<double>(w::kHeightGridSize - 1);
    const double gx = (x - origin.x) / cell;
    const double gz = (z - origin.z) / cell;
    const int x0 = std::clamp(static_cast<int>(std::floor(gx)), 0,
                              w::kHeightGridSize - 2);
    const int z0 = std::clamp(static_cast<int>(std::floor(gz)), 0,
                              w::kHeightGridSize - 2);
    const double fx = std::clamp(gx - x0, 0.0, 1.0);
    const double fz = std::clamp(gz - z0, 0.0, 1.0);
    auto h = [&](int ix, int iz) {
      return static_cast<double>(
          content->height_grid[static_cast<std::size_t>(iz * w::kHeightGridSize + ix)]);
    };
    return (h(x0, z0) * (1 - fx) + h(x0 + 1, z0) * fx) * (1 - fz) +
           (h(x0, z0 + 1) * (1 - fx) + h(x0 + 1, z0 + 1) * fx) * fz;
  }

  ShapeHandle shape(const ShapeDesc& desc) {
    auto handle = physics->request_shape(desc);
    REQUIRE(handle.ok());
    REQUIRE(physics->wait_shape_ready(handle.value(), 5.0).ok());
    return handle.value();
  }
  BodyId add_body(BodyType type, w::WorldPosition position, ShapeHandle shape,
                  Vec3 half, PhysicsMaterial mat = PhysicsMaterial{},
                  Quat orientation = Quat{}, Vec3 velocity = Vec3{}) {
    BodyDesc desc;
    desc.id = BodyId{44, next_counter++};
    desc.type = type;
    desc.position = position;
    desc.orientation = orientation;
    desc.shape = shape;
    desc.material = mat;
    desc.collider_half_extents = half;
    desc.linear_velocity = velocity;
    REQUIRE(physics->register_body(desc).ok());
    return desc.id;
  }
  void mark_ready() {
    for (w::ChunkCoord coord : physics->active_regions()) {
      auto state = physics->region_state(coord);
      if (state && state.value() == RegionState::StaticPending) {
        (void)physics->mark_region_static_ready(coord);
      }
    }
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
      mark_ready();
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
                                         int max_rounds = 600) {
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
    return w::TeleportStatus{};
  }
  w::TeleportRequest make_request(w::WorldPosition destination) {
    w::TeleportRequest request;
    request.actor = actor;
    request.destination = destination;
    request.timeout_seconds = 60.0;
    request.source = "e006-test";
    return request;
  }
  w::TeleportStatus teleport(w::WorldPosition destination,
                             w::LandingPolicyKind landing_policy =
                                 w::LandingPolicyKind::RejectIfUnsafe,
                             w::VelocityPolicyKind velocity_policy =
                                 w::VelocityPolicyKind::ClearVelocity,
                             Vec3 set_velocity = Vec3{},
                             Quat orientation = Quat{}) {
    w::TeleportRequest request = make_request(destination);
    request.landing_policy = landing_policy;
    request.velocity_policy = velocity_policy;
    request.set_velocity = set_velocity;
    request.target_orientation = orientation;
    auto handle = service->request(request);
    INFO("request: " << (handle.ok() ? "ok" : handle.error().message));
    REQUIRE(handle.ok());
    return drive_until_terminal(handle.value());
  }
  BodyState state(BodyId id) {
    auto s = physics->body_state(id);
    REQUIRE(s.ok());
    return s.value();
  }
  CharacterState cstate() {
    auto s = physics->character_state(actor);
    REQUIRE(s.ok());
    return s.value();
  }
  void input(Vec3 wish, bool jump = false) {
    CharacterInput in;
    in.wish_velocity = wish;
    in.jump_requested = jump;
    REQUIRE(physics->set_character_input(actor, in).ok());
  }

 private:
  std::unique_ptr<w::IChunkContentSource> source_;
};

}  // namespace

// --- E6-G1: character-shape landing grades -----------------------------------

TEST_CASE("E6-G1 flat landing is PhysicsValidated and the character stands",
          "[teleport][body]") {
  CharServiceFixture f;
  const auto status = f.teleport(w::WorldPosition{260.0, kTouchY, 250.0});
  CHECK(status.state == w::TeleportState::Completed);
  CHECK(status.landing_grade == w::LandingGrade::PhysicsValidated);
  f.drive(5);
  CHECK(f.cstate().grounded);
  CHECK(approx(f.state(f.actor).position.x, 260.0, 0.02));
  CHECK(approx(f.state(f.actor).position.y, kRestY, 0.02));
  CHECK(f.cstate().teleports_total == 1);
  const auto events = f.physics->drain_character_events();
  const auto* teleported = find_char_event(events, CharacterEventKind::Teleported);
  REQUIRE(teleported != nullptr);
  CHECK(teleported->teleport_policy ==
        static_cast<int>(TeleportVelocityPolicy::Reset));
  CHECK(approx(teleported->point.x, 260.0, 1e-9));
}

// Merge integration (E-006 x WF-M5-007 P1): the character
// teleports onto terrain derived from chunk height grids by
// sync_regions. Landing validation judges the real HeightField
// body (ground-point -> body-origin pose conversion included),
// the character-aware support strategy applies, and the
// character stands on the terrain body at the grid height.
TEST_CASE("E6-G1 derived-terrain landing is PhysicsValidated and stands",
          "[teleport][body][region]") {
  CharServiceFixture f(600.0, /*procedural_terrain=*/true);
  // Pick a standable destination from the grid reference: the
  // flattest sampled point near the spawn (procedural slopes
  // above the character max slope are legitimately rejected;
  // analytic slope rejection is covered by the G1 slope cases).
  double dest_x = 260.0, dest_z = 250.0, best_slope = 1e30;
  for (double x = 160.0; x <= 340.0; x += 10.0) {
    for (double z = 160.0; z <= 340.0; z += 10.0) {
      const double gx = (f.grid_height(x + 2.0, z) - f.grid_height(x - 2.0, z)) / 4.0;
      const double gz = (f.grid_height(x, z + 2.0) - f.grid_height(x, z - 2.0)) / 4.0;
      const double slope = std::sqrt(gx * gx + gz * gz);
      if (slope < best_slope) {
        best_slope = slope;
        dest_x = x;
        dest_z = z;
      }
    }
  }
  REQUIRE(best_slope < std::tan(40.0 * kPi / 180.0));
  const w::ChunkCoord coord = w::chunk_of(w::WorldPosition{dest_x, 0.0, dest_z});
  auto info = f.physics->region_info(coord);
  REQUIRE(info.ok());
  REQUIRE(info.value().terrain_registered);
  const double dest_ground = f.grid_height(dest_x, dest_z);
  // FindSafeLanding: the provider resolves the exact resting Y
  // on the triangulated HeightField surface (the bilinear grid
  // reference only approximates it).
  w::TeleportRequest request = f.make_request(
      w::WorldPosition{dest_x, dest_ground + kTouchY, dest_z});
  request.landing_policy = w::LandingPolicyKind::FindSafeLanding;
  request.landing_search_radius_m = 4.0;
  auto handle = f.service->request(request);
  REQUIRE(handle.ok());
  const auto status = f.drive_until_terminal(handle.value());
  INFO("teleport detail: " << status.detail);
  CHECK(status.state == w::TeleportState::Completed);
  CHECK(status.landing_grade == w::LandingGrade::PhysicsValidated);
  f.drive(10);
  const CharacterState cs = f.cstate();
  CHECK(cs.grounded);
  const BodyState body = f.state(f.actor);
  const w::ChunkCoord landed_coord = w::chunk_of(body.position);
  CHECK(cs.ground_body ==
        terrain_body_id(landed_coord, kDefaultTerrainBodyIdSalt));
  // Capsule bottom rests on the terrain surface: center height
  // within footprint/slope tolerance of the independent grid
  // reference (support point may sit off-center on a slope).
  CHECK(std::abs((body.position.y - kTouchY) -
                 f.grid_height(body.position.x, body.position.z)) < 0.25);
  CHECK(cs.teleports_total == 1);
}

TEST_CASE("E6-G1 occupied landing is rejected with zero character side effects",
          "[teleport][body]") {
  CharServiceFixture f;
  auto block_shape = f.shape(box_desc(Vec3{1.0f, 1.0f, 1.0f}));
  f.add_body(BodyType::Static, w::WorldPosition{260.0, 1.0, 250.0},
             block_shape, Vec3{1.0f, 1.0f, 1.0f});
  f.drive(5);
  const BodyState before = f.state(f.actor);
  const CharacterState cbefore = f.cstate();
  const auto status = f.teleport(w::WorldPosition{260.0, kTouchY, 250.0});
  CHECK(status.state == w::TeleportState::Failed);
  CHECK(status.reason == w::TeleportFailReason::LandingRejected);
  const BodyState after = f.state(f.actor);
  // Zero teleport side effects: the character only lived
  // through ordinary settle steps during the rejected request
  // (sub-micron float settle), never moved by the teleport.
  CHECK(after.position.x == before.position.x);
  CHECK(approx(after.position.y, before.position.y, 1e-4));
  CHECK(after.position.z == before.position.z);
  CHECK(f.cstate().teleports_total == cbefore.teleports_total);
  CHECK(f.cstate().landings == cbefore.landings);
  CHECK(vec_exact(f.cstate().velocity, cbefore.velocity));
  CHECK(!has_char_event(f.physics->drain_character_events(),
                        CharacterEventKind::Teleported));
}

TEST_CASE("E6-G1 character support strategy grants 45-degree slope landings "
          "that rigid actors do not get",
          "[teleport][body]") {
  PhysFixture b;
  b.add_slope(45.0, material(1.2f, 1.0f));
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero = b.add_capsule_character(w::WorldPosition{248, 2.0, 250});
  auto rigid_shape = b.shape(capsule_desc(0.4f, 0.5f));
  const BodyId rigid = b.add(BodyType::Dynamic, w::WorldPosition{240, 3.0, 250},
                             rigid_shape, Vec3{0.4f, 0.9f, 0.4f});
  b.steps(5);

  const w::WorldPosition landing{250.0, slope_touch_y(45.0, 250.0), 250.0};
  PhysicsLandingProvider provider(*b.world, nullptr);
  w::TeleportRequest request;
  request.actor = hero;
  request.destination = landing;
  const auto char_assessment = provider.assess(request, landing);
  CHECK(char_assessment.grade == w::LandingGrade::PhysicsValidated);
  REQUIRE(provider.last_validation().has_value());
  CHECK(approx(provider.last_validation()->support_threshold_up_dot,
               std::cos(50.0 * kPi / 180.0), 1e-9));
  CHECK(provider.last_validation()->outcome ==
        LandingValidationOutcome::Validated);

  request.actor = rigid;
  const auto rigid_assessment = provider.assess(request, landing);
  CHECK(rigid_assessment.grade == w::LandingGrade::Unknown);
  REQUIRE(provider.last_validation().has_value());
  CHECK(approx(provider.last_validation()->support_threshold_up_dot, 0.8, 1e-9));
  CHECK(provider.last_validation()->outcome ==
        LandingValidationOutcome::Unsupported);

  // The character actually stands on the 45-degree slope
  // (tan45 = 1 <= mu_static 1.2): bounded settle creep only
  // (< 2 cm over 2 s; analytic sliding would be meters).
  b.teleport(hero, landing);
  b.steps(5);
  CHECK(b.cstate(hero).grounded);
  CHECK(approx(b.cstate(hero).ground_slope_degrees, 45.0, 1.0));
  const double x0 = b.state(hero).position.x;
  b.steps(120);
  CHECK(std::abs(b.state(hero).position.x - x0) < 0.02);
  CHECK(b.cstate(hero).grounded);
  // Standing still: locomotion momentum is zero (own velocity
  // carries only the -normal stick component, which teleport
  // policies must not treat as momentum).
  CHECK(vec_near(b.cstate(hero).teleport_momentum_velocity, Vec3{}, 0.05f));
  CHECK(vec_near(b.cstate(hero).actual_velocity, Vec3{}, 0.05f));
}

TEST_CASE("E6-G1 steep slope landing is refused, searched, or slid under "
          "CallerAcceptsRisk",
          "[teleport][body]") {
  // RejectIfUnsafe on a 60-degree slope (character max 50).
  {
    CharServiceFixture f;
    auto plane = f.shape(plane_desc(
        Vec3{static_cast<float>(-std::sin(60.0 * kPi / 180.0)),
             static_cast<float>(std::cos(60.0 * kPi / 180.0)), 0.0f},
        0.0f));
    // Slope plane through (250,0,250) would bury the spawn; use a
    // slope patch away from spawn instead: rotated box ramp.
    (void)plane;
    auto ramp_shape = f.shape(box_desc(Vec3{6.0f, 0.5f, 6.0f}));
    const Quat ramp_orientation = Quat::from_axis_angle(
        Vec3{0.0f, 0.0f, 1.0f}, static_cast<float>(-60.0 * kPi / 180.0));
    // Declared bounds must cover the rotated shape's world
    // AABB: |R| * half = (6cos60 + 0.5sin60, 6sin60 + 0.5cos60, 6).
    const Vec3 ramp_aabb_half{
        static_cast<float>(6.0 * 0.5 + 0.5 * (std::sqrt(3.0) / 2.0)),
        static_cast<float>(6.0 * (std::sqrt(3.0) / 2.0) + 0.5 * 0.5), 6.0f};
    f.add_body(BodyType::Static, w::WorldPosition{270.0, 1.75, 250.0},
               ramp_shape, ramp_aabb_half, material(0.6f, 0.3f),
               ramp_orientation);
    f.drive(5);
    // Ramp top center: center + R*(0,0.5,0) = (270.433, 2.0, 250),
    // normal (sin60, cos60). Capsule touching pose: segment-to-
    // plane distance = radius 0.4 => center = top + 0.65*n
    // (0.4 + 0.5*cos60) = (270.996, 2.325, 250).
    const w::WorldPosition dest{270.996, 2.325, 250.0};
    const auto rejected = f.teleport(dest);
    CHECK(rejected.state == w::TeleportState::Failed);
    CHECK(rejected.reason == w::TeleportFailReason::LandingRejected);

    // FindSafeLanding walks off the ramp onto flat ground.
    w::TeleportRequest search = f.make_request(dest);
    search.landing_policy = w::LandingPolicyKind::FindSafeLanding;
    search.landing_search_radius_m = 8.0;
    auto handle = f.service->request(search);
    REQUIRE(handle.ok());
    const auto found = f.drive_until_terminal(handle.value());
    CHECK(found.state == w::TeleportState::Completed);
    CHECK(found.landing_grade == w::LandingGrade::PhysicsValidated);
    f.drive(5);
    CHECK(f.cstate().grounded);
    CHECK(approx(f.state(f.actor).position.y, kRestY, 0.03));
    CHECK(f.cstate().ground_slope_degrees < 1.0);
    CHECK(f.state(f.actor).position.x > dest.x);  // walked off the ramp
  }
  // CallerAcceptsRisk onto the steep slope: slides at the
  // analytic acceleration g(sin - mu_d cos).
  {
    PhysFixture b;
    b.add_slope(60.0, material(0.6f, 0.3f));
    b.activate_around(w::WorldPosition{250, 0, 250});
    const BodyId hero = b.add_capsule_character(w::WorldPosition{246, 4.0, 250});
    b.steps(5);
    const w::WorldPosition landing{250.0, slope_touch_y(60.0, 250.0), 250.0};
    const auto validation = validate_landing(
        *b.world, hero, landing, Quat{},
        character_aware_landing_config(*b.world, hero, {}));
    CHECK(validation.outcome == LandingValidationOutcome::Unsupported);
    b.teleport(hero, landing);
    b.steps(3);
    CHECK(b.cstate(hero).slope_contact);
    CHECK(!b.cstate(hero).grounded);
    const double t60 = 60.0 * kPi / 180.0;
    const double analytic_a = kG * (std::sin(t60) - 0.3 * std::cos(t60));
    b.steps(30);  // 0.5 s of sliding from rest
    const Vec3 v = b.cstate(hero).actual_velocity;
    // Downhill direction for normal (-sin, cos) is (-cos, -sin).
    const double downhill_speed = -(v.x * std::cos(t60) + v.y * std::sin(t60));
    CHECK(approx(downhill_speed, analytic_a * 0.5,
                 analytic_a * 0.5 * 0.15 + 0.2));
    CHECK(b.state(hero).position.x < 250.0);  // downhill is -x
  }
}

TEST_CASE("E6-G1 box character landing uses the true rotated shape",
          "[teleport][body]") {
  PhysFixture b;
  b.add_ground();
  auto wall_shape = b.shape(box_desc(Vec3{0.25f, 2.0f, 2.0f}));
  b.add(BodyType::Static, w::WorldPosition{260.75, 2.0, 250}, wall_shape,
        Vec3{0.25f, 2.0f, 2.0f});
  b.activate_around(w::WorldPosition{250, 0, 250});
  auto box_shape = b.shape(box_desc(Vec3{0.4f, 0.9f, 0.4f}));
  const BodyId hero =
      b.add_character(w::WorldPosition{250, kRestY, 250}, box_shape,
                      Vec3{0.4f, 0.9f, 0.4f});
  b.steps(5);
  // Wall inner face at x = 260.5. Axis-aligned box half extent
  // 0.4 clears it; yawed 45 degrees the corner reaches 0.566
  // and penetrates. Same destination, shape-true verdicts.
  const w::WorldPosition dest{260.0, kTouchY, 250.0};
  const auto aligned = validate_landing(
      *b.world, hero, dest, Quat{},
      character_aware_landing_config(*b.world, hero, {}));
  CHECK(aligned.outcome == LandingValidationOutcome::Validated);
  const Quat yaw45 = Quat::from_axis_angle(Vec3{0.0f, 1.0f, 0.0f},
                                           static_cast<float>(kPi / 4));
  const auto yawed = validate_landing(
      *b.world, hero, dest, yaw45,
      character_aware_landing_config(*b.world, hero, {}));
  CHECK(yawed.outcome == LandingValidationOutcome::Blocked);
}

// --- E6-G2: post-teleport state rebuild ---------------------------------------

TEST_CASE("E6-G2 ground arrival lands in the commit step with arrival impact",
          "[teleport][body]") {
  CharServiceFixture f;
  // Walk, then ClearVelocity teleport to flat ground: grounded
  // in the commit step, impact ~ one gravity step (no fall).
  f.input(Vec3{3.0f, 0.0f, 0.0f});
  f.drive(60);
  REQUIRE(f.cstate().velocity.x > 2.0);
  (void)f.physics->drain_character_events();  // drop spawn-settle events
  const auto status = f.teleport(w::WorldPosition{260.0, kTouchY, 250.0});
  REQUIRE(status.state == w::TeleportState::Completed);
  const auto events = f.physics->drain_character_events();
  const auto* teleported = find_char_event(events, CharacterEventKind::Teleported);
  const auto* landed = find_char_event(events, CharacterEventKind::Landed);
  REQUIRE(teleported != nullptr);
  REQUIRE(landed != nullptr);
  CHECK(landed->step_index == teleported->step_index);
  CHECK(landed->impact_speed_mps < 0.5);
  CHECK(f.cstate().grounded);
  CHECK(f.cstate().last_teleport_step == teleported->step_index);
  CHECK(!has_char_event(events, CharacterEventKind::LeftGround));
}

TEST_CASE("E6-G2 mid-air arrival falls ballistically and lands with analytic "
          "impact",
          "[teleport][body]") {
  CharServiceFixture f;
  (void)f.physics->drain_character_events();  // drop spawn-settle events
  // Capsule bottom 5.0 m above ground at commit.
  const auto status = f.teleport(
      w::WorldPosition{260.0, kTouchY + 5.0, 250.0},
      w::LandingPolicyKind::CallerAcceptsRisk);
  REQUIRE(status.state == w::TeleportState::Completed);
  CHECK(status.landing_grade == w::LandingGrade::CallerAcceptedRisk);
  std::uint64_t teleport_step = 0;
  std::uint64_t landed_step = 0;
  double impact = 0.0;
  for (int round = 0; round < 300 && landed_step == 0; ++round) {
    f.drive(1);
    for (const auto& e : f.physics->drain_character_events()) {
      if (e.kind == CharacterEventKind::Teleported) teleport_step = e.step_index;
      if (e.kind == CharacterEventKind::Landed) {
        landed_step = e.step_index;
        impact = e.impact_speed_mps;
      }
    }
    if (teleport_step != 0 && landed_step == 0) {
      CHECK(!f.cstate().grounded);
    }
  }
  REQUIRE(teleport_step != 0);
  REQUIRE(landed_step != 0);
  const double analytic_airtime = std::sqrt(2.0 * 5.0 / kG);
  const double measured_airtime =
      static_cast<double>(landed_step - teleport_step) * kDt;
  CHECK(approx(measured_airtime, analytic_airtime, 3.0 * kDt));
  const double analytic_impact = std::sqrt(2.0 * kG * 5.0);
  CHECK(approx(impact, analytic_impact, analytic_impact * 0.10));
  CHECK(f.cstate().grounded);
  CHECK(approx(f.state(f.actor).position.y, kRestY, 0.02));
}

TEST_CASE("E6-G2 shallow overlap depenetrates, deep embed sticks, teleport "
          "recovers",
          "[teleport][body]") {
  PhysFixture b;
  b.add_ground();
  auto wall_shape = b.shape(box_desc(Vec3{0.25f, 2.0f, 2.0f}));
  b.add(BodyType::Static, w::WorldPosition{259.5, 2.0, 250}, wall_shape,
        Vec3{0.25f, 2.0f, 2.0f});
  b.add(BodyType::Static, w::WorldPosition{260.5, 2.0, 250}, wall_shape,
        Vec3{0.25f, 2.0f, 2.0f});
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero = b.add_capsule_character(w::WorldPosition{250, kRestY, 250});
  b.steps(10);

  // Shallow: 5 cm into the ground -> resolved to rest, grounded.
  b.teleport(hero, w::WorldPosition{255.0, kTouchY - 0.05, 250.0});
  b.steps(3);
  CHECK(!b.cstate(hero).stuck);
  CHECK(b.cstate(hero).grounded);
  CHECK(approx(b.state(hero).position.y, kRestY, 0.02));
  CHECK(b.cstate(hero).depenetration_failures == 0);

  // Deep embed in the 0.5 m slot -> named stuck, position held.
  b.teleport(hero, w::WorldPosition{260.0, kRestY, 250.0});
  b.steps(5);
  CHECK(b.cstate(hero).stuck);
  CHECK(b.cstate(hero).depenetration_failures > 0);
  CHECK(approx(b.state(hero).position.x, 260.0, 1e-9));
  const auto events = b.drain();
  CHECK(has_char_event(events, CharacterEventKind::Teleported));
  CHECK(has_char_event(events, CharacterEventKind::DepenetrationFailed));

  // Teleport out: stuck clears, character walks again.
  b.teleport(hero, w::WorldPosition{250.0, kTouchY, 250.0});
  b.steps(3);
  CHECK(!b.cstate(hero).stuck);
  CHECK(b.cstate(hero).grounded);
  b.input(hero, Vec3{3.0f, 0.0f, 0.0f});
  b.steps(60);
  CHECK(b.state(hero).position.x > 251.0);
}

TEST_CASE("E6-G2 validated landing leaves no first-step penetration",
          "[teleport][body]") {
  PhysFixture b;
  b.add_ground();
  auto crate_shape = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId crate = b.add(BodyType::Static, w::WorldPosition{260, 0.5, 250},
                             crate_shape, Vec3{0.5f, 0.5f, 0.5f});
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero = b.add_capsule_character(w::WorldPosition{250, kRestY, 250});
  b.steps(10);
  // Land on the crate top (resting center = 1.0 + 0.90).
  const w::WorldPosition dest{260.0, 1.0 + kTouchY, 250.0};
  const auto validation = validate_landing(
      *b.world, hero, dest, Quat{},
      character_aware_landing_config(*b.world, hero, {}));
  REQUIRE(validation.outcome == LandingValidationOutcome::Validated);
  b.teleport(hero, dest);
  b.steps(1);
  const CharacterState state = b.cstate(hero);
  CHECK(state.grounded);
  CHECK(state.ground_body == crate);
  CHECK(state.depenetration_failures == 0);
  CHECK(!state.stuck);
  // Rest height = crate top + capsule rest offset (no sink-in
  // beyond the skin band).
  CHECK(approx(b.state(hero).position.y, 1.0 + kRestY, 0.02));
}

// --- E6-G3: velocity semantics -------------------------------------------------

TEST_CASE("E6-G3 four policies audit against the applied own velocity",
          "[teleport][body]") {
  CharServiceFixture f;
  f.input(Vec3{3.0f, 0.0f, 0.0f});
  f.drive(60);
  REQUIRE(f.cstate().velocity.x > 2.0);
  // Policies act on teleport momentum (own velocity minus the
  // grounded stick component): walking east, momentum is the
  // tangential locomotion velocity with zero normal part.
  const Vec3 own_before = f.cstate().teleport_momentum_velocity;
  CHECK(std::abs(own_before.y) < 1e-6f);

  // Preserve: audit == applied own velocity, exactly.
  const auto preserve = f.teleport(
      w::WorldPosition{260.0, kTouchY, 250.0},
      w::LandingPolicyKind::RejectIfUnsafe,
      w::VelocityPolicyKind::PreserveWorldVelocity);
  REQUIRE(preserve.state == w::TeleportState::Completed);
  REQUIRE(preserve.applied_velocity.has_value());
  CHECK(vec_exact(preserve.applied_velocity.value(), own_before));
  CHECK(vec_exact(f.cstate().last_teleport_applied_velocity, own_before));
  CHECK(f.cstate().last_teleport_policy ==
        static_cast<int>(TeleportVelocityPolicy::Preserve));

  // Clear: applied zero.
  const auto clear = f.teleport(w::WorldPosition{250.0, kTouchY, 250.0});
  REQUIRE(clear.state == w::TeleportState::Completed);
  REQUIRE(clear.applied_velocity.has_value());
  CHECK(vec_exact(clear.applied_velocity.value(), Vec3{}));
  CHECK(vec_exact(f.cstate().last_teleport_applied_velocity, Vec3{}));

  // Set: applied == set value; own velocity after the commit
  // phase differs only by one friction step.
  f.input(Vec3{});
  f.drive(30);
  const Vec3 set_value{0.0f, 0.0f, 2.5f};
  const auto set = f.teleport(
      w::WorldPosition{255.0, kTouchY, 250.0},
      w::LandingPolicyKind::RejectIfUnsafe, w::VelocityPolicyKind::SetVelocity,
      set_value);
  REQUIRE(set.state == w::TeleportState::Completed);
  REQUIRE(set.applied_velocity.has_value());
  CHECK(vec_exact(set.applied_velocity.value(), set_value));
  CHECK(vec_exact(f.cstate().last_teleport_applied_velocity, set_value));
  CHECK(approx(f.cstate().velocity.z, 2.5 - 0.6 * kG * kDt, 0.05));

  // Transform: +90-degree yaw rotates own velocity; audit and
  // applied agree with the independent Rodrigues reference.
  f.input(Vec3{0.0f, 0.0f, 3.0f});
  f.drive(90);
  const Vec3 own_pre_transform = f.cstate().teleport_momentum_velocity;
  REQUIRE(own_pre_transform.z > 2.0);
  const Quat yaw90 = Quat::from_axis_angle(Vec3{0.0f, 1.0f, 0.0f},
                                          static_cast<float>(kPi / 2));
  const auto transform = f.teleport(
      w::WorldPosition{250.0, kTouchY, 250.0},
      w::LandingPolicyKind::RejectIfUnsafe,
      w::VelocityPolicyKind::TransformVelocity, Vec3{}, yaw90);
  REQUIRE(transform.state == w::TeleportState::Completed);
  REQUIRE(transform.applied_velocity.has_value());
  const Vec3 expected = ref_rotate(yaw90, own_pre_transform);
  CHECK(vec_near(transform.applied_velocity.value(), expected, 1e-3f));
  CHECK(vec_near(f.cstate().last_teleport_applied_velocity, expected, 1e-3f));
}

TEST_CASE("E6-G3 platform Preserve does not retain platform velocity on static "
          "ground",
          "[teleport][body]") {
  CharServiceFixture f;
  auto platform_shape = f.shape(box_desc(Vec3{2.0f, 0.25f, 2.0f}));
  const BodyId platform = f.add_body(BodyType::Kinematic,
                                     w::WorldPosition{250, 0.25, 250},
                                     platform_shape, Vec3{2.0f, 0.25f, 2.0f});
  REQUIRE(f.physics->set_body_velocity(platform, Vec3{1.5f, 0.0f, 0.0f}, Vec3{})
              .ok());
  f.drive(120);
  REQUIRE(f.cstate().grounded);
  REQUIRE(f.cstate().ground_body == platform);
  // Desc velocity carries the platform speed; own velocity ~0.
  CHECK(f.state(f.actor).linear_velocity.x > 1.0);
  CHECK(horiz_speed(f.cstate().velocity) < 0.05);
  const auto status = f.teleport(
      w::WorldPosition{270.0, kTouchY, 250.0},
      w::LandingPolicyKind::RejectIfUnsafe,
      w::VelocityPolicyKind::PreserveWorldVelocity);
  REQUIRE(status.state == w::TeleportState::Completed);
  REQUIRE(status.applied_velocity.has_value());
  // Audit resolves against own velocity (not desc/carry).
  CHECK(std::abs(status.applied_velocity->x) < 0.05);
  f.drive(120);
  CHECK(f.cstate().grounded);
  CHECK(std::abs(f.state(f.actor).position.x - 270.0) < 0.05);
}

TEST_CASE("E6-G3 Set vertical velocity launches ballistically",
          "[teleport][body]") {
  CharServiceFixture f;
  (void)f.physics->drain_character_events();  // drop spawn-settle events
  const auto status = f.teleport(
      w::WorldPosition{260.0, kTouchY, 250.0},
      w::LandingPolicyKind::RejectIfUnsafe, w::VelocityPolicyKind::SetVelocity,
      Vec3{0.0f, 6.0f, 0.0f});
  REQUIRE(status.state == w::TeleportState::Completed);
  double apex = 0.0;
  std::uint64_t teleport_step = 0;
  std::uint64_t landed_step = 0;
  for (int round = 0; round < 300 && landed_step == 0; ++round) {
    f.drive(1);
    apex = std::max(apex, f.state(f.actor).position.y);
    for (const auto& e : f.physics->drain_character_events()) {
      if (e.kind == CharacterEventKind::Teleported) teleport_step = e.step_index;
      if (e.kind == CharacterEventKind::Landed) landed_step = e.step_index;
    }
  }
  REQUIRE(teleport_step != 0);
  REQUIRE(landed_step != 0);
  const double analytic_apex = kRestY + 36.0 / (2.0 * kG);
  CHECK(approx(apex, analytic_apex, analytic_apex * 0.05));
  const double analytic_airtime = 2.0 * 6.0 / kG;
  const double measured_airtime =
      static_cast<double>(landed_step - teleport_step) * kDt;
  CHECK(approx(measured_airtime, analytic_airtime, 3.0 * kDt));
}

TEST_CASE("E6-G3 jump edge survives teleport and is consumed by the re-probe",
          "[teleport][body]") {
  // Grounded landing: queued jump fires at the destination.
  {
    PhysFixture b;
    b.add_ground();
    b.activate_around(w::WorldPosition{250, 0, 250});
    const BodyId hero = b.add_capsule_character(w::WorldPosition{250, kRestY, 250});
    b.steps(10);
    b.teleport(hero, w::WorldPosition{260.0, kTouchY, 250.0});
    b.input(hero, Vec3{}, true);
    b.steps(1);
    CHECK(!b.cstate(hero).grounded);
    CHECK(b.cstate(hero).velocity.y > 4.0);
    CHECK(b.cstate(hero).jump_requests_ignored == 0);
    b.steps(80);
    CHECK(b.cstate(hero).grounded);
    CHECK(b.cstate(hero).landings >= 1);
  }
  // Airborne landing: queued jump is consumed and counted.
  {
    PhysFixture b;
    b.add_ground();
    b.activate_around(w::WorldPosition{250, 0, 250});
    const BodyId hero = b.add_capsule_character(w::WorldPosition{250, kRestY, 250});
    b.steps(10);
    b.teleport(hero, w::WorldPosition{260.0, kTouchY + 5.0, 250.0});
    b.input(hero, Vec3{}, true);
    b.steps(1);
    CHECK(!b.cstate(hero).grounded);
    CHECK(b.cstate(hero).jump_requests_ignored == 1);
    CHECK(b.cstate(hero).velocity.y < 0.0);
  }
}

// --- E6-G4: dynamic scenes ------------------------------------------------------

TEST_CASE("E6-G4 landing on a sleeping stack stays stable",
          "[teleport][body]") {
  PhysFixture b;
  b.add_ground();
  auto crate_shape = b.shape(box_desc(Vec3{0.4f, 0.4f, 0.4f}));
  std::vector<BodyId> stack;
  for (int i = 0; i < 3; ++i) {
    stack.push_back(b.add(BodyType::Dynamic,
                          w::WorldPosition{260.0, 0.4 + 0.8 * i, 250},
                          crate_shape, Vec3{0.4f, 0.4f, 0.4f},
                          material(0.5f, 0.5f, 0.0f, 50.0f)));
  }
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero = b.add_capsule_character(w::WorldPosition{250, kRestY, 250});
  bool all_sleeping = false;
  for (int i = 0; i < 900 && !all_sleeping; ++i) {
    b.steps(1);
    all_sleeping = std::all_of(stack.begin(), stack.end(), [&](BodyId id) {
      return b.state(id).sleeping;
    });
  }
  REQUIRE(all_sleeping);
  std::vector<w::WorldPosition> before;
  for (BodyId id : stack) before.push_back(b.state(id).position);
  const std::uint64_t wakes_before = b.world->stats().solver_wakes;

  b.teleport(hero, w::WorldPosition{260.0, 2.4 + kTouchY, 250.0});
  b.steps(180);
  const CharacterState state = b.cstate(hero);
  CHECK(state.grounded);
  CHECK(state.ground_body == stack.back());
  CHECK(state.depenetration_failures == 0);
  for (std::size_t i = 0; i < stack.size(); ++i) {
    const BodyState crate = b.state(stack[i]);
    CHECK(std::abs(crate.position.x - before[i].x) < 0.01);
    CHECK(std::abs(crate.position.y - before[i].y) < 0.01);
    CHECK(std::abs(crate.position.z - before[i].z) < 0.01);
  }
  // Character height stable over the last second.
  const double y0 = b.state(hero).position.y;
  b.steps(60);
  CHECK(std::abs(b.state(hero).position.y - y0) < 0.002);
  INFO("solver wakes during stack landing: "
       << (b.world->stats().solver_wakes - wakes_before));
}

TEST_CASE("E6-G4 preserved fall onto a stack wakes it formally and settles",
          "[teleport][body]") {
  PhysFixture b;
  b.add_ground();
  auto crate_shape = b.shape(box_desc(Vec3{0.4f, 0.4f, 0.4f}));
  std::vector<BodyId> stack;
  for (int i = 0; i < 3; ++i) {
    stack.push_back(b.add(BodyType::Dynamic,
                          w::WorldPosition{260.0, 0.4 + 0.8 * i, 250},
                          crate_shape, Vec3{0.4f, 0.4f, 0.4f},
                          material(0.5f, 0.5f, 0.0f, 50.0f)));
  }
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero = b.add_capsule_character(w::WorldPosition{240, kRestY, 250});
  bool all_sleeping = false;
  for (int i = 0; i < 900 && !all_sleeping; ++i) {
    b.steps(1);
    all_sleeping = std::all_of(stack.begin(), stack.end(), [&](BodyId id) {
      return b.state(id).sleeping;
    });
  }
  REQUIRE(all_sleeping);
  // Drop the character above the stack for 0.5 s (vy ~ -4.9),
  // then teleport Preserve onto the stack top.
  b.teleport(hero, w::WorldPosition{260.0, 8.0, 250.0});
  b.steps(30);
  const double fall_vy = std::abs(b.cstate(hero).velocity.y);
  REQUIRE(fall_vy > 3.0);
  const std::uint64_t wakes_before = b.world->stats().solver_wakes;
  b.teleport(hero, w::WorldPosition{260.0, 2.4 + kTouchY, 250.0},
             TeleportVelocityPolicy::Preserve);
  b.steps(3);
  const CharacterState landed = b.cstate(hero);
  CHECK(landed.grounded);
  CHECK(approx(landed.last_landing_impact_mps, fall_vy, fall_vy * 0.15));
  // The stack woke through the formal solver channel.
  bool any_awake = std::any_of(stack.begin(), stack.end(), [&](BodyId id) {
    return !b.state(id).sleeping;
  });
  CHECK((any_awake || b.world->stats().solver_wakes > wakes_before));
  b.steps(240);
  CHECK(b.cstate(hero).grounded);
  CHECK(b.cstate(hero).ground_body == stack.back());
  const double y0 = b.state(stack.back()).position.y;
  b.steps(60);
  CHECK(std::abs(b.state(stack.back()).position.y - y0) < 0.005);
  CHECK(b.cstate(hero).grounded);
}

TEST_CASE("E6-G4 teleport then push immediately; wall-backed crate blocks",
          "[teleport][body]") {
  PhysFixture b;
  b.add_ground();
  auto crate_shape = b.shape(box_desc(Vec3{0.4f, 0.4f, 0.4f}));
  const BodyId crate = b.add(BodyType::Dynamic, w::WorldPosition{260.5, 0.4, 250},
                             crate_shape, Vec3{0.4f, 0.4f, 0.4f},
                             material(0.5f, 0.5f, 0.0f, 50.0f));
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero = b.add_capsule_character(w::WorldPosition{250, kRestY, 250});
  b.steps(10);
  b.teleport(hero, w::WorldPosition{259.0, kTouchY, 250.0});
  b.input(hero, Vec3{3.0f, 0.0f, 0.0f});
  b.steps(120);
  CHECK(b.state(crate).position.x > 261.5);
  CHECK(b.cstate(hero).pushes_total > 0);
  for (const auto& e : b.drain()) {
    if (e.kind == CharacterEventKind::Pushed) CHECK(e.impulse_ns <= 50.0 + 1e-9);
  }
}

TEST_CASE("E6-G4 character-on-character landing blocks or separates",
          "[teleport][body]") {
  PhysFixture b;
  b.add_ground();
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId a = b.add_capsule_character(w::WorldPosition{250, kRestY, 250});
  const BodyId c = b.add_capsule_character(w::WorldPosition{260, kRestY, 250});
  b.steps(10);
  // Exact validation: landing on the other character penetrates.
  const auto validation = validate_landing(
      *b.world, a, w::WorldPosition{260.0, kTouchY, 250.0}, Quat{},
      character_aware_landing_config(*b.world, a, {}));
  CHECK(validation.outcome == LandingValidationOutcome::Blocked);
  CHECK(validation.deepest_body == c);
  // Forced commit (CallerAcceptsRisk equivalent at physics
  // level): depenetration separates them to at least the sum
  // of radii; neither remains interpenetrated.
  b.teleport(a, w::WorldPosition{260.3, kTouchY, 250.0});
  b.steps(30);
  const double dx = std::abs(b.state(a).position.x - b.state(c).position.x);
  const double dz = std::abs(b.state(a).position.z - b.state(c).position.z);
  CHECK(std::sqrt(dx * dx + dz * dz) >= 0.78);
  CHECK(b.cstate(a).grounded);
  CHECK(b.cstate(c).grounded);
}

TEST_CASE("E6-G4 teleport onto a moving platform carries continuously",
          "[teleport][body]") {
  PhysFixture b;
  b.add_ground();
  auto platform_shape = b.shape(box_desc(Vec3{2.0f, 0.25f, 2.0f}));
  const BodyId platform = b.add(BodyType::Kinematic,
                                w::WorldPosition{250, 0.25, 250}, platform_shape,
                                Vec3{2.0f, 0.25f, 2.0f});
  REQUIRE(b.world->set_body_velocity(platform, Vec3{1.5f, 0.0f, 0.0f}, Vec3{})
              .ok());
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero = b.add_capsule_character(w::WorldPosition{240, kRestY, 250});
  b.steps(10);
  const double px = b.state(platform).position.x;
  b.teleport(hero, w::WorldPosition{px, 0.5 + kTouchY, 250.0});
  b.steps(5);
  REQUIRE(b.cstate(hero).grounded);
  REQUIRE(b.cstate(hero).ground_body == platform);
  const double hero_x0 = b.state(hero).position.x;
  const double plat_x0 = b.state(platform).position.x;
  b.steps(120);
  const double hero_dx = b.state(hero).position.x - hero_x0;
  const double plat_dx = b.state(platform).position.x - plat_x0;
  CHECK(plat_dx > 2.5);
  CHECK(approx(hero_dx, plat_dx, 0.05));
}

// --- E6-G5: streaming / protection interleave -----------------------------------

TEST_CASE("E6-G5 character keeps walking while the destination streams",
          "[teleport][body]") {
  CharServiceFixture f(/*home_radius_m=*/100.0);
  f.input(Vec3{6.0f, 0.0f, 0.0f});
  f.drive(10);
  const double x_before = f.state(f.actor).position.x;
  w::TeleportRequest request = f.make_request(w::WorldPosition{750.0, kTouchY, 250.0});
  request.timeout_seconds = 120.0;
  auto handle = f.service->request(request);
  REQUIRE(handle.ok());
  bool saw_waiting = false;
  double x_during_wait = x_before;
  w::TeleportStatus status;
  for (int round = 0; round < 600; ++round) {
    auto polled = f.service->poll(handle.value());
    REQUIRE(polled.ok());
    status = polled.value();
    if (status.state == w::TeleportState::WaitingForStreaming ||
        status.state == w::TeleportState::PreparingDestination) {
      saw_waiting = true;
      x_during_wait = f.state(f.actor).position.x;
    }
    if (w::is_terminal(status.state)) break;
    f.drive(1);
  }
  CHECK(saw_waiting);
  CHECK(x_during_wait > x_before);  // locomotion continued during the wait
  CHECK(status.state == w::TeleportState::Completed);
  CHECK(status.landing_grade == w::LandingGrade::PhysicsValidated);
  f.drive(5);
  CHECK(approx(f.state(f.actor).position.x, 750.0, 0.05));
  CHECK(f.cstate().grounded);
  // Cross-region: home region migrated, event emitted.
  bool migrated = false;
  for (const auto& e : f.physics->drain_events()) {
    if (e.kind == PhysicsEventKind::BodyMigrated && e.body == f.actor) {
      migrated = true;
    }
  }
  CHECK(migrated);
}

TEST_CASE("E6-G5 cancel during streaming wait leaves the character untouched",
          "[teleport][body]") {
  CharServiceFixture f(/*home_radius_m=*/100.0);
  f.input(Vec3{3.0f, 0.0f, 0.0f});
  f.drive(10);
  w::TeleportRequest request = f.make_request(w::WorldPosition{750.0, kTouchY, 250.0});
  request.timeout_seconds = 120.0;
  auto handle = f.service->request(request);
  REQUIRE(handle.ok());
  f.drive(1);
  {
    auto polled = f.service->poll(handle.value());
    REQUIRE(polled.ok());
    REQUIRE(polled.value().state == w::TeleportState::WaitingForStreaming);
  }
  const double x_at_cancel = f.state(f.actor).position.x;
  REQUIRE(f.service->cancel(handle.value()).ok());
  const auto status = f.drive_until_terminal(handle.value());
  CHECK(status.state == w::TeleportState::Cancelled);
  // Trajectory continuous: no jump, still walking east.
  CHECK(f.state(f.actor).position.x >= x_at_cancel);
  CHECK(f.state(f.actor).position.x < x_at_cancel + 5.0);
  CHECK(f.cstate().teleports_total == 0);
  CHECK(!has_char_event(f.physics->drain_character_events(),
                        CharacterEventKind::Teleported));
  CHECK(f.service->stats().protection_centers_active == 0);
  // A fresh request after cancel is accepted and completes.
  const auto second = f.teleport(w::WorldPosition{260.0, kTouchY, 250.0});
  CHECK(second.state == w::TeleportState::Completed);
}

TEST_CASE("E6-G5 repeat request is rejected while the first completes",
          "[teleport][body]") {
  CharServiceFixture f(/*home_radius_m=*/100.0);
  w::TeleportRequest request = f.make_request(w::WorldPosition{750.0, kTouchY, 250.0});
  request.timeout_seconds = 120.0;
  auto first = f.service->request(request);
  REQUIRE(first.ok());
  auto second = f.service->request(request);
  CHECK(!second.ok());
  CHECK(second.error().code == ErrorCode::AlreadyExists);
  const auto status = f.drive_until_terminal(first.value());
  CHECK(status.state == w::TeleportState::Completed);
  CHECK(f.cstate().teleports_total == 1);
}

TEST_CASE("E6-G5 source region unload defers until the character commit applies",
          "[teleport][body]") {
  CharServiceFixture f;
  // Queue a physics-level commit for the character, then make
  // the partition drop the source chunk: sync_regions must
  // defer deactivation while the commit is pending.
  TeleportCommitRequest commit;
  commit.body = f.actor;
  commit.position = w::WorldPosition{750.0, kTouchY, 250.0};
  commit.velocity_policy = TeleportVelocityPolicy::Reset;
  REQUIRE(f.physics->queue_teleport_commit(commit).ok());
  // Move the only load center far away so the source chunk
  // leaves residency; sync without stepping physics.
  w::LoadCenter far;
  far.id = 1;
  far.kind = w::LoadCenterKind::Player;
  far.position = w::WorldPosition{750.0, 0.0, 250.0};
  far.radius_m = 100.0;
  far.priority = 50;
  f.partition->upsert_load_center(far);
  f.settle();
  f.physics->sync_regions(*f.partition);
  f.mark_ready();
  // Destination-region ground (the source plane is captured
  // with its region on deactivation).
  auto dest_plane = f.shape(plane_desc(Vec3{0, 1, 0}, 0.0f));
  f.add_body(BodyType::Static, w::WorldPosition{750, 0, 250}, dest_plane,
             Vec3{600, 1, 600}, material(0.6f, 0.6f));
  // Body still registered (unload deferred) and commit pending.
  CHECK(f.physics->body_state(f.actor).ok());
  CHECK(f.physics->pending_teleport_commits() == 1);
  f.physics->step_once();
  CHECK(f.physics->pending_teleport_commits() == 0);
  CHECK(approx(f.state(f.actor).position.x, 750.0, 0.05));
  CHECK(f.cstate().teleports_total == 1);
  // Next sync may deactivate the source region; the character
  // survives in the destination region.
  f.physics->sync_regions(*f.partition);
  f.mark_ready();
  f.physics->step_once();
  f.physics->step_once();
  CHECK(f.physics->body_state(f.actor).ok());
  CHECK(f.cstate().grounded);
}

// --- E6-G6: lifecycle and faults ------------------------------------------------

TEST_CASE("E6-G6 destroying the character drops the queued commit cleanly",
          "[teleport][body]") {
  PhysFixture b;
  b.add_ground();
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero = b.add_capsule_character(w::WorldPosition{250, kRestY, 250});
  b.steps(10);
  const std::uint64_t dropped_before =
      b.world->stats().teleport_commits_dropped;
  b.teleport(hero, w::WorldPosition{260.0, kTouchY, 250.0});
  REQUIRE(b.world->unregister_body(hero).ok());
  b.steps(3);
  CHECK(b.world->stats().teleport_commits_dropped == dropped_before + 1);
  CHECK(b.world->stats().character_teleports == 0);
  const auto events = b.drain();
  CHECK(has_char_event(events, CharacterEventKind::Detached));
  CHECK(!has_char_event(events, CharacterEventKind::Teleported));
  CHECK(!b.world->character_state(hero).ok());
}

TEST_CASE("E6-G6 actor destruction cancels the service request",
          "[teleport][body]") {
  CharServiceFixture f(/*home_radius_m=*/100.0);
  w::TeleportRequest request = f.make_request(w::WorldPosition{750.0, kTouchY, 250.0});
  request.timeout_seconds = 120.0;
  auto handle = f.service->request(request);
  REQUIRE(handle.ok());
  f.drive(2);
  f.service->notify_actor_destroyed(f.actor);
  REQUIRE(f.physics->unregister_body(f.actor).ok());
  const auto status = f.drive_until_terminal(handle.value());
  CHECK(status.state == w::TeleportState::Cancelled);
  CHECK(status.reason == w::TeleportFailReason::ActorDestroyed);
  CHECK(f.service->stats().protection_centers_active == 0);
  CHECK(f.physics->stats().character_teleports == 0);
}

TEST_CASE("E6-G6 stale shapes fail named with zero side effects",
          "[teleport][body]") {
  // Own shape stale: service request fails named, character held.
  {
    CharServiceFixture f;
    f.drive(5);
    REQUIRE(f.physics->set_shape_cook_version(kCollisionCookVersion + 1).ok());
    const BodyState before = f.state(f.actor);
    const auto status = f.teleport(w::WorldPosition{260.0, kTouchY, 250.0});
    CHECK(status.state == w::TeleportState::Failed);
    CHECK(status.detail.find("geometry_missing") != std::string::npos);
    CHECK(f.state(f.actor).position.x == before.position.x);
    CHECK(f.state(f.actor).position.y == before.position.y);
    CHECK(f.physics->stats().character_teleports == 0);
  }
  // Candidate shape stale (actor recooked at v2, ground stale):
  // exact validation names GeometryMissing, never "no collision".
  {
    PhysFixture b;
    b.add_ground();
    b.activate_around(w::WorldPosition{250, 0, 250});
    REQUIRE(b.world->set_shape_cook_version(kCollisionCookVersion + 1).ok());
    const BodyId hero = b.add_capsule_character(w::WorldPosition{250, kRestY, 250});
    b.steps(3);  // publish a generation over the stale candidate
    const auto validation = validate_landing(
        *b.world, hero, w::WorldPosition{255.0, kTouchY, 250.0}, Quat{},
        character_aware_landing_config(*b.world, hero, {}));
    CHECK(validation.outcome == LandingValidationOutcome::GeometryMissing);
    PhysicsLandingProvider provider(*b.world, nullptr);
    w::TeleportRequest request;
    request.actor = hero;
    request.destination = w::WorldPosition{255.0, kTouchY, 250.0};
    const auto assessment = provider.assess(request, request.destination);
    CHECK(assessment.grade == w::LandingGrade::Unknown);
    CHECK(assessment.detail.find("geometry_missing") != std::string::npos);
  }
}

TEST_CASE("E6-G6 detach during wait completes as a plain kinematic body",
          "[teleport][body]") {
  CharServiceFixture f(/*home_radius_m=*/100.0);
  w::TeleportRequest request = f.make_request(w::WorldPosition{750.0, kTouchY, 250.0});
  request.timeout_seconds = 120.0;
  auto handle = f.service->request(request);
  REQUIRE(handle.ok());
  f.drive(2);
  REQUIRE(f.physics->detach_character(f.actor).ok());
  const auto status = f.drive_until_terminal(handle.value());
  CHECK(status.state == w::TeleportState::Completed);
  f.drive(10);
  CHECK(approx(f.state(f.actor).position.x, 750.0, 0.02));
  CHECK(!f.physics->character_state(f.actor).ok());
  CHECK(f.physics->stats().character_teleports == 0);
  // Destination-region ground for the re-attached controller
  // (the source plane leaves with its region).
  auto dest_plane = f.shape(plane_desc(Vec3{0, 1, 0}, 0.0f));
  f.add_body(BodyType::Static, w::WorldPosition{750, 0, 250}, dest_plane,
             Vec3{600, 1, 600}, material(0.6f, 0.6f));
  f.drive(2);
  // Re-attach: controller state rebuilt, ground re-probed.
  REQUIRE(f.physics->attach_character(f.actor, CharacterConfig{}).ok());
  f.drive(3);
  CHECK(f.cstate().grounded);
  CHECK(f.cstate().teleports_total == 0);
  f.input(Vec3{3.0f, 0.0f, 0.0f});
  f.drive(60);
  CHECK(f.state(f.actor).position.x > 751.0);
}

TEST_CASE("E6-G6 direct reposition and reorientation stay consistent",
          "[teleport][body]") {
  PhysFixture b;
  b.add_ground();
  b.activate_around(w::WorldPosition{250, 0, 250});
  auto box_shape = b.shape(box_desc(Vec3{0.6f, 0.5f, 0.3f}));
  const BodyId hero = b.add_character(w::WorldPosition{250, 0.51, 250}, box_shape,
                                      Vec3{0.6f, 0.5f, 0.3f});
  b.steps(10);
  REQUIRE(b.cstate(hero).grounded);
  CHECK(approx(b.cstate(hero).probe_bottom_offset_m, 0.5, 1e-6));

  // Direct position write: ground state cleared, falls, lands.
  REQUIRE(b.world->set_body_position(hero, w::WorldPosition{255, 3.0, 250}).ok());
  CHECK(!b.cstate(hero).grounded);
  b.steps(120);
  CHECK(b.cstate(hero).grounded);
  CHECK(approx(b.state(hero).position.y, 0.51, 0.02));

  // Pitch 90 degrees about Z: bottom offset becomes 0.6, the
  // character re-probes and rests at the pitched height.
  const Quat pitch = Quat::from_axis_angle(Vec3{0.0f, 0.0f, 1.0f},
                                           static_cast<float>(kPi / 2));
  REQUIRE(b.world->set_body_orientation(hero, pitch).ok());
  CHECK(approx(b.cstate(hero).probe_bottom_offset_m, 0.6, 1e-6));
  CHECK(!b.cstate(hero).grounded);
  b.steps(30);
  CHECK(b.cstate(hero).grounded);
  CHECK(approx(b.state(hero).position.y, 0.61, 0.02));
}

TEST_CASE("E6-G6 inactive destination region never grants PhysicsValidated",
          "[teleport][body]") {
  PhysFixture b;
  b.add_ground();
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero = b.add_capsule_character(w::WorldPosition{250, kRestY, 250});
  b.steps(5);
  // Destination chunk (2,0) never activated: coverage partial.
  const auto validation = validate_landing(
      *b.world, hero, w::WorldPosition{1250.0, kTouchY, 250.0}, Quat{},
      character_aware_landing_config(*b.world, hero, {}));
  CHECK(validation.outcome == LandingValidationOutcome::RegionInactive);
  PhysicsLandingProvider provider(*b.world, nullptr);
  w::TeleportRequest request;
  request.actor = hero;
  request.destination = w::WorldPosition{1250.0, kTouchY, 250.0};
  const auto assessment = provider.assess(request, request.destination);
  CHECK(assessment.grade != w::LandingGrade::PhysicsValidated);
}

// --- E6-G7: determinism + independent references ---------------------------------

TEST_CASE("E6-G7 scripted teleport scenario is bitwise reproducible",
          "[teleport][body]") {
  auto run_scenario = [](std::uint32_t workers) {
    PhysFixture b;
    b.config.broadphase_workers = workers;
    auto created = PhysicsWorld::create(b.config);
    REQUIRE(created.ok());
    b.world = std::move(created.value());
    b.add_ground();
    auto crate_shape = b.shape(box_desc(Vec3{0.4f, 0.4f, 0.4f}));
    b.add(BodyType::Dynamic, w::WorldPosition{258.5, 0.4, 250}, crate_shape,
          Vec3{0.4f, 0.4f, 0.4f}, material(0.5f, 0.5f, 0.0f, 50.0f));
    b.activate_around(w::WorldPosition{250, 0, 250});
    const BodyId hero = b.add_capsule_character(w::WorldPosition{246, kRestY, 250});
    std::vector<std::pair<double, double>> trace;
    auto record = [&]() {
      const BodyState s = b.state(hero);
      trace.emplace_back(s.position.x, s.position.y);
    };
    b.steps(10);
    b.input(hero, Vec3{3.0f, 0.0f, 0.0f});
    for (int i = 0; i < 60; ++i) { b.steps(1); record(); }
    b.teleport(hero, w::WorldPosition{252.0, kTouchY, 250.0},
               TeleportVelocityPolicy::Preserve);
    for (int i = 0; i < 90; ++i) { b.steps(1); record(); }
    b.teleport(hero, w::WorldPosition{256.0, kTouchY, 250.0},
               TeleportVelocityPolicy::Set, Vec3{2.0f, 3.0f, 0.0f});
    for (int i = 0; i < 150; ++i) { b.steps(1); record(); }
    const CharacterState cs = b.cstate(hero);
    return std::pair{trace, cs};
  };
  const auto first = run_scenario(1);
  const auto second = run_scenario(1);
  const auto workers4 = run_scenario(4);
  REQUIRE(first.first.size() == second.first.size());
  for (std::size_t i = 0; i < first.first.size(); ++i) {
    CHECK(first.first[i].first == second.first[i].first);
    CHECK(first.first[i].second == second.first[i].second);
    CHECK(first.first[i].first == workers4.first[i].first);
    CHECK(first.first[i].second == workers4.first[i].second);
  }
  CHECK(first.second.teleports_total == 2);
  CHECK(first.second.landings == second.second.landings);
  CHECK(first.second.pushes_total == workers4.second.pushes_total);
}

// --- E6-G8: metrics, snow combination, regression --------------------------------

namespace {
class SnowProvider : public SurfaceStateProvider {
 public:
  std::optional<SurfaceMaterial> state_at(BodyId, const w::WorldPosition&,
                                          const Vec3&) override {
    SurfaceMaterial sample;
    sample.type = SurfaceType::Snow;
    sample.friction_static = 0.15f;
    sample.friction_dynamic = 0.1f;
    sample.surface_depth_m = 0.3f;
    sample.compaction = 0.5f;
    sample.support_strength = 0.4f;
    sample.deformation_response = 1.0f;
    return sample;
  }
};
}  // namespace

TEST_CASE("E6-G8 snow landing sinks analytically and slides farther",
          "[teleport][body]") {
  auto run = [](bool snow) {
    PhysFixture b;
    b.add_ground(w::WorldPosition{250, 0, 250}, material(0.5f, 0.5f));
    SnowProvider provider;
    if (snow) b.world->set_surface_state_provider(&provider);
    b.activate_around(w::WorldPosition{250, 0, 250});
    const BodyId hero = b.add_capsule_character(w::WorldPosition{246, kRestY, 250});
    b.steps(10);
    // Land with horizontal Set velocity; measure slide distance
    // and rest height at the destination.
    b.teleport(hero, w::WorldPosition{250.0, kTouchY, 250.0},
               TeleportVelocityPolicy::Set, Vec3{2.0f, 0.0f, 0.0f});
    b.steps(3);
    const double rest_y = b.state(hero).position.y;
    for (int i = 0; i < 900 && horiz_speed(b.cstate(hero).velocity) > 0.01; ++i) {
      b.steps(1);
    }
    return std::pair<double, double>{b.state(hero).position.x - 250.0, rest_y};
  };
  const auto hard = run(false);
  const auto snow = run(true);
  // Sinkage = clamp(depth * deformation * (1 - support)) = 0.18.
  CHECK(approx(hard.second, kRestY, 0.02));
  CHECK(approx(snow.second, kRestY - 0.18, 0.03));
  CHECK(snow.first >= 3.0 * hard.first);
}

TEST_CASE("E6-G8 teleport metrics and event order are observable",
          "[teleport][body]") {
  PhysFixture b;
  b.add_ground();
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero = b.add_capsule_character(w::WorldPosition{250, kRestY, 250});
  b.steps(10);
  b.drain();
  b.teleport(hero, w::WorldPosition{255.0, kTouchY, 250.0});
  b.steps(1);
  b.teleport(hero, w::WorldPosition{260.0, kTouchY + 3.0, 250.0},
             TeleportVelocityPolicy::Preserve);
  b.steps(120);
  const auto events = b.drain();
  std::vector<CharacterEventKind> sequence;
  for (const auto& e : events) {
    if (e.kind == CharacterEventKind::Teleported ||
        e.kind == CharacterEventKind::Landed) {
      sequence.push_back(e.kind);
    }
  }
  REQUIRE(sequence.size() == 4);
  CHECK(sequence[0] == CharacterEventKind::Teleported);
  CHECK(sequence[1] == CharacterEventKind::Landed);
  CHECK(sequence[2] == CharacterEventKind::Teleported);
  CHECK(sequence[3] == CharacterEventKind::Landed);
  CHECK(b.cstate(hero).teleports_total == 2);
  CHECK(b.world->stats().character_teleports == 2);
  CHECK(b.world->stats().teleport_commits_applied == 2);
  CHECK(b.world->stats().character_phase_ms >= 0.0);
  CHECK(b.cstate(hero).last_teleport_position.x == 260.0);
  // Physics-level audit agrees on policy (last commit wins).
  int last_policy = -1;
  for (const auto& e : b.world->drain_events()) {
    if (e.kind == PhysicsEventKind::BodyTeleported && e.body == hero) {
      last_policy = e.teleport_policy;
    }
  }
  CHECK(last_policy == static_cast<int>(TeleportVelocityPolicy::Preserve));
}
