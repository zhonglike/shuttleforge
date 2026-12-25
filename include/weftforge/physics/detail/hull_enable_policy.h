#pragma once

// WEFTFORGE physics: TD-M5-002-04I conditional enablement policy
// (WF-M6-013, WF-M6-BATCH3-REVIEW-001 remediation item 1).
//
// The internal-parallel hull cook is enabled only when this
// policy permits it. The policy is a pure function of measured
// cook inputs (unique point count, requested degree, JobSystem
// presence, and — after sub-builds — the M1 union ratio), so
// the enable/deny decision is deterministic and testable in
// isolation. A deny at either stage runs the serial builder;
// the serial output is bit-identical either way (Path A shared
// canonicalization), so the policy trades only time, never
// correctness. Default remains OFF (HullCookOptions::
// internal_parallel=false); this policy gates the opt-in path.
//
// Threshold table (calibrated on the third-batch measurements
// in docs/evidence/m6_td04i_remediation.md s.3, median-of-3,
// this VM, relative values only):
//
//   corpus         n     union/n  w4 ratio  verdict needed
//   sphere600      600   1.000    1.11      deny
//   sphere2000     2000  1.000    0.90      permit
//   random1000     1000  0.293    0.76      permit
//   interior-rich  1000  0.304    0.81      permit
//   coplanar-cube  750   0.255    0.67      permit
//   scale-mix      600   0.555    1.17*     permit (see note)
//
// *scale-mix absolute times are ~6 ms; its ratio sits inside
// VM noise (w8 measured 1.02). The policy permits it because
// its union shrinkage (0.555) predicts a merge saving; the
// binding performance gate is the sphere2000-class regression
// test, per the ruling.
//
// Derivation:
// - min_unique_points = 512: the Q-C threshold already
//   adjudicated for TD-04I. Below it, partition/sub-build
//   fixed overhead dominates any union saving; the serial
//   path is kept bit-for-bit.
// - min_degree = 2 and require_job_system: with a single
//   slot the "parallel" path is the serial builder plus
//   partition/merge overhead and can never win; measured
//   worker gains (sphere2000 w1 131.8 / w2 124.8 / w4 119.1
//   / w8 135.5 ms) show benefit only from degree >= 2, with
//   w4 the observed peak on this 1.5-CPU VM. The policy
//   permits degree >= 2 (w2 measured 0.94x serial) and
//   records the degree; degree 4 is the recommended target
//   configuration. Without a JobSystem there is no executor
//   for sub-build slots, so degree is nominal only -> deny.
// - Sphere-class (V ~= n) gate: union_ratio >= 0.95 means the
//   M1 merge re-runs the builder on essentially the full set
//   (measured merge share 0.91 at sphere2000, 0.75 at
//   sphere600); the only parallel saving is sub-build
//   overlap, which must amortize partition + merge overhead.
//   sphere600 (ratio 1.11) and sphere2000 (ratio 0.90)
//   bracket the crossover; linear interpolation in n puts it
//   near n ~= 1300. high_union_min_points = 1500 keeps a
//   conservative margin above the interpolated crossover:
//   sphere-class inputs below 1500 unique points are denied
//   at the pre-merge stage and fall back to serial.
// - Merge-share gate: the predicted merge share proxy is the
//   union ratio itself (merge builder cost scales with union
//   size relative to the serial full build; calibrated:
//   union_ratio 1.000 -> measured merge share 0.91,
//   union_ratio 0.293 -> 0.39, union_ratio 0.304 -> 0.51).
//   merge_share_limit = 0.95 is therefore the same boundary
//   as high_union_ratio: above it the merge dominates and
//   the sphere-class n gate decides. The absolute merge work
//   is additionally bounded by requiring union_size <
//   high_union_min_points inputs to take the serial path
//   whenever the union is sphere-class, so a large absolute
//   merge (>= 512 union vertices at ratio >= 0.95) is only
//   paid when n >= 1500 makes the overlap saving real.
// - Fallback conditions: any deny (pre-cook or pre-merge)
//   runs the serial builder in the same cook; the six named
//   serial-fallback triggers (HullFallbackReason) remain in
//   force inside the permitted path. Policy denies are
//   recorded separately (HullCookStats::policy_reason) and
//   are not fallback triggers.

#include <cmath>
#include <cstdint>
#include <mutex>

namespace wf::physics::detail {

// Named policy outcomes. NotEvaluated: internal_parallel was
// false (default-off path) or the input failed the <4-point
// rejection before policy evaluation.
enum class HullPolicyReason : std::uint32_t {
  NotEvaluated = 0,
  Permitted = 1,
  BelowMinPoints = 2,
  DegreeTooLow = 3,
  NoJobSystem = 4,
  HighUnionSmallN = 5,  // sphere-class union, n below crossover
  PerfGateTripped = 6,  // WF-M6-016: runtime perf gate tripped
  BelowCostFloor = 7,   // WF-M6-016: estimated serial cost too small
};

struct HullEnablePolicy {
  std::uint32_t min_unique_points = 512;
  std::uint32_t min_degree = 2;
  bool require_job_system = true;
  double high_union_ratio = 0.95;      // sphere-class boundary
  std::uint32_t high_union_min_points = 1500;  // crossover gate
  double merge_share_limit = 0.95;     // predicted merge share
  // WF-M6-016 cost floor: below this estimated serial
  // build time, partition/job fixed overhead cannot be
  // amortized (batch-5: random1000 serial 2.3 ms vs
  // parallel 4.3 ms). Stage 1 estimates with union=n
  // (upper bound); stage 2 re-estimates with the measured
  // union. Recalibrate with the serial cost model.
  double min_estimated_serial_ms = 10.0;
};

struct HullEnableInputs {
  std::uint32_t unique_points = 0;
  std::uint32_t degree = 1;  // requested slots incl. cook thread
  bool has_job_system = false;
  // Caller-raised minimum (HullCookOptions::min_points after
  // clamping); 0 = policy minimum only. The effective minimum
  // is max(policy, caller) so an explicit caller threshold
  // above the policy floor is honored, never lowered.
  std::uint32_t caller_min_points = 0;
  // Pre-merge stage only: M1 union statistics after sub-builds.
  bool union_known = false;
  std::uint32_t union_size = 0;
  double union_ratio = 0.0;  // union_size / unique_points
};

struct HullEnableDecision {
  bool permitted = false;
  HullPolicyReason reason = HullPolicyReason::NotEvaluated;
};

// Calibrated serial-build cost model (ms), WF-M6-016
// recalibration on batch-5 densification measurements
// (this VM, loadavg ~2.1, interleaved medians): serial
// sphere1200 36.6 / sphere1500 48.7 / sphere2000 92.8 ms;
// random1000 (union 272) 2.3 ms. The incremental
// builder's cost tracks union^1.5 * log2(union) (face
// count ~2*union, per-insertion visible scans) plus a
// linear term. Working estimate only: recalibrate with
// the threshold table when hardware, parallelism, cost
// structure or geometry distribution changes.
inline double estimate_serial_build_ms(std::uint32_t unique_points, std::uint32_t union_size) {
  const double n = static_cast<double>(unique_points);
  const double u = static_cast<double>(union_size);
  if (n < 2.0 || u < 2.0) return 0.0;
  double log2u = 0.0;
  double v = u;
  while (v >= 2.0) {
    v *= 0.5;
    log2u += 1.0;
  }
  double sqrt_u = u;
  for (int i = 0; i < 8; ++i) sqrt_u = 0.5 * (sqrt_u + u / sqrt_u);  // Newton sqrt
  return 9.4e-5 * u * sqrt_u * log2u + 0.001 * n;
}

// Pure enablement evaluation. Stage 1 (pre-cook) is called
// with union_known=false; stage 2 (pre-merge) re-evaluates
// with the measured union ratio. Both stages must permit for
// the parallel result to be published.
inline HullEnableDecision evaluate_hull_enable_policy(
    const HullEnablePolicy& policy, const HullEnableInputs& inputs) {
  const std::uint32_t effective_min =
      policy.min_unique_points > inputs.caller_min_points
          ? policy.min_unique_points
          : inputs.caller_min_points;
  if (inputs.unique_points < effective_min) {
    return {false, HullPolicyReason::BelowMinPoints};
  }
  if (inputs.degree < policy.min_degree) {
    return {false, HullPolicyReason::DegreeTooLow};
  }
  if (policy.require_job_system && !inputs.has_job_system) {
    return {false, HullPolicyReason::NoJobSystem};
  }
  // Cost floor (WF-M6-016): stage 1 uses the union=n
  // upper-bound estimate; stage 2 uses the measured union.
  const std::uint32_t estimate_union =
      inputs.union_known ? inputs.union_size : inputs.unique_points;
  if (estimate_serial_build_ms(inputs.unique_points, estimate_union) <
      policy.min_estimated_serial_ms) {
    return {false, HullPolicyReason::BelowCostFloor};
  }
  if (inputs.union_known) {
    // Predicted merge share proxy = union ratio (see header
    // derivation). Sphere-class unions merge-dominate; below
    // the crossover n the overlap saving cannot pay for the
    // full-size merge, so deny and run serial.
    const double predicted_merge_share = inputs.union_ratio;
    if (inputs.union_ratio >= policy.high_union_ratio &&
        predicted_merge_share >= policy.merge_share_limit &&
        inputs.unique_points < policy.high_union_min_points) {
      return {false, HullPolicyReason::HighUnionSmallN};
    }
  }
  return {true, HullPolicyReason::Permitted};
}

// ---------------------------------------------------------------------------
// Runtime performance gate (WF-M6-016, WF-M6-BATCH4-REVIEW-001
// default-off-removal evidence item 3: full-load red-gate
// disposition rule, finalized here).
//
// Disposition: AUTO-FALLBACK. Each policy-permitted parallel
// cook is observed against a calibrated serial cost model
// (estimate_serial_build_ms). A cook whose measured parallel
// time reaches the model serial time (ratio >= 1.00) records
// a violation; two CONSECUTIVE violations trip the gate.
// While tripped, the policy denies with PerfGateTripped and
// the cook runs the serial builder in the same call
// (bit-identical output; the parallel path is not retried).
// A permitted cook below 1.00 resets the consecutive
// counter. The trip clears only on an explicit reset()
// (a recalibration event), never automatically, so the gate
// cannot oscillate. Every observation, violation and trip
// is counted in the monitor and mirrored into HullCookStats
// (registration), so the red gate is both acted on and
// auditable. Alternatives rejected: retry (repeats the same
// cost), degree degrade (unproven benefit), register-only
// (batch-4 full-load ratios 1.03-1.06 would persist
// unhandled). Worst case per trip episode is bounded: at
// most max_consecutive_violations slow cooks, then serial
// cost until recalibration.
//
// The serial cost model is a calibrated working estimate
// (this VM, batch-4/5 measurements), not a universal
// constant: recalibrate it together with the threshold
// table when hardware, parallelism, cost structure or
// geometry distribution changes (same rule as the 1500
// working threshold).
// ---------------------------------------------------------------------------

struct HullPerfGateConfig {
  double violation_ratio = 1.00;
  std::uint32_t max_consecutive_violations = 2;
};

struct HullPerfGateSnapshot {
  std::uint64_t observed_cooks = 0;
  // Invalid samples (non-finite timings, serial estimate
  // <= 0, negative parallel time): counted by name, never
  // treated as a good cook (WF-M7-BATCH2-REVIEW-001 parity
  // semantics: an invalid sample must not reset the
  // consecutive-violation window or trip the gate).
  std::uint64_t invalid_samples = 0;
  std::uint64_t violations = 0;
  std::uint32_t consecutive_violations = 0;
  std::uint64_t trips = 0;
  bool tripped = false;
  double last_ratio = 0.0;
  double worst_ratio = 0.0;
};

class HullPerfGateMonitor {
 public:
  HullPerfGateMonitor() = default;
  explicit HullPerfGateMonitor(HullPerfGateConfig config) : config_(config) {}

  // Observes one completed policy-permitted parallel cook.
  // Returns true when this observation trips the gate.
  // Thread-safe: concurrent cooks may observe in parallel.
  bool observe(double parallel_ms, double serial_estimate_ms) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!std::isfinite(parallel_ms) || !std::isfinite(serial_estimate_ms) ||
        serial_estimate_ms <= 0.0 || parallel_ms < 0.0) {
      ++snapshot_.invalid_samples;
      return false;
    }
    const double ratio = parallel_ms / serial_estimate_ms;
    ++snapshot_.observed_cooks;
    snapshot_.last_ratio = ratio;
    if (ratio > snapshot_.worst_ratio) snapshot_.worst_ratio = ratio;
    if (ratio >= config_.violation_ratio) {
      ++snapshot_.violations;
      ++snapshot_.consecutive_violations;
      if (!snapshot_.tripped &&
          snapshot_.consecutive_violations >= config_.max_consecutive_violations) {
        snapshot_.tripped = true;
        ++snapshot_.trips;
        return true;
      }
      return false;
    }
    snapshot_.consecutive_violations = 0;
    return false;
  }

  bool tripped() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return snapshot_.tripped;
  }
  HullPerfGateSnapshot snapshot() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return snapshot_;
  }
  HullPerfGateConfig config() const { return config_; }

  // Recalibration event: clears the trip and counters.
  void reset() {
    std::lock_guard<std::mutex> lock(mutex_);
    snapshot_ = HullPerfGateSnapshot{};
  }

 private:
  HullPerfGateConfig config_;
  HullPerfGateSnapshot snapshot_;
  mutable std::mutex mutex_;
};

}  // namespace wf::physics::detail
