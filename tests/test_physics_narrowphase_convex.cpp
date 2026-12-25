// WEFTFORGE narrowphase Phase B tests (WF-M5-004,
// docs/design/M5_004_NARROWPHASE_DESIGN.md section 16): convex
// hull pairs against an independent double-precision SAT
// reference, mesh/heightfield surface pairs against per-triangle
// analytic references, compound decomposition with sub-shape
// traceability, exact ray/overlap/shape-cast queries, the
// eight-scene G5 matrix, capsule-box SAT-vs-EPA recheck, worker
// determinism, and failure semantics. Deterministic: fixed
// seeds, no wall-clock assertions.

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

Quat axis_angle(Vec3 axis, double angle) {
  const double half = angle * 0.5;
  const double s = std::sin(half);
  const Vec3 a = axis.normalized();
  return Quat{static_cast<float>(a.x * s), static_cast<float>(a.y * s),
              static_cast<float>(a.z * s), static_cast<float>(std::cos(half))};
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
ShapeDesc hull_cube_desc(float half) {
  ShapeDesc desc;
  desc.kind = ShapeKind::ConvexHull;
  for (float x : {-half, half})
    for (float y : {-half, half})
      for (float z : {-half, half}) desc.points.push_back(Vec3{x, y, z});
  return desc;
}
ShapeDesc hull_tetra_desc() {
  ShapeDesc desc;
  desc.kind = ShapeKind::ConvexHull;
  desc.points = {Vec3{1, 1, 1}, Vec3{1, -1, -1}, Vec3{-1, 1, -1}, Vec3{-1, -1, 1}};
  return desc;
}
ShapeDesc hull_octa_desc() {
  ShapeDesc desc;
  desc.kind = ShapeKind::ConvexHull;
  desc.points = {Vec3{1, 0, 0}, Vec3{-1, 0, 0}, Vec3{0, 1, 0},
                 Vec3{0, -1, 0}, Vec3{0, 0, 1}, Vec3{0, 0, -1}};
  return desc;
}
// Flat ground mesh: two triangles spanning [-5,5]^2 at y=0,
// wound so the front normal is +Y.
ShapeDesc ground_mesh_desc() {
  ShapeDesc desc;
  desc.kind = ShapeKind::TriangleMesh;
  desc.vertices = {Vec3{-5, 0, -5}, Vec3{5, 0, -5}, Vec3{5, 0, 5}, Vec3{-5, 0, 5}};
  desc.triangles = {std::array<std::uint32_t, 3>{0, 2, 1},
                    std::array<std::uint32_t, 3>{0, 3, 2}};
  return desc;
}
// Single triangle in the XZ plane, front normal +Y.
ShapeDesc tri_mesh_desc() {
  ShapeDesc desc;
  desc.kind = ShapeKind::TriangleMesh;
  desc.vertices = {Vec3{-1, 0, -1}, Vec3{1, 0, -1}, Vec3{0, 0, 1}};
  desc.triangles = {std::array<std::uint32_t, 3>{0, 2, 1}};
  return desc;
}
ShapeDesc heightfield_desc(std::uint32_t nx, std::uint32_t nz, float cell,
                           const std::vector<float>& heights) {
  ShapeDesc desc;
  desc.kind = ShapeKind::HeightField;
  desc.grid_nx = nx;
  desc.grid_nz = nz;
  desc.cell_size = cell;
  desc.heights = heights;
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

// ----------------------------------------------------------------
// Independent SAT reference (double precision) for two convex
// polytopes given as world-space vertex sets + face normals +
// edge directions. Returns signed separation (negative = depth)
// and the A -> B normal of the winning axis. This is a different
// algorithm from the production GJK/EPA path, so agreement is
// meaningful cross-validation.
struct SatReference {
  double separation = 0.0;
  Vec3 normal{};
  bool separated = false;
};

struct Polytope {
  std::vector<Vec3> vertices;
  std::vector<Vec3> face_normals;
  std::vector<Vec3> edge_dirs;
};

Polytope hull_polytope(const CookedShape& shape, Vec3 position, Quat orientation) {
  Polytope poly;
  for (const Vec3& v : shape.hull_vertices) {
    poly.vertices.push_back(position + orientation.rotate(v));
  }
  for (const HullFace& face : shape.hull_faces) {
    poly.face_normals.push_back(orientation.rotate(face.normal));
    for (int e = 0; e < 3; ++e) {
      const Vec3 a = shape.hull_vertices[face.vertices[e]];
      const Vec3 b = shape.hull_vertices[face.vertices[(e + 1) % 3]];
      poly.edge_dirs.push_back(orientation.rotate(b - a));
    }
  }
  return poly;
}

SatReference sat_reference(const Polytope& a, const Polytope& b) {
  Vec3 center_a{}, center_b{};
  for (const Vec3& v : a.vertices) center_a = center_a + v;
  for (const Vec3& v : b.vertices) center_b = center_b + v;
  center_a = center_a * (1.0f / static_cast<float>(a.vertices.size()));
  center_b = center_b * (1.0f / static_cast<float>(b.vertices.size()));
  const Vec3 delta = center_b - center_a;
  std::vector<Vec3> axes;
  for (const Vec3& n : a.face_normals) axes.push_back(n);
  for (const Vec3& n : b.face_normals) axes.push_back(n);
  for (const Vec3& ea : a.edge_dirs) {
    for (const Vec3& eb : b.edge_dirs) {
      const Vec3 cross = ea.cross(eb);
      if (cross.dot(cross) > 1e-12f) axes.push_back(cross);
    }
  }
  SatReference best;
  double best_gap = -std::numeric_limits<double>::max();  // max gap (separation)
  double best_overlap = std::numeric_limits<double>::max();
  Vec3 best_gap_axis{};
  Vec3 best_overlap_axis{};
  for (Vec3 axis : axes) {
    const double len = axis.length();
    if (len < 1e-12) continue;
    axis = axis * static_cast<float>(1.0 / len);
    double min_a = 1e30, max_a = -1e30, min_b = 1e30, max_b = -1e30;
    for (const Vec3& v : a.vertices) {
      const double d = v.dot(axis);
      min_a = std::min(min_a, d);
      max_a = std::max(max_a, d);
    }
    for (const Vec3& v : b.vertices) {
      const double d = v.dot(axis);
      min_b = std::min(min_b, d);
      max_b = std::max(max_b, d);
    }
    const double gap = std::max(min_b - max_a, min_a - max_b);
    const double overlap = std::min(max_a, max_b) - std::max(min_a, min_b);
    if (gap > best_gap) {
      best_gap = gap;
      best_gap_axis = axis;
    }
    if (overlap < best_overlap) {
      best_overlap = overlap;
      best_overlap_axis = axis;
    }
  }
  if (best_gap > 0.0) {
    best.separated = true;
    best.separation = best_gap;
    best.normal = delta.dot(best_gap_axis) >= 0.0f ? best_gap_axis : -best_gap_axis;
  } else {
    best.separated = false;
    best.separation = -best_overlap;
    best.normal =
        delta.dot(best_overlap_axis) >= 0.0f ? best_overlap_axis : -best_overlap_axis;
  }
  return best;
}

// Exact polytope distance reference (double precision) by
// feature enumeration: vertex-vertex, vertex-edge, vertex-face
// (via triangle closest points), and edge-edge segment-segment.
// The SAT max-gap is only a lower bound on distance, so
// separated cases use this reference instead.
double segment_segment_distance(Vec3 p1, Vec3 q1, Vec3 p2, Vec3 q2) {
  const Vec3 d1 = q1 - p1, d2 = q2 - p2, r = p1 - p2;
  const double a = d1.dot(d1), e = d2.dot(d2), f = d2.dot(r);
  double s = 0.0, t = 0.0;
  if (a <= 0.0 && e <= 0.0) return r.length();
  if (a <= 0.0) {
    t = std::clamp(f / e, 0.0, 1.0);
  } else {
    const double c = d1.dot(r);
    if (e <= 0.0) {
      s = std::clamp(-c / a, 0.0, 1.0);
    } else {
      const double b = d1.dot(d2);
      const double denom = a * e - b * b;
      s = denom > 0.0 ? std::clamp((b * f - c * e) / denom, 0.0, 1.0) : 0.0;
      t = (b * s + f) / e;
      if (t < 0.0) {
        t = 0.0;
        s = std::clamp(-c / a, 0.0, 1.0);
      } else if (t > 1.0) {
        t = 1.0;
        s = std::clamp((b - c) / a, 0.0, 1.0);
      }
    }
  }
  const Vec3 c1 = p1 + d1 * static_cast<float>(s);
  const Vec3 c2 = p2 + d2 * static_cast<float>(t);
  return (c1 - c2).length();
}

double point_triangle_distance(Vec3 p, Vec3 a, Vec3 b, Vec3 c) {
  const Vec3 ab = b - a, ac = c - a, ap = p - a;
  const double d1 = ab.dot(ap), d2 = ac.dot(ap);
  if (d1 <= 0 && d2 <= 0) return (p - a).length();
  const Vec3 bp = p - b;
  const double d3 = ab.dot(bp), d4 = ac.dot(bp);
  if (d3 >= 0 && d4 <= d3) return (p - b).length();
  const double vc = d1 * d4 - d3 * d2;
  if (vc <= 0 && d1 >= 0 && d3 <= 0) {
    const double v = d1 / (d1 - d3);
    return (p - (a + ab * static_cast<float>(v))).length();
  }
  const Vec3 cp = p - c;
  const double d5 = ab.dot(cp), d6 = ac.dot(cp);
  if (d6 >= 0 && d5 <= d6) return (p - c).length();
  const double vb = d5 * d2 - d1 * d6;
  if (vb <= 0 && d2 >= 0 && d6 <= 0) {
    const double w = d2 / (d2 - d6);
    return (p - (a + ac * static_cast<float>(w))).length();
  }
  const double va = d3 * d6 - d5 * d4;
  if (va <= 0 && (d4 - d3) >= 0 && (d5 - d6) >= 0) {
    const double w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
    return (p - (b + (c - b) * static_cast<float>(w))).length();
  }
  const double inv = 1.0 / (va + vb + vc);
  const double v = vb * inv, w = vc * inv;
  return (p - (a + ab * static_cast<float>(v) + ac * static_cast<float>(w))).length();
}

double polytope_distance_reference(const CookedShape& shape_a, Vec3 pa, Quat qa,
                                   const CookedShape& shape_b, Vec3 pb, Quat qb) {
  auto verts = [](const CookedShape& s, Vec3 p, Quat q) {
    std::vector<Vec3> out;
    for (const Vec3& v : s.hull_vertices) out.push_back(p + q.rotate(v));
    return out;
  };
  auto edges = [](const CookedShape& s, const std::vector<Vec3>& vs) {
    std::vector<std::pair<Vec3, Vec3>> out;
    std::set<std::uint64_t> seen;
    for (const HullFace& f : s.hull_faces) {
      for (int e = 0; e < 3; ++e) {
        const std::uint32_t u = f.vertices[e];
        const std::uint32_t v = f.vertices[(e + 1) % 3];
        const std::uint64_t key =
            (static_cast<std::uint64_t>(std::min(u, v)) << 32) | std::max(u, v);
        if (!seen.count(key)) {
          seen.insert(key);
          out.push_back({vs[u], vs[v]});
        }
      }
    }
    return out;
  };
  const std::vector<Vec3> va = verts(shape_a, pa, qa);
  const std::vector<Vec3> vb = verts(shape_b, pb, qb);
  const auto ea = edges(shape_a, va);
  const auto eb = edges(shape_b, vb);
  double best = std::numeric_limits<double>::max();
  for (const Vec3& p : va) {
    for (const HullFace& f : shape_b.hull_faces) {
      best = std::min(best, point_triangle_distance(p, vb[f.vertices[0]],
                                                    vb[f.vertices[1]],
                                                    vb[f.vertices[2]]));
    }
  }
  for (const Vec3& p : vb) {
    for (const HullFace& f : shape_a.hull_faces) {
      best = std::min(best, point_triangle_distance(p, va[f.vertices[0]],
                                                    va[f.vertices[1]],
                                                    va[f.vertices[2]]));
    }
  }
  for (const auto& x : ea) {
    for (const auto& y : eb) {
      best = std::min(best, segment_segment_distance(x.first, x.second, y.first,
                                                     y.second));
    }
  }
  return best;
}

// Analytic sphere-to-triangle separation reference (double
// precision, closest point by region tests written independently
// of the production code path).
double sphere_triangle_reference(Vec3 center, double radius, Vec3 a, Vec3 b, Vec3 c,
                                 Vec3* closest_out) {
  const Vec3 ab = b - a, ac = c - a, ap = center - a;
  const double d1 = ab.dot(ap), d2 = ac.dot(ap);
  Vec3 closest;
  if (d1 <= 0 && d2 <= 0) {
    closest = a;
  } else {
    const Vec3 bp = center - b;
    const double d3 = ab.dot(bp), d4 = ac.dot(bp);
    if (d3 >= 0 && d4 <= d3) {
      closest = b;
    } else {
      const double vc = d1 * d4 - d3 * d2;
      if (vc <= 0 && d1 >= 0 && d3 <= 0) {
        const double v = d1 / (d1 - d3);
        closest = a + ab * static_cast<float>(v);
      } else {
        const Vec3 cp = center - c;
        const double d5 = ab.dot(cp), d6 = ac.dot(cp);
        if (d6 >= 0 && d5 <= d6) {
          closest = c;
        } else {
          const double vb = d5 * d2 - d1 * d6;
          if (vb <= 0 && d2 >= 0 && d6 <= 0) {
            const double w = d2 / (d2 - d6);
            closest = a + ac * static_cast<float>(w);
          } else {
            const double va = d3 * d6 - d5 * d4;
            if (va <= 0 && (d4 - d3) >= 0 && (d5 - d6) >= 0) {
              const double w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
              closest = b + (c - b) * static_cast<float>(w);
            } else {
              const double denom = 1.0 / (va + vb + vc);
              const double v = vb * denom, w = vc * denom;
              closest = a + ab * static_cast<float>(v) + ac * static_cast<float>(w);
            }
          }
        }
      }
    }
  }
  if (closest_out) *closest_out = closest;
  return (center - closest).length() - radius;
}


// Hull feature encoding (design s.5 Phase B): vertex v -> v,
// edge e -> V + e, face f -> V + E + f (E = unique face edges).
std::uint32_t hull_face_feature_base(const CookedShape& hull) {
  std::set<std::uint64_t> edges;
  for (const HullFace& face : hull.hull_faces) {
    for (int e = 0; e < 3; ++e) {
      const std::uint32_t a = face.vertices[e];
      const std::uint32_t b = face.vertices[(e + 1) % 3];
      edges.insert((static_cast<std::uint64_t>(std::min(a, b)) << 32) |
                   std::max(a, b));
    }
  }
  return static_cast<std::uint32_t>(hull.hull_vertices.size() + edges.size());
}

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

}  // namespace

TEST_CASE("convex config fields validated", "[narrowphase]") {
  REQUIRE(validate_narrowphase_config(kCfg).ok());
  NarrowphaseConfig bad = kCfg;
  bad.gjk_max_iterations = 0;
  REQUIRE(!validate_narrowphase_config(bad).ok());
  bad = kCfg;
  bad.epa_max_iterations = 0;
  REQUIRE(!validate_narrowphase_config(bad).ok());
  bad = kCfg;
  bad.shapecast_epsilon_m = 0.0;
  REQUIRE(!validate_narrowphase_config(bad).ok());
  bad = kCfg;
  bad.max_triangle_pairs = 0;
  REQUIRE(!validate_narrowphase_config(bad).ok());
  bad = kCfg;
  bad.face_coplanar_epsilon = std::numeric_limits<double>::quiet_NaN();
  REQUIRE(!validate_narrowphase_config(bad).ok());
}

TEST_CASE("hull-hull face contact covers patch", "[narrowphase]") {
  auto cube = cook(hull_cube_desc(0.5f));
  // Two unit cubes face to face, centers 0.9 apart: depth 0.1.
  auto hit = collide_pair(inst(cube, Vec3{0, 0, 0}), inst(cube, Vec3{0.9f, 0, 0}),
                          kCfg);
  REQUIRE(hit.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(hit.separation, -0.1, 1e-4));
  REQUIRE(approx_vec(hit.normal, Vec3{1, 0, 0}, 1e-4));
  REQUIRE(hit.points.size() >= 4);
  // Points spread over the 1x1 face patch (not clustered).
  float min_y = 1e9f, max_y = -1e9f, min_z = 1e9f, max_z = -1e9f;
  for (const LocalContactPoint& p : hit.points) {
    REQUIRE(approx(p.position.x, 0.45, 0.06));
    min_y = std::min(min_y, p.position.y);
    max_y = std::max(max_y, p.position.y);
    min_z = std::min(min_z, p.position.z);
    max_z = std::max(max_z, p.position.z);
  }
  REQUIRE(max_y - min_y > 0.5f);
  REQUIRE(max_z - min_z > 0.5f);
  // Tangent and separated states.
  auto tangent = collide_pair(inst(cube, Vec3{0, 0, 0}), inst(cube, Vec3{1.0f, 0, 0}),
                              kCfg);
  REQUIRE(tangent.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(tangent.separation, 0.0, 1e-4));
  REQUIRE(tangent.points.size() >= 4);
  auto far = collide_pair(inst(cube, Vec3{0, 0, 0}), inst(cube, Vec3{1.5f, 0, 0}),
                          kCfg);
  REQUIRE(far.outcome == NarrowphaseOutcome::NoContact);
  REQUIRE(approx(far.separation, 0.5, 1e-4));
  // Vertex-face: octahedron apex into cube face.
  auto octa = cook(hull_octa_desc());
  auto vf = collide_pair(inst(cube, Vec3{0, 0, 0}), inst(octa, Vec3{1.2f, 0, 0}), kCfg);
  REQUIRE(vf.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(vf.separation, -0.3, 1e-3));
  REQUIRE(approx_vec(vf.normal, Vec3{1, 0, 0}, 1e-3));
  // Feature identity: clipping provenance gives corner points
  // vertex features; interior points carry the reference face.
  bool saw_face_a = false;
  for (const LocalContactPoint& p : hit.points) {
    if (feature_id_a(p.feature_id) >= hull_face_feature_base(*cube)) saw_face_a = true;
  }
  REQUIRE(saw_face_a);
}

TEST_CASE("hull-hull matches SAT reference on random poses", "[narrowphase]") {
  auto cube = cook(hull_cube_desc(0.5f));
  auto tetra = cook(hull_tetra_desc());
  auto octa = cook(hull_octa_desc());
  const std::vector<std::shared_ptr<const CookedShape>> shapes = {cube, tetra, octa};
  std::mt19937 rng(4242);
  std::uniform_real_distribution<float> pos_dist(-1.6f, 1.6f);
  std::uniform_real_distribution<float> axis_dist(-1.0f, 1.0f);
  std::uniform_real_distribution<float> ang_dist(0.0f, static_cast<float>(kPi));
  int contacts = 0, separated = 0;
  for (int i = 0; i < 240; ++i) {
    const auto& shape_a = shapes[i % 3];
    const auto& shape_b = shapes[(i / 3) % 3];
    const Vec3 pa{pos_dist(rng) * 0.3f, pos_dist(rng) * 0.3f, pos_dist(rng) * 0.3f};
    const Vec3 pb{pos_dist(rng), pos_dist(rng), pos_dist(rng)};
    const Quat qa = axis_angle(Vec3{axis_dist(rng), axis_dist(rng), axis_dist(rng)},
                               ang_dist(rng));
    const Quat qb = axis_angle(Vec3{axis_dist(rng), axis_dist(rng), axis_dist(rng)},
                               ang_dist(rng));
    auto result = collide_pair(inst(shape_a, pa, qa), inst(shape_b, pb, qb), kCfg);
    REQUIRE(result.outcome != NarrowphaseOutcome::NarrowphaseFailed);
    REQUIRE(result.outcome != NarrowphaseOutcome::ContactGenerationFailed);
    const SatReference ref = sat_reference(hull_polytope(*shape_a, pa, qa),
                                           hull_polytope(*shape_b, pb, qb));
    // SAT is exact for penetration depth; separated distance
    // uses the feature-enumeration reference (SAT max-gap is
    // only a lower bound on Euclidean distance).
    const double ref_sep =
        ref.separated
            ? polytope_distance_reference(*shape_a, pa, qa, *shape_b, pb, qb)
            : ref.separation;
    INFO("case " << i << " ref_sep=" << ref_sep
                 << " got=" << result.separation);
    REQUIRE(approx(result.separation, ref_sep, 3e-3));
    if (ref.separated && ref.separation > 0.01) {
      REQUIRE(result.outcome == NarrowphaseOutcome::NoContact);
      ++separated;
    } else if (ref.separation < -0.005) {
      REQUIRE(result.outcome == NarrowphaseOutcome::Contact);
      REQUIRE(angle_between(result.normal, ref.normal) < 0.15);
      REQUIRE(!result.points.empty());
      for (const LocalContactPoint& p : result.points) {
        REQUIRE(p.penetration_depth > 0.0f);
        REQUIRE(approx(p.separation, -p.penetration_depth, 1e-4));
      }
      ++contacts;
    }
  }
  REQUIRE(contacts > 30);
  REQUIRE(separated > 30);
}

TEST_CASE("hull-box hull-capsule and capsule-box EPA recheck", "[narrowphase]") {
  auto cube_hull = cook(hull_cube_desc(0.5f));
  auto box = cook(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  // Hull cube vs box cube face to face: same geometry as hull-hull.
  auto hb = collide_pair(inst(cube_hull, Vec3{0, 0, 0}), inst(box, Vec3{0.9f, 0, 0}),
                         kCfg);
  REQUIRE(hb.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(hb.separation, -0.1, 1e-4));
  REQUIRE(hb.points.size() >= 4);
  // Reference side (hull +X face, alignment tie -> A) carries
  // the face feature on clipped points; the GJK/EPA witness
  // point carries its own witness feature.
  int face_feature_points = 0;
  for (const LocalContactPoint& p : hb.points) {
    if (feature_id_a(p.feature_id) >= hull_face_feature_base(*cube_hull))
      ++face_feature_points;
  }
  // 3 of 4 corners keep the face feature; the fourth coincides
  // with the EPA witness and carries its vertex feature.
  REQUIRE(face_feature_points >= 3);
  // Capsule (r=0.25, half_height=0.5) lying against hull face:
  // side contact, two points (segment parallel to face).
  auto capsule = cook(capsule_desc(0.25f, 0.5f));
  auto ch = collide_pair(inst(capsule, Vec3{0.7f, 0, 0}), inst(cube_hull, Vec3{0, 0, 0}),
                         kCfg);
  REQUIRE(ch.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(ch.separation, -0.05, 1e-3));
  REQUIRE(approx_vec(ch.normal, Vec3{-1, 0, 0}, 1e-3));  // capsule -> hull
  REQUIRE(ch.points.size() >= 2);
  // Capsule cap into hull face: axis along X, near cap sphere
  // center at 1.2 - 0.5 = 0.7, surface reaches 0.45 -> depth .05.
  auto cap = collide_pair(inst(capsule, Vec3{1.2f, 0, 0},
                               axis_angle(Vec3{0, 0, 1}, kPi / 2)),
                          inst(cube_hull, Vec3{0, 0, 0}), kCfg);
  REQUIRE(cap.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(cap.separation, -0.05, 2e-3));
  // Capsule-box recheck: production collide_pair (Phase A SAT
  // path) vs the unified GJK/EPA separation must agree across
  // random poses including deep penetration.
  std::mt19937 rng(777);
  std::uniform_real_distribution<float> pos_dist(-1.2f, 1.2f);
  std::uniform_real_distribution<float> axis_dist(-1.0f, 1.0f);
  std::uniform_real_distribution<float> ang_dist(0.0f, static_cast<float>(kPi));
  int compared = 0;
  for (int i = 0; i < 200; ++i) {
    const Vec3 pc{pos_dist(rng), pos_dist(rng), pos_dist(rng)};
    const Quat qc = axis_angle(Vec3{axis_dist(rng), axis_dist(rng), axis_dist(rng)},
                               ang_dist(rng));
    auto result = collide_pair(inst(capsule, pc, qc), inst(box, Vec3{0, 0, 0}), kCfg);
    auto epa = detail::convex_signed_separation(inst(capsule, pc, qc),
                                                 inst(box, Vec3{0, 0, 0}), kCfg);
    REQUIRE(epa.ok());
    INFO("case " << i << " sat=" << result.separation
                 << " epa=" << epa.value().separation);
    REQUIRE(approx(result.separation, epa.value().separation, 5e-3));
    if (epa.value().separation < -0.01f) {
      REQUIRE(angle_between(result.normal, epa.value().normal) < 0.2);
    }
    ++compared;
  }
  REQUIRE(compared == 200);
}

TEST_CASE("hull-plane and sphere-hull analytic", "[narrowphase]") {
  auto cube = cook(hull_cube_desc(0.5f));
  auto plane = cook(plane_desc(Vec3{0, 1, 0}, 0.0f));
  // Cube resting sunk 0.05 into the plane: face points, depth .05.
  auto rest = collide_pair(inst(cube, Vec3{0, 0.45f, 0}), inst(plane, Vec3{0, 0, 0}),
                           kCfg);
  REQUIRE(rest.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(rest.separation, -0.05, 1e-4));
  REQUIRE(approx_vec(rest.normal, Vec3{0, -1, 0}, 1e-4));  // hull -> plane
  REQUIRE(rest.points.size() >= 4);
  // Rotated cube on an edge: two lowest vertices, two points.
  const Quat tilt = axis_angle(Vec3{1, 0, 0}, kPi / 4);
  auto vertex = collide_pair(inst(cube, Vec3{0, 0.6f, 0}, tilt),
                             inst(plane, Vec3{0, 0, 0}), kCfg);
  REQUIRE(vertex.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(vertex.points.size() == 2);
  REQUIRE(approx(vertex.separation, -(0.5 * std::sqrt(2.0) - 0.6), 2e-3));
  // Sphere vs hull: outside near face, inside, on vertex.
  auto sphere = cook(sphere_desc(0.3f));
  auto outside = collide_pair(inst(sphere, Vec3{0.75f, 0, 0}),
                              inst(cube, Vec3{0, 0, 0}), kCfg);
  REQUIRE(outside.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(outside.separation, -0.05, 1e-4));
  REQUIRE(approx_vec(outside.normal, Vec3{-1, 0, 0}, 1e-4));
  auto inside = collide_pair(inst(sphere, Vec3{0.1f, 0, 0}), inst(cube, Vec3{0, 0, 0}),
                             kCfg);
  REQUIRE(inside.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(inside.separation, -(0.4 + 0.3), 1e-4));
  REQUIRE(approx_vec(inside.normal, Vec3{-1, 0, 0}, 1e-4));
  auto vertex_hit = collide_pair(inst(sphere, Vec3{0.65f, 0.65f, 0.65f}),
                                 inst(cube, Vec3{0, 0, 0}), kCfg);
  REQUIRE(vertex_hit.outcome == NarrowphaseOutcome::Contact);
  const double expected = std::sqrt(3.0 * 0.0225) - 0.3;
  REQUIRE(approx(vertex_hit.separation, expected, 1e-4));
  const double inv = 1.0 / std::sqrt(3.0);
  REQUIRE(approx_vec(vertex_hit.normal, Vec3{static_cast<float>(-inv),
                                             static_cast<float>(-inv),
                                             static_cast<float>(-inv)},
                     1e-3));
}

TEST_CASE("mesh pairs against triangle references", "[narrowphase]") {
  auto tri = cook(tri_mesh_desc());
  auto sphere = cook(sphere_desc(0.25f));
  // Sphere above triangle face.
  auto face = collide_pair(inst(sphere, Vec3{0, 0.2f, 0}), inst(tri, Vec3{0, 0, 0}),
                           kCfg);
  REQUIRE(face.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(face.separation, -0.05, 1e-4));
  REQUIRE(approx_vec(face.normal, Vec3{0, -1, 0}, 1e-3));
  REQUIRE(feature_id_b(face.points[0].feature_id) == 0);  // tri 0 face
  // Sphere behind the surface (below): signed semantics push it
  // back out the front side: separation = -(0.2 + 0.25).
  auto behind = collide_pair(inst(sphere, Vec3{0, -0.2f, 0}), inst(tri, Vec3{0, 0, 0}),
                             kCfg);
  REQUIRE(behind.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(behind.separation, -0.45, 1e-4));
  REQUIRE(approx_vec(behind.normal, Vec3{0, -1, 0}, 1e-3));
  // Sphere near triangle edge vs independent reference.
  const Vec3 center{0.8f, 0.1f, -1.2f};
  auto edge = collide_pair(inst(sphere, center), inst(tri, Vec3{0, 0, 0}), kCfg);
  const double ref = sphere_triangle_reference(
      center, 0.25, Vec3{-1, 0, -1}, Vec3{1, 0, -1}, Vec3{0, 0, 1}, nullptr);
  REQUIRE(edge.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(edge.separation, ref, 2e-3));
  // Box resting on ground mesh: 4 corner points, depth 0.05.
  auto ground = cook(ground_mesh_desc());
  auto box = cook(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  auto resting = collide_pair(inst(box, Vec3{0, 0.45f, 0}), inst(ground, Vec3{0, 0, 0}),
                              kCfg);
  REQUIRE(resting.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(resting.separation, -0.05, 1e-3));
  REQUIRE(approx_vec(resting.normal, Vec3{0, -1, 0}, 1e-3));
  REQUIRE(resting.points.size() >= 4);
  // Capsule lying on ground mesh: two side points.
  auto capsule = cook(capsule_desc(0.25f, 0.5f));
  auto lying = collide_pair(
      inst(capsule, Vec3{0, 0.2f, 0}, axis_angle(Vec3{0, 0, 1}, kPi / 2)),
      inst(ground, Vec3{0, 0, 0}), kCfg);
  REQUIRE(lying.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(lying.separation, -0.05, 1e-3));
  REQUIRE(lying.points.size() >= 2);
  // Hull on ground mesh.
  auto cube = cook(hull_cube_desc(0.5f));
  auto hull_rest = collide_pair(inst(cube, Vec3{0, 0.45f, 0}),
                                inst(ground, Vec3{0, 0, 0}), kCfg);
  REQUIRE(hull_rest.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(hull_rest.separation, -0.05, 1e-3));
  REQUIRE(hull_rest.points.size() >= 4);
  // Mesh vs plane: ground mesh sunk below plane y=0.1.
  auto plane = cook(plane_desc(Vec3{0, 1, 0}, 0.1f));
  auto mesh_plane = collide_pair(inst(ground, Vec3{0, 0, 0}), inst(plane, Vec3{0, 0, 0}),
                                 kCfg);
  REQUIRE(mesh_plane.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(mesh_plane.separation, -0.1, 1e-3));
  REQUIRE(approx_vec(mesh_plane.normal, Vec3{0, -1, 0}, 1e-3));
  // Mesh vs mesh: vertical wall mesh crossing the ground mesh.
  ShapeDesc wall_desc;
  wall_desc.kind = ShapeKind::TriangleMesh;
  wall_desc.vertices = {Vec3{-1, -0.5f, 0}, Vec3{1, -0.5f, 0}, Vec3{1, 0.5f, 0},
                        Vec3{-1, 0.5f, 0}};
  wall_desc.triangles = {std::array<std::uint32_t, 3>{0, 1, 2},
                         std::array<std::uint32_t, 3>{0, 2, 3}};
  auto wall = cook(wall_desc);
  auto mesh_mesh = collide_pair(inst(wall, Vec3{0, 0, 0}), inst(ground, Vec3{0, 0, 0}),
                                kCfg);
  REQUIRE(mesh_mesh.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(mesh_mesh.separation < 0.0f);
  REQUIRE(!mesh_mesh.points.empty());
  // Separated meshes report NoContact with positive separation.
  auto apart = collide_pair(inst(wall, Vec3{0, 3, 0}), inst(ground, Vec3{0, 0, 0}),
                            kCfg);
  REQUIRE(apart.outcome == NarrowphaseOutcome::NoContact);
  REQUIRE(approx(apart.separation, 2.5, 0.05));
  // Degenerate (zero-area) triangles are rejected at cook (002);
  // a hand-built shape carrying one still gets the segment
  // fallback instead of a crash or a silent miss.
  ShapeDesc degen_desc;
  degen_desc.kind = ShapeKind::TriangleMesh;
  degen_desc.vertices = {Vec3{-1, 0, 0}, Vec3{1, 0, 0}, Vec3{0, 0, 0}};
  degen_desc.triangles = {std::array<std::uint32_t, 3>{0, 1, 2}};
  REQUIRE(!cook_shape(degen_desc).ok());
  CookedShape degen;
  degen.kind = ShapeKind::TriangleMesh;
  degen.mesh_vertices = degen_desc.vertices;
  degen.mesh_triangles = degen_desc.triangles;
  ShapeInstance degen_inst;
  degen_inst.shape = &degen;
  auto degen_hit = collide_pair(inst(sphere, Vec3{0, 0.2f, 0}), degen_inst, kCfg);
  REQUIRE(degen_hit.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(degen_hit.separation, -0.05, 2e-3));
  // Regression: box corner exactly on a large ground quad's
  // diagonal (40 m triangles). GJK witness reconstruction must
  // not lose the normal to float cancellation at this scale.
  ShapeDesc big_ground_desc;
  big_ground_desc.kind = ShapeKind::TriangleMesh;
  big_ground_desc.vertices = {Vec3{-20, 0, -20}, Vec3{20, 0, -20}, Vec3{20, 0, 20},
                              Vec3{-20, 0, 20}};
  big_ground_desc.triangles = {std::array<std::uint32_t, 3>{0, 2, 1},
                               std::array<std::uint32_t, 3>{0, 3, 2}};
  auto big_ground = cook(big_ground_desc);
  auto diag = collide_pair(inst(big_ground, Vec3{0, 0, 0}),
                           inst(box, Vec3{-1.5f, 0.5f, -0.5f}), kCfg);
  REQUIRE(diag.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(diag.separation, 0.0, 1e-3));
  REQUIRE(approx_vec(diag.normal, Vec3{0, 1, 0}, 1e-3));  // mesh -> box
  // Triangle-pair budget exceeded: named CapacityExceeded.
  NarrowphaseConfig tiny = kCfg;
  tiny.max_triangle_pairs = 1;
  auto capped = collide_pair(inst(wall, Vec3{0, 0, 0}), inst(ground, Vec3{0, 0, 0}),
                             tiny);
  REQUIRE(capped.outcome == NarrowphaseOutcome::CapacityExceeded);
}

TEST_CASE("heightfield pairs and cross-cell continuity", "[narrowphase]") {
  // Flat 5x5 grid, cell 1 m, heights 0: surface y=0 over [0,4]^2.
  auto flat = cook(heightfield_desc(5, 5, 1.0f, std::vector<float>(25, 0.0f)));
  auto sphere = cook(sphere_desc(0.3f));
  auto hit = collide_pair(inst(sphere, Vec3{2, 0.25f, 2}), inst(flat, Vec3{0, 0, 0}),
                          kCfg);
  REQUIRE(hit.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(hit.separation, -0.05, 1e-4));
  REQUIRE(approx_vec(hit.normal, Vec3{0, -1, 0}, 1e-3));
  // Rolling across cell boundaries: separation is continuous.
  float previous = 0.0f;
  for (int i = 0; i <= 40; ++i) {
    const float x = 0.2f + 0.09f * static_cast<float>(i);
    auto step = collide_pair(inst(sphere, Vec3{x, 0.29f, 2.0f}),
                             inst(flat, Vec3{0, 0, 0}), kCfg);
    REQUIRE(step.outcome == NarrowphaseOutcome::Contact);
    REQUIRE(approx(step.separation, -0.01, 1e-3));
    if (i > 0) REQUIRE(std::abs(step.separation - previous) < 2e-3f);
    previous = step.separation;
  }
  // Sloped field: height = x (ramp along X). Sphere separation
  // follows the ramp plane distance.
  std::vector<float> ramp_heights(25);
  for (int z = 0; z < 5; ++z)
    for (int x = 0; x < 5; ++x) ramp_heights[z * 5 + x] = static_cast<float>(x);
  auto ramp = cook(heightfield_desc(5, 5, 1.0f, ramp_heights));
  // Sphere center 0.29 above the ramp surface along its normal.
  const Vec3 ramp_normal = Vec3{-1, 1, 0}.normalized();
  const Vec3 surface_point{2.0f, 2.0f, 2.0f};
  const Vec3 center = surface_point + ramp_normal * 0.29f;
  auto ramp_hit = collide_pair(inst(sphere, center), inst(ramp, Vec3{0, 0, 0}), kCfg);
  REQUIRE(ramp_hit.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(ramp_hit.separation, -0.01, 3e-3));
  REQUIRE(angle_between(ramp_hit.normal, -ramp_normal) < 0.05);
  // Box on flat field: 4 points.
  auto box = cook(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  auto box_hit = collide_pair(inst(box, Vec3{2, 0.45f, 2}), inst(flat, Vec3{0, 0, 0}),
                              kCfg);
  REQUIRE(box_hit.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(box_hit.points.size() >= 4);
  // Capsule on flat field.
  auto capsule = cook(capsule_desc(0.25f, 0.5f));
  auto cap_hit = collide_pair(
      inst(capsule, Vec3{2, 0.2f, 2}, axis_angle(Vec3{0, 0, 1}, kPi / 2)),
      inst(flat, Vec3{0, 0, 0}), kCfg);
  REQUIRE(cap_hit.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(cap_hit.points.size() >= 2);
  // Heightfield vs plane: field sunk 0.2 below plane y=0.2.
  auto plane = cook(plane_desc(Vec3{0, 1, 0}, 0.2f));
  auto hf_plane = collide_pair(inst(flat, Vec3{0, 0, 0}), inst(plane, Vec3{0, 0, 0}),
                               kCfg);
  REQUIRE(hf_plane.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(hf_plane.separation, -0.2, 1e-3));
  // Heightfield vs heightfield: surface-surface contact means
  // the surfaces cross. The ramp (height = x) crosses the flat
  // field raised to y=2 at x=2.
  auto hf_hf = collide_pair(inst(ramp, Vec3{0, 0, 0}), inst(flat, Vec3{0, 2.3f, 0}),
                            kCfg);
  REQUIRE(hf_hf.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(hf_hf.separation < 0.0f);
  REQUIRE(!hf_hf.points.empty());
  // Parallel offset surfaces never cross: separated by the gap.
  auto hf_apart = collide_pair(inst(flat, Vec3{0, 0, 0}), inst(flat, Vec3{0, 0.5f, 0}),
                               kCfg);
  REQUIRE(hf_apart.outcome == NarrowphaseOutcome::NoContact);
  REQUIRE(approx(hf_apart.separation, 0.5, 0.05));
}

TEST_CASE("compound decomposition and sub-shape identity", "[narrowphase]") {
  // Compound: sphere child at (-0.6,0,0), box child at (0.6,0,0).
  ShapeDesc compound_desc;
  compound_desc.kind = ShapeKind::Compound;
  CompoundChildDesc child_a;
  child_a.shape = std::make_shared<ShapeDesc>(sphere_desc(0.3f));
  child_a.position = Vec3{-0.6f, 0, 0};
  CompoundChildDesc child_b;
  child_b.shape = std::make_shared<ShapeDesc>(box_desc(Vec3{0.3f, 0.3f, 0.3f}));
  child_b.position = Vec3{0.6f, 0, 0};
  compound_desc.children = {child_a, child_b};
  auto compound = cook(compound_desc);
  auto plane = cook(plane_desc(Vec3{0, 1, 0}, 0.0f));
  // Resting at y=0.28: sphere child depth 0.02, box child depth 0.02.
  auto rest = collide_pair(inst(compound, Vec3{0, 0.28f, 0}), inst(plane, Vec3{0, 0, 0}),
                           kCfg);
  REQUIRE(rest.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(approx(rest.separation, -0.02, 2e-3));
  std::set<std::uint32_t> subs;
  for (const LocalContactPoint& p : rest.points) subs.insert(p.sub_shape_a);
  REQUIRE(subs.count(1) == 1);  // sphere child (index 0 -> sub_shape 1)
  REQUIRE(subs.count(2) == 1);  // box child (index 1 -> sub_shape 2)
  // Compound vs compound: mirrored compounds facing each other.
  auto cc = collide_pair(inst(compound, Vec3{0, 0, 0}),
                         inst(compound, Vec3{1.5f, 0, 0}), kCfg);
  REQUIRE(cc.outcome == NarrowphaseOutcome::Contact);
  REQUIRE(cc.separation < 0.0f);
  bool saw_both_sides = false;
  for (const LocalContactPoint& p : cc.points) {
    REQUIRE(p.sub_shape_a >= 1);
    REQUIRE(p.sub_shape_b >= 1);
    if (p.sub_shape_a == 2 && p.sub_shape_b == 1) saw_both_sides = true;
  }
  REQUIRE(saw_both_sides);  // box child of A vs sphere child of B
  // Compound vs mesh ground.
  auto ground = cook(ground_mesh_desc());
  auto cm = collide_pair(inst(compound, Vec3{0, 0.28f, 0}), inst(ground, Vec3{0, 0, 0}),
                         kCfg);
  REQUIRE(cm.outcome == NarrowphaseOutcome::Contact);
  // Nested compound (hand-built, bypassing cook rejection):
  // InvalidInput, never a fabricated manifold.
  CookedShape nested;
  nested.kind = ShapeKind::Compound;
  CookedCompoundChild inner_child;
  inner_child.shape = compound;
  nested.children.push_back(inner_child);
  ShapeInstance nested_inst;
  nested_inst.shape = &nested;
  auto nested_result = collide_pair(nested_inst, inst(plane, Vec3{0, 0, 0}), kCfg);
  REQUIRE(nested_result.outcome == NarrowphaseOutcome::InvalidInput);
  REQUIRE(nested_result.points.empty());
  // Null child shape: InvalidInput.
  CookedShape null_child;
  null_child.kind = ShapeKind::Compound;
  null_child.children.push_back(CookedCompoundChild{});
  ShapeInstance null_inst;
  null_inst.shape = &null_child;
  auto null_result = collide_pair(null_inst, inst(plane, Vec3{0, 0, 0}), kCfg);
  REQUIRE(null_result.outcome == NarrowphaseOutcome::InvalidInput);
  // Empty compound: InvalidInput.
  CookedShape empty;
  empty.kind = ShapeKind::Compound;
  ShapeInstance empty_inst;
  empty_inst.shape = &empty;
  auto empty_result = collide_pair(empty_inst, inst(plane, Vec3{0, 0, 0}), kCfg);
  REQUIRE(empty_result.outcome == NarrowphaseOutcome::InvalidInput);
}

TEST_CASE("exact raycast hull mesh heightfield compound", "[narrowphase]") {
  auto cube = cook(hull_cube_desc(0.5f));
  // Hull entry from -X.
  auto hit = raycast_shape(inst(cube, Vec3{0, 0, 0}), Vec3{-5, 0.1f, 0.2f},
                           Vec3{1, 0, 0}, 100.0f);
  REQUIRE(hit.ok());
  REQUIRE(hit.value().has_value());
  REQUIRE(approx(hit.value()->distance, 4.5, 1e-4));
  REQUIRE(approx_vec(hit.value()->normal, Vec3{-1, 0, 0}, 1e-4));
  REQUIRE(feature_id_b(hit.value()->feature_id) >= hull_face_feature_base(*cube));
  // Started inside: exit hit.
  auto inside = raycast_shape(inst(cube, Vec3{0, 0, 0}), Vec3{0, 0, 0}, Vec3{1, 0, 0},
                              100.0f);
  REQUIRE(inside.ok());
  REQUIRE(inside.value().has_value());
  REQUIRE(inside.value()->started_inside);
  REQUIRE(approx(inside.value()->distance, 0.5, 1e-4));
  REQUIRE(approx_vec(inside.value()->normal, Vec3{1, 0, 0}, 1e-4));
  // Mesh: nearest triangle, backface ignored.
  auto ground = cook(ground_mesh_desc());
  auto down = raycast_shape(inst(ground, Vec3{0, 0, 0}), Vec3{1, 5, 2}, Vec3{0, -1, 0},
                            100.0f);
  REQUIRE(down.ok());
  REQUIRE(down.value().has_value());
  REQUIRE(approx(down.value()->distance, 5.0, 1e-4));
  REQUIRE(approx_vec(down.value()->normal, Vec3{0, 1, 0}, 1e-4));
  REQUIRE(feature_id_b(down.value()->feature_id) % 7 == 0);  // face sub-feature
  auto up = raycast_shape(inst(ground, Vec3{0, 0, 0}), Vec3{1, -5, 1}, Vec3{0, 1, 0},
                          100.0f);
  REQUIRE(up.ok());
  REQUIRE(!up.value().has_value());  // backface
  // Heightfield: vertical ray on ramp (height = x).
  std::vector<float> ramp_heights(25);
  for (int z = 0; z < 5; ++z)
    for (int x = 0; x < 5; ++x) ramp_heights[z * 5 + x] = static_cast<float>(x);
  auto ramp = cook(heightfield_desc(5, 5, 1.0f, ramp_heights));
  auto ramp_hit = raycast_shape(inst(ramp, Vec3{0, 0, 0}), Vec3{2.5f, 10, 2.5f},
                                Vec3{0, -1, 0}, 100.0f);
  REQUIRE(ramp_hit.ok());
  REQUIRE(ramp_hit.value().has_value());
  REQUIRE(approx(ramp_hit.value()->distance, 7.5, 1e-3));
  REQUIRE(angle_between(ramp_hit.value()->normal, Vec3{-1, 1, 0}) < 0.02);
  // Compound: ray hits the box child, sub-shape reported.
  ShapeDesc compound_desc;
  compound_desc.kind = ShapeKind::Compound;
  CompoundChildDesc child_a;
  child_a.shape = std::make_shared<ShapeDesc>(sphere_desc(0.3f));
  child_a.position = Vec3{-0.6f, 0, 0};
  CompoundChildDesc child_b;
  child_b.shape = std::make_shared<ShapeDesc>(box_desc(Vec3{0.3f, 0.3f, 0.3f}));
  child_b.position = Vec3{0.6f, 0, 0};
  compound_desc.children = {child_a, child_b};
  auto compound = cook(compound_desc);
  auto comp_hit = raycast_shape(inst(compound, Vec3{0, 0, 0}), Vec3{0.6f, 5, 0},
                                Vec3{0, -1, 0}, 100.0f);
  REQUIRE(comp_hit.ok());
  REQUIRE(comp_hit.value().has_value());
  REQUIRE(comp_hit.value()->sub_shape == 2);  // box child index 1
  REQUIRE(approx(comp_hit.value()->distance, 4.7, 1e-4));
}

TEST_CASE("exact overlap and shape cast pairs", "[narrowphase]") {
  auto cube = cook(hull_cube_desc(0.5f));
  auto box = cook(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  auto sphere = cook(sphere_desc(0.3f));
  // Overlap: separated hull-box reports positive separation.
  auto apart = overlap_pair(inst(cube, Vec3{0, 0, 0}), inst(box, Vec3{2, 0, 0}), kCfg);
  REQUIRE(apart.ok());
  REQUIRE(!apart.value().overlapping);
  REQUIRE(approx(apart.value().separation, 1.0, 1e-4));
  // Overlapping: negative separation, normal query -> body.
  auto over = overlap_pair(inst(cube, Vec3{0, 0, 0}), inst(box, Vec3{0.8f, 0, 0}), kCfg);
  REQUIRE(over.ok());
  REQUIRE(over.value().overlapping);
  REQUIRE(approx(over.value().separation, -0.2, 1e-4));
  REQUIRE(approx_vec(over.value().normal, Vec3{1, 0, 0}, 1e-4));
  // Overlap vs mesh: sphere above ground separated by 0.1.
  auto ground = cook(ground_mesh_desc());
  auto mesh_over = overlap_pair(inst(sphere, Vec3{0, 0.4f, 0}),
                                inst(ground, Vec3{0, 0, 0}), kCfg);
  REQUIRE(mesh_over.ok());
  REQUIRE(!mesh_over.value().overlapping);
  REQUIRE(approx(mesh_over.value().separation, 0.1, 1e-3));
  // Shape cast: sphere r=0.3 from x=-5 toward box at origin:
  // impact when center reaches x=-0.8 -> distance 4.2.
  auto cast = shapecast_pair(inst(sphere, Vec3{-5, 0, 0}), Vec3{1, 0, 0}, 100.0f,
                             inst(box, Vec3{0, 0, 0}), kCfg);
  REQUIRE(cast.ok());
  REQUIRE(cast.value().has_value());
  REQUIRE(approx(cast.value()->distance, 4.2, 2e-3));
  REQUIRE(approx_vec(cast.value()->normal, Vec3{-1, 0, 0}, 1e-3));
  REQUIRE(!cast.value()->started_overlapping);
  // Cast moving away: no hit.
  auto away = shapecast_pair(inst(sphere, Vec3{-5, 0, 0}), Vec3{-1, 0, 0}, 100.0f,
                             inst(box, Vec3{0, 0, 0}), kCfg);
  REQUIRE(away.ok());
  REQUIRE(!away.value().has_value());
  // Cast starting overlapped: distance 0, started_overlapping.
  auto started = shapecast_pair(inst(sphere, Vec3{0, 0, 0}), Vec3{1, 0, 0}, 100.0f,
                                inst(box, Vec3{0, 0, 0}), kCfg);
  REQUIRE(started.ok());
  REQUIRE(started.value().has_value());
  REQUIRE(started.value()->distance == 0.0f);
  REQUIRE(started.value()->started_overlapping);
  // Box cast down onto ground mesh: bottom face at y=0.5 from
  // center y=5 -> distance 4.5.
  auto drop = shapecast_pair(inst(box, Vec3{0, 5, 0}), Vec3{0, -1, 0}, 100.0f,
                             inst(ground, Vec3{0, 0, 0}), kCfg);
  REQUIRE(drop.ok());
  REQUIRE(drop.value().has_value());
  REQUIRE(approx(drop.value()->distance, 4.5, 2e-3));
  REQUIRE(approx_vec(drop.value()->normal, Vec3{0, 1, 0}, 1e-3));
  REQUIRE(feature_id_b(drop.value()->feature_id) % 7 == 0);
  // Capsule cast toward hull.
  auto capsule = cook(capsule_desc(0.25f, 0.5f));
  auto cap_cast = shapecast_pair(inst(capsule, Vec3{-5, 0, 0}), Vec3{1, 0, 0}, 100.0f,
                                 inst(cube, Vec3{0, 0, 0}), kCfg);
  REQUIRE(cap_cast.ok());
  REQUIRE(cap_cast.value().has_value());
  REQUIRE(approx(cap_cast.value()->distance, 4.25, 2e-3));
  // Hull cast shape supported.
  auto hull_cast = shapecast_pair(inst(cube, Vec3{-5, 0, 0}), Vec3{1, 0, 0}, 100.0f,
                                  inst(box, Vec3{0, 0, 0}), kCfg);
  REQUIRE(hull_cast.ok());
  REQUIRE(hull_cast.value().has_value());
  REQUIRE(approx(hull_cast.value()->distance, 4.0, 2e-3));
  // Surface cast shapes are named errors.
  auto bad_cast = shapecast_pair(inst(ground, Vec3{0, 5, 0}), Vec3{0, -1, 0}, 100.0f,
                                 inst(box, Vec3{0, 0, 0}), kCfg);
  REQUIRE(!bad_cast.ok());
  REQUIRE(bad_cast.error().code == ErrorCode::InvalidArgument);
  // Max distance cutoff.
  auto short_cast = shapecast_pair(inst(sphere, Vec3{-5, 0, 0}), Vec3{1, 0, 0}, 3.0f,
                                   inst(box, Vec3{0, 0, 0}), kCfg);
  REQUIRE(short_cast.ok());
  REQUIRE(!short_cast.value().has_value());
}

TEST_CASE("world overlap and shape cast exact queries", "[narrowphase]") {
  // Zero gravity + zero slop (WF-M5-005): exact query distances are
  // asserted at the registered poses; dynamics is covered by
  // [solver] tests.
  auto world = make_world(nullptr, 0, 0.0);
  SolverSettings frozen = world->solver_settings();
  frozen.contact_slop_m = 0.0f;
  REQUIRE(world->set_solver_settings(frozen).ok());
  auto plane = world->request_shape(plane_desc(Vec3{0, 1, 0}, 0.0f)).value();
  auto hull_handle = world->request_shape(hull_cube_desc(0.5f)).value();
  auto box_handle = world->request_shape(box_desc(Vec3{0.5f, 0.5f, 0.5f})).value();
  REQUIRE(world->register_body(world_body(1, BodyType::Static, w::WorldPosition{0, 0, 0},
                                          plane, Vec3{10, 1, 10}))
              .ok());
  REQUIRE(world->register_body(world_body(2, BodyType::Dynamic,
                                          w::WorldPosition{0, 0.5, 0}, hull_handle,
                                          Vec3{0.5f, 0.5f, 0.5f}))
              .ok());
  REQUIRE(world->register_body(world_body(3, BodyType::Dynamic,
                                          w::WorldPosition{3, 0.5, 0}, box_handle,
                                          Vec3{0.5f, 0.5f, 0.5f}))
              .ok());
  for (const w::ChunkCoord coord : {w::ChunkCoord{0, 0}, w::ChunkCoord{-1, 0},
                                     w::ChunkCoord{0, -1}, w::ChunkCoord{-1, -1}}) {
    activate_ready(*world, coord);
  }
  world->step_once();
  // Hull body rests on the plane: stage-3 manifold exists.
  REQUIRE(world->contact_manifolds()->size() >= 2);
  // Overlap query: box shape at the hull body's position overlaps
  // the hull body and the plane.
  OverlapExactQuery overlap;
  overlap.shape = box_handle;
  overlap.position = w::WorldPosition{0, 0.5, 0};
  auto overlap_result = world->overlap_exact(overlap);
  REQUIRE(overlap_result.ok());
  bool saw_hull = false, saw_plane = false;
  for (const OverlapHit& hit : overlap_result.value().hits) {
    if (hit.body.low == 2) saw_hull = true;
    if (hit.body.low == 1) saw_plane = true;
  }
  REQUIRE(saw_hull);
  REQUIRE(saw_plane);
  // Shape cast: sphere dropped from y=5 at x=3 hits the box body
  // top (y=1) at distance 5 - 1 - 0.3 = 3.7, then the plane.
  auto sphere_handle = world->request_shape(sphere_desc(0.3f)).value();
  ShapeCastQuery cast;
  cast.shape = sphere_handle;
  cast.position = w::WorldPosition{3, 5, 0};
  cast.direction = Vec3{0, -1, 0};
  auto cast_result = world->shapecast_exact(cast);
  REQUIRE(cast_result.ok());
  REQUIRE(cast_result.value().hits.size() == 2);
  REQUIRE(cast_result.value().hits[0].body.low == 3);
  REQUIRE(approx(cast_result.value().hits[0].distance, 3.7, 2e-3));
  REQUIRE(cast_result.value().hits[1].body.low == 1);
  REQUIRE(approx(cast_result.value().hits[1].distance, 4.7, 2e-3));
  // Invalid queries named.
  ShapeCastQuery bad;
  bad.shape = sphere_handle;
  bad.direction = Vec3{0, 0, 0};
  REQUIRE(world->shapecast_exact(bad).error().code == ErrorCode::InvalidArgument);
  OverlapExactQuery unready;
  unready.shape = sphere_handle;
  unready.position = w::WorldPosition{std::numeric_limits<double>::quiet_NaN(), 0, 0};
  REQUIRE(world->overlap_exact(unready).error().code == ErrorCode::InvalidArgument);
}

TEST_CASE("eight-scene matrix", "[narrowphase]") {
  // G5 matrix: 8 scenes x {penetrating, tangent, separated}.
  // Each state checks outcome, separation against the analytic
  // reference, normal direction, and point-set sanity.
  struct SceneResult {
    std::string scene;
    std::string state;
    double expected_sep = 0.0;
    double got_sep = 0.0;
    std::size_t points = 0;
    bool pass = false;
  };
  std::vector<SceneResult> matrix;
  auto record = [&](const char* scene, const char* state, double expected,
                    const PairCollisionResult& result, Vec3 expected_normal,
                    std::size_t min_points) {
    SceneResult row;
    row.scene = scene;
    row.state = state;
    row.expected_sep = expected;
    row.got_sep = result.separation;
    row.points = result.points.size();
    const bool outcome_ok =
        expected <= kCfg.contact_threshold_m
            ? result.outcome == NarrowphaseOutcome::Contact
            : result.outcome == NarrowphaseOutcome::NoContact;
    row.pass = outcome_ok && approx(result.separation, expected, 5e-3) &&
               (expected > kCfg.contact_threshold_m ||
                (angle_between(result.normal, expected_normal) < 0.05 &&
                 result.points.size() >= min_points));
    matrix.push_back(row);
  };
  auto sphere = cook(sphere_desc(0.5f));
  auto plane = cook(plane_desc(Vec3{0, 1, 0}, 0.0f));
  auto box = cook(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  auto capsule = cook(capsule_desc(0.25f, 0.5f));
  auto cube = cook(hull_cube_desc(0.5f));
  // S1 sphere-sphere (r=0.5+0.5).
  record("sphere-sphere", "penetrating", -0.2,
         collide_pair(inst(sphere, Vec3{0, 0, 0}), inst(sphere, Vec3{0.8f, 0, 0}),
                      kCfg),
         Vec3{1, 0, 0}, 1);
  record("sphere-sphere", "tangent", 0.0,
         collide_pair(inst(sphere, Vec3{0, 0, 0}), inst(sphere, Vec3{1.0f, 0, 0}),
                      kCfg),
         Vec3{1, 0, 0}, 1);
  record("sphere-sphere", "separated", 0.3,
         collide_pair(inst(sphere, Vec3{0, 0, 0}), inst(sphere, Vec3{1.3f, 0, 0}),
                      kCfg),
         Vec3{1, 0, 0}, 0);
  // S2 sphere-plane.
  record("sphere-plane", "penetrating", -0.1,
         collide_pair(inst(sphere, Vec3{0, 0.4f, 0}), inst(plane, Vec3{0, 0, 0}), kCfg),
         Vec3{0, -1, 0}, 1);
  record("sphere-plane", "tangent", 0.0,
         collide_pair(inst(sphere, Vec3{0, 0.5f, 0}), inst(plane, Vec3{0, 0, 0}), kCfg),
         Vec3{0, -1, 0}, 1);
  record("sphere-plane", "separated", 0.2,
         collide_pair(inst(sphere, Vec3{0, 0.7f, 0}), inst(plane, Vec3{0, 0, 0}), kCfg),
         Vec3{0, -1, 0}, 0);
  // S3 box-box face.
  record("box-box-face", "penetrating", -0.1,
         collide_pair(inst(box, Vec3{0, 0, 0}), inst(box, Vec3{0.9f, 0, 0}), kCfg),
         Vec3{1, 0, 0}, 4);
  record("box-box-face", "tangent", 0.0,
         collide_pair(inst(box, Vec3{0, 0, 0}), inst(box, Vec3{1.0f, 0, 0}), kCfg),
         Vec3{1, 0, 0}, 4);
  record("box-box-face", "separated", 0.2,
         collide_pair(inst(box, Vec3{0, 0, 0}), inst(box, Vec3{1.2f, 0, 0}), kCfg),
         Vec3{1, 0, 0}, 0);
  // S4 box-box edge-corner: B rotated 45 deg about Y, corner into
  // A's face; corner x-extent = 0.5*sqrt(2).
  const Quat rot45 = axis_angle(Vec3{0, 1, 0}, kPi / 4);
  const double corner = 0.5 * std::sqrt(2.0);
  record("box-box-edge", "penetrating", -(corner + 0.5 - 1.05),
         collide_pair(inst(box, Vec3{0, 0, 0}), inst(box, Vec3{1.05f, 0, 0}, rot45),
                      kCfg),
         Vec3{1, 0, 0}, 1);
  record("box-box-edge", "tangent", 0.0,
         collide_pair(inst(box, Vec3{0, 0, 0}),
                      inst(box, Vec3{static_cast<float>(corner + 0.5), 0, 0}, rot45),
                      kCfg),
         Vec3{1, 0, 0}, 1);
  record("box-box-edge", "separated", 0.3,
         collide_pair(inst(box, Vec3{0, 0, 0}),
                      inst(box, Vec3{static_cast<float>(corner + 0.8), 0, 0}, rot45),
                      kCfg),
         Vec3{1, 0, 0}, 0);
  // S5 capsule-plane (upright capsule, cap contact).
  record("capsule-plane", "penetrating", -0.05,
         collide_pair(inst(capsule, Vec3{0, 0.7f, 0}), inst(plane, Vec3{0, 0, 0}),
                      kCfg),
         Vec3{0, -1, 0}, 1);
  record("capsule-plane", "tangent", 0.0,
         collide_pair(inst(capsule, Vec3{0, 0.75f, 0}), inst(plane, Vec3{0, 0, 0}),
                      kCfg),
         Vec3{0, -1, 0}, 1);
  record("capsule-plane", "separated", 0.25,
         collide_pair(inst(capsule, Vec3{0, 1.0f, 0}), inst(plane, Vec3{0, 0, 0}),
                      kCfg),
         Vec3{0, -1, 0}, 0);
  // S6 capsule-capsule (parallel, side by side).
  record("capsule-capsule", "penetrating", -0.1,
         collide_pair(inst(capsule, Vec3{0, 0, 0}), inst(capsule, Vec3{0.4f, 0, 0}),
                      kCfg),
         Vec3{1, 0, 0}, 2);
  record("capsule-capsule", "tangent", 0.0,
         collide_pair(inst(capsule, Vec3{0, 0, 0}), inst(capsule, Vec3{0.5f, 0, 0}),
                      kCfg),
         Vec3{1, 0, 0}, 2);
  record("capsule-capsule", "separated", 0.2,
         collide_pair(inst(capsule, Vec3{0, 0, 0}), inst(capsule, Vec3{0.7f, 0, 0}),
                      kCfg),
         Vec3{1, 0, 0}, 0);
  // S7 hull-hull (cubes).
  record("hull-hull", "penetrating", -0.1,
         collide_pair(inst(cube, Vec3{0, 0, 0}), inst(cube, Vec3{0.9f, 0, 0}), kCfg),
         Vec3{1, 0, 0}, 4);
  record("hull-hull", "tangent", 0.0,
         collide_pair(inst(cube, Vec3{0, 0, 0}), inst(cube, Vec3{1.0f, 0, 0}), kCfg),
         Vec3{1, 0, 0}, 4);
  record("hull-hull", "separated", 0.25,
         collide_pair(inst(cube, Vec3{0, 0, 0}), inst(cube, Vec3{1.25f, 0, 0}), kCfg),
         Vec3{1, 0, 0}, 0);
  // S8 compound-compound (two sphere children each).
  ShapeDesc compound_desc;
  compound_desc.kind = ShapeKind::Compound;
  CompoundChildDesc c1;
  c1.shape = std::make_shared<ShapeDesc>(sphere_desc(0.3f));
  c1.position = Vec3{-0.4f, 0, 0};
  CompoundChildDesc c2;
  c2.shape = std::make_shared<ShapeDesc>(sphere_desc(0.3f));
  c2.position = Vec3{0.4f, 0, 0};
  compound_desc.children = {c1, c2};
  auto compound = cook(compound_desc);
  // Nearest children: A right sphere at +0.4, B left at d-0.4:
  // center distance d-0.8; radii sum 0.6.
  record("compound-compound", "penetrating", -0.1,
         collide_pair(inst(compound, Vec3{0, 0, 0}), inst(compound, Vec3{1.3f, 0, 0}),
                      kCfg),
         Vec3{1, 0, 0}, 1);
  record("compound-compound", "tangent", 0.0,
         collide_pair(inst(compound, Vec3{0, 0, 0}), inst(compound, Vec3{1.4f, 0, 0}),
                      kCfg),
         Vec3{1, 0, 0}, 1);
  record("compound-compound", "separated", 0.2,
         collide_pair(inst(compound, Vec3{0, 0, 0}), inst(compound, Vec3{1.6f, 0, 0}),
                      kCfg),
         Vec3{1, 0, 0}, 0);
  REQUIRE(matrix.size() == 24);
  for (const SceneResult& row : matrix) {
    INFO(row.scene << " " << row.state << " expected=" << row.expected_sep
                   << " got=" << row.got_sep << " points=" << row.points);
    REQUIRE(row.pass);
  }
}

TEST_CASE("convex failure semantics", "[narrowphase]") {
  auto cube = cook(hull_cube_desc(0.5f));
  auto sphere = cook(sphere_desc(0.5f));
  // GJK iteration cap: the result is either the correct answer
  // (legitimate early convergence) or a named NarrowphaseFailed
  // -- never a wrong NoContact/separation.
  NarrowphaseConfig tiny = kCfg;
  tiny.gjk_max_iterations = 1;
  auto full = collide_pair(inst(cube, Vec3{0, 0, 0}),
                           inst(cube, Vec3{2.0f, 1.3f, 0.7f}), kCfg);
  auto capped = collide_pair(inst(cube, Vec3{0, 0, 0}),
                             inst(cube, Vec3{2.0f, 1.3f, 0.7f}), tiny);
  if (capped.outcome == NarrowphaseOutcome::NarrowphaseFailed) {
    REQUIRE(capped.points.empty());
    REQUIRE(!capped.message.empty());
  } else {
    REQUIRE(capped.outcome == full.outcome);
    REQUIRE(approx(capped.separation, full.separation, 1e-4));
  }
  // A cap that cannot converge on a penetrating pair fails by
  // name (EPA needs the GJK simplex; 1 iteration cannot build a
  // containing tetrahedron for a diagonal overlap).
  auto capped_pen = collide_pair(inst(cube, Vec3{0, 0, 0}),
                                 inst(cube, Vec3{0.7f, 0.6f, 0.5f}), tiny);
  REQUIRE(capped_pen.outcome == NarrowphaseOutcome::NarrowphaseFailed);
  // Hand-built hull with a NaN vertex: named failure.
  CookedShape bad_hull = *cube;
  bad_hull.hull_vertices[0].x = std::numeric_limits<float>::quiet_NaN();
  ShapeInstance bad_inst;
  bad_inst.shape = &bad_hull;
  auto bad = collide_pair(bad_inst, inst(sphere, Vec3{0, 0, 0}), kCfg);
  REQUIRE(bad.outcome == NarrowphaseOutcome::NarrowphaseFailed);
  REQUIRE(bad.points.empty());
  // Mesh with out-of-range triangle index: named failure.
  CookedShape bad_mesh;
  bad_mesh.kind = ShapeKind::TriangleMesh;
  bad_mesh.mesh_vertices = {Vec3{0, 0, 0}, Vec3{1, 0, 0}, Vec3{0, 0, 1}};
  bad_mesh.mesh_triangles = {std::array<std::uint32_t, 3>{0, 1, 7}};
  ShapeInstance bad_mesh_inst;
  bad_mesh_inst.shape = &bad_mesh;
  auto bad_mesh_result = collide_pair(inst(sphere, Vec3{0, 0.4f, 0}), bad_mesh_inst,
                                      kCfg);
  REQUIRE(bad_mesh_result.outcome == NarrowphaseOutcome::NarrowphaseFailed);
  // Overlap query on a failed pair propagates the error.
  auto bad_overlap = overlap_pair(bad_inst, inst(sphere, Vec3{0, 0, 0}), kCfg);
  REQUIRE(!bad_overlap.ok());
  // Shapecast with zero direction: InvalidArgument.
  auto bad_dir = shapecast_pair(inst(sphere, Vec3{0, 0, 0}), Vec3{0, 0, 0}, 10.0f,
                                inst(cube, Vec3{0, 0, 0}), kCfg);
  REQUIRE(!bad_dir.ok());
  REQUIRE(bad_dir.error().code == ErrorCode::InvalidArgument);
}

TEST_CASE("convex worker determinism and stability", "[narrowphase]") {
  // Build a world with hull/compound bodies resting on a mesh
  // ground; manifolds must be identical across worker counts and
  // stable across repeated steps.
  auto build = [](JobSystem* jobs, std::uint32_t workers) {
    // Zero gravity (WF-M5-005): the scene must stay at its
    // registered poses so manifold identity is purely a
    // narrowphase determinism question. Bodies spawn 1 cm into
    // penetration with matching slop: exact-touch GJK/EPA is
    // degenerate, and the solver rests at slop depth.
    auto world = make_world(jobs, workers, 0.0);
    SolverSettings frozen = world->solver_settings();
    frozen.contact_slop_m = 0.01f;
    REQUIRE(world->set_solver_settings(frozen).ok());
    auto ground = world->request_shape(ground_mesh_desc()).value();
    auto hull = world->request_shape(hull_cube_desc(0.5f)).value();
    ShapeDesc compound_desc;
    compound_desc.kind = ShapeKind::Compound;
    CompoundChildDesc child;
    child.shape = std::make_shared<ShapeDesc>(box_desc(Vec3{0.3f, 0.3f, 0.3f}));
    child.position = Vec3{0, 0, 0};
    compound_desc.children = {child};
    auto compound = world->request_shape(compound_desc).value();
    // With a job system attached, cooking is asynchronous:
    // registration requires Ready shapes.
    REQUIRE(world->wait_shape_ready(ground, 30.0).value() == ShapeState::Ready);
    REQUIRE(world->wait_shape_ready(hull, 30.0).value() == ShapeState::Ready);
    REQUIRE(world->wait_shape_ready(compound, 30.0).value() == ShapeState::Ready);
    REQUIRE(world->register_body(world_body(1, BodyType::Static,
                                            w::WorldPosition{0, 0, 0}, ground,
                                            Vec3{5, 0.1f, 5}))
                .ok());
    REQUIRE(world->register_body(world_body(2, BodyType::Dynamic,
                                            w::WorldPosition{-1, 0.49, 0}, hull,
                                            Vec3{0.5f, 0.5f, 0.5f}))
                .ok());
    REQUIRE(world->register_body(world_body(3, BodyType::Dynamic,
                                            w::WorldPosition{1, 0.29, 0}, compound,
                                            Vec3{0.3f, 0.3f, 0.3f}))
                .ok());
    // y=1.48: 1 cm into body 2 (top at y=0.99), matching slop.
    REQUIRE(world->register_body(world_body(4, BodyType::Dynamic,
                                            w::WorldPosition{-1, 1.48, 0}, hull,
                                            Vec3{0.5f, 0.5f, 0.5f}))
                .ok());
    for (const w::ChunkCoord coord : {w::ChunkCoord{0, 0}, w::ChunkCoord{-1, 0},
                                       w::ChunkCoord{0, -1}, w::ChunkCoord{-1, -1}}) {
      activate_ready(*world, coord);
    }
    return world;
  };
  auto serialize = [](const std::vector<ContactManifold>& manifolds) {
    std::string out;
    char buffer[256];
    for (const ContactManifold& m : manifolds) {
      std::snprintf(buffer, sizeof(buffer), "%llu-%llu:%llx:%.9g,%.9g,%.9g;",
                    static_cast<unsigned long long>(m.pair.a.low),
                    static_cast<unsigned long long>(m.pair.b.low),
                    static_cast<unsigned long long>(m.manifold_id), m.normal.x,
                    m.normal.y, m.normal.z);
      out += buffer;
      for (const ContactPoint& p : m.points) {
        std::snprintf(buffer, sizeof(buffer), "%llu:%d:%d:%.9g,%.9g,%.9g:%.9g;",
                      static_cast<unsigned long long>(p.feature_id), p.sub_shape_a,
                      p.sub_shape_b, p.position.x, p.position.y, p.position.z,
                      p.penetration_depth);
        out += buffer;
      }
    }
    return out;
  };
  JobSystem jobs(4);
  jobs.start();
  std::string reference;
  for (std::uint32_t workers : {0u, 1u, 2u, 4u, 8u}) {
    auto world = build(workers == 0 ? nullptr : &jobs, workers);
    // Settle first (WF-M5-005): float-level penetration residue
    // (EPA pen vs slop at 1e-8 scale) resolves in the first steps
    // and bodies sleep; manifold identity is then compared.
    for (int i = 0; i < 120; ++i) world->step_once();
    const std::string serialized = serialize(*world->contact_manifolds());
    REQUIRE(!serialized.empty());
    if (workers == 0) reference = serialized;
    REQUIRE(serialized == reference);
    // Stability: 60 further steps without motion -> identical.
    for (int i = 0; i < 60; ++i) world->step_once();
    REQUIRE(serialize(*world->contact_manifolds()) == reference);
  }
  jobs.stop();
}
