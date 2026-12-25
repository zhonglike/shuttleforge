// WF-WORLD-001 Phase E-004 tests: exact teleport landing
// validation + PhysicsValidated granting (verdict
// docs/reviews/EDITOR_001_CLOSING_VERDICT.md, design
// docs/design/WORLD_001_TELEPORT_DESIGN.md section 18).
//
// Acceptance groups: E4-G1 exact overlap, E4-G2 actual actor
// shape, E4-G3 support/footprint/clearance, E4-G4
// static/dynamic/compound, E4-G5 revision+generation
// consistency, E4-G6 transaction correctness, E4-G7 fault
// injection zero side effects, E4-G8 independent analytic
// reference + determinism. The reference implementations in
// this file are independent double-precision analytic geometry
// (they never call the production narrowphase verdict paths).

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "weftforge/physics/collision_shape.h"
#include "weftforge/physics/landing_validation.h"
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
ShapeDesc plane_desc(Vec3 normal = Vec3{0, 1, 0}, float offset = 0.0f) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Plane;
  desc.plane_normal = normal;
  desc.plane_offset = offset;
  return desc;
}
ShapeDesc cube_hull_desc(float half) {
  ShapeDesc desc;
  desc.kind = ShapeKind::ConvexHull;
  for (int i = 0; i < 8; ++i) {
    desc.points.push_back(Vec3{(i & 1) ? half : -half, (i & 2) ? half : -half,
                               (i & 4) ? half : -half});
  }
  return desc;
}
// Flat box-top triangle mesh: a 4x4 m quad at local y=0 facing
// up (two triangles), vertices in XZ.
ShapeDesc quad_mesh_desc() {
  ShapeDesc desc;
  desc.kind = ShapeKind::TriangleMesh;
  desc.vertices = {Vec3{-2, 0, -2}, Vec3{2, 0, -2}, Vec3{2, 0, 2},
                   Vec3{-2, 0, 2}};
  desc.triangles = {std::array<std::uint32_t, 3>{0, 2, 1},
                    std::array<std::uint32_t, 3>{0, 3, 2}};
  return desc;
}
// Flat heightfield 5x5 vertices, 1 m cells, all heights 0.
ShapeDesc flat_heightfield_desc() {
  ShapeDesc desc;
  desc.kind = ShapeKind::HeightField;
  desc.grid_nx = 5;
  desc.grid_nz = 5;
  desc.cell_size = 1.0f;
  desc.heights.assign(25, 0.0f);
  return desc;
}
ShapeDesc compound_two_boxes_desc() {
  ShapeDesc desc;
  desc.kind = ShapeKind::Compound;
  CompoundChildDesc left;
  left.shape = std::make_shared<ShapeDesc>(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  left.position = Vec3{-0.5f, 0, 0};
  CompoundChildDesc right;
  right.shape = std::make_shared<ShapeDesc>(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  right.position = Vec3{0.5f, 0, 0};
  desc.children = {left, right};
  return desc;
}

BodyId body_id(std::uint64_t counter) { return BodyId{88, counter}; }

Quat yaw_quat(double degrees) {
  const double half = degrees * 3.14159265358979323846 / 360.0;
  return Quat{0.0f, static_cast<float>(std::sin(half)), 0.0f,
              static_cast<float>(std::cos(half))};
}
[[maybe_unused]] Quat tilt_x_quat(double degrees) {
  const double half = degrees * 3.14159265358979323846 / 360.0;
  return Quat{static_cast<float>(std::sin(half)), 0.0f, 0.0f,
              static_cast<float>(std::cos(half))};
}

void activate_ready(PhysicsWorld& world, w::ChunkCoord coord) {
  REQUIRE(world.activate_region(coord).ok());
  REQUIRE(world.mark_region_static_ready(coord).ok());
}

// --- Independent analytic reference (double precision) ---------
// Signed separation of a vertical capsule (center y, radius r,
// segment half-height hh) against the plane y=0.
double ref_capsule_plane(double cy, double r, double hh) {
  return cy - (hh + r);
}
// Signed separation of a sphere against the plane y=0.
double ref_sphere_plane(double cy, double r) { return cy - r; }
// Signed separation of an axis-aligned box (center cy, half hy)
// against the plane y=0.
double ref_box_plane(double cy, double hy) { return cy - hy; }
// Signed separation of two spheres.
double ref_sphere_sphere(double dist, double r1, double r2) {
  return dist - r1 - r2;
}
// Signed separation of a vertical capsule against an
// axis-aligned box top face when the capsule axis is over the
// box top (x/z inside the box footprint): bottom cap to top.
double ref_capsule_box_top(double cy, double r, double hh, double box_top) {
  return (cy - hh - r) - box_top;
}
// Signed separation of a vertical capsule beside an
// axis-aligned box (capsule center height within the box's Y
// range, axis offset along +X from the box face).
double ref_capsule_box_side(double axis_x, double r, double box_max_x) {
  return (axis_x - box_max_x) - r;
}
// Analytic footprint coverage for a box-top cliff: ground
// height function of an AABB top (void outside). Samples use
// the same deterministic pattern as the design (center + 8
// ring at 0.8*radius) but heights come from raw AABB math.
bool ref_box_top_coverage(double cx, double cz, double radius, double box_min_x,
                          double box_max_x, double box_min_z, double box_max_z,
                          double box_top, double bottom_y, double slope_tan,
                          double gap_tol) {
  auto height_at = [&](double x, double z, double& h) {
    if (x < box_min_x || x > box_max_x || z < box_min_z || z > box_max_z) {
      return false;
    }
    h = box_top;
    return true;
  };
  double center_h = 0.0;
  if (!height_at(cx, cz, center_h)) return false;
  if (bottom_y - center_h > gap_tol) return false;
  const double ring = 0.8 * radius;
  for (int i = 0; i < 8; ++i) {
    const double angle = 3.14159265358979323846 * i / 4.0;
    double h = 0.0;
    if (!height_at(cx + ring * std::cos(angle), cz + ring * std::sin(angle),
                   h)) {
      return false;
    }
    if (h < center_h - ring * slope_tan - gap_tol) return false;
  }
  return true;
}

// Physics fixture: regions (0,0),(1,0),(2,0) active+ready,
// kinematic character capsule (id 1, r=0.35, hh=0.55, resting
// center y=0.9 on y=0) at (250,0.9,250).
struct LandingFixture {
  const BodyId actor = body_id(1);
  const w::WorldPosition home{250.0, 0.9, 250.0};
  std::unique_ptr<PhysicsWorld> world;
  ShapeHandle capsule;
  ShapeHandle box;
  ShapeHandle sphere;
  PhysicsTeleportAdapter adapter;
  PhysicsLandingProvider provider;

  LandingFixture() : adapter(make_world()), provider(*world, nullptr) {}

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
    activate_ready(*world, w::ChunkCoord{0, 1});
    activate_ready(*world, w::ChunkCoord{1, 1});
    activate_ready(*world, w::ChunkCoord{2, 1});
    BodyDesc desc;
    desc.id = actor;
    desc.type = BodyType::Kinematic;
    desc.character = true;
    desc.position = home;
    desc.shape = capsule;
    desc.collider_half_extents = Vec3{0.35f, 0.9f, 0.35f};
    desc.linear_velocity = Vec3{1.0f, 0.0f, 0.0f};
    REQUIRE(world->register_body(desc).ok());
    return *world;
  }

  BodyId add_body(std::uint64_t counter, BodyType type, ShapeHandle shape,
                  w::WorldPosition position, Vec3 half_extents,
                  Quat orientation = Quat::identity()) {
    BodyDesc desc;
    desc.id = body_id(counter);
    desc.type = type;
    desc.position = position;
    desc.orientation = orientation;
    desc.shape = shape;
    desc.collider_half_extents = half_extents;
    REQUIRE(world->register_body(desc).ok());
    return desc.id;
  }
  BodyId add_box(std::uint64_t counter, BodyType type, w::WorldPosition pos) {
    return add_body(counter, type, box, pos, Vec3{0.5f, 0.5f, 0.5f});
  }
  BodyId add_plane(std::uint64_t counter, w::WorldPosition pos,
                   Vec3 normal = Vec3{0, 1, 0}) {
    auto plane = world->request_shape(plane_desc(normal)).value();
    return add_body(counter, BodyType::Static, plane, pos, Vec3{10, 1, 10});
  }

  w::TeleportRequest request_to(w::WorldPosition dest,
                                w::LandingPolicyKind policy =
                                    w::LandingPolicyKind::RejectIfUnsafe) {
    w::TeleportRequest request;
    request.actor = actor;
    request.destination = dest;
    request.target_orientation = Quat::identity();
    request.velocity_policy = w::VelocityPolicyKind::ClearVelocity;
    request.timeout_seconds = 30.0;
    request.landing_policy = policy;
    request.source = "test";
    return request;
  }

  LandingValidationResult validate(w::WorldPosition landing,
                                   Quat orientation = Quat::identity(),
                                   BodyId who = BodyId{}) {
    return validate_landing(*world, who.valid() ? who : actor, landing,
                            orientation);
  }

  // Side-effect digest: body poses + published contacts +
  // generation. Failed validations/prepares must not change it.
  std::string digest() {
    std::string out;
    for (std::uint64_t i = 1; i <= 12; ++i) {
      auto state = world->body_state(body_id(i));
      if (!state) continue;
      out += std::to_string(i) + ":" + std::to_string(state.value().position.x) +
             "," + std::to_string(state.value().position.y) + "," +
             std::to_string(state.value().position.z) + ";";
    }
    out += "contacts=" +
           std::to_string(world->contact_manifolds()->size()) +
           " gen=" + std::to_string(world->broadphase_generation().generation) +
           " step=" + std::to_string(world->step_index());
    return out;
  }
};

}  // namespace

// --- E4-G1: exact geometric overlap ------------------------------

TEST_CASE("E4-G1 capsule vs plane: penetration/touching/separation",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  fx.world->step_once();

  // Penetrating by 0.2: blocked, separation matches reference.
  auto blocked = fx.validate({750.0, 0.7, 250.0});
  REQUIRE(blocked.outcome == LandingValidationOutcome::Blocked);
  REQUIRE(blocked.min_separation ==
          Catch::Approx(ref_capsule_plane(0.7, 0.35, 0.55)).margin(2e-3));
  REQUIRE(blocked.deepest_body == body_id(2));

  // Exactly touching: validated with support proof.
  auto touching = fx.validate({750.0, 0.9, 250.0});
  REQUIRE(touching.outcome == LandingValidationOutcome::Validated);
  REQUIRE(touching.support_proven);
  REQUIRE(touching.footprint_covered);
  REQUIRE(touching.min_separation ==
          Catch::Approx(ref_capsule_plane(0.9, 0.35, 0.55)).margin(2e-3));

  // Within penetration tolerance (1 mm sink): still validated.
  auto sink = fx.validate({750.0, 0.899, 250.0});
  REQUIRE(sink.outcome == LandingValidationOutcome::Validated);

  // Floating 0.5 m: unsupported, separation matches reference.
  auto floating = fx.validate({750.0, 1.4, 250.0});
  REQUIRE(floating.outcome == LandingValidationOutcome::Unsupported);
  REQUIRE(floating.min_separation ==
          Catch::Approx(ref_capsule_plane(1.4, 0.35, 0.55)).margin(2e-3));
}

TEST_CASE("E4-G1 bounds candidates are not a collision verdict",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  // Box diagonally beside the capsule: tight AABBs overlap the
  // capsule AABB, but exact geometry is separated.
  fx.add_box(3, BodyType::Static, {750.75, 1.6, 250.75});
  fx.world->step_once();

  PhysicsScreeningResult screening = screen_teleport_destination(
      *fx.world, fx.actor, {750.0, 0.9, 250.0}, Quat::identity());
  REQUIRE(screening.outcome == PhysicsScreeningOutcome::CandidatesPresent);

  auto result = fx.validate({750.0, 0.9, 250.0});
  REQUIRE(result.outcome == LandingValidationOutcome::Validated);
  bool box_checked = false;
  for (const auto& record : result.candidates) {
    if (record.body == body_id(3)) {
      box_checked = true;
      REQUIRE(!record.penetrating);
      REQUIRE(record.separation > 0.0);
    }
  }
  REQUIRE(box_checked);
}

TEST_CASE("E4-G1 capsule vs box top/side and sphere obstacle",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_box(2, BodyType::Static, {750.0, 0.5, 250.0});  // top y=1.0
  fx.world->step_once();

  // Resting on the box top: capsule center 1.0+0.9=1.9.
  auto on_top = fx.validate({750.0, 1.9, 250.0});
  REQUIRE(on_top.outcome == LandingValidationOutcome::Validated);
  REQUIRE(on_top.min_separation ==
          Catch::Approx(ref_capsule_box_top(1.9, 0.35, 0.55, 1.0)).margin(2e-3));

  // Sunk into the box: blocked.
  auto sunk = fx.validate({750.0, 1.7, 250.0});
  REQUIRE(sunk.outcome == LandingValidationOutcome::Blocked);
  REQUIRE(sunk.min_separation ==
          Catch::Approx(ref_capsule_box_top(1.7, 0.35, 0.55, 1.0)).margin(2e-3));

  // Beside the box at box-center height, axis 0.3 from face:
  // separation 0.3-0.35 <0 -> blocked; axis 0.4 -> clear.
  auto side_hit = fx.validate({750.0 + 0.5 + 0.3, 0.5, 250.0});
  REQUIRE(side_hit.outcome == LandingValidationOutcome::Blocked);
  REQUIRE(side_hit.min_separation ==
          Catch::Approx(ref_capsule_box_side(750.8, 0.35, 750.5)).margin(2e-3));
  auto side_clear = fx.validate({750.0 + 0.5 + 0.4, 0.5, 250.0});
  REQUIRE(side_clear.outcome != LandingValidationOutcome::Blocked);
  REQUIRE(side_clear.min_separation ==
          Catch::Approx(ref_capsule_box_side(750.9, 0.35, 750.5)).margin(2e-3));
}

TEST_CASE("E4-G1 sphere actor vs sphere obstacle reference",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  const BodyId ball = fx.add_body(3, BodyType::Dynamic, fx.sphere,
                                  {250.0, 0.5, 250.0}, Vec3{0.5f, 0.5f, 0.5f});
  fx.world->step_once();

  // Sphere actor (the dynamic ball) teleports next to a static
  // sphere obstacle.
  fx.add_body(4, BodyType::Static, fx.sphere, {750.0, 0.5, 250.0},
              Vec3{0.5f, 0.5f, 0.5f});
  fx.world->step_once();

  // Centers 0.8 apart: separation -0.2 -> blocked.
  auto blocked = fx.validate({750.8, 0.5, 250.0}, Quat::identity(), ball);
  REQUIRE(blocked.outcome == LandingValidationOutcome::Blocked);
  REQUIRE(blocked.min_separation ==
          Catch::Approx(ref_sphere_sphere(0.8, 0.5, 0.5)).margin(2e-3));

  // Centers 1.0 apart: touching each other and the plane.
  auto touching = fx.validate({751.0, 0.5, 250.0}, Quat::identity(), ball);
  REQUIRE(touching.outcome == LandingValidationOutcome::Validated);
  REQUIRE(touching.min_separation ==
          Catch::Approx(ref_sphere_plane(0.5, 0.5)).margin(2e-3));
}

// --- E4-G2: actual actor shape -----------------------------------

TEST_CASE("E4-G2 capsule radius is real geometry, not a shrunk box",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  // Wall box whose face is 0.30 m from the capsule axis: a
  // shrunk-box character (half 0.25) would pass; the real
  // capsule (r=0.35) penetrates by 0.05.
  auto wall_shape = fx.world->request_shape(box_desc(Vec3{0.5f, 2.0f, 2.0f})).value();
  fx.add_body(3, BodyType::Static, wall_shape, {750.0 + 0.3 + 0.5, 2.0, 250.0},
              Vec3{0.5f, 2.0f, 2.0f});
  fx.world->step_once();

  auto result = fx.validate({750.0, 0.9, 250.0});
  REQUIRE(result.outcome == LandingValidationOutcome::Blocked);
  REQUIRE(result.min_separation == Catch::Approx(-0.05).margin(2e-3));
}

TEST_CASE("E4-G2 compound actor: second child blocks, identity traced",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  auto compound = fx.world->request_shape(compound_two_boxes_desc()).value();
  const BodyId actor2 = fx.add_body(5, BodyType::Kinematic, compound,
                                    {250.0, 0.5, 250.0}, Vec3{1.0f, 0.5f, 0.5f});
  // Obstacle only under the right child (child index 2).
  fx.add_box(6, BodyType::Static, {750.5, 0.5, 250.0});
  fx.world->step_once();

  auto blocked = fx.validate({750.0, 0.5, 250.0}, Quat::identity(), actor2);
  REQUIRE(blocked.outcome == LandingValidationOutcome::Blocked);

  // Raised so both children rest on... left child floats over
  // the plane at y=1.5: obstacle top y=1.0, children bottom
  // y=1.0 -> touching obstacle and floating over plane by 1.0:
  // coverage samples over the plane void of support at that
  // height -> unsupported (not validated).
  auto raised = fx.validate({750.0, 1.5, 250.0}, Quat::identity(), actor2);
  REQUIRE(raised.outcome != LandingValidationOutcome::Validated);

  // Compound obstacle: sub-shape identity of the deepest hit.
  LandingFixture fx2;
  fx2.add_plane(2, {250.0, 0.0, 250.0});
  auto compound_obs = fx2.world->request_shape(compound_two_boxes_desc()).value();
  fx2.add_body(3, BodyType::Static, compound_obs, {750.0, 0.5, 250.0},
               Vec3{1.0f, 0.5f, 0.5f});
  fx2.world->step_once();
  // Capsule sunk onto the right child (child 2 at x=750.5).
  auto hit = fx2.validate({750.5, 1.8, 250.0});
  REQUIRE(hit.outcome == LandingValidationOutcome::Blocked);
  REQUIRE(hit.deepest_body == body_id(3));
  REQUIRE(hit.deepest_sub_shape == 2);
}

TEST_CASE("E4-G2 landing orientation is part of the checked pose",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  const BodyId box_actor = fx.add_body(5, BodyType::Kinematic, fx.box,
                                       {250.0, 0.5, 250.0},
                                       Vec3{0.5f, 0.5f, 0.5f});
  // Two walls forming a 1.1 m slot along X at z=250: the
  // unrotated 1 m box fits; yawed 45 degrees its corners
  // (half-diagonal 0.707) penetrate.
  auto wall_shape = fx.world->request_shape(box_desc(Vec3{0.5f, 2.0f, 2.0f})).value();
  fx.add_body(6, BodyType::Static, wall_shape, {750.0 - 0.55 - 0.5, 2.0, 250.0},
              Vec3{0.5f, 2.0f, 2.0f});
  fx.add_body(7, BodyType::Static, wall_shape, {750.0 + 0.55 + 0.5, 2.0, 250.0},
              Vec3{0.5f, 2.0f, 2.0f});
  fx.world->step_once();

  auto straight = fx.validate({750.0, 0.5, 250.0}, Quat::identity(), box_actor);
  REQUIRE(straight.outcome == LandingValidationOutcome::Validated);
  REQUIRE(straight.min_separation ==
          Catch::Approx(ref_box_plane(0.5, 0.5)).margin(2e-3));

  auto yawed = fx.validate({750.0, 0.5, 250.0}, yaw_quat(45.0), box_actor);
  REQUIRE(yawed.outcome == LandingValidationOutcome::Blocked);
}

// --- E4-G3: support, footprint, clearance ------------------------

TEST_CASE("E4-G3 slopes: gentle validated, steep unsupported",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  // Plane tilted 25 degrees (up-dot cos25 = 0.906 > 0.8).
  const double tilt = 25.0 * 3.14159265358979323846 / 180.0;
  Vec3 normal{0.0f, static_cast<float>(std::cos(tilt)),
              static_cast<float>(std::sin(tilt))};
  fx.add_plane(2, {250.0, 0.0, 250.0}, normal);
  fx.world->step_once();
  // Vertical capsule resting on the tilted plane through
  // (750,0,250): segment-to-plane distance = r requires
  // center height hh + r/cos(tilt) above the plane point.
  const double gentle_y = 0.55 + 0.35 / std::cos(tilt);
  auto gentle = fx.validate({750.0, gentle_y, 250.0});
  INFO("gentle detail: " << gentle.detail);
  REQUIRE(gentle.outcome == LandingValidationOutcome::Validated);
  REQUIRE(gentle.support_up_dot >= 0.8);

  LandingFixture fx2;
  const double steep = 50.0 * 3.14159265358979323846 / 180.0;
  Vec3 steep_normal{0.0f, static_cast<float>(std::cos(steep)),
                    static_cast<float>(std::sin(steep))};
  fx2.add_plane(2, {250.0, 0.0, 250.0}, steep_normal);
  fx2.world->step_once();
  const double steep_y = 0.55 + 0.35 / std::cos(steep);
  auto steep_result = fx2.validate({750.0, steep_y, 250.0});
  INFO("steep detail: " << steep_result.detail);
  REQUIRE(steep_result.outcome == LandingValidationOutcome::Unsupported);
}

TEST_CASE("E4-G3 cliff edge: half-suspended rejected, full support ok",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  // Wide box top y=1.0 spanning x in [748,752], z in [248,252].
  auto slab = fx.world->request_shape(box_desc(Vec3{2.0f, 0.5f, 2.0f})).value();
  fx.add_body(2, BodyType::Static, slab, {750.0, 0.5, 250.0},
              Vec3{2.0f, 0.5f, 2.0f});
  fx.world->step_once();

  // Fully on the slab.
  auto on_slab = fx.validate({750.0, 1.9, 250.0});
  REQUIRE(on_slab.outcome == LandingValidationOutcome::Validated);
  REQUIRE(ref_box_top_coverage(750.0, 250.0, 0.35, 748, 752, 248, 252, 1.0,
                               1.0, 0.75, 0.05));

  // Center beyond the edge (x=752.2): cap still touches the
  // edge but the footprint hangs over void -> unsupported.
  auto hanging = fx.validate({752.2, 1.9, 250.0});
  REQUIRE(hanging.outcome == LandingValidationOutcome::Unsupported);
  REQUIRE(!ref_box_top_coverage(752.2, 250.0, 0.35, 748, 752, 248, 252, 1.0,
                                1.0, 0.75, 0.05));

  // Center exactly at the edge: ring samples over void.
  auto edge = fx.validate({752.0, 1.9, 250.0});
  REQUIRE(edge.outcome == LandingValidationOutcome::Unsupported);
  REQUIRE(edge.support_samples_hit < edge.support_samples_total);
}

TEST_CASE("E4-G3 clearance: low ceiling fits, penetrating ceiling blocks",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  // Ceiling slab bottom at y=1.85: capsule top 1.8 -> 5 cm gap.
  auto slab = fx.world->request_shape(box_desc(Vec3{2.0f, 0.5f, 2.0f})).value();
  fx.add_body(3, BodyType::Static, slab, {750.0, 2.35, 250.0},
              Vec3{2.0f, 0.5f, 2.0f});
  fx.world->step_once();
  auto fits = fx.validate({750.0, 0.9, 250.0});
  REQUIRE(fits.outcome == LandingValidationOutcome::Validated);

  // Ceiling bottom at y=1.75: capsule top penetrates by 0.05.
  LandingFixture fx2;
  fx2.add_plane(2, {250.0, 0.0, 250.0});
  auto slab2 = fx2.world->request_shape(box_desc(Vec3{2.0f, 0.5f, 2.0f})).value();
  fx2.add_body(3, BodyType::Static, slab2, {750.0, 2.25, 250.0},
               Vec3{2.0f, 0.5f, 2.0f});
  fx2.world->step_once();
  auto blocked = fx2.validate({750.0, 0.9, 250.0});
  REQUIRE(blocked.outcome == LandingValidationOutcome::Blocked);
  REQUIRE(blocked.deepest_body == body_id(3));
}

TEST_CASE("E4-G3 resting gap tolerance band",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  fx.world->step_once();
  // Gap 0.03 <= 0.05 tolerance: validated.
  REQUIRE(fx.validate({750.0, 0.93, 250.0}).outcome ==
          LandingValidationOutcome::Validated);
  // Gap 0.08 > tolerance: unsupported.
  REQUIRE(fx.validate({750.0, 0.98, 250.0}).outcome ==
          LandingValidationOutcome::Unsupported);

  // No physics ground at all (plane-free world): the verdict
  // is physics-neutral clear_no_support, not a support claim.
  LandingFixture bare;
  bare.world->step_once();
  auto empty = bare.validate({750.0, 0.9, 250.0});
  REQUIRE(empty.outcome == LandingValidationOutcome::ClearNoSupport);
  REQUIRE(!empty.support_proven);
}

// --- E4-G4: static / dynamic / compound / surfaces ---------------

TEST_CASE("E4-G4 dynamic obstacle blocks, dynamic support validates",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_box(2, BodyType::Dynamic, {750.0, 0.5, 250.0});
  fx.world->step_once();

  auto on_dynamic = fx.validate({750.0, 1.9, 250.0});
  INFO("on_dynamic detail: " << on_dynamic.detail
       << " min_sep=" << on_dynamic.min_separation);
  REQUIRE(on_dynamic.outcome == LandingValidationOutcome::Validated);
  REQUIRE(on_dynamic.physics_support_contact);

  auto into_dynamic = fx.validate({750.0, 1.6, 250.0});
  REQUIRE(into_dynamic.outcome == LandingValidationOutcome::Blocked);
  REQUIRE(into_dynamic.deepest_body == body_id(2));
}

TEST_CASE("E4-G4 mesh, heightfield, hull, compound supports",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  auto mesh = fx.world->request_shape(quad_mesh_desc()).value();
  fx.add_body(2, BodyType::Static, mesh, {750.0, 0.0, 250.0},
              Vec3{2.0f, 0.5f, 2.0f});
  auto field = fx.world->request_shape(flat_heightfield_desc()).value();
  // Heightfield grid spans [0,4]x[0,4] local; place so the
  // landing (1250,250) is over the field center (1252,252).
  fx.add_body(3, BodyType::Static, field, {1250.0, 0.0, 250.0},
              Vec3{4.0f, 0.5f, 4.0f});
  auto hull = fx.world->request_shape(cube_hull_desc(0.5f)).value();
  fx.add_body(4, BodyType::Static, hull, {250.0, 0.5, 750.0},
              Vec3{0.5f, 0.5f, 0.5f});
  auto compound = fx.world->request_shape(compound_two_boxes_desc()).value();
  fx.add_body(5, BodyType::Static, compound, {750.0, 0.5, 750.0},
              Vec3{1.0f, 0.5f, 0.5f});
  fx.world->step_once();

  REQUIRE(fx.validate({750.0, 0.9, 250.0}).outcome ==
          LandingValidationOutcome::Validated);
  REQUIRE(fx.validate({1252.0, 0.9, 252.0}).outcome ==
          LandingValidationOutcome::Validated);
  REQUIRE(fx.validate({250.0, 1.9, 750.0}).outcome ==
          LandingValidationOutcome::Validated);
  // Capsule spanning the compound seam (children tops y=1.0).
  REQUIRE(fx.validate({750.0, 1.9, 750.0}).outcome ==
          LandingValidationOutcome::Validated);
  // Penetrating the mesh surface: blocked.
  REQUIRE(fx.validate({750.0, 0.7, 250.0}).outcome ==
          LandingValidationOutcome::Blocked);
}

// --- E4-G5: revision + generation consistency --------------------

TEST_CASE("E4-G5 freshness: step, pose drift, revision, region, removal",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  // Near candidate beside the landing (side gap 0.05): part of
  // the exact-check snapshot.
  fx.add_box(3, BodyType::Static, {750.9, 0.5, 250.0});
  fx.world->step_once();

  auto fresh = fx.validate({750.0, 0.9, 250.0});
  REQUIRE(fresh.outcome == LandingValidationOutcome::Validated);
  REQUIRE(landing_validation_current(*fx.world, fresh));

  // A step advances generation+step: stale.
  fx.world->step_once();
  REQUIRE(!landing_validation_current(*fx.world, fresh));

  // Revalidate, then move a candidate without stepping: the
  // pose snapshot catches the drift.
  auto again = fx.validate({750.0, 0.9, 250.0});
  REQUIRE(landing_validation_current(*fx.world, again));
  REQUIRE(fx.world->set_body_position(body_id(3), {753.0, 0.5, 250.0}).ok());
  REQUIRE(!landing_validation_current(*fx.world, again));
  REQUIRE(fx.world->set_body_position(body_id(3), {750.9, 0.5, 250.0}).ok());
  REQUIRE(landing_validation_current(*fx.world, again));

  // Candidate removed: stale.
  REQUIRE(fx.world->unregister_body(body_id(3)).ok());
  REQUIRE(!landing_validation_current(*fx.world, again));

  // Cook-version bump: stale + revalidation is GeometryMissing
  // (actor shape revision no longer current).
  auto third = fx.validate({750.0, 0.9, 250.0});
  REQUIRE(third.outcome == LandingValidationOutcome::Validated);
  REQUIRE(fx.world->set_shape_cook_version(
      fx.world->shape_cook_version() + 1).ok());
  REQUIRE(!landing_validation_current(*fx.world, third));
  auto stale = fx.validate({750.0, 0.9, 250.0});
  REQUIRE(stale.outcome == LandingValidationOutcome::GeometryMissing);
}

TEST_CASE("E4-G5 prepare revalidates after generation advances",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  fx.world->step_once();
  auto assessed = fx.validate({750.0, 0.9, 250.0});
  const std::uint64_t gen_before = assessed.generation;

  fx.world->step_once();
  REQUIRE(!landing_validation_current(*fx.world, assessed));

  auto prepared = fx.adapter.prepare(fx.request_to({750.0, 0.9, 250.0}),
                                     {750.0, 0.9, 250.0});
  REQUIRE(prepared.ok());
  REQUIRE(fx.adapter.last_validation().has_value());
  REQUIRE(fx.adapter.last_validation()->generation > gen_before);
  REQUIRE(fx.adapter.last_validation()->outcome ==
          LandingValidationOutcome::Validated);
  fx.adapter.abort(*prepared.value());
}

// --- E4-G6: transaction correctness ------------------------------

TEST_CASE("E4-G6 prepare rejects penetration with zero side effects",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  fx.add_box(3, BodyType::Static, {750.0, 0.5, 250.0});
  fx.world->step_once();
  const std::string before = fx.digest();

  auto rejected = fx.adapter.prepare(fx.request_to({750.0, 0.9, 250.0}),
                                     {750.0, 0.9, 250.0});
  REQUIRE(!rejected.ok());
  REQUIRE(rejected.error().code == ErrorCode::Unavailable);
  REQUIRE(rejected.error().message.find("landing_blocked") !=
          std::string::npos);
  REQUIRE(fx.adapter.stats().prepare_blocked_rejections == 1);
  REQUIRE(fx.digest() == before);

  // CallerAcceptsRisk: penetration is the caller's explicit
  // risk; prepare succeeds and records the blocked verdict.
  auto risky = fx.adapter.prepare(
      fx.request_to({750.0, 0.9, 250.0},
                    w::LandingPolicyKind::CallerAcceptsRisk),
      {750.0, 0.9, 250.0});
  REQUIRE(risky.ok());
  REQUIRE(fx.adapter.last_validation()->outcome ==
          LandingValidationOutcome::Blocked);
  fx.adapter.abort(*risky.value());
  REQUIRE(fx.digest() == before);
}

TEST_CASE("E4-G6 prepare/abort/commit interleavings stay consistent",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  fx.world->step_once();
  const std::string before = fx.digest();

  // prepare -> abort -> prepare -> commit: body lands after
  // the step boundary (005 commit queue), contacts rebuild.
  auto p1 = fx.adapter.prepare(fx.request_to({750.0, 0.9, 250.0}),
                               {750.0, 0.9, 250.0});
  REQUIRE(p1.ok());
  fx.adapter.abort(*p1.value());
  REQUIRE(fx.digest() == before);

  auto p2 = fx.adapter.prepare(fx.request_to({750.0, 0.9, 250.0}),
                               {750.0, 0.9, 250.0});
  REQUIRE(p2.ok());
  fx.adapter.commit(*p2.value(), Vec3{}, std::nullopt, Quat::identity());
  fx.world->step_once();
  auto landed = fx.world->body_state(fx.actor);
  REQUIRE(landed.ok());
  REQUIRE(landed.value().position == w::WorldPosition({750.0, 0.9, 250.0}));
  // The landed pose re-validates as resting (kinematic-static
  // pairs publish no solver manifolds by design, so resting is
  // proven through exact validation, not manifold presence).
  auto recheck = fx.validate({750.0, 0.9, 250.0});
  INFO("recheck detail: " << recheck.detail);
  REQUIRE(recheck.outcome == LandingValidationOutcome::Validated);
  REQUIRE(recheck.physics_support_contact);
  REQUIRE(fx.adapter.stats().consistency_errors == 0);
  REQUIRE(fx.adapter.stats().validation_drifts == 0);
}

TEST_CASE("E4-G6 actor destroyed between assess and prepare",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  fx.world->step_once();
  auto assessed = fx.provider.assess(fx.request_to({750.0, 0.9, 250.0}),
                                     {750.0, 0.9, 250.0});
  REQUIRE(assessed.grade == w::LandingGrade::PhysicsValidated);

  REQUIRE(fx.world->unregister_body(fx.actor).ok());
  const std::string before = fx.digest();
  auto prepared = fx.adapter.prepare(fx.request_to({750.0, 0.9, 250.0}),
                                     {750.0, 0.9, 250.0});
  REQUIRE(!prepared.ok());
  REQUIRE(fx.digest() == before);
}

TEST_CASE("E4-G6 provider grades: validated, veto, search, exhaustion",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  fx.add_box(3, BodyType::Static, {750.0, 0.5, 250.0});
  fx.world->step_once();

  // Clear landing on the plane: PhysicsValidated (physics
  // support proof, no inner provider needed).
  auto clear = fx.provider.assess(fx.request_to({1250.0, 0.9, 250.0}),
                                  {1250.0, 0.9, 250.0});
  REQUIRE(clear.grade == w::LandingGrade::PhysicsValidated);
  REQUIRE(clear.detail.find("physics_validated") != std::string::npos);

  // Occupied landing, RejectIfUnsafe: vetoed to Unknown.
  auto vetoed = fx.provider.assess(fx.request_to({750.0, 0.9, 250.0}),
                                   {750.0, 0.9, 250.0});
  REQUIRE(vetoed.grade == w::LandingGrade::Unknown);
  REQUIRE(vetoed.detail.find("landing_blocked") != std::string::npos);

  // FindSafeLanding: searches beside the box / onto its top
  // and returns a PhysicsValidated landing.
  w::TeleportRequest search = fx.request_to(
      {750.0, 0.9, 250.0}, w::LandingPolicyKind::FindSafeLanding);
  search.landing_search_radius_m = 10.0;
  auto found = fx.provider.assess(search, search.destination);
  REQUIRE(found.grade == w::LandingGrade::PhysicsValidated);
  auto check = fx.validate(found.landing);
  REQUIRE(check.outcome == LandingValidationOutcome::Validated);

  // Search exhausted: destination inside a huge slab with a
  // tiny search radius.
  LandingFixture fx2;
  auto slab = fx2.world->request_shape(box_desc(Vec3{50.0f, 0.5f, 50.0f})).value();
  fx2.add_body(2, BodyType::Static, slab, {750.0, 0.5, 250.0},
               Vec3{50.0f, 0.5f, 50.0f});
  fx2.world->step_once();
  w::TeleportRequest tiny = fx2.request_to(
      {750.0, 0.9, 250.0}, w::LandingPolicyKind::FindSafeLanding);
  tiny.landing_search_radius_m = 1.0;
  auto exhausted = fx2.provider.assess(tiny, tiny.destination);
  REQUIRE(exhausted.grade == w::LandingGrade::Unknown);
  REQUIRE(exhausted.detail.find("landing_search_exhausted") !=
          std::string::npos);
}

// --- E4-G7: fault injection --------------------------------------

TEST_CASE("E4-G7 allocation failure injection: named, zero side effects",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  fx.add_box(3, BodyType::Static, {752.0, 0.5, 250.0});
  // Dynamic box resting on the plane: a live contact manifold
  // that failed validation must not disturb.
  fx.add_box(4, BodyType::Dynamic, {260.0, 0.5, 250.0});
  fx.world->step_once();
  REQUIRE(!fx.world->contact_manifolds()->empty());
  const std::string before = fx.digest();

  for (std::uint64_t after : {0ull, 1ull, 2ull}) {
    LandingFaultInjection fault;
    fault.enabled = true;
    fault.fail_allocation_after = after;
    auto result = validate_landing(*fx.world, fx.actor, {750.0, 0.9, 250.0},
                                   Quat::identity(), {}, fault);
    REQUIRE(result.outcome == LandingValidationOutcome::AllocationFailed);
    REQUIRE(result.error_code == ErrorCode::AllocationFailed);
    REQUIRE(fx.digest() == before);
  }

  // Provider + prepare paths surface the same named failure.
  LandingFaultInjection fault;
  fault.enabled = true;
  fault.fail_allocation_after = 0;
  fx.provider.set_fault_injection(fault);
  auto assessed = fx.provider.assess(fx.request_to({750.0, 0.9, 250.0}),
                                     {750.0, 0.9, 250.0});
  REQUIRE(assessed.grade == w::LandingGrade::Unknown);
  REQUIRE(assessed.detail.find("physics_validation_allocation_failed") !=
          std::string::npos);
  fx.provider.set_fault_injection({});

  fx.adapter.set_fault_injection(fault);
  auto prepared = fx.adapter.prepare(fx.request_to({750.0, 0.9, 250.0}),
                                     {750.0, 0.9, 250.0});
  REQUIRE(!prepared.ok());
  REQUIRE(prepared.error().code == ErrorCode::AllocationFailed);
  REQUIRE(fx.digest() == before);
  fx.adapter.set_fault_injection({});

  // Disarmed: the same landing validates cleanly.
  REQUIRE(fx.validate({750.0, 0.9, 250.0}).outcome ==
          LandingValidationOutcome::Validated);
}

TEST_CASE("E4-G7 capacity, geometry-missing, region-inactive classes",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  fx.add_box(3, BodyType::Static, {750.8, 0.5, 250.0});
  fx.add_box(4, BodyType::Static, {749.2, 0.5, 250.0});
  fx.world->step_once();

  // Candidate cap: 3 candidates (plane + 2 boxes) > cap 1.
  LandingValidationConfig capped;
  capped.max_candidates = 1;
  auto capacity = validate_landing(*fx.world, fx.actor, {750.0, 0.9, 250.0},
                                   Quat::identity(), capped);
  REQUIRE(capacity.outcome == LandingValidationOutcome::CapacityExceeded);
  REQUIRE(capacity.error_code == ErrorCode::CapacityExceeded);

  // Region inactive: deactivate (1,0); verdict cannot be
  // granted, provider preserves inner grade only.
  auto deactivated = fx.world->deactivate_region(w::ChunkCoord{1, 0});
  REQUIRE(deactivated.ok());
  auto inactive = fx.validate({750.0, 0.9, 250.0});
  REQUIRE(inactive.outcome == LandingValidationOutcome::RegionInactive);
  auto assessed = fx.provider.assess(fx.request_to({750.0, 0.9, 250.0}),
                                     {750.0, 0.9, 250.0});
  REQUIRE(assessed.grade == w::LandingGrade::Unknown);  // no inner provider

  // Missing actor body: geometry missing class.
  auto ghost = validate_landing(*fx.world, body_id(99), {750.0, 0.9, 250.0},
                                Quat::identity());
  REQUIRE(ghost.outcome == LandingValidationOutcome::GeometryMissing);

  // No-shape actor: NoShape, never validated.
  BodyDesc noshape;
  noshape.id = body_id(7);
  noshape.type = BodyType::Kinematic;
  noshape.position = {250.0, 0.5, 250.0};
  noshape.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
  REQUIRE(fx.world->register_body(noshape).ok());
  auto no_shape = fx.validate({750.0, 0.5, 250.0}, Quat::identity(), body_id(7));
  REQUIRE(no_shape.outcome == LandingValidationOutcome::NoShape);
}

TEST_CASE("E4-G7 stale candidate revision is geometry-missing, not clear",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  fx.add_box(3, BodyType::Static, {750.0, 0.5, 250.0});
  fx.world->step_once();
  // Bump cook version: every shape revision goes stale. The
  // actor's own stale shape is caught first (GeometryMissing),
  // never reinterpreted as "no collision".
  REQUIRE(fx.world->set_shape_cook_version(
      fx.world->shape_cook_version() + 1).ok());
  auto result = fx.validate({750.0, 0.9, 250.0});
  REQUIRE(result.outcome == LandingValidationOutcome::GeometryMissing);
  auto prepared = fx.adapter.prepare(fx.request_to({750.0, 0.9, 250.0}),
                                     {750.0, 0.9, 250.0});
  REQUIRE(!prepared.ok());
}

// --- E4-G8: independent reference sweeps + determinism -----------

TEST_CASE("E4-G8 capsule-plane sweep matches analytic reference",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  fx.world->step_once();
  const double tolerance = fx.world->narrowphase_config().contact_threshold_m;
  for (double cy = 0.575; cy <= 1.45; cy += 0.05) {
    const double ref = ref_capsule_plane(cy, 0.35, 0.55);
    auto result = fx.validate({750.0, cy, 250.0});
    INFO("cy=" << cy << " ref=" << ref);
    REQUIRE(result.min_separation == Catch::Approx(ref).margin(2e-3));
    if (ref < -tolerance) {
      REQUIRE(result.outcome == LandingValidationOutcome::Blocked);
    } else if (ref <= 0.05) {
      REQUIRE(result.outcome == LandingValidationOutcome::Validated);
    } else {
      REQUIRE(result.outcome == LandingValidationOutcome::Unsupported);
    }
  }
}

TEST_CASE("E4-G8 capsule-box-top sweep matches analytic reference",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  auto slab = fx.world->request_shape(box_desc(Vec3{2.0f, 0.5f, 2.0f})).value();
  fx.add_body(2, BodyType::Static, slab, {750.0, 0.5, 250.0},
              Vec3{2.0f, 0.5f, 2.0f});
  fx.world->step_once();
  const double tolerance = fx.world->narrowphase_config().contact_threshold_m;
  for (double cy = 1.575; cy <= 2.45; cy += 0.05) {
    const double ref = ref_capsule_box_top(cy, 0.35, 0.55, 1.0);
    auto result = fx.validate({750.0, cy, 250.0});
    INFO("cy=" << cy << " ref=" << ref);
    REQUIRE(result.min_separation == Catch::Approx(ref).margin(2e-3));
    if (ref < -tolerance) {
      REQUIRE(result.outcome == LandingValidationOutcome::Blocked);
    } else if (ref <= 0.05) {
      REQUIRE(result.outcome == LandingValidationOutcome::Validated);
    } else {
      REQUIRE(result.outcome == LandingValidationOutcome::Unsupported);
    }
  }
}

TEST_CASE("E4-G8 cliff coverage sweep matches analytic reference",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  auto slab = fx.world->request_shape(box_desc(Vec3{2.0f, 0.5f, 2.0f})).value();
  fx.add_body(2, BodyType::Static, slab, {750.0, 0.5, 250.0},
              Vec3{2.0f, 0.5f, 2.0f});
  fx.world->step_once();
  for (double cx = 750.0; cx <= 753.0; cx += 0.1) {
    auto result = fx.validate({cx, 1.9, 250.0});
    const bool ref = ref_box_top_coverage(cx, 250.0, 0.35, 748, 752, 248,
                                          252, 1.0, 1.0, 0.75, 0.05);
    INFO("cx=" << cx);
    REQUIRE(result.footprint_covered == ref);
    if (ref) {
      REQUIRE(result.outcome == LandingValidationOutcome::Validated);
    } else {
      REQUIRE(result.outcome != LandingValidationOutcome::Validated);
    }
  }
}

TEST_CASE("E4-G8 validation is deterministic across repeated runs",
          "[unit][teleport][landing]") {
  LandingFixture fx;
  fx.add_plane(2, {250.0, 0.0, 250.0});
  fx.add_box(3, BodyType::Dynamic, {752.0, 0.5, 250.0});
  auto compound = fx.world->request_shape(compound_two_boxes_desc()).value();
  fx.add_body(4, BodyType::Static, compound, {748.0, 0.5, 252.0},
              Vec3{1.0f, 0.5f, 0.5f});
  fx.world->step_once();

  auto first = fx.validate({750.0, 0.9, 250.0});
  for (int i = 0; i < 5; ++i) {
    auto again = fx.validate({750.0, 0.9, 250.0});
    REQUIRE(again.outcome == first.outcome);
    REQUIRE(again.min_separation == first.min_separation);
    REQUIRE(again.generation == first.generation);
    REQUIRE(again.candidates.size() == first.candidates.size());
    for (std::size_t k = 0; k < again.candidates.size(); ++k) {
      REQUIRE(again.candidates[k].body == first.candidates[k].body);
      REQUIRE(again.candidates[k].separation ==
              first.candidates[k].separation);
    }
    REQUIRE(again.detail == first.detail);
  }
  // Provider search determinism: same search, same landing.
  w::TeleportRequest search = fx.request_to(
      {752.0, 0.9, 250.0}, w::LandingPolicyKind::FindSafeLanding);
  search.landing_search_radius_m = 10.0;
  auto found1 = fx.provider.assess(search, search.destination);
  auto found2 = fx.provider.assess(search, search.destination);
  REQUIRE(found1.grade == found2.grade);
  REQUIRE(found1.landing == found2.landing);
}

// --- Service-level end to end ------------------------------------

namespace {

struct ServiceLandingFixture {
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

  ServiceLandingFixture() {
    jobs.start();
    w::PartitionConfig config;
    config.max_loaded_chunks = 100000;
    config.max_bytes = 1ull << 30;
    source_ = std::make_unique<w::ProceduralChunkSource>(11);
    partition = std::make_unique<w::WorldPartition>(jobs, *source_, config);
    instance = w::WorldInstance::create("world001f-test", 42);
    instance->time().set_max_simulation_steps(1000000);
    auto created = w::TeleportService::create(*instance, *partition, {});
    REQUIRE(created.ok());
    service = std::move(created.value());

    auto physics_created = PhysicsWorld::create(PhysicsWorldConfig{});
    REQUIRE(physics_created.ok());
    physics = std::move(physics_created.value());
    adapter = std::make_unique<PhysicsTeleportAdapter>(*physics);
    ground = std::make_unique<w::HeightfieldLandingProvider>(*partition);
    provider = std::make_unique<PhysicsLandingProvider>(*physics, ground.get());
    provider->set_partition(partition.get());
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

  void drive(int rounds = 1) {
    for (int i = 0; i < rounds; ++i) {
      partition->update();
      all_waits_idle = jobs.wait_idle(30.0) && all_waits_idle;
      partition->poll_completions();
      partition->update();
      instance->time().advance(0.1);
      // Host contract: physics region coverage (sync + static
      // readiness) and a fresh published generation are
      // current before the teleport service judges landings,
      // so exact validation sees complete destination
      // coverage (including bodies restored on region
      // reactivation) in the same frame the chunk became
      // resident.
      physics->sync_regions(*partition);
      // Host restore contract (WF-M5-003): bodies captured on
      // region deactivation return via restore_chunk_state
      // when the region reactivates.
      for (w::ChunkCoord coord : physics->active_regions()) {
        if (auto captured = physics->take_captured_state(coord)) {
          REQUIRE(physics->restore_chunk_state(*captured).ok());
        }
        auto state = physics->region_state(coord);
        if (state && state.value() == RegionState::StaticPending) {
          (void)physics->mark_region_static_ready(coord);
        }
      }
      physics->step_once();
      service->update();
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
        // Flush one physics step so step-boundary commit
        // application (WF-M5-005) is visible to body checks.
        drive(1);
        return status.value();
      }
      drive(1);
    }
    FAIL("request did not reach a terminal state");
    return {};
  }
  w::TeleportRequest make_request(w::WorldPosition destination,
                                  w::LandingPolicyKind policy) {
    w::TeleportRequest request;
    request.actor = actor;
    request.destination = destination;
    request.target_orientation = Quat::identity();
    request.velocity_policy = w::VelocityPolicyKind::ClearVelocity;
    request.timeout_seconds = 30.0;
    request.landing_policy = policy;
    request.landing_search_radius_m = 80.0;
    request.source = "test";
    return request;
  }
  w::WorldPosition actor_position() const {
    const w::WorldObject* obj = instance->find_object(actor);
    REQUIRE(obj != nullptr);
    return obj->position;
  }
  // Adds a static physics box obstacle at the destination area
  // (region must exist; call after the chunk is resident).
  void add_obstacle(w::WorldPosition pos) {
    auto box = physics->request_shape(box_desc(Vec3{0.5f, 0.5f, 0.5f})).value();
    BodyDesc desc;
    desc.id = body_id(50);
    desc.type = BodyType::Static;
    desc.position = pos;
    desc.shape = box;
    desc.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
    REQUIRE(physics->register_body(desc).ok());
    physics->step_once();
  }

 private:
  std::unique_ptr<w::IChunkContentSource> source_;
};

}  // namespace

TEST_CASE("E4-G6 service: PhysicsValidated satisfies RejectIfUnsafe",
          "[unit][teleport][landing]") {
  ServiceLandingFixture fx;
  const w::WorldPosition dest{1750.0, 0.0, 250.0};
  // Warm-up: FindSafeLanding lands on inner-supported ground
  // (procedural terrain slope at the raw destination is not
  // guaranteed supportable under exact-point semantics).
  auto warm = fx.service->request(
      fx.make_request(dest, w::LandingPolicyKind::FindSafeLanding));
  REQUIRE(warm.ok());
  const w::TeleportStatus warm_status = fx.drive_until_terminal(warm.value());
  REQUIRE(warm_status.state == w::TeleportState::Completed);
  const w::WorldPosition landed = fx.actor_position();

  // Away and back under RejectIfUnsafe (no ground-only
  // allowance): only a PhysicsValidated grade can complete.
  auto away = fx.service->request(fx.make_request(
      {250.0, 0.0, 250.0}, w::LandingPolicyKind::FindSafeLanding));
  REQUIRE(away.ok());
  const w::TeleportStatus away_status = fx.drive_until_terminal(away.value());
  INFO("away detail: " << away_status.detail
       << " body_ok=" << fx.physics->body_state(fx.actor).ok()
       << " regions=" << fx.physics->active_regions().size()
       << " actor_pos=" << fx.actor_position().x << ","
       << fx.actor_position().y << "," << fx.actor_position().z);
  REQUIRE(away_status.state == w::TeleportState::Completed);

  auto back = fx.service->request(
      fx.make_request(landed, w::LandingPolicyKind::RejectIfUnsafe));
  REQUIRE(back.ok());
  const w::TeleportStatus status = fx.drive_until_terminal(back.value());
  INFO("back detail: " << status.detail);
  const auto last = fx.provider->last_validation();
  REQUIRE(last.has_value());
  INFO("validation outcome=" << to_string(last->outcome)
       << " detail=" << last->detail
       << " region_active=" << last->destination_region_active
       << " generation=" << last->generation
       << " current=" << landing_validation_current(*fx.physics, *last)
       << " samples=" << last->support_samples_hit << "/"
       << last->support_samples_total);
  REQUIRE(status.state == w::TeleportState::Completed);
  // E-004: inner ground support + exact overlap clear +
  // complete region coverage upgrades the grade honestly.
  REQUIRE(status.landing_grade == w::LandingGrade::PhysicsValidated);
  const BodyState body = fx.physics->body_state(fx.actor).value();
  REQUIRE(body.position == fx.actor_position());
}

TEST_CASE("E4-G6 service: occupied destination rejected, zero residue",
          "[unit][teleport][landing]") {
  ServiceLandingFixture fx;
  const w::WorldPosition dest{1750.0, 0.0, 250.0};
  // Load the destination chunk first (protection via a
  // throwaway request is overkill; drive until resident by
  // requesting then cancelling is not needed: the obstacle
  // region activates through sync once the chunk loads during
  // the real request's wait; place the obstacle after the
  // chunk becomes resident by driving a first request).
  auto warm = fx.service->request(
      fx.make_request(dest, w::LandingPolicyKind::FindSafeLanding));
  REQUIRE(warm.ok());
  const w::TeleportStatus warm_status = fx.drive_until_terminal(warm.value());
  REQUIRE(warm_status.state == w::TeleportState::Completed);
  const w::WorldPosition landed = fx.actor_position();

  // Obstacle exactly at the actor's landing pose height: box
  // center at actor Y+0.5 overlaps the capsule (center
  // landed.y, bottom landed.y-0.9).
  fx.add_obstacle({landed.x, landed.y + 0.5, landed.z});

  // Teleport away and back with RejectIfUnsafe: the return
  // landing is occupied -> LandingRejected, actor unmoved.
  auto away = fx.service->request(fx.make_request(
      {250.0, 0.0, 250.0}, w::LandingPolicyKind::FindSafeLanding));
  REQUIRE(away.ok());
  const w::TeleportStatus away_status = fx.drive_until_terminal(away.value());
  INFO("away detail: " << away_status.detail
       << " body_ok=" << fx.physics->body_state(fx.actor).ok()
       << " regions=" << fx.physics->active_regions().size()
       << " actor_pos=" << fx.actor_position().x << ","
       << fx.actor_position().y << "," << fx.actor_position().z);
  REQUIRE(away_status.state == w::TeleportState::Completed);
  const w::WorldPosition home_pos = fx.actor_position();

  auto back = fx.service->request(
      fx.make_request(dest, w::LandingPolicyKind::RejectIfUnsafe));
  REQUIRE(back.ok());
  const w::TeleportStatus back_status = fx.drive_until_terminal(back.value());
  INFO("back detail: " << back_status.detail
       << " grade=" << w::to_string(back_status.landing_grade)
       << " landed=" << landed.x << "," << landed.y << "," << landed.z);
  if (fx.provider->last_validation()) {
    INFO("validation: " << fx.provider->last_validation()->detail);
  }
  REQUIRE(back_status.state == w::TeleportState::Failed);
  REQUIRE(back_status.reason == w::TeleportFailReason::LandingRejected);
  REQUIRE(fx.actor_position() == home_pos);
  REQUIRE(fx.service->stats().anchors_active == 0);

  // FindSafeLanding finds a validated spot instead.
  auto search = fx.service->request(
      fx.make_request(dest, w::LandingPolicyKind::FindSafeLanding));
  REQUIRE(search.ok());
  const w::TeleportStatus search_status =
      fx.drive_until_terminal(search.value());
  REQUIRE(search_status.state == w::TeleportState::Completed);
  REQUIRE(search_status.landing_grade == w::LandingGrade::PhysicsValidated);
  const BodyState body = fx.physics->body_state(fx.actor).value();
  REQUIRE(body.position == fx.actor_position());
  auto check = validate_landing(*fx.physics, fx.actor, body.position,
                                Quat::identity());
  REQUIRE(check.outcome != LandingValidationOutcome::Blocked);
}
