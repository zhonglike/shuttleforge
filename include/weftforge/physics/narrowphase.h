#pragma once

// WEFTFORGE physics: WEFT NARROWPHASE & CONTACT GENERATION
// (WF-M5-004, ADR-0012; contract frozen in
// docs/design/M5_004_NARROWPHASE_DESIGN.md, G1).
//
// SCOPE — read before use: this header defines the contact data
// contract consumed by WF-M5-005 (solver) and WF-M5-006 (WEFT
// BODY), the per-pair geometric narrowphase for every shape kind
// (Sphere/Box/Capsule/Plane analytically; ConvexHull via GJK/EPA;
// TriangleMesh/HeightField via BVH/cell traversal to exact
// triangle pairs; Compound via child decomposition with sub-shape
// identity), manifold construction, the unified filter/failure
// semantics, the teleport contact-invalidation interface, and
// exact ray/overlap/shape-cast queries. Contact generation is
// layered from contact solving: nothing here applies impulses or
// integrates motion. Algorithm failure is always a named outcome,
// never NoContact.
//
// Contract summary (design doc sections 2-3, 8):
// - Normal convention: A -> B, A = canonical pair.a (smaller
//   BodyId). Moving B along +normal increases separation.
// - Geometry runs in region-local float space; published contact
//   positions are world doubles with shape-local anchors retained.
// - A pair generates a manifold at separation <=
//   contact_threshold_m; positive-separation points are proximity
//   points with penetration_depth == 0, never reported penetrating.
// - Eight distinguished per-pair outcomes; any hard failure
//   discards the step's temporary manifold set and keeps the
//   previously published set (failure atomicity). Algorithm
//   failure never converts to NoContact.

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "weftforge/core/job_system.h"
#include "weftforge/core/result.h"
#include "weftforge/physics/broadphase.h"
#include "weftforge/physics/collision_shape.h"
#include "weftforge/physics/physics_types.h"

namespace wf::physics {

// --- Configuration (design doc section 9) ---------------------------------
// All tolerances are centralized here; geometry code reads no
// scattered literals. Changes are validated and staged to step
// boundaries by PhysicsWorld.

struct NarrowphaseConfig {
  // Max separation (m) that still generates contact points.
  double contact_threshold_m = 0.002;
  // Points closer than this collapse during dedup.
  double dedup_epsilon_m = 0.0005;
  // |length-1| acceptance for a computed normal before one
  // renormalization; beyond it the pair fails NarrowphaseFailed.
  double normal_length_tolerance = 1e-3;
  // Capsule segment-parameter band at the endpoints that counts
  // as the cap feature (feature ids 1/2) instead of side (0).
  double feature_endpoint_epsilon = 1e-6;
  // Squared-sine bound under which two axes count as parallel.
  double parallel_axis_epsilon = 1e-6;
  // Cross-product magnitude bound under which a SAT edge-edge axis
  // is degenerate and skipped.
  double sat_axis_epsilon = 1e-9;
  // Manifold point cap after deterministic reduction. [1, 32].
  std::uint32_t max_points_per_manifold = 8;
  // Step manifold capacity. Must be >= 1 (explicit capacity;
  // overflow is CapacityExceeded, never silent truncation).
  std::size_t max_manifolds = 65536;
  // Phase B convex machinery (design doc section 16).
  // Conservative-advancement stop tolerance for ShapeCast (m).
  double shapecast_epsilon_m = 1e-4;
  // GJK iteration cap; exhaustion is NarrowphaseFailed, never a
  // guessed answer. [1, 4096].
  std::uint32_t gjk_max_iterations = 64;
  // EPA expansion cap (face expansions). [1, 65536].
  std::uint32_t epa_max_iterations = 256;
  // Triangle-pair candidate cap for mesh/heightfield traversal.
  // Overflow is CapacityExceeded with the reached count, never a
  // silently truncated pair set. >= 1.
  std::size_t max_triangle_pairs = std::size_t{1} << 20;
  // Face-coplanarity bound for manifold patch gathering:
  // 1 - dot(n1, n2) <= this counts as coplanar (with plane offset
  // within contact_threshold_m). (0, 0.1].
  double face_coplanar_epsilon = 1e-4;
  // Optional user pair filter (design doc section 7 step 7).
  // Called with canonical (a, b) order; returning false excludes
  // the pair as FilteredOut(UserFilter). A throwing callback is
  // caught and reported as NarrowphaseFailed.
  std::function<bool(BodyId, BodyId)> user_filter;
};

Status validate_narrowphase_config(const NarrowphaseConfig& config);

// --- Outcomes (design doc section 8) ---------------------------------------

enum class NarrowphaseOutcome {
  Contact,                  // manifold generated
  NoContact,                // geometry executed, separation > threshold
  FilteredOut,              // excluded by the filter pipeline (reason recorded)
  InvalidInput,             // illegal input (hard failure)
  StaleGeneration,          // bound generation != published (hard failure)
  CapacityExceeded,         // manifold/point capacity (hard failure)
  AllocationFailed,         // allocation failure (hard failure)
  NarrowphaseFailed,        // geometry cannot judge (hard failure)
  ContactGenerationFailed,  // manifold construction failed (hard failure)
};

const char* to_string(NarrowphaseOutcome outcome);
// True for the six hard-failure outcomes (step publishes nothing).
bool narrowphase_outcome_is_hard_failure(NarrowphaseOutcome outcome);

// Why a pair was FilteredOut. Broadphase reasons are reused where
// the centralized broadphase predicates decide; narrowphase adds
// the registry/revision/user-filter reasons broadphase cannot see.
enum class NarrowphaseFilterReason {
  None,
  InvalidBodyId,
  UnregisteredBody,
  ShapeNotReady,
  StaleShapeRevision,
  RegionInactive,
  FilteredByClass,
  FilteredByLayerMask,
  StaticStaticPair,
  NonDynamicPair,
  ForbiddenPair,
  UserFilter,
};

const char* to_string(NarrowphaseFilterReason reason);

// --- Contact data contract (design doc section 2) --------------------------

struct ContactPoint {
  world::WorldPosition position;  // world-space contact point
  Vec3 normal{};                  // unit, A -> B
  float penetration_depth = 0.0f; // >= 0, finite
  float separation = 0.0f;        // signed: <0 penetrating, 0 touching, >0 gap
  Vec3 anchor_a{};                // shape-local point on A
  Vec3 anchor_b{};                // shape-local point on B
  // Double-precision anchors (WF-M5-007 P3, TD-M5-007-01): the
  // engine recomputes anchors from the double world point and
  // double body transforms, removing the shape-local float
  // quantization (ulp ~3e-5 m at 500 m terrain scale) from the
  // solver's friction torque arms. When anchors_double is set,
  // the solver consumes these; the float anchors remain the
  // narrowphase-local record.
  std::array<double, 3> anchor_a_d{};
  std::array<double, 3> anchor_b_d{};
  bool anchors_double = false;
  // (feature_a << 32) | feature_b. Phase B widened the packing
  // from 8/8 to 32/32 bits (design doc section 5 amendment): hull
  // and mesh feature spaces exceed 256 entries. Feature indices
  // themselves are unchanged from Phase A.
  std::uint64_t feature_id = 0;
  std::uint32_t sub_shape_a = 0;  // compound child index (0 = not compound)
  std::uint32_t sub_shape_b = 0;
};

struct ContactManifold {
  BroadphasePair pair;  // canonical (a < b)
  std::uint64_t manifold_id = 0;    // rebuildable identity (design s.5)
  std::uint64_t generation_id = 0;  // broadphase generation consumed
  std::uint32_t shape_revision_a = 0;
  std::uint32_t shape_revision_b = 0;
  Vec3 normal{};  // deepest point's normal
  std::vector<ContactPoint> points;  // 1..cap, canonical order
};

// Feature-id encoding (design doc section 5, Phase B amendment):
// 32 bits per side so hull vertex/edge/face indices and mesh
// triangle indices never collide.
inline constexpr std::uint64_t make_feature_id(std::uint32_t feature_a,
                                               std::uint32_t feature_b) {
  return (static_cast<std::uint64_t>(feature_a) << 32) |
         static_cast<std::uint64_t>(feature_b);
}
inline constexpr std::uint32_t feature_id_a(std::uint64_t feature_id) {
  return static_cast<std::uint32_t>(feature_id >> 32);
}
inline constexpr std::uint32_t feature_id_b(std::uint64_t feature_id) {
  return static_cast<std::uint32_t>(feature_id & 0xFFFFFFFFull);
}
// Box features: vertices 0..7 (bit x=1,y=2,z=4 of the +half side),
// edges 8..19 (X-parallel 8..11, Y-parallel 12..15, Z-parallel
// 16..19), faces 20..25 (+X,-X,+Y,-Y,+Z,-Z).
inline constexpr std::uint32_t kBoxFeatureVertexBase = 0;
inline constexpr std::uint32_t kBoxFeatureEdgeBase = 8;
inline constexpr std::uint32_t kBoxFeatureFaceBase = 20;
// Capsule features: 0 side, 1 cap at -Y end, 2 cap at +Y end.
inline constexpr std::uint32_t kCapsuleFeatureSide = 0;
inline constexpr std::uint32_t kCapsuleFeatureCapNegY = 1;
inline constexpr std::uint32_t kCapsuleFeatureCapPosY = 2;

// Rebuildable manifold identity: FNV-1a over (pair, sub-shapes,
// sorted feature ids). Identical geometry state regenerates the
// identical id.
std::uint64_t compute_manifold_id(const BroadphasePair& pair,
                                  std::uint32_t sub_shape_a,
                                  std::uint32_t sub_shape_b,
                                  const std::vector<ContactPoint>& points);

// Validates the publication invariants (finite values, unit
// normals, depth/separation consistency, point count, canonical
// order). Violation is a named Internal error; the caller maps it
// to ContactGenerationFailed and publishes nothing.
Status validate_contact_manifold(const ContactManifold& manifold,
                                 const NarrowphaseConfig& config);

// --- Local-frame pair geometry ---------------------------------------------

// One shape placed in a shared float frame (region-local in
// production). `shape` is borrowed; the caller owns lifetime.
struct ShapeInstance {
  const CookedShape* shape = nullptr;
  Vec3 position{};
  Quat orientation{};
  std::uint32_t sub_shape = 0;
};

struct LocalContactPoint {
  Vec3 position{};  // contact point in the shared local frame
  Vec3 normal{};    // unit, A -> B
  float penetration_depth = 0.0f;
  float separation = 0.0f;
  Vec3 anchor_a{};
  Vec3 anchor_b{};
  std::uint64_t feature_id = 0;
  std::uint32_t sub_shape_a = 0;
  std::uint32_t sub_shape_b = 0;
};

struct PairCollisionResult {
  NarrowphaseOutcome outcome = NarrowphaseOutcome::NoContact;
  std::string message;  // named detail for failures
  Vec3 normal{};        // A -> B (valid when outcome == Contact)
  // Signed minimum separation: negative = -penetration depth.
  // +infinity when no finite separation exists (plane-plane).
  float separation = 0.0f;
  // Post-processed points (threshold-filtered, deduplicated,
  // reduced, canonically sorted) when outcome == Contact.
  std::vector<LocalContactPoint> points;
};

// Geometric narrowphase for one pair in a shared float frame.
// Normal points A -> B; swapping the arguments negates the normal,
// swaps anchors and feature components, and preserves
// depth/separation. Outcomes: Contact / NoContact / InvalidInput /
// NarrowphaseFailed / ContactGenerationFailed / AllocationFailed.
PairCollisionResult collide_pair(const ShapeInstance& a, const ShapeInstance& b,
                                 const NarrowphaseConfig& config);

// Deterministic manifold post-processing (design doc section 6):
// threshold filter, dedup, farthest-point reduction, canonical
// sort. Exposed for tests and Phase B pair strategies.
void reduce_contact_points(std::vector<LocalContactPoint>& points,
                           const NarrowphaseConfig& config);

// --- Exact ray queries (design doc section 12) ------------------------------

struct LocalRayHit {
  float distance = 0.0f;  // along the normalized direction
  Vec3 point{};
  Vec3 normal{};  // outward surface normal at the hit
  std::uint32_t feature_id = 0;
  std::uint32_t sub_shape = 0;  // compound child index (0 = none)
  bool started_inside = false;  // exit hit semantics (design s.12)
};

// Exact ray vs one shape (every kind). The direction is
// normalized internally; a zero/non-finite direction or
// non-finite origin is InvalidInput. Solid shapes (Sphere/Box/
// Capsule/ConvexHull/Compound children) report exit hits with
// started_inside when the origin is inside. Surface shapes
// (TriangleMesh/HeightField) are double-sided: the nearest
// triangle crossing is reported with the geometric normal
// oriented against the ray; started_inside is always false
// (a surface has no interior). feature_id is the single-shape
// feature index (hull face/edge/vertex space, mesh triangle
// space; design doc section 16).
Result<std::optional<LocalRayHit>> raycast_shape(const ShapeInstance& instance,
                                                 const Vec3& origin,
                                                 const Vec3& direction,
                                                 float max_distance);

// World-space exact ray query (PhysicsWorld::raycast_exact).
// Direction need not be normalized; max_distance_m 0 = unbounded.
struct RayQuery {
  world::WorldPosition origin{};
  Vec3 direction{0.0f, 0.0f, -1.0f};
  double max_distance_m = 0.0;
  std::size_t max_results = 0;  // 0 = all hits
};

struct RayHit {
  BodyId body = kInvalidBodyId;
  double distance = 0.0;
  world::WorldPosition point{};
  Vec3 normal{};  // outward surface normal at the hit
  std::uint32_t feature_id = 0;
  std::uint32_t sub_shape = 0;
  bool started_inside = false;
};

struct RaycastResult {
  std::vector<RayHit> hits;  // sorted by (distance, BodyId)
  bool truncated = false;
  std::uint64_t generation = 0;  // broadphase generation screened
  std::uint64_t candidates_screened = 0;
};

// --- Exact overlap & shape-cast queries (Phase B) ----------------------------

// Exact shape-vs-shape overlap verdict in a shared float frame.
// `overlapping` is true when the signed separation is <= 0
// (touching counts as overlapping). `separation` is the true
// signed separation (> 0 gap, < 0 penetration depth magnitude
// negated); `normal` points A -> B and is valid whenever the
// geometry could be judged (both outcomes). Hard geometry
// failures return a named Error, never a guessed verdict.
struct OverlapInfo {
  bool overlapping = false;
  float separation = 0.0f;
  Vec3 normal{};
};

Result<OverlapInfo> overlap_pair(const ShapeInstance& a, const ShapeInstance& b,
                                 const NarrowphaseConfig& config);

// One exact shape-cast hit. `distance` is the time of impact
// along the normalized cast direction. `normal` is the target
// surface normal at the hit, oriented against the cast direction
// (from the target toward the cast shape), matching raycast
// convention. `started_overlapping` reports distance == 0 with
// the cast shape already penetrating the target; the normal then
// comes from the penetration (EPA/SAT) witness.
struct ShapeCastHit {
  float distance = 0.0f;
  Vec3 point{};   // contact point in the shared local frame
  Vec3 normal{};  // target surface normal, against cast direction
  std::uint32_t feature_id = 0;  // target single-shape feature index
  std::uint32_t sub_shape = 0;   // target compound child (0 = none)
  std::uint32_t cast_sub_shape = 0;  // cast compound child
  bool started_overlapping = false;
};

// Casts shape A from its placed position along `direction`
// (normalized internally) up to `max_distance` against shape B.
// Convex cast shapes (Sphere/Box/Capsule/ConvexHull) use GJK
// conservative advancement; Compound casts decompose per child;
// Mesh/HeightField/Plane targets are tested exactly per
// triangle/cell/analytic plane. Casting a Mesh/HeightField shape
// is rejected (InvalidArgument: surface shapes are not cast
// volumes). No hit within range returns nullopt; algorithm
// failure returns a named Error.
Result<std::optional<ShapeCastHit>> shapecast_pair(
    const ShapeInstance& cast_shape, const Vec3& direction, float max_distance,
    const ShapeInstance& target, const NarrowphaseConfig& config);

// World-space exact overlap query (PhysicsWorld::overlap_exact).
// The query shape is a cooked shape placed in world space;
// screening uses the broadphase AABB index, verdicts are exact.
struct OverlapExactQuery {
  ShapeHandle shape;
  world::WorldPosition position{};
  Quat orientation{};
  std::size_t max_results = 0;  // 0 = all hits
};

struct OverlapHit {
  BodyId body = kInvalidBodyId;
  double separation = 0.0;  // <= 0 for hits (touching counts)
  Vec3 normal{};            // query shape -> body
  std::uint32_t sub_shape = 0;  // body compound child of the deepest point
};

struct OverlapExactResult {
  std::vector<OverlapHit> hits;  // sorted by (separation, BodyId)
  bool truncated = false;
  std::uint64_t generation = 0;
  std::uint64_t candidates_screened = 0;
};

// World-space exact shape cast (PhysicsWorld::shapecast_exact).
struct ShapeCastQuery {
  ShapeHandle shape;
  world::WorldPosition position{};  // cast start placement
  Quat orientation{};
  Vec3 direction{0.0f, 0.0f, -1.0f};
  double max_distance_m = 0.0;  // 0 = unbounded
  std::size_t max_results = 0;  // 0 = all hits
};

struct ShapeCastWorldHit {
  BodyId body = kInvalidBodyId;
  double distance = 0.0;
  world::WorldPosition point{};
  Vec3 normal{};  // target surface normal, against cast direction
  std::uint32_t feature_id = 0;
  std::uint32_t sub_shape = 0;
  bool started_overlapping = false;
};

struct ShapeCastResult {
  std::vector<ShapeCastWorldHit> hits;  // sorted by (distance, BodyId)
  bool truncated = false;
  std::uint64_t generation = 0;
  std::uint64_t candidates_screened = 0;
};

namespace detail {

struct ConvexSeparation {
  float separation = 0.0f;  // positive = gap, negative = -depth
  Vec3 normal{};            // unit, A -> B
};

// Unified convex-path signed separation (GJK distance / EPA
// penetration) for convex shape pairs (Sphere/Box/Capsule/
// ConvexHull cores with radii). Exposed so tests can cross-check
// the analytic Phase A pair strategies against the independent
// GJK/EPA path (Capsule-Box deep-penetration recheck, design
// doc section 16). Positive = gap, negative = -depth.
Result<ConvexSeparation> convex_signed_separation(
    const ShapeInstance& a, const ShapeInstance& b,
    const NarrowphaseConfig& config);

}  // namespace detail

// --- Engine: step generation over candidate pairs ---------------------------

struct NarrowphaseBodyInput {
  BroadphaseBodyInput broadphase;  // filter/participation fields (003)
  const CookedShape* cooked = nullptr;  // borrowed, step-scope lifetime
  world::WorldPosition position;        // world double meters
  Quat orientation{};
  std::uint32_t shape_revision = 0;  // cook version of `cooked`
  bool registered = false;           // present in the owning registry
};

struct NarrowphaseRunInput {
  std::uint64_t generation_id = 0;           // generation the pairs came from
  std::uint64_t expected_generation_id = 0;  // caller-bound generation
  std::vector<NarrowphaseBodyInput> bodies;  // sorted by BodyId
  std::vector<BroadphasePair> pairs;         // canonical candidate pairs
  BroadphaseFilterContext filter;
  // Geometry frames are pair-relative (pair midpoint in double
  // world coordinates, WF-M5-007 P3): no region-origin resolver
  // is needed, and results are independent of world offset.
};

struct PairOutcomeRecord {
  BroadphasePair pair;
  NarrowphaseOutcome outcome = NarrowphaseOutcome::NoContact;
  NarrowphaseFilterReason filter_reason = NarrowphaseFilterReason::None;
  float separation = 0.0f;  // valid for Contact/NoContact
};

struct NarrowphaseMetrics {
  std::uint64_t generation_id = 0;
  std::uint64_t pairs_considered = 0;
  std::uint64_t pairs_contact = 0;
  std::uint64_t pairs_no_contact = 0;
  std::uint64_t pairs_filtered = 0;
  std::uint64_t filtered_invalid_body = 0;
  std::uint64_t filtered_unregistered = 0;
  std::uint64_t filtered_not_ready = 0;
  std::uint64_t filtered_stale_revision = 0;
  std::uint64_t filtered_region_inactive = 0;
  std::uint64_t filtered_class = 0;
  std::uint64_t filtered_layer_mask = 0;
  std::uint64_t filtered_participation = 0;
  std::uint64_t filtered_forbidden = 0;
  std::uint64_t filtered_user = 0;
  std::uint64_t failures_invalid_input = 0;
  std::uint64_t failures_stale_generation = 0;
  std::uint64_t failures_capacity = 0;
  std::uint64_t failures_allocation = 0;
  std::uint64_t failures_narrowphase = 0;
  std::uint64_t failures_contact_generation = 0;
  std::uint64_t generation_failures = 0;  // steps that published nothing
  std::uint64_t manifolds_published = 0;
  std::uint64_t points_published = 0;
  std::uint64_t peak_manifolds = 0;
  std::uint32_t max_points_in_manifold = 0;
  std::uint64_t capacity_manifolds_reached = 0;  // count at last overflow
  std::uint64_t invalidations_total = 0;
  std::uint64_t invalidations_teleport = 0;
  std::uint64_t invalidations_destroyed = 0;
  std::uint64_t invalidations_shape_changed = 0;
  std::uint64_t invalidations_world_changed = 0;
  std::uint64_t invalidations_region_unloaded = 0;
  std::uint64_t manifolds_invalidated = 0;
  double generate_ms = 0.0;
  std::uint32_t worker_count = 1;
};

struct NarrowphaseOutput {
  std::vector<ContactManifold> manifolds;  // canonical pair order
  std::vector<PairOutcomeRecord> pair_outcomes;  // same order as input pairs
  NarrowphaseMetrics metrics;
};

// Stateless-per-run narrowphase engine. Parallelism mirrors the
// broadphase contract: per-pair results merge in canonical pair
// order, so output is identical for any worker count (ADR-0012
// section 7). A hard failure returns a named Error and no output;
// the caller keeps its previously published set.
class NarrowphaseEngine {
 public:
  NarrowphaseEngine();
  ~NarrowphaseEngine();

  NarrowphaseEngine(const NarrowphaseEngine&) = delete;
  NarrowphaseEngine& operator=(const NarrowphaseEngine&) = delete;

  void set_job_system(JobSystem* job_system);
  void set_worker_count(std::uint32_t workers);
  std::uint32_t worker_count() const;

  Result<NarrowphaseOutput> generate(const NarrowphaseRunInput& input,
                                     const NarrowphaseConfig& config);

  // Metrics of the most recent failed generate() run (the Error
  // path carries no output). Zeroed until the first failure.
  NarrowphaseMetrics last_failed_metrics() const;

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

// --- Teleport contact invalidation (design doc section 10) ------------------

enum class ContactInvalidationReason {
  TeleportCommitted,
  BodyDestroyed,
  ShapeChanged,
  WorldInstanceChanged,
  RegionUnloaded,
};

const char* to_string(ContactInvalidationReason reason);

}  // namespace wf::physics
