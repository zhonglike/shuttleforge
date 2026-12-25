// WEFTFORGE rigid-body solver tests (WF-M5-005; gates G1-G8 in
// docs/design/M5_005_SOLVER_DESIGN.md section 10). Every scene uses
// repeatable input, an independent first-principles reference
// computed in the test (never solver code), stated error
// thresholds, and repeat-run determinism checks. All tests are
// deterministic: fixed inputs, no wall-clock assertions.

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <vector>

#include "weftforge/core/job_system.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/physics/rigid_solver.h"
#include "weftforge/physics/surface_material.h"
#include "weftforge/physics/teleport_adapter.h"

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

bool approx(double a, double b, double tol) { return std::abs(a - b) <= tol; }
double speed_of(const Vec3& v) {
  return std::sqrt(static_cast<double>(v.x) * v.x + static_cast<double>(v.y) * v.y +
                   static_cast<double>(v.z) * v.z);
}
bool finite_state(const BodyState& s) {
  return std::isfinite(s.position.x) && std::isfinite(s.position.y) &&
         std::isfinite(s.position.z) && std::isfinite(s.linear_velocity.x) &&
         std::isfinite(s.linear_velocity.y) && std::isfinite(s.linear_velocity.z) &&
         std::isfinite(s.angular_velocity.x) && std::isfinite(s.angular_velocity.y) &&
         std::isfinite(s.angular_velocity.z);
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
    // Async cooking (JobSystem worlds) must finish before bodies
    // may register against the shape.
    REQUIRE(world->wait_shape_ready(handle.value(), 5.0).ok());
    return handle.value();
  }
  BodyId add(BodyType type, w::WorldPosition position, ShapeHandle shape, Vec3 half,
             PhysicsMaterial material = PhysicsMaterial{}, Quat orientation = Quat{},
             Vec3 velocity = Vec3{}, Vec3 angular = Vec3{}) {
    BodyDesc desc;
    desc.id = BodyId{41, next_counter++};
    desc.type = type;
    desc.position = position;
    desc.orientation = orientation;
    desc.shape = shape;
    desc.material = material;
    desc.collider_half_extents = half;
    desc.linear_velocity = velocity;
    desc.angular_velocity = angular;
    REQUIRE(world->register_body(desc).ok());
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
  void steps(int n) {
    for (int i = 0; i < n; ++i) world->step_once();
  }
};

PhysicsMaterial material(float mu_s, float mu_d, float restitution = 0.0f,
                         float density = 1000.0f) {
  PhysicsMaterial m;
  m.static_friction = mu_s;
  m.dynamic_friction = mu_d;
  m.restitution = restitution;
  m.density = density;
  return m;
}

BodyId add_ground(WorldBuilder& b, w::WorldPosition at = w::WorldPosition{250, 0, 250},
                  PhysicsMaterial mat = material(0.6f, 0.6f)) {
  auto plane = b.shape(plane_desc(Vec3{0, 1, 0}, 0.0f));
  return b.add(BodyType::Static, at, plane, Vec3{10, 1, 10}, mat);
}

double max_penetration(PhysicsWorld& world) {
  double worst = 0.0;
  for (const ContactManifold& m : *world.contact_manifolds()) {
    for (const ContactPoint& p : m.points) {
      worst = std::max(worst, static_cast<double>(p.penetration_depth));
    }
  }
  return worst;
}

struct BodySnapshot {
  BodyId id;
  double px, py, pz;
  float qx, qy, qz, qw;
  float vx, vy, vz, wx, wy, wz;
  bool sleeping;
};

BodySnapshot snap(WorldBuilder& b, BodyId id) {
  const BodyState s = b.state(id);
  return BodySnapshot{id, s.position.x, s.position.y, s.position.z,
                      s.orientation.x, s.orientation.y, s.orientation.z, s.orientation.w,
                      s.linear_velocity.x, s.linear_velocity.y, s.linear_velocity.z,
                      s.angular_velocity.x, s.angular_velocity.y, s.angular_velocity.z,
                      s.sleeping};
}

bool bitwise_equal(const BodySnapshot& a, const BodySnapshot& b) {
  return a.px == b.px && a.py == b.py && a.pz == b.pz && a.qx == b.qx && a.qy == b.qy &&
         a.qz == b.qz && a.qw == b.qw && a.vx == b.vx && a.vy == b.vy && a.vz == b.vz &&
         a.wx == b.wx && a.wy == b.wy && a.wz == b.wz && a.sleeping == b.sleeping;
}

bool has_event(const std::vector<PhysicsEvent>& events, PhysicsEventKind kind,
               BodyId body = kInvalidBodyId) {
  return std::any_of(events.begin(), events.end(), [&](const PhysicsEvent& e) {
    return e.kind == kind && (body == kInvalidBodyId || e.body == body);
  });
}

}  // namespace

// --- G1: basic motion integration ------------------------------------------

TEST_CASE("G1 free fall matches semi-implicit Euler closed form", "[solver]") {
  WorldBuilder b;
  auto sphere = b.shape(sphere_desc(0.5f));
  const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, 100, 250}, sphere,
                          Vec3{0.5f, 0.5f, 0.5f});
  b.activate_around(w::WorldPosition{250, 100, 250});
  b.steps(60);
  const BodyState s = b.state(id);
  // v_n = -g*dt*n; y_n = y0 - g*dt^2 * n(n+1)/2 (independent reference).
  REQUIRE(approx(s.linear_velocity.y, -kG * kDt * 60, 1e-4));
  REQUIRE(approx(s.position.y, 100.0 - kG * kDt * kDt * 60 * 61 / 2.0, 1e-4));
  REQUIRE(approx(s.position.x, 250.0, 1e-9));
}

TEST_CASE("G1 projectile and torque-free spin", "[solver]") {
  WorldBuilder b(0.0);
  auto sphere = b.shape(sphere_desc(0.5f));
  const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, 10, 250}, sphere,
                          Vec3{0.5f, 0.5f, 0.5f}, material(0.5f, 0.5f), Quat{},
                          Vec3{3.0f, 0.0f, 0.0f}, Vec3{0.0f, 0.0f, 2.0f});
  b.activate_around(w::WorldPosition{250, 10, 250});
  b.steps(60);
  const BodyState s = b.state(id);
  REQUIRE(approx(s.position.x, 253.0, 1e-4));
  REQUIRE(approx(s.angular_velocity.z, 2.0, 1e-5));
  const Vec3 rotated = s.orientation.rotate(Vec3{1, 0, 0});
  const double angle = std::atan2(rotated.y, rotated.x);
  REQUIRE(approx(angle, 2.0, 1e-3));
}

TEST_CASE("G1 linear damping discrete form", "[solver]") {
  WorldBuilder b(0.0);
  SolverSettings settings = solver_settings_default();
  settings.linear_damping = 0.5f;
  REQUIRE(b.world->set_solver_settings(settings).ok());
  auto sphere = b.shape(sphere_desc(0.5f));
  const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, 10, 250}, sphere,
                          Vec3{0.5f, 0.5f, 0.5f}, material(0.5f, 0.5f), Quat{},
                          Vec3{4.0f, 0.0f, 0.0f});
  b.activate_around(w::WorldPosition{250, 10, 250});
  b.steps(120);
  const double expected = 4.0 * std::pow(1.0 / (1.0 + 0.5 * kDt), 120);
  REQUIRE(approx(b.state(id).linear_velocity.x, expected, 1e-4));
}

TEST_CASE("G1 position correction never changes real velocity", "[solver]") {
  WorldBuilder b(0.0);  // no gravity: only correction can act
  add_ground(b);
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  // Box penetrating the plane by 5 cm, at rest.
  const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, 0.45, 250}, box,
                          Vec3{0.5f, 0.5f, 0.5f});
  b.activate_around(w::WorldPosition{250, 0, 250});
  b.steps(30);
  const BodyState s = b.state(id);
  REQUIRE(speed_of(s.linear_velocity) < 1e-5);
  REQUIRE(s.position.y > 0.49);  // pushed out toward slop depth
  REQUIRE(s.position.y <= 0.5 + 1e-3);
}

// --- G2: impulse / friction / restitution -----------------------------------

TEST_CASE("G2 elastic head-on collision swaps velocities", "[solver]") {
  WorldBuilder b(0.0);
  auto sphere = b.shape(sphere_desc(0.5f));
  const PhysicsMaterial elastic = material(0.0f, 0.0f, 1.0f);
  const BodyId a = b.add(BodyType::Dynamic, w::WorldPosition{249, 10, 250}, sphere,
                         Vec3{0.5f, 0.5f, 0.5f}, elastic, Quat{}, Vec3{2, 0, 0});
  const BodyId c = b.add(BodyType::Dynamic, w::WorldPosition{251, 10, 250}, sphere,
                         Vec3{0.5f, 0.5f, 0.5f}, elastic, Quat{}, Vec3{-2, 0, 0});
  b.activate_around(w::WorldPosition{250, 10, 250});
  const double mass = b.state(a).mass_kg;
  REQUIRE(mass > 0.0);
  b.steps(120);
  const BodyState sa = b.state(a), sc = b.state(c);
  REQUIRE(approx(sa.linear_velocity.x, -2.0, 0.01));
  REQUIRE(approx(sc.linear_velocity.x, 2.0, 0.01));
  const double momentum = mass * (sa.linear_velocity.x + sc.linear_velocity.x);
  REQUIRE(approx(momentum, 0.0, 1e-3 * mass * 2.0));
  const double ke = 0.5 * mass * (std::pow(speed_of(sa.linear_velocity), 2) +
                                  std::pow(speed_of(sc.linear_velocity), 2));
  REQUIRE(approx(ke, mass * 4.0, 1e-3 * mass * 4.0 + 1e-6));
}

TEST_CASE("G2 restitution rebound height follows e squared", "[solver]") {
  for (float e : {0.3f, 0.6f, 0.9f}) {
    WorldBuilder b;
    add_ground(b, w::WorldPosition{250, 0, 250}, material(0.0f, 0.0f, e));
    auto sphere = b.shape(sphere_desc(0.5f));
    const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, 4.5, 250}, sphere,
                            Vec3{0.5f, 0.5f, 0.5f}, material(0.0f, 0.0f, e));
    b.activate_around(w::WorldPosition{250, 0, 250});
    double apex = 0.0;
    bool bounced = false;
    for (int i = 0; i < 600; ++i) {
      b.world->step_once();
      const BodyState s = b.state(id);
      if (s.linear_velocity.y > 0.0f) bounced = true;
      if (bounced) apex = std::max(apex, s.position.y);
      if (bounced && s.linear_velocity.y < 0.0f && s.position.y < apex - 0.05) break;
    }
    REQUIRE(bounced);
    const double rebound_height = apex - 0.5;
    const double expected = static_cast<double>(e) * e * 4.0;
    INFO("e=" << e << " rebound=" << rebound_height << " expected=" << expected);
    REQUIRE(approx(rebound_height, expected, 0.05 * expected + 0.02));
  }
}

TEST_CASE("G2 friction stopping distance and no creep", "[solver]") {
  WorldBuilder b;
  add_ground(b, w::WorldPosition{250, 0, 250}, material(0.4f, 0.4f));
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, 0.5, 250}, box,
                          Vec3{0.5f, 0.5f, 0.5f}, material(0.4f, 0.4f), Quat{},
                          Vec3{3.0f, 0, 0});
  b.activate_around(w::WorldPosition{250, 0, 250});
  b.steps(300);
  const BodyState stopped = b.state(id);
  const double distance = stopped.position.x - 250.0;
  const double expected = 9.0 / (2.0 * 0.4 * kG);
  INFO("distance=" << distance << " expected=" << expected);
  REQUIRE(approx(distance, expected, 0.07 * expected));
  REQUIRE(speed_of(stopped.linear_velocity) < 1e-3);
  b.steps(120);
  const BodyState later = b.state(id);
  REQUIRE(std::abs(later.position.x - stopped.position.x) < 1e-4);
}

TEST_CASE("G2 static friction holds a box on a 20 degree slope", "[solver]") {
  WorldBuilder b;
  const double theta = 20.0 * kPi / 180.0;
  const Vec3 normal{static_cast<float>(-std::sin(theta)),
                    static_cast<float>(std::cos(theta)), 0.0f};
  auto plane = b.shape(plane_desc(normal, 0.0f));
  // Plane through origin (250,0,250) offset: n.p <= offset in local
  // shape space; body at origin of the plane shape.
  b.add(BodyType::Static, w::WorldPosition{250, 0, 250}, plane, Vec3{10, 1, 10},
        material(0.5f, 0.5f));
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const Quat tilt = Quat::from_axis_angle(Vec3{0, 0, 1}, static_cast<float>(theta));
  // Box center: 0.5 m along the plane normal from the surface point
  // (250,0,250) shifted up-slope so it rests mid-plane.
  const w::WorldPosition center{250.0 - std::sin(theta) * 0.5 + std::cos(theta) * 2.0,
                                std::cos(theta) * 0.5 + std::sin(theta) * 2.0, 250.0};
  const BodyId id = b.add(BodyType::Dynamic, center, box, Vec3{0.65f, 0.65f, 0.5f},
                          material(0.5f, 0.5f), tilt);
  b.activate_around(w::WorldPosition{250, 0, 250});
  b.steps(60);  // settle
  const BodyState settled = b.state(id);
  b.steps(300);  // 5 s hold
  const BodyState held = b.state(id);
  const double drift = std::sqrt(std::pow(held.position.x - settled.position.x, 2) +
                                 std::pow(held.position.y - settled.position.y, 2));
  INFO("drift=" << drift);
  REQUIRE(drift < 1e-4);
}

// --- G3/G4: stacks and the eight scenes -------------------------------------

TEST_CASE("G3 ten-box tower settles, sleeps, and stays", "[solver]") {
  WorldBuilder b;
  add_ground(b);
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  std::vector<BodyId> tower;
  for (int i = 0; i < 10; ++i) {
    tower.push_back(b.add(BodyType::Dynamic,
                          w::WorldPosition{250, 0.5 + i * 1.001, 250}, box,
                          Vec3{0.5f, 0.5f, 0.5f}, material(0.6f, 0.6f)));
  }
  b.activate_around(w::WorldPosition{250, 0, 250});
  b.steps(300);
  std::vector<BodySnapshot> settled;
  for (BodyId id : tower) {
    const BodyState s = b.state(id);
    REQUIRE(finite_state(s));
    REQUIRE(speed_of(s.linear_velocity) < 1e-3);
    settled.push_back(snap(b, id));
  }
  REQUIRE(max_penetration(*b.world) <= 0.005 + 0.001);
  const double top_y = b.state(tower.back()).position.y;
  INFO("top_y=" << top_y);
  REQUIRE(top_y <= 9.5 + 0.01);
  REQUIRE(top_y >= 9.5 - 9 * 0.005 - 0.01);  // slop compression accounted
  b.steps(300);
  for (std::size_t i = 0; i < tower.size(); ++i) {
    const BodyState s = b.state(tower[i]);
    REQUIRE(std::abs(s.position.x - settled[i].px) < 0.002);
    REQUIRE(std::abs(s.position.z - settled[i].pz) < 0.002);
    REQUIRE(s.sleeping);
  }
  REQUIRE(b.world->solver_metrics().bodies_sleeping == 10);
}

TEST_CASE("G3 5x5 pyramid settles inside its footprint", "[solver]") {
  WorldBuilder b;
  add_ground(b);
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  std::vector<BodyId> boxes;
  for (int row = 0; row < 5; ++row) {
    const int count = 5 - row;
    for (int i = 0; i < count; ++i) {
      const double x = 250.0 + (i - (count - 1) / 2.0) * 1.002;
      boxes.push_back(b.add(BodyType::Dynamic,
                            w::WorldPosition{x, 0.5 + row * 1.001, 250}, box,
                            Vec3{0.5f, 0.5f, 0.5f}, material(0.6f, 0.6f)));
    }
  }
  b.activate_around(w::WorldPosition{250, 0, 250});
  b.steps(600);
  for (BodyId id : boxes) {
    const BodyState s = b.state(id);
    REQUIRE(finite_state(s));
    REQUIRE(speed_of(s.linear_velocity) < 1e-3);
    REQUIRE(std::abs(s.position.x - 250.0) < 3.0);
    REQUIRE(s.sleeping);
  }
  REQUIRE(max_penetration(*b.world) <= 0.005 + 0.002);
}

TEST_CASE("G4 sphere rolls without slipping down a slope", "[solver]") {
  WorldBuilder b;
  const double theta = 10.0 * kPi / 180.0;
  const Vec3 normal{static_cast<float>(-std::sin(theta)),
                    static_cast<float>(std::cos(theta)), 0.0f};
  auto plane = b.shape(plane_desc(normal, 0.0f));
  b.add(BodyType::Static, w::WorldPosition{250, 0, 250}, plane, Vec3{10, 1, 10},
        material(0.5f, 0.5f));
  auto sphere = b.shape(sphere_desc(0.5f));
  const w::WorldPosition center{250.0 - std::sin(theta) * 0.5 + std::cos(theta) * 5.0,
                                std::cos(theta) * 0.5 + std::sin(theta) * 5.0, 250.0};
  const BodyId id = b.add(BodyType::Dynamic, center, sphere, Vec3{0.5f, 0.5f, 0.5f},
                          material(0.5f, 0.5f));
  b.activate_around(w::WorldPosition{250, 0, 250});
  b.steps(180);  // 3 s
  const BodyState s = b.state(id);
  const Vec3 slope_dir{static_cast<float>(std::cos(theta)),
                       static_cast<float>(std::sin(theta)), 0.0f};
  const double v_along = s.linear_velocity.dot(slope_dir);
  // Solid sphere: a = g sin(theta) / (1 + 2/5).
  const double expected_v = kG * std::sin(theta) / 1.4 * 3.0;
  INFO("v=" << v_along << " expected=" << expected_v << " w=" << s.angular_velocity.z);
  REQUIRE(approx(std::abs(v_along), expected_v, 0.05 * expected_v));
  // Rolling without slipping: |v - omega x r| small; omega about -Z
  // for +slope travel... slope_dir points up-slope (+x,+y); rolling
  // down-slope means v_along < 0 in this frame. Use magnitudes.
  const double slip = std::abs(std::abs(v_along) - std::abs(s.angular_velocity.z) * 0.5);
  REQUIRE(slip < 0.02 * std::abs(v_along) + 0.01);
}

TEST_CASE("G4 capsule settles standing and lying", "[solver]") {
  for (bool lying : {false, true}) {
    WorldBuilder b;
    add_ground(b);
    auto capsule = b.shape(capsule_desc(0.3f, 0.4f));
    const Quat orientation =
        lying ? Quat::from_axis_angle(Vec3{0, 0, 1}, static_cast<float>(kPi / 2)) : Quat{};
    const double drop_y = lying ? 0.35 : 0.75;
    const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, drop_y + 0.1, 250},
                            capsule, Vec3{0.7f, 0.7f, 0.7f}, material(0.6f, 0.6f),
                            orientation);
    b.activate_around(w::WorldPosition{250, 0, 250});
    b.steps(300);
    const BodyState s = b.state(id);
    REQUIRE(finite_state(s));
    REQUIRE(speed_of(s.linear_velocity) < 1e-3);
    REQUIRE(max_penetration(*b.world) <= 0.005 + 0.002);
    REQUIRE(s.position.y > 0.2);
    REQUIRE(s.position.y < 0.8);
  }
}

TEST_CASE("G4 slope slide acceleration matches analytic model", "[solver]") {
  WorldBuilder b;
  const double theta = 35.0 * kPi / 180.0;
  const Vec3 normal{static_cast<float>(-std::sin(theta)),
                    static_cast<float>(std::cos(theta)), 0.0f};
  auto plane = b.shape(plane_desc(normal, 0.0f));
  b.add(BodyType::Static, w::WorldPosition{250, 0, 250}, plane, Vec3{10, 1, 10},
        material(0.5f, 0.4f));
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const Quat tilt = Quat::from_axis_angle(Vec3{0, 0, 1}, static_cast<float>(theta));
  const w::WorldPosition center{250.0 - std::sin(theta) * 0.5 + std::cos(theta) * 8.0,
                                std::cos(theta) * 0.5 + std::sin(theta) * 8.0, 250.0};
  const BodyId id = b.add(BodyType::Dynamic, center, box, Vec3{0.75f, 0.75f, 0.5f},
                          material(0.5f, 0.4f), tilt);
  b.activate_around(w::WorldPosition{250, 0, 250});
  b.steps(30);  // settle onto the slope
  const BodyState start = b.state(id);
  b.steps(120);  // 2 s of sliding
  const BodyState end = b.state(id);
  const Vec3 down_slope{static_cast<float>(-std::cos(theta)),
                        static_cast<float>(-std::sin(theta)), 0.0f};
  const double v = end.linear_velocity.dot(down_slope);
  const double a_expected = kG * (std::sin(theta) - 0.4 * std::cos(theta));
  // The box already slides during the settle window (tan35 > mu_s);
  // the analytic expectation adds that measured start velocity.
  const double v_expected = start.linear_velocity.dot(down_slope) + a_expected * 2.0;
  INFO("v=" << v << " expected=" << v_expected << " start_v="
            << start.linear_velocity.dot(down_slope));
  REQUIRE(approx(v, v_expected, 0.05 * v_expected + 0.05));
}

TEST_CASE("G4 unequal mass elastic collision matches analytic velocities", "[solver]") {
  WorldBuilder b(0.0);
  auto sphere = b.shape(sphere_desc(0.5f));
  const BodyId a = b.add(BodyType::Dynamic, w::WorldPosition{249, 10, 250}, sphere,
                         Vec3{0.5f, 0.5f, 0.5f}, material(0.0f, 0.0f, 1.0f, 1000.0f),
                         Quat{}, Vec3{3, 0, 0});
  const BodyId c = b.add(BodyType::Dynamic, w::WorldPosition{251, 10, 250}, sphere,
                         Vec3{0.5f, 0.5f, 0.5f}, material(0.0f, 0.0f, 1.0f, 3000.0f),
                         Quat{}, Vec3{0, 0, 0});
  b.activate_around(w::WorldPosition{250, 10, 250});
  b.steps(180);
  // m1=1, m2=3 (density ratio), v1=3, v2=0 -> v1'=-1.5, v2'=1.5.
  REQUIRE(approx(b.state(a).linear_velocity.x, -1.5, 0.03));
  REQUIRE(approx(b.state(c).linear_velocity.x, 1.5, 0.03));
}

TEST_CASE("G4 high mass ratio collision stays bounded", "[solver]") {
  WorldBuilder b(0.0);
  // Sleeping intentionally dissipates sub-threshold velocity
  // (zero-on-sleep); momentum gates measure impulse conservation,
  // so sleeping is disabled here.
  SolverSettings no_sleep = b.world->solver_settings();
  no_sleep.enable_sleeping = false;
  REQUIRE(b.world->set_solver_settings(no_sleep).ok());

  auto sphere = b.shape(sphere_desc(0.5f));
  const BodyId light = b.add(BodyType::Dynamic, w::WorldPosition{249, 10, 250}, sphere,
                             Vec3{0.5f, 0.5f, 0.5f}, material(0.0f, 0.0f, 1.0f, 1.0f),
                             Quat{}, Vec3{5, 0, 0});
  const BodyId heavy = b.add(BodyType::Dynamic, w::WorldPosition{251, 10, 250}, sphere,
                             Vec3{0.5f, 0.5f, 0.5f}, material(0.0f, 0.0f, 1.0f, 1000.0f),
                             Quat{}, Vec3{0, 0, 0});
  b.activate_around(w::WorldPosition{250, 10, 250});
  b.steps(180);
  const BodyState sl = b.state(light), sh = b.state(heavy);
  REQUIRE(finite_state(sl));
  REQUIRE(finite_state(sh));
  // Analytic: v1' = (1-1000)/1001*5 = -4.99; v2' = 2/1001*5 = 0.00999.
  REQUIRE(approx(sl.linear_velocity.x, -4.99, 0.1));
  REQUIRE(approx(sh.linear_velocity.x, 0.00999, 0.005));
  REQUIRE(std::abs(sh.position.x - 251.0) < 0.05);
}

TEST_CASE("G4 high-density pile settles and sleeps", "[solver]") {
  WorldBuilder b;
  add_ground(b);
  auto wall = b.shape(box_desc(Vec3{0.25f, 2.0f, 3.0f}));
  auto wall_z = b.shape(box_desc(Vec3{3.0f, 2.0f, 0.25f}));
  b.add(BodyType::Static, w::WorldPosition{247, 2, 250}, wall, Vec3{0.25f, 2, 3});
  b.add(BodyType::Static, w::WorldPosition{253, 2, 250}, wall, Vec3{0.25f, 2, 3});
  b.add(BodyType::Static, w::WorldPosition{250, 2, 247}, wall_z, Vec3{3, 2, 0.25f});
  b.add(BodyType::Static, w::WorldPosition{250, 2, 253}, wall_z, Vec3{3, 2, 0.25f});
  auto box = b.shape(box_desc(Vec3{0.25f, 0.25f, 0.25f}));
  auto sphere = b.shape(sphere_desc(0.25f));
  std::vector<BodyId> bodies;
  int index = 0;
  for (int layer = 0; layer < 4; ++layer) {
    for (int i = 0; i < 5; ++i) {
      for (int j = 0; j < 6; ++j) {
        const w::WorldPosition pos{248.5 + i * 0.75, 3.0 + layer * 0.75,
                                   248.2 + j * 0.72};
        if (index++ % 3 == 0) {
          bodies.push_back(b.add(BodyType::Dynamic, pos, sphere,
                                 Vec3{0.25f, 0.25f, 0.25f}, material(0.5f, 0.5f)));
        } else {
          bodies.push_back(b.add(BodyType::Dynamic, pos, box,
                                 Vec3{0.25f, 0.25f, 0.25f}, material(0.5f, 0.5f)));
        }
      }
    }
  }
  b.activate_around(w::WorldPosition{250, 0, 250});
  for (int step = 0; step < 600; ++step) {
    b.world->step_once();
    for (BodyId id : bodies) REQUIRE(finite_state(b.state(id)));
  }
  std::size_t sleeping = 0;
  for (BodyId id : bodies) {
    if (b.state(id).sleeping) ++sleeping;
  }
  INFO("sleeping=" << sleeping << "/" << bodies.size());
  REQUIRE(sleeping >= bodies.size() * 9 / 10);
  REQUIRE(max_penetration(*b.world) <= 2 * 0.005 + 0.002);
  const SolverMetrics metrics = b.world->solver_metrics();
  REQUIRE(metrics.islands >= 1);
  REQUIRE(metrics.step_total_ms > 0.0);
}

// --- G5: teleport velocity policies ------------------------------------------

TEST_CASE("G5 teleport commit applies at the step boundary only", "[solver]") {
  WorldBuilder b(0.0);
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, 10, 250}, box,
                          Vec3{0.5f, 0.5f, 0.5f}, material(0.5f, 0.5f), Quat{},
                          Vec3{2, 0, 0});
  b.activate_around(w::WorldPosition{250, 10, 250});
  TeleportCommitRequest request;
  request.body = id;
  request.position = w::WorldPosition{260, 10, 250};
  request.velocity_policy = TeleportVelocityPolicy::Preserve;
  REQUIRE(b.world->queue_teleport_commit(request).ok());
  REQUIRE(b.world->pending_teleport_commits() == 1);
  // Not yet applied: state untouched until the boundary.
  REQUIRE(b.state(id).position.x == 250.0);
  b.world->step_once();
  const BodyState s = b.state(id);
  REQUIRE(s.position.x > 260.0);  // committed, then integrated one step
  REQUIRE(s.linear_velocity.x == 2.0f);  // Preserve: bitwise velocity
  REQUIRE(b.world->solver_metrics().teleport_commits_applied == 1);
  const auto events = b.world->drain_events();
  bool audited = false;
  for (const PhysicsEvent& e : events) {
    if (e.kind == PhysicsEventKind::BodyTeleported && e.body == id) {
      audited = e.teleport_policy == static_cast<int>(TeleportVelocityPolicy::Preserve);
    }
  }
  REQUIRE(audited);
}

TEST_CASE("G5 teleport Reset Set Transform policies", "[solver]") {
  WorldBuilder b(0.0);
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, 10, 250}, box,
                          Vec3{0.5f, 0.5f, 0.5f}, material(0.5f, 0.5f), Quat{},
                          Vec3{1, 2, 3}, Vec3{0, 1, 0});
  b.activate_around(w::WorldPosition{250, 10, 250});
  TeleportCommitRequest reset;
  reset.body = id;
  reset.position = w::WorldPosition{255, 10, 250};
  reset.velocity_policy = TeleportVelocityPolicy::Reset;
  REQUIRE(b.world->queue_teleport_commit(reset).ok());
  b.world->step_once();
  REQUIRE(b.state(id).linear_velocity.x == 0.0f);
  REQUIRE(b.state(id).angular_velocity.y == 0.0f);

  TeleportCommitRequest set;
  set.body = id;
  set.position = w::WorldPosition{258, 10, 250};
  set.velocity_policy = TeleportVelocityPolicy::Set;
  set.set_velocity = Vec3{1, 2, 3};
  set.set_angular_velocity = Vec3{0, 0, 4};
  REQUIRE(b.world->queue_teleport_commit(set).ok());
  b.world->step_once();
  REQUIRE(b.state(id).linear_velocity.x == 1.0f);
  REQUIRE(b.state(id).linear_velocity.z == 3.0f);
  REQUIRE(b.state(id).angular_velocity.z == 4.0f);

  // Transform: yaw +90 degrees about Y rotates (1,0,0) to (0,0,-1).
  // Reset orientation first: the Set case left the body rotated, and
  // Transform rotates by the orientation delta (contract).
  REQUIRE(b.world->set_body_orientation(id, Quat{}).ok());
  REQUIRE(b.world->set_body_velocity(id, Vec3{1, 0, 0}, Vec3{}).ok());
  TeleportCommitRequest transform;
  transform.body = id;
  transform.position = w::WorldPosition{262, 10, 250};
  transform.orientation = Quat::from_axis_angle(Vec3{0, 1, 0}, static_cast<float>(kPi / 2));
  transform.velocity_policy = TeleportVelocityPolicy::Transform;
  REQUIRE(b.world->queue_teleport_commit(transform).ok());
  b.world->step_once();
  const BodyState s = b.state(id);
  REQUIRE(approx(s.linear_velocity.x, 0.0, 1e-5));
  REQUIRE(approx(s.linear_velocity.z, -1.0, 1e-5));
}

TEST_CASE("G5 teleport commit for a destroyed body drops cleanly", "[solver]") {
  WorldBuilder b(0.0);
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, 10, 250}, box,
                          Vec3{0.5f, 0.5f, 0.5f});
  b.activate_around(w::WorldPosition{250, 10, 250});
  TeleportCommitRequest request;
  request.body = id;
  request.position = w::WorldPosition{260, 10, 250};
  REQUIRE(b.world->queue_teleport_commit(request).ok());
  REQUIRE(b.world->unregister_body(id).ok());
  b.world->step_once();
  REQUIRE(b.world->solver_metrics().teleport_commits_dropped == 1);
  REQUIRE(b.world->solver_metrics().teleport_commits_applied == 0);
}

TEST_CASE("G5 teleport invalidates old contacts and wakes the body", "[solver]") {
  WorldBuilder b;
  add_ground(b);
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, 0.5, 250}, box,
                          Vec3{0.5f, 0.5f, 0.5f});
  b.activate_around(w::WorldPosition{250, 0, 250});
  b.steps(180);
  REQUIRE(b.state(id).sleeping);
  REQUIRE(!b.world->contact_manifolds()->empty());
  TeleportCommitRequest request;
  request.body = id;
  request.position = w::WorldPosition{255, 5, 250};
  request.velocity_policy = TeleportVelocityPolicy::Reset;
  REQUIRE(b.world->queue_teleport_commit(request).ok());
  b.world->step_once();
  const BodyState s = b.state(id);
  REQUIRE(!s.sleeping);
  REQUIRE(approx(s.position.x, 255.0, 1e-6));
  // No stale manifold references the teleported body at its old pose.
  for (const ContactManifold& m : *b.world->contact_manifolds()) {
    REQUIRE(m.pair.a != id);
    REQUIRE(m.pair.b != id);
  }
}

TEST_CASE("G5 adapter commit applies velocity at the boundary", "[solver]") {
  WorldBuilder b(0.0);
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, 10, 250}, box,
                          Vec3{0.5f, 0.5f, 0.5f});
  b.activate_around(w::WorldPosition{250, 10, 250});
  b.world->step_once();
  PhysicsTeleportAdapter adapter(*b.world);
  REQUIRE(adapter.applies_velocity());
  w::TeleportRequest request;
  request.actor = id;
  request.destination = w::WorldPosition{258, 10, 250};
  request.velocity_policy = w::VelocityPolicyKind::SetVelocity;
  request.set_velocity = Vec3{0, 0, 5};
  auto prepared = adapter.prepare(request, request.destination);
  REQUIRE(prepared.ok());
  adapter.commit(*prepared.value(), Vec3{0, 0, 5}, std::nullopt, Quat{});
  REQUIRE(adapter.stats().commits_queued == 1);
  REQUIRE(b.state(id).position.x == 250.0);  // boundary not reached yet
  b.world->step_once();
  const BodyState s = b.state(id);
  REQUIRE(approx(s.position.x, 258.0, 1e-6));
  REQUIRE(s.linear_velocity.z == 5.0f);
}

// --- G6: surface interface -----------------------------------------------------

namespace {

struct ConstantSurfaceProvider final : SurfaceMaterialProvider {
  std::optional<SurfaceMaterial> sample;
  BodyId only_body = kInvalidBodyId;  // surface owner (ground)
  std::optional<SurfaceMaterial> material_at(BodyId body, const w::WorldPosition&,
                                             const Vec3&) override {
    if (only_body != kInvalidBodyId && body != only_body) return std::nullopt;
    return sample;
  }
};

struct CompactingSnowProvider final : SurfaceStateProvider {
  double compaction = 0.2;
  double rate = 0.002;
  BodyId only_body = kInvalidBodyId;  // snow surface owner (ground)
  std::optional<SurfaceMaterial> state_at(BodyId body, const w::WorldPosition&,
                                          const Vec3&) override {
    if (only_body != kInvalidBodyId && body != only_body) return std::nullopt;
    SurfaceMaterial sample;
    sample.type = SurfaceType::Snow;
    sample.friction_static = 0.3f;
    sample.friction_dynamic = 0.3f;
    sample.surface_depth_m = 0.3f;
    sample.compaction = static_cast<float>(compaction);
    sample.support_strength = 0.3f;
    sample.deformation_response = 1.0f;
    sample.revision = 1;
    return sample;
  }
  void report_contact_load(BodyId, const w::WorldPosition&, double impulse,
                           double) override {
    compaction = std::min(1.0, compaction + impulse * rate);
  }
};

double slide_distance(ConstantSurfaceProvider* provider) {
  WorldBuilder b;
  const BodyId ground = add_ground(b, w::WorldPosition{250, 0, 250}, material(1.0f, 1.0f));
  if (provider) provider->only_body = ground;
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, 0.5, 250}, box,
                          Vec3{0.5f, 0.5f, 0.5f}, material(1.0f, 1.0f), Quat{},
                          Vec3{3.0f, 0, 0});
  b.activate_around(w::WorldPosition{250, 0, 250});
  if (provider) b.world->set_surface_material_provider(provider);
  b.steps(600);
  return b.state(id).position.x - 250.0;
}

}  // namespace

TEST_CASE("G6 ice vs stone stopping distance follows surface friction", "[solver]") {
  ConstantSurfaceProvider ice;
  SurfaceMaterial ice_sample;
  ice_sample.type = SurfaceType::Ice;
  ice_sample.friction_static = 0.05f;
  ice_sample.friction_dynamic = 0.05f;
  ice.sample = ice_sample;
  ConstantSurfaceProvider stone;
  SurfaceMaterial stone_sample;
  stone_sample.type = SurfaceType::Stone;
  stone_sample.friction_static = 0.6f;
  stone_sample.friction_dynamic = 0.6f;
  stone.sample = stone_sample;
  const double d_ice = slide_distance(&ice);
  const double d_stone = slide_distance(&stone);
  // Combined mu = sqrt(1.0 * mu_surface); distance ~ 1/mu_combined.
  const double expected_ratio = std::sqrt(0.6 / 0.05);
  INFO("ice=" << d_ice << " stone=" << d_stone);
  REQUIRE(d_ice > d_stone);
  REQUIRE(approx(d_ice / d_stone, expected_ratio, 0.10 * expected_ratio));
}

TEST_CASE("G6 snow sinkage with compaction feedback", "[solver]") {
  auto run = [](bool feedback) {
    WorldBuilder b;
    const BodyId ground = add_ground(b);
    auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
    const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, 0.6, 250}, box,
                            Vec3{0.5f, 0.5f, 0.5f});
    b.activate_around(w::WorldPosition{250, 0, 250});
    CompactingSnowProvider snow;
    snow.only_body = ground;
    if (!feedback) snow.rate = 0.0;
    b.world->set_surface_state_provider(&snow);
    b.steps(30);
    const double early_y = b.state(id).position.y;
    b.steps(270);
    const double late_y = b.state(id).position.y;
    return std::pair<double, double>{early_y, late_y};
  };
  const auto no_feedback = run(false);
  // Model: sink = depth*deform*(1-compaction)*(1-support*load)
  // = 0.3*1*0.8*0.7 = 0.168 -> center y = 0.5 - 0.168 = 0.332.
  INFO("no-feedback y=" << no_feedback.second);
  REQUIRE(no_feedback.second < 0.45);            // sank measurably
  REQUIRE(no_feedback.second >= 0.5 - 0.3);      // never below surface depth
  REQUIRE(approx(no_feedback.second, 0.332, 0.2 * 0.168 + 0.01));
  const auto feedback = run(true);
  INFO("feedback y=" << feedback.second << " compaction rose under load");
  REQUIRE(feedback.second > no_feedback.second + 0.05);  // compaction lifts the body
}

TEST_CASE("G6 moving surface carries a resting box", "[solver]") {
  WorldBuilder b;
  const BodyId ground = add_ground(b);
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, 0.5, 250}, box,
                          Vec3{0.5f, 0.5f, 0.5f}, material(0.5f, 0.5f));
  b.activate_around(w::WorldPosition{250, 0, 250});
  ConstantSurfaceProvider conveyor;
  SurfaceMaterial sample;
  sample.friction_static = 0.5f;
  sample.friction_dynamic = 0.5f;
  sample.surface_velocity = Vec3{1.0f, 0, 0};
  sample.has_surface_velocity = true;
  conveyor.sample = sample;
  conveyor.only_body = ground;
  b.world->set_surface_material_provider(&conveyor);
  b.steps(180);
  REQUIRE(b.state(id).linear_velocity.x >= 0.95f);
}

TEST_CASE("G6 missing illegal and stale samples fall back honestly", "[solver]") {
  auto run = [](ConstantSurfaceProvider* provider) {
    WorldBuilder b;
    add_ground(b);
    auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
    const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, 2, 250}, box,
                            Vec3{0.5f, 0.5f, 0.5f}, material(0.5f, 0.5f), Quat{},
                            Vec3{1.5f, 0, 0});
    b.activate_around(w::WorldPosition{250, 0, 250});
    if (provider) b.world->set_surface_material_provider(provider);
    b.steps(120);
    return std::pair<BodySnapshot, SolverMetrics>{snap(b, id), b.world->solver_metrics()};
  };
  const auto baseline = run(nullptr);
  ConstantSurfaceProvider empty;
  const auto missing = run(&empty);
  REQUIRE(bitwise_equal(baseline.first, missing.first));
  REQUIRE(missing.second.surface_fallbacks > 0);

  ConstantSurfaceProvider illegal;
  SurfaceMaterial bad;
  bad.friction_static = -1.0f;
  illegal.sample = bad;
  const auto rejected = run(&illegal);
  REQUIRE(bitwise_equal(baseline.first, rejected.first));
  REQUIRE(rejected.second.surface_invalid_samples > 0);

  ConstantSurfaceProvider stale;
  SurfaceMaterial old;
  old.valid_until_step = 0;
  stale.sample = old;
  const auto stale_run = run(&stale);
  REQUIRE(bitwise_equal(baseline.first, stale_run.first));
  REQUIRE(stale_run.second.surface_stale_samples > 0);
}

TEST_CASE("G6 surface revision change wakes a sleeping island", "[solver]") {
  WorldBuilder b;
  const BodyId ground = add_ground(b);
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, 0.5, 250}, box,
                          Vec3{0.5f, 0.5f, 0.5f});
  b.activate_around(w::WorldPosition{250, 0, 250});
  ConstantSurfaceProvider provider;
  SurfaceMaterial sample;
  sample.friction_static = 0.6f;
  sample.friction_dynamic = 0.6f;
  sample.revision = 1;
  provider.sample = sample;
  provider.only_body = ground;
  b.world->set_surface_material_provider(&provider);
  b.steps(180);
  REQUIRE(b.state(id).sleeping);
  b.world->drain_events();
  sample.revision = 2;
  sample.friction_static = 0.1f;
  sample.friction_dynamic = 0.1f;
  provider.sample = sample;
  b.world->step_once();
  REQUIRE(b.world->solver_metrics().surface_revision_wakes >= 1);
  REQUIRE(has_event(b.world->drain_events(), PhysicsEventKind::BodyWoke, id));
}

// --- G7: islands / sleep / wake -----------------------------------------------

TEST_CASE("G7 two piles sleep and wake independently", "[solver]") {
  WorldBuilder b;
  add_ground(b);
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  std::vector<BodyId> pile_a, pile_b;
  for (int i = 0; i < 3; ++i) {
    pile_a.push_back(b.add(BodyType::Dynamic, w::WorldPosition{240, 0.5 + i * 1.001, 250},
                           box, Vec3{0.5f, 0.5f, 0.5f}));
    pile_b.push_back(b.add(BodyType::Dynamic, w::WorldPosition{260, 0.5 + i * 1.001, 250},
                           box, Vec3{0.5f, 0.5f, 0.5f}));
  }
  b.activate_around(w::WorldPosition{250, 0, 250});
  b.steps(300);
  for (BodyId id : pile_a) REQUIRE(b.state(id).sleeping);
  for (BodyId id : pile_b) REQUIRE(b.state(id).sleeping);
  auto island_a = b.world->body_island(pile_a[0]);
  auto island_b = b.world->body_island(pile_b[0]);
  REQUIRE(island_a.ok());
  REQUIRE(island_a.value().has_value());
  REQUIRE(island_b.value().has_value());
  REQUIRE(island_a.value()->island_index != island_b.value()->island_index);
  REQUIRE(island_a.value()->member_count == 3);
  const BodySnapshot frozen_b = snap(b, pile_b[1]);
  const std::uint64_t wakes_before = b.world->solver_metrics().wakes;
  REQUIRE(b.world->apply_impulse(pile_a[2], Vec3{500, 300, 0},
                                 w::WorldPosition{240, 2.5, 250})
              .ok());
  b.steps(5);
  REQUIRE(!b.state(pile_a[2]).sleeping);  // impulse woke pile A
  b.steps(55);
  REQUIRE(b.state(pile_b[1]).sleeping);
  REQUIRE(bitwise_equal(frozen_b, snap(b, pile_b[1])));
  REQUIRE(b.world->solver_metrics().wakes > wakes_before);
}

TEST_CASE("G7 impact wakes a sleeping pile, gravity alone never does", "[solver]") {
  WorldBuilder b;
  add_ground(b);
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId base = b.add(BodyType::Dynamic, w::WorldPosition{250, 0.5, 250}, box,
                            Vec3{0.5f, 0.5f, 0.5f});
  b.activate_around(w::WorldPosition{250, 0, 250});
  b.steps(180);
  REQUIRE(b.state(base).sleeping);
  const BodySnapshot frozen = snap(b, base);
  const std::uint64_t wakes = b.world->solver_metrics().wakes;
  b.steps(600);
  REQUIRE(bitwise_equal(frozen, snap(b, base)));
  REQUIRE(b.world->solver_metrics().wakes == wakes);
  const BodyId drop = b.add(BodyType::Dynamic, w::WorldPosition{250, 4, 250}, box,
                            Vec3{0.5f, 0.5f, 0.5f});
  (void)drop;
  bool woke = false;
  for (int i = 0; i < 120 && !woke; ++i) {
    b.world->step_once();
    woke = !b.state(base).sleeping;
  }
  REQUIRE(woke);
}

// --- G8: performance / determinism regression ---------------------------------

namespace {

std::vector<BodySnapshot> run_tower_scene(JobSystem* jobs, std::uint32_t workers,
                                          w::WorldPosition origin) {
  PhysicsWorldConfig config;
  config.step_seconds = kDt;
  config.job_system = jobs;
  config.broadphase_workers = workers;
  config.narrowphase_workers = workers;
  WorldBuilder b;
  b.with_config(config);
  auto plane = b.shape(plane_desc(Vec3{0, 1, 0}, 0.0f));
  b.add(BodyType::Static, origin, plane, Vec3{10, 1, 10}, material(0.6f, 0.6f));
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  std::vector<BodyId> tower;
  for (int i = 0; i < 6; ++i) {
    tower.push_back(b.add(BodyType::Dynamic,
                          w::WorldPosition{origin.x, 0.5 + i * 1.001, origin.z}, box,
                          Vec3{0.5f, 0.5f, 0.5f}, material(0.6f, 0.6f)));
  }
  b.activate_around(origin);
  b.steps(240);
  std::vector<BodySnapshot> out;
  for (BodyId id : tower) out.push_back(snap(b, id));
  return out;
}

}  // namespace

TEST_CASE("G8 repeat runs and worker counts are bitwise identical", "[solver]") {
  const auto first = run_tower_scene(nullptr, 1, w::WorldPosition{250, 0, 250});
  const auto second = run_tower_scene(nullptr, 1, w::WorldPosition{250, 0, 250});
  REQUIRE(first.size() == second.size());
  for (std::size_t i = 0; i < first.size(); ++i) {
    REQUIRE(bitwise_equal(first[i], second[i]));
  }
  JobSystem jobs(4);
  jobs.start();
  const auto parallel = run_tower_scene(&jobs, 4, w::WorldPosition{250, 0, 250});
  jobs.stop();
  for (std::size_t i = 0; i < first.size(); ++i) {
    REQUIRE(bitwise_equal(first[i], parallel[i]));
  }
}

TEST_CASE("G8 large and negative coordinates track the origin scene", "[solver]") {
  auto run = [](w::WorldPosition origin) {
    WorldBuilder b;
    auto plane = b.shape(plane_desc(Vec3{0, 1, 0}, 0.0f));
    b.add(BodyType::Static, origin, plane, Vec3{10, 1, 10}, material(0.4f, 0.4f));
    auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
    const BodyId id = b.add(BodyType::Dynamic,
                            w::WorldPosition{origin.x, 2.0, origin.z}, box,
                            Vec3{0.5f, 0.5f, 0.5f}, material(0.4f, 0.4f), Quat{},
                            Vec3{2.0f, 0, 0});
    b.activate_around(origin);
    b.steps(240);
    return b.state(id);
  };
  const BodyState origin = run(w::WorldPosition{250, 0, 250});
  const BodyState far = run(w::WorldPosition{100250, 0, -99750});
  INFO("dx=" << (far.position.x - 100250) - (origin.position.x - 250)
             << " dy=" << far.position.y - origin.position.y);
  REQUIRE(approx(far.position.x - 100250, origin.position.x - 250, 1e-3));
  REQUIRE(approx(far.position.y, origin.position.y, 1e-3));
  REQUIRE(approx(far.position.z + 99750, origin.position.z - 250, 1e-3));
}

TEST_CASE("G8 extreme mass ratio 1:10000 conserves momentum", "[solver]") {
  WorldBuilder b(0.0);
  // Sleeping intentionally dissipates sub-threshold velocity
  // (zero-on-sleep); momentum gates measure impulse conservation,
  // so sleeping is disabled here.
  SolverSettings no_sleep = b.world->solver_settings();
  no_sleep.enable_sleeping = false;
  REQUIRE(b.world->set_solver_settings(no_sleep).ok());

  auto sphere = b.shape(sphere_desc(0.5f));
  const BodyId light = b.add(BodyType::Dynamic, w::WorldPosition{249, 10, 250}, sphere,
                             Vec3{0.5f, 0.5f, 0.5f}, material(0.0f, 0.0f, 0.5f, 1.0f),
                             Quat{}, Vec3{4, 0, 0});
  const BodyId heavy = b.add(BodyType::Dynamic, w::WorldPosition{251, 10, 250}, sphere,
                             Vec3{0.5f, 0.5f, 0.5f}, material(0.0f, 0.0f, 0.5f, 10000.0f),
                             Quat{}, Vec3{0, 0, 0});
  b.activate_around(w::WorldPosition{250, 10, 250});
  const double m1 = b.state(light).mass_kg, m2 = b.state(heavy).mass_kg;
  b.steps(180);
  const BodyState sl = b.state(light), sh = b.state(heavy);
  REQUIRE(finite_state(sl));
  REQUIRE(finite_state(sh));
  const double p0 = m1 * 4.0;
  const double p1 = m1 * sl.linear_velocity.x + m2 * sh.linear_velocity.x;
  REQUIRE(approx(p1, p0, 1e-3 * p0));
  REQUIRE(b.world->solver_metrics().velocity_clamps == 0);
}

TEST_CASE("G8 destroying a body mid-contact leaves no stale manifolds", "[solver]") {
  WorldBuilder b;
  add_ground(b);
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  std::vector<BodyId> tower;
  for (int i = 0; i < 5; ++i) {
    tower.push_back(b.add(BodyType::Dynamic, w::WorldPosition{250, 0.5 + i * 1.001, 250},
                          box, Vec3{0.5f, 0.5f, 0.5f}));
  }
  b.activate_around(w::WorldPosition{250, 0, 250});
  b.steps(120);
  REQUIRE(b.world->unregister_body(tower[2]).ok());
  b.steps(240);
  for (const ContactManifold& m : *b.world->contact_manifolds()) {
    REQUIRE(m.pair.a != tower[2]);
    REQUIRE(m.pair.b != tower[2]);
  }
  for (std::size_t i = 0; i < tower.size(); ++i) {
    if (i == 2) continue;
    REQUIRE(finite_state(b.state(tower[i])));
  }
}

TEST_CASE("G8 region unload restore and cross-chunk teleport interleave", "[solver]") {
  WorldBuilder b;
  add_ground(b);
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, 0.5, 250}, box,
                          Vec3{0.5f, 0.5f, 0.5f});
  b.activate_around(w::WorldPosition{250, 0, 250});
  b.steps(180);
  REQUIRE(b.state(id).sleeping);
  const w::ChunkCoord home = w::chunk_of(w::WorldPosition{250, 0, 250});
  auto captured = b.world->deactivate_region(home);
  REQUIRE(captured.ok());
  REQUIRE(b.world->activate_region(home).ok());
  REQUIRE(b.world->mark_region_static_ready(home).ok());
  // WF-M5-007 P1: activation restored the captured state
  // automatically; no manual restore step exists anymore.
  REQUIRE(b.world->body_state(id).ok());
  b.steps(120);
  const BodyState restored = b.state(id);
  REQUIRE(finite_state(restored));
  REQUIRE(std::abs(restored.position.y - 0.5) < 0.01);
  // Teleport across the chunk border, then unload the source chunk.
  TeleportCommitRequest request;
  request.body = id;
  request.position = w::WorldPosition{750, 3, 250};
  request.velocity_policy = TeleportVelocityPolicy::Reset;
  REQUIRE(b.world->queue_teleport_commit(request).ok());
  b.world->step_once();
  REQUIRE(approx(b.state(id).position.x, 750.0, 1e-6));
  auto captured_home = b.world->deactivate_region(home);
  REQUIRE(captured_home.ok());
  b.steps(120);
  REQUIRE(finite_state(b.state(id)));
}

TEST_CASE("G8 CCD substeps stop a fast sphere at a thin wall", "[solver]") {
  WorldBuilder b(0.0);
  SolverSettings settings = solver_settings_default();
  settings.max_ccd_substeps = 16;
  REQUIRE(b.world->set_solver_settings(settings).ok());
  auto wall = b.shape(box_desc(Vec3{0.05f, 2.0f, 2.0f}));
  b.add(BodyType::Static, w::WorldPosition{255, 10, 250}, wall, Vec3{0.05f, 2, 2},
        material(0.0f, 0.0f, 0.5f));
  auto sphere = b.shape(sphere_desc(0.1f));
  const BodyId id = b.add(BodyType::Dynamic, w::WorldPosition{250, 10, 250}, sphere,
                          Vec3{0.1f, 0.1f, 0.1f}, material(0.0f, 0.0f, 0.5f), Quat{},
                          Vec3{20, 0, 0});
  b.activate_around(w::WorldPosition{250, 10, 250});
  b.steps(60);
  const BodyState s = b.state(id);
  REQUIRE(finite_state(s));
  REQUIRE(s.position.x < 255.0);            // never tunneled past the wall
  REQUIRE(s.linear_velocity.x < 0.0f);      // bounced back
  REQUIRE(b.world->solver_metrics().substeps_used >= 1);
}

TEST_CASE("G8 warm starting engages and stacks stay stable", "[solver]") {
  WorldBuilder b;
  add_ground(b);
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  for (int i = 0; i < 5; ++i) {
    b.add(BodyType::Dynamic, w::WorldPosition{250, 0.5 + i * 1.001, 250}, box,
          Vec3{0.5f, 0.5f, 0.5f});
  }
  b.activate_around(w::WorldPosition{250, 0, 250});
  b.steps(360);
  REQUIRE(b.world->solver_metrics().warm_start_hits > 0);
  REQUIRE(b.world->solver_metrics().pairs_reused_frozen > 0);
  REQUIRE(max_penetration(*b.world) <= 0.005 + 0.001);
}

TEST_CASE("solver settings and material validation name bad fields", "[solver]") {
  SolverSettings bad = solver_settings_default();
  bad.linear_damping = -1.0f;
  REQUIRE(validate_solver_settings(bad).error().code == ErrorCode::InvalidArgument);
  bad = solver_settings_default();
  bad.max_position_correction_m = 0.0f;
  REQUIRE(!validate_solver_settings(bad).ok());
  bad = solver_settings_default();
  bad.wake_impulse_threshold_ns = -5.0f;
  REQUIRE(!validate_solver_settings(bad).ok());

  WorldBuilder b;
  auto box = b.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  BodyDesc desc;
  desc.id = BodyId{41, 999};
  desc.type = BodyType::Dynamic;
  desc.position = w::WorldPosition{250, 1, 250};
  desc.shape = box;
  desc.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
  desc.material = material(0.2f, 0.5f);  // static < dynamic: illegal
  REQUIRE(b.world->register_body(desc).error().code == ErrorCode::InvalidArgument);
  desc.material = material(0.5f, 0.5f, 1.5f);  // restitution > 1: illegal
  REQUIRE(!b.world->register_body(desc).ok());
  desc.material = material(0.5f, 0.5f);
  desc.linear_velocity = Vec3{std::numeric_limits<float>::quiet_NaN(), 0, 0};
  REQUIRE(!b.world->register_body(desc).ok());
  desc.linear_velocity = Vec3{};
  REQUIRE(b.world->register_body(desc).ok());
  // Velocity/impulse API guards.
  REQUIRE(!b.world->set_body_velocity(desc.id, Vec3{std::numeric_limits<float>::infinity(), 0, 0}, Vec3{}).ok());
  REQUIRE(b.world->set_body_velocity(desc.id, Vec3{1, 0, 0}, Vec3{}).ok());
  REQUIRE(b.world->apply_impulse(desc.id, Vec3{10, 0, 0}, desc.position).ok());
  REQUIRE(b.state(desc.id).linear_velocity.x > 1.0f);
  auto plane = b.shape(plane_desc(Vec3{0, 1, 0}, 0.0f));
  const BodyId ground = b.add(BodyType::Static, w::WorldPosition{250, 0, 250}, plane,
                              Vec3{10, 1, 10});
  REQUIRE(!b.world->apply_impulse(ground, Vec3{1, 0, 0}, desc.position).ok());
  REQUIRE(!b.world->set_body_velocity(ground, Vec3{1, 0, 0}, Vec3{}).ok());
}
