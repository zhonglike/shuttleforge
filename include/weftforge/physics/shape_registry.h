#pragma once

// WEFTFORGE physics: collision-shape registry and async cook
// pipeline (WF-M5-002, ADR-0012 section 6).
//
// REAL IMPLEMENTATION: content-addressed deduplication, refcounted
// lifecycle with step-boundary frees, an explicit cook state
// machine (Pending/Cooking/Ready/Failed/Cancelled) over the M1
// JobSystem, cancellation/retry without dangling handles, a
// bounded cooked-shape cache, and cook-version invalidation with
// recook. Lifecycle correctness under mass create/cancel/unload/
// reload is the acceptance core of WF-M5-002.
//
// Ownership contract:
// - request_shape() returns a handle with one reference owned by
//   the caller. acquire/release adjust the refcount; bodies hold
//   their own reference through PhysicsWorld.
// - At refcount zero the entry is freed at the next step_boundary()
//   (never mid-step, never while its cook job is still running).
//   Acquiring before the boundary cancels the free.
// - A freed Ready shape moves into the bounded cache; re-requesting
//   the same source recreates the entry Ready with no recook.
// - Cook jobs hold shared ownership of their entry and of the
//   registry core, so cancellation, release, step-boundary frees,
//   and even registry shutdown cannot dangle a running cook. A
//   cook result is published atomically under the registry lock;
//   a cancelled cook publishes nothing.
// - Handles are (content hash, cook version). After a cook-version
//   bump, old-version handles fail acquire with ParseError and
//   must go through recook_shape(); bodies already holding them
//   keep their cooked geometry (the version governs new cooks,
//   not live geometry).

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/physics/collision_shape.h"
#include "weftforge/physics/detail/convex_hull.h"
#include "weftforge/physics/physics_types.h"

namespace wf {
class JobSystem;
}  // namespace wf

namespace wf::physics {

enum class ShapeState {
  Pending,    // cook queued, not yet running
  Cooking,    // cook job running
  Ready,      // cooked geometry available
  Failed,     // cook failed; error retained, retryable
  Cancelled,  // cook cancelled; no geometry, retryable
};

const char* to_string(ShapeState state);

struct ShapeRegistryConfig {
  // Non-owning. Null = synchronous cooking on the requesting
  // thread (deterministic; used by tests and headless tools).
  JobSystem* job_system = nullptr;
  // Bounded cooked-shape cache (entries). 0 disables the cache.
  std::size_t cache_capacity = 256;
  std::uint32_t cook_version = kCollisionCookVersion;
  // Cooked-shape cache byte budget (WF-M5-009 P3, TD-M5-002-01
  // retention policy): the cache is bounded by entries AND by
  // accounted bytes (retained source + cooked geometry + BVH,
  // per-entry standalone accounting). Oldest entries evict
  // first; an entry larger than the whole budget is not
  // retained. 0 = no byte bound (entry bound only). The
  // default aligns with the WF-M5-008 whole-save descriptor
  // budget (256 MiB). Live entries are never evicted: their
  // sources are load-bearing (retry/recook/content addressing/
  // 008 descriptor defense) and are released only by refcount.
  std::size_t cache_byte_budget = 256ull * 1024ull * 1024ull;
  // TD-M5-002-04I hull internal parallelism. Production
  // default OFF (restored 2026-12-12 per
  // WF-M6-BATCH6-REVIEW-001 governance deviation; see
  // docs/reviews/GOVERNANCE_DEVIATION_TD04I_DEFAULT.md):
  // a production config that does not explicitly opt in
  // resolves to OFF and cooks serially. Controlled opt-in
  // (explicit true) partitions hull cooks at/above the
  // unique-point threshold deterministically and builds
  // sub-hulls through the JobSystem under the two-stage
  // HullEnablePolicy + HullPerfGateMonitor AUTO-FALLBACK
  // (formal runtime constraints; removing the fallback
  // requires re-review). Output is bit-identical to serial
  // (shared canonicalization) or a named fallback runs
  // serial. Without a JobSystem the policy denies by name
  // and serial runs. M2 remains BLOCKED until a default-
  // enablement re-application passes GPT review.
  bool hull_internal_parallel = false;
  std::uint32_t hull_min_points = 512;
};

struct ShapeEvent {
  enum class Kind { Ready, Failed, Cancelled };
  Kind kind = Kind::Ready;
  ShapeHandle handle = kInvalidShapeHandle;
  Error error;  // set for Failed
};

// WF-M5-009 cook observability (TD-M5-002-04 measurement):
// per-kind cook timing bucketed by input scale, queue wait,
// cancellation latency, and finalize latency. Timings are
// wall-clock reporting values; they never feed cook decisions.
inline constexpr std::size_t kCookScaleBuckets = 5;
// Scale measure: hull input points / mesh triangles /
// heightfield cells (nx*nz) / compound children / 1 for
// primitives. Buckets: [0,16) [16,256) [256,4096)
// [4096,65536) [65536,inf).
std::size_t cook_scale_bucket(std::uint64_t scale_measure);
std::uint64_t shape_scale_measure(const ShapeDesc& desc);

struct CookKindBucketStats {
  std::uint64_t cooks = 0;
  double total_cook_ms = 0.0;
  double max_cook_ms = 0.0;
};

struct CookKindStats {
  std::uint64_t cooks = 0;         // finalized Ready
  std::uint64_t cooks_failed = 0;
  std::uint64_t cooks_cancelled = 0;
  std::uint64_t recooks = 0;       // cooks started via recook path
  double total_cook_ms = 0.0;
  double max_cook_ms = 0.0;
  double total_queue_ms = 0.0;     // request -> cook start
  std::uint64_t queue_samples = 0;
  double total_cancel_latency_ms = 0.0;  // cancel request -> Cancelled
  std::uint64_t cancel_samples = 0;
  double total_finalize_ms = 0.0;  // cook end -> terminal publish
  std::uint64_t finalize_samples = 0;
  CookKindBucketStats buckets[kCookScaleBuckets];
};

struct ShapeCookObservability {
  CookKindStats by_kind[8];  // indexed by ShapeKind
  std::size_t cooking_now = 0;
  std::size_t cooking_peak = 0;
  std::uint64_t total_cooks = 0;
  double total_cook_ms = 0.0;
};

// WF-M5-009 memory accounting (TD-M5-002-01 exposure): source /
// cooked geometry / BVH / cache split with in-use vs evictable
// classification. Bytes are container capacities of the actual
// held allocations (canonical source bytes; cooked containers),
// shared cooked shapes counted once. "Evictable" = cache
// entries releasable without changing any outcome.
struct ShapeMemoryAccounting {
  std::uint64_t source_bytes_in_use = 0;    // live entries' canonical bytes
  std::uint64_t source_bytes_evictable = 0; // cache entries' canonical bytes
  std::uint64_t cooked_bytes_in_use = 0;    // live cooked geometry (excl. BVH)
  std::uint64_t bvh_bytes_in_use = 0;
  std::uint64_t cache_bytes_evictable = 0;  // cache cooked geometry + BVH
  std::size_t entries = 0;
  std::size_t cache_entries = 0;
  std::size_t cooked_shapes_in_use = 0;     // deduped by pointer
  std::size_t cooked_shapes_cached = 0;
  // TD-M5-002-01 policy surface (WF-M5-009 P3): cache byte
  // budget in force, bytes currently charged against it, and
  // cumulative evictions (capacity, budget, explicit clear,
  // cook-version invalidation).
  std::uint64_t cache_byte_budget = 0;
  std::uint64_t cache_bytes_charged = 0;
  std::uint64_t cache_evictions = 0;
  std::uint64_t cache_bytes_reclaimed = 0;
};

struct ShapeRegistryStats {
  std::size_t entries = 0;
  std::size_t entries_ready = 0;
  std::size_t entries_cooking = 0;  // Pending + Cooking
  std::size_t entries_failed = 0;
  std::size_t entries_cancelled = 0;
  std::size_t cache_entries = 0;
  std::size_t cache_capacity = 0;
  std::size_t cache_bytes = 0;        // charged against the byte budget
  std::size_t cache_byte_budget = 0;  // 0 = unbounded
  std::uint64_t cache_evictions = 0;
  std::uint64_t cache_bytes_reclaimed = 0;
  std::uint64_t requests = 0;
  std::uint64_t dedup_hits = 0;   // request joined an existing entry
  std::uint64_t cache_hits = 0;   // request served from cooked cache
  std::uint64_t cooks_started = 0;
  std::uint64_t cooks_succeeded = 0;
  std::uint64_t cooks_failed = 0;
  std::uint64_t cooks_cancelled = 0;
  std::uint64_t entries_freed = 0;
  std::size_t cooked_bytes = 0;  // live entries + cache (estimated)
};

class ShapeRegistry {
 public:
  explicit ShapeRegistry(ShapeRegistryConfig config);
  ~ShapeRegistry();

  ShapeRegistry(const ShapeRegistry&) = delete;
  ShapeRegistry& operator=(const ShapeRegistry&) = delete;

  // Cancels outstanding cooks and waits (bounded) for running jobs
  // to observe cancellation. Later operations fail with ShutDown.
  void shutdown();
  bool is_shutdown() const;

  std::uint32_t cook_version() const;

  // Validates, hashes, and registers a shape source. Dedup: an
  // identical source returns the existing handle with refcount+1
  // and starts no new cook. Cache: a previously freed identical
  // source returns Ready immediately. Otherwise a cook starts
  // (async on the JobSystem, or inline when synchronous).
  // Errors: ShutDown; InvalidArgument (validation).
  Result<ShapeHandle> request_shape(const ShapeDesc& desc);

  // Refcount+1. Errors: NotFound (unknown handle); ParseError
  // (stale cook version — recook required); ShutDown.
  Status acquire_shape(ShapeHandle handle);
  // Refcount-1; at zero the entry frees at the next step boundary.
  // Errors: NotFound; InvalidArgument (refcount underflow).
  Status release_shape(ShapeHandle handle);

  bool shape_registered(ShapeHandle handle) const;
  Result<std::size_t> shape_refcount(ShapeHandle handle) const;
  Result<ShapeState> shape_state(ShapeHandle handle) const;
  // The retained cook error for Failed entries (Ok otherwise).
  Result<std::optional<Error>> shape_error(ShapeHandle handle) const;

  // Canonical source bytes of a registered (or cached) shape —
  // the exact byte string its content hash covers. WF-M5-008
  // descriptor registration full-byte-compares persisted
  // descriptors against these bytes (hash-collision defense,
  // design s.16.4). Errors: NotFound; ShutDown.
  Result<std::vector<std::uint8_t>> canonical_bytes(ShapeHandle handle) const;

  // Cooked geometry. Ready -> the shared immutable shape.
  // Pending/Cooking -> Unavailable naming the state. Cancelled ->
  // Unavailable (retry to cook again). Failed -> the cook error.
  Result<std::shared_ptr<const CookedShape>> cooked_shape(ShapeHandle handle) const;

  // Requests cancellation of a Pending/Cooking cook. The entry
  // transitions to Cancelled when the job observes it (polled at
  // step boundaries and by wait_ready); no geometry is published.
  // Errors: NotFound; InvalidArgument (not cooking).
  Status cancel_cook(ShapeHandle handle);
  // Resubmits a Failed/Cancelled cook from the retained source.
  // Errors: NotFound; InvalidArgument (not retryable in this state).
  Status retry_cook(ShapeHandle handle);
  // Bounded wait for a terminal state (Ready/Failed/Cancelled).
  // Returns the state; Timeout error if the bound elapses first.
  Result<ShapeState> wait_ready(ShapeHandle handle, double timeout_seconds);

  // Cook-version management. Bumping clears the cache (old-version
  // cooked data is dropped) and makes old-version handles stale
  // for acquire. Live entries keep their geometry and refcounts.
  Status set_cook_version(std::uint32_t version);
  // Recooks a stale handle's retained source at the current
  // version, returning the new handle (refcount 1). The old entry
  // is untouched; release it when done. Errors: NotFound;
  // ParseError (source data absent — entry and cache both gone).
  Result<ShapeHandle> recook_shape(ShapeHandle old_handle);

  // Step boundary: finalizes terminal cook jobs, frees zero-ref
  // entries into the cache, and queues lifecycle events. Called by
  // PhysicsWorld::step_once; safe to call any time.
  void step_boundary();
  std::vector<ShapeEvent> drain_events();

  // Explicitly reclaims every evictable cache entry (cooked
  // geometry + retained source), returning the charged bytes
  // reclaimed. Live entries are untouched: eviction only
  // forfeits recook avoidance, never a simulation outcome
  // (TD-M5-002-01 policy, WF-M5-009 P3).
  std::size_t clear_cache();

  ShapeRegistryStats stats() const;
  // TD-04I: statistics of the most recent hull cook (partition
  // count, fallback reason, cancellation counters, peak-memory
  // formula terms). Zeroed until a hull cook runs.
  detail::HullCookStats last_hull_cook_stats() const;
  // WF-M6-016 runtime perf gate: snapshot of the
  // auto-fallback monitor (observations/violations/trips)
  // and the recalibration reset that clears a trip.
  detail::HullPerfGateSnapshot hull_perf_gate_snapshot() const;
  void reset_hull_perf_gate();
  // WF-M5-009: cook timing/latency observability and accounted
  // memory split. Read-only; safe to call any time.
  ShapeCookObservability cook_observability() const;
  ShapeMemoryAccounting memory_accounting() const;
  // Same accounting written into `out` (zeroed first); reuses
  // registry scratch so repeated calls allocate nothing after
  // warmup (step-end observatory publication path).
  void memory_accounting_into(ShapeMemoryAccounting& out) const;
  // Monotonic counter bumped on every entry/cache mutation;
  // accounting is a pure function of registry state, so an
  // unchanged generation means cached accounting is exact.
  std::uint64_t accounting_generation() const;

 private:
  struct Impl;
  std::shared_ptr<Impl> impl_;
};

}  // namespace wf::physics
