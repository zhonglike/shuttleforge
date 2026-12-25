// WEFTFORGE physics collision-shape tests (WF-M5-002, ADR-0012
// section 6): content addressing and dedup, cook success/failure/
// cancel/retry, refcount and step-boundary release, illegal
// geometry rejection (convex-hull degenerate spectrum), dynamic
// triangle-mesh rejection, bounds and mass-property numerics
// against analytic and voxel-integration references, body/shape
// contract checks, region static-shape readiness, cook-version
// invalidation, and create/destroy stress. No collision detection
// is tested here because none exists yet (WF-M5-003/004).

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>
#include <random>
#include <thread>
#include <unordered_map>
#include <unordered_set>

#include "weftforge/core/job_system.h"
#include "weftforge/physics/collision_shape.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/physics/shape_registry.h"

using namespace wf::physics;
using wf::Quat;
using wf::Vec3;
using wf::ErrorCode;
using wf::JobSystem;
namespace w = wf::world;

namespace {

constexpr double kPi = 3.14159265358979323846;

BodyId body_id(std::uint64_t counter) { return BodyId{11, counter}; }

std::unique_ptr<PhysicsWorld> make_world(JobSystem* jobs = nullptr) {
  PhysicsWorldConfig config;
  config.step_seconds = 1.0 / 60.0;
  config.job_system = jobs;
  auto world = PhysicsWorld::create(config);
  REQUIRE(world.ok());
  return std::move(world.value());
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

ShapeDesc hull_desc(std::vector<Vec3> points) {
  ShapeDesc desc;
  desc.kind = ShapeKind::ConvexHull;
  desc.points = std::move(points);
  return desc;
}

std::vector<Vec3> cube_corners(float half) {
  std::vector<Vec3> points;
  for (float x : {-half, half}) {
    for (float y : {-half, half}) {
      for (float z : {-half, half}) points.push_back(Vec3{x, y, z});
    }
  }
  return points;
}

ShapeDesc grid_mesh_desc(std::uint32_t cells) {
  ShapeDesc desc;
  desc.kind = ShapeKind::TriangleMesh;
  for (std::uint32_t z = 0; z <= cells; ++z) {
    for (std::uint32_t x = 0; x <= cells; ++x) {
      desc.vertices.push_back(Vec3{static_cast<float>(x), 0.0f, static_cast<float>(z)});
    }
  }
  const std::uint32_t stride = cells + 1;
  for (std::uint32_t z = 0; z < cells; ++z) {
    for (std::uint32_t x = 0; x < cells; ++x) {
      const std::uint32_t a = z * stride + x;
      const std::uint32_t b = a + 1;
      const std::uint32_t c = a + stride;
      const std::uint32_t d = c + 1;
      desc.triangles.push_back({a, c, b});
      desc.triangles.push_back({b, c, d});
    }
  }
  return desc;
}

BodyDesc body_with(BodyId id, ShapeHandle shape, Vec3 declared, BodyType type) {
  BodyDesc desc;
  desc.id = id;
  desc.type = type;
  desc.position = w::WorldPosition{10.0, 0.0, 10.0};
  desc.shape = shape;
  desc.collider_half_extents = declared;
  return desc;
}

bool approx(double a, double b, double tol) { return std::abs(a - b) <= tol; }

}  // namespace

TEST_CASE("shape content addressing is canonical and deduplicates", "[unit][physics]") {
  auto world = make_world();
  auto a = world->request_shape(sphere_desc(1.5f));
  auto b = world->request_shape(sphere_desc(1.5f));
  REQUIRE(a.ok());
  REQUIRE(a.value() == b.value());
  auto c = world->request_shape(sphere_desc(2.5f));
  REQUIRE(c.value() != a.value());

  // Hull point order does not change identity (canonical sort).
  std::vector<Vec3> points = cube_corners(1.0f);
  std::vector<Vec3> permuted = points;
  std::reverse(permuted.begin(), permuted.end());
  permuted.push_back(Vec3{0.0f, 0.0f, 0.0f});  // interior point: new source
  auto hull_a = world->request_shape(hull_desc(points));
  auto hull_b = world->request_shape(hull_desc(permuted));
  REQUIRE(hull_a.ok());
  REQUIRE(hull_b.ok());
  REQUIRE(hull_a.value() != hull_b.value());  // extra point: different source
  std::vector<Vec3> reversed_only = points;
  std::reverse(reversed_only.begin(), reversed_only.end());
  auto hull_c = world->request_shape(hull_desc(reversed_only));
  REQUIRE(hull_c.value() == hull_a.value());

  // -0.0 and 0.0 hash identically.
  std::vector<Vec3> neg_zero = points;
  neg_zero.push_back(Vec3{-0.0f, -0.0f, -0.0f});
  std::vector<Vec3> pos_zero = points;
  pos_zero.push_back(Vec3{0.0f, 0.0f, 0.0f});
  REQUIRE(shape_content_hash(hull_desc(neg_zero)) == shape_content_hash(hull_desc(pos_zero)));

  // Source identity, not geometry identity: scale 2 sphere r=1 and
  // scale 1 sphere r=2 are different assets with equal geometry.
  ShapeDesc scaled = sphere_desc(1.0f);
  scaled.scale = Vec3{2.0f, 2.0f, 2.0f};
  auto scaled_handle = world->request_shape(scaled);
  auto plain_handle = world->request_shape(sphere_desc(2.0f));
  REQUIRE(scaled_handle.value() != plain_handle.value());
  REQUIRE(world->cooked_shape(scaled_handle.value()).value()->radius == 2.0f);
  REQUIRE(world->cooked_shape(plain_handle.value()).value()->radius == 2.0f);
}

TEST_CASE("analytic shape bounds and mass properties", "[unit][physics]") {
  auto sphere = cook_shape(sphere_desc(2.0f));
  REQUIRE(sphere.ok());
  REQUIRE(sphere.value()->bounds.min.x == -2.0f);
  REQUIRE(sphere.value()->bounds.max.z == 2.0f);
  REQUIRE(sphere.value()->bounds.sphere_radius == 2.0f);
  const double sphere_volume = 4.0 / 3.0 * kPi * 8.0;
  REQUIRE(approx(sphere.value()->mass.volume, sphere_volume, 1e-3));
  REQUIRE(approx(sphere.value()->mass.inertia[0], 0.4 * sphere_volume * 4.0, 1e-2));
  REQUIRE(sphere.value()->mass.center_of_mass.x == 0.0f);

  auto box = cook_shape(box_desc(Vec3{1.0f, 2.0f, 3.0f}));
  REQUIRE(box.ok());
  REQUIRE(box.value()->bounds.max.y == 2.0f);
  REQUIRE(approx(box.value()->bounds.sphere_radius, std::sqrt(14.0), 1e-5));
  REQUIRE(box.value()->mass.volume == 48.0f);
  // Ixx = m (hy^2 + hz^2) / 3 = 48 * 13 / 3 = 208.
  REQUIRE(approx(box.value()->mass.inertia[0], 208.0, 1e-3));
  REQUIRE(approx(box.value()->mass.inertia[1], 48.0 * 10.0 / 3.0, 1e-3));
  REQUIRE(approx(box.value()->mass.inertia[2], 48.0 * 5.0 / 3.0, 1e-3));
  REQUIRE(box.value()->mass.inertia[3] == 0.0f);

  ShapeDesc capsule;
  capsule.kind = ShapeKind::Capsule;
  capsule.radius = 0.5f;
  capsule.half_height = 1.0f;
  auto cooked_capsule = cook_shape(capsule);
  REQUIRE(cooked_capsule.ok());
  REQUIRE(cooked_capsule.value()->bounds.max.y == 1.5f);
  REQUIRE(cooked_capsule.value()->bounds.max.x == 0.5f);
  REQUIRE(cooked_capsule.value()->bounds.sphere_radius == 1.5f);
  REQUIRE(approx(cooked_capsule.value()->mass.volume, 2.0 * kPi / 3.0, 1e-4));

  // Independent voxel integration cross-check of capsule inertia.
  {
    const double r = 0.5;
    const double hh = 1.0;
    const int n = 160;
    const double extent = 1.6;
    const double cell = 2.0 * extent / n;
    double volume = 0.0;
    double ixx = 0.0;
    double iyy = 0.0;
    for (int ix = 0; ix < n; ++ix) {
      for (int iy = 0; iy < n; ++iy) {
        for (int iz = 0; iz < n; ++iz) {
          const double x = -extent + (ix + 0.5) * cell;
          const double y = -extent + (iy + 0.5) * cell;
          const double z = -extent + (iz + 0.5) * cell;
          const double cy = std::clamp(y, -hh, hh);
          const double dist2 = x * x + (y - cy) * (y - cy) + z * z;
          if (dist2 > r * r) continue;
          const double dv = cell * cell * cell;
          volume += dv;
          ixx += (y * y + z * z) * dv;
          iyy += (x * x + z * z) * dv;
        }
      }
    }
    REQUIRE(approx(volume, cooked_capsule.value()->mass.volume,
                   cooked_capsule.value()->mass.volume * 0.02));
    REQUIRE(approx(ixx, cooked_capsule.value()->mass.inertia[0],
                   cooked_capsule.value()->mass.inertia[0] * 0.03));
    REQUIRE(approx(iyy, cooked_capsule.value()->mass.inertia[1],
                   cooked_capsule.value()->mass.inertia[1] * 0.03));
  }

  // Plane: normalization and scale baking.
  ShapeDesc plane;
  plane.kind = ShapeKind::Plane;
  plane.plane_normal = Vec3{0.0f, 2.0f, 0.0f};
  plane.plane_offset = 4.0f;
  auto cooked_plane = cook_shape(plane);
  REQUIRE(cooked_plane.ok());
  REQUIRE(cooked_plane.value()->plane_normal.y == 1.0f);
  REQUIRE(cooked_plane.value()->plane_offset == 2.0f);
  REQUIRE(!cooked_plane.value()->bounds.finite);
  REQUIRE(!cooked_plane.value()->mass.valid);
  plane.scale = Vec3{1.0f, 2.0f, 1.0f};
  plane.plane_normal = Vec3{0.0f, 1.0f, 0.0f};
  plane.plane_offset = 1.0f;
  auto scaled_plane = cook_shape(plane);
  REQUIRE(scaled_plane.value()->plane_offset == 2.0f);  // y=1 scaled x2 -> y=2
}

TEST_CASE("shape scale semantics are enforced", "[unit][physics]") {
  ShapeDesc non_uniform_sphere = sphere_desc(1.0f);
  non_uniform_sphere.scale = Vec3{1.0f, 2.0f, 1.0f};
  REQUIRE(cook_shape(non_uniform_sphere).error().code == ErrorCode::InvalidArgument);

  ShapeDesc negative = box_desc(Vec3{1.0f, 1.0f, 1.0f});
  negative.scale = Vec3{-1.0f, 1.0f, 1.0f};
  REQUIRE(cook_shape(negative).error().code == ErrorCode::InvalidArgument);

  ShapeDesc zero = box_desc(Vec3{1.0f, 1.0f, 1.0f});
  zero.scale = Vec3{0.0f, 1.0f, 1.0f};
  REQUIRE(cook_shape(zero).error().code == ErrorCode::InvalidArgument);

  ShapeDesc baked = box_desc(Vec3{1.0f, 1.0f, 1.0f});
  baked.scale = Vec3{2.0f, 3.0f, 4.0f};
  auto cooked = cook_shape(baked);
  REQUIRE(cooked.ok());
  REQUIRE(cooked.value()->half_extents.x == 2.0f);
  REQUIRE(cooked.value()->half_extents.y == 3.0f);
  REQUIRE(cooked.value()->half_extents.z == 4.0f);
  REQUIRE(cooked.value()->mass.volume == 192.0f);

  // Extent cap: no body could register a shape wider than 2000 m.
  REQUIRE(cook_shape(sphere_desc(1500.0f)).error().code == ErrorCode::InvalidArgument);
  REQUIRE(cook_shape(sphere_desc(999.0f)).ok());
}

TEST_CASE("convex hull construction and mass properties", "[unit][physics]") {
  auto cube = cook_shape(hull_desc(cube_corners(1.0f)));
  REQUIRE(cube.ok());
  REQUIRE(cube.value()->hull_vertices.size() == 8);
  REQUIRE(cube.value()->hull_faces.size() == 12);
  REQUIRE(approx(cube.value()->mass.volume, 8.0, 1e-4));
  REQUIRE(approx(cube.value()->mass.inertia[0], 8.0 * 4.0 / 6.0, 1e-3));  // m a^2 / 6
  REQUIRE(approx(cube.value()->mass.center_of_mass.x, 0.0, 1e-6));
  REQUIRE(cube.value()->bounds.min.x == -1.0f);
  REQUIRE(cube.value()->bounds.max.x == 1.0f);

  // Face centers, edge midpoints, and interior points add no vertices.
  std::vector<Vec3> augmented = cube_corners(1.0f);
  augmented.push_back(Vec3{0.0f, 0.0f, 0.0f});
  augmented.push_back(Vec3{1.0f, 0.0f, 0.0f});
  augmented.push_back(Vec3{0.0f, 1.0f, 0.0f});
  augmented.push_back(Vec3{1.0f, 1.0f, 0.0f});
  augmented.push_back(Vec3{0.3f, -0.2f, 0.1f});
  auto augmented_hull = cook_shape(hull_desc(augmented));
  REQUIRE(augmented_hull.ok());
  REQUIRE(augmented_hull.value()->hull_vertices.size() == 8);
  REQUIRE(approx(augmented_hull.value()->mass.volume, 8.0, 1e-4));

  // Octahedron: volume 4/3, 6 vertices, 8 faces.
  std::vector<Vec3> octa = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0},
                            {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
  auto octa_hull = cook_shape(hull_desc(octa));
  REQUIRE(octa_hull.ok());
  REQUIRE(octa_hull.value()->hull_vertices.size() == 6);
  REQUIRE(octa_hull.value()->hull_faces.size() == 8);
  REQUIRE(approx(octa_hull.value()->mass.volume, 4.0 / 3.0, 1e-4));

  // Tetrahedron: volume 1/6 for the unit corner tetrahedron.
  std::vector<Vec3> tetra = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
  auto tetra_hull = cook_shape(hull_desc(tetra));
  REQUIRE(tetra_hull.ok());
  REQUIRE(approx(tetra_hull.value()->mass.volume, 1.0 / 6.0, 1e-5));
  REQUIRE(approx(tetra_hull.value()->mass.center_of_mass.x, 0.25, 1e-5));

  // Random points: closed manifold, all points inside, volume sane.
  std::mt19937 rng(12345);
  std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
  std::vector<Vec3> random_points;
  while (random_points.size() < 300) {
    const Vec3 p{dist(rng), dist(rng), dist(rng)};
    if (p.length() <= 1.0f) random_points.push_back(p);
  }
  auto random_hull = cook_shape(hull_desc(random_points));
  REQUIRE(random_hull.ok());
  const CookedShape& hull = *random_hull.value();
  REQUIRE(hull.mass.volume > 0.5f);
  REQUIRE(hull.mass.volume < 4.19f);  // inside the unit sphere
  std::unordered_map<std::int64_t, int> edge_count;
  for (const HullFace& face : hull.hull_faces) {
    for (int e = 0; e < 3; ++e) {
      const std::int64_t key =
          (static_cast<std::int64_t>(face.vertices[e]) << 32) | face.vertices[(e + 1) % 3];
      edge_count[key] += 1;
    }
  }
  for (const HullFace& face : hull.hull_faces) {
    for (int e = 0; e < 3; ++e) {
      const std::int64_t fwd =
          (static_cast<std::int64_t>(face.vertices[e]) << 32) | face.vertices[(e + 1) % 3];
      const std::int64_t rev =
          (static_cast<std::int64_t>(face.vertices[(e + 1) % 3]) << 32) | face.vertices[e];
      REQUIRE(edge_count[fwd] == 1);
      REQUIRE(edge_count[rev] == 1);
    }
  }
  for (const Vec3& p : random_points) {
    for (const HullFace& face : hull.hull_faces) {
      REQUIRE(face.normal.dot(p) - face.offset <= 1e-4f);
    }
  }
}

TEST_CASE("convex hull degenerate inputs are named rejections", "[unit][physics]") {
  auto expect_invalid = [](const ShapeDesc& desc) {
    auto result = cook_shape(desc);
    REQUIRE(!result.ok());
    REQUIRE(result.error().code == ErrorCode::InvalidArgument);
  };
  expect_invalid(hull_desc({{0, 0, 0}, {1, 0, 0}, {0, 1, 0}}));  // 3 points
  expect_invalid(hull_desc({{0, 0, 0}, {1, 0, 0}, {2, 0, 0}, {3, 0, 0}, {4, 0, 0}}));
  std::vector<Vec3> coplanar;
  for (float x : {-1.0f, 0.0f, 1.0f}) {
    for (float y : {-1.0f, 0.0f, 1.0f}) coplanar.push_back(Vec3{x, y, 0.0f});
  }
  expect_invalid(hull_desc(coplanar));
  expect_invalid(hull_desc(std::vector<Vec3>(10, Vec3{1.0f, 2.0f, 3.0f})));
  std::vector<Vec3> with_nan = cube_corners(1.0f);
  with_nan.push_back(Vec3{std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f});
  expect_invalid(hull_desc(with_nan));
  std::vector<Vec3> with_inf = cube_corners(1.0f);
  with_inf.push_back(Vec3{std::numeric_limits<float>::infinity(), 0.0f, 0.0f});
  expect_invalid(hull_desc(with_inf));
  // Extreme scale: valid tetrahedron shape but beyond the extent cap.
  expect_invalid(hull_desc(cube_corners(1e30f)));
  // Tiny but valid hull cooks fine.
  auto tiny = cook_shape(hull_desc(cube_corners(5e-4f)));
  REQUIRE(tiny.ok());
  REQUIRE(approx(tiny.value()->mass.volume, 1e-9, 1e-11));
}

TEST_CASE("triangle mesh cooking, BVH, and rejections", "[unit][physics]") {
  ShapeDesc tetra;
  tetra.kind = ShapeKind::TriangleMesh;
  tetra.vertices = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
  tetra.triangles = {{0, 2, 1}, {0, 1, 3}, {0, 3, 2}, {1, 2, 3}};
  auto cooked = cook_shape(tetra);
  REQUIRE(cooked.ok());
  REQUIRE(!cooked.value()->mesh_bvh.empty());
  REQUIRE(cooked.value()->bounds.max.x == 1.0f);
  REQUIRE(!cooked.value()->mass.valid);

  auto grid = cook_shape(grid_mesh_desc(20));
  REQUIRE(grid.ok());
  std::size_t leaf_triangles = 0;
  for (const MeshBvhNode& node : grid.value()->mesh_bvh) leaf_triangles += node.count;
  REQUIRE(leaf_triangles == 800);
  REQUIRE(grid.value()->mesh_bvh[0].min.x == 0.0f);
  REQUIRE(grid.value()->mesh_bvh[0].max.x == 20.0f);
  REQUIRE(grid.value()->mesh_bvh_triangles.size() == 800);
  {
    std::vector<std::uint32_t> sorted = grid.value()->mesh_bvh_triangles;
    std::sort(sorted.begin(), sorted.end());
    for (std::uint32_t i = 0; i < sorted.size(); ++i) REQUIRE(sorted[i] == i);
  }

  ShapeDesc dynamic_mesh = tetra;
  dynamic_mesh.dynamic_mesh = true;
  REQUIRE(cook_shape(dynamic_mesh).error().code == ErrorCode::InvalidArgument);

  ShapeDesc bad_index = tetra;
  bad_index.triangles.push_back({0, 1, 99});
  REQUIRE(cook_shape(bad_index).error().code == ErrorCode::InvalidArgument);

  ShapeDesc degenerate = tetra;
  degenerate.triangles = {{0, 1, 1}};
  REQUIRE(cook_shape(degenerate).error().code == ErrorCode::InvalidArgument);

  ShapeDesc collinear = tetra;
  collinear.vertices = {{0, 0, 0}, {1, 0, 0}, {2, 0, 0}, {0, 0, 1}};
  collinear.triangles = {{0, 1, 2}};
  REQUIRE(cook_shape(collinear).error().code == ErrorCode::InvalidArgument);

  ShapeDesc nan_vertex = tetra;
  nan_vertex.vertices[0].x = std::numeric_limits<float>::quiet_NaN();
  REQUIRE(cook_shape(nan_vertex).error().code == ErrorCode::InvalidArgument);

  ShapeDesc empty;
  empty.kind = ShapeKind::TriangleMesh;
  REQUIRE(cook_shape(empty).error().code == ErrorCode::InvalidArgument);
}

TEST_CASE("heightfield cooking and rejections", "[unit][physics]") {
  ShapeDesc field;
  field.kind = ShapeKind::HeightField;
  field.grid_nx = 3;
  field.grid_nz = 3;
  field.cell_size = 2.0f;
  field.heights = {0, 1, 0, 1, 3, 1, 0, 1, 0};
  auto cooked = cook_shape(field);
  REQUIRE(cooked.ok());
  REQUIRE(cooked.value()->bounds.max.x == 4.0f);
  REQUIRE(cooked.value()->bounds.max.y == 3.0f);
  REQUIRE(cooked.value()->bounds.min.y == 0.0f);
  REQUIRE(!cooked.value()->mass.valid);

  field.scale = Vec3{2.0f, 0.5f, 1.0f};
  auto scaled = cook_shape(field);
  REQUIRE(scaled.ok());
  REQUIRE(scaled.value()->cell_size == 4.0f);
  REQUIRE(scaled.value()->cell_size_z == 2.0f);
  REQUIRE(scaled.value()->bounds.max.y == 1.5f);

  ShapeDesc bad_dims = field;
  bad_dims.scale = Vec3{1.0f, 1.0f, 1.0f};
  bad_dims.grid_nx = 1;
  REQUIRE(cook_shape(bad_dims).error().code == ErrorCode::InvalidArgument);
  ShapeDesc bad_count = field;
  bad_count.scale = Vec3{1.0f, 1.0f, 1.0f};
  bad_count.heights = {0, 1, 2};
  REQUIRE(cook_shape(bad_count).error().code == ErrorCode::InvalidArgument);
  ShapeDesc bad_height = field;
  bad_height.scale = Vec3{1.0f, 1.0f, 1.0f};
  bad_height.heights[4] = std::numeric_limits<float>::infinity();
  REQUIRE(cook_shape(bad_height).error().code == ErrorCode::InvalidArgument);
}

TEST_CASE("compound shapes combine bounds and mass", "[unit][physics]") {
  ShapeDesc compound;
  compound.kind = ShapeKind::Compound;
  for (float x : {-2.0f, 2.0f}) {
    CompoundChildDesc child;
    child.shape = std::make_shared<ShapeDesc>(sphere_desc(1.0f));
    child.position = Vec3{x, 0.0f, 0.0f};
    compound.children.push_back(child);
  }
  auto cooked = cook_shape(compound);
  REQUIRE(cooked.ok());
  REQUIRE(cooked.value()->bounds.min.x == -3.0f);
  REQUIRE(cooked.value()->bounds.max.x == 3.0f);
  REQUIRE(cooked.value()->bounds.max.y == 1.0f);
  const double m = 4.0 / 3.0 * kPi;
  REQUIRE(approx(cooked.value()->mass.volume, 2.0 * m, 1e-3));
  REQUIRE(approx(cooked.value()->mass.center_of_mass.x, 0.0, 1e-5));
  REQUIRE(approx(cooked.value()->mass.inertia[1], 2.0 * (0.4 * m + m * 4.0), 1e-2));
  REQUIRE(approx(cooked.value()->mass.inertia[0], 2.0 * 0.4 * m, 1e-2));

  // Rotated child contributes rotated inertia (box child).
  ShapeDesc rotated;
  rotated.kind = ShapeKind::Compound;
  CompoundChildDesc box_child;
  box_child.shape = std::make_shared<ShapeDesc>(box_desc(Vec3{1.0f, 2.0f, 3.0f}));
  box_child.orientation = Quat::from_axis_angle(Vec3{0.0f, 0.0f, 1.0f},
                                                 3.14159265f / 2.0f);
  rotated.children.push_back(box_child);
  auto rotated_cooked = cook_shape(rotated);
  REQUIRE(rotated_cooked.ok());
  // 90-degree Z rotation swaps x/y inertia components.
  REQUIRE(approx(rotated_cooked.value()->mass.inertia[0], 48.0 * 10.0 / 3.0, 1e-2));
  REQUIRE(approx(rotated_cooked.value()->mass.inertia[1], 208.0, 1e-2));
  REQUIRE(approx(rotated_cooked.value()->bounds.max.x, 2.0, 1e-4));
  REQUIRE(approx(rotated_cooked.value()->bounds.max.y, 1.0, 1e-4));

  // Rejections: nested compound, plane child, empty, null child.
  ShapeDesc nested;
  nested.kind = ShapeKind::Compound;
  CompoundChildDesc nested_child;
  nested_child.shape = std::make_shared<ShapeDesc>(compound);
  nested.children.push_back(nested_child);
  REQUIRE(cook_shape(nested).error().code == ErrorCode::InvalidArgument);

  ShapeDesc plane_child;
  plane_child.kind = ShapeKind::Compound;
  CompoundChildDesc pc;
  ShapeDesc plane;
  plane.kind = ShapeKind::Plane;
  pc.shape = std::make_shared<ShapeDesc>(plane);
  plane_child.children.push_back(pc);
  REQUIRE(cook_shape(plane_child).error().code == ErrorCode::InvalidArgument);

  ShapeDesc empty;
  empty.kind = ShapeKind::Compound;
  REQUIRE(cook_shape(empty).error().code == ErrorCode::InvalidArgument);

  // Compound containing a surface shape has no mass properties.
  ShapeDesc surface_compound;
  surface_compound.kind = ShapeKind::Compound;
  CompoundChildDesc mesh_child;
  mesh_child.shape = std::make_shared<ShapeDesc>(grid_mesh_desc(2));
  surface_compound.children.push_back(mesh_child);
  auto surface_cooked = cook_shape(surface_compound);
  REQUIRE(surface_cooked.ok());
  REQUIRE(!surface_cooked.value()->mass.valid);
}

TEST_CASE("world bounds under rotation are exact", "[unit][physics]") {
  auto box = cook_shape(box_desc(Vec3{1.0f, 2.0f, 3.0f}));
  const Quat rot_z90 = Quat::from_axis_angle(Vec3{0.0f, 0.0f, 1.0f}, 3.14159265f / 2.0f);
  auto required = shape_required_half_extents(*box.value(), rot_z90);
  REQUIRE(required.ok());
  REQUIRE(approx(required.value().x, 2.0, 1e-4));
  REQUIRE(approx(required.value().y, 1.0, 1e-4));
  REQUIRE(approx(required.value().z, 3.0, 1e-4));

  const Quat rot_y45 = Quat::from_axis_angle(Vec3{0.0f, 1.0f, 0.0f}, 3.14159265f / 4.0f);
  required = shape_required_half_extents(*box.value(), rot_y45);
  REQUIRE(approx(required.value().x, 4.0 / std::sqrt(2.0), 1e-3));
  REQUIRE(approx(required.value().y, 2.0, 1e-4));

  ShapeDesc capsule;
  capsule.kind = ShapeKind::Capsule;
  capsule.radius = 0.5f;
  capsule.half_height = 1.0f;
  auto cooked_capsule = cook_shape(capsule);
  const Quat rot_x90 = Quat::from_axis_angle(Vec3{1.0f, 0.0f, 0.0f}, 3.14159265f / 2.0f);
  required = shape_required_half_extents(*cooked_capsule.value(), rot_x90);
  REQUIRE(approx(required.value().x, 0.5, 1e-4));
  REQUIRE(approx(required.value().y, 0.5, 1e-4));
  REQUIRE(approx(required.value().z, 1.5, 1e-4));

  auto hull = cook_shape(hull_desc(cube_corners(1.0f)));
  required = shape_required_half_extents(*hull.value(), rot_y45);
  REQUIRE(approx(required.value().x, std::sqrt(2.0), 1e-3));

  ShapeDesc plane;
  plane.kind = ShapeKind::Plane;
  auto cooked_plane = cook_shape(plane);
  REQUIRE(shape_required_half_extents(*cooked_plane.value(), Quat{}).error().code ==
          ErrorCode::Unavailable);
}

TEST_CASE("body registration enforces the shape contract", "[unit][physics]") {
  auto world = make_world();
  auto sphere = world->request_shape(sphere_desc(1.0f)).value();
  auto mesh = world->request_shape(grid_mesh_desc(4)).value();
  ShapeDesc plane_desc;
  plane_desc.kind = ShapeKind::Plane;
  auto plane = world->request_shape(plane_desc).value();
  ShapeDesc field_desc;
  field_desc.kind = ShapeKind::HeightField;
  field_desc.grid_nx = 2;
  field_desc.grid_nz = 2;
  field_desc.cell_size = 1.0f;
  field_desc.heights = {0, 0, 0, 0};
  auto field = world->request_shape(field_desc).value();

  // Bounds cross-check.
  REQUIRE(world->register_body(body_with(body_id(1), sphere, Vec3{0.5f, 1.0f, 1.0f},
                                         BodyType::Dynamic))
              .error()
              .code == ErrorCode::InvalidArgument);
  REQUIRE(world->register_body(body_with(body_id(1), sphere, Vec3{1.0f, 1.0f, 1.0f},
                                         BodyType::Dynamic))
              .ok());
  auto state = world->body_state(body_id(1));
  REQUIRE(state.ok());
  REQUIRE(state.value().shape_half_extents.has_value());
  REQUIRE(state.value().shape_half_extents.value().x == 1.0f);

  // Kind rules.
  REQUIRE(world->register_body(body_with(body_id(2), mesh, Vec3{4.0f, 1.0f, 4.0f},
                                         BodyType::Dynamic))
              .error()
              .code == ErrorCode::InvalidArgument);
  REQUIRE(world->register_body(body_with(body_id(2), mesh, Vec3{4.0f, 1.0f, 4.0f},
                                         BodyType::Static))
              .ok());
  REQUIRE(world->register_body(body_with(body_id(3), field, Vec3{1.0f, 1.0f, 1.0f},
                                         BodyType::Dynamic))
              .error()
              .code == ErrorCode::InvalidArgument);
  REQUIRE(world->register_body(body_with(body_id(3), field, Vec3{1.0f, 1.0f, 1.0f},
                                         BodyType::Kinematic))
              .ok());
  REQUIRE(world->register_body(body_with(body_id(4), plane, Vec3{10.0f, 1.0f, 10.0f},
                                         BodyType::Dynamic))
              .error()
              .code == ErrorCode::InvalidArgument);
  REQUIRE(world->register_body(body_with(body_id(4), plane, Vec3{10.0f, 1.0f, 10.0f},
                                         BodyType::Kinematic))
              .error()
              .code == ErrorCode::InvalidArgument);
  REQUIRE(world->register_body(body_with(body_id(4), plane, Vec3{10.0f, 1.0f, 10.0f},
                                         BodyType::Static))
              .ok());
  REQUIRE(!world->body_state(body_id(4)).value().shape_half_extents.has_value());

  // Rotated body: declared bounds must cover the rotated shape.
  auto box = world->request_shape(box_desc(Vec3{1.0f, 2.0f, 3.0f})).value();
  BodyDesc rotated = body_with(body_id(5), box, Vec3{1.0f, 2.0f, 3.0f}, BodyType::Dynamic);
  rotated.orientation = Quat::from_axis_angle(Vec3{0.0f, 1.0f, 0.0f}, 3.14159265f / 4.0f);
  REQUIRE(world->register_body(rotated).error().code == ErrorCode::InvalidArgument);
  rotated.collider_half_extents = Vec3{3.0f, 2.0f, 3.0f};
  REQUIRE(world->register_body(rotated).ok());
}

TEST_CASE("shared shapes are immutable and state-isolated", "[unit][physics]") {
  auto world = make_world();
  auto sphere = world->request_shape(sphere_desc(1.0f)).value();
  auto cooked_a = world->cooked_shape(sphere).value();
  auto cooked_b = world->cooked_shape(sphere).value();
  REQUIRE(cooked_a.get() == cooked_b.get());  // one shared allocation

  REQUIRE(world->register_body(body_with(body_id(1), sphere, Vec3{1.0f, 1.0f, 1.0f},
                                         BodyType::Dynamic))
              .ok());
  REQUIRE(world->register_body(body_with(body_id(2), sphere, Vec3{1.0f, 1.0f, 1.0f},
                                         BodyType::Dynamic))
              .ok());
  REQUIRE(world->shape_refcount(sphere).value() == 3);
  REQUIRE(world->unregister_body(body_id(1)).ok());
  REQUIRE(world->shape_refcount(sphere).value() == 2);
  REQUIRE(world->body_state(body_id(2)).ok());
  REQUIRE(world->cooked_shape(sphere).value()->radius == 1.0f);
}

TEST_CASE("cook failure retains the error and retry re-runs", "[unit][physics]") {
  auto world = make_world();
  std::vector<Vec3> coplanar;
  for (float x : {-1.0f, 0.0f, 1.0f}) {
    for (float y : {-1.0f, 0.0f, 1.0f}) coplanar.push_back(Vec3{x, y, 0.0f});
  }
  auto handle = world->request_shape(hull_desc(coplanar));
  REQUIRE(handle.ok());  // request succeeds; the cook fails
  REQUIRE(world->shape_state(handle.value()).value() == ShapeState::Failed);
  auto error = world->shape_error(handle.value());
  REQUIRE(error.ok());
  REQUIRE(error.value().has_value());
  REQUIRE(error.value().value().code == ErrorCode::InvalidArgument);
  REQUIRE(world->cooked_shape(handle.value()).error().code == ErrorCode::InvalidArgument);
  REQUIRE(world->shape_registry_stats().cooks_failed == 1);

  REQUIRE(world->retry_shape_cook(handle.value()).ok());
  REQUIRE(world->shape_state(handle.value()).value() == ShapeState::Failed);
  REQUIRE(world->shape_registry_stats().cooks_failed == 2);

  // Body creation surfaces the cook error, not a substitute shape.
  REQUIRE(world->register_body(body_with(body_id(1), handle.value(), Vec3{1.0f, 1.0f, 1.0f},
                                         BodyType::Static))
              .error()
              .code == ErrorCode::InvalidArgument);

  // Retry on a Ready shape is a named error.
  auto ready = world->request_shape(sphere_desc(1.0f)).value();
  REQUIRE(world->retry_shape_cook(ready).error().code == ErrorCode::InvalidArgument);
  REQUIRE(world->cancel_shape_cook(ready).error().code == ErrorCode::InvalidArgument);
}

TEST_CASE("async cook lifecycle: pending cancel, mid-cook cancel, retry", "[unit][physics]") {
  JobSystem jobs(1);
  jobs.start();
  auto world = make_world(&jobs);

  // Block the single worker so the cook stays Pending deterministically.
  std::atomic<bool> release_blocker{false};
  auto blocker = jobs.submit([&release_blocker](wf::JobContext&) {
    while (!release_blocker.load(std::memory_order_relaxed)) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
  });
  REQUIRE(blocker.ok());

  auto pending = world->request_shape(grid_mesh_desc(8));
  REQUIRE(pending.ok());
  REQUIRE(world->shape_state(pending.value()).value() == ShapeState::Pending);
  REQUIRE(world->cooked_shape(pending.value()).error().code == ErrorCode::Unavailable);
  REQUIRE(world->register_body(body_with(body_id(1), pending.value(), Vec3{8.0f, 1.0f, 8.0f},
                                         BodyType::Static))
              .error()
              .code == ErrorCode::Unavailable);

  REQUIRE(world->cancel_shape_cook(pending.value()).ok());
  release_blocker.store(true, std::memory_order_relaxed);
  REQUIRE(world->wait_shape_ready(pending.value(), 30.0).value() == ShapeState::Cancelled);
  REQUIRE(world->cooked_shape(pending.value()).error().code == ErrorCode::Unavailable);
  REQUIRE(world->shape_registry_stats().cooks_cancelled == 1);

  REQUIRE(world->retry_shape_cook(pending.value()).ok());
  REQUIRE(world->wait_shape_ready(pending.value(), 30.0).value() == ShapeState::Ready);
  REQUIRE(world->register_body(body_with(body_id(1), pending.value(), Vec3{8.0f, 1.0f, 8.0f},
                                         BodyType::Static))
              .ok());

  // Mid-cook cancel: a large hull cook runs long enough to cancel.
  std::mt19937 rng(777);
  std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
  std::vector<Vec3> points;
  while (points.size() < 8000) {
    const Vec3 p{dist(rng), dist(rng), dist(rng)};
    if (p.length() <= 1.0f) points.push_back(p);
  }
  auto big = world->request_shape(hull_desc(points));
  REQUIRE(big.ok());
  ShapeState observed = ShapeState::Pending;
  for (int i = 0; i < 5000 && observed != ShapeState::Cooking; ++i) {
    observed = world->shape_state(big.value()).value();
    if (observed == ShapeState::Ready) break;
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  REQUIRE(observed == ShapeState::Cooking);
  REQUIRE(world->cancel_shape_cook(big.value()).ok());
  REQUIRE(world->wait_shape_ready(big.value(), 30.0).value() == ShapeState::Cancelled);
  REQUIRE(world->retry_shape_cook(big.value()).ok());
  REQUIRE(world->wait_shape_ready(big.value(), 60.0).value() == ShapeState::Ready);
  REQUIRE(world->cooked_shape(big.value()).ok());

  jobs.stop();
}

TEST_CASE("cook version bump invalidates cache and forces recook", "[unit][physics]") {
  auto world = make_world();
  auto v1 = world->request_shape(sphere_desc(1.0f)).value();
  REQUIRE(v1.version == kCollisionCookVersion);
  REQUIRE(world->register_body(body_with(body_id(1), v1, Vec3{1.0f, 1.0f, 1.0f},
                                         BodyType::Dynamic))
              .ok());

  REQUIRE(world->set_shape_cook_version(kCollisionCookVersion + 1).ok());
  // Live bodies keep their geometry; new acquires of v1 are stale.
  REQUIRE(world->acquire_shape(v1).error().code == ErrorCode::ParseError);
  REQUIRE(world->register_body(body_with(body_id(2), v1, Vec3{1.0f, 1.0f, 1.0f},
                                         BodyType::Dynamic))
              .error()
              .code == ErrorCode::ParseError);
  REQUIRE(world->cooked_shape(v1).ok());  // geometry itself still readable

  auto v2 = world->recook_shape(v1);
  REQUIRE(v2.ok());
  REQUIRE(v2.value().version == kCollisionCookVersion + 1);
  REQUIRE(v2.value().content_hash == v1.content_hash);
  REQUIRE(world->shape_state(v2.value()).value() == ShapeState::Ready);
  REQUIRE(world->register_body(body_with(body_id(2), v2.value(), Vec3{1.0f, 1.0f, 1.0f},
                                         BodyType::Dynamic))
              .ok());

  // Cache invalidation: free v2, bump to 3, re-request recooks.
  const std::uint64_t cooks_before = world->shape_registry_stats().cooks_started;
  REQUIRE(world->unregister_body(body_id(2)).ok());
  REQUIRE(world->release_shape(v2.value()).ok());
  world->step_once();
  REQUIRE(world->shape_registry_stats().cache_entries == 1);
  REQUIRE(world->set_shape_cook_version(kCollisionCookVersion + 2).ok());
  REQUIRE(world->shape_registry_stats().cache_entries == 0);
  auto v3 = world->request_shape(sphere_desc(1.0f));
  REQUIRE(v3.value().version == kCollisionCookVersion + 2);
  REQUIRE(world->shape_registry_stats().cooks_started == cooks_before + 1);
  REQUIRE(world->shape_registry_stats().cache_hits == 0);

  // Recook of an unknown handle: source absent.
  ShapeHandle unknown{};
  unknown.content_hash[0] = 42;
  unknown.version = kCollisionCookVersion;
  REQUIRE(world->recook_shape(unknown).error().code == ErrorCode::ParseError);
  REQUIRE(world->set_shape_cook_version(0).error().code == ErrorCode::InvalidArgument);
}

TEST_CASE("region static shapes drive StaticPending readiness", "[unit][physics]") {
  auto world = make_world();
  const w::ChunkCoord coord{0, 0};
  REQUIRE(world->activate_region(coord).ok());
  REQUIRE(world->region_state(coord).value() == RegionState::StaticPending);

  auto sphere = world->request_shape(sphere_desc(1.0f)).value();
  REQUIRE(world->assign_region_static_shapes(coord, {sphere}).ok());
  REQUIRE(world->region_static_shapes(coord).value().size() == 1);
  REQUIRE(world->shape_refcount(sphere).value() == 2);  // caller + region
  world->step_once();
  REQUIRE(world->region_state(coord).value() == RegionState::Active);
  bool saw_ready_event = false;
  for (const PhysicsEvent& event : world->drain_events()) {
    if (event.kind == PhysicsEventKind::RegionStaticReady) saw_ready_event = true;
  }
  REQUIRE(saw_ready_event);

  // Deactivation releases the region's shape references.
  REQUIRE(world->deactivate_region(coord).ok());
  REQUIRE(world->shape_refcount(sphere).value() == 1);

  // Failed static shape: region stays pending, failure reported once.
  REQUIRE(world->activate_region(coord).ok());
  std::vector<Vec3> coplanar = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {1, 1, 0}};
  auto failed = world->request_shape(hull_desc(coplanar)).value();
  REQUIRE(world->shape_state(failed).value() == ShapeState::Failed);
  REQUIRE(world->assign_region_static_shapes(coord, {failed}).ok());
  REQUIRE(world->mark_region_static_ready(coord).error().code == ErrorCode::Unavailable);
  world->step_once();
  REQUIRE(world->region_state(coord).value() == RegionState::StaticPending);
  int failed_events = 0;
  for (const PhysicsEvent& event : world->drain_events()) {
    if (event.kind == PhysicsEventKind::RegionStaticFailed) ++failed_events;
  }
  REQUIRE(failed_events == 1);
  world->step_once();
  for (const PhysicsEvent& event : world->drain_events()) {
    REQUIRE(event.kind != PhysicsEventKind::RegionStaticFailed);  // once per assignment
  }

  // Assigning an unregistered shape is a named error, atomically.
  ShapeHandle unknown{};
  unknown.content_hash[0] = 9;
  unknown.version = 1;
  REQUIRE(world->assign_region_static_shapes(coord, {sphere, unknown}).error().code ==
          ErrorCode::NotFound);
  REQUIRE(world->region_static_shapes(coord).value().size() == 1);  // unchanged
}

TEST_CASE("async region static readiness follows cook completion", "[unit][physics]") {
  JobSystem jobs(1);
  jobs.start();
  auto world = make_world(&jobs);
  std::atomic<bool> release_blocker{false};
  auto blocker = jobs.submit([&release_blocker](wf::JobContext&) {
    while (!release_blocker.load(std::memory_order_relaxed)) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
  });
  REQUIRE(blocker.ok());

  const w::ChunkCoord coord{0, 0};
  REQUIRE(world->activate_region(coord).ok());
  auto mesh = world->request_shape(grid_mesh_desc(4)).value();
  REQUIRE(world->assign_region_static_shapes(coord, {mesh}).ok());
  world->step_once();
  REQUIRE(world->region_state(coord).value() == RegionState::StaticPending);
  release_blocker.store(true, std::memory_order_relaxed);
  REQUIRE(world->wait_shape_ready(mesh, 30.0).value() == ShapeState::Ready);
  world->step_once();
  REQUIRE(world->region_state(coord).value() == RegionState::Active);
  jobs.stop();
}

TEST_CASE("restore validates shapes atomically", "[unit][physics]") {
  auto source = make_world();
  auto box = source->request_shape(box_desc(Vec3{0.5f, 0.5f, 0.5f})).value();
  REQUIRE(source->register_body(body_with(body_id(1), box, Vec3{0.5f, 0.5f, 0.5f},
                                          BodyType::Dynamic))
              .ok());
  auto captured = source->capture_chunk_state(w::ChunkCoord{0, 0});
  REQUIRE(captured.ok());
  REQUIRE(captured.value().bodies.size() == 1);

  auto fresh = make_world();
  REQUIRE(fresh->restore_chunk_state(captured.value()).error().code == ErrorCode::NotFound);
  REQUIRE(fresh->body_count() == 0);
  auto fresh_box = fresh->request_shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  REQUIRE(fresh_box.value() == box);  // same content address across worlds
  REQUIRE(fresh->restore_chunk_state(captured.value()).ok());
  REQUIRE(fresh->body_count() == 1);

  // Tampered declared bounds: named rejection, nothing registered.
  auto tampered = captured.value();
  tampered.bodies[0].id = body_id(2);
  tampered.bodies[0].collider_half_extents = Vec3{0.1f, 0.5f, 0.5f};
  REQUIRE(fresh->restore_chunk_state(tampered).error().code == ErrorCode::InvalidArgument);
  REQUIRE(fresh->body_count() == 1);
}

TEST_CASE("shape registry stress: mass create/cancel/destroy", "[unit][physics]") {
  // Synchronous churn with a small cache.
  {
    PhysicsWorldConfig config;
    config.step_seconds = 1.0 / 60.0;
    config.shape_cache_capacity = 16;
    auto created = PhysicsWorld::create(config);
    REQUIRE(created.ok());
    auto world = std::move(created.value());
    std::vector<ShapeHandle> held;
    for (int i = 0; i < 2000; ++i) {
      auto handle = world->request_shape(sphere_desc(0.1f + 0.1f * (i % 12)));
      REQUIRE(handle.ok());
      held.push_back(handle.value());
      if (held.size() >= 8) {
        REQUIRE(world->release_shape(held.front()).ok());
        held.erase(held.begin());
      }
      if (i % 100 == 99) world->step_once();
    }
    for (ShapeHandle handle : held) REQUIRE(world->release_shape(handle).ok());
    world->step_once();
    const ShapeRegistryStats stats = world->shape_registry_stats();
    REQUIRE(stats.entries == 0);
    REQUIRE(stats.cache_entries <= 16);
    REQUIRE(stats.cooks_started == 12);  // dedup + cache served the rest
    REQUIRE(stats.cooks_succeeded == 12);
    REQUIRE(stats.requests == 2000);
    REQUIRE(stats.dedup_hits + stats.cache_hits + 12 == 2000);
    REQUIRE(world->release_shape(held.front()).error().code == ErrorCode::NotFound);
  }

  // Async churn with interleaved cancels.
  {
    JobSystem jobs(4);
    jobs.start();
    auto world = make_world(&jobs);
    std::vector<ShapeHandle> handles;
    for (int i = 0; i < 100; ++i) {
      ShapeDesc desc = (i % 2 == 0) ? sphere_desc(0.5f + 0.01f * i)
                                    : grid_mesh_desc(4 + (i % 7));
      auto handle = world->request_shape(desc);
      REQUIRE(handle.ok());
      handles.push_back(handle.value());
      if (i % 3 == 0) (void)world->cancel_shape_cook(handle.value());
    }
    for (ShapeHandle handle : handles) {
      auto state = world->wait_shape_ready(handle, 60.0);
      REQUIRE(state.ok());
      REQUIRE(state.value() != ShapeState::Pending);
      REQUIRE(state.value() != ShapeState::Cooking);
    }
    const ShapeRegistryStats stats = world->shape_registry_stats();
    REQUIRE(stats.cooks_succeeded + stats.cooks_failed + stats.cooks_cancelled ==
            stats.cooks_started);
    REQUIRE(stats.cooks_failed == 0);
    for (ShapeHandle handle : handles) REQUIRE(world->release_shape(handle).ok());
    world->step_once();
    world->step_once();
    REQUIRE(world->shape_registry_stats().entries == 0);
    jobs.stop();
  }
}

TEST_CASE("shape events are emitted at step boundaries in handle order", "[unit][physics]") {
  auto world = make_world();
  auto a = world->request_shape(sphere_desc(1.0f)).value();
  auto b = world->request_shape(sphere_desc(2.0f)).value();
  std::vector<ShapeHandle> ready_order;
  for (const PhysicsEvent& event : world->drain_events()) {
    if (event.kind == PhysicsEventKind::ShapeCookReady) ready_order.push_back(event.shape);
  }
  REQUIRE(ready_order.empty());  // nothing before the step boundary
  world->step_once();
  for (const PhysicsEvent& event : world->drain_events()) {
    if (event.kind == PhysicsEventKind::ShapeCookReady) ready_order.push_back(event.shape);
  }
  REQUIRE(ready_order.size() == 2);
  const ShapeHandle first = std::min(a, b);
  REQUIRE(ready_order[0] == first);
  const PhysicsStats stats = world->stats();
  REQUIRE(stats.shapes_ready == 2);
  REQUIRE(stats.shape_cooks_succeeded == 2);
  REQUIRE(stats.shape_cooked_bytes > 0);
}
