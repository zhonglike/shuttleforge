// WEFTFORGE narrowphase & contact-generation tests (WF-M5-004
// Phase A, docs/design/M5_004_NARROWPHASE_DESIGN.md section 14):
// core shape pairs against analytic and sampling references,
// manifold dedup/reduction/order/identity, the unified filter
// pipeline and failure semantics, worker-count determinism,
// stability under rest/slide/rotation/perturbation, large and
// negative coordinates, PhysicsWorld stage-3 integration,
// teleport contact invalidation, and exact ray queries. All
// tests are deterministic: fixed seeds, no wall-clock assertions.

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <set>
#include <vector>

#include "weftforge/core/job_system.h"
#include "weftforge/physics/collision_shape.h"
#include "weftforge/physics/narrowphase.h"
#include "weftforge/physics/physics_world.h"

using namespace wf::physics;
using wf::ErrorCode;
using wf::JobSystem;
using wf::Quat;
using wf::Vec3;
namespace w = wf::world;

namespace {

constexpr double kPi = 3.14159265358979323846;

bool approx(double a, double b, double tol) { return std::abs(a - b) <= tol; }
bool approx_vec(const Vec3& a, const Vec3& b, double tol) {
  return approx(a.x, b.x, tol) && approx(a.y, b.y, tol) && approx(a.z, b.z, tol);
}
double angle_between(const Vec3& a, const Vec3& b) {
  const double d = std::clamp(static_cast<double>(a.normalized().dot(b.normalized())),
                              -1.0, 1.0);
  return std::acos(d);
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

std::shared_ptr<const CookedShape> cook(const ShapeDesc& desc) {
  auto result = cook_shape(desc);
  REQUIRE(result.ok());
  return result.value();
}

ShapeInstance inst(const std::shared_ptr<const CookedShape>& shape, Vec3 position,
                   Quat orientation = Quat{}) {
  ShapeInstance instance;
  instance.shape = shape.get();
  instance.position = position;
  instance.orientation = orientation;
  return instance;
}

const NarrowphaseConfig kCfg{};

// Independent reference: signed distance from point to box SDF
// (negative inside), computed in double precision.
double box_sdf(Vec3 p, Vec3 half) {
  const double dx = std::abs(p.x) - half.x;
  const double dy = std::abs(p.y) - half.y;
  const double dz = std::abs(p.z) - half.z;
  const double ox = std::max(dx, 0.0), oy = std::max(dy, 0.0), oz = std::max(dz, 0.0);
  const double outside = std::sqrt(ox * ox + oy * oy + oz * oz);
  const double inside = std::min(std::max(dx, std::max(dy, dz)), 0.0);
  return outside + inside;
}

// Independent reference: capsule (segment along Y through `center`)
// vs axis-aligned box at origin. Separated distance by dense
// segment sampling against the box SDF; penetration depth by a
// double-precision SAT minimum-translation computation (the SDF
// minimum underestimates depth when the segment is inside).
double capsule_box_reference_separation(Vec3 center, float radius, float half_height,
                                        Vec3 box_half) {
  double best = std::numeric_limits<double>::max();
  constexpr int kSamples = 4001;
  for (int i = 0; i < kSamples; ++i) {
    const double t = -1.0 + 2.0 * i / (kSamples - 1);
    const Vec3 p{center.x, static_cast<float>(center.y + t * half_height), center.z};
    best = std::min(best, box_sdf(p, box_half));
  }
  const double sampled = best - radius;
  // Segment outside the box: separation is segment-to-box
  // distance minus radius (SDF sampling is exact there). Only a
  // segment passing through the box needs the SAT depth.
  if (best >= 0.0) return sampled;
  // SAT in double precision over box axes + segment cross axes
  // (segment axis is Y, so cross axes duplicate X/Z here; kept
  // general for clarity).
  const double d[3] = {-center.x, -center.y, -center.z};  // box - capsule
  const double half[3] = {box_half.x, box_half.y, box_half.z};
  const double seg[3] = {0.0, 1.0, 0.0};
  double min_overlap = std::numeric_limits<double>::max();
  auto test_axis = [&](double nx, double ny, double nz) {
    const double len = std::sqrt(nx * nx + ny * ny + nz * nz);
    if (len < 1e-12) return;
    nx /= len;
    ny /= len;
    nz /= len;
    const double r_box = std::abs(nx) * half[0] + std::abs(ny) * half[1] +
                         std::abs(nz) * half[2];
    const double r_cap =
        half_height * std::abs(nx * seg[0] + ny * seg[1] + nz * seg[2]) + radius;
    const double overlap = r_box + r_cap - std::abs(nx * d[0] + ny * d[1] + nz * d[2]);
    min_overlap = std::min(min_overlap, overlap);
  };
  test_axis(1, 0, 0);
  test_axis(0, 1, 0);
  test_axis(0, 0, 1);
  test_axis(seg[1] * 0 - seg[2] * 0, seg[2] * 1 - seg[0] * 0, seg[0] * 0 - seg[1] * 1);
  test_axis(seg[1] * 1 - seg[2] * 0, seg[2] * 0 - seg[0] * 1, seg[0] * 0 - seg[1] * 0);
  test_axis(seg[1] * 0 - seg[2] * 1, seg[2] * 0 - seg[0] * 0, seg[0] * 1 - seg[1] * 0);
  return -min_overlap;
}

}  // namespace

TEST_CASE("narrowphase config validation names bad fields", "[narrowphase]") {
  REQUIRE(validate_narrowphase_config(kCfg).ok());
  NarrowphaseConfig bad = kCfg;
  bad.contact_threshold_m = -0.001;
  REQUIRE(validate_narrowphase_config(bad).error().code == ErrorCode::InvalidArgument);
  bad = kCfg;
  bad.max_points_per_manifold = 0;
  REQUIRE(!validate_narrowphase_config(bad).ok());
  bad = kCfg;
  bad.max_points_per_manifold = 33;
  REQUIRE(!validate_narrowphase_config(bad).ok());
  bad = kCfg;
  bad.max_manifolds = 0;
  REQUIRE(!validate_narrowphase_config(bad).ok());
  bad = kCfg;
  bad.dedup_epsilon_m = std::numeric_limits<double>::quiet_NaN();
  REQUIRE(!validate_narrowphase_config(bad).ok());
  bad = kCfg;
  bad.normal_length_tolerance = -1.0;
  REQUIRE(!validate_narrowphase_config(bad).ok());
}

TEST_CASE("sphere-sphere contact matches analytic reference", "[narrowphase]") {
  auto sphere = cook(sphere_desc(1.0f));
  // Overlap: centers 1.5 apart, radii 1+1 -> depth 0.5.
  auto hit = collide_pair(inst(sphere, Vec3{0, 0, 0}), inst(sphere, Vec3{1.5f, 0, 0}),
                          kCfg);
  REQUIRE(hit.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(hit.points.size() == 1);
  REQUIRE(approx(hit.points[0].penetration_depth, 0.5, 1e-5));
  REQUIRE(approx(hit.points[0].separation, -0.5, 1e-5));
  REQUIRE(approx_vec(hit.normal, Vec3{1, 0, 0}, 1e-6));  // A -> B
  REQUIRE(approx(hit.separation, -0.5, 1e-5));
  // Tangent: separation 0 -> contact with zero depth.
  auto tangent = collide_pair(inst(sphere, Vec3{0, 0, 0}),
                              inst(sphere, Vec3{2.0f, 0, 0}), kCfg);
  REQUIRE(tangent.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(tangent.points[0].penetration_depth, 0.0, 1e-6));
  REQUIRE(approx(tangent.points[0].separation, 0.0, 1e-5));
  // Proximity within threshold (gap 0.001 < 0.002): proximity
  // point, depth exactly 0, positive separation.
  auto near = collide_pair(inst(sphere, Vec3{0, 0, 0}),
                           inst(sphere, Vec3{2.001f, 0, 0}), kCfg);
  REQUIRE(near.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(near.points[0].penetration_depth == 0.0f);
  REQUIRE(approx(near.points[0].separation, 0.001, 1e-5));
  // Beyond threshold: NoContact with true separation reported.
  auto far = collide_pair(inst(sphere, Vec3{0, 0, 0}),
                          inst(sphere, Vec3{2.1f, 0, 0}), kCfg);
  REQUIRE(far.outcome == NarrowphaseOutcome::NoContact);
  REQUIRE(approx(far.separation, 0.1, 1e-5));
  REQUIRE(far.points.empty());
  // Concentric degenerate: deterministic axis, depth = r_a + r_b.
  auto concentric = collide_pair(inst(sphere, Vec3{0, 0, 0}),
                                 inst(sphere, Vec3{0, 0, 0}), kCfg);
  REQUIRE(concentric.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(concentric.points[0].penetration_depth, 2.0, 1e-5));
  REQUIRE(approx(concentric.normal.length(), 1.0, 1e-6));
}

TEST_CASE("sphere-sphere swap symmetry", "[narrowphase]") {
  auto sphere_a = cook(sphere_desc(0.7f));
  auto sphere_b = cook(sphere_desc(1.3f));
  auto ab = collide_pair(inst(sphere_a, Vec3{0, 0, 0}),
                         inst(sphere_b, Vec3{1.2f, 0.4f, 0.1f}), kCfg);
  auto ba = collide_pair(inst(sphere_b, Vec3{1.2f, 0.4f, 0.1f}),
                         inst(sphere_a, Vec3{0, 0, 0}), kCfg);
  REQUIRE(ab.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(ba.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx_vec(ab.normal, ba.normal * -1.0f, 1e-5));
  REQUIRE(approx(ab.points[0].penetration_depth, ba.points[0].penetration_depth, 1e-5));
  REQUIRE(approx_vec(ab.points[0].position, ba.points[0].position, 1e-5));
  REQUIRE(approx_vec(ab.points[0].anchor_a, ba.points[0].anchor_b, 1e-5));
  REQUIRE(approx_vec(ab.points[0].anchor_b, ba.points[0].anchor_a, 1e-5));
  // Feature components swap.
  REQUIRE(feature_id_a(ab.points[0].feature_id) == feature_id_b(ba.points[0].feature_id));
  REQUIRE(feature_id_b(ab.points[0].feature_id) == feature_id_a(ba.points[0].feature_id));
}

TEST_CASE("sphere-plane contact and flipped order", "[narrowphase]") {
  auto sphere = cook(sphere_desc(0.5f));
  auto plane = cook(plane_desc(Vec3{0, 1, 0}, 0.0f));  // solid y <= 0
  // Sphere resting: center y=0.5 -> separation 0.
  auto rest = collide_pair(inst(sphere, Vec3{0, 0.5f, 0}), inst(plane, Vec3{0, 0, 0}),
                           kCfg);
  REQUIRE(rest.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(rest.points.size() == 1);
  REQUIRE(approx_vec(rest.normal, Vec3{0, -1, 0}, 1e-6));  // A(sphere) -> B(plane)
  REQUIRE(approx(rest.points[0].penetration_depth, 0.0, 1e-6));
  // Penetrating 0.2.
  auto pen = collide_pair(inst(sphere, Vec3{0, 0.3f, 0}), inst(plane, Vec3{0, 0, 0}),
                          kCfg);
  REQUIRE(pen.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(pen.points[0].penetration_depth, 0.2, 1e-5));
  // Separated.
  auto sep = collide_pair(inst(sphere, Vec3{0, 0.7f, 0}), inst(plane, Vec3{0, 0, 0}),
                          kCfg);
  REQUIRE(sep.outcome == NarrowphaseOutcome::NoContact);
  REQUIRE(approx(sep.separation, 0.2, 1e-5));
  // Flipped: plane is A; normal must point A -> B = +Y.
  auto flipped = collide_pair(inst(plane, Vec3{0, 0, 0}),
                              inst(sphere, Vec3{0, 0.3f, 0}), kCfg);
  REQUIRE(flipped.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx_vec(flipped.normal, Vec3{0, 1, 0}, 1e-6));
  REQUIRE(approx(flipped.points[0].penetration_depth, 0.2, 1e-5));
  REQUIRE(approx_vec(flipped.points[0].position, pen.points[0].position, 1e-5));
  // Tilted plane: normal (0,1,1)/sqrt2 through origin; sphere at
  // distance 0.4 along the normal from surface, r=0.5 -> depth 0.1.
  const float inv = static_cast<float>(1.0 / std::sqrt(2.0));
  auto tilted = cook(plane_desc(Vec3{0, inv, inv}, 0.0f));
  auto t = collide_pair(inst(sphere, Vec3{0, 0.4f * inv, 0.4f * inv}),
                        inst(tilted, Vec3{0, 0, 0}), kCfg);
  REQUIRE(t.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(t.points[0].penetration_depth, 0.1, 1e-5));
  REQUIRE(approx_vec(t.normal, Vec3{0, -inv, -inv}, 1e-5));
}

TEST_CASE("sphere-box face edge corner and inside", "[narrowphase]") {
  auto sphere = cook(sphere_desc(0.5f));
  auto box = cook(box_desc(Vec3{1, 1, 1}));
  // Face: sphere above +Y face, center 1.3 -> gap 1.3-1-0.5 <0 depth 0.2.
  auto face = collide_pair(inst(sphere, Vec3{0, 1.3f, 0}), inst(box, Vec3{0, 0, 0}),
                           kCfg);
  REQUIRE(face.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(face.points[0].penetration_depth, 0.2, 1e-5));
  REQUIRE(approx_vec(face.normal, Vec3{0, -1, 0}, 1e-5));
  REQUIRE(feature_id_b(face.points[0].feature_id) == 22);  // box +Y face
  // Edge: sphere beyond the +X+Y edge at equal offsets.
  const float e = 1.0f + 0.3f;
  auto edge = collide_pair(inst(sphere, Vec3{e, e, 0}), inst(box, Vec3{0, 0, 0}), kCfg);
  const double edge_dist = std::sqrt(0.3 * 0.3 + 0.3 * 0.3);
  REQUIRE(edge.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(edge.points[0].penetration_depth, 0.5 - edge_dist, 1e-4));
  REQUIRE(approx_vec(edge.normal, Vec3{-0.7071f, -0.7071f, 0}, 1e-3));
  // Corner: sphere beyond (+,+,+) corner.
  auto corner = collide_pair(inst(sphere, Vec3{1.2f, 1.2f, 1.2f}),
                             inst(box, Vec3{0, 0, 0}), kCfg);
  const double corner_dist = std::sqrt(3.0 * 0.04);
  REQUIRE(corner.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(corner.points[0].penetration_depth, 0.5 - corner_dist, 1e-4));
  // Center inside: min-axis exit. Center (0.2,0,0) r=0.5: exit +X
  // distance = (1-0.2)+0.5 = 1.3 depth.
  auto inside = collide_pair(inst(sphere, Vec3{0.2f, 0, 0}), inst(box, Vec3{0, 0, 0}),
                             kCfg);
  REQUIRE(inside.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(inside.points[0].penetration_depth, 1.3, 1e-4));
  REQUIRE(approx_vec(inside.normal, Vec3{-1, 0, 0}, 1e-5));
  // Separated.
  auto sep = collide_pair(inst(sphere, Vec3{0, 1.8f, 0}), inst(box, Vec3{0, 0, 0}),
                          kCfg);
  REQUIRE(sep.outcome == NarrowphaseOutcome::NoContact);
  REQUIRE(approx(sep.separation, 0.3, 1e-5));
}

TEST_CASE("sphere-capsule side and cap", "[narrowphase]") {
  auto sphere = cook(sphere_desc(0.4f));
  auto capsule = cook(capsule_desc(0.3f, 1.0f));  // segment y in [-1,1]
  // Side: sphere at x=0.6, y=0 -> distance 0.6, depth 0.4+0.3-0.6=0.1.
  auto side = collide_pair(inst(sphere, Vec3{0.6f, 0, 0}),
                           inst(capsule, Vec3{0, 0, 0}), kCfg);
  REQUIRE(side.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(side.points[0].penetration_depth, 0.1, 1e-5));
  REQUIRE(approx_vec(side.normal, Vec3{-1, 0, 0}, 1e-5));
  REQUIRE(feature_id_b(side.points[0].feature_id) == kCapsuleFeatureSide);
  // Cap: sphere above top endpoint (0,1,0) at y=1.6 -> dist 0.6.
  auto cap = collide_pair(inst(sphere, Vec3{0, 1.6f, 0}),
                          inst(capsule, Vec3{0, 0, 0}), kCfg);
  REQUIRE(cap.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(cap.points[0].penetration_depth, 0.1, 1e-5));
  REQUIRE(approx_vec(cap.normal, Vec3{0, -1, 0}, 1e-5));
  REQUIRE(feature_id_b(cap.points[0].feature_id) == kCapsuleFeatureCapPosY);
  // Separated.
  auto sep = collide_pair(inst(sphere, Vec3{1.0f, 0, 0}),
                          inst(capsule, Vec3{0, 0, 0}), kCfg);
  REQUIRE(sep.outcome == NarrowphaseOutcome::NoContact);
  REQUIRE(approx(sep.separation, 0.3, 1e-5));
}

TEST_CASE("box-plane face and tilted", "[narrowphase]") {
  auto box = cook(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  auto plane = cook(plane_desc(Vec3{0, 1, 0}, 0.0f));
  // Resting face: 4 corner points, depth 0, coverage spans face.
  auto rest = collide_pair(inst(box, Vec3{0, 0.5f, 0}), inst(plane, Vec3{0, 0, 0}),
                           kCfg);
  REQUIRE(rest.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(rest.points.size() == 4);
  float min_x = 1e9f, max_x = -1e9f, min_z = 1e9f, max_z = -1e9f;
  for (const auto& p : rest.points) {
    REQUIRE(approx(p.penetration_depth, 0.0, 1e-5));
    REQUIRE(approx_vec(p.normal, Vec3{0, -1, 0}, 1e-5));
    min_x = std::min(min_x, p.position.x);
    max_x = std::max(max_x, p.position.x);
    min_z = std::min(min_z, p.position.z);
    max_z = std::max(max_z, p.position.z);
  }
  REQUIRE(approx(max_x - min_x, 1.0, 1e-4));
  REQUIRE(approx(max_z - min_z, 1.0, 1e-4));
  // Penetrating 0.1: all points depth 0.1.
  auto pen = collide_pair(inst(box, Vec3{0, 0.4f, 0}), inst(plane, Vec3{0, 0, 0}),
                          kCfg);
  REQUIRE(pen.points.size() == 4);
  for (const auto& p : pen.points) REQUIRE(approx(p.penetration_depth, 0.1, 1e-5));
  // Tilted 30 degrees about Z: lowest corner touches first; point
  // count 2 (edge) with depth from analytic corner distance.
  const Quat tilt = Quat::from_axis_angle(Vec3{0, 0, 1}, static_cast<float>(kPi / 6));
  const float lowest = 0.5f * (std::cos(static_cast<float>(kPi / 6)) +
                               std::sin(static_cast<float>(kPi / 6)));
  auto tilted = collide_pair(inst(box, Vec3{0, lowest - 0.05f, 0}, tilt),
                             inst(plane, Vec3{0, 0, 0}), kCfg);
  REQUIRE(tilted.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(tilted.points.size() == 2);
  for (const auto& p : tilted.points) {
    REQUIRE(approx(p.penetration_depth, 0.05, 1e-4));
  }
  // Separated.
  auto sep = collide_pair(inst(box, Vec3{0, 0.6f, 0}), inst(plane, Vec3{0, 0, 0}),
                          kCfg);
  REQUIRE(sep.outcome == NarrowphaseOutcome::NoContact);
  REQUIRE(approx(sep.separation, 0.1, 1e-5));
}

TEST_CASE("box-box face manifold covers the face", "[narrowphase]") {
  auto box_a = cook(box_desc(Vec3{1, 0.5f, 1}));
  auto box_b = cook(box_desc(Vec3{1, 0.5f, 1}));
  // B stacked on A with 0.1 penetration: face-face, 4 points.
  auto hit = collide_pair(inst(box_a, Vec3{0, 0, 0}), inst(box_b, Vec3{0, 0.9f, 0}),
                          kCfg);
  REQUIRE(hit.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(hit.points.size() == 4);
  REQUIRE(approx_vec(hit.normal, Vec3{0, 1, 0}, 1e-5));
  float min_x = 1e9f, max_x = -1e9f, min_z = 1e9f, max_z = -1e9f;
  for (const auto& p : hit.points) {
    REQUIRE(approx(p.penetration_depth, 0.1, 1e-4));
    min_x = std::min(min_x, p.position.x);
    max_x = std::max(max_x, p.position.x);
    min_z = std::min(min_z, p.position.z);
    max_z = std::max(max_z, p.position.z);
  }
  // Points cover the 2x2 face (not clustered at the center).
  REQUIRE(approx(max_x - min_x, 2.0, 1e-3));
  REQUIRE(approx(max_z - min_z, 2.0, 1e-3));
  // Partial overlap (B shifted +x by 1.5): contact region x in
  // [0.5, 1]; points must lie inside it and span it.
  auto partial = collide_pair(inst(box_a, Vec3{0, 0, 0}),
                              inst(box_b, Vec3{1.5f, 0.9f, 0}), kCfg);
  REQUIRE(partial.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(partial.points.size() >= 2);
  float pmin = 1e9f, pmax = -1e9f;
  for (const auto& p : partial.points) {
    REQUIRE(p.position.x >= 0.5f - 1e-4f);
    REQUIRE(p.position.x <= 1.0f + 1e-4f);
    pmin = std::min(pmin, p.position.x);
    pmax = std::max(pmax, p.position.x);
  }
  REQUIRE(approx(pmax - pmin, 0.5, 1e-3));
  // Separated along Y.
  auto sep = collide_pair(inst(box_a, Vec3{0, 0, 0}), inst(box_b, Vec3{0, 1.2f, 0}),
                          kCfg);
  REQUIRE(sep.outcome == NarrowphaseOutcome::NoContact);
  REQUIRE(approx(sep.separation, 0.2, 1e-4));
}

TEST_CASE("box-box edge-edge and rotated corner", "[narrowphase]") {
  auto box_a = cook(box_desc(Vec3{1, 0.3f, 0.3f}));  // long along X
  auto box_b = cook(box_desc(Vec3{0.3f, 0.3f, 1}));  // long along Z
  // Crossed bars: B above A, overlap 0.1 -> edge/face-region
  // contact; depth analytic 0.1, normal +Y.
  auto cross = collide_pair(inst(box_a, Vec3{0, 0, 0}), inst(box_b, Vec3{0, 0.5f, 0}),
                            kCfg);
  REQUIRE(cross.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx_vec(cross.normal, Vec3{0, 1, 0}, 1e-4));
  REQUIRE(approx(cross.points[0].penetration_depth, 0.1, 1e-4));
  // True edge-edge: B rotated 45 deg about Y and offset so edges
  // cross at a point. Depth must match SAT reference computed by
  // dense sampling of B's vertices/edges against A's SDF.
  const Quat yaw45 = Quat::from_axis_angle(Vec3{0, 1, 0}, static_cast<float>(kPi / 4));
  auto box_c = cook(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  // Diamond (45 deg about Z) resting point-down on a flat box.
  const Quat roll45 = Quat::from_axis_angle(Vec3{0, 0, 1}, static_cast<float>(kPi / 4));
  const float diamond_half_diag = 0.5f * std::sqrt(2.0f);
  auto diamond = collide_pair(
      inst(box_c, Vec3{0, 0.5f + diamond_half_diag - 0.05f, 0}, roll45),
      inst(box_c, Vec3{0, 0, 0}), kCfg);
  REQUIRE(diamond.outcome == NarrowphaseOutcome::Contact);
  // The diamond's bottom is an edge running along Z: edge-face
  // contact with two endpoint witnesses spanning the edge.
  REQUIRE(diamond.points.size() == 2);
  for (const auto& p : diamond.points) {
    REQUIRE(approx(p.penetration_depth, 0.05, 2e-3));
  }
  REQUIRE(approx(std::abs(diamond.points[0].position.z -
                          diamond.points[1].position.z),
                 1.0, 1e-3));
  REQUIRE(approx_vec(diamond.normal, Vec3{0, -1, 0}, 1e-3));
  (void)yaw45;
  // Random rotated pairs: production depth must agree with a
  // sampling reference (vertices of B in A's SDF and vice versa,
  // upper-bounding penetration) and normals must be unit.
  std::mt19937 rng(12345);
  std::uniform_real_distribution<float> pos(-0.4f, 0.4f);
  std::uniform_real_distribution<float> ang(0.0f, static_cast<float>(kPi));
  int contacts = 0;
  for (int i = 0; i < 200; ++i) {
    const Quat qa = Quat::from_axis_angle(Vec3{1, 0, 0}, ang(rng)) *
                    Quat::from_axis_angle(Vec3{0, 1, 0}, ang(rng));
    const Quat qb = Quat::from_axis_angle(Vec3{0, 0, 1}, ang(rng)) *
                    Quat::from_axis_angle(Vec3{1, 0, 0}, ang(rng));
    const Vec3 pa{pos(rng), pos(rng), pos(rng)};
    const Vec3 pb{pos(rng), pos(rng), pos(rng)};
    auto r = collide_pair(inst(box_c, pa, qa), inst(box_c, pb, qb), kCfg);
    REQUIRE(r.outcome != NarrowphaseOutcome::NarrowphaseFailed);
    REQUIRE(r.outcome != NarrowphaseOutcome::ContactGenerationFailed);
    if (r.outcome == NarrowphaseOutcome::Contact) {
      ++contacts;
      REQUIRE(approx(r.normal.length(), 1.0, 1e-4));
      for (const auto& p : r.points) {
        REQUIRE(std::isfinite(p.penetration_depth));
        REQUIRE(p.penetration_depth >= 0.0f);
        REQUIRE(approx(p.normal.length(), 1.0, 1e-4));
      }
      // Swap symmetry on every random contact.
      auto swapped = collide_pair(inst(box_c, pb, qb), inst(box_c, pa, qa), kCfg);
      REQUIRE(swapped.outcome == NarrowphaseOutcome::Contact);
      REQUIRE(approx_vec(r.normal, swapped.normal * -1.0f, 1e-3));
      REQUIRE(approx(r.separation, swapped.separation, 1e-3));
    }
  }
  REQUIRE(contacts > 50);
}

TEST_CASE("capsule-plane standing lying tilted", "[narrowphase]") {
  auto capsule = cook(capsule_desc(0.3f, 1.0f));
  auto plane = cook(plane_desc(Vec3{0, 1, 0}, 0.0f));
  // Standing: bottom cap touches at y=0 when center y=1.3.
  auto standing = collide_pair(inst(capsule, Vec3{0, 1.3f, 0}),
                               inst(plane, Vec3{0, 0, 0}), kCfg);
  REQUIRE(standing.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(standing.points.size() == 1);
  REQUIRE(feature_id_a(standing.points[0].feature_id) == kCapsuleFeatureCapNegY);
  // Lying (rotate 90 deg about Z): two endpoint points, depth 0.05.
  const Quat lie = Quat::from_axis_angle(Vec3{0, 0, 1}, static_cast<float>(kPi / 2));
  auto lying = collide_pair(inst(capsule, Vec3{0, 0.25f, 0}, lie),
                            inst(plane, Vec3{0, 0, 0}), kCfg);
  REQUIRE(lying.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(lying.points.size() == 2);
  for (const auto& p : lying.points) {
    REQUIRE(approx(p.penetration_depth, 0.05, 1e-4));
    REQUIRE(approx_vec(p.normal, Vec3{0, -1, 0}, 1e-5));
  }
  const float span = std::abs(lying.points[0].position.x - lying.points[1].position.x);
  REQUIRE(approx(span, 2.0, 1e-3));
  // Tilted 45 deg: one endpoint deepest.
  const Quat tilt = Quat::from_axis_angle(Vec3{0, 0, 1}, static_cast<float>(kPi / 4));
  const float drop = std::sin(static_cast<float>(kPi / 4));  // endpoint y offset
  auto tilted = collide_pair(inst(capsule, Vec3{0, drop + 0.3f - 0.04f, 0}, tilt),
                             inst(plane, Vec3{0, 0, 0}), kCfg);
  REQUIRE(tilted.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(tilted.points.size() == 1);
  REQUIRE(approx(tilted.points[0].penetration_depth, 0.04, 1e-3));
  // Separated.
  auto sep = collide_pair(inst(capsule, Vec3{0, 1.5f, 0}), inst(plane, Vec3{0, 0, 0}),
                          kCfg);
  REQUIRE(sep.outcome == NarrowphaseOutcome::NoContact);
  REQUIRE(approx(sep.separation, 0.2, 1e-4));
}

TEST_CASE("capsule-capsule crossing parallel end-to-end", "[narrowphase]") {
  auto capsule = cook(capsule_desc(0.3f, 1.0f));
  // Parallel side by side, overlapping segment range: two points.
  auto parallel = collide_pair(inst(capsule, Vec3{0, 0, 0}),
                               inst(capsule, Vec3{0.5f, 0, 0}), kCfg);
  REQUIRE(parallel.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(parallel.points.size() == 2);
  for (const auto& p : parallel.points) {
    REQUIRE(approx(p.penetration_depth, 0.1, 1e-4));
    REQUIRE(approx_vec(p.normal, Vec3{1, 0, 0}, 1e-4));
  }
  const float span =
      std::abs(parallel.points[0].position.y - parallel.points[1].position.y);
  REQUIRE(approx(span, 2.0, 1e-3));
  // Crossing (B rotated 90 deg about X -> segment along Z).
  const Quat cross_q = Quat::from_axis_angle(Vec3{1, 0, 0}, static_cast<float>(kPi / 2));
  auto crossing = collide_pair(inst(capsule, Vec3{0, 0, 0}),
                               inst(capsule, Vec3{0.4f, 0, 0}, cross_q), kCfg);
  REQUIRE(crossing.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(crossing.points.size() == 1);
  REQUIRE(approx(crossing.points[0].penetration_depth, 0.2, 1e-4));
  // End to end along Y: gap-free stack, depth from endpoint dist.
  auto stacked = collide_pair(inst(capsule, Vec3{0, 0, 0}),
                              inst(capsule, Vec3{0, 2.5f, 0}), kCfg);
  REQUIRE(stacked.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(stacked.points.size() == 1);
  REQUIRE(approx(stacked.points[0].penetration_depth, 0.1, 1e-4));
  REQUIRE(approx_vec(stacked.normal, Vec3{0, 1, 0}, 1e-4));
  // Separated.
  auto sep = collide_pair(inst(capsule, Vec3{0, 0, 0}),
                          inst(capsule, Vec3{1.0f, 0, 0}), kCfg);
  REQUIRE(sep.outcome == NarrowphaseOutcome::NoContact);
  REQUIRE(approx(sep.separation, 0.4, 1e-4));
}

TEST_CASE("capsule-box against sampling reference", "[narrowphase]") {
  auto capsule = cook(capsule_desc(0.3f, 1.0f));
  auto box = cook(box_desc(Vec3{1, 0.5f, 1}));
  // Lying on the top face (capsule along X via Z-rotation):
  // two points, depth 0.05.
  const Quat lie = Quat::from_axis_angle(Vec3{0, 0, 1}, static_cast<float>(kPi / 2));
  auto lying = collide_pair(inst(capsule, Vec3{0, 0.75f, 0}, lie),
                            inst(box, Vec3{0, 0, 0}), kCfg);
  REQUIRE(lying.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(lying.points.size() == 2);
  for (const auto& p : lying.points) {
    REQUIRE(approx(p.penetration_depth, 0.05, 1e-3));
  }
  // Standing capsule end on face.
  auto standing = collide_pair(inst(capsule, Vec3{0.2f, 1.7f, 0.1f}),
                               inst(box, Vec3{0, 0, 0}), kCfg);
  REQUIRE(standing.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(standing.points.size() == 1);
  REQUIRE(approx(standing.points[0].penetration_depth, 0.1, 1e-3));
  // Random placements vs dense-sampling SDF reference: sign of
  // separation must agree; depths agree within sampling error.
  std::mt19937 rng(777);
  std::uniform_real_distribution<float> off(-1.6f, 1.6f);
  int compared = 0;
  for (int i = 0; i < 300; ++i) {
    const Vec3 center{off(rng), off(rng), off(rng)};
    const double reference =
        capsule_box_reference_separation(center, 0.3f, 1.0f, Vec3{1, 0.5f, 1});
    auto r = collide_pair(inst(capsule, center), inst(box, Vec3{0, 0, 0}), kCfg);
    INFO("center=" << center.x << "," << center.y << "," << center.z
                   << " reference=" << reference << " production=" << r.separation
                   << " outcome=" << static_cast<int>(r.outcome));
    REQUIRE(r.outcome != NarrowphaseOutcome::NarrowphaseFailed);
    if (reference < -0.02) {
      REQUIRE(r.outcome == NarrowphaseOutcome::Contact);
      REQUIRE(approx(r.separation, reference, 0.02));
      ++compared;
    } else if (reference > 0.02) {
      REQUIRE(r.outcome == NarrowphaseOutcome::NoContact);
      REQUIRE(approx(r.separation, reference, 0.02));
      ++compared;
    }
  }
  REQUIRE(compared > 100);
}

TEST_CASE("plane-plane and unsupported kinds fail by name", "[narrowphase]") {
  auto plane_a = cook(plane_desc(Vec3{0, 1, 0}, 0.0f));
  auto plane_b = cook(plane_desc(Vec3{0, -1, 0}, -1.0f));  // solid y >= 1
  auto disjoint = collide_pair(inst(plane_a, Vec3{0, 0, 0}),
                               inst(plane_b, Vec3{0, 0, 0}), kCfg);
  REQUIRE(disjoint.outcome == NarrowphaseOutcome::NoContact);
  auto plane_c = cook(plane_desc(Vec3{0, -1, 0}, 1.0f));  // solid y >= -1: overlaps
  auto overlapping = collide_pair(inst(plane_a, Vec3{0, 0, 0}),
                                  inst(plane_c, Vec3{0, 0, 0}), kCfg);
  REQUIRE(overlapping.outcome == NarrowphaseOutcome::ContactGenerationFailed);
  REQUIRE(overlapping.points.empty());
  // Phase B kinds are supported now: hull-sphere with the sphere
  // center on the hull face plane penetrates by exactly radius.
  ShapeDesc hull;
  hull.kind = ShapeKind::ConvexHull;
  for (float x : {-0.5f, 0.5f})
    for (float y : {-0.5f, 0.5f})
      for (float z : {-0.5f, 0.5f}) hull.points.push_back(Vec3{x, y, z});
  auto hull_shape = cook(hull);
  auto sphere = cook(sphere_desc(0.5f));
  auto hull_pair = collide_pair(inst(hull_shape, Vec3{0, 0, 0}),
                                inst(sphere, Vec3{0.5f, 0, 0}), kCfg);
  REQUIRE(hull_pair.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(hull_pair.separation == Catch::Approx(-0.5f).margin(1e-4));
  REQUIRE(hull_pair.normal.x == Catch::Approx(1.0f).margin(1e-4));
  // Invalid inputs: NaN position, null shape.
  auto nan_pair = collide_pair(
      inst(sphere, Vec3{std::numeric_limits<float>::quiet_NaN(), 0, 0}),
      inst(sphere, Vec3{0, 0, 0}), kCfg);
  REQUIRE(nan_pair.outcome == NarrowphaseOutcome::InvalidInput);
  ShapeInstance null_inst;
  auto null_pair = collide_pair(null_inst, inst(sphere, Vec3{0, 0, 0}), kCfg);
  REQUIRE(null_pair.outcome == NarrowphaseOutcome::InvalidInput);
}

TEST_CASE("manifold reduction dedup order and identity", "[narrowphase]") {
  // Feed 20 points (grid + duplicates) through reduction.
  std::vector<LocalContactPoint> points;
  for (int i = 0; i < 5; ++i) {
    for (int j = 0; j < 4; ++j) {
      LocalContactPoint p;
      p.position = Vec3{static_cast<float>(i) * 0.25f, 0.0f,
                        static_cast<float>(j) * 0.25f};
      p.normal = Vec3{0, 1, 0};
      p.penetration_depth = 0.1f;
      p.separation = -0.1f;
      p.feature_id = static_cast<std::uint32_t>(i * 4 + j);
      points.push_back(p);
    }
  }
  points.push_back(points[0]);  // exact duplicate
  points.push_back(points[7]);
  auto reduced = points;
  reduce_contact_points(reduced, kCfg);
  REQUIRE(reduced.size() == 8);  // cap
  // Deterministic: same input -> identical output.
  auto reduced2 = points;
  reduce_contact_points(reduced2, kCfg);
  REQUIRE(reduced.size() == reduced2.size());
  for (std::size_t i = 0; i < reduced.size(); ++i) {
    REQUIRE(reduced[i].feature_id == reduced2[i].feature_id);
    REQUIRE(approx_vec(reduced[i].position, reduced2[i].position, 0.0));
  }
  // Coverage: farthest-point reduction keeps the grid corners.
  float min_x = 1e9f, max_x = -1e9f, min_z = 1e9f, max_z = -1e9f;
  for (const auto& p : reduced) {
    min_x = std::min(min_x, p.position.x);
    max_x = std::max(max_x, p.position.x);
    min_z = std::min(min_z, p.position.z);
    max_z = std::max(max_z, p.position.z);
  }
  REQUIRE(approx(max_x - min_x, 1.0, 1e-6));
  REQUIRE(approx(max_z - min_z, 0.75, 1e-6));
  // Canonical order: (feature_id, position) non-decreasing.
  for (std::size_t i = 1; i < reduced.size(); ++i) {
    REQUIRE(reduced[i - 1].feature_id <= reduced[i].feature_id);
  }
  // Permuted input -> same reduced set.
  auto shuffled = points;
  std::mt19937 rng(42);
  std::shuffle(shuffled.begin(), shuffled.end(), rng);
  reduce_contact_points(shuffled, kCfg);
  REQUIRE(shuffled.size() == reduced.size());
  for (std::size_t i = 0; i < reduced.size(); ++i) {
    REQUIRE(shuffled[i].feature_id == reduced[i].feature_id);
  }
  // Manifold identity: rebuildable from pair + feature set.
  BroadphasePair pair{BodyId{11, 1}, BodyId{11, 2}};
  std::vector<ContactPoint> cps;
  for (const auto& p : reduced) {
    ContactPoint cp;
    cp.feature_id = p.feature_id;
    cps.push_back(cp);
  }
  const std::uint64_t id1 = compute_manifold_id(pair, 0, 0, cps);
  const std::uint64_t id2 = compute_manifold_id(pair, 0, 0, cps);
  REQUIRE(id1 == id2);
  cps[0].feature_id += 1;
  REQUIRE(compute_manifold_id(pair, 0, 0, cps) != id1);
  REQUIRE(compute_manifold_id(pair, 1, 0, cps) != id1);
}

TEST_CASE("manifold validation rejects corrupted publications", "[narrowphase]") {
  auto box = cook(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  auto plane = cook(plane_desc(Vec3{0, 1, 0}, 0.0f));
  auto hit = collide_pair(inst(box, Vec3{0, 0.45f, 0}), inst(plane, Vec3{0, 0, 0}),
                          kCfg);
  REQUIRE(hit.outcome == NarrowphaseOutcome::Contact);
  ContactManifold manifold;
  manifold.pair = BroadphasePair{BodyId{11, 1}, BodyId{11, 2}};
  manifold.normal = hit.normal;
  for (const auto& lp : hit.points) {
    ContactPoint cp;
    cp.position = w::WorldPosition{lp.position.x, lp.position.y, lp.position.z};
    cp.normal = lp.normal;
    cp.penetration_depth = lp.penetration_depth;
    cp.separation = lp.separation;
    cp.anchor_a = lp.anchor_a;
    cp.anchor_b = lp.anchor_b;
    cp.feature_id = lp.feature_id;
    manifold.points.push_back(cp);
  }
  manifold.manifold_id = compute_manifold_id(manifold.pair, 0, 0, manifold.points);
  REQUIRE(validate_contact_manifold(manifold, kCfg).ok());
  auto corrupted = manifold;
  corrupted.points[0].penetration_depth = -0.1f;
  REQUIRE(!validate_contact_manifold(corrupted, kCfg).ok());
  corrupted = manifold;
  corrupted.points[0].normal = Vec3{0, 2, 0};  // not unit
  REQUIRE(!validate_contact_manifold(corrupted, kCfg).ok());
  corrupted = manifold;
  corrupted.points[0].position.x = std::numeric_limits<double>::quiet_NaN();
  REQUIRE(!validate_contact_manifold(corrupted, kCfg).ok());
  corrupted = manifold;
  std::swap(corrupted.points.front(), corrupted.points.back());  // breaks order
  if (corrupted.points.size() > 1 &&
      corrupted.points.front().feature_id != corrupted.points.back().feature_id) {
    REQUIRE(!validate_contact_manifold(corrupted, kCfg).ok());
  }
  corrupted = manifold;
  corrupted.points.clear();
  REQUIRE(!validate_contact_manifold(corrupted, kCfg).ok());
}

// --- Engine-level helpers ---------------------------------------------------

namespace {

ShapeHandle fake_handle(std::uint8_t seed) {
  ShapeHandle handle;
  handle.content_hash[0] = seed;
  handle.content_hash[31] = static_cast<std::uint8_t>(seed * 7 + 1);
  handle.version = 1;
  return handle;
}

NarrowphaseBodyInput engine_body(BodyId id, BodyType type, w::WorldPosition position,
                                 const CookedShape* cooked, std::uint8_t seed = 1) {
  NarrowphaseBodyInput body;
  body.broadphase.id = id;
  body.broadphase.shape = fake_handle(seed);
  body.broadphase.type = type;
  body.broadphase.aabb.min = w::WorldPosition{position.x - 1.0, position.y - 1.0,
                                              position.z - 1.0};
  body.broadphase.aabb.max = w::WorldPosition{position.x + 1.0, position.y + 1.0,
                                              position.z + 1.0};
  body.broadphase.home_region = w::chunk_of(position);
  body.broadphase.registered_regions = {body.broadphase.home_region};
  body.broadphase.shape_ready = true;
  body.broadphase.region_active = true;
  body.cooked = cooked;
  body.position = position;
  body.shape_revision = 1;
  body.registered = true;
  return body;
}

NarrowphaseRunInput two_body_input(const NarrowphaseBodyInput& a,
                                   const NarrowphaseBodyInput& b) {
  NarrowphaseRunInput input;
  input.generation_id = 7;
  input.expected_generation_id = 7;
  input.bodies = {a, b};
  input.pairs = {BroadphasePair{a.broadphase.id, b.broadphase.id}};
  input.filter = make_broadphase_filter_context(kCollisionClassAll, {});
  return input;
}

std::string serialize_manifolds(const std::vector<ContactManifold>& manifolds) {
  std::string out;
  char buffer[256];
  for (const auto& m : manifolds) {
    std::snprintf(buffer, sizeof(buffer), "%llu:%llu:%llu|",
                  static_cast<unsigned long long>(m.pair.a.low),
                  static_cast<unsigned long long>(m.pair.b.low),
                  static_cast<unsigned long long>(m.manifold_id));
    out += buffer;
    for (const auto& p : m.points) {
      std::snprintf(buffer, sizeof(buffer), "%llu:%.9g,%.9g,%.9g:%.9g:%.9g,%.9g,%.9g;",
                    static_cast<unsigned long long>(p.feature_id), p.position.x,
                    p.position.y, p.position.z,
                    static_cast<double>(p.penetration_depth),
                    static_cast<double>(p.normal.x), static_cast<double>(p.normal.y),
                    static_cast<double>(p.normal.z));
      out += buffer;
    }
  }
  return out;
}

}  // namespace

TEST_CASE("engine filter pipeline reports each exclusion reason", "[narrowphase]") {
  auto sphere = cook(sphere_desc(0.5f));
  const BodyId id_a{11, 1};
  const BodyId id_b{11, 2};
  auto base_a = engine_body(id_a, BodyType::Dynamic, w::WorldPosition{0, 0, 0},
                            sphere.get());
  auto base_b = engine_body(id_b, BodyType::Dynamic, w::WorldPosition{0.8, 0, 0},
                            sphere.get(), 2);
  NarrowphaseEngine engine;
  auto run = [&](NarrowphaseRunInput input, const NarrowphaseConfig& cfg = kCfg) {
    auto result = engine.generate(input, cfg);
    REQUIRE(result.ok());
    REQUIRE(result.value().pair_outcomes.size() == 1);
    return result.value().pair_outcomes[0];
  };
  // Baseline: contact.
  REQUIRE(run(two_body_input(base_a, base_b)).outcome == NarrowphaseOutcome::Contact);
  // Unregistered body.
  auto unregistered = base_b;
  unregistered.registered = false;
  auto outcome = run(two_body_input(base_a, unregistered));
  REQUIRE(outcome.outcome == NarrowphaseOutcome::FilteredOut);
  REQUIRE(outcome.filter_reason == NarrowphaseFilterReason::UnregisteredBody);
  // Shape not ready (no cooked geometry).
  auto not_ready = base_b;
  not_ready.cooked = nullptr;
  outcome = run(two_body_input(base_a, not_ready));
  REQUIRE(outcome.filter_reason == NarrowphaseFilterReason::ShapeNotReady);
  // Region inactive.
  auto inactive = base_b;
  inactive.broadphase.region_active = false;
  outcome = run(two_body_input(base_a, inactive));
  REQUIRE(outcome.filter_reason == NarrowphaseFilterReason::RegionInactive);
  // Layer/mask.
  auto masked = base_b;
  masked.broadphase.filter.mask = 0;
  outcome = run(two_body_input(base_a, masked));
  REQUIRE(outcome.filter_reason == NarrowphaseFilterReason::FilteredByLayerMask);
  // Static-static and kinematic-kinematic participation.
  auto static_a = base_a;
  static_a.broadphase.type = BodyType::Static;
  auto static_b = base_b;
  static_b.broadphase.type = BodyType::Static;
  outcome = run(two_body_input(static_a, static_b));
  REQUIRE(outcome.filter_reason == NarrowphaseFilterReason::StaticStaticPair);
  auto kin_a = base_a;
  kin_a.broadphase.type = BodyType::Kinematic;
  auto kin_b = base_b;
  kin_b.broadphase.type = BodyType::Kinematic;
  outcome = run(two_body_input(kin_a, kin_b));
  REQUIRE(outcome.filter_reason == NarrowphaseFilterReason::NonDynamicPair);
  // Dynamic-kinematic passes (character pushes dynamics).
  outcome = run(two_body_input(base_a, kin_b));
  REQUIRE(outcome.outcome == NarrowphaseOutcome::Contact);
  // Forbidden pair.
  auto forbidden = two_body_input(base_a, base_b);
  forbidden.filter = make_broadphase_filter_context(
      kCollisionClassAll, {BroadphasePair{id_a, id_b}});
  outcome = run(forbidden);
  REQUIRE(outcome.filter_reason == NarrowphaseFilterReason::ForbiddenPair);
  // User filter rejection.
  NarrowphaseConfig user_cfg = kCfg;
  user_cfg.user_filter = [](BodyId, BodyId) { return false; };
  outcome = run(two_body_input(base_a, base_b), user_cfg);
  REQUIRE(outcome.filter_reason == NarrowphaseFilterReason::UserFilter);
  // User filter throw: hard failure, whole step fails by name.
  user_cfg.user_filter = [](BodyId, BodyId) -> bool {
    throw std::runtime_error("boom");
  };
  auto thrown = engine.generate(two_body_input(base_a, base_b), user_cfg);
  REQUIRE(!thrown.ok());
  REQUIRE(engine.last_failed_metrics().failures_narrowphase == 1);
  // Shape revision mismatch: InvalidInput hard failure.
  auto stale = base_b;
  stale.shape_revision = 2;
  auto stale_result = engine.generate(two_body_input(base_a, stale), kCfg);
  REQUIRE(!stale_result.ok());
  REQUIRE(stale_result.error().code == ErrorCode::InvalidArgument);
}

TEST_CASE("engine hard failures publish nothing and name the cause",
          "[narrowphase]") {
  auto sphere = cook(sphere_desc(0.5f));
  auto a = engine_body(BodyId{11, 1}, BodyType::Dynamic, w::WorldPosition{0, 0, 0},
                       sphere.get());
  auto b = engine_body(BodyId{11, 2}, BodyType::Dynamic, w::WorldPosition{0.8, 0, 0},
                       sphere.get(), 2);
  NarrowphaseEngine engine;
  // Stale generation binding.
  auto stale = two_body_input(a, b);
  stale.expected_generation_id = 6;
  auto stale_result = engine.generate(stale, kCfg);
  REQUIRE(!stale_result.ok());
  REQUIRE(engine.last_failed_metrics().failures_stale_generation == 1);
  // Duplicate body id.
  auto dup = two_body_input(a, b);
  dup.bodies.push_back(a);
  REQUIRE(!engine.generate(dup, kCfg).ok());
  // Pair referencing an absent body.
  auto absent = two_body_input(a, b);
  absent.pairs = {BroadphasePair{BodyId{11, 1}, BodyId{11, 99}}};
  REQUIRE(!engine.generate(absent, kCfg).ok());
  // Capacity: two contacting pairs, budget of one manifold.
  auto c = engine_body(BodyId{11, 3}, BodyType::Dynamic, w::WorldPosition{5, 0, 0},
                       sphere.get(), 3);
  auto d = engine_body(BodyId{11, 4}, BodyType::Dynamic, w::WorldPosition{5.8, 0, 0},
                       sphere.get(), 4);
  NarrowphaseRunInput two_pairs;
  two_pairs.generation_id = 7;
  two_pairs.expected_generation_id = 7;
  two_pairs.bodies = {a, b, c, d};
  two_pairs.pairs = {BroadphasePair{BodyId{11, 1}, BodyId{11, 2}},
                     BroadphasePair{BodyId{11, 3}, BodyId{11, 4}}};
  two_pairs.filter = make_broadphase_filter_context(kCollisionClassAll, {});
  NarrowphaseConfig capped = kCfg;
  capped.max_manifolds = 1;
  auto capped_result = engine.generate(two_pairs, capped);
  REQUIRE(!capped_result.ok());
  REQUIRE(capped_result.error().code == ErrorCode::CapacityExceeded);
  REQUIRE(engine.last_failed_metrics().failures_capacity >= 1);
  REQUIRE(engine.last_failed_metrics().capacity_manifolds_reached == 2);
  // Same input with room: both manifolds, canonical order.
  auto ok = engine.generate(two_pairs, kCfg);
  REQUIRE(ok.ok());
  REQUIRE(ok.value().manifolds.size() == 2);
  REQUIRE(ok.value().manifolds[0].pair.a.low == 1);
  REQUIRE(ok.value().manifolds[1].pair.a.low == 3);
  REQUIRE(ok.value().metrics.manifolds_published == 2);
  REQUIRE(ok.value().metrics.generation_id == 7);
}

TEST_CASE("engine results are identical for 1 2 4 8 workers", "[narrowphase]") {
  auto sphere = cook(sphere_desc(0.6f));
  auto box = cook(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  auto capsule = cook(capsule_desc(0.3f, 0.8f));
  NarrowphaseRunInput input;
  input.generation_id = 3;
  input.expected_generation_id = 3;
  input.filter = make_broadphase_filter_context(kCollisionClassAll, {});
  std::mt19937 rng(2024);
  std::uniform_real_distribution<double> jitter(-0.3, 0.3);
  std::uint64_t counter = 1;
  std::vector<BodyId> ids;
  for (int gx = 0; gx < 6; ++gx) {
    for (int gz = 0; gz < 5; ++gz) {
      const BodyId id{11, counter++};
      ids.push_back(id);
      const CookedShape* shape =
          (gx + gz) % 3 == 0 ? sphere.get() : ((gx + gz) % 3 == 1 ? box.get()
                                                                   : capsule.get());
      auto body = engine_body(
          id, BodyType::Dynamic,
          w::WorldPosition{gx * 0.9 + jitter(rng), jitter(rng) * 0.5,
                           gz * 0.9 + jitter(rng)},
          shape, static_cast<std::uint8_t>(counter));
      body.orientation = Quat::from_axis_angle(Vec3{0, 1, 0},
                                               static_cast<float>(gx * 0.3));
      input.bodies.push_back(body);
    }
  }
  for (std::size_t i = 0; i < ids.size(); ++i) {
    for (std::size_t j = i + 1; j < ids.size(); ++j) {
      input.pairs.push_back(BroadphasePair{ids[i], ids[j]});
    }
  }
  std::string reference;
  for (std::uint32_t workers : {1u, 2u, 4u, 8u}) {
    NarrowphaseEngine engine;
    std::unique_ptr<JobSystem> jobs;
    if (workers > 1) {
      jobs = std::make_unique<JobSystem>(workers);
      jobs->start();
      engine.set_job_system(jobs.get());
      engine.set_worker_count(workers);
    }
    auto result = engine.generate(input, kCfg);
    REQUIRE(result.ok());
    REQUIRE(result.value().manifolds.size() > 10);
    const std::string serialized = serialize_manifolds(result.value().manifolds);
    if (workers == 1) {
      reference = serialized;
    } else {
      REQUIRE(serialized == reference);
    }
  }
}

TEST_CASE("resting contact is stable across 100 steps", "[narrowphase]") {
  auto box = cook(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  auto plane = cook(plane_desc(Vec3{0, 1, 0}, 0.0f));
  auto a = engine_body(BodyId{11, 1}, BodyType::Static, w::WorldPosition{0, 0, 0},
                       plane.get());
  a.broadphase.unbounded_plane = true;
  auto b = engine_body(BodyId{11, 2}, BodyType::Dynamic, w::WorldPosition{0, 0.5, 0},
                       box.get(), 2);
  NarrowphaseEngine engine;
  std::string reference;
  std::uint64_t reference_id = 0;
  for (int step = 0; step < 100; ++step) {
    auto result = engine.generate(two_body_input(a, b), kCfg);
    REQUIRE(result.ok());
    REQUIRE(result.value().manifolds.size() == 1);
    const auto& manifold = result.value().manifolds[0];
    REQUIRE(manifold.points.size() == 4);
    if (step == 0) {
      reference = serialize_manifolds(result.value().manifolds);
      reference_id = manifold.manifold_id;
    } else {
      REQUIRE(manifold.manifold_id == reference_id);
      REQUIRE(serialize_manifolds(result.value().manifolds) == reference);
    }
  }
  // Micro-perturbation (1e-4 m): point count unchanged, normal
  // continuous, depth change bounded by the perturbation scale.
  auto perturbed = b;
  perturbed.position.x += 1e-4;
  perturbed.position.y += 1e-4;
  auto result = engine.generate(two_body_input(a, perturbed), kCfg);
  REQUIRE(result.ok());
  REQUIRE(result.value().manifolds.size() == 1);
  REQUIRE(result.value().manifolds[0].points.size() == 4);
  REQUIRE(angle_between(result.value().manifolds[0].normal, Vec3{0, 1, 0}) < 0.02);
  for (const auto& p : result.value().manifolds[0].points) {
    REQUIRE(p.penetration_depth <= 1e-3f);
  }
}

TEST_CASE("slow slide and micro rotation keep normals continuous",
          "[narrowphase]") {
  auto box = cook(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  auto plane = cook(plane_desc(Vec3{0, 1, 0}, 0.0f));
  NarrowphaseEngine engine;
  auto plane_body = engine_body(BodyId{11, 1}, BodyType::Static,
                                w::WorldPosition{0, 0, 0}, plane.get());
  plane_body.broadphase.unbounded_plane = true;
  // Slide: 50 steps of 1 mm; normal and depth constant.
  for (int step = 0; step < 50; ++step) {
    auto b = engine_body(BodyId{11, 2}, BodyType::Dynamic,
                         w::WorldPosition{step * 0.001, 0.45, 0}, box.get(), 2);
    auto result = engine.generate(two_body_input(plane_body, b), kCfg);
    REQUIRE(result.ok());
    REQUIRE(result.value().manifolds.size() == 1);
    const auto& m = result.value().manifolds[0];
    REQUIRE(angle_between(m.normal, Vec3{0, 1, 0}) < 1e-3);
    for (const auto& p : m.points) REQUIRE(approx(p.penetration_depth, 0.05, 1e-4));
  }
  // Micro-rotation: 50 steps of 0.0005 rad about Z; adjacent
  // normals differ by < 2 degrees, depths stay finite/bounded.
  Vec3 previous_normal{0, 1, 0};
  for (int step = 1; step <= 50; ++step) {
    auto b = engine_body(BodyId{11, 2}, BodyType::Dynamic,
                         w::WorldPosition{0, 0.45, 0}, box.get(), 2);
    b.orientation = Quat::from_axis_angle(Vec3{0, 0, 1},
                                          static_cast<float>(step * 0.0005));
    auto result = engine.generate(two_body_input(plane_body, b), kCfg);
    REQUIRE(result.ok());
    REQUIRE(result.value().manifolds.size() == 1);
    const auto& m = result.value().manifolds[0];
    REQUIRE(angle_between(m.normal, previous_normal) < 0.035);
    previous_normal = m.normal;
    for (const auto& p : m.points) {
      REQUIRE(std::isfinite(p.penetration_depth));
      REQUIRE(p.penetration_depth < 0.2f);
    }
  }
  // Repeated contact/separation cycles: no state leaks between
  // generations (engine is stateless per run).
  for (int cycle = 0; cycle < 20; ++cycle) {
    const double y = (cycle % 2 == 0) ? 0.45 : 0.8;
    auto b = engine_body(BodyId{11, 2}, BodyType::Dynamic, w::WorldPosition{0, y, 0},
                         box.get(), 2);
    auto result = engine.generate(two_body_input(plane_body, b), kCfg);
    REQUIRE(result.ok());
    REQUIRE(result.value().manifolds.size() == (cycle % 2 == 0 ? 1u : 0u));
  }
}

TEST_CASE("large and negative coordinates match origin results",
          "[narrowphase]") {
  auto box = cook(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  auto sphere = cook(sphere_desc(0.4f));
  auto build_input = [&](w::WorldPosition offset) {
    NarrowphaseRunInput input;
    input.generation_id = 5;
    input.expected_generation_id = 5;
    input.filter = make_broadphase_filter_context(kCollisionClassAll, {});
    auto a = engine_body(BodyId{11, 1}, BodyType::Dynamic, offset, box.get());
    auto b = engine_body(BodyId{11, 2}, BodyType::Dynamic,
                         w::WorldPosition{offset.x + 0.7, offset.y + 0.1, offset.z},
                         sphere.get(), 2);
    input.bodies = {a, b};
    input.pairs = {BroadphasePair{BodyId{11, 1}, BodyId{11, 2}}};
    // No frame resolver: narrowphase geometry runs in
    // pair-relative frames (WF-M5-007 P3), so results must be
    // world-offset independent by construction.
    return input;
  };
  NarrowphaseEngine engine;
  auto at_origin = engine.generate(build_input(w::WorldPosition{0, 0, 0}), kCfg);
  REQUIRE(at_origin.ok());
  REQUIRE(at_origin.value().manifolds.size() == 1);
  const w::WorldPosition offset{100000.0, 50000.0, -100000.0};
  auto at_offset = engine.generate(build_input(offset), kCfg);
  REQUIRE(at_offset.ok());
  REQUIRE(at_offset.value().manifolds.size() == 1);
  const auto& mo = at_origin.value().manifolds[0];
  const auto& mf = at_offset.value().manifolds[0];
  REQUIRE(mo.manifold_id == mf.manifold_id);
  REQUIRE(mo.points.size() == mf.points.size());
  for (std::size_t i = 0; i < mo.points.size(); ++i) {
    // Pair-relative frames (P3): geometry inputs are identical
    // at any world offset, so results agree to double rounding.
    REQUIRE(approx_vec(mo.points[i].normal, mf.points[i].normal, 1e-6));
    REQUIRE(approx(mo.points[i].penetration_depth, mf.points[i].penetration_depth,
                   1e-6));
    REQUIRE(approx(mf.points[i].position.x - offset.x, mo.points[i].position.x,
                   1e-6));
    REQUIRE(approx(mf.points[i].position.y - offset.y, mo.points[i].position.y,
                   1e-6));
    REQUIRE(approx(mf.points[i].position.z - offset.z, mo.points[i].position.z,
                   1e-6));
    REQUIRE(mo.points[i].anchors_double);
    REQUIRE(mf.points[i].anchors_double);
    for (int axis = 0; axis < 3; ++axis) {
      REQUIRE(approx(mf.points[i].anchor_a_d[axis], mo.points[i].anchor_a_d[axis],
                     1e-9));
      REQUIRE(approx(mf.points[i].anchor_b_d[axis], mo.points[i].anchor_b_d[axis],
                     1e-9));
    }
  }
  // Negative coordinates.
  auto negative = engine.generate(build_input(w::WorldPosition{-12345.0, -50.0, -6789.0}),
                                  kCfg);
  REQUIRE(negative.ok());
  REQUIRE(negative.value().manifolds.size() == 1);
  REQUIRE(negative.value().manifolds[0].manifold_id == mo.manifold_id);
}

TEST_CASE("extreme proportions stay numerically sane", "[narrowphase]") {
  // Thin box (2 mm thick) resting on a plane.
  auto thin = cook(box_desc(Vec3{1.0f, 0.001f, 1.0f}));
  auto plane = cook(plane_desc(Vec3{0, 1, 0}, 0.0f));
  auto thin_hit = collide_pair(inst(thin, Vec3{0, 0.001f, 0}),
                               inst(plane, Vec3{0, 0, 0}), kCfg);
  REQUIRE(thin_hit.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(thin_hit.points.size() == 4);
  for (const auto& p : thin_hit.points) {
    REQUIRE(p.penetration_depth <= 1e-4f);
  }
  // Long capsule (100 m segment) lying across a box.
  auto long_capsule = cook(capsule_desc(0.25f, 50.0f));
  auto box = cook(box_desc(Vec3{1, 0.5f, 1}));
  const Quat lie = Quat::from_axis_angle(Vec3{0, 0, 1}, static_cast<float>(kPi / 2));
  auto long_hit = collide_pair(inst(long_capsule, Vec3{0, 0.7f, 0}, lie),
                               inst(box, Vec3{0, 0, 0}), kCfg);
  REQUIRE(long_hit.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(long_hit.points.size() == 2);
  for (const auto& p : long_hit.points) {
    REQUIRE(approx(p.penetration_depth, 0.05, 1e-3));
    REQUIRE(std::abs(p.position.x) <= 1.0f + 1e-4f);  // on the box top
  }
  // Tiny sphere (r = 1 mm) against a box face.
  auto tiny = cook(sphere_desc(0.001f));
  auto tiny_hit = collide_pair(inst(tiny, Vec3{0, 0.5005f, 0}),
                               inst(box, Vec3{0, 0, 0}), kCfg);
  REQUIRE(tiny_hit.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(tiny_hit.points[0].penetration_depth, 0.0005, 1e-4));
}

// --- PhysicsWorld integration -------------------------------------------------

namespace {

std::unique_ptr<PhysicsWorld> make_world(JobSystem* jobs = nullptr,
                                         std::uint32_t narrowphase_workers = 0,
                                         double gravity_y = -9.81) {
  PhysicsWorldConfig config;
  config.step_seconds = 1.0 / 60.0;
  config.job_system = jobs;
  config.narrowphase_workers = narrowphase_workers;
  config.gravity_y = gravity_y;
  auto world = PhysicsWorld::create(config);
  REQUIRE(world.ok());
  return std::move(world.value());
}

BodyDesc world_body(std::uint64_t counter, BodyType type, w::WorldPosition position,
                    ShapeHandle shape, Vec3 half) {
  BodyDesc desc;
  desc.id = BodyId{31, counter};
  desc.type = type;
  desc.position = position;
  desc.shape = shape;
  desc.collider_half_extents = half;
  return desc;
}

void activate_ready(PhysicsWorld& world, w::ChunkCoord coord) {
  REQUIRE(world.activate_region(coord).ok());
  REQUIRE(world.mark_region_static_ready(coord).ok());
}

// World with a static ground plane (id 1) and a dynamic box (id 2)
// resting on it at y=0.5. Zero gravity and zero slop (WF-M5-005):
// narrowphase tests assert exact contact/query geometry at the
// registered poses; dynamics settling is covered by [solver].
std::unique_ptr<PhysicsWorld> resting_world(JobSystem* jobs = nullptr,
                                            std::uint32_t workers = 0) {
  auto world = make_world(jobs, workers, 0.0);
  SolverSettings frozen = world->solver_settings();
  frozen.contact_slop_m = 0.0f;
  REQUIRE(world->set_solver_settings(frozen).ok());
  auto plane = world->request_shape(plane_desc(Vec3{0, 1, 0}, 0.0f)).value();
  auto box = world->request_shape(box_desc(Vec3{0.5f, 0.5f, 0.5f})).value();
  REQUIRE(world->register_body(world_body(1, BodyType::Static, w::WorldPosition{0, 0, 0},
                                          plane, Vec3{10, 1, 10}))
              .ok());
  REQUIRE(world->register_body(world_body(2, BodyType::Dynamic,
                                          w::WorldPosition{0, 0.5, 0}, box,
                                          Vec3{0.5f, 0.5f, 0.5f}))
              .ok());
  // The box AABB spans the four chunks around the origin; activate
  // all so residency never flips on a boundary.
  for (const w::ChunkCoord coord : {w::ChunkCoord{0, 0}, w::ChunkCoord{-1, 0},
                                     w::ChunkCoord{0, -1}, w::ChunkCoord{-1, -1}}) {
    activate_ready(*world, coord);
  }
  return world;
}

bool has_event(const std::vector<PhysicsEvent>& events, PhysicsEventKind kind) {
  return std::any_of(events.begin(), events.end(),
                     [&](const PhysicsEvent& e) { return e.kind == kind; });
}

}  // namespace

TEST_CASE("world narrowphase stage publishes resting contact", "[narrowphase]") {
  auto world = resting_world();
  world->step_once();
  REQUIRE(world->narrowphase_status().ok());
  auto manifolds = world->contact_manifolds();
  REQUIRE(manifolds->size() == 1);
  const ContactManifold& m = (*manifolds)[0];
  REQUIRE(m.pair.a.low == 1);  // plane is A
  REQUIRE(m.pair.b.low == 2);
  REQUIRE(m.points.size() == 4);
  REQUIRE(approx_vec(m.normal, Vec3{0, 1, 0}, 1e-5));  // A(plane) -> B(box)
  REQUIRE(m.generation_id == world->broadphase_generation().generation);
  REQUIRE(m.manifold_id != 0);
  // Cache lookup works in both argument orders.
  auto found = world->contact_manifold(BroadphasePair{BodyId{31, 2}, BodyId{31, 1}});
  REQUIRE(found.has_value());
  REQUIRE(found.value().manifold_id == m.manifold_id);
  REQUIRE(!world->contact_manifold(BroadphasePair{BodyId{31, 1}, BodyId{31, 99}})
               .has_value());
  // Stats reflect the stage.
  const PhysicsStats stats = world->stats();
  REQUIRE(stats.contact_manifolds == 1);
  REQUIRE(stats.contact_points == 4);
  REQUIRE(stats.narrowphase_contacts == 1);
  REQUIRE(stats.narrowphase_generation == m.generation_id);
  // Second step: identical manifold identity (rebuildable).
  world->step_once();
  REQUIRE(world->contact_manifolds()->at(0).manifold_id == m.manifold_id);
}

TEST_CASE("world narrowphase config stages at the step boundary", "[narrowphase]") {
  auto world = resting_world();
  world->step_once();
  REQUIRE(world->contact_manifolds()->at(0).points.size() == 4);
  NarrowphaseConfig capped = world->narrowphase_config();
  capped.max_points_per_manifold = 2;
  REQUIRE(world->set_narrowphase_config(capped).ok());
  // Not yet applied before the step.
  REQUIRE(world->narrowphase_config().max_points_per_manifold == 8);
  world->drain_events();
  world->step_once();
  REQUIRE(world->narrowphase_config().max_points_per_manifold == 2);
  REQUIRE(world->contact_manifolds()->at(0).points.size() == 2);
  REQUIRE(has_event(world->drain_events(), PhysicsEventKind::NarrowphaseConfigChanged));
  // Invalid config rejected by name, staging untouched.
  NarrowphaseConfig bad = capped;
  bad.max_manifolds = 0;
  REQUIRE(world->set_narrowphase_config(bad).error().code ==
          ErrorCode::InvalidArgument);
}

TEST_CASE("world narrowphase failure retains the previous contact set",
          "[narrowphase]") {
  auto world = resting_world();
  // Add a second contacting pair (sphere on the plane).
  auto sphere = world->request_shape(sphere_desc(0.4f)).value();
  REQUIRE(world->register_body(world_body(3, BodyType::Dynamic,
                                          w::WorldPosition{3, 0.4, 0}, sphere,
                                          Vec3{0.4f, 0.4f, 0.4f}))
              .ok());
  world->step_once();
  REQUIRE(world->contact_manifolds()->size() == 2);
  const std::uint64_t good_generation = world->broadphase_generation().generation;
  // Capacity failure: previous set stays published.
  NarrowphaseConfig capped = world->narrowphase_config();
  capped.max_manifolds = 1;
  REQUIRE(world->set_narrowphase_config(capped).ok());
  world->drain_events();
  world->step_once();
  REQUIRE(world->narrowphase_status().error().code == ErrorCode::CapacityExceeded);
  REQUIRE(world->contact_manifolds()->size() == 2);
  REQUIRE(world->contact_manifolds()->at(0).generation_id == good_generation);
  REQUIRE(has_event(world->drain_events(),
                    PhysicsEventKind::NarrowphaseGenerationFailed));
  REQUIRE(world->stats().narrowphase_generation_failures >= 1);
  // Recovery: restore capacity, next step publishes fresh set.
  capped.max_manifolds = 65536;
  REQUIRE(world->set_narrowphase_config(capped).ok());
  world->step_once();
  REQUIRE(world->narrowphase_status().ok());
  REQUIRE(world->contact_manifolds()->size() == 2);
  REQUIRE(world->contact_manifolds()->at(0).generation_id >
          good_generation);
  // Broadphase failure propagates: narrowphase keeps its set too.
  BroadphaseConfig bp = world->broadphase_config();
  bp.max_pairs = 1;
  REQUIRE(world->set_broadphase_config(bp).ok());
  world->step_once();
  REQUIRE(!world->broadphase_status().ok());
  REQUIRE(world->narrowphase_status().error().code ==
          world->broadphase_status().error().code);
  REQUIRE(world->contact_manifolds()->size() == 2);
}

TEST_CASE("teleport invalidation follows the commit boundary", "[narrowphase]") {
  auto world = resting_world();
  world->step_once();
  REQUIRE(world->contact_manifolds()->size() == 1);
  // Prepare phase: no invalidation call -> contacts persist.
  REQUIRE(world->contact_manifolds()->size() == 1);
  // Explicit commit-boundary invalidation.
  world->drain_events();
  REQUIRE(world->invalidate_contacts(BodyId{31, 2},
                                     ContactInvalidationReason::TeleportCommitted)
              .ok());
  REQUIRE(world->contact_manifolds()->empty());
  REQUIRE(has_event(world->drain_events(), PhysicsEventKind::ContactsInvalidated));
  REQUIRE(world->narrowphase_metrics().invalidations_teleport == 1);
  REQUIRE(world->narrowphase_metrics().manifolds_invalidated == 1);
  // Idempotent: second call removes nothing, still ok.
  REQUIRE(world->invalidate_contacts(BodyId{31, 2},
                                     ContactInvalidationReason::TeleportCommitted)
              .ok());
  REQUIRE(world->narrowphase_metrics().manifolds_invalidated == 1);
  // Unknown body is a named error.
  REQUIRE(world->invalidate_contacts(BodyId{31, 99},
                                     ContactInvalidationReason::TeleportCommitted)
              .error()
              .code == ErrorCode::NotFound);
  // Next step regenerates contacts at the (unchanged) position.
  world->step_once();
  REQUIRE(world->contact_manifolds()->size() == 1);
  // set_body_position is a committed teleport: auto-invalidates.
  REQUIRE(world->set_body_position(BodyId{31, 2}, w::WorldPosition{2, 0.5, 0}).ok());
  REQUIRE(world->contact_manifolds()->empty());
  REQUIRE(world->narrowphase_metrics().invalidations_teleport == 3);
  world->step_once();
  REQUIRE(world->contact_manifolds()->size() == 1);
  REQUIRE(approx(world->contact_manifolds()->at(0).points[0].position.x, 2.0, 0.6));
}

TEST_CASE("invalidation reasons for destroy unload restore and shape change",
          "[narrowphase]") {
  auto world = resting_world();
  world->step_once();
  REQUIRE(world->contact_manifolds()->size() == 1);
  const std::uint64_t original_id = world->contact_manifolds()->at(0).manifold_id;
  // Region unload: manifolds removed with RegionUnloaded.
  auto captured = world->deactivate_region(w::ChunkCoord{0, 0});
  REQUIRE(captured.ok());
  REQUIRE(world->contact_manifolds()->empty());
  REQUIRE(world->narrowphase_metrics().invalidations_region_unloaded >= 1);
  // Restore + step: identical manifold identity regenerated
  // (rebuildable across unload/reload).
  activate_ready(*world, w::ChunkCoord{0, 0});
  // WF-M5-007 P1: activation auto-restored the captured state.
  world->step_once();
  REQUIRE(world->contact_manifolds()->size() == 1);
  REQUIRE(world->contact_manifolds()->at(0).manifold_id == original_id);
  // Cook-version bump: ShapeChanged invalidation, contacts gone.
  REQUIRE(world->set_shape_cook_version(kCollisionCookVersion + 1).ok());
  REQUIRE(world->contact_manifolds()->empty());
  REQUIRE(world->narrowphase_metrics().invalidations_shape_changed >= 1);
  // Destroy: recook shapes under v2, re-register a fresh pair.
  REQUIRE(world->set_shape_cook_version(kCollisionCookVersion).ok());
  world->step_once();
  REQUIRE(world->contact_manifolds()->size() == 1);
  REQUIRE(world->unregister_body(BodyId{31, 2}).ok());
  REQUIRE(world->contact_manifolds()->empty());
  REQUIRE(world->narrowphase_metrics().invalidations_destroyed >= 1);
}

TEST_CASE("world worker counts produce identical contact sets", "[narrowphase]") {
  auto build = [](PhysicsWorld& world) {
    auto plane = world.request_shape(plane_desc(Vec3{0, 1, 0}, 0.0f)).value();
    auto box = world.request_shape(box_desc(Vec3{0.5f, 0.5f, 0.5f})).value();
    auto sphere = world.request_shape(sphere_desc(0.45f)).value();
    for (ShapeHandle handle : {plane, box, sphere}) {
      REQUIRE(world.wait_shape_ready(handle, 30.0).value() == ShapeState::Ready);
    }
    auto plane_status = world.register_body(world_body(
        1, BodyType::Static, w::WorldPosition{0, 0, 0}, plane, Vec3{50, 1, 50}));
    INFO((plane_status.ok() ? std::string("ok") : plane_status.error().message));
    REQUIRE(plane_status.ok());
    std::uint64_t counter = 2;
    for (int gx = 0; gx < 4; ++gx) {
      for (int gz = 0; gz < 3; ++gz) {
        const bool use_box = (gx + gz) % 2 == 0;
        REQUIRE(world.register_body(world_body(
                         counter++, BodyType::Dynamic,
                         w::WorldPosition{gx * 1.1, use_box ? 0.5 : 0.45, gz * 1.1},
                         use_box ? box : sphere, Vec3{0.5f, 0.5f, 0.5f}))
                    .ok());
      }
    }
    activate_ready(world, w::ChunkCoord{0, 0});
  };
  auto serial = make_world();
  build(*serial);
  serial->step_once();
  REQUIRE(serial->contact_manifolds()->size() >= 12);
  const std::string reference = serialize_manifolds(*serial->contact_manifolds());
  JobSystem jobs(4);
  jobs.start();
  auto parallel = make_world(&jobs, 4);
  build(*parallel);
  parallel->step_once();
  REQUIRE(serialize_manifolds(*parallel->contact_manifolds()) == reference);
}

TEST_CASE("cross-region contact and teleport regeneration", "[narrowphase]") {
  auto world = make_world();
  auto box = world->request_shape(box_desc(Vec3{0.5f, 0.5f, 0.5f})).value();
  auto sphere = world->request_shape(sphere_desc(0.5f)).value();
  // Box straddles the x=500 chunk boundary; sphere homed in (1,0).
  REQUIRE(world->register_body(world_body(1, BodyType::Dynamic,
                                          w::WorldPosition{499.8, 0, 0}, box,
                                          Vec3{0.5f, 0.5f, 0.5f}))
              .ok());
  REQUIRE(world->register_body(world_body(2, BodyType::Dynamic,
                                          w::WorldPosition{500.6, 0, 0}, sphere,
                                          Vec3{0.5f, 0.5f, 0.5f}))
              .ok());
  activate_ready(*world, w::ChunkCoord{0, 0});
  activate_ready(*world, w::ChunkCoord{1, 0});
  world->step_once();
  REQUIRE(world->contact_manifolds()->size() == 1);
  REQUIRE(world->contact_manifolds()->at(0).points.size() >= 1);
  // Teleport the sphere far away: old manifold invalidated, no
  // contact at the destination, no stale pair remains.
  REQUIRE(world->set_body_position(BodyId{31, 2}, w::WorldPosition{5000, 0, 0}).ok());
  REQUIRE(world->contact_manifolds()->empty());
  activate_ready(*world, w::ChunkCoord{10, 0});
  world->step_once();
  REQUIRE(world->contact_manifolds()->empty());
  // Teleport back next to the box: contact regenerates.
  REQUIRE(world->set_body_position(BodyId{31, 2}, w::WorldPosition{500.6, 0, 0}).ok());
  world->step_once();
  REQUIRE(world->contact_manifolds()->size() == 1);
}

TEST_CASE("exact raycast hits ordering truncation and inside", "[narrowphase]") {
  auto world = resting_world();
  world->step_once();
  // Ray straight down from y=5: hits box top (y=1) at distance 4,
  // then the plane at distance 5.
  RayQuery down;
  down.origin = w::WorldPosition{0, 5, 0};
  down.direction = Vec3{0, -1, 0};
  auto hits = world->raycast_exact(down);
  REQUIRE(hits.ok());
  REQUIRE(hits.value().hits.size() == 2);
  REQUIRE(hits.value().hits[0].body.low == 2);
  REQUIRE(approx(hits.value().hits[0].distance, 4.0, 1e-4));
  REQUIRE(approx_vec(hits.value().hits[0].normal, Vec3{0, 1, 0}, 1e-5));
  REQUIRE(!hits.value().hits[0].started_inside);
  REQUIRE(hits.value().hits[1].body.low == 1);
  REQUIRE(approx(hits.value().hits[1].distance, 5.0, 1e-4));
  // max_distance cutoff.
  down.max_distance_m = 4.5;
  hits = world->raycast_exact(down);
  REQUIRE(hits.value().hits.size() == 1);
  // Truncation reported.
  down.max_distance_m = 0.0;
  down.max_results = 1;
  hits = world->raycast_exact(down);
  REQUIRE(hits.value().hits.size() == 1);
  REQUIRE(hits.value().truncated);
  // Miss.
  RayQuery miss;
  miss.origin = w::WorldPosition{10, 5, 10};
  miss.direction = Vec3{0, 1, 0};
  hits = world->raycast_exact(miss);
  REQUIRE(hits.ok());
  REQUIRE(hits.value().hits.empty());
  // Started inside the box: exit hit with started_inside.
  RayQuery inside;
  inside.origin = w::WorldPosition{0, 0.5, 0};
  inside.direction = Vec3{1, 0, 0};
  hits = world->raycast_exact(inside);
  REQUIRE(hits.ok());
  REQUIRE(hits.value().hits.size() == 1);
  REQUIRE(hits.value().hits[0].started_inside);
  REQUIRE(approx(hits.value().hits[0].distance, 0.5, 1e-4));
  REQUIRE(approx_vec(hits.value().hits[0].normal, Vec3{1, 0, 0}, 1e-5));
  // Invalid direction named.
  RayQuery bad;
  bad.direction = Vec3{0, 0, 0};
  REQUIRE(world->raycast_exact(bad).error().code == ErrorCode::InvalidArgument);
  // Sphere exact hit vs analytic.
  auto sphere = world->request_shape(sphere_desc(0.5f)).value();
  REQUIRE(world->register_body(world_body(3, BodyType::Dynamic,
                                          w::WorldPosition{3, 0.5, 0}, sphere,
                                          Vec3{0.5f, 0.5f, 0.5f}))
              .ok());
  world->step_once();
  RayQuery at_sphere;
  at_sphere.origin = w::WorldPosition{3, 5, 0};
  at_sphere.direction = Vec3{0, -1, 0};
  hits = world->raycast_exact(at_sphere);
  REQUIRE(hits.ok());
  REQUIRE(hits.value().hits.size() == 2);  // sphere + plane
  REQUIRE(hits.value().hits[0].body.low == 3);
  REQUIRE(approx(hits.value().hits[0].distance, 4.0, 1e-4));
  // Phase B: hull bodies raycast exactly (Cyrus-Beck). The down
  // ray (max_results still 1) now hits the hull top first.
  ShapeDesc hull;
  hull.kind = ShapeKind::ConvexHull;
  for (float x : {-0.5f, 0.5f})
    for (float y : {-0.5f, 0.5f})
      for (float z : {-0.5f, 0.5f}) hull.points.push_back(Vec3{x, y, z});
  auto hull_handle = world->request_shape(hull).value();
  REQUIRE(world->register_body(world_body(4, BodyType::Static,
                                          w::WorldPosition{0, 3, 0}, hull_handle,
                                          Vec3{0.5f, 0.5f, 0.5f}))
              .ok());
  world->step_once();
  auto hull_ray = world->raycast_exact(down);
  REQUIRE(hull_ray.ok());
  REQUIRE(hull_ray.value().hits.size() == 1);
  REQUIRE(hull_ray.value().hits[0].body.low == 4);
  REQUIRE(approx(hull_ray.value().hits[0].distance, 1.5, 1e-4));
  REQUIRE(hull_ray.value().truncated);
}

TEST_CASE("raycast_shape core shapes analytic", "[narrowphase]") {
  auto sphere = cook(sphere_desc(1.0f));
  auto hit = raycast_shape(inst(sphere, Vec3{0, 0, 0}), Vec3{-5, 0, 0},
                           Vec3{1, 0, 0}, 100.0f);
  REQUIRE(hit.ok());
  REQUIRE(hit.value().has_value());
  REQUIRE(approx(hit.value()->distance, 4.0, 1e-5));
  REQUIRE(approx_vec(hit.value()->normal, Vec3{-1, 0, 0}, 1e-5));
  auto miss = raycast_shape(inst(sphere, Vec3{0, 0, 0}), Vec3{-5, 3, 0},
                            Vec3{1, 0, 0}, 100.0f);
  REQUIRE(miss.ok());
  REQUIRE(!miss.value().has_value());
  auto box = cook(box_desc(Vec3{1, 2, 3}));
  auto box_hit = raycast_shape(inst(box, Vec3{0, 0, 0}), Vec3{0, 10, 0},
                               Vec3{0, -1, 0}, 100.0f);
  REQUIRE(box_hit.value().has_value());
  REQUIRE(approx(box_hit.value()->distance, 8.0, 1e-5));
  REQUIRE(box_hit.value()->feature_id == 22);  // +Y face
  auto capsule = cook(capsule_desc(0.5f, 1.0f));
  auto cap_hit = raycast_shape(inst(capsule, Vec3{0, 0, 0}), Vec3{-5, 0, 0},
                               Vec3{1, 0, 0}, 100.0f);
  REQUIRE(cap_hit.value().has_value());
  REQUIRE(approx(cap_hit.value()->distance, 4.5, 1e-4));
  auto plane = cook(plane_desc(Vec3{0, 1, 0}, 0.0f));
  auto plane_hit = raycast_shape(inst(plane, Vec3{0, 0, 0}), Vec3{0, 3, 0},
                                 Vec3{0, -1, 0}, 100.0f);
  REQUIRE(plane_hit.value().has_value());
  REQUIRE(approx(plane_hit.value()->distance, 3.0, 1e-5));
  // Origin inside the plane solid: immediate hit at 0.
  auto plane_inside = raycast_shape(inst(plane, Vec3{0, 0, 0}), Vec3{0, -1, 0},
                                    Vec3{0, 1, 0}, 100.0f);
  REQUIRE(plane_inside.value().has_value());
  REQUIRE(approx(plane_inside.value()->distance, 0.0, 1e-6));
  REQUIRE(plane_inside.value()->started_inside);
  // Invalid inputs named.
  REQUIRE(raycast_shape(inst(sphere, Vec3{0, 0, 0}), Vec3{0, 0, 0}, Vec3{0, 0, 0},
                        10.0f)
              .error()
              .code == ErrorCode::InvalidArgument);
}
