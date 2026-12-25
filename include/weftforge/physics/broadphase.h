#pragma once

// WEFTFORGE physics: WEFT BROADPHASE & SPATIAL QUERY interface
// (WF-M5-003, ADR-0012 sections 4, 5, 7, 9, 12).
//
// SCOPE — read before use: this header defines the candidate-
// generation input snapshot, canonical pair identity, the single
// centralized filtering rule set, eligibility semantics, pair
// ownership, capacity/generation contracts, and observability
// metrics, plus pure predicates the production implementation
// (production_broadphase.h) and its tests share.
//
// Contract summary (docs/design/M5_003_BROADPHASE_DESIGN.md,
// design review docs/reviews/M5_003_DESIGN_REVIEW.md):
// - Broadphase screens candidates; it never proves collision.
//   False positives are allowed, missed candidates are forbidden.
// - Pairs are normalized (min BodyId, max BodyId), generated
//   exactly once, and stably sorted independent of worker count
//   and task completion order (ADR-0012 section 4 determinism).
//   Invariant: any two eligible tight AABBs that overlap produce
//   their pair exactly once (coverage registration + shared-
//   registration ownership, shared_pair_owner_region).
// - Participation: solver candidacy requires at least one Dynamic
//   body. Dynamic-Kinematic pairs ARE solver candidates (a
//   character pushing a dynamic body must generate a pair);
//   Kinematic-Static, Kinematic-Kinematic, and Static-Static
//   pairs are query/sweep-only.
// - Filtering is centralized: pair generation and every spatial
//   query consult the same rule functions in this header. No query
//   implements its own divergent filter logic.
// - Unbounded plane shapes never enter a finite-AABB index; they
//   live on a separate unbounded list and pair through the exact
//   plane/AABB candidate predicate below.
// - Generations: queries read one completely published immutable
//   generation; a new generation is built, validated, and only
//   then atomically published. max_pairs overflow fails with
//   CapacityExceeded and never publishes an incomplete set.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/physics/physics_region.h"
#include "weftforge/physics/physics_types.h"
#include "weftforge/world/world_coord.h"

namespace wf::physics {

// World-space axis-aligned bounding box in double meters (ADR-0012
// section 1: world-boundary transforms are double). Bounds are
// inclusive: touching boxes overlap.
struct BroadphaseAabb {
  world::WorldPosition min{};
  world::WorldPosition max{};

  bool valid() const;
  bool overlaps(const BroadphaseAabb& other) const;
  BroadphaseAabb expanded(double margin_m) const;
  BroadphaseAabb united(const BroadphaseAabb& other) const;
  world::WorldPosition center() const;
  // Half extents per axis (max - min) / 2; negative if invalid.
  Vec3 half_extents() const;
  double surface_area() const;
  bool contains(const BroadphaseAabb& other) const;
};

// Canonical candidate pair identity. Invariant: a < b (BodyId
// order). Construct through make_broadphase_pair; raw construction
// must preserve the invariant (canonicalize_pairs restores it).
struct BroadphasePair {
  BodyId a = kInvalidBodyId;
  BodyId b = kInvalidBodyId;

  bool operator==(const BroadphasePair& other) const { return a == other.a && b == other.b; }
  bool operator!=(const BroadphasePair& other) const { return !(*this == other); }
  bool operator<(const BroadphasePair& other) const {
    if (a != other.a) return a < other.a;
    return b < other.b;
  }
};

struct BroadphasePairHash {
  std::size_t operator()(const BroadphasePair& pair) const noexcept {
    const std::size_t ha = BodyIdHash{}(pair.a);
    const std::size_t hb = BodyIdHash{}(pair.b);
    return ha ^ (hb + 0x9E3779B97F4A7C15ull + (ha << 6) + (ha >> 2));
  }
};

// Normalized pair for two distinct valid bodies; std::nullopt for
// self-pairs and invalid IDs (never a fabricated pair).
std::optional<BroadphasePair> make_broadphase_pair(BodyId a, BodyId b);

// Normalizes every entry (a < b), drops self/invalid entries, sorts,
// and deduplicates. Returns the number of entries removed. The
// result is the canonical pair order every consumer (narrowphase,
// island formation, tests) relies on.
std::size_t canonicalize_pairs(std::vector<BroadphasePair>& pairs);

// Collision class bits for query/pair class masks.
inline constexpr std::uint32_t kCollisionClassStatic = 1u << 0;
inline constexpr std::uint32_t kCollisionClassDynamic = 1u << 1;
inline constexpr std::uint32_t kCollisionClassKinematic = 1u << 2;
inline constexpr std::uint32_t kCollisionClassAll =
    kCollisionClassStatic | kCollisionClassDynamic | kCollisionClassKinematic;

std::uint32_t collision_class_bit(BodyType type);

// Why a body or pair is excluded from broadphase participation.
// Exclusion is always named and countable (hard failure #11: no
// silent drops); metrics aggregate these reasons.
enum class BroadphaseExclusion {
  None,
  InvalidBodyId,     // BodyId invalid
  NoShape,           // body carries no collision shape
  ShapeNotReady,     // shape cook Pending/Cooking/Failed/Cancelled
  RegionInactive,    // home region not resident/active
  InvalidAabb,       // finite body with invalid/non-finite AABB
  FilteredByClass,   // class mask excludes the body's class
  FilteredByLayerMask,
  SelfPair,          // same BodyId on both sides (incl. sub-shapes)
  StaticStaticPair,  // neither body can move: no solver pair needed
  NonDynamicPair,    // kinematic vs static/kinematic: no solver pair
  ForbiddenPair,     // explicit forbidden-pair list
};

const char* to_string(BroadphaseExclusion reason);

// One body's broadphase input for a step. Built during step-boundary
// reconciliation (ADR-0012 sections 5, 7 phase 1) from registry
// state; immutable for the rest of the step.
struct BroadphaseBodyInput {
  BodyId id = kInvalidBodyId;
  ShapeHandle shape = kInvalidShapeHandle;
  BodyType type = BodyType::Dynamic;
  // Tight world AABB of the cooked shape under the body's current
  // transform (double). Ignored when unbounded_plane is true.
  BroadphaseAabb aabb;
  // Plane shapes are unbounded half-spaces (static only, WF-M5-002):
  // solid where plane_normal . p <= plane_offset (world space).
  bool unbounded_plane = false;
  Vec3 plane_normal{0.0f, 1.0f, 0.0f};
  double plane_offset = 0.0;
  world::ChunkCoord home_region{};
  // Every region the AABB overlaps, sorted, containing home_region.
  // Planes register in their home region only; plane candidacy is
  // evaluated per region against that region's finite bodies plus
  // border bodies (design doc section 5).
  std::vector<world::ChunkCoord> registered_regions;
  CollisionFilter filter;
  bool shape_ready = false;    // cook state == Ready at snapshot time
  bool region_active = false;  // home region active (not dormant)
  bool sleeping = false;       // solver may skip work; candidacy kept
  bool character = false;      // WEFT BODY marker (policy, not filter)
  // Per-body dynamic-tree fat margin in meters. Negative = derive
  // from BroadphaseConfig (base margin; PhysicsWorld sets an
  // explicit velocity/scale-aware value per body). Static bodies
  // always use zero margin regardless of this field.
  double fatten_margin_m = -1.0;
};

// Central filter configuration shared by pair generation and all
// spatial queries. forbidden_pairs must be canonical (see
// make_broadphase_filter_context).
struct BroadphaseFilterContext {
  std::uint32_t class_mask = kCollisionClassAll;
  std::vector<BroadphasePair> forbidden_pairs;  // canonical, sorted
};

// Builds a context with forbidden pairs normalized/deduplicated.
BroadphaseFilterContext make_broadphase_filter_context(
    std::uint32_t class_mask, std::vector<BroadphasePair> forbidden_pairs);

// Body-level eligibility (partner-independent): identity, shape,
// readiness, region activity, AABB validity, class mask.
BroadphaseExclusion broadphase_body_exclusion(const BroadphaseBodyInput& body,
                                              const BroadphaseFilterContext& context);

// Solver-pair eligibility: body eligibility for both sides, class
// participation (a solver pair needs at least one Dynamic body;
// static-static and kinematic-involved non-dynamic pairs produce no
// solver work — kinematic characters interact through queries and
// sweeps, ADR-0012 section 9), symmetric layer/mask rule
// ((a.layer & b.mask) && (b.layer & a.mask)), forbidden pairs.
// BroadphaseExclusion::None means the pair may be generated.
BroadphaseExclusion broadphase_pair_exclusion(const BroadphaseBodyInput& a,
                                              const BroadphaseBodyInput& b,
                                              const BroadphaseFilterContext& context);

// Exact plane/half-space vs AABB candidate test: true when the
// AABB intersects the solid half-space (min signed distance <= 0).
// This is a candidate test at bounds level; exact shape contact is
// WF-M5-004.
bool plane_aabb_candidate(const Vec3& plane_normal, double plane_offset,
                          const BroadphaseAabb& aabb);

// Tight bounds-level candidate test between two bodies: finite
// bodies use tight-AABB overlap; a plane body uses the exact
// half-space test; plane-plane uses half-space solid overlap.
// This is the tight filter applied during candidate generation.
bool broadphase_tight_pair_candidate(const BroadphaseBodyInput& a,
                                     const BroadphaseBodyInput& b);

// Deterministic shared-registration pair ownership: the smaller
// BodyId's home region when the other body is registered there,
// otherwise the smallest shared registered region (ChunkCoord
// order). Two overlapping AABBs always share a registered region
// under coverage registration, so exactly one region emits the
// pair. Falls back to the smaller body's home region when no
// shared region exists (non-overlapping inputs; generation never
// relies on the fallback for completeness).
world::ChunkCoord shared_pair_owner_region(const BroadphaseBodyInput& a,
                                           const BroadphaseBodyInput& b);

// Immutable per-step broadphase input. Bodies are sorted by BodyId
// with unique IDs (validate_broadphase_snapshot enforces).
struct BroadphaseInputSnapshot {
  std::uint64_t step_index = 0;
  std::vector<BroadphaseBodyInput> bodies;
};

// Sorts bodies by BodyId and each body's registered_regions.
// Returns the number of duplicate BodyId entries removed.
std::size_t canonicalize_broadphase_snapshot(BroadphaseInputSnapshot& snapshot);

// Named-error validation: sorted unique BodyIds, finite AABBs for
// finite bodies, finite non-zero plane normals, registered_regions
// sorted/unique and containing home_region. A snapshot that fails
// validation must never reach an index (no silent repair).
Status validate_broadphase_snapshot(const BroadphaseInputSnapshot& snapshot);

// Index configuration. Changes are staged by PhysicsWorld and
// take effect at step boundaries. Defaults are benchmark-set
// starting points (design doc section 7).
struct BroadphaseConfig {
  double border_margin_m = kDefaultBorderMarginMeters;  // residency margin (not a correctness input)
  double fatten_margin_m = 0.1;    // dynamic-tree base fat AABB margin
  // Dynamic margin grows with speed: margin = base + speed *
  // step_seconds * dynamic_fatten_velocity_scale, capped at
  // dynamic_fatten_max_margin_m (0 = no cap beyond base growth).
  double dynamic_fatten_velocity_scale = 1.0;
  double dynamic_fatten_max_margin_m = 1.0;
  double grid_cell_size_m = 4.0;   // retained for benchmark candidates
  // Emitted-pair budget. 0 = unbounded. Overflow fails generation
  // with CapacityExceeded; no incomplete set is published.
  std::size_t max_pairs = 0;
};

Status validate_broadphase_config(const BroadphaseConfig& config);

// Capacity failure report (design-review ruling 3). pair_count is
// the exact emitted-pair count generation reached (counting
// completes even when pair storage stops at the budget).
struct BroadphaseCapacityReport {
  bool exceeded = false;
  std::size_t pair_count = 0;       // emitted pairs generation reached
  std::size_t raw_pair_count = 0;   // raw structure candidates seen
  std::size_t max_pairs = 0;        // budget in effect
  std::uint64_t generation = 0;     // published generation preserved
  std::uint64_t step_index = 0;
  std::vector<world::ChunkCoord> regions;  // sorted involved regions
};

struct BroadphaseGenerationInfo {
  std::uint64_t generation = 0;
  std::uint64_t step_index = 0;
  std::size_t bodies = 0;
  std::size_t regions = 0;
  std::size_t pairs = 0;
};

// Observability output consumed by WF-M5-009.
// - candidate_pairs_raw: unique structure candidates after pair
//   ownership (fat-AABB screening output, before filtering).
// - candidate_pairs_eligible: raw candidates passing pair
//   exclusion (participation/layer-mask/forbidden/body rules).
// - candidate_pairs: emitted pairs after tight filtering; equals
//   tight_overlap_pairs (eligible tight-overlap pairs).
// - false_positive_pairs: eligible raw candidates failing the
//   tight test (structure artifacts: fat AABBs). Candidate
//   completeness (every eligible tight pair is emitted) is the
//   hard gate; the false-positive rate is the quality metric.
struct BroadphaseMetrics {
  std::uint64_t generation = 0;
  std::uint64_t step_index = 0;
  std::uint64_t bodies_considered = 0;
  std::uint64_t bodies_excluded = 0;
  std::uint64_t bodies_indexed = 0;
  std::uint64_t excluded_no_shape = 0;
  std::uint64_t excluded_not_ready = 0;
  std::uint64_t excluded_region_inactive = 0;
  std::uint64_t excluded_invalid = 0;
  std::uint64_t candidate_pairs_raw = 0;
  std::uint64_t candidate_pairs_eligible = 0;
  std::uint64_t candidate_pairs = 0;      // emitted, canonical
  std::uint64_t tight_overlap_pairs = 0;  // eligible tight-AABB pairs
  std::uint64_t false_positive_pairs = 0;
  std::uint64_t pairs_excluded_participation = 0;
  std::uint64_t pairs_excluded_layer_mask = 0;
  std::uint64_t pairs_excluded_forbidden = 0;
  std::uint64_t pairs_excluded_body = 0;
  std::uint64_t peak_candidate_pairs = 0;
  std::uint64_t capacity_exceeded_count = 0;
  std::uint64_t generation_failures = 0;
  std::uint64_t node_visits = 0;
  std::uint64_t cell_visits = 0;
  std::uint64_t query_count = 0;
  std::uint64_t query_candidates_screened = 0;
  std::uint64_t static_rebuilds = 0;
  std::uint64_t dynamic_inserts = 0;
  std::uint64_t dynamic_updates = 0;
  std::uint64_t dynamic_removes = 0;
  std::uint32_t static_tree_max_depth = 0;
  std::uint32_t dynamic_tree_max_depth = 0;
  std::size_t region_count = 0;
  std::size_t memory_bytes = 0;
  double build_ms = 0.0;
  double update_ms = 0.0;
  double generate_ms = 0.0;
  double query_ms = 0.0;
  std::uint32_t worker_count = 1;

  double false_positive_rate() const {
    if (candidate_pairs_eligible == 0) return 0.0;
    return static_cast<double>(false_positive_pairs) /
           static_cast<double>(candidate_pairs_eligible);
  }
};

// Spatial index interface. Implementations must honor: candidate
// generations are built only at step boundaries from an immutable
// snapshot; generate_pairs completes, validates, and atomically
// publishes the candidate generation (or fails without touching
// the published generation) and returns its canonical pairs;
// results identical for any worker count.
class BroadphaseIndex {
 public:
  virtual ~BroadphaseIndex() = default;

  // Builds a candidate generation (trees + snapshot) without
  // publishing it. Queries keep reading the published generation.
  virtual Status build(const BroadphaseInputSnapshot& snapshot,
                       const BroadphaseConfig& config) = 0;
  // Generates pairs for the candidate generation, validates it,
  // and atomically publishes it on success. On failure (including
  // CapacityExceeded) the previously published generation remains
  // in effect and no incomplete pair set is exposed.
  virtual Result<std::vector<BroadphasePair>> generate_pairs(
      const BroadphaseFilterContext& context) = 0;
  virtual BroadphaseMetrics metrics() const = 0;
};

}  // namespace wf::physics
