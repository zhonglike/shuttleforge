// WEFTFORGE physics: collision shape validation, canonical
// identity, cooking, bounds, and mass properties (WF-M5-002).
//
// Mass-property formulas: analytic for sphere/box/capsule
// (capsule = cylinder + two hemispheres with parallel-axis
// transfer); polyhedron integration by tetrahedron decomposition
// (Mirtich, "Impulse-based Dynamic Simulation of Rigid Body
// Systems", 1996; Eberly, "Polyhedral Mass Properties") for convex
// hulls; compounds sum children with rotation + parallel axis.

#include "weftforge/physics/collision_shape.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

#include "weftforge/physics/detail/convex_hull.h"
#include "weftforge/core/sha256.h"
#include "weftforge/physics/physics_region.h"

namespace wf::physics {
namespace {

constexpr double kPi = 3.14159265358979323846;

struct DVec3 {
  double x = 0.0, y = 0.0, z = 0.0;
  DVec3 operator+(const DVec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
  DVec3 operator-(const DVec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
  DVec3 operator*(double s) const { return {x * s, y * s, z * s}; }
  double dot(const DVec3& o) const { return x * o.x + y * o.y + z * o.z; }
  DVec3 cross(const DVec3& o) const {
    return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
  }
  double length() const { return std::sqrt(dot(*this)); }
};

DVec3 to_d(const Vec3& v) { return {v.x, v.y, v.z}; }
Vec3 to_f(const DVec3& v) {
  return {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
}

bool finite3(const Vec3& v) {
  return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

Status invalid(const std::string& message) {
  return make_error(ErrorCode::InvalidArgument, message);
}

Status cancelled_error() {
  return make_error(ErrorCode::Unavailable, "shape cook cancelled");
}

bool cancel_requested(const std::atomic<bool>* flag) {
  return flag != nullptr && flag->load(std::memory_order_relaxed);
}

// Rotation matrix (row-major access r[row][col]) from a quaternion,
// in double. Quat::to_mat4 is column-major: m[col*4+row].
struct DMat3 {
  double r[3][3];
};

DMat3 rotation_of(const Quat& q) {
  const Mat4 m = q.normalized().to_mat4();
  DMat3 out;
  for (int row = 0; row < 3; ++row) {
    for (int col = 0; col < 3; ++col) {
      out.r[row][col] = m.m[col * 4 + row];
    }
  }
  return out;
}

DVec3 apply(const DMat3& m, const DVec3& v) {
  return {m.r[0][0] * v.x + m.r[0][1] * v.y + m.r[0][2] * v.z,
          m.r[1][0] * v.x + m.r[1][1] * v.y + m.r[1][2] * v.z,
          m.r[2][0] * v.x + m.r[2][1] * v.y + m.r[2][2] * v.z};
}

// Symmetric 3x3 tensor in double (inertia / second moments).
struct DSym3 {
  double xx = 0.0, yy = 0.0, zz = 0.0, xy = 0.0, xz = 0.0, yz = 0.0;
};

DSym3 outer(const DVec3& a, const DVec3& b) {
  return {a.x * b.x, a.y * b.y, a.z * b.z, a.x * b.y, a.x * b.z, a.y * b.z};
}

DSym3 add(const DSym3& a, const DSym3& b) {
  return {a.xx + b.xx, a.yy + b.yy, a.zz + b.zz, a.xy + b.xy, a.xz + b.xz, a.yz + b.yz};
}

DSym3 scale_sym(const DSym3& a, double s) {
  return {a.xx * s, a.yy * s, a.zz * s, a.xy * s, a.xz * s, a.yz * s};
}

// Inertia from second-moment matrix S = integral(p p^T): I = tr(S) I - S.
DSym3 inertia_from_second_moment(const DSym3& s) {
  const double tr = s.xx + s.yy + s.zz;
  return {tr - s.xx, tr - s.yy, tr - s.zz, -s.xy, -s.xz, -s.yz};
}

// Parallel axis: inertia about a point offset by d from the
// reference point gains m*(|d|^2 I - d d^T).
DSym3 parallel_axis(double mass, const DVec3& d) {
  const double d2 = d.dot(d);
  DSym3 out = scale_sym(outer(d, d), -mass);
  out.xx += mass * d2;
  out.yy += mass * d2;
  out.zz += mass * d2;
  return out;
}

DSym3 rotate_sym(const DSym3& s, const DMat3& r) {
  // R * S * R^T with S symmetric.
  double m[3][3] = {{s.xx, s.xy, s.xz}, {s.xy, s.yy, s.yz}, {s.xz, s.yz, s.zz}};
  double tmp[3][3] = {};
  double out[3][3] = {};
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 3; ++j) {
      double sum = 0.0;
      for (int k = 0; k < 3; ++k) sum += r.r[i][k] * m[k][j];
      tmp[i][j] = sum;
    }
  }
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 3; ++j) {
      double sum = 0.0;
      for (int k = 0; k < 3; ++k) sum += tmp[i][k] * r.r[j][k];
      out[i][j] = sum;
    }
  }
  return {out[0][0], out[1][1], out[2][2], out[0][1], out[0][2], out[1][2]};
}

MassProperties make_mass(double volume, const DVec3& com, const DSym3& inertia_about_com) {
  MassProperties mass;
  mass.valid = true;
  mass.volume = static_cast<float>(volume);
  mass.center_of_mass = to_f(com);
  mass.inertia = {static_cast<float>(inertia_about_com.xx),
                  static_cast<float>(inertia_about_com.yy),
                  static_cast<float>(inertia_about_com.zz),
                  static_cast<float>(inertia_about_com.xy),
                  static_cast<float>(inertia_about_com.xz),
                  static_cast<float>(inertia_about_com.yz)};
  return mass;
}

ShapeBounds bounds_from_points(const std::vector<DVec3>& points) {
  ShapeBounds bounds;
  DVec3 lo = points[0];
  DVec3 hi = points[0];
  for (const DVec3& p : points) {
    lo.x = std::min(lo.x, p.x);
    lo.y = std::min(lo.y, p.y);
    lo.z = std::min(lo.z, p.z);
    hi.x = std::max(hi.x, p.x);
    hi.y = std::max(hi.y, p.y);
    hi.z = std::max(hi.z, p.z);
  }
  bounds.min = to_f(lo);
  bounds.max = to_f(hi);
  const DVec3 center = (lo + hi) * 0.5;
  bounds.sphere_center = to_f(center);
  double radius = 0.0;
  for (const DVec3& p : points) radius = std::max(radius, (p - center).length());
  bounds.sphere_radius = static_cast<float>(radius);
  bounds.finite = true;
  return bounds;
}

Status check_extent_cap(const ShapeBounds& bounds, ShapeKind kind) {
  if (!bounds.finite) return ok_status();
  const double ex = static_cast<double>(bounds.max.x) - bounds.min.x;
  const double ey = static_cast<double>(bounds.max.y) - bounds.min.y;
  const double ez = static_cast<double>(bounds.max.z) - bounds.min.z;
  if (ex > kMaxStaticColliderExtentMeters || ey > kMaxStaticColliderExtentMeters ||
      ez > kMaxStaticColliderExtentMeters) {
    return invalid(std::string("cooked ") + to_string(kind) + " extent (" +
                   std::to_string(ex) + ", " + std::to_string(ey) + ", " +
                   std::to_string(ez) + ") exceeds the " +
                   std::to_string(kMaxStaticColliderExtentMeters) +
                   " m shape limit (ADR-0012 section 5)");
  }
  return ok_status();
}

Status validate_scale(const ShapeDesc& desc) {
  if (!finite3(desc.scale) || desc.scale.x <= 0.0f || desc.scale.y <= 0.0f ||
      desc.scale.z <= 0.0f) {
    return invalid("shape scale components must be finite and > 0");
  }
  if ((desc.kind == ShapeKind::Sphere || desc.kind == ShapeKind::Capsule) &&
      !(desc.scale.x == desc.scale.y && desc.scale.y == desc.scale.z)) {
    return invalid(std::string(to_string(desc.kind)) +
                   " requires uniform scale (non-uniform scale would make an ellipsoid)");
  }
  return ok_status();
}

}  // namespace

const char* to_string(ShapeKind kind) {
  switch (kind) {
    case ShapeKind::Sphere: return "sphere";
    case ShapeKind::Box: return "box";
    case ShapeKind::Capsule: return "capsule";
    case ShapeKind::Plane: return "plane";
    case ShapeKind::ConvexHull: return "convex hull";
    case ShapeKind::TriangleMesh: return "triangle mesh";
    case ShapeKind::HeightField: return "heightfield";
    case ShapeKind::Compound: return "compound";
  }
  return "unknown shape";
}

Status validate_shape_desc(const ShapeDesc& desc) {
  if (Status status = validate_scale(desc); !status) return status;
  switch (desc.kind) {
    case ShapeKind::Sphere:
      if (!std::isfinite(desc.radius) || desc.radius <= 0.0f) {
        return invalid("sphere radius must be finite and > 0");
      }
      return ok_status();
    case ShapeKind::Box:
      if (!finite3(desc.half_extents) || desc.half_extents.x <= 0.0f ||
          desc.half_extents.y <= 0.0f || desc.half_extents.z <= 0.0f) {
        return invalid("box half extents must be finite and > 0");
      }
      return ok_status();
    case ShapeKind::Capsule:
      if (!std::isfinite(desc.radius) || desc.radius <= 0.0f) {
        return invalid("capsule radius must be finite and > 0");
      }
      if (!std::isfinite(desc.half_height) || desc.half_height < 0.0f) {
        return invalid("capsule half height must be finite and >= 0");
      }
      return ok_status();
    case ShapeKind::Plane: {
      if (!finite3(desc.plane_normal) || !std::isfinite(desc.plane_offset)) {
        return invalid("plane normal and offset must be finite");
      }
      const double len2 = to_d(desc.plane_normal).dot(to_d(desc.plane_normal));
      if (!(len2 > 0.0) || !std::isfinite(len2)) {
        return invalid("plane normal must be non-zero");
      }
      return ok_status();
    }
    case ShapeKind::ConvexHull:
      if (desc.points.empty()) {
        return invalid("convex hull needs input points");
      }
      if (desc.points.size() > kMaxHullInputPoints) {
        return invalid("convex hull input exceeds " + std::to_string(kMaxHullInputPoints) +
                       " points");
      }
      for (const Vec3& p : desc.points) {
        if (!finite3(p)) return invalid("convex hull point is not finite");
      }
      return ok_status();
    case ShapeKind::TriangleMesh: {
      if (desc.dynamic_mesh) {
        return invalid(
            "dynamic triangle mesh is not supported; use convex decomposition "
            "(ADR-0012 section 6)");
      }
      if (desc.vertices.empty() || desc.triangles.empty()) {
        return invalid("triangle mesh needs vertices and triangles");
      }
      if (desc.vertices.size() > kMaxMeshVertices) {
        return invalid("triangle mesh exceeds vertex cap");
      }
      if (desc.triangles.size() > kMaxMeshTriangles) {
        return invalid("triangle mesh exceeds triangle cap");
      }
      for (const Vec3& v : desc.vertices) {
        if (!finite3(v)) return invalid("triangle mesh vertex is not finite");
      }
      for (const auto& tri : desc.triangles) {
        for (std::uint32_t index : tri) {
          if (index >= desc.vertices.size()) {
            return invalid("triangle mesh index out of range");
          }
        }
        const DVec3 a = to_d(desc.vertices[tri[0]]);
        const DVec3 b = to_d(desc.vertices[tri[1]]);
        const DVec3 c = to_d(desc.vertices[tri[2]]);
        if ((b - a).cross(c - a).length() == 0.0) {
          return invalid("triangle mesh contains a degenerate (zero-area) triangle");
        }
      }
      return ok_status();
    }
    case ShapeKind::HeightField: {
      if (desc.grid_nx < 2 || desc.grid_nz < 2) {
        return invalid("heightfield grid must be at least 2x2");
      }
      const std::size_t cells =
          static_cast<std::size_t>(desc.grid_nx) * desc.grid_nz;
      if (cells > kMaxHeightFieldCells) {
        return invalid("heightfield exceeds cell cap");
      }
      if (!std::isfinite(desc.cell_size) || desc.cell_size <= 0.0f) {
        return invalid("heightfield cell size must be finite and > 0");
      }
      if (desc.heights.size() != cells) {
        return invalid("heightfield heights count does not match grid dimensions");
      }
      for (float h : desc.heights) {
        if (!std::isfinite(h)) return invalid("heightfield height is not finite");
      }
      return ok_status();
    }
    case ShapeKind::Compound: {
      if (desc.children.empty()) {
        return invalid("compound shape needs at least one child");
      }
      if (desc.children.size() > kMaxCompoundChildren) {
        return invalid("compound shape exceeds child cap");
      }
      for (const CompoundChildDesc& child : desc.children) {
        if (!child.shape) return invalid("compound child shape is null");
        if (child.shape->kind == ShapeKind::Compound) {
          return invalid("nested compound shapes are not supported (one level)");
        }
        if (child.shape->kind == ShapeKind::Plane) {
          return invalid("plane shapes cannot be compound children (unbounded)");
        }
        if (!finite3(child.position)) {
          return invalid("compound child position is not finite");
        }
        const Quat& q = child.orientation;
        if (!std::isfinite(q.x) || !std::isfinite(q.y) || !std::isfinite(q.z) ||
            !std::isfinite(q.w) ||
            !(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w > 0.0f)) {
          return invalid("compound child orientation is not a valid quaternion");
        }
        if (Status status = validate_shape_desc(*child.shape); !status) return status;
      }
      return ok_status();
    }
  }
  return invalid("unknown shape kind");
}

// --- Canonical serialization -------------------------------------------

namespace {

struct ByteWriter {
  std::vector<std::uint8_t> out;
  void u32(std::uint32_t value) {
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
  }
  void f32(float value) {
    const float normalized = value + 0.0f;  // -0.0 -> 0.0
    std::uint32_t bits = 0;
    std::memcpy(&bits, &normalized, sizeof(bits));
    u32(bits);
  }
  void vec3(const Vec3& v) {
    f32(v.x);
    f32(v.y);
    f32(v.z);
  }
  void quat(const Quat& q) {
    f32(q.x);
    f32(q.y);
    f32(q.z);
    f32(q.w);
  }
};

void write_canonical(const ShapeDesc& desc, ByteWriter& writer) {
  writer.u32(static_cast<std::uint32_t>(desc.kind));
  writer.vec3(desc.scale);
  switch (desc.kind) {
    case ShapeKind::Sphere:
      writer.f32(desc.radius);
      break;
    case ShapeKind::Box:
      writer.vec3(desc.half_extents);
      break;
    case ShapeKind::Capsule:
      writer.f32(desc.radius);
      writer.f32(desc.half_height);
      break;
    case ShapeKind::Plane:
      writer.vec3(desc.plane_normal);
      writer.f32(desc.plane_offset);
      break;
    case ShapeKind::ConvexHull: {
      std::vector<Vec3> points;
      points.reserve(desc.points.size());
      for (const Vec3& p : desc.points) points.push_back(Vec3{p.x + 0.0f, p.y + 0.0f, p.z + 0.0f});
      std::sort(points.begin(), points.end(), [](const Vec3& a, const Vec3& b) {
        if (a.x != b.x) return a.x < b.x;
        if (a.y != b.y) return a.y < b.y;
        return a.z < b.z;
      });
      points.erase(std::unique(points.begin(), points.end(),
                               [](const Vec3& a, const Vec3& b) {
                                 return a.x == b.x && a.y == b.y && a.z == b.z;
                               }),
                   points.end());
      writer.u32(static_cast<std::uint32_t>(points.size()));
      for (const Vec3& p : points) writer.vec3(p);
      break;
    }
    case ShapeKind::TriangleMesh:
      writer.u32(static_cast<std::uint32_t>(desc.vertices.size()));
      for (const Vec3& v : desc.vertices) writer.vec3(v);
      writer.u32(static_cast<std::uint32_t>(desc.triangles.size()));
      for (const auto& tri : desc.triangles) {
        writer.u32(tri[0]);
        writer.u32(tri[1]);
        writer.u32(tri[2]);
      }
      writer.out.push_back(desc.dynamic_mesh ? 1 : 0);
      break;
    case ShapeKind::HeightField:
      writer.u32(desc.grid_nx);
      writer.u32(desc.grid_nz);
      writer.f32(desc.cell_size);
      for (float h : desc.heights) writer.f32(h);
      break;
    case ShapeKind::Compound:
      writer.u32(static_cast<std::uint32_t>(desc.children.size()));
      for (const CompoundChildDesc& child : desc.children) {
        ByteWriter child_writer;
        if (child.shape) write_canonical(*child.shape, child_writer);
        writer.u32(static_cast<std::uint32_t>(child_writer.out.size()));
        writer.out.insert(writer.out.end(), child_writer.out.begin(), child_writer.out.end());
        writer.vec3(child.position);
        writer.quat(child.orientation);
      }
      break;
  }
}

}  // namespace

std::vector<std::uint8_t> canonical_shape_bytes(const ShapeDesc& desc) {
  ByteWriter writer;
  writer.out = {'W', 'F', 'S', 'H'};
  write_canonical(desc, writer);
  return writer.out;
}

std::array<std::uint8_t, 32> shape_content_hash(const ShapeDesc& desc) {
  const std::vector<std::uint8_t> bytes = canonical_shape_bytes(desc);
  const Sha256Digest digest = sha256(bytes.data(), bytes.size());
  std::array<std::uint8_t, 32> hash{};
  std::memcpy(hash.data(), digest.bytes, hash.size());
  return hash;
}

void CookedShape::accounted_bytes(std::size_t& geometry_bytes, std::size_t& bvh_bytes,
                                  std::unordered_set<const CookedShape*>* visited) const {
  if (visited != nullptr) {
    if (visited->find(this) != visited->end()) return;
    visited->insert(this);
  }
  geometry_bytes += sizeof(CookedShape);
  geometry_bytes += hull_vertices.capacity() * sizeof(Vec3);
  geometry_bytes += hull_faces.capacity() * sizeof(HullFace);
  geometry_bytes += mesh_vertices.capacity() * sizeof(Vec3);
  geometry_bytes += mesh_triangles.capacity() * sizeof(std::array<std::uint32_t, 3>);
  geometry_bytes += heights.capacity() * sizeof(float);
  geometry_bytes += heightfield_tiles.capacity() * sizeof(HeightfieldTile);
  geometry_bytes += children.capacity() * sizeof(CookedCompoundChild);
  bvh_bytes += mesh_bvh.capacity() * sizeof(MeshBvhNode);
  bvh_bytes += mesh_bvh_triangles.capacity() * sizeof(std::uint32_t);
  for (const CookedCompoundChild& child : children) {
    if (child.shape) child.shape->accounted_bytes(geometry_bytes, bvh_bytes, visited);
  }
}

std::size_t CookedShape::estimated_bytes() const {
  std::size_t bytes = sizeof(CookedShape);
  bytes += hull_vertices.size() * sizeof(Vec3);
  bytes += hull_faces.size() * sizeof(HullFace);
  bytes += mesh_vertices.size() * sizeof(Vec3);
  bytes += mesh_triangles.size() * sizeof(std::array<std::uint32_t, 3>);
  bytes += mesh_bvh.size() * sizeof(MeshBvhNode);
  bytes += mesh_bvh_triangles.size() * sizeof(std::uint32_t);
  bytes += heights.size() * sizeof(float);
  bytes += heightfield_tiles.size() * sizeof(HeightfieldTile);
  for (const CookedCompoundChild& child : children) {
    bytes += sizeof(CookedCompoundChild);
    if (child.shape) bytes += child.shape->estimated_bytes();
  }
  return bytes;
}

// --- Cooking -------------------------------------------------------------

namespace {

Result<std::shared_ptr<const CookedShape>> cook_sphere(const ShapeDesc& desc) {
  auto shape = std::make_shared<CookedShape>();
  shape->kind = ShapeKind::Sphere;
  const double r = static_cast<double>(desc.radius) * desc.scale.x;
  shape->radius = static_cast<float>(r);
  shape->bounds.min = Vec3{-static_cast<float>(r), -static_cast<float>(r),
                           -static_cast<float>(r)};
  shape->bounds.max = Vec3{static_cast<float>(r), static_cast<float>(r),
                           static_cast<float>(r)};
  shape->bounds.sphere_center = Vec3{};
  shape->bounds.sphere_radius = static_cast<float>(r);
  shape->bounds.finite = true;
  const double volume = 4.0 / 3.0 * kPi * r * r * r;
  const double inertia = 0.4 * volume * r * r;  // unit density: m = volume
  shape->mass = make_mass(volume, DVec3{}, DSym3{inertia, inertia, inertia, 0, 0, 0});
  if (Status status = check_extent_cap(shape->bounds, shape->kind); !status) {
    return status.error();
  }
  return std::shared_ptr<const CookedShape>(shape);
}

Result<std::shared_ptr<const CookedShape>> cook_box(const ShapeDesc& desc) {
  auto shape = std::make_shared<CookedShape>();
  shape->kind = ShapeKind::Box;
  const DVec3 half{static_cast<double>(desc.half_extents.x) * desc.scale.x,
                   static_cast<double>(desc.half_extents.y) * desc.scale.y,
                   static_cast<double>(desc.half_extents.z) * desc.scale.z};
  shape->half_extents = to_f(half);
  shape->bounds.min = to_f(half * -1.0);
  shape->bounds.max = to_f(half);
  shape->bounds.sphere_center = Vec3{};
  shape->bounds.sphere_radius = static_cast<float>(half.length());
  shape->bounds.finite = true;
  const double volume = 8.0 * half.x * half.y * half.z;
  DSym3 inertia;
  inertia.xx = volume * (half.y * half.y + half.z * half.z) / 3.0;
  inertia.yy = volume * (half.x * half.x + half.z * half.z) / 3.0;
  inertia.zz = volume * (half.x * half.x + half.y * half.y) / 3.0;
  shape->mass = make_mass(volume, DVec3{}, inertia);
  if (Status status = check_extent_cap(shape->bounds, shape->kind); !status) {
    return status.error();
  }
  return std::shared_ptr<const CookedShape>(shape);
}

Result<std::shared_ptr<const CookedShape>> cook_capsule(const ShapeDesc& desc) {
  auto shape = std::make_shared<CookedShape>();
  shape->kind = ShapeKind::Capsule;
  const double s = desc.scale.x;
  const double r = static_cast<double>(desc.radius) * s;
  const double hh = static_cast<double>(desc.half_height) * s;
  shape->radius = static_cast<float>(r);
  shape->half_height = static_cast<float>(hh);
  shape->bounds.min = Vec3{-static_cast<float>(r), -static_cast<float>(hh + r),
                           -static_cast<float>(r)};
  shape->bounds.max = Vec3{static_cast<float>(r), static_cast<float>(hh + r),
                           static_cast<float>(r)};
  shape->bounds.sphere_center = Vec3{};
  shape->bounds.sphere_radius = static_cast<float>(hh + r);
  shape->bounds.finite = true;
  // Cylinder (height 2*hh) + two hemispheres, unit density.
  const double m_cyl = kPi * r * r * (2.0 * hh);
  const double m_hemi = 2.0 / 3.0 * kPi * r * r * r;
  const double volume = m_cyl + 2.0 * m_hemi;
  const double i_yy = m_cyl * r * r / 2.0 + 2.0 * (0.4 * m_hemi * r * r);
  const double i_xx_cyl = m_cyl * (r * r / 4.0 + hh * hh / 3.0);
  const double i_xx_hemi = 0.4 * m_hemi * r * r + m_hemi * hh * (hh + 0.75 * r);
  const double i_xx = i_xx_cyl + 2.0 * i_xx_hemi;
  shape->mass = make_mass(volume, DVec3{}, DSym3{i_xx, i_yy, i_xx, 0, 0, 0});
  if (Status status = check_extent_cap(shape->bounds, shape->kind); !status) {
    return status.error();
  }
  return std::shared_ptr<const CookedShape>(shape);
}

Result<std::shared_ptr<const CookedShape>> cook_plane(const ShapeDesc& desc) {
  auto shape = std::make_shared<CookedShape>();
  shape->kind = ShapeKind::Plane;
  DVec3 n = to_d(desc.plane_normal);
  const double len = n.length();
  n = n * (1.0 / len);
  double offset = static_cast<double>(desc.plane_offset) / len;
  // Bake scale: (S^-1 n).p = offset, then renormalize.
  const DVec3 m{n.x / desc.scale.x, n.y / desc.scale.y, n.z / desc.scale.z};
  const double m_len = m.length();
  shape->plane_normal = to_f(m * (1.0 / m_len));
  shape->plane_offset = static_cast<float>(offset / m_len);
  shape->bounds.finite = false;
  shape->bounds.sphere_radius = std::numeric_limits<float>::infinity();
  shape->mass.valid = false;
  return std::shared_ptr<const CookedShape>(shape);
}

Result<std::shared_ptr<const CookedShape>> cook_hull(
    const ShapeDesc& desc, const std::atomic<bool>* cancel_flag,
    const ShapeCookOptions& options) {
  std::vector<Vec3> scaled;
  scaled.reserve(desc.points.size());
  for (const Vec3& p : desc.points) {
    scaled.push_back(to_f(DVec3{static_cast<double>(p.x) * desc.scale.x,
                                static_cast<double>(p.y) * desc.scale.y,
                                static_cast<double>(p.z) * desc.scale.z}));
  }
  detail::HullCookOptions hull_options;
  hull_options.internal_parallel = options.hull_internal_parallel;
  hull_options.min_points = options.hull_min_points;
  hull_options.job_system = options.job_system;
  hull_options.degree = options.hull_degree;
  hull_options.stats = options.hull_stats;
  hull_options.perf_gate = options.hull_perf_gate;
  hull_options.partition_delay_ms = options.hull_partition_delay_ms;
  auto built = detail::build_convex_hull(scaled, cancel_flag, hull_options);
  if (!built) return built.error();
  auto shape = std::make_shared<CookedShape>();
  shape->kind = ShapeKind::ConvexHull;
  shape->hull_vertices = built.value().vertices;
  shape->hull_faces = built.value().faces;
  std::vector<DVec3> dpoints;
  dpoints.reserve(shape->hull_vertices.size());
  for (const Vec3& v : shape->hull_vertices) dpoints.push_back(to_d(v));
  shape->bounds = bounds_from_points(dpoints);
  if (Status status = check_extent_cap(shape->bounds, shape->kind); !status) {
    return status.error();
  }
  // Polyhedron mass properties by tetrahedron decomposition.
  double volume = 0.0;
  DVec3 first_moment{};
  DSym3 second_moment;
  for (const HullFace& face : shape->hull_faces) {
    const DVec3 a = dpoints[face.vertices[0]];
    const DVec3 b = dpoints[face.vertices[1]];
    const DVec3 c = dpoints[face.vertices[2]];
    const double det = a.dot(b.cross(c));
    volume += det / 6.0;
    first_moment = first_moment + (a + b + c) * (det / 24.0);
    DSym3 s = add(add(outer(a, a), outer(b, b)), outer(c, c));
    s = add(s, outer(a + b + c, a + b + c));
    second_moment = add(second_moment, scale_sym(s, det / 120.0));
  }
  if (!(volume > 0.0) || !std::isfinite(volume)) {
    return make_error(ErrorCode::Internal, "convex hull mass integration failed");
  }
  const DVec3 com = first_moment * (1.0 / volume);
  DSym3 inertia = inertia_from_second_moment(second_moment);
  inertia = add(inertia, scale_sym(parallel_axis(volume, com), -1.0));
  shape->mass = make_mass(volume, com, inertia);
  return std::shared_ptr<const CookedShape>(shape);
}

// --- Triangle-mesh BVH builders (TD-M5-002-03) ---------------------------
//
// Binned SAH is the preferred builder; median split is the
// deterministic fallback (per node when SAH finds no paying
// split, and whole-tree when SAH validation fails). Both builders
// emit the same node layout and are validated before use.

struct BvhBuilderState {
  const std::vector<Vec3>& vertices;
  const std::vector<std::array<std::uint32_t, 3>>& triangles;
  std::vector<DVec3> tri_lo;
  std::vector<DVec3> tri_hi;
  std::vector<DVec3> centroids;
  detail::MeshBvhBuildResult result;
  const std::atomic<bool>* cancel_flag = nullptr;
  bool cancelled = false;

  void prepare() {
    tri_lo.resize(triangles.size());
    tri_hi.resize(triangles.size());
    centroids.resize(triangles.size());
    for (std::size_t i = 0; i < triangles.size(); ++i) {
      DVec3 lo = to_d(vertices[triangles[i][0]]);
      DVec3 hi = lo;
      DVec3 sum = lo;
      for (int k = 1; k < 3; ++k) {
        const DVec3 v = to_d(vertices[triangles[i][k]]);
        lo.x = std::min(lo.x, v.x);
        lo.y = std::min(lo.y, v.y);
        lo.z = std::min(lo.z, v.z);
        hi.x = std::max(hi.x, v.x);
        hi.y = std::max(hi.y, v.y);
        hi.z = std::max(hi.z, v.z);
        sum = sum + v;
      }
      tri_lo[i] = lo;
      tri_hi[i] = hi;
      centroids[i] = sum * (1.0 / 3.0);
    }
    result.triangle_order.resize(triangles.size());
    for (std::uint32_t i = 0; i < triangles.size(); ++i) result.triangle_order[i] = i;
  }

  bool check_cancel() {
    if (!cancelled && (result.nodes.size() & 1023) == 0 &&
        cancel_requested(cancel_flag)) {
      cancelled = true;
    }
    return cancelled;
  }

  static double surface_area(const DVec3& lo, const DVec3& hi) {
    const double dx = hi.x - lo.x;
    const double dy = hi.y - lo.y;
    const double dz = hi.z - lo.z;
    if (!(dx >= 0.0) || !(dy >= 0.0) || !(dz >= 0.0)) return 0.0;
    return 2.0 * (dx * dy + dy * dz + dz * dx);
  }

  static double axis_value(const DVec3& v, int axis) {
    return axis == 0 ? v.x : (axis == 1 ? v.y : v.z);
  }

  // Median split of order[first, first+count); returns left count.
  // Deterministic: nth_element with (centroid, triangle index)
  // ordering. Returns 0 when no split is possible (all centroids
  // equal on every axis).
  std::uint32_t median_split(std::uint32_t first, std::uint32_t count,
                             const DVec3& centroid_lo, const DVec3& centroid_hi) {
    const DVec3 extent = centroid_hi - centroid_lo;
    const int axis = (extent.x >= extent.y && extent.x >= extent.z)
                         ? 0
                         : (extent.y >= extent.z ? 1 : 2);
    if (!(axis_value(extent, axis) > 0.0)) return 0;
    const std::uint32_t mid = first + count / 2;
    std::nth_element(result.triangle_order.begin() + first,
                     result.triangle_order.begin() + mid,
                     result.triangle_order.begin() + first + count,
                     [&](std::uint32_t a, std::uint32_t b) {
                       const double ca = axis_value(centroids[a], axis);
                       const double cb = axis_value(centroids[b], axis);
                       if (ca != cb) return ca < cb;
                       return a < b;
                     });
    return mid - first;
  }

  std::uint32_t build_range(std::uint32_t first, std::uint32_t count, int depth,
                            bool use_sah) {
    if (check_cancel()) return 0;
    result.max_depth = std::max(result.max_depth, depth);
    DVec3 lo = tri_lo[result.triangle_order[first]];
    DVec3 hi = tri_hi[result.triangle_order[first]];
    DVec3 centroid_lo = centroids[result.triangle_order[first]];
    DVec3 centroid_hi = centroid_lo;
    for (std::uint32_t i = first + 1; i < first + count; ++i) {
      const std::uint32_t tri = result.triangle_order[i];
      lo.x = std::min(lo.x, tri_lo[tri].x);
      lo.y = std::min(lo.y, tri_lo[tri].y);
      lo.z = std::min(lo.z, tri_lo[tri].z);
      hi.x = std::max(hi.x, tri_hi[tri].x);
      hi.y = std::max(hi.y, tri_hi[tri].y);
      hi.z = std::max(hi.z, tri_hi[tri].z);
      centroid_lo.x = std::min(centroid_lo.x, centroids[tri].x);
      centroid_lo.y = std::min(centroid_lo.y, centroids[tri].y);
      centroid_lo.z = std::min(centroid_lo.z, centroids[tri].z);
      centroid_hi.x = std::max(centroid_hi.x, centroids[tri].x);
      centroid_hi.y = std::max(centroid_hi.y, centroids[tri].y);
      centroid_hi.z = std::max(centroid_hi.z, centroids[tri].z);
    }
    const std::uint32_t node_index = static_cast<std::uint32_t>(result.nodes.size());
    result.nodes.push_back(MeshBvhNode{});
    result.nodes[node_index].min = to_f(lo);
    result.nodes[node_index].max = to_f(hi);

    auto make_leaf = [&]() {
      MeshBvhNode& leaf = result.nodes[node_index];
      leaf.left = 0;
      leaf.right = 0;
      leaf.first = first;
      leaf.count = count;
      return node_index;
    };
    if (count <= kMeshBvhLeafMaxTriangles || depth >= kMeshBvhMaxDepth) {
      return make_leaf();
    }

    std::uint32_t left_count = 0;
    bool split_by_sah = false;
    if (use_sah) {
      constexpr int kBins = 16;
      const double parent_area = surface_area(lo, hi);
      double best_cost = std::numeric_limits<double>::max();
      int best_axis = -1;
      int best_bin = -1;
      const DVec3 extent = centroid_hi - centroid_lo;
      for (int axis = 0; axis < 3; ++axis) {
        const double axis_extent = axis_value(extent, axis);
        if (!(axis_extent > 0.0)) continue;
        const double axis_min = axis_value(centroid_lo, axis);
        struct Bin {
          std::uint32_t count = 0;
          DVec3 lo{};
          DVec3 hi{};
          bool empty = true;
        };
        Bin bins[kBins];
        for (std::uint32_t i = first; i < first + count; ++i) {
          const std::uint32_t tri = result.triangle_order[i];
          int bin = static_cast<int>((axis_value(centroids[tri], axis) - axis_min) /
                                     axis_extent * kBins);
          bin = std::min(kBins - 1, std::max(0, bin));
          Bin& b = bins[bin];
          if (b.empty) {
            b.lo = tri_lo[tri];
            b.hi = tri_hi[tri];
            b.empty = false;
          } else {
            b.lo.x = std::min(b.lo.x, tri_lo[tri].x);
            b.lo.y = std::min(b.lo.y, tri_lo[tri].y);
            b.lo.z = std::min(b.lo.z, tri_lo[tri].z);
            b.hi.x = std::max(b.hi.x, tri_hi[tri].x);
            b.hi.y = std::max(b.hi.y, tri_hi[tri].y);
            b.hi.z = std::max(b.hi.z, tri_hi[tri].z);
          }
          b.count += 1;
        }
        std::uint32_t left_counts[kBins];
        double left_areas[kBins];
        std::uint32_t running = 0;
        DVec3 running_lo{};
        DVec3 running_hi{};
        bool running_empty = true;
        for (int b = 0; b < kBins; ++b) {
          running += bins[b].count;
          if (!bins[b].empty) {
            if (running_empty) {
              running_lo = bins[b].lo;
              running_hi = bins[b].hi;
              running_empty = false;
            } else {
              running_lo.x = std::min(running_lo.x, bins[b].lo.x);
              running_lo.y = std::min(running_lo.y, bins[b].lo.y);
              running_lo.z = std::min(running_lo.z, bins[b].lo.z);
              running_hi.x = std::max(running_hi.x, bins[b].hi.x);
              running_hi.y = std::max(running_hi.y, bins[b].hi.y);
              running_hi.z = std::max(running_hi.z, bins[b].hi.z);
            }
          }
          left_counts[b] = running;
          left_areas[b] = running_empty ? 0.0 : surface_area(running_lo, running_hi);
        }
        running = 0;
        running_empty = true;
        for (int b = kBins - 1; b > 0; --b) {
          running += bins[b].count;
          if (!bins[b].empty) {
            if (running_empty) {
              running_lo = bins[b].lo;
              running_hi = bins[b].hi;
              running_empty = false;
            } else {
              running_lo.x = std::min(running_lo.x, bins[b].lo.x);
              running_lo.y = std::min(running_lo.y, bins[b].lo.y);
              running_lo.z = std::min(running_lo.z, bins[b].lo.z);
              running_hi.x = std::max(running_hi.x, bins[b].hi.x);
              running_hi.y = std::max(running_hi.y, bins[b].hi.y);
              running_hi.z = std::max(running_hi.z, bins[b].hi.z);
            }
          }
          const std::uint32_t lc = left_counts[b - 1];
          const std::uint32_t rc = running;
          if (lc == 0 || rc == 0) continue;
          const double cost = left_areas[b - 1] * lc +
                              (running_empty ? 0.0 : surface_area(running_lo, running_hi)) * rc;
          if (cost < best_cost) {
            best_cost = cost;
            best_axis = axis;
            best_bin = b;
          }
        }
      }
      if (best_axis >= 0 && best_cost < parent_area * static_cast<double>(count)) {
        const double axis_min = axis_value(centroid_lo, best_axis);
        const double axis_extent = axis_value(extent, best_axis);
        const double split_value =
            axis_min + axis_extent * (static_cast<double>(best_bin) / kBins);
        auto begin = result.triangle_order.begin() + first;
        auto end = begin + count;
        auto mid = std::partition(begin, end, [&](std::uint32_t tri) {
          return axis_value(centroids[tri], best_axis) < split_value;
        });
        left_count = static_cast<std::uint32_t>(mid - begin);
        split_by_sah = left_count > 0 && left_count < count;
      }
    }
    if (!split_by_sah) {
      left_count = median_split(first, count, centroid_lo, centroid_hi);
      if (use_sah) result.fallback_count += 1;
      if (left_count == 0 || left_count >= count) return make_leaf();
    }
    const std::uint32_t left = build_range(first, left_count, depth + 1, use_sah);
    if (cancelled) return node_index;
    const std::uint32_t right =
        build_range(first + left_count, count - left_count, depth + 1, use_sah);
    if (cancelled) return node_index;
    MeshBvhNode& internal = result.nodes[node_index];
    internal.left = left;
    internal.right = right;
    internal.first = 0;
    internal.count = 0;
    return node_index;
  }
};

Result<detail::MeshBvhBuildResult> build_mesh_bvh_impl(
    const std::vector<Vec3>& vertices,
    const std::vector<std::array<std::uint32_t, 3>>& triangles, bool use_sah,
    const std::atomic<bool>* cancel_flag) {
  BvhBuilderState state{vertices, triangles, {}, {}, {}, {}, cancel_flag, false};
  state.result.builder =
      use_sah ? MeshBvhBuilder::BinnedSah : MeshBvhBuilder::MedianSplitFallback;
  state.prepare();
  if (!triangles.empty()) {
    (void)state.build_range(0, static_cast<std::uint32_t>(triangles.size()), 0, use_sah);
  }
  if (state.cancelled) return cancelled_error().error();
  return std::move(state.result);
}

Result<std::shared_ptr<const CookedShape>> cook_mesh(
    const ShapeDesc& desc, const std::atomic<bool>* cancel_flag) {
  auto shape = std::make_shared<CookedShape>();
  shape->kind = ShapeKind::TriangleMesh;
  std::vector<DVec3> dvertices;
  dvertices.reserve(desc.vertices.size());
  shape->mesh_vertices.reserve(desc.vertices.size());
  for (const Vec3& v : desc.vertices) {
    const DVec3 scaled{static_cast<double>(v.x) * desc.scale.x,
                       static_cast<double>(v.y) * desc.scale.y,
                       static_cast<double>(v.z) * desc.scale.z};
    dvertices.push_back(scaled);
    shape->mesh_vertices.push_back(to_f(scaled));
  }
  shape->mesh_triangles = desc.triangles;
  shape->bounds = bounds_from_points(dvertices);
  if (Status status = check_extent_cap(shape->bounds, shape->kind); !status) {
    return status.error();
  }
  // Binned SAH preferred; deterministic median fallback when SAH
  // validation fails (TD-M5-002-03). An invalid BVH is never
  // published: median validation failure is a named cook error.
  auto sah = build_mesh_bvh_impl(shape->mesh_vertices, shape->mesh_triangles,
                                 /*use_sah=*/true, cancel_flag);
  if (!sah) return sah.error();
  detail::MeshBvhBuildResult bvh = std::move(sah.value());
  if (Status status = detail::validate_mesh_bvh(shape->mesh_vertices, shape->mesh_triangles,
                                                bvh);
      !status) {
    auto median = build_mesh_bvh_impl(shape->mesh_vertices, shape->mesh_triangles,
                                      /*use_sah=*/false, cancel_flag);
    if (!median) return median.error();
    bvh = std::move(median.value());
    bvh.builder = MeshBvhBuilder::MedianSplitFallback;
    bvh.fallback_count += 1;
    if (Status median_status = detail::validate_mesh_bvh(
            shape->mesh_vertices, shape->mesh_triangles, bvh);
        !median_status) {
      return median_status.error();
    }
  }
  shape->mesh_bvh = std::move(bvh.nodes);
  shape->mesh_bvh_triangles = std::move(bvh.triangle_order);
  shape->mesh_bvh_builder = bvh.builder;
  shape->mesh_bvh_depth = bvh.max_depth;
  shape->mesh_bvh_fallback_count = bvh.fallback_count;
  shape->mass.valid = false;  // surface shape: static/kinematic only
  return std::shared_ptr<const CookedShape>(shape);
}

Result<std::shared_ptr<const CookedShape>> cook_heightfield(const ShapeDesc& desc) {
  auto shape = std::make_shared<CookedShape>();
  shape->kind = ShapeKind::HeightField;
  shape->grid_nx = desc.grid_nx;
  shape->grid_nz = desc.grid_nz;
  shape->cell_size = static_cast<float>(static_cast<double>(desc.cell_size) * desc.scale.x);
  shape->cell_size_z = static_cast<float>(static_cast<double>(desc.cell_size) * desc.scale.z);
  shape->heights.reserve(desc.heights.size());
  double min_h = std::numeric_limits<double>::max();
  double max_h = std::numeric_limits<double>::lowest();
  for (float h : desc.heights) {
    const double scaled = static_cast<double>(h) * desc.scale.y;
    shape->heights.push_back(static_cast<float>(scaled));
    min_h = std::min(min_h, scaled);
    max_h = std::max(max_h, scaled);
  }
  const double span_x = static_cast<double>(desc.grid_nx - 1) * shape->cell_size;
  const double span_z = static_cast<double>(desc.grid_nz - 1) * shape->cell_size_z;
  shape->bounds.min = Vec3{0.0f, static_cast<float>(min_h), 0.0f};
  shape->bounds.max = Vec3{static_cast<float>(span_x), static_cast<float>(max_h),
                           static_cast<float>(span_z)};
  // Cook-time tile AABB hierarchy (TD-M5-002-02): exact local
  // bounds per 16x16 tile for branch-and-bound world bounds.
  {
    const std::uint32_t tiles_x =
        (shape->grid_nx + kHeightfieldTileSize - 1) / kHeightfieldTileSize;
    const std::uint32_t tiles_z =
        (shape->grid_nz + kHeightfieldTileSize - 1) / kHeightfieldTileSize;
    shape->heightfield_tiles.reserve(static_cast<std::size_t>(tiles_x) * tiles_z);
    for (std::uint32_t tz = 0; tz < tiles_z; ++tz) {
      for (std::uint32_t tx = 0; tx < tiles_x; ++tx) {
        HeightfieldTile tile;
        tile.gx0 = tx * kHeightfieldTileSize;
        tile.gz0 = tz * kHeightfieldTileSize;
        tile.gx1 = std::min(shape->grid_nx, tile.gx0 + kHeightfieldTileSize);
        tile.gz1 = std::min(shape->grid_nz, tile.gz0 + kHeightfieldTileSize);
        DVec3 lo{std::numeric_limits<double>::max(), std::numeric_limits<double>::max(),
                 std::numeric_limits<double>::max()};
        DVec3 hi{-std::numeric_limits<double>::max(), -std::numeric_limits<double>::max(),
                 -std::numeric_limits<double>::max()};
        for (std::uint32_t gz = tile.gz0; gz < tile.gz1; ++gz) {
          for (std::uint32_t gx = tile.gx0; gx < tile.gx1; ++gx) {
            const DVec3 v{static_cast<double>(gx) * shape->cell_size,
                          shape->heights[static_cast<std::size_t>(gz) * shape->grid_nx + gx],
                          static_cast<double>(gz) * shape->cell_size_z};
            lo.x = std::min(lo.x, v.x);
            lo.y = std::min(lo.y, v.y);
            lo.z = std::min(lo.z, v.z);
            hi.x = std::max(hi.x, v.x);
            hi.y = std::max(hi.y, v.y);
            hi.z = std::max(hi.z, v.z);
          }
        }
        // Expand slightly so float storage can never make the
        // tile bound under-cover a vertex (branch-and-bound
        // validity); exactness comes from the vertex scans.
        const double pad = 1e-3 + 1e-6 * std::max({std::abs(lo.x), std::abs(lo.y),
                                                    std::abs(lo.z), std::abs(hi.x),
                                                    std::abs(hi.y), std::abs(hi.z)});
        tile.local_min = to_f(lo - DVec3{pad, pad, pad});
        tile.local_max = to_f(hi + DVec3{pad, pad, pad});
        shape->heightfield_tiles.push_back(tile);
      }
    }
  }
  const DVec3 center{span_x * 0.5, (min_h + max_h) * 0.5, span_z * 0.5};
  shape->bounds.sphere_center = to_f(center);
  shape->bounds.sphere_radius =
      static_cast<float>(DVec3{span_x, max_h - min_h, span_z}.length() * 0.5);
  shape->bounds.finite = true;
  if (Status status = check_extent_cap(shape->bounds, shape->kind); !status) {
    return status.error();
  }
  shape->mass.valid = false;
  return std::shared_ptr<const CookedShape>(shape);
}

Result<std::shared_ptr<const CookedShape>> cook_compound(
    const ShapeDesc& desc, const std::atomic<bool>* cancel_flag,
    const ShapeCookOptions& options) {
  auto shape = std::make_shared<CookedShape>();
  shape->kind = ShapeKind::Compound;
  bool all_mass_valid = true;
  double total_volume = 0.0;
  DVec3 weighted_com{};
  struct ChildMass {
    DVec3 com_world;  // child COM in compound space
    DSym3 inertia_com;
    double volume;
  };
  std::vector<ChildMass> child_masses;
  DVec3 lo{};
  DVec3 hi{};
  bool first = true;
  for (const CompoundChildDesc& child : desc.children) {
    if (cancel_requested(cancel_flag)) return cancelled_error().error();
    ShapeDesc effective = *child.shape;
    effective.scale = Vec3{child.shape->scale.x * desc.scale.x,
                           child.shape->scale.y * desc.scale.y,
                           child.shape->scale.z * desc.scale.z};
    auto cooked_child = cook_shape(effective, cancel_flag, options);
    if (!cooked_child) return cooked_child.error();
    const DVec3 child_pos{static_cast<double>(child.position.x) * desc.scale.x,
                          static_cast<double>(child.position.y) * desc.scale.y,
                          static_cast<double>(child.position.z) * desc.scale.z};
    CookedCompoundChild cooked;
    cooked.shape = cooked_child.value();
    cooked.position = to_f(child_pos);
    cooked.orientation = child.orientation.normalized();
    shape->children.push_back(cooked);
    auto child_bounds = shape_world_bounds(*cooked.shape, cooked.position, cooked.orientation);
    if (!child_bounds) return child_bounds.error();  // e.g. plane child: unbounded
    const DVec3 cmin = to_d(child_bounds.value().min);
    const DVec3 cmax = to_d(child_bounds.value().max);
    if (first) {
      lo = cmin;
      hi = cmax;
      first = false;
    } else {
      lo.x = std::min(lo.x, cmin.x);
      lo.y = std::min(lo.y, cmin.y);
      lo.z = std::min(lo.z, cmin.z);
      hi.x = std::max(hi.x, cmax.x);
      hi.y = std::max(hi.y, cmax.y);
      hi.z = std::max(hi.z, cmax.z);
    }
    if (cooked.shape->mass.valid) {
      const DMat3 r = rotation_of(cooked.orientation);
      const DVec3 com_world = child_pos + apply(r, to_d(cooked.shape->mass.center_of_mass));
      const auto& inertia = cooked.shape->mass.inertia;
      const DSym3 child_inertia{inertia[0], inertia[1], inertia[2],
                                inertia[3], inertia[4], inertia[5]};
      child_masses.push_back(
          ChildMass{com_world, rotate_sym(child_inertia, r), cooked.shape->mass.volume});
      total_volume += cooked.shape->mass.volume;
      weighted_com = weighted_com + com_world * cooked.shape->mass.volume;
    } else {
      all_mass_valid = false;
    }
  }
  shape->bounds.min = to_f(lo);
  shape->bounds.max = to_f(hi);
  const DVec3 center = (lo + hi) * 0.5;
  shape->bounds.sphere_center = to_f(center);
  shape->bounds.sphere_radius = static_cast<float>((hi - lo).length() * 0.5);
  shape->bounds.finite = true;
  if (Status status = check_extent_cap(shape->bounds, shape->kind); !status) {
    return status.error();
  }
  if (all_mass_valid && total_volume > 0.0) {
    const DVec3 com = weighted_com * (1.0 / total_volume);
    DSym3 inertia;
    for (const ChildMass& child : child_masses) {
      inertia = add(inertia, child.inertia_com);
      inertia = add(inertia, parallel_axis(child.volume, child.com_world - com));
    }
    shape->mass = make_mass(total_volume, com, inertia);
  }
  return std::shared_ptr<const CookedShape>(shape);
}

}  // namespace

const char* to_string(MeshBvhBuilder builder) {
  switch (builder) {
    case MeshBvhBuilder::BinnedSah: return "binned-sah";
    case MeshBvhBuilder::MedianSplitFallback: return "median-split-fallback";
  }
  return "unknown";
}

namespace detail {

Result<MeshBvhBuildResult> build_mesh_bvh_sah(
    const std::vector<Vec3>& vertices,
    const std::vector<std::array<std::uint32_t, 3>>& triangles,
    const std::atomic<bool>* cancel_flag) {
  return build_mesh_bvh_impl(vertices, triangles, /*use_sah=*/true, cancel_flag);
}

Result<MeshBvhBuildResult> build_mesh_bvh_median(
    const std::vector<Vec3>& vertices,
    const std::vector<std::array<std::uint32_t, 3>>& triangles,
    const std::atomic<bool>* cancel_flag) {
  return build_mesh_bvh_impl(vertices, triangles, /*use_sah=*/false, cancel_flag);
}

Status validate_mesh_bvh(const std::vector<Vec3>& vertices,
                         const std::vector<std::array<std::uint32_t, 3>>& triangles,
                         const MeshBvhBuildResult& bvh) {
  auto fail = [](const char* message) {
    return make_error(ErrorCode::Internal, message);
  };
  if (bvh.triangle_order.size() != triangles.size()) {
    return fail("mesh BVH triangle order size does not match triangle count");
  }
  std::vector<char> seen(triangles.size(), 0);
  for (std::uint32_t tri : bvh.triangle_order) {
    if (tri >= triangles.size() || seen[tri]) {
      return fail("mesh BVH triangle order is not a permutation");
    }
    seen[tri] = 1;
  }
  if (triangles.empty()) {
    if (!bvh.nodes.empty()) return fail("mesh BVH has nodes for an empty mesh");
    return ok_status();
  }
  if (bvh.nodes.empty()) return fail("mesh BVH has no nodes for a non-empty mesh");
  std::vector<char> covered(triangles.size(), 0);
  std::vector<char> visited(bvh.nodes.size(), 0);
  int max_depth = 0;
  std::vector<std::pair<std::uint32_t, int>> stack{{0, 0}};
  while (!stack.empty()) {
    const auto [index, depth] = stack.back();
    stack.pop_back();
    if (index >= bvh.nodes.size()) return fail("mesh BVH child index out of range");
    if (visited[index]) return fail("mesh BVH node visited twice (not a tree)");
    visited[index] = 1;
    max_depth = std::max(max_depth, depth);
    if (depth > kMeshBvhMaxDepth) return fail("mesh BVH exceeds depth cap");
    const MeshBvhNode& node = bvh.nodes[index];
    if (!finite3(node.min) || !finite3(node.max) || node.min.x > node.max.x ||
        node.min.y > node.max.y || node.min.z > node.max.z) {
      return fail("mesh BVH node bounds are invalid");
    }
    if (node.count > 0) {
      if (node.first + node.count > bvh.triangle_order.size()) {
        return fail("mesh BVH leaf range out of bounds");
      }
      for (std::uint32_t i = node.first; i < node.first + node.count; ++i) {
        const std::uint32_t tri = bvh.triangle_order[i];
        if (covered[tri]) return fail("mesh BVH triangle covered by two leaves");
        covered[tri] = 1;
        for (std::uint32_t v : triangles[tri]) {
          const Vec3& p = vertices[v];
          const double tol_x = 1e-4 + 1e-5 * std::max(1.0, std::abs(static_cast<double>(p.x)));
          const double tol_y = 1e-4 + 1e-5 * std::max(1.0, std::abs(static_cast<double>(p.y)));
          const double tol_z = 1e-4 + 1e-5 * std::max(1.0, std::abs(static_cast<double>(p.z)));
          if (p.x < node.min.x - tol_x || p.x > node.max.x + tol_x ||
              p.y < node.min.y - tol_y || p.y > node.max.y + tol_y ||
              p.z < node.min.z - tol_z || p.z > node.max.z + tol_z) {
            return fail("mesh BVH node bounds do not contain a leaf triangle");
          }
        }
      }
    } else {
      if (node.left >= bvh.nodes.size() || node.right >= bvh.nodes.size() ||
          node.left == index || node.right == index) {
        return fail("mesh BVH internal node has invalid children");
      }
      stack.emplace_back(node.left, depth + 1);
      stack.emplace_back(node.right, depth + 1);
    }
  }
  for (char c : covered) {
    if (!c) return fail("mesh BVH does not cover every triangle");
  }
  for (char v : visited) {
    if (!v) return fail("mesh BVH has unreachable nodes");
  }
  if (max_depth > kMeshBvhMaxDepth) return fail("mesh BVH exceeds depth cap");
  return ok_status();
}

}  // namespace detail

ShapeDesc normalized_shape_desc(const ShapeDesc& desc) {
  auto norm_f = [](float v) { return v + 0.0f; };  // -0.0 -> +0.0
  auto norm_v = [&norm_f](const Vec3& v) {
    return Vec3{norm_f(v.x), norm_f(v.y), norm_f(v.z)};
  };
  ShapeDesc out = desc;
  out.scale = norm_v(desc.scale);
  out.radius = norm_f(desc.radius);
  out.half_extents = norm_v(desc.half_extents);
  out.half_height = norm_f(desc.half_height);
  out.plane_normal = norm_v(desc.plane_normal);
  out.plane_offset = norm_f(desc.plane_offset);
  out.points.clear();
  out.points.reserve(desc.points.size());
  for (const Vec3& p : desc.points) out.points.push_back(norm_v(p));
  std::sort(out.points.begin(), out.points.end(),
            [](const Vec3& a, const Vec3& b) {
              if (a.x != b.x) return a.x < b.x;
              if (a.y != b.y) return a.y < b.y;
              return a.z < b.z;
            });
  out.points.erase(std::unique(out.points.begin(), out.points.end(),
                               [](const Vec3& a, const Vec3& b) {
                                 return a.x == b.x && a.y == b.y && a.z == b.z;
                               }),
                   out.points.end());
  out.vertices.clear();
  out.vertices.reserve(desc.vertices.size());
  for (const Vec3& v : desc.vertices) out.vertices.push_back(norm_v(v));
  out.cell_size = norm_f(desc.cell_size);
  out.heights.clear();
  out.heights.reserve(desc.heights.size());
  for (float h : desc.heights) out.heights.push_back(norm_f(h));
  out.children.clear();
  out.children.reserve(desc.children.size());
  for (const CompoundChildDesc& child : desc.children) {
    CompoundChildDesc normalized_child;
    if (child.shape)
      normalized_child.shape =
          std::make_shared<ShapeDesc>(normalized_shape_desc(*child.shape));
    normalized_child.position = norm_v(child.position);
    normalized_child.orientation = Quat{norm_f(child.orientation.x),
                                        norm_f(child.orientation.y),
                                        norm_f(child.orientation.z),
                                        norm_f(child.orientation.w)};
    out.children.push_back(std::move(normalized_child));
  }
  return out;
}

Result<std::shared_ptr<const CookedShape>> cook_shape(
    const ShapeDesc& desc_in, const std::atomic<bool>* cancel_flag,
    const ShapeCookOptions& options) {
  if (Status status = validate_shape_desc(desc_in); !status) return status.error();
  if (cancel_requested(cancel_flag)) return cancelled_error().error();
  // Cook exactly the canonical form identity is computed from
  // (WF-M5-008 s.16.2): re-cooking persisted canonical bytes
  // reproduces this geometry bit-for-bit.
  const ShapeDesc desc = normalized_shape_desc(desc_in);
  switch (desc.kind) {
    case ShapeKind::Sphere: return cook_sphere(desc);
    case ShapeKind::Box: return cook_box(desc);
    case ShapeKind::Capsule: return cook_capsule(desc);
    case ShapeKind::Plane: return cook_plane(desc);
    case ShapeKind::ConvexHull: return cook_hull(desc, cancel_flag, options);
    case ShapeKind::TriangleMesh: return cook_mesh(desc, cancel_flag);
    case ShapeKind::HeightField: return cook_heightfield(desc);
    case ShapeKind::Compound: return cook_compound(desc, cancel_flag, options);
  }
  return invalid("unknown shape kind").error();
}

// --- World bounds ----------------------------------------------------------

Result<ShapeBounds> shape_world_bounds(const CookedShape& shape, const Vec3& position,
                                       const Quat& orientation) {
  const DMat3 r = rotation_of(orientation);
  const DVec3 origin = to_d(position);
  DVec3 lo{};
  DVec3 hi{};
  switch (shape.kind) {
    case ShapeKind::Plane:
      return make_error(ErrorCode::Unavailable,
                        "plane shape is unbounded; no finite world AABB");
    case ShapeKind::Sphere: {
      const double rad = shape.radius;
      lo = origin + DVec3{-rad, -rad, -rad};
      hi = origin + DVec3{rad, rad, rad};
      break;
    }
    case ShapeKind::Box: {
      const DVec3 half = to_d(shape.half_extents);
      DVec3 world_half{};
      world_half.x = std::abs(r.r[0][0]) * half.x + std::abs(r.r[0][1]) * half.y +
                     std::abs(r.r[0][2]) * half.z;
      world_half.y = std::abs(r.r[1][0]) * half.x + std::abs(r.r[1][1]) * half.y +
                     std::abs(r.r[1][2]) * half.z;
      world_half.z = std::abs(r.r[2][0]) * half.x + std::abs(r.r[2][1]) * half.y +
                     std::abs(r.r[2][2]) * half.z;
      lo = origin - world_half;
      hi = origin + world_half;
      break;
    }
    case ShapeKind::Capsule: {
      const DVec3 axis{r.r[0][1], r.r[1][1], r.r[2][1]};  // rotated +Y
      const double hh = shape.half_height;
      const double rad = shape.radius;
      const DVec3 world_half{std::abs(axis.x) * hh + rad, std::abs(axis.y) * hh + rad,
                             std::abs(axis.z) * hh + rad};
      lo = origin - world_half;
      hi = origin + world_half;
      break;
    }
    case ShapeKind::ConvexHull:
    case ShapeKind::TriangleMesh: {
      const std::vector<Vec3>& vertices =
          shape.kind == ShapeKind::ConvexHull ? shape.hull_vertices : shape.mesh_vertices;
      bool first = true;
      for (const Vec3& v : vertices) {
        const DVec3 world = origin + apply(r, to_d(v));
        if (first) {
          lo = world;
          hi = world;
          first = false;
        } else {
          lo.x = std::min(lo.x, world.x);
          lo.y = std::min(lo.y, world.y);
          lo.z = std::min(lo.z, world.z);
          hi.x = std::max(hi.x, world.x);
          hi.y = std::max(hi.y, world.y);
          hi.z = std::max(hi.z, world.z);
        }
      }
      break;
    }
    case ShapeKind::HeightField: {
      // Tiled branch-and-bound (TD-M5-002-02): transformed tile
      // AABB corners bound every vertex in the tile under any
      // rotation; per axis, tiles are scanned exactly in bound
      // order until no remaining tile can beat the current
      // extremum. The result is exact (identical extrema to the
      // full vertex scan) and never under-covers. Shapes without
      // tiles (defensive; production cook always builds them)
      // fall back to the full scan.
      auto vertex_world = [&](std::uint32_t x, std::uint32_t z) {
        const DVec3 local{static_cast<double>(x) * shape.cell_size,
                          shape.heights[static_cast<std::size_t>(z) * shape.grid_nx + x],
                          static_cast<double>(z) * shape.cell_size_z};
        return origin + apply(r, local);
      };
      if (shape.heightfield_tiles.empty()) {
        bool first = true;
        for (std::uint32_t z = 0; z < shape.grid_nz; ++z) {
          for (std::uint32_t x = 0; x < shape.grid_nx; ++x) {
            const DVec3 world = vertex_world(x, z);
            if (first) {
              lo = world;
              hi = world;
              first = false;
            } else {
              lo.x = std::min(lo.x, world.x);
              lo.y = std::min(lo.y, world.y);
              lo.z = std::min(lo.z, world.z);
              hi.x = std::max(hi.x, world.x);
              hi.y = std::max(hi.y, world.y);
              hi.z = std::max(hi.z, world.z);
            }
          }
        }
        break;
      }
      struct TileBound {
        std::size_t tile = 0;
        DVec3 min;
        DVec3 max;
      };
      std::vector<TileBound> tile_bounds;
      tile_bounds.reserve(shape.heightfield_tiles.size());
      for (std::size_t i = 0; i < shape.heightfield_tiles.size(); ++i) {
        const HeightfieldTile& tile = shape.heightfield_tiles[i];
        TileBound bound;
        bound.tile = i;
        bound.min = DVec3{std::numeric_limits<double>::max(),
                          std::numeric_limits<double>::max(),
                          std::numeric_limits<double>::max()};
        bound.max = DVec3{-std::numeric_limits<double>::max(),
                          -std::numeric_limits<double>::max(),
                          -std::numeric_limits<double>::max()};
        for (int corner = 0; corner < 8; ++corner) {
          const DVec3 local{(corner & 1) ? tile.local_max.x : tile.local_min.x,
                            (corner & 2) ? tile.local_max.y : tile.local_min.y,
                            (corner & 4) ? tile.local_max.z : tile.local_min.z};
          const DVec3 world = origin + apply(r, local);
          bound.min.x = std::min(bound.min.x, world.x);
          bound.min.y = std::min(bound.min.y, world.y);
          bound.min.z = std::min(bound.min.z, world.z);
          bound.max.x = std::max(bound.max.x, world.x);
          bound.max.y = std::max(bound.max.y, world.y);
          bound.max.z = std::max(bound.max.z, world.z);
        }
        tile_bounds.push_back(bound);
      }
      auto component = [](const DVec3& v, int axis) {
        return axis == 0 ? v.x : (axis == 1 ? v.y : v.z);
      };
      double result_min[3] = {std::numeric_limits<double>::max(),
                              std::numeric_limits<double>::max(),
                              std::numeric_limits<double>::max()};
      double result_max[3] = {-std::numeric_limits<double>::max(),
                              -std::numeric_limits<double>::max(),
                              -std::numeric_limits<double>::max()};
      std::vector<const TileBound*> order;
      order.reserve(tile_bounds.size());
      for (int axis = 0; axis < 3; ++axis) {
        for (int sign = 0; sign < 2; ++sign) {
          order.clear();
          for (const TileBound& bound : tile_bounds) order.push_back(&bound);
          auto bound_value = [&](const TileBound& bound) {
            return component(sign == 0 ? bound.max : bound.min, axis);
          };
          std::sort(order.begin(), order.end(),
                    [&](const TileBound* a, const TileBound* b) {
                      return sign == 0 ? bound_value(*a) > bound_value(*b)
                                       : bound_value(*a) < bound_value(*b);
                    });
          double best = sign == 0 ? -std::numeric_limits<double>::max()
                                  : std::numeric_limits<double>::max();
          for (const TileBound* bound : order) {
            const double limit = bound_value(*bound);
            const double epsilon = 1e-6 + 1e-9 * std::abs(best);
            if (sign == 0 && limit + epsilon <= best) break;
            if (sign == 1 && limit - epsilon >= best) break;
            const HeightfieldTile& tile = shape.heightfield_tiles[bound->tile];
            for (std::uint32_t z = tile.gz0; z < tile.gz1; ++z) {
              for (std::uint32_t x = tile.gx0; x < tile.gx1; ++x) {
                const double value = component(vertex_world(x, z), axis);
                best = sign == 0 ? std::max(best, value) : std::min(best, value);
              }
            }
          }
          if (sign == 0) {
            result_max[axis] = best;
          } else {
            result_min[axis] = best;
          }
        }
      }
      lo = DVec3{result_min[0], result_min[1], result_min[2]};
      hi = DVec3{result_max[0], result_max[1], result_max[2]};
      break;
    }
    case ShapeKind::Compound: {
      bool first = true;
      for (const CookedCompoundChild& child : shape.children) {
        const Vec3 child_world_pos = to_f(origin + apply(r, to_d(child.position)));
        const Quat child_world_orientation = (orientation.normalized() * child.orientation);
        auto child_bounds =
            shape_world_bounds(*child.shape, child_world_pos, child_world_orientation);
        if (!child_bounds) return child_bounds.error();
        const DVec3 cmin = to_d(child_bounds.value().min);
        const DVec3 cmax = to_d(child_bounds.value().max);
        if (first) {
          lo = cmin;
          hi = cmax;
          first = false;
        } else {
          lo.x = std::min(lo.x, cmin.x);
          lo.y = std::min(lo.y, cmin.y);
          lo.z = std::min(lo.z, cmin.z);
          hi.x = std::max(hi.x, cmax.x);
          hi.y = std::max(hi.y, cmax.y);
          hi.z = std::max(hi.z, cmax.z);
        }
      }
      break;
    }
  }
  ShapeBounds bounds;
  bounds.min = to_f(lo);
  bounds.max = to_f(hi);
  const DVec3 center = (lo + hi) * 0.5;
  bounds.sphere_center = to_f(center);
  bounds.sphere_radius = static_cast<float>((hi - lo).length() * 0.5);
  bounds.finite = true;
  return bounds;
}

Result<Vec3> shape_required_half_extents(const CookedShape& shape, const Quat& orientation) {
  auto bounds = shape_world_bounds(shape, Vec3{}, orientation);
  if (!bounds) return bounds.error();
  const ShapeBounds& b = bounds.value();
  return Vec3{std::max(-b.min.x, b.max.x), std::max(-b.min.y, b.max.y),
              std::max(-b.min.z, b.max.z)};
}

}  // namespace wf::physics
