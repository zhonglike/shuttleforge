#pragma once

// WEFTFORGE physics: Physics Observatory & Benchmark core
// (WF-M5-009 P1; design: docs/design/M5_009_OBSERVATORY_DESIGN.md,
// GPT design review 2026-12-09 docs/reviews/M5_009_DESIGN_REVIEW.md).
//
// The observatory is a READ-ONLY observer inside the physics
// runtime layer:
// - it has no physics write authority and never changes execution
//   order, step size, or solver decisions;
// - metrics are produced at their original positions (stage
//   metrics remain the single source of raw counts; the
//   observatory aggregates, it never recomputes physics
//   quantities by a second path);
// - observation never triggers extra collision/solve work or a
//   full-world traversal: recording is O(1) writes into
//   preallocated slots at the step boundary;
// - the physics thread performs no file writes, JSON work, or UI
//   work for observation; export/percentiles run on demand
//   outside the step;
// - observatory data never enters the determinism hash, any save
//   format, or authoritative state; saving with the observatory
//   at Full produces byte-identical files to saving with it Off.
//
// Levels (fixed at world creation): Off (Shipping default; zero
// observatory allocations, snapshot queries return Unavailable),
// Counters (development default; ring + cumulative counters),
// Full (editor default; + per-region splits and residency
// sampling). Shipping diagnostic builds may explicitly select
// Counters/Full through the world config.

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <mutex>
#include <span>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/physics/physics_types.h"
#include "weftforge/physics/shape_registry.h"
#include "weftforge/world/observatory.h"
#include "weftforge/world/world_coord.h"

namespace wf::physics {

enum class ObservatoryLevel {
  Off,
  Counters,
  Full,
};

const char* to_string(ObservatoryLevel level);

// Shipping defaults to Off; development builds to Counters. The
// editor selects Full explicitly. Any level may be selected
// explicitly through PhysicsWorldConfig (diagnostic builds).
inline constexpr ObservatoryLevel kDefaultObservatoryLevel =
#if defined(WF_SHIPPING)
    ObservatoryLevel::Off;
#else
    ObservatoryLevel::Counters;
#endif

// History ring: fixed capacity, overwrite-oldest, explicit
// overwrite accounting. The ring never grows, never allocates
// per step, and never participates in simulation computation.
inline constexpr std::size_t kObservatoryRingCapacity = 600;
// Hard memory bound for the Full ring (design s.10): the record
// is statically capped at 512 B, so the ring stays <= 300 KiB.
inline constexpr std::size_t kObservatoryRingBudgetBytes = 300u * 1024u;
inline constexpr std::size_t kAnomalyEventRingCapacity = 256;
inline constexpr std::size_t kActivationSampleCapacity = 128;

enum class PhysicsStage : std::size_t {
  Broadphase = 0,
  Narrowphase,
  ManifoldBuild,
  VelocitySolve,
  PositionSolve,
  Integration,
  RegionSync,
  Character,
  StepTotal,
  Count,
};

inline constexpr std::size_t kPhysicsStageCount =
    static_cast<std::size_t>(PhysicsStage::Count);
const char* to_string(PhysicsStage stage);

// One step's aggregated record. Fixed-size; written into a
// preallocated ring slot at the step boundary. Timings are
// wall-clock reporting values and are excluded from every
// determinism claim and hash. Anomaly fields are per-step deltas
// of the cumulative stage counters.
struct PhysicsStepRecord {
  std::uint64_t step_index = 0;
  double stage_ms[kPhysicsStageCount] = {};

  std::uint32_t bodies_total = 0;
  std::uint32_t bodies_awake = 0;
  std::uint32_t bodies_sleeping = 0;
  std::uint32_t bodies_kinematic = 0;
  std::uint32_t bodies_static = 0;

  std::uint32_t islands = 0;
  std::uint32_t largest_island = 0;
  std::uint32_t sleeping_islands = 0;
  std::uint32_t island_histogram[5] = {};

  std::uint64_t candidate_pairs_raw = 0;
  std::uint64_t candidate_pairs_eligible = 0;
  std::uint64_t candidate_pairs_emitted = 0;
  std::uint64_t false_positive_pairs = 0;
  std::uint64_t manifolds = 0;
  std::uint64_t contact_points = 0;
  std::uint64_t constraints = 0;
  std::uint64_t points_solved = 0;
  std::uint64_t dormant_points_skipped = 0;
  std::uint64_t duplicate_points_skipped = 0;
  std::uint64_t warm_start_hits = 0;    // per-step delta
  std::uint64_t warm_start_misses = 0;  // per-step delta

  std::uint32_t velocity_iterations_used = 0;
  std::uint32_t position_iterations_used = 0;
  std::uint32_t substeps_used = 1;

  // Per-step anomaly deltas (ADR-0012 s.13 kinds).
  std::uint64_t velocity_clamps = 0;
  std::uint64_t ccd_clamps = 0;
  std::uint64_t quarantine_events = 0;
  std::uint64_t depenetration_failures = 0;
  std::uint64_t suspended_constraints = 0;
  std::uint64_t surface_fallbacks = 0;
  std::uint64_t surface_invalid = 0;
  std::uint64_t surface_stale = 0;
  std::uint64_t broadphase_capacity_events = 0;
  std::uint64_t narrowphase_capacity_events = 0;
  std::uint64_t wakes = 0;
  std::uint64_t sleeps = 0;

  std::uint32_t regions_present = 0;
  std::uint32_t regions_active = 0;
  std::uint32_t regions_static_pending = 0;
  std::uint32_t regions_quiescent = 0;
  std::uint32_t regions_deferred = 0;

  double false_positive_rate() const {
    if (candidate_pairs_eligible == 0) return 0.0;
    return static_cast<double>(false_positive_pairs) /
           static_cast<double>(candidate_pairs_eligible);
  }
  double warm_hit_rate() const {
    const std::uint64_t total = warm_start_hits + warm_start_misses;
    if (total == 0) return 0.0;
    return static_cast<double>(warm_start_hits) / static_cast<double>(total);
  }
};

static_assert(sizeof(PhysicsStepRecord) <= 512,
              "step record must stay within the 300 KiB ring budget");

// Unified percentile definition (all observatory percentiles and
// benchmark reports): nearest-rank over ascending-sorted samples,
// rank = ceil(p/100 * n) clamped to [1, n]; value = sorted[rank-1].
// Empty input yields 0. The definition is fixed so independent
// recomputation in tests matches bit-for-bit on the same window.
double physics_percentile_sorted(std::span<const double> sorted_ascending, double p);

struct StagePercentiles {
  double mean = 0.0;
  double p50 = 0.0;
  double p95 = 0.0;
  double p99 = 0.0;
  double min = 0.0;
  double max = 0.0;
  std::size_t samples = 0;
};

// --- Anomalies (ADR-0012 s.13) -------------------------------------------
// Dual channel: exact counters plus structured events, emitted
// per occurrence 1:1 with the counters (WF-M5-009 P3-01): every
// recorded occurrence produces exactly one event, so
// sum(counts) == events_emitted whenever no recording failure
// intervened. Emission is O(ring capacity) per intake batch —
// the ring retains the newest occurrences with contiguous
// sequence numbers and counts every overwritten occurrence in
// events_dropped_overflow, so loss is always diagnosable
// (retained == events_emitted - events_dropped_overflow).
// Recording itself can fail (invalid kind, zero-count discrete
// intake, sequence exhaustion); every failure increments
// record_failures instead of vanishing. Events never modify
// physics state, are never written to disk on the physics
// thread (recording is ring writes only; export runs on demand
// outside the step), and no user callback is invoked during
// recording — consumers pull events via anomaly_events() /
// snapshot() outside the step, so recording cannot re-enter
// PhysicsWorld.

enum class AnomalyKind : std::size_t {
  VelocityClamp = 0,
  CcdClamp,
  Quarantine,
  DepenetrationFailure,
  SuspendedConstraint,
  SurfaceFallback,
  SurfaceInvalid,
  SurfaceStale,
  BroadphaseCapacity,
  NarrowphaseCapacity,
  RegionBudgetDeferral,
  Count,
};

inline constexpr std::size_t kAnomalyKindCount = static_cast<std::size_t>(AnomalyKind::Count);
const char* to_string(AnomalyKind kind);

struct AnomalyEvent {
  AnomalyKind kind = AnomalyKind::VelocityClamp;
  std::uint64_t step_index = 0;
  BodyId body = kInvalidBodyId;
  world::ChunkCoord region{};
  int stage = -1;              // PhysicsStage ordinal, -1 = n/a
  std::uint64_t count = 1;     // always 1: one event per occurrence (P3-01)
  // Monotonic emission sequence (WF-M5-009 P2): assigned by the
  // observatory at push time, starting at 1. Gaps between the
  // oldest retained sequence and 1 (or between retained events)
  // identify ring-overwrite loss exactly; the event browser
  // reports them instead of silently presenting a partial ring
  // as complete history.
  std::uint64_t sequence = 0;
};

struct AnomalySummary {
  std::uint64_t counts[kAnomalyKindCount] = {};
  std::uint64_t events_emitted = 0;
  std::uint64_t events_dropped_overflow = 0;  // ring overwrites, exposed
  std::uint64_t record_failures = 0;          // recording itself failed
  // Events currently retained in the ring (emitted - dropped).
  std::uint64_t events_retained() const {
    return events_emitted - events_dropped_overflow;
  }
  std::uint64_t total_counts() const {
    std::uint64_t total = 0;
    for (std::uint64_t count : counts) total += count;
    return total;
  }
};

// --- Memory accounting ------------------------------------------------------
// Per-category byte accounting from the owning structures'
// container capacities (C++ requested bytes, the 008 S21 scope;
// allocator-internal overhead is excluded and disclosed, never
// silently zeroed into a category). Exact categories track known
// allocations; anything not attributable lands in Unclassified.
// In-use vs evictable: evictable bytes are releasable without
// changing any simulation outcome (shape cache); everything else
// is in-use. Shared allocations are counted once.

enum class MemoryCategory : std::size_t {
  Bodies = 0,
  Broadphase,
  Manifolds,
  WarmCache,
  ShapeSources,
  CookedGeometry,
  Bvh,
  ShapeCache,
  RegionRuntime,
  Observatory,
  Unclassified,
  Count,
};

inline constexpr std::size_t kMemoryCategoryCount =
    static_cast<std::size_t>(MemoryCategory::Count);
const char* to_string(MemoryCategory category);

struct MemoryCategoryBytes {
  std::uint64_t in_use = 0;
  std::uint64_t evictable = 0;
  bool exact = true;  // tracks known allocations exactly
};

struct MemoryReport {
  MemoryCategoryBytes categories[kMemoryCategoryCount];
  std::uint64_t total_in_use = 0;
  std::uint64_t total_evictable = 0;
  // Sum over exact categories; the exact-accounting difference
  // (accounted_exact_total - sum of exact categories) is zero by
  // construction and asserted in tests.
  std::uint64_t accounted_exact_total = 0;
  // Exposed components for independent verification.
  std::uint64_t body_count = 0;
  std::uint64_t body_record_bytes = 0;
  std::uint64_t body_bucket_bytes = 0;
  std::uint64_t manifold_count = 0;
  std::uint64_t manifold_point_capacity = 0;
  std::uint64_t manifold_record_bytes = 0;
  std::uint64_t point_record_bytes = 0;
  std::uint64_t contact_index_bytes = 0;
  std::uint64_t warm_entries = 0;
  std::uint64_t warm_entry_bytes = 0;
  std::uint64_t persistent_points = 0;
  std::uint64_t persistent_point_bytes = 0;
  // Disclosure: malloc metadata / arena slack is not tracked
  // (same scope as the 008 S21 measurement). No third-party
  // allocations exist in the physics runtime layer.
  bool allocator_overhead_tracked = false;
};

// --- Region observability ---------------------------------------------------

struct RegionObservability {
  std::size_t regions_present = 0;
  std::size_t regions_active = 0;
  std::size_t regions_static_pending = 0;
  std::size_t regions_quiescent = 0;
  std::size_t regions_deferred_now = 0;
  std::uint64_t activations_total = 0;
  std::uint64_t deferrals_total = 0;
  std::uint64_t unload_blocked_total = 0;
  std::uint64_t captures_total = 0;
  std::uint64_t restores_total = 0;
  // Activation wait: partition demand -> region Active.
  double activation_wait_mean_ms = 0.0;
  double activation_wait_p95_ms = 0.0;
  double activation_wait_max_ms = 0.0;
  std::uint64_t activation_wait_samples = 0;
  // StaticPending residency: region creation -> static ready.
  double static_pending_mean_ms = 0.0;
  double static_pending_max_ms = 0.0;
  std::uint64_t static_pending_samples = 0;
  double longest_current_deferral_ms = 0.0;
};

struct RegionSplit {
  world::ChunkCoord coord{};
  int state = 0;  // RegionState ordinal
  std::uint32_t bodies_homed = 0;
  std::uint32_t bodies_awake = 0;
  std::uint32_t bodies_sleeping = 0;
};

// --- Region activation-wait explanation (WF-M5-009 P2) ---------------------
// One record per demanded region explaining its activation wait
// end to end on a single screen: when partition demand first
// appeared, how long the region waited (including StaticPending
// residency), every budget deferral's reason, and the final
// outcome. Records are ChunkCoord-keyed aggregates (no body or
// pointer state), bounded by kRegionWaitRecordCapacity; eviction
// of completed records is counted, never silent.

inline constexpr std::size_t kRegionWaitRecordCapacity = 512;

enum class RegionWaitOutcome {
  Waiting,        // demanded, not yet admitted/created
  Deferred,       // budget refused admission (see deferral fields)
  StaticPending,  // region created, statics not yet ready
  Active,         // static-ready (collidable)
  Departed,       // demand left before activation completed
};
const char* to_string(RegionWaitOutcome outcome);

struct RegionWaitRecord {
  world::ChunkCoord coord{};
  RegionWaitOutcome outcome = RegionWaitOutcome::Waiting;
  std::uint64_t demand_step = 0;        // first sync demanding the region
  std::uint64_t created_step = 0;       // region created (StaticPending start)
  bool created = false;
  std::uint64_t static_ready_step = 0;  // valid when outcome == Active
  std::uint64_t outcome_step = 0;       // step the outcome last changed
  std::uint32_t deferral_count = 0;     // distinct deferral episodes
  std::uint64_t first_deferral_step = 0;
  std::uint64_t last_deferral_step = 0;
  int last_deferral_category = -1;      // RegionBudgetCategory ordinal
  std::size_t last_deferral_limit = 0;
  std::size_t last_deferral_occupancy = 0;
  std::size_t last_deferral_demand = 0;
  // Derived durations in steps (0 while not applicable).
  std::uint64_t wait_steps() const {
    if (outcome == RegionWaitOutcome::Active) {
      return static_ready_step >= demand_step ? static_ready_step - demand_step : 0;
    }
    return outcome_step >= demand_step ? outcome_step - demand_step : 0;
  }
  std::uint64_t static_pending_steps() const {
    if (!created) return 0;
    const std::uint64_t end =
        outcome == RegionWaitOutcome::Active ? static_ready_step : outcome_step;
    return end >= created_step ? end - created_step : 0;
  }
};

// --- Persistence cost observability ----------------------------------------
// Intake is filled from the completed save/load reports after the
// operation finishes; no instrumentation sits inside the
// capture/serialization/hash path, so the 008 S21 peak
// composition is unchanged by construction (and re-proven by
// test). Observation never changes save bytes.

struct PersistenceObservation {
  bool is_save = true;
  bool ok = true;
  ErrorCode error_code = ErrorCode::Ok;
  double total_ms = 0.0;
  double capture_ms = 0.0;
  double write_ms = 0.0;
  double parse_ms = 0.0;
  double cook_wait_ms = 0.0;
  std::uint64_t bytes_written = 0;
  std::uint64_t bytes_read = 0;
  std::uint64_t descriptor_bytes = 0;
  std::uint64_t recook_ms = 0;  // load-time recook contribution
  std::size_t chunks_written = 0;
  std::size_t chunks_kept = 0;
  std::size_t chunks_loaded = 0;
  std::size_t chunks_dropped = 0;
  std::size_t retained_chunks = 0;
  std::size_t bodies_saved = 0;
  std::size_t bodies_loaded = 0;
  std::size_t shapes_cooked = 0;
  std::size_t discarded_teleports = 0;
  std::size_t dirty_chunks_at_start = 0;
  // Largest single-chunk snapshot resident during the save
  // (depth-1 pipeline): serialized bytes + stream buffer.
  std::uint64_t peak_snapshot_bytes = 0;
};

struct PersistenceSummary {
  std::uint64_t saves = 0;
  std::uint64_t loads = 0;
  std::uint64_t save_failures = 0;
  std::uint64_t load_failures = 0;
  double total_save_ms = 0.0;
  double total_load_ms = 0.0;
  double last_save_ms = 0.0;
  double last_load_ms = 0.0;
  double last_capture_ms = 0.0;
  double last_write_ms = 0.0;
  std::uint64_t total_bytes_written = 0;
  std::uint64_t total_bytes_read = 0;
  std::uint64_t total_descriptor_bytes = 0;
  std::uint64_t total_shapes_cooked_on_load = 0;
  std::uint64_t total_chunks_dropped = 0;
  std::uint64_t total_discarded_teleports = 0;
  std::uint64_t peak_snapshot_bytes = 0;  // max over saves
  std::uint64_t errors_by_code[16] = {};  // indexed by ErrorCode
  PersistenceObservation last;
  bool has_last = false;
};

// --- Snapshot / budgets / export -------------------------------------------

struct PhysicsSnapshot {
  ObservatoryLevel level = ObservatoryLevel::Off;
  std::uint64_t step_index = 0;
  std::uint64_t window_first_step = 0;
  std::uint64_t window_last_step = 0;
  std::size_t window_steps = 0;
  std::uint64_t ring_overwrites = 0;
  PhysicsStepRecord current;
  StagePercentiles stages[kPhysicsStageCount];
  double percentile_compute_ms = 0.0;
  AnomalySummary anomalies;
  RegionObservability regions;
  MemoryReport memory;
  ShapeCookObservability cook;
  PersistenceSummary persistence;
  std::vector<RegionSplit> region_splits;  // Full only
  // Region activation-wait explanations, sorted by coord
  // (WF-M5-009 P2). Evicted completed records are counted in
  // region_wait_evictions so a truncated history is visible.
  std::vector<RegionWaitRecord> region_waits;
  std::uint64_t region_wait_evictions = 0;
  // Window records (oldest first) the percentiles were computed
  // from, carried so consumers (editor history curves) do not
  // copy the ring a second time (WF-M5-009 P2 O4 optimization).
  std::vector<PhysicsStepRecord> window_records;
  // Retained anomaly events (oldest first, bounded by the ring
  // capacity) so diagnostic exports carry the event channel,
  // not only the counters (WF-M5-009 P3-05). Loss remains
  // visible through anomalies.events_dropped_overflow and the
  // sequence numbers.
  std::vector<AnomalyEvent> anomaly_events;
  // Wall-clock cost of the bounded copy taken under the
  // observatory lock for this snapshot (window + waits +
  // events), measured so the lock-hold cost is evidence, not
  // assumption (WF-M5-009 P3-05). Reporting only.
  double snapshot_copy_ms = 0.0;
  // Stage CPU stamps (WF-M7 B50 P0, GPT B49 approved):
  // thread CPU time (CLOCK_THREAD_CPUTIME_ID on Linux)
  // spent in the copy stage (reserve + lock copy) and
  // in the percentile stage, measured independently.
  // CPU and wall are strictly separate quantities:
  // snapshot_copy_ms / percentile_wall_ms are wall,
  // *_cpu_ms are thread CPU; neither substitutes for
  // the other and the 5ms gate bound is unchanged.
  // Reporting only; defaults 0 when unavailable.
  double snapshot_copy_cpu_ms = 0.0;
  double percentile_cpu_ms = 0.0;
  // Wall time of the percentile stage alone
  // (percentile_compute_ms total wall minus copy wall).
  double percentile_wall_ms = 0.0;
  // Execution context: hash of the calling thread id
  // that produced this snapshot (stage CPU stamps are
  // that thread's CPU, never another thread's).
  std::uint64_t snapshot_thread_id = 0;
  // Copy sub-stage attribution stamps (WF-M7 B53, GPT
  // 2026-12-16 06:47 approved): per-event thread-CPU
  // breakdown inside the copy stage so a single-point
  // copy_cpu outlier (B51 run5 7.09ms) can be attributed
  // to reserve/allocation, ring insert, region push_back
  // or events insert. Lock acquisition is wall-only
  // (blocking wait is not thread CPU). Reporting only;
  // 5ms gate unchanged; sub-stamps sum to <= copy_cpu
  // plus stamp overhead.
  double copy_reserve_cpu_ms = 0.0;
  double copy_lock_wait_wall_ms = 0.0;
  double copy_ring_cpu_ms = 0.0;
  double copy_region_cpu_ms = 0.0;
  double copy_events_cpu_ms = 0.0;
  // Residual decomposition stamps (WF-M7 B57, GPT
  // 2026-12-16 07:36): B56 found big copy_cpu spikes
  // (minflt=0) whose four sub-stamps sum to ~0.02ms
  // against copy_cpu ~1.34ms, i.e. ~1.3ms of thread
  // CPU in the intervals BETWEEN sub-stamps. These
  // three fields cover exactly those intervals so the
  // identity copy_cpu == reserve + lock_cpu + ring +
  // region + events + stamp_gap + tail holds by
  // construction: lock_cpu = reserve stamp -> lock
  // acquired (mutex acquisition + wall stamps);
  // stamp_gap = the two inter-substage stamp reads;
  // tail = events stamp -> copy end (unlock + wall
  // stamp). Reporting only; 5ms gate unchanged.
  double copy_lock_cpu_ms = 0.0;
  double copy_stamp_gap_cpu_ms = 0.0;
  double copy_tail_cpu_ms = 0.0;
  // Inner-cost stamps (WF-M7 B58, GPT 2026-12-16
  // 07:55): B57 closed the seven-segment identity and
  // showed big spikes rotate among segments as real
  // thread CPU. These fields subdivide the two spike
  // segments: reserve = probe + records + region +
  // events reserves (exact by construction); ring =
  // seg1 + seg2 inserts; events = seg1 + seg2 inserts.
  // Reporting only; 5ms gate unchanged.
  double copy_reserve_probe_cpu_ms = 0.0;
  double copy_reserve_records_cpu_ms = 0.0;
  double copy_reserve_region_cpu_ms = 0.0;
  double copy_reserve_events_cpu_ms = 0.0;
  double copy_ring_seg1_cpu_ms = 0.0;
  double copy_ring_seg2_cpu_ms = 0.0;
  double copy_events_seg1_cpu_ms = 0.0;
  double copy_events_seg2_cpu_ms = 0.0;
};

struct PhysicsBudgets {
  double step_p95_ms = 16.7;
  double max_stage_share = 1.0;  // stage P50 / step P50
  double max_false_positive_rate = 0.9;
  std::uint64_t max_memory_bytes = 0;  // 0 = unbounded
  double max_activation_wait_p95_ms = 250.0;
  double max_cook_queue_mean_ms = 50.0;
};

struct PhysicsBudgetViolation {
  std::string metric;
  double value = 0.0;
  double budget = 0.0;
};

// Versioned diagnostic export identity. Diagnostic exports are
// separate from saves and reproducible: the same snapshot and
// metadata always produce the same bytes (no wall-clock fields).
struct DiagnosticMetadata {
  std::uint32_t schema_version = 1;
  std::string build_id;            // wf-<version>-<git revision>
  std::string physics_config_hash; // hex SHA-256 of physics config
  std::string benchmark_id;        // empty outside benchmarks
  ObservatoryLevel level = ObservatoryLevel::Off;
  std::uint64_t step_begin = 0;
  std::uint64_t step_end = 0;
};

std::string physics_build_id();
std::string physics_export_json(const PhysicsSnapshot& snapshot,
                                const DiagnosticMetadata& metadata);
std::string physics_export_text(const PhysicsSnapshot& snapshot,
                                const DiagnosticMetadata& metadata);
std::vector<PhysicsBudgetViolation> physics_evaluate_budgets(
    const PhysicsSnapshot& snapshot, const PhysicsBudgets& budgets);
// Plain-view bridge into the world Observatory (no physics
// dependency on the world side).
world::PhysicsStatsView make_physics_stats_view(const PhysicsSnapshot& snapshot);

// --- The observatory ---------------------------------------------------------
// Owned per PhysicsWorld (no globals). All recording entry points
// are allocation-free after construction; snapshot/percentile/
// export work runs on demand outside the step. The observatory
// holds no BodyId- or pointer-keyed state: aggregates are counts
// and ChunkCoord-keyed splits computed at snapshot time, so body
// churn and world destroy/recreate cannot dangle or pollute it.
// Thread safety (WF-M5-009 P2): writers and readers are
// mutex-guarded so the editor UI can pull snapshots on its own
// thread while physics steps on another; the writer lock is
// taken once per step and reader copies are bounded, with
// percentile computation outside the lock. level_ is immutable
// after construction.

class PhysicsObservatory {
 public:
  explicit PhysicsObservatory(ObservatoryLevel level);

  PhysicsObservatory(const PhysicsObservatory&) = delete;
  PhysicsObservatory& operator=(const PhysicsObservatory&) = delete;

  ObservatoryLevel level() const { return level_; }
  bool enabled() const { return level_ != ObservatoryLevel::Off; }

  // Step-boundary intake (allocation-free). No-op at Off.
  void record_step(const PhysicsStepRecord& record);
  // Discrete anomaly intake (region deferrals, capacity events).
  void record_anomaly(AnomalyKind kind, std::uint64_t step_index, BodyId body,
                      world::ChunkCoord region, int stage, std::uint64_t count);
  // Region lifecycle samples (called from sync, outside the step).
  void record_activation_wait(double wait_ms);
  void record_static_pending_residency(double residency_ms);
  // Region activation-wait explanation intake (WF-M5-009 P2;
  // called from sync/activation paths, outside the step).
  // Demand is idempotent per episode: a re-demand after Active
  // or Departed starts a fresh record for the coord.
  void record_region_demand(world::ChunkCoord coord, std::uint64_t step_index);
  void record_region_deferral(world::ChunkCoord coord, std::uint64_t step_index,
                              int category, std::size_t limit, std::size_t occupancy,
                              std::size_t demand);
  void record_region_created(world::ChunkCoord coord, std::uint64_t step_index);
  void record_region_static_ready(world::ChunkCoord coord, std::uint64_t step_index);
  void record_region_departed(world::ChunkCoord coord, std::uint64_t step_index);
  std::vector<RegionWaitRecord> region_waits() const;  // sorted by coord
  std::uint64_t region_wait_evictions() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return region_wait_evictions_;
  }
  // Persistence intake (called after save/load completes).
  void record_persistence(const PersistenceObservation& observation);

  // On-demand queries (outside the step). At Off, snapshot()
  // returns Unavailable naming the level.
  Result<PhysicsSnapshot> snapshot(const MemoryReport& memory,
                                   const ShapeCookObservability& cook,
                                   const RegionObservability& regions,
                                   std::vector<RegionSplit> region_splits) const;
  // Window records in step order (oldest first). Empty at Off.
  std::vector<PhysicsStepRecord> window_records() const;
  std::vector<AnomalyEvent> anomaly_events() const;  // oldest first
  AnomalySummary anomaly_summary() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return anomalies_;
  }
  PersistenceSummary persistence_summary() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return persistence_;
  }
  std::uint64_t ring_overwrites() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return ring_overwrites_;
  }
  std::size_t window_size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return ring_count_;
  }
  // Self-reported resident bytes (ring + event ring + samples).
  std::uint64_t memory_bytes() const;
  void fill_activation_stats(RegionObservability& regions) const;

 private:
  // Emits `occurrences` per-occurrence events (lock held).
  // Bounded O(ring capacity) work regardless of the occurrence
  // count; counters were already advanced by the caller.
  void push_occurrences(AnomalyKind kind, std::uint64_t step_index, BodyId body,
                        world::ChunkCoord region, int stage,
                        std::uint64_t occurrences);
  std::vector<AnomalyEvent> anomaly_events_unlocked() const;
  std::vector<PhysicsStepRecord> window_records_unlocked() const;
  std::vector<RegionWaitRecord> region_waits_unlocked() const;
  void push_sample(double* ring, std::size_t& head, std::size_t& count, double value);
  RegionWaitRecord& wait_record_for(world::ChunkCoord coord, std::uint64_t step_index);

  mutable std::mutex mutex_;
  ObservatoryLevel level_;
  std::vector<PhysicsStepRecord> ring_;
  std::size_t ring_head_ = 0;  // next write slot
  std::size_t ring_count_ = 0;
  std::uint64_t ring_overwrites_ = 0;
  PhysicsStepRecord current_{};
  bool has_current_ = false;

  AnomalySummary anomalies_{};
  std::array<AnomalyEvent, kAnomalyEventRingCapacity> events_{};
  std::size_t events_head_ = 0;
  std::size_t events_count_ = 0;
  std::uint64_t next_event_sequence_ = 1;

  // Region wait explanations keyed by coord (insertion-ordered
  // eviction scans this map; capacity-bounded, evictions counted).
  std::map<world::ChunkCoord, RegionWaitRecord> region_waits_;
  std::uint64_t region_wait_evictions_ = 0;

  double activation_waits_[kActivationSampleCapacity] = {};
  std::size_t activation_head_ = 0;
  std::size_t activation_count_ = 0;
  double static_pending_[kActivationSampleCapacity] = {};
  std::size_t static_pending_head_ = 0;
  std::size_t static_pending_count_ = 0;

  PersistenceSummary persistence_{};
};

}  // namespace wf::physics
