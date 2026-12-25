#pragma once

// WEFTFORGE physics: spatial query interface (WF-M5-003 design
// phase, ADR-0012 sections 9, 12).
//
// Semantics are pinned here so implementation cannot drift:
//
// - Every WF-M5-003 query returns CANDIDATES: bodies that may
//   interact with the query volume at bounds level. A candidate
//   hit is never proof of geometric contact. Exact geometry
//   queries (true raycast against shapes, exact shape overlap)
//   belong to WF-M5-004 and will be named as such; nothing in this
//   header may be presented as a completed exact Raycast.
// - AabbQuery is the screening form: structure candidates for an
//   AABB (may include fat-AABB/grid false positives).
//   OverlapQuery post-filters to tight-AABB overlap (exact at AABB
//   level, still candidate at geometry level).
// - SphereQuery uses the exact AABB/sphere intersection test as its
//   bounds predicate; a hit means the body's AABB intersects the
//   sphere, not that the shape does.
// - RayCandidateQuery uses the ray/AABB slab test and reports the
//   AABB entry distance as the sort key. It is a candidate filter
//   for WF-M5-004 exact raycasts (editor picking, gameplay).
// - ShapeCandidateQuery resolves the query shape to its world AABB
//   (exact bounds from WF-M5-002) and screens with it. Plane query
//   shapes take the half-space path (plane_aabb_candidate).
// - All queries share the centralized filter rules from
//   broadphase.h. Results are deduplicated by BodyId and stably
//   sorted: ray hits by (entry distance, BodyId), all others by
//   BodyId. max_results truncation (0 = unlimited) applies after
//   sorting and is reported via SpatialQueryResult::truncated.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/physics/broadphase.h"
#include "weftforge/physics/collision_shape.h"

namespace wf::physics {

// Query-side filter. The layer/mask rule is symmetric with the
// body's CollisionFilter: a body passes iff
// (body.filter.layer & query.filter.mask) != 0 and
// (query.filter.layer & body.filter.mask) != 0.
struct SpatialQueryFilter {
  CollisionFilter filter{0xFFFFFFFFu, 0xFFFFFFFFu};
  std::uint32_t class_mask = kCollisionClassAll;
  BodyId exclude_body = kInvalidBodyId;  // self-exclusion (e.g. querier)
  bool include_sleeping = true;
};

// Body-level query eligibility: the same readiness/identity rules
// as pair generation (broadphase_body_exclusion with the query's
// class mask) plus layer/mask, self-exclusion, and sleep policy.
BroadphaseExclusion spatial_query_body_exclusion(const BroadphaseBodyInput& body,
                                                 const SpatialQueryFilter& filter);

enum class SpatialQueryKind {
  Aabb,
  Overlap,
  Sphere,
  RayCandidates,
  ShapeCandidates,
};

// WF-M5-003 results are always candidates. Exact geometry results
// arrive with WF-M5-004 under distinct names.
enum class SpatialQueryResultKind {
  Candidate,
};

struct SpatialQueryHit {
  BodyId body = kInvalidBodyId;
  // RayCandidates: AABB entry distance in meters. Other kinds: 0.
  double sort_key = 0.0;
  SpatialQueryResultKind kind = SpatialQueryResultKind::Candidate;

  bool operator==(const SpatialQueryHit& other) const {
    return body == other.body && sort_key == other.sort_key && kind == other.kind;
  }
};

struct SpatialQueryResult {
  std::vector<SpatialQueryHit> hits;  // deduplicated, stably sorted
  bool truncated = false;             // max_results cut the sorted list
  std::uint64_t candidates_screened = 0;  // bodies the index visited
  // Published broadphase generation this query read (0 = the
  // initial empty generation). A query binds to exactly one
  // generation for its whole execution.
  std::uint64_t generation = 0;
};

struct AabbQuery {
  BroadphaseAabb bounds;
  SpatialQueryFilter filter;
  std::size_t max_results = 0;
};

struct OverlapQuery {
  BroadphaseAabb bounds;
  SpatialQueryFilter filter;
  std::size_t max_results = 0;
};

struct SphereQuery {
  world::WorldPosition center{};
  double radius_m = 0.0;
  SpatialQueryFilter filter;
  std::size_t max_results = 0;
};

struct RayCandidateQuery {
  world::WorldPosition origin{};
  Vec3 direction{0.0f, 0.0f, -1.0f};  // need not be normalized
  double max_distance_m = 0.0;
  SpatialQueryFilter filter;
  std::size_t max_results = 0;
};

struct ShapeCandidateQuery {
  ShapeHandle shape = kInvalidShapeHandle;
  world::WorldPosition position{};
  Quat orientation{};
  SpatialQueryFilter filter;
  std::size_t max_results = 0;
};

// Query validation (named InvalidArgument): finite bounds/centers,
// non-negative radius/distance, finite non-zero ray direction,
// valid shape handle for shape queries.
Status validate_aabb_query(const AabbQuery& query);
Status validate_overlap_query(const OverlapQuery& query);
Status validate_sphere_query(const SphereQuery& query);
Status validate_ray_candidate_query(const RayCandidateQuery& query);
Status validate_shape_candidate_query(const ShapeCandidateQuery& query);

// Bounds predicates shared by the index implementation and tests.
// All are inclusive (touching counts as intersecting).

// Exact AABB/sphere intersection (closest-point test).
bool aabb_sphere_intersects(const BroadphaseAabb& aabb, const world::WorldPosition& center,
                            double radius_m);

// Ray/AABB slab test. Returns the entry distance along the
// normalized direction in [0, max_distance_m], 0 when the origin
// is inside, or std::nullopt on miss. Direction need not be
// normalized; zero direction is a miss (validation rejects it
// earlier with a named error).
std::optional<double> ray_aabb_entry_distance(const world::WorldPosition& origin,
                                              const Vec3& direction, double max_distance_m,
                                              const BroadphaseAabb& aabb);

// World AABB of a query shape at a transform (WF-M5-002 exact
// bounds). Plane shapes return Unavailable: shape queries with a
// plane take the half-space candidate path instead.
Result<BroadphaseAabb> shape_candidate_bounds(const CookedShape& shape,
                                              const world::WorldPosition& position,
                                              const Quat& orientation);

// Deduplicates hits by BodyId (keeping the smallest sort_key),
// sorts deterministically (ray: sort_key then BodyId; others:
// BodyId), then applies max_results truncation. Returns true when
// truncation cut results.
bool canonicalize_query_hits(std::vector<SpatialQueryHit>& hits, SpatialQueryKind kind,
                             std::size_t max_results);

// Query execution interface. Implementations read one completely
// published index generation per query; queries never observe a
// half-updated structure (design doc section 5.1). WF-M5-006
// sweeps run in the step query phase against the generation
// published for that step.
class SpatialQueryIndex {
 public:
  virtual ~SpatialQueryIndex() = default;

  virtual Result<SpatialQueryResult> query_aabb(const AabbQuery& query) const = 0;
  virtual Result<SpatialQueryResult> query_overlap(const OverlapQuery& query) const = 0;
  virtual Result<SpatialQueryResult> query_sphere(const SphereQuery& query) const = 0;
  virtual Result<SpatialQueryResult> query_ray_candidates(
      const RayCandidateQuery& query) const = 0;
  virtual Result<SpatialQueryResult> query_shape_candidates(
      const ShapeCandidateQuery& query) const = 0;
};

}  // namespace wf::physics
