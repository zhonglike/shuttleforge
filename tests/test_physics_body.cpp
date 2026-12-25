// WEFTFORGE WEFT BODY character controller tests (WF-M5-006;
// acceptance matrix B1-B20 in docs/design/M5_006_BODY_DESIGN.md
// section 11). Every case uses repeatable input, an independent
// first-principles reference computed in the test (never
// controller code), stated error thresholds, and determinism
// checks. All tests are deterministic: fixed inputs, no
// wall-clock assertions.

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <vector>

#include "weftforge/core/job_system.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/physics/weft_body.h"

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
// Default character capsule: radius 0.4, half_height 0.5 ->
// center rest height above flat ground = 0.9 + skin 0.01.
constexpr double kRestY = 0.91;

bool approx(double a, double b, double tol) { return std::abs(a - b) <= tol; }
double horiz_speed(const Vec3& v) {
  return std::sqrt(static_cast<double>(v.x) * v.x +
                   static_cast<double>(v.z) * v.z);
}
bool finite_state(const BodyState& s) {
  return std::isfinite(s.position.x) && std::isfinite(s.position.y) &&
         std::isfinite(s.position.z) && std::isfinite(s.linear_velocity.x) &&
         std::isfinite(s.linear_velocity.y) &&
         std::isfinite(s.linear_velocity.z);
}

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

struct WorldBuilder {
  PhysicsWorldConfig config;
  std::unique_ptr<PhysicsWorld> world;
  std::uint64_t next_counter = 1;

  explicit WorldBuilder(double gravity_y = -kG) {
    config.step_seconds = kDt;
    config.gravity_y = gravity_y;
    auto created = PhysicsWorld::create(config);
    REQUIRE(created.ok());
    world = std::move(created.value());
  }
  WorldBuilder& with_config(PhysicsWorldConfig cfg) {
    config = cfg;
    auto created = PhysicsWorld::create(config);
    REQUIRE(created.ok());
    world = std::move(created.value());
    return *this;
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
    desc.id = BodyId{43, next_counter++};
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
                       PhysicsMaterial mat = PhysicsMaterial{}) {
    BodyDesc desc;
    desc.id = BodyId{43, next_counter++};
    desc.type = BodyType::Kinematic;
    desc.character = true;
    desc.position = position;
    desc.shape = shape;
    desc.material = mat;
    desc.collider_half_extents = half;
    REQUIRE(world->register_body(desc).ok());
    REQUIRE(world->attach_character(desc.id, cfg).ok());
    return desc.id;
  }
  void activate(w::ChunkCoord coord) {
    REQUIRE(world->activate_region(coord).ok());
    REQUIRE(world->mark_region_static_ready(coord).ok());
  }
  void activate_around(w::WorldPosition center) {
    const w::ChunkCoord c = w::chunk_of(center);
    for (int dx = -1; dx <= 1; ++dx)
      for (int dz = -1; dz <= 1; ++dz) activate(w::ChunkCoord{c.cx + dx, c.cz + dz});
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
};

BodyId add_ground(WorldBuilder& b,
                  w::WorldPosition at = w::WorldPosition{250, 0, 250},
                  PhysicsMaterial mat = material(0.6f, 0.6f)) {
  auto plane = b.shape(plane_desc(Vec3{0, 1, 0}, 0.0f));
  return b.add(BodyType::Static, at, plane, Vec3{10, 1, 10}, mat);
}

BodyId add_capsule_character(WorldBuilder& b, w::WorldPosition pos,
                             CharacterConfig cfg = CharacterConfig{}) {
  auto capsule = b.shape(capsule_desc(0.4f, 0.5f));
  return b.add_character(pos, capsule, Vec3{0.4f, 0.9f, 0.4f}, cfg);
}

bool has_char_event(const std::vector<CharacterContactEvent>& events,
                    CharacterEventKind kind, BodyId other = kInvalidBodyId) {
  return std::any_of(events.begin(), events.end(), [&](const auto& e) {
    return e.kind == kind && (other == kInvalidBodyId || e.other == other);
  });
}

// Rest center height of the default capsule on a slope plane
// through (250,0,250) with normal (-sin, cos, 0): the segment
// bottom end sits radius+skin from the plane along the normal.
double slope_rest_y(double x, double theta_deg) {
  const double t = theta_deg * kPi / 180.0;
  return 0.5 + (0.41 + std::sin(t) * (x - 250.0)) / std::cos(t);
}

BodyId add_slope(WorldBuilder& b, double theta_deg, PhysicsMaterial mat) {
  const double t = theta_deg * kPi / 180.0;
  auto plane = b.shape(plane_desc(
      Vec3{static_cast<float>(-std::sin(t)), static_cast<float>(std::cos(t)), 0.0f},
      0.0f));
  return b.add(BodyType::Static, w::WorldPosition{250, 0, 250}, plane,
               Vec3{10, 1, 10}, mat);
}

}  // namespace

// --- B1: flat walk ----------------------------------------------------------

TEST_CASE("B1 flat walk accelerates, cruises, and stops at the analytic "
          "friction distance",
          "[body]") {
  WorldBuilder b;
  add_ground(b, w::WorldPosition{250, 0, 250}, material(0.6f, 0.6f));
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero = add_capsule_character(b, w::WorldPosition{246, kRestY, 250});
  b.steps(10);
  REQUIRE(b.cstate(hero).grounded);

  b.input(hero, Vec3{6.0f, 0.0f, 0.0f});
  b.steps(90);  // 1.5 s: traction-limited accel mu_s*g = 5.886 -> ~6 m/s
  const CharacterState cruise = b.cstate(hero);
  CHECK(approx(cruise.actual_velocity.x, 6.0, 0.3));
  CHECK(cruise.grounded);
  CHECK(approx(b.state(hero).position.y, kRestY, 0.02));

  const double stop_x0 = b.state(hero).position.x;
  b.input(hero, Vec3{0.0f, 0.0f, 0.0f});
  for (int i = 0; i < 240 && horiz_speed(b.cstate(hero).velocity) > 0.01; ++i) {
    b.steps(1);
  }
  const double stopped_x = b.state(hero).position.x;
  const double analytic = 36.0 / (2.0 * 0.6 * kG);  // v^2 / (2 mu_d g)
  CHECK(approx(stopped_x - stop_x0, analytic, analytic * 0.10));
  CHECK(finite_state(b.state(hero)));
}

// --- B2: walkable slopes ------------------------------------------------------

TEST_CASE("B2 walkable slope: static hold, climb, and descent", "[body]") {
  WorldBuilder b;
  add_slope(b, 30.0, material(0.8f, 0.6f));
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero =
      add_capsule_character(b, w::WorldPosition{250, slope_rest_y(250, 30.0), 250});
  b.steps(10);
  REQUIRE(b.cstate(hero).grounded);
  CHECK(approx(b.cstate(hero).ground_slope_degrees, 30.0, 1.0));

  // Static hold: tan(30) = 0.577 <= mu_s 0.8 -> no slip.
  const double x0 = b.state(hero).position.x;
  b.steps(120);
  CHECK(std::abs(b.state(hero).position.x - x0) < 0.01);
  CHECK(b.cstate(hero).grounded);

  // Climb uphill.
  b.input(hero, Vec3{3.0f, 0.0f, 0.0f});
  b.steps(120);
  const BodyState climbed = b.state(hero);
  CHECK(climbed.position.x > x0 + 1.5);
  CHECK(b.cstate(hero).grounded);
  CHECK(approx(climbed.position.y, slope_rest_y(climbed.position.x, 30.0), 0.05));

  // Descend.
  b.input(hero, Vec3{-3.0f, 0.0f, 0.0f});
  b.steps(120);
  const BodyState descended = b.state(hero);
  CHECK(descended.position.x < climbed.position.x - 1.5);
  CHECK(b.cstate(hero).grounded);
  CHECK(approx(descended.position.y, slope_rest_y(descended.position.x, 30.0),
               0.05));
}

TEST_CASE("B2b walkable slope with insufficient static friction slides", "[body]") {
  WorldBuilder b;
  add_slope(b, 30.0, material(0.3f, 0.2f));  // tan30=0.577 > mu_s
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero =
      add_capsule_character(b, w::WorldPosition{250, slope_rest_y(250, 30.0), 250});
  b.steps(60);
  CHECK(b.state(hero).position.x < 249.5);  // slid downhill (-x)
}

// --- B3: steep slope ----------------------------------------------------------

TEST_CASE("B3 steep slope slides at the analytic acceleration and cannot be "
          "climbed",
          "[body]") {
  WorldBuilder b;
  add_slope(b, 60.0, material(0.3f, 0.3f));
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero =
      add_capsule_character(b, w::WorldPosition{252, slope_rest_y(252, 60.0), 250});
  b.steps(30);  // 0.5 s of sliding
  const CharacterState state = b.cstate(hero);
  CHECK(!state.grounded);
  CHECK(state.slope_contact);
  const double t = 60.0 * kPi / 180.0;
  const double analytic_a = kG * (std::sin(t) - 0.3 * std::cos(t));
  const Vec3 v = state.actual_velocity;
  const double downhill_speed = -(v.x * std::cos(t) + v.y * std::sin(t));
  CHECK(approx(downhill_speed, analytic_a * 0.5, analytic_a * 0.5 * 0.15 + 0.2));

  // Climb attempt from below: must not gain ground uphill.
  WorldBuilder b2;
  add_slope(b2, 60.0, material(0.3f, 0.3f));
  b2.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero2 =
      add_capsule_character(b2, w::WorldPosition{250, slope_rest_y(250, 60.0), 250});
  b2.input(hero2, Vec3{6.0f, 0.0f, 0.0f});
  b2.steps(60);
  CHECK(b2.state(hero2).position.x < 250.2);
}

// --- B4: steps ----------------------------------------------------------------

TEST_CASE("B4 step up 0.35 m climbs, 0.5 m blocks, step down stays grounded",
          "[body]") {
  WorldBuilder b;
  add_ground(b);
  auto step_box = b.shape(box_desc(Vec3{1.0f, 0.175f, 2.0f}));
  b.add(BodyType::Static, w::WorldPosition{252, 0.175, 250}, step_box,
        Vec3{1.0f, 0.175f, 2.0f});
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero = add_capsule_character(b, w::WorldPosition{248, kRestY, 250});
  b.steps(10);
  b.input(hero, Vec3{3.0f, 0.0f, 0.0f});
  b.steps(100);
  const BodyState on_step = b.state(hero);
  CHECK(on_step.position.x > 251.5);
  CHECK(approx(on_step.position.y, 0.35 + kRestY, 0.03));
  CHECK(b.cstate(hero).grounded);

  // Step back down: snap descent, no landing event.
  (void)b.world->drain_character_events();
  b.input(hero, Vec3{-3.0f, 0.0f, 0.0f});
  b.steps(120);
  CHECK(approx(b.state(hero).position.y, kRestY, 0.03));
  CHECK(b.cstate(hero).grounded);
  const auto events = b.world->drain_character_events();
  CHECK(!has_char_event(events, CharacterEventKind::Landed));

  // A 0.5 m step blocks.
  WorldBuilder b2;
  add_ground(b2);
  auto tall_box = b2.shape(box_desc(Vec3{1.0f, 0.25f, 2.0f}));
  b2.add(BodyType::Static, w::WorldPosition{252, 0.25, 250}, tall_box,
         Vec3{1.0f, 0.25f, 2.0f});
  b2.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero2 =
      add_capsule_character(b2, w::WorldPosition{248, kRestY, 250});
  b2.steps(10);
  b2.input(hero2, Vec3{3.0f, 0.0f, 0.0f});
  b2.steps(120);
  CHECK(b2.state(hero2).position.x <= 250.65);
  CHECK(approx(b2.state(hero2).position.y, kRestY, 0.03));
  CHECK(b2.cstate(hero2).grounded);
}

// --- B5/B6: jump, fall, land, ceiling ------------------------------------------

TEST_CASE("B5 jump apex, airtime, and landing impact match ballistics",
          "[body]") {
  WorldBuilder b;
  add_ground(b);
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero = add_capsule_character(b, w::WorldPosition{250, kRestY, 250});
  b.steps(10);
  REQUIRE(b.cstate(hero).grounded);
  (void)b.world->drain_character_events();

  b.input(hero, Vec3{0.0f, 0.0f, 0.0f}, true);
  double apex = 0.0;
  int air_steps = 0;
  bool landed = false;
  for (int i = 0; i < 180 && !landed; ++i) {
    b.steps(1);
    apex = std::max(apex, b.state(hero).position.y);
    const auto events = b.world->drain_character_events();
    if (has_char_event(events, CharacterEventKind::Landed)) landed = true;
    if (!b.cstate(hero).grounded) ++air_steps;
  }
  REQUIRE(landed);
  const double analytic_apex = 5.5 * 5.5 / (2.0 * kG);
  CHECK(approx(apex - kRestY, analytic_apex, analytic_apex * 0.05 + 0.02));
  const double analytic_airtime_steps = 2.0 * 5.5 / kG / kDt;
  CHECK(std::abs(air_steps - analytic_airtime_steps) <= 3.0);
  CHECK(approx(b.cstate(hero).last_landing_impact_mps, 5.5, 0.35));
  CHECK(b.cstate(hero).grounded);
  CHECK(approx(b.state(hero).position.y, kRestY, 0.02));
}

TEST_CASE("B6 ceiling zeroes upward velocity without penetration", "[body]") {
  WorldBuilder b;
  add_ground(b);
  auto ceiling = b.shape(box_desc(Vec3{3.0f, 0.25f, 3.0f}));
  b.add(BodyType::Static, w::WorldPosition{250, 2.25, 250}, ceiling,
        Vec3{3.0f, 0.25f, 3.0f});
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero = add_capsule_character(b, w::WorldPosition{250, kRestY, 250});
  b.steps(10);
  b.input(hero, Vec3{0.0f, 0.0f, 0.0f}, true);
  double apex = 0.0;
  bool saw_ceiling = false;
  for (int i = 0; i < 180; ++i) {
    b.steps(1);
    apex = std::max(apex, b.state(hero).position.y);
    if (b.cstate(hero).ceiling_contact) saw_ceiling = true;
    if (i > 5 && b.cstate(hero).grounded) break;
  }
  CHECK(saw_ceiling);
  CHECK(apex <= 1.12);  // ceiling bottom 2.0 - capsule top 0.9 - skin
  CHECK(b.cstate(hero).grounded);
}

// --- B7: pushing ---------------------------------------------------------------

TEST_CASE("B7 Push policy moves a crate within the impulse cap; Block and "
          "wall-backed crates stop the character",
          "[body]") {
  WorldBuilder b;
  add_ground(b);
  auto crate_shape = b.shape(box_desc(Vec3{0.4f, 0.4f, 0.4f}));
  const BodyId crate = b.add(BodyType::Dynamic, w::WorldPosition{250.5, 0.4, 250},
                             crate_shape, Vec3{0.4f, 0.4f, 0.4f},
                             material(0.5f, 0.5f, 0.0f, 50.0f));
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero = add_capsule_character(b, w::WorldPosition{248, kRestY, 250});
  b.steps(10);
  b.input(hero, Vec3{3.0f, 0.0f, 0.0f});
  b.steps(120);
  CHECK(b.state(crate).position.x > 251.5);
  CHECK(b.state(hero).position.x > 250.5);
  CHECK(b.cstate(hero).pushes_total > 0);
  const auto events = b.world->drain_character_events();
  for (const auto& e : events) {
    if (e.kind == CharacterEventKind::Pushed) CHECK(e.impulse_ns <= 50.0 + 1e-9);
  }

  // Block policy: heavy crate obstructs, no push.
  WorldBuilder b2;
  add_ground(b2);
  auto crate_shape2 = b2.shape(box_desc(Vec3{0.4f, 0.4f, 0.4f}));
  const BodyId crate2 = b2.add(BodyType::Dynamic, w::WorldPosition{250.5, 0.4, 250},
                               crate_shape2, Vec3{0.4f, 0.4f, 0.4f},
                               material(0.5f, 0.5f, 0.0f, 50.0f));
  CharacterInteractionPolicy block;
  block.mode = CharacterInteractionMode::Block;
  REQUIRE(b2.world->set_body_character_interaction(crate2, block).ok());
  b2.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero2 =
      add_capsule_character(b2, w::WorldPosition{248, kRestY, 250});
  b2.steps(10);
  b2.input(hero2, Vec3{3.0f, 0.0f, 0.0f});
  b2.steps(120);
  CHECK(std::abs(b2.state(crate2).position.x - 250.5) < 0.05);
  CHECK(b2.state(hero2).position.x <= 250.5 - 0.8 + 0.05);
  CHECK(b2.cstate(hero2).pushes_total == 0);

  // Wall-backed Push crate wedges and stops the character.
  WorldBuilder b3;
  add_ground(b3);
  auto crate_shape3 = b3.shape(box_desc(Vec3{0.4f, 0.4f, 0.4f}));
  const BodyId crate3 = b3.add(BodyType::Dynamic, w::WorldPosition{252.3, 0.4, 250},
                               crate_shape3, Vec3{0.4f, 0.4f, 0.4f},
                               material(0.5f, 0.5f, 0.0f, 50.0f));
  auto wall_shape = b3.shape(box_desc(Vec3{0.25f, 1.0f, 2.0f}));
  b3.add(BodyType::Static, w::WorldPosition{252.95, 1.0, 250}, wall_shape,
         Vec3{0.25f, 1.0f, 2.0f});
  b3.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero3 =
      add_capsule_character(b3, w::WorldPosition{249, kRestY, 250});
  b3.steps(10);
  b3.input(hero3, Vec3{3.0f, 0.0f, 0.0f});
  b3.steps(180);
  CHECK(std::abs(b3.state(crate3).position.x - 252.3) < 0.1);
  CHECK(b3.state(hero3).position.x <= 251.6);
}

// --- B8: platform carry ---------------------------------------------------------

TEST_CASE("B8 moving platform carries the character", "[body]") {
  WorldBuilder b;
  add_ground(b);
  auto platform_shape = b.shape(box_desc(Vec3{2.0f, 0.25f, 2.0f}));
  const BodyId platform = b.add(BodyType::Kinematic,
                                w::WorldPosition{250, 0.25, 250}, platform_shape,
                                Vec3{2.0f, 0.25f, 2.0f});
  REQUIRE(b.world->set_body_velocity(platform, Vec3{1.5f, 0.0f, 0.0f}, Vec3{})
              .ok());
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero =
      add_capsule_character(b, w::WorldPosition{250, 0.5 + kRestY, 250});
  b.steps(120);
  const double platform_dx = b.state(platform).position.x - 250.0;
  const double hero_dx = b.state(hero).position.x - 250.0;
  CHECK(platform_dx > 2.5);
  CHECK(approx(hero_dx, platform_dx, 0.05));
  CHECK(b.cstate(hero).grounded);
  CHECK(b.cstate(hero).ground_body == platform);
}

// --- B9: external impulse -------------------------------------------------------

TEST_CASE("B9 external impulse knockback matches J/m and friction stopping",
          "[body]") {
  WorldBuilder b;
  add_ground(b, w::WorldPosition{250, 0, 250}, material(0.5f, 0.5f));
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero = add_capsule_character(b, w::WorldPosition{246, kRestY, 250});
  b.steps(10);
  REQUIRE(b.world->apply_character_impulse(hero, Vec3{400.0f, 0.0f, 0.0f}).ok());
  b.steps(1);
  CHECK(approx(b.cstate(hero).velocity.x, 5.0 - 0.5 * kG * kDt, 0.1));
  const double x0 = 246.0;
  for (int i = 0; i < 300 && horiz_speed(b.cstate(hero).velocity) > 0.01; ++i) {
    b.steps(1);
  }
  const double analytic = 25.0 / (2.0 * 0.5 * kG);
  CHECK(approx(b.state(hero).position.x - x0, analytic, analytic * 0.10));
}

// --- B10: snow surface ------------------------------------------------------------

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

TEST_CASE("B10 snow surface lengthens stopping, caps speed, and sinks the "
          "character",
          "[body]") {
  auto knockback_distance = [](bool snow) {
    WorldBuilder b;
    add_ground(b, w::WorldPosition{250, 0, 250}, material(0.5f, 0.5f));
    SnowProvider provider;
    if (snow) b.world->set_surface_state_provider(&provider);
    b.activate_around(w::WorldPosition{250, 0, 250});
    const BodyId hero =
        add_capsule_character(b, w::WorldPosition{246, kRestY, 250});
    b.steps(10);
    const double rest_y = b.state(hero).position.y;
    REQUIRE(b.world->apply_character_impulse(hero, Vec3{160.0f, 0.0f, 0.0f}).ok());
    for (int i = 0; i < 900 && horiz_speed(b.cstate(hero).velocity) > 0.01; ++i) {
      b.steps(1);
    }
    return std::pair<double, double>{b.state(hero).position.x - 246.0, rest_y};
  };
  const auto hard = knockback_distance(false);
  const auto snow = knockback_distance(true);
  CHECK(snow.first >= 3.0 * hard.first);
  CHECK(approx(hard.second, kRestY, 0.02));
  CHECK(approx(snow.second, kRestY - 0.18, 0.03));  // sinkage 0.3*1*0.6

  // Top speed under full wish.
  auto top_speed = [](bool snow) {
    WorldBuilder b;
    add_ground(b, w::WorldPosition{250, 0, 250}, material(0.5f, 0.5f));
    SnowProvider provider;
    if (snow) b.world->set_surface_state_provider(&provider);
    b.activate_around(w::WorldPosition{250, 0, 250});
    const BodyId hero =
        add_capsule_character(b, w::WorldPosition{246, kRestY, 250});
    b.steps(10);
    b.input(hero, Vec3{6.0f, 0.0f, 0.0f});
    b.steps(360);
    return horiz_speed(b.cstate(hero).actual_velocity);
  };
  CHECK(top_speed(false) > 5.5);
  CHECK(top_speed(true) < 3.2);
}

// --- B11: teleport ----------------------------------------------------------------

TEST_CASE("B11 teleport commits reset ground state and apply velocity policies",
          "[body]") {
  WorldBuilder b;
  add_ground(b);
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero = add_capsule_character(b, w::WorldPosition{248, kRestY, 250});
  b.steps(10);
  b.input(hero, Vec3{3.0f, 0.0f, 0.0f});
  b.steps(60);
  REQUIRE(b.cstate(hero).velocity.x > 2.0);

  // Reset: lands at the target with zero velocity.
  TeleportCommitRequest reset;
  reset.body = hero;
  reset.position = w::WorldPosition{255, kRestY, 250};
  reset.velocity_policy = TeleportVelocityPolicy::Reset;
  REQUIRE(b.world->queue_teleport_commit(reset).ok());
  b.input(hero, Vec3{0.0f, 0.0f, 0.0f});
  b.steps(1);
  CHECK(approx(b.state(hero).position.x, 255.0, 0.02));
  CHECK(horiz_speed(b.cstate(hero).velocity) < 0.05);
  CHECK(b.cstate(hero).grounded);

  // Preserve: walking velocity survives the commit.
  b.input(hero, Vec3{3.0f, 0.0f, 0.0f});
  b.steps(60);
  TeleportCommitRequest preserve;
  preserve.body = hero;
  preserve.position = w::WorldPosition{248, kRestY, 250};
  preserve.velocity_policy = TeleportVelocityPolicy::Preserve;
  REQUIRE(b.world->queue_teleport_commit(preserve).ok());
  b.steps(1);
  CHECK(approx(b.state(hero).position.x, 248.0 + 3.0 * kDt, 0.05));

  // Transform: +90 degree yaw rotates (3,0,0) to (0,0,-3).
  TeleportCommitRequest transform;
  transform.body = hero;
  transform.position = w::WorldPosition{250, kRestY, 250};
  transform.orientation =
      Quat::from_axis_angle(Vec3{0.0f, 1.0f, 0.0f}, static_cast<float>(kPi / 2));
  transform.velocity_policy = TeleportVelocityPolicy::Transform;
  REQUIRE(b.world->queue_teleport_commit(transform).ok());
  b.input(hero, Vec3{0.0f, 0.0f, 0.0f});
  b.steps(1);
  CHECK(approx(b.cstate(hero).velocity.z, -3.0, 0.25));
  CHECK(std::abs(b.cstate(hero).velocity.x) < 0.25);

  // Set: explicit velocity replaces own velocity.
  TeleportCommitRequest set;
  set.body = hero;
  set.position = w::WorldPosition{250, kRestY, 250};
  set.orientation = Quat{};
  set.velocity_policy = TeleportVelocityPolicy::Set;
  set.set_velocity = Vec3{0.0f, 0.0f, 2.0f};
  REQUIRE(b.world->queue_teleport_commit(set).ok());
  b.steps(1);
  CHECK(approx(b.cstate(hero).velocity.z, 2.0, 0.25));
}

// --- B12: lifecycle -----------------------------------------------------------------

TEST_CASE("B12 lifecycle: validation, detach, ground destruction, body "
          "destruction",
          "[body]") {
  WorldBuilder b;
  const BodyId ground = add_ground(b);
  b.activate_around(w::WorldPosition{250, 0, 250});
  auto capsule = b.shape(capsule_desc(0.4f, 0.5f));
  const BodyId plain = b.add(BodyType::Kinematic, w::WorldPosition{248, kRestY, 250},
                             capsule, Vec3{0.4f, 0.9f, 0.4f});
  // Attach validation.
  CHECK(b.world->attach_character(plain, CharacterConfig{}).error().code ==
        ErrorCode::InvalidArgument);
  CharacterConfig bad;
  bad.max_slope_degrees = 120.0;
  const BodyId hero = add_capsule_character(b, w::WorldPosition{250, kRestY, 250});
  CHECK(b.world->attach_character(hero, CharacterConfig{}).error().code ==
        ErrorCode::AlreadyExists);
  CHECK(b.world->set_character_config(hero, bad).error().code ==
        ErrorCode::InvalidArgument);
  CharacterInput nan_input;
  nan_input.wish_velocity = Vec3{std::nanf(""), 0.0f, 0.0f};
  CHECK(b.world->set_character_input(hero, nan_input).error().code ==
        ErrorCode::InvalidArgument);
  // Surface shape cannot be a character.
  auto mesh_desc = box_desc(Vec3{0.4f, 0.4f, 0.4f});
  mesh_desc.kind = ShapeKind::TriangleMesh;
  mesh_desc.vertices = {Vec3{0, 0, 0}, Vec3{1, 0, 0}, Vec3{0, 0, 1}};
  mesh_desc.triangles = {{0, 1, 2}};
  auto mesh = b.shape(mesh_desc);
  BodyDesc mesh_body;
  mesh_body.id = BodyId{43, 9001};
  mesh_body.type = BodyType::Kinematic;
  mesh_body.character = true;
  mesh_body.position = w::WorldPosition{252, kRestY, 250};
  mesh_body.shape = mesh;
  mesh_body.collider_half_extents = Vec3{1.0f, 1.0f, 1.0f};
  REQUIRE(b.world->register_body(mesh_body).ok());
  CHECK(b.world->attach_character(mesh_body.id, CharacterConfig{}).error().code ==
        ErrorCode::InvalidArgument);

  // Detach: input no longer moves the body.
  b.steps(10);
  REQUIRE(b.world->detach_character(hero).ok());
  b.steps(30);
  CHECK(approx(b.state(hero).position.x, 250.0, 1e-9));
  CHECK(b.world->character_state(hero).error().code == ErrorCode::NotFound);
  CHECK(has_char_event(b.world->drain_character_events(),
                       CharacterEventKind::Detached, kInvalidBodyId));

  // Ground destruction: the character falls.
  REQUIRE(b.world->attach_character(hero, CharacterConfig{}).ok());
  b.steps(10);
  REQUIRE(b.cstate(hero).grounded);
  REQUIRE(b.world->unregister_body(ground).ok());
  b.steps(30);
  CHECK(!b.cstate(hero).grounded);
  CHECK(b.state(hero).position.y < kRestY - 0.5);
  CHECK(finite_state(b.state(hero)));

  // Body destruction: controller state is gone, Detached emitted.
  REQUIRE(b.world->unregister_body(hero).ok());
  CHECK(b.world->character_state(hero).error().code == ErrorCode::NotFound);
  CHECK(has_char_event(b.world->drain_character_events(),
                       CharacterEventKind::Detached, kInvalidBodyId));
}

// --- B13: determinism -----------------------------------------------------------------

namespace {
std::vector<std::pair<double, double>> run_script(JobSystem* jobs,
                                                  std::uint32_t workers) {
  WorldBuilder b;
  if (jobs != nullptr) {
    PhysicsWorldConfig cfg;
    cfg.step_seconds = kDt;
    cfg.gravity_y = -kG;
    cfg.job_system = jobs;
    cfg.broadphase_workers = workers;
    cfg.narrowphase_workers = workers;
    b.with_config(cfg);
  }
  add_ground(b);
  auto step_box = b.shape(box_desc(Vec3{1.0f, 0.175f, 2.0f}));
  b.add(BodyType::Static, w::WorldPosition{252, 0.175, 250}, step_box,
        Vec3{1.0f, 0.175f, 2.0f});
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero = add_capsule_character(b, w::WorldPosition{248, kRestY, 250});
  std::vector<std::pair<double, double>> trace;
  for (int i = 0; i < 240; ++i) {
    if (i == 10) b.input(hero, Vec3{3.0f, 0.0f, 1.0f});
    if (i == 60) b.input(hero, Vec3{3.0f, 0.0f, 1.0f}, true);
    if (i == 140) b.input(hero, Vec3{-2.0f, 0.0f, -1.0f});
    if (i == 200) b.input(hero, Vec3{0.0f, 0.0f, 0.0f});
    b.steps(1);
    const BodyState s = b.state(hero);
    trace.emplace_back(s.position.x, s.position.y);
  }
  return trace;
}
}  // namespace

TEST_CASE("B13 fixed input reproduces bitwise across runs and worker counts",
          "[body]") {
  const auto a = run_script(nullptr, 1);
  const auto b = run_script(nullptr, 1);
  REQUIRE(a.size() == b.size());
  for (std::size_t i = 0; i < a.size(); ++i) {
    CHECK(a[i].first == b[i].first);
    CHECK(a[i].second == b[i].second);
  }
  JobSystem jobs(4);
  jobs.start();
  const auto c = run_script(&jobs, 4);
  jobs.stop();
  REQUIRE(a.size() == c.size());
  for (std::size_t i = 0; i < a.size(); ++i) {
    CHECK(a[i].first == c[i].first);
    CHECK(a[i].second == c[i].second);
  }
}

// --- B14: depenetration -----------------------------------------------------------------

TEST_CASE("B14 depenetration resolves shallow overlap and fails named when "
          "embedded",
          "[body]") {
  WorldBuilder b;
  add_ground(b);
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero =
      add_capsule_character(b, w::WorldPosition{250, kRestY - 0.2, 250});
  b.steps(3);
  CHECK(approx(b.state(hero).position.y, kRestY, 0.02));
  CHECK(b.cstate(hero).grounded);
  CHECK(!b.cstate(hero).stuck);

  // Embedded in a 0.5 m gap (capsule diameter 0.8): named failure.
  WorldBuilder b2;
  add_ground(b2);
  auto wall_shape = b2.shape(box_desc(Vec3{0.25f, 2.0f, 2.0f}));
  b2.add(BodyType::Static, w::WorldPosition{249.5, 2.0, 250}, wall_shape,
         Vec3{0.25f, 2.0f, 2.0f});
  b2.add(BodyType::Static, w::WorldPosition{250.5, 2.0, 250}, wall_shape,
         Vec3{0.25f, 2.0f, 2.0f});
  b2.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero2 =
      add_capsule_character(b2, w::WorldPosition{250, kRestY, 250});
  b2.steps(5);
  const CharacterState state = b2.cstate(hero2);
  CHECK(state.stuck);
  CHECK(state.depenetration_failures > 0);
  CHECK(approx(b2.state(hero2).position.x, 250.0, 1e-9));
  CHECK(finite_state(b2.state(hero2)));
  CHECK(has_char_event(b2.world->drain_character_events(),
                       CharacterEventKind::DepenetrationFailed, kInvalidBodyId));
}

// --- B15/B16/B17: character pairs, wall slide, tunneling ---------------------------------

TEST_CASE("B15 character vs character blocks without interpenetration", "[body]") {
  WorldBuilder b;
  add_ground(b);
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId a = add_capsule_character(b, w::WorldPosition{248, kRestY, 250});
  const BodyId c = add_capsule_character(b, w::WorldPosition{252, kRestY, 250});
  b.steps(10);
  b.input(a, Vec3{3.0f, 0.0f, 0.0f});
  b.input(c, Vec3{-3.0f, 0.0f, 0.0f});
  b.steps(120);
  const double ax = b.state(a).position.x;
  const double cx = b.state(c).position.x;
  CHECK(ax < cx);
  CHECK(cx - ax >= 0.78);
  CHECK(b.cstate(a).grounded);
  CHECK(b.cstate(c).grounded);
}

TEST_CASE("B16 diagonal input slides along a wall", "[body]") {
  WorldBuilder b;
  add_ground(b);
  auto wall_shape = b.shape(box_desc(Vec3{0.25f, 2.0f, 5.0f}));
  b.add(BodyType::Static, w::WorldPosition{251.25, 2.0, 250}, wall_shape,
        Vec3{0.25f, 2.0f, 5.0f});
  b.activate_around(w::WorldPosition{250, 0, 250});
  const BodyId hero =
      add_capsule_character(b, w::WorldPosition{248, kRestY, 247});
  b.steps(10);
  b.input(hero, Vec3{3.0f, 0.0f, 3.0f});
  b.steps(120);
  const BodyState s = b.state(hero);
  CHECK(s.position.x <= 250.62);
  CHECK(s.position.x + 0.4 <= 251.02);
  CHECK(s.position.z > 249.5);
}

TEST_CASE("B17 high-speed character does not tunnel through a thin wall",
          "[body]") {
  WorldBuilder b;
  // High-traction ground: acceleration is traction-capped
  // (min(max_acceleration, mu_s*g)), so reaching 40 m/s needs
  // mu_s*g above the acceleration budget.
  auto ground_shape = b.shape(plane_desc(Vec3{0, 1, 0}, 0.0f));
  b.add(BodyType::Static, w::WorldPosition{250, 0, 250}, ground_shape,
        Vec3{10, 1, 10}, material(4.0f, 4.0f));
  auto wall_shape = b.shape(box_desc(Vec3{0.05f, 2.0f, 3.0f}));
  b.add(BodyType::Static, w::WorldPosition{252, 2.0, 250}, wall_shape,
        Vec3{0.05f, 2.0f, 3.0f});
  b.activate_around(w::WorldPosition{250, 0, 250});
  CharacterConfig cfg;
  cfg.max_speed_mps = 40.0;
  const BodyId hero =
      add_capsule_character(b, w::WorldPosition{246, kRestY, 250}, cfg);
  b.steps(10);
  b.input(hero, Vec3{40.0f, 0.0f, 0.0f});
  b.steps(60);
  const double x = b.state(hero).position.x;
  CHECK(x > 251.0);
  CHECK(x <= 251.57);
}

// --- B18: sleeping wake ---------------------------------------------------------------------

TEST_CASE("B18 pushing a sleeping crate wakes it through the formal channel",
          "[body]") {
  WorldBuilder b;
  add_ground(b);
  auto crate_shape = b.shape(box_desc(Vec3{0.4f, 0.4f, 0.4f}));
  const BodyId crate = b.add(BodyType::Dynamic, w::WorldPosition{250.5, 0.4, 250},
                             crate_shape, Vec3{0.4f, 0.4f, 0.4f},
                             material(0.5f, 0.5f, 0.0f, 50.0f));
  b.activate_around(w::WorldPosition{250, 0, 250});
  b.steps(240);
  REQUIRE(b.state(crate).sleeping);
  (void)b.world->drain_events();
  const BodyId hero = add_capsule_character(b, w::WorldPosition{248, kRestY, 250});
  b.steps(5);
  b.input(hero, Vec3{3.0f, 0.0f, 0.0f});
  bool woke = false;
  for (int i = 0; i < 120 && !woke; ++i) {
    b.steps(1);
    const auto events = b.world->drain_events();
    woke = std::any_of(events.begin(), events.end(), [&](const PhysicsEvent& e) {
      return e.kind == PhysicsEventKind::BodyWoke && e.body == crate;
    });
  }
  CHECK(woke);
  b.steps(60);
  CHECK(b.state(crate).position.x > 250.6);
}

// --- B19: box and compound characters ----------------------------------------------------------

TEST_CASE("B19 box and compound characters walk and climb steps", "[body]") {
  WorldBuilder b;
  add_ground(b);
  auto step_box = b.shape(box_desc(Vec3{1.0f, 0.175f, 2.0f}));
  b.add(BodyType::Static, w::WorldPosition{252, 0.175, 250}, step_box,
        Vec3{1.0f, 0.175f, 2.0f});
  b.activate_around(w::WorldPosition{250, 0, 250});
  auto box_shape = b.shape(box_desc(Vec3{0.35f, 0.9f, 0.35f}));
  const BodyId box_hero = b.add_character(w::WorldPosition{248, kRestY, 248},
                                          box_shape, Vec3{0.35f, 0.9f, 0.35f});
  b.steps(10);
  REQUIRE(b.cstate(box_hero).grounded);
  b.input(box_hero, Vec3{3.0f, 0.0f, 0.0f});
  b.steps(120);
  CHECK(b.state(box_hero).position.x > 252.5);
  CHECK(approx(b.state(box_hero).position.y, 0.35 + kRestY, 0.03));

  // Compound: lower box + upper sphere, bottom at center - 0.9.
  ShapeDesc compound;
  compound.kind = ShapeKind::Compound;
  auto lower = std::make_shared<ShapeDesc>(box_desc(Vec3{0.35f, 0.5f, 0.35f}));
  auto upper = std::make_shared<ShapeDesc>(sphere_desc(0.35f));
  CompoundChildDesc child_a;
  child_a.shape = lower;
  child_a.position = Vec3{0.0f, -0.4f, 0.0f};
  CompoundChildDesc child_b;
  child_b.shape = upper;
  child_b.position = Vec3{0.0f, 0.4f, 0.0f};
  compound.children = {child_a, child_b};
  auto compound_shape = b.shape(compound);
  const BodyId compound_hero = b.add_character(
      w::WorldPosition{248, kRestY, 252}, compound_shape,
      Vec3{0.35f, 0.9f, 0.35f});
  b.steps(10);
  REQUIRE(b.cstate(compound_hero).grounded);
  b.input(compound_hero, Vec3{3.0f, 0.0f, 0.0f});
  b.steps(120);
  CHECK(b.state(compound_hero).position.x > 252.5);
  CHECK(approx(b.state(compound_hero).position.y, 0.35 + kRestY, 0.03));
}

// --- B20: query failure honesty ------------------------------------------------------------------

TEST_CASE("B20 unavailable shape data fails named; stale own shape holds "
          "position",
          "[body]") {
  WorldBuilder b;
  add_ground(b);
  b.activate_around(w::WorldPosition{250, 0, 250});

  // A coplanar hull passes desc validation but fails cooking
  // (degenerate). No body can register against the failed shape
  // (bounds validation surfaces the cook error), so a character
  // can never be attached over unavailable geometry: the
  // failure is named at the registration boundary.
  ShapeDesc bad_hull;
  bad_hull.kind = ShapeKind::ConvexHull;
  bad_hull.points = {Vec3{-0.5f, -0.5f, 0.0f}, Vec3{0.5f, -0.5f, 0.0f},
                     Vec3{-0.5f, 0.5f, 0.0f}, Vec3{0.5f, 0.5f, 0.0f}};
  auto bad_handle = b.world->request_shape(bad_hull);
  REQUIRE(bad_handle.ok());
  auto bad_state = b.world->wait_shape_ready(bad_handle.value(), 5.0);
  REQUIRE(bad_state.ok());
  CHECK(bad_state.value() == ShapeState::Failed);
  BodyDesc bad_body;
  bad_body.id = BodyId{43, 900};
  bad_body.type = BodyType::Kinematic;
  bad_body.character = true;
  bad_body.position = w::WorldPosition{248, kRestY, 250};
  bad_body.shape = bad_handle.value();
  bad_body.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
  CHECK(!b.world->register_body(bad_body).ok());

  // A cook-version bump makes every live shape stale: the
  // broadphase generation excludes stale-version shapes, so
  // sweeping would silently pass through geometry. The
  // character phase must hold position with a named
  // QueryFailed instead (recovery is recook + re-register at
  // world level).
  const BodyId hero = add_capsule_character(b, w::WorldPosition{248, kRestY, 250});
  b.steps(10);
  REQUIRE(b.cstate(hero).grounded);
  REQUIRE(b.world->set_shape_cook_version(kCollisionCookVersion + 1).ok());
  const BodyState before = b.state(hero);
  b.input(hero, Vec3{3.0f, 0.0f, 0.0f});
  b.steps(30);
  const BodyState after = b.state(hero);
  CHECK(after.position.x == before.position.x);
  CHECK(after.position.y == before.position.y);
  CHECK(b.cstate(hero).query_failures > 0);
  const auto events = b.world->drain_character_events();
  CHECK(has_char_event(events, CharacterEventKind::QueryFailed, kInvalidBodyId));
  CHECK(finite_state(after));
}
