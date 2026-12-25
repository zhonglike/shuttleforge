#pragma once

// WEFTFORGE physics: collision shapes and cooking (WF-M5-002,
// ADR-0012 section 6).
//
// REAL IMPLEMENTATION (not a seam): shape source descriptions,
// canonical content addressing (SHA-256), validation with named
// errors, cooking into immutable geometry with exact bounds and
// mass properties, a self-built incremental convex-hull builder,
// and a triangle-mesh BVH. Broadphase/narrowphase consumption of
// this geometry lands in WF-M5-003/004; nothing here collides yet.
//
// Semantics pinned by ADR-0012 section 6 + the WF-M5-002 closing-
// review requirements (docs/reviews/M5_001_CLOSING_REVIEW.md):
// - Shapes are content-addressed assets: identity = SHA-256 of the
//   canonical source bytes + cook version. Identical sources dedup
//   to one cooked resource.
// - Cooked shapes are immutable and shared; bodies reference them
//   and never share mutable instance state through a shape.
// - Scale is baked at cook time. Scale components must be finite
//   and > 0 (mirroring/zero scale is a named rejection). Sphere and
//   capsule require uniform scale (a non-uniformly scaled sphere is
//   an ellipsoid, a different shape kind); vertex-based shapes bake
//   non-uniform scale into geometry; plane scale transforms the
//   plane equation exactly.
// - No silent substitution: invalid geometry, dynamic triangle
//   meshes, oversize extents, and version mismatches are named
//   errors, never a fallback shape.

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <unordered_set>
#include <vector>

#include "weftforge/core/math.h"
#include "weftforge/core/result.h"
#include "weftforge/physics/physics_types.h"

namespace wf {
class JobSystem;
}  // namespace wf

namespace wf::physics {

namespace detail {
struct HullCookStats;
class HullPerfGateMonitor;
}  // namespace detail

// Cooked-format version. Bumping it invalidates cooked caches;
// handles cooked under an older version must be recooked from
// source (ShapeRegistry::recook_shape) or fail with ParseError.
// v2 (TD-M5-002-04I): hull cooking applies shared coplanar
// canonicalization (merged coplanar faces, canonical face
// order); cooked hull geometry may differ from v1 for inputs
// with coplanar hull faces. Source bytes and the save format
// are unchanged; v1 saves migrate by recook from source.
inline constexpr std::uint32_t kCollisionCookVersion = 2;

// Per-cook execution options (TD-04I). Defaults reproduce the
// serial path. Hull internal parallelism is bit-identical to
// the serial path whenever it completes without a fallback
// trigger (shared canonicalization); it never changes cooked
// output, only cook wall time and transient memory.
struct ShapeCookOptions {
  bool hull_internal_parallel = false;
  std::uint32_t hull_min_points = 512;  // unique-point threshold
  JobSystem* job_system = nullptr;      // sub-build executor
  std::uint32_t hull_degree = 1;        // sub-build slots incl. cook thread
  detail::HullCookStats* hull_stats = nullptr;  // observability sink
  // Runtime perf-gate monitor (WF-M6-016), owned by the
  // registry; forwarded to HullCookOptions when parallel.
  detail::HullPerfGateMonitor* hull_perf_gate = nullptr;
  // Test hook: per-partition artificial delay (ms) to permute
  // sub-build completion order.
  const std::vector<std::uint32_t>* hull_partition_delay_ms = nullptr;
};

// Input size caps (named InvalidArgument beyond these). They bound
// cook time/memory for pathological assets; ordinary game geometry
// is orders of magnitude below them.
inline constexpr std::size_t kMaxHullInputPoints = 65536;
inline constexpr std::size_t kMaxMeshVertices = 1u << 20;
inline constexpr std::size_t kMaxMeshTriangles = 1u << 20;
inline constexpr std::size_t kMaxHeightFieldCells = 1u << 20;  // nx * nz
inline constexpr std::size_t kMaxCompoundChildren = 256;

enum class ShapeKind {
  Sphere,
  Box,
  Capsule,
  Plane,
  ConvexHull,
  TriangleMesh,
  HeightField,
  Compound,
};

const char* to_string(ShapeKind kind);

struct ShapeDesc;

struct CompoundChildDesc {
  std::shared_ptr<ShapeDesc> shape;  // must be non-compound (one level)
  Vec3 position{};                   // child origin in compound space
  Quat orientation{};
};

// Source description of a collision shape (the asset side). Only
// the fields for `kind` are read; canonical serialization writes
// exactly those fields, so irrelevant field values never change
// identity. All dimensions are meters in shape-local space, Y-up,
// before `scale` is baked.
struct ShapeDesc {
  ShapeKind kind = ShapeKind::Sphere;
  Vec3 scale{1.0f, 1.0f, 1.0f};

  float radius = 0.5f;            // Sphere, Capsule
  Vec3 half_extents{0.5f, 0.5f, 0.5f};  // Box
  float half_height = 0.5f;       // Capsule: segment half-length along Y
  Vec3 plane_normal{0.0f, 1.0f, 0.0f};  // Plane (normalized at cook)
  float plane_offset = 0.0f;      // Plane: solid where n.p <= offset

  std::vector<Vec3> points;       // ConvexHull input points

  std::vector<Vec3> vertices;                 // TriangleMesh
  std::vector<std::array<std::uint32_t, 3>> triangles;
  bool dynamic_mesh = false;  // true -> named rejection (ADR-0012 s.6)

  std::uint32_t grid_nx = 0;      // HeightField: vertices along X (>= 2)
  std::uint32_t grid_nz = 0;      // HeightField: vertices along Z (>= 2)
  float cell_size = 1.0f;         // HeightField: meters per cell
  std::vector<float> heights;     // row-major [z * nx + x], y values;
                                  // grid spans x in [0, (nx-1)*cell],
                                  // z in [0, (nz-1)*cell]

  std::vector<CompoundChildDesc> children;  // Compound
};

// Structural validation (finite values, positive sizes, index
// bounds, caps, scale rules). Geometric validity that needs the
// cooked result (hull degeneracy, extent cap) is enforced by
// cook_shape; both return named errors, never partial shapes.
Status validate_shape_desc(const ShapeDesc& desc);

// Canonical byte serialization: the dedup/hash identity of a shape
// source. Deterministic across runs and platforms (fixed field
// order, little-endian IEEE bit patterns, -0.0 normalized, hull
// points sorted and deduplicated).
std::vector<std::uint8_t> canonical_shape_bytes(const ShapeDesc& desc);
std::array<std::uint8_t, 32> shape_content_hash(const ShapeDesc& desc);

// Canonical-form descriptor: -0.0 normalized to +0.0 in every
// float field, hull points sorted lexicographically with exact
// duplicates removed (recursively for compound children).
// cook_shape cooks exactly this form (WF-M5-008 s.16.2 cook-input
// normalization rule), so re-cooking from persisted canonical
// bytes reproduces the original cooked geometry bit-for-bit.
ShapeDesc normalized_shape_desc(const ShapeDesc& desc);

// Local-space bounds of a cooked shape. `finite` is false only for
// Plane (unbounded half-space); sphere_radius is then +infinity.
struct ShapeBounds {
  Vec3 min{};
  Vec3 max{};
  Vec3 sphere_center{};
  float sphere_radius = 0.0f;
  bool finite = true;
};

// Mass properties at unit density (1 kg/m^3), inertia about the
// center of mass. `valid` is false for surface shapes (Plane,
// TriangleMesh, HeightField) and compounds containing them: such
// shapes cannot back a Dynamic body. Bodies multiply by their
// PhysicsMaterial density (WF-M5-005).
struct MassProperties {
  bool valid = false;
  float volume = 0.0f;
  Vec3 center_of_mass{};
  // Symmetric inertia tensor, order xx, yy, zz, xy, xz, yz.
  std::array<float, 6> inertia{};
};

struct HullFace {
  std::array<std::uint32_t, 3> vertices{};
  Vec3 normal{};    // outward, unit
  float offset = 0.0f;  // plane: normal.p == offset on the face
};

struct MeshBvhNode {
  Vec3 min{};
  Vec3 max{};
  std::uint32_t left = 0;    // child node indices (internal nodes)
  std::uint32_t right = 0;
  std::uint32_t first = 0;   // leaf: range in bvh_triangles
  std::uint32_t count = 0;   // leaf triangle count; 0 = internal
};

// Which builder produced a cooked mesh BVH (TD-M5-002-03).
// BinnedSah is preferred; MedianSplitFallback records that SAH
// validation failed and the whole BVH was rebuilt by median
// split. Per-node SAH fallbacks are counted separately.
enum class MeshBvhBuilder {
  BinnedSah,
  MedianSplitFallback,
};

const char* to_string(MeshBvhBuilder builder);

// HeightField tile AABB hierarchy (TD-M5-002-02): the cooked grid
// is split into 16x16 tiles; each tile stores the exact local
// AABB of its vertices. World bounds use branch-and-bound over
// tiles (transformed tile corners bound every vertex in the
// tile), finishing with exact vertex scans, so results are exact
// under arbitrary rotation and never under-cover.
struct HeightfieldTile {
  std::uint32_t gx0 = 0, gz0 = 0, gx1 = 0, gz1 = 0;  // vertex ranges [g0, g1)
  Vec3 local_min{};
  Vec3 local_max{};
};

inline constexpr std::uint32_t kHeightfieldTileSize = 16;
inline constexpr int kMeshBvhMaxDepth = 32;
inline constexpr std::uint32_t kMeshBvhLeafMaxTriangles = 8;

struct CookedShape;

struct CookedCompoundChild {
  std::shared_ptr<const CookedShape> shape;
  Vec3 position{};
  Quat orientation{};
};

// Immutable cooked collision geometry. One instance is shared by
// every body referencing the shape; it carries no per-body state.
struct CookedShape {
  ShapeKind kind = ShapeKind::Sphere;
  ShapeBounds bounds;
  MassProperties mass;

  float radius = 0.0f;        // Sphere, Capsule
  Vec3 half_extents{};        // Box
  float half_height = 0.0f;   // Capsule
  Vec3 plane_normal{};        // Plane (unit)
  float plane_offset = 0.0f;  // Plane

  std::vector<Vec3> hull_vertices;   // ConvexHull
  std::vector<HullFace> hull_faces;  // ConvexHull

  std::vector<Vec3> mesh_vertices;                        // TriangleMesh
  std::vector<std::array<std::uint32_t, 3>> mesh_triangles;
  std::vector<MeshBvhNode> mesh_bvh;                      // node 0 = root
  std::vector<std::uint32_t> mesh_bvh_triangles;          // permuted
  MeshBvhBuilder mesh_bvh_builder = MeshBvhBuilder::BinnedSah;
  int mesh_bvh_depth = 0;
  std::uint64_t mesh_bvh_fallback_count = 0;  // SAH nodes split by median fallback

  std::uint32_t grid_nx = 0;  // HeightField (scaled cell/heights baked)
  std::uint32_t grid_nz = 0;
  float cell_size = 0.0f;    // meters per cell along X (post-scale)
  float cell_size_z = 0.0f;  // meters per cell along Z (post-scale)
  std::vector<float> heights;
  std::vector<HeightfieldTile> heightfield_tiles;  // cook-time tile hierarchy

  std::vector<CookedCompoundChild> children;  // Compound

  // Approximate resident bytes (geometry + overhead), for budgets
  // and observatory reporting. Exact accounting is WF-M5-009.
  std::size_t estimated_bytes() const;

  // WF-M5-009 accounted bytes: container capacities (actual held
  // capacity, not element counts) split into geometry vs BVH.
  // Compound children are accounted recursively. When `visited`
  // is non-null, shapes already in the set contribute zero and
  // every walked shape is inserted, so shared geometry across
  // shapes is never double-counted.
  void accounted_bytes(std::size_t& geometry_bytes, std::size_t& bvh_bytes,
                       std::unordered_set<const CookedShape*>* visited = nullptr) const;
};

// Cooks a shape source into immutable geometry. Runs validation,
// bakes scale, builds hull/BVH data, computes exact bounds and
// mass properties, and enforces the cooked-extent cap
// (kMaxStaticColliderExtentMeters per axis; no body type could
// register a larger shape, ADR-0012 section 5).
//
// Cancellation: when `cancel_flag` is non-null and becomes true,
// cooking aborts at the next stage checkpoint and returns
// Unavailable("shape cook cancelled"); no partial shape is
// produced. The registry maps that outcome to its Cancelled state.
Result<std::shared_ptr<const CookedShape>> cook_shape(
    const ShapeDesc& desc, const std::atomic<bool>* cancel_flag = nullptr,
    const ShapeCookOptions& options = {});

// Exact world-space AABB of a shape placed at `position` with
// `orientation` (shape-local origin maps to `position`). Computed
// from geometry (vertex scans for hull/mesh/heightfield), not from
// the local AABB corners, so it never overestimates. Plane returns
// Unavailable (unbounded).
Result<ShapeBounds> shape_world_bounds(const CookedShape& shape, const Vec3& position,
                                       const Quat& orientation);

// Symmetric half extents a body at the shape origin must declare
// (BodyDesc::collider_half_extents) to contain the shape under
// `orientation`: per axis max(-min, max) of the world AABB.
Result<Vec3> shape_required_half_extents(const CookedShape& shape, const Quat& orientation);

namespace detail {

// Triangle-mesh BVH builders (TD-M5-002-03). Production cook uses
// build_mesh_bvh_sah; build_mesh_bvh_median is the deterministic
// fallback and the reproducible comparison baseline. Both produce
// the same node layout and are validated before use.
struct MeshBvhBuildResult {
  std::vector<MeshBvhNode> nodes;
  std::vector<std::uint32_t> triangle_order;
  MeshBvhBuilder builder = MeshBvhBuilder::BinnedSah;
  int max_depth = 0;
  std::uint64_t fallback_count = 0;
};

Result<MeshBvhBuildResult> build_mesh_bvh_sah(
    const std::vector<Vec3>& vertices,
    const std::vector<std::array<std::uint32_t, 3>>& triangles,
    const std::atomic<bool>* cancel_flag = nullptr);
Result<MeshBvhBuildResult> build_mesh_bvh_median(
    const std::vector<Vec3>& vertices,
    const std::vector<std::array<std::uint32_t, 3>>& triangles,
    const std::atomic<bool>* cancel_flag = nullptr);

// Structural validation: triangle order is a permutation, leaf
// ranges partition the triangle set, child indices are valid,
// depth <= kMeshBvhMaxDepth, and every node bounds contain its
// triangles (float-rounding tolerance). Named Internal error on
// any violation; an invalid BVH is never published.
Status validate_mesh_bvh(const std::vector<Vec3>& vertices,
                         const std::vector<std::array<std::uint32_t, 3>>& triangles,
                         const MeshBvhBuildResult& bvh);

}  // namespace detail

}  // namespace wf::physics
