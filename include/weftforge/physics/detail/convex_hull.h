#pragma once

// WEFTFORGE physics: convex hull construction (WF-M5-002,
// TD-M5-002-04I internal parallelism).
//
// Self-built incremental beneath-beyond hull in double precision,
// following the classical incremental algorithm (Preparata &
// Shamos, Computational Geometry: An Introduction; incremental
// hull construction as in Barber, Dobkin & Huhdanpaa 1996). No
// third-party source is used. Degenerate inputs (too few distinct
// points, collinear, coplanar, non-finite) are named rejections;
// the finished hull is validated (closed oriented manifold,
// positive volume, every input point inside within tolerance)
// before it is returned — a hull that fails validation is a cook
// error, never a silently wrong shape (risk R-M5-04).
//
// TD-04I (WF-M6-KICKOFF-REVIEW-001): for n >= threshold unique
// points the builder partitions the canonical point set into
// deterministic octants (pure function of the input: centroid
// sign bits; in-partition order by Morton key -> point index),
// builds sub-hulls concurrently through the JobSystem with a
// work-helping merge thread, and merges by re-running the
// serial builder on the union of sub-hull vertices (M1). A
// shared coplanar canonicalization (Path A) runs on both the
// serial and parallel paths so outputs are bit-identical; six
// named fallback triggers discard parallel work and run the
// serial builder. Cancellation is cooperative: 64-insert
// quantum polls, 4096-face scan-chunk polls, and an 8 ms time
// fallback, each counted separately.

#include <atomic>
#include <cstdint>
#include <vector>

#include "weftforge/core/math.h"
#include "weftforge/core/result.h"
#include "weftforge/physics/collision_shape.h"
#include "weftforge/physics/detail/hull_enable_policy.h"

namespace wf {
class JobSystem;
}  // namespace wf

namespace wf::physics::detail {

struct HullBuildResult {
  std::vector<Vec3> vertices;   // hull vertices only (float, as input)
  std::vector<HullFace> faces;  // outward-oriented triangles
  double volume = 0.0;          // m^3, positive
};

// Serial-fallback triggers (design s.6, named; index = trigger-1).
enum class HullFallbackReason : std::uint32_t {
  None = 0,
  EffectivePartitionsBelowTwo = 1,
  SubBuildDegenerate = 2,
  CanonicalizationGuardBand = 3,
  MergeNonManifold = 4,
  TransientCapExceeded = 5,
  MergeConsistencyAssertion = 6,
};

// Cook observability (Q-D/A5 reporting surface). Peak terms
// follow Peak <= Peak_input + Peak_output + C*n + O(1) with
// capacity and size reported separately (S21 reserve口径:
// capacities are exact reserves, never growth overshoot).
struct HullCookStats {
  bool parallel_attempted = false;
  bool parallel_used = false;      // false when a fallback ran serial
  bool cancelled = false;          // terminal state was cancellation
  bool partial_discarded = false;  // A4: partial work dropped, unpublished
  std::uint32_t unique_points = 0;
  std::uint32_t effective_partitions = 0;
  std::uint32_t degree = 1;  // concurrent sub-build slots incl. cook thread
  HullFallbackReason fallback_reason = HullFallbackReason::None;
  std::uint64_t fallback_counts[6] = {};
  // Cancellation mechanism counters (independently observable).
  std::uint64_t quantum_polls = 0;
  std::uint64_t scan_chunk_polls = 0;
  std::uint64_t time_fallback_polls = 0;
  double max_work_slice_ms = 0.0;     // longest span between polls
  double max_tail_latency_ms = 0.0;   // poll span bracketing cancel sighting
  // Peak-memory formula terms (bytes).
  std::uint64_t peak_input_bytes = 0;
  std::uint64_t peak_output_bytes = 0;
  std::uint64_t peak_linear_bytes = 0;   // C*n term
  std::uint64_t peak_constant_bytes = 0; // O(1) term
  std::uint64_t capacity_bytes = 0;      // sum of buffer capacities
  std::uint64_t size_bytes = 0;          // sum of buffer sizes
  double build_ms = 0.0;
  // Stage split (WF-M6-010 end-to-end re-evaluation):
  // cook = partition + sub-builds, merge = merge builder,
  // write = canonicalize + assemble. Serial path reports
  // merge_ms = 0 and its builder time under subbuild_wall_ms.
  std::uint32_t union_size = 0;  // M1 union vertex count (0 = serial)
  double partition_ms = 0.0;
  double subbuild_wall_ms = 0.0;
  double merge_ms = 0.0;
  double canonicalize_ms = 0.0;
  double assemble_ms = 0.0;
  // Conditional-enablement observability (WF-M6-013): set only
  // when internal_parallel=true. policy_permitted is the final
  // two-stage verdict (pre-cook AND pre-merge); a pre-merge
  // deny overwrites the tentative pre-cook permit.
  bool policy_evaluated = false;
  bool policy_permitted = false;
  HullPolicyReason policy_reason = HullPolicyReason::NotEvaluated;
  double union_ratio = 0.0;  // union_size / unique_points (0 = n/a)
  // Runtime perf-gate observability (WF-M6-016): set when a
  // HullPerfGateMonitor observed this cook (parallel_used)
  // or denied it (PerfGateTripped). perf_gate_ratio is
  // build_ms / calibrated serial estimate for this cook.
  bool perf_gate_evaluated = false;
  double perf_gate_ratio = 0.0;
  bool perf_gate_tripped = false;  // monitor state after this cook
};

struct HullCookOptions {
  // Internal parallelism enablement. internal_parallel=false
  // (default) reproduces the serial path exactly (canonicalized
  // output; see cook version note in collision_shape.h).
  bool internal_parallel = false;
  std::uint32_t min_points = 512;  // unique-point threshold (Q-C)
  JobSystem* job_system = nullptr;
  std::uint32_t degree = 1;        // sub-build slots incl. cook thread
  std::uint64_t transient_cap_bytes = 64ull * 1024 * 1024;
  // Conditional-enablement thresholds (WF-M6-013). Evaluated
  // only when internal_parallel=true; a deny runs the serial
  // builder. See hull_enable_policy.h for the threshold table.
  HullEnablePolicy enable_policy;
  // Runtime perf-gate monitor (WF-M6-016): when set, a
  // tripped gate denies with PerfGateTripped (serial runs)
  // and every published parallel cook is observed against
  // the calibrated serial cost model. Owned by the caller
  // (ShapeRegistry); nullptr = no runtime gate.
  HullPerfGateMonitor* perf_gate = nullptr;
  HullCookStats* stats = nullptr;  // optional observability sink
  // Test hook: per-partition artificial delay (ms) applied in
  // partition-index order to permute completion order.
  const std::vector<std::uint32_t>* partition_delay_ms = nullptr;
  // Test-only fault injection for fallback branches 4/6, which
  // are defensive bug-only paths: a successful sub-hull's
  // vertices span 3D and partitions are disjoint, so a
  // degenerate union (4) or union_count < 4 (6) cannot arise
  // from geometry. Production code never sets this.
  enum class TestFault { None, MergeFailure, UnionTruncate };
  TestFault test_fault = TestFault::None;
};

// Builds the convex hull of `points` (already validated finite by
// the caller; duplicates and interior/coplanar points are handled).
// `cancel_flag`, when set, aborts with Unavailable("shape cook
// cancelled") at the next checkpoint.
Result<HullBuildResult> build_convex_hull(const std::vector<Vec3>& points,
                                          const std::atomic<bool>* cancel_flag);

Result<HullBuildResult> build_convex_hull(const std::vector<Vec3>& points,
                                          const std::atomic<bool>* cancel_flag,
                                          const HullCookOptions& options);

}  // namespace wf::physics::detail
