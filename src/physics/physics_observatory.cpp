// WEFTFORGE physics: Physics Observatory core (WF-M5-009 P1).
// See physics_observatory.h for the read-only authority contract.

#include "weftforge/physics/physics_observatory.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <thread>
#if defined(__linux__)
#include <time.h>
#endif

#include "weftforge/build_info.h"

namespace wf::physics {

const char* to_string(ObservatoryLevel level) {
  switch (level) {
    case ObservatoryLevel::Off: return "Off";
    case ObservatoryLevel::Counters: return "Counters";
    case ObservatoryLevel::Full: return "Full";
  }
  return "Unknown";
}

const char* to_string(PhysicsStage stage) {
  switch (stage) {
    case PhysicsStage::Broadphase: return "broadphase";
    case PhysicsStage::Narrowphase: return "narrowphase";
    case PhysicsStage::ManifoldBuild: return "manifold_build";
    case PhysicsStage::VelocitySolve: return "velocity_solve";
    case PhysicsStage::PositionSolve: return "position_solve";
    case PhysicsStage::Integration: return "integration";
    case PhysicsStage::RegionSync: return "region_sync";
    case PhysicsStage::Character: return "character";
    case PhysicsStage::StepTotal: return "step_total";
    case PhysicsStage::Count: return "count";
  }
  return "unknown";
}

const char* to_string(AnomalyKind kind) {
  switch (kind) {
    case AnomalyKind::VelocityClamp: return "velocity_clamp";
    case AnomalyKind::CcdClamp: return "ccd_clamp";
    case AnomalyKind::Quarantine: return "quarantine";
    case AnomalyKind::DepenetrationFailure: return "depenetration_failure";
    case AnomalyKind::SuspendedConstraint: return "suspended_constraint";
    case AnomalyKind::SurfaceFallback: return "surface_fallback";
    case AnomalyKind::SurfaceInvalid: return "surface_invalid";
    case AnomalyKind::SurfaceStale: return "surface_stale";
    case AnomalyKind::BroadphaseCapacity: return "broadphase_capacity";
    case AnomalyKind::NarrowphaseCapacity: return "narrowphase_capacity";
    case AnomalyKind::RegionBudgetDeferral: return "region_budget_deferral";
    case AnomalyKind::Count: return "count";
  }
  return "unknown";
}

const char* to_string(MemoryCategory category) {
  switch (category) {
    case MemoryCategory::Bodies: return "bodies";
    case MemoryCategory::Broadphase: return "broadphase";
    case MemoryCategory::Manifolds: return "manifolds";
    case MemoryCategory::WarmCache: return "warm_cache";
    case MemoryCategory::ShapeSources: return "shape_sources";
    case MemoryCategory::CookedGeometry: return "cooked_geometry";
    case MemoryCategory::Bvh: return "bvh";
    case MemoryCategory::ShapeCache: return "shape_cache";
    case MemoryCategory::RegionRuntime: return "region_runtime";
    case MemoryCategory::Observatory: return "observatory";
    case MemoryCategory::Unclassified: return "unclassified";
    case MemoryCategory::Count: return "count";
  }
  return "unknown";
}

double physics_percentile_sorted(std::span<const double> sorted_ascending, double p) {
  if (sorted_ascending.empty()) return 0.0;
  const double n = static_cast<double>(sorted_ascending.size());
  double rank = std::ceil(p / 100.0 * n);
  if (rank < 1.0) rank = 1.0;
  if (rank > n) rank = n;
  return sorted_ascending[static_cast<std::size_t>(rank) - 1];
}

namespace {

// B50 P0 step2 controlled scratch reuse (GPT B49
// conditional approval): caller owns ONE scratch
// vector reused across stages within a single
// snapshot() call. Guards: (1) correctness - values
// fully overwritten per stage, same samples/order
// statistics as the old per-stage allocation;
// (2) concurrency - scratch is a snapshot()-local,
// never shared/static, concurrent snapshots each
// own theirs; (3) lifecycle/capacity - bounded by
// ring capacity, capacity retained only for the
// call, bad_alloc propagates as before;
// (4) no stale-result caching, no skipped
// percentile, no reduced sampling - every stage
// recomputes from current records every snapshot.
StagePercentiles compute_percentiles(const std::vector<PhysicsStepRecord>& records,
                                     std::size_t stage,
                                     std::vector<double>& values) {
  StagePercentiles out;
  out.samples = records.size();
  if (records.empty()) return out;
  values.clear();
  values.reserve(records.size());
  double sum = 0.0;
  for (const PhysicsStepRecord& record : records) {
    values.push_back(record.stage_ms[stage]);
    sum += record.stage_ms[stage];
  }
  out.mean = sum / static_cast<double>(values.size());
  const auto minmax = std::minmax_element(values.begin(), values.end());
  out.min = *minmax.first;
  out.max = *minmax.second;
  // Exact nearest-rank order statistics via nth_element (same
  // values a full sort yields at the unified rank index, at
  // linear instead of n-log-n cost; WF-M5-009 P2 O4 work).
  const auto order_statistic = [&values](double p) {
    const double n = static_cast<double>(values.size());
    double rank = std::ceil(p / 100.0 * n);
    if (rank < 1.0) rank = 1.0;
    if (rank > n) rank = n;
    const std::size_t index = static_cast<std::size_t>(rank) - 1;
    std::nth_element(values.begin(), values.begin() + static_cast<std::ptrdiff_t>(index),
                     values.end());
    return values[index];
  };
  out.p50 = order_statistic(50.0);
  out.p95 = order_statistic(95.0);
  out.p99 = order_statistic(99.0);
  return out;
}

double sample_percentile(const double* ring, std::size_t head, std::size_t count,
                         std::size_t capacity, double p) {
  if (count == 0) return 0.0;
  // Stack buffer (capacity is kActivationSampleCapacity):
  // step-end report publication must not allocate.
  double values[kActivationSampleCapacity];
  const std::size_t n = std::min(count, kActivationSampleCapacity);
  for (std::size_t i = 0; i < n; ++i) {
    values[i] = ring[(head + capacity - count + i) % capacity];
  }
  std::sort(values, values + n);
  return physics_percentile_sorted(
      std::span<const double>(values, n), p);
}

}  // namespace


namespace {

// Thread CPU clock for stage stamps (B50 P0): Linux
// CLOCK_THREAD_CPUTIME_ID measures only this thread's
// CPU execution, excluding scheduling/lock wait that
// inflates wall time. Fallback is steady wall time and
// is labeled as such in the design doc; CPU/wall are
// never mixed into one number.
double thread_cpu_ms_obs() {
#if defined(__linux__)
  timespec ts{};
  if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts) == 0) {
    return static_cast<double>(ts.tv_sec) * 1000.0 +
           static_cast<double>(ts.tv_nsec) / 1.0e6;
  }
#endif
  return std::chrono::duration<double, std::milli>(
             std::chrono::steady_clock::now().time_since_epoch())
      .count();
}

}  // namespace

PhysicsObservatory::PhysicsObservatory(ObservatoryLevel level) : level_(level) {
  if (level_ != ObservatoryLevel::Off) {
    ring_.assign(kObservatoryRingCapacity, PhysicsStepRecord{});
  }
}

const char* to_string(RegionWaitOutcome outcome) {
  switch (outcome) {
    case RegionWaitOutcome::Waiting: return "Waiting";
    case RegionWaitOutcome::Deferred: return "Deferred";
    case RegionWaitOutcome::StaticPending: return "StaticPending";
    case RegionWaitOutcome::Active: return "Active";
    case RegionWaitOutcome::Departed: return "Departed";
  }
  return "Unknown";
}

RegionWaitRecord& PhysicsObservatory::wait_record_for(world::ChunkCoord coord,
                                                      std::uint64_t step_index) {
  auto it = region_waits_.find(coord);
  if (it != region_waits_.end() &&
      (it->second.outcome == RegionWaitOutcome::Active ||
       it->second.outcome == RegionWaitOutcome::Departed)) {
    // A fresh demand episode replaces the completed record; the
    // completed episode's aggregates already live in the sample
    // rings, so replacement loses no statistics.
    region_waits_.erase(it);
    it = region_waits_.end();
  }
  if (it == region_waits_.end()) {
    if (region_waits_.size() >= kRegionWaitRecordCapacity) {
      // Evict the oldest completed record first; only when every
      // record is still in flight evict the oldest overall. Every
      // eviction is counted and surfaced in snapshots.
      auto victim = region_waits_.end();
      for (auto scan = region_waits_.begin(); scan != region_waits_.end(); ++scan) {
        if (scan->second.outcome == RegionWaitOutcome::Active ||
            scan->second.outcome == RegionWaitOutcome::Departed) {
          if (victim == region_waits_.end() ||
              scan->second.outcome_step < victim->second.outcome_step) {
            victim = scan;
          }
        }
      }
      if (victim == region_waits_.end()) {
        victim = region_waits_.begin();
        for (auto scan = region_waits_.begin(); scan != region_waits_.end(); ++scan) {
          if (scan->second.demand_step < victim->second.demand_step) victim = scan;
        }
      }
      region_waits_.erase(victim);
      ++region_wait_evictions_;
    }
    RegionWaitRecord record;
    record.coord = coord;
    record.demand_step = step_index;
    record.outcome_step = step_index;
    it = region_waits_.emplace(coord, record).first;
  }
  return it->second;
}

void PhysicsObservatory::record_region_demand(world::ChunkCoord coord,
                                              std::uint64_t step_index) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!enabled()) return;
  (void)wait_record_for(coord, step_index);
}

void PhysicsObservatory::record_region_deferral(world::ChunkCoord coord,
                                                std::uint64_t step_index, int category,
                                                std::size_t limit, std::size_t occupancy,
                                                std::size_t demand) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!enabled()) return;
  RegionWaitRecord& record = wait_record_for(coord, step_index);
  if (record.outcome != RegionWaitOutcome::Deferred) {
    ++record.deferral_count;
    if (record.deferral_count == 1) record.first_deferral_step = step_index;
  }
  record.outcome = RegionWaitOutcome::Deferred;
  record.outcome_step = step_index;
  record.last_deferral_step = step_index;
  record.last_deferral_category = category;
  record.last_deferral_limit = limit;
  record.last_deferral_occupancy = occupancy;
  record.last_deferral_demand = demand;
}

void PhysicsObservatory::record_region_created(world::ChunkCoord coord,
                                               std::uint64_t step_index) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!enabled()) return;
  RegionWaitRecord& record = wait_record_for(coord, step_index);
  if (!record.created) {
    record.created = true;
    record.created_step = step_index;
  }
  if (record.outcome == RegionWaitOutcome::Waiting ||
      record.outcome == RegionWaitOutcome::Deferred) {
    record.outcome = RegionWaitOutcome::StaticPending;
    record.outcome_step = step_index;
  }
}

void PhysicsObservatory::record_region_static_ready(world::ChunkCoord coord,
                                                    std::uint64_t step_index) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!enabled()) return;
  RegionWaitRecord& record = wait_record_for(coord, step_index);
  if (!record.created) {
    record.created = true;
    record.created_step = step_index;
  }
  record.outcome = RegionWaitOutcome::Active;
  record.static_ready_step = step_index;
  record.outcome_step = step_index;
}

void PhysicsObservatory::record_region_departed(world::ChunkCoord coord,
                                                std::uint64_t step_index) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!enabled()) return;
  auto it = region_waits_.find(coord);
  if (it == region_waits_.end()) return;
  if (it->second.outcome == RegionWaitOutcome::Active) return;
  it->second.outcome = RegionWaitOutcome::Departed;
  it->second.outcome_step = step_index;
}

std::vector<RegionWaitRecord> PhysicsObservatory::region_waits() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return region_waits_unlocked();
}

std::vector<RegionWaitRecord> PhysicsObservatory::region_waits_unlocked() const {
  std::vector<RegionWaitRecord> out;
  out.reserve(region_waits_.size());
  for (const auto& [coord, record] : region_waits_) {
    (void)coord;
    out.push_back(record);
  }
  return out;  // std::map order = coord order
}

void PhysicsObservatory::push_occurrences(AnomalyKind kind, std::uint64_t step_index,
                                          BodyId body, world::ChunkCoord region,
                                          int stage, std::uint64_t occurrences) {
  if (occurrences == 0) return;
  // Sequence exhaustion is a recording failure, never a silent
  // wrap: the counters (already advanced by the caller) stay
  // exact, the events are refused, and the refusal is counted.
  if (next_event_sequence_ > UINT64_MAX - occurrences) {
    anomalies_.record_failures += occurrences;
    return;
  }
  // 1:1 accounting with bounded work: every occurrence is
  // emitted; the ring retains the newest ones. Overwritten
  // occurrences are counted arithmetically, and only the
  // retained tail (<= ring capacity) is written, each with its
  // true sequence number, so retained sequences stay
  // contiguous and loss stays exactly diagnosable.
  const std::uint64_t retained_before = events_count_;
  const std::uint64_t retained_after =
      std::min<std::uint64_t>(kAnomalyEventRingCapacity, retained_before + occurrences);
  anomalies_.events_dropped_overflow += retained_before + occurrences - retained_after;
  anomalies_.events_emitted += occurrences;
  const std::uint64_t to_write =
      std::min<std::uint64_t>(occurrences, kAnomalyEventRingCapacity);
  for (std::uint64_t i = 0; i < to_write; ++i) {
    AnomalyEvent event;
    event.kind = kind;
    event.step_index = step_index;
    event.body = body;
    event.region = region;
    event.stage = stage;
    event.count = 1;
    event.sequence = next_event_sequence_ + occurrences - to_write + i;
    events_[events_head_] = event;
    events_head_ = (events_head_ + 1) % kAnomalyEventRingCapacity;
  }
  events_count_ = static_cast<std::size_t>(retained_after);
  next_event_sequence_ += occurrences;
}

void PhysicsObservatory::push_sample(double* ring, std::size_t& head, std::size_t& count,
                                     double value) {
  ring[head] = value;
  head = (head + 1) % kActivationSampleCapacity;
  if (count < kActivationSampleCapacity) ++count;
}

void PhysicsObservatory::record_anomaly(AnomalyKind kind, std::uint64_t step_index, BodyId body,
                                        world::ChunkCoord region, int stage,
                                        std::uint64_t count) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!enabled()) return;
  // Recording failures are diagnosable, never silent: an
  // out-of-range kind or a zero-count discrete intake is a
  // caller defect and is counted as such.
  if (static_cast<std::size_t>(kind) >= kAnomalyKindCount || count == 0) {
    ++anomalies_.record_failures;
    return;
  }
  anomalies_.counts[static_cast<std::size_t>(kind)] += count;
  push_occurrences(kind, step_index, body, region, stage, count);
}

void PhysicsObservatory::record_step(const PhysicsStepRecord& record) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!enabled()) return;
  if (ring_count_ == kObservatoryRingCapacity) {
    ++ring_overwrites_;
  } else {
    ++ring_count_;
  }
  ring_[ring_head_] = record;
  ring_head_ = (ring_head_ + 1) % kObservatoryRingCapacity;
  current_ = record;
  has_current_ = true;

  // Dual-channel anomaly accounting (P3-01): counters from the
  // record's per-step deltas, and exactly one event per
  // occurrence, so counters and emitted events reconcile 1:1.
  const auto intake = [&](AnomalyKind kind, std::uint64_t delta, PhysicsStage stage) {
    if (delta == 0) return;
    anomalies_.counts[static_cast<std::size_t>(kind)] += delta;
    push_occurrences(kind, record.step_index, kInvalidBodyId, world::ChunkCoord{},
                     static_cast<int>(stage), delta);
  };
  intake(AnomalyKind::VelocityClamp, record.velocity_clamps, PhysicsStage::VelocitySolve);
  intake(AnomalyKind::CcdClamp, record.ccd_clamps, PhysicsStage::StepTotal);
  intake(AnomalyKind::Quarantine, record.quarantine_events, PhysicsStage::StepTotal);
  intake(AnomalyKind::DepenetrationFailure, record.depenetration_failures,
         PhysicsStage::Character);
  intake(AnomalyKind::SuspendedConstraint, record.suspended_constraints,
         PhysicsStage::ManifoldBuild);
  intake(AnomalyKind::SurfaceFallback, record.surface_fallbacks, PhysicsStage::ManifoldBuild);
  intake(AnomalyKind::SurfaceInvalid, record.surface_invalid, PhysicsStage::ManifoldBuild);
  intake(AnomalyKind::SurfaceStale, record.surface_stale, PhysicsStage::ManifoldBuild);
  intake(AnomalyKind::BroadphaseCapacity, record.broadphase_capacity_events,
         PhysicsStage::Broadphase);
  intake(AnomalyKind::NarrowphaseCapacity, record.narrowphase_capacity_events,
         PhysicsStage::Narrowphase);
}

void PhysicsObservatory::record_activation_wait(double wait_ms) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!enabled()) return;
  push_sample(activation_waits_, activation_head_, activation_count_, wait_ms);
}

void PhysicsObservatory::record_static_pending_residency(double residency_ms) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!enabled()) return;
  push_sample(static_pending_, static_pending_head_, static_pending_count_, residency_ms);
}

void PhysicsObservatory::record_persistence(const PersistenceObservation& observation) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!enabled()) return;
  if (observation.is_save) {
    ++persistence_.saves;
    if (!observation.ok) ++persistence_.save_failures;
    persistence_.total_save_ms += observation.total_ms;
    persistence_.last_save_ms = observation.total_ms;
    persistence_.last_capture_ms = observation.capture_ms;
    persistence_.last_write_ms = observation.write_ms;
    persistence_.total_bytes_written += observation.bytes_written;
    persistence_.total_descriptor_bytes += observation.descriptor_bytes;
    persistence_.total_discarded_teleports += observation.discarded_teleports;
    persistence_.peak_snapshot_bytes =
        std::max(persistence_.peak_snapshot_bytes, observation.peak_snapshot_bytes);
  } else {
    ++persistence_.loads;
    if (!observation.ok) ++persistence_.load_failures;
    persistence_.total_load_ms += observation.total_ms;
    persistence_.last_load_ms = observation.total_ms;
    persistence_.total_bytes_read += observation.bytes_read;
    persistence_.total_shapes_cooked_on_load += observation.shapes_cooked;
    persistence_.total_chunks_dropped += observation.chunks_dropped;
  }
  const std::size_t code = static_cast<std::size_t>(observation.error_code);
  if (code < 16 && observation.error_code != ErrorCode::Ok) {
    ++persistence_.errors_by_code[code];
  }
  persistence_.last = observation;
  persistence_.has_last = true;
}

std::vector<PhysicsStepRecord> PhysicsObservatory::window_records() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return window_records_unlocked();
}

std::vector<PhysicsStepRecord> PhysicsObservatory::window_records_unlocked() const {
  std::vector<PhysicsStepRecord> out;
  out.reserve(ring_count_);
  for (std::size_t i = 0; i < ring_count_; ++i) {
    out.push_back(ring_[(ring_head_ + kObservatoryRingCapacity - ring_count_ + i) %
                        kObservatoryRingCapacity]);
  }
  return out;
}

std::vector<AnomalyEvent> PhysicsObservatory::anomaly_events_unlocked() const {
  std::vector<AnomalyEvent> out;
  out.reserve(kAnomalyEventRingCapacity);
  for (std::size_t i = 0; i < events_count_; ++i) {
    out.push_back(events_[(events_head_ + kAnomalyEventRingCapacity - events_count_ + i) %
                          kAnomalyEventRingCapacity]);
  }
  return out;
}

std::vector<AnomalyEvent> PhysicsObservatory::anomaly_events() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return anomaly_events_unlocked();
}

void PhysicsObservatory::fill_activation_stats(RegionObservability& regions) const {
  std::lock_guard<std::mutex> lock(mutex_);
  const auto fill = [](const double* ring, std::size_t head, std::size_t count, double& mean,
                       double* p95, double& max, std::uint64_t& samples) {
    samples = count;
    if (count == 0) return;
    double sum = 0.0;
    max = 0.0;
    for (std::size_t i = 0; i < count; ++i) {
      const double value = ring[(head + kActivationSampleCapacity - count + i) %
                                kActivationSampleCapacity];
      sum += value;
      max = std::max(max, value);
    }
    mean = sum / static_cast<double>(count);
    if (p95 != nullptr) {
      *p95 = sample_percentile(ring, head, count, kActivationSampleCapacity, 95.0);
    }
  };
  fill(activation_waits_, activation_head_, activation_count_, regions.activation_wait_mean_ms,
       &regions.activation_wait_p95_ms, regions.activation_wait_max_ms,
       regions.activation_wait_samples);
  fill(static_pending_, static_pending_head_, static_pending_count_,
       regions.static_pending_mean_ms, nullptr, regions.static_pending_max_ms,
       regions.static_pending_samples);
}

std::uint64_t PhysicsObservatory::memory_bytes() const {
  std::lock_guard<std::mutex> lock(mutex_);
  std::uint64_t bytes = sizeof(PhysicsObservatory);
  bytes += ring_.capacity() * sizeof(PhysicsStepRecord);
  // Region wait records: map nodes accounted by record size plus
  // a per-node overhead allowance (declared scope, s.6 rules).
  bytes += region_waits_.size() * (sizeof(RegionWaitRecord) + 48);
  return bytes;
}

Result<PhysicsSnapshot> PhysicsObservatory::snapshot(
    const MemoryReport& memory, const ShapeCookObservability& cook,
    const RegionObservability& regions, std::vector<RegionSplit> region_splits) const {
  if (!enabled()) {
    return make_error(ErrorCode::Unavailable,
                      "physics observatory is Off; snapshot unavailable at this level");
  }
  const auto started = std::chrono::steady_clock::now();
  const double cpu_started = thread_cpu_ms_obs();
  PhysicsSnapshot out;
  out.snapshot_thread_id = static_cast<std::uint64_t>(
      std::hash<std::thread::id>{}(std::this_thread::get_id()));
  std::vector<PhysicsStepRecord> records;
  // Reserve exact observed counts before the copy lock so the
  // lock-hold copy performs no allocation and the timed region
  // does not fault in full-capacity buffers for usually-empty
  // region/anomaly sets (WF-M7-SNAPSHOT-COPY-TIMING-001:
  // full-capacity reserves were 294,528 B per snapshot
  // regardless of actual counts). Counts may grow between the
  // probe and the copy; vectors then grow normally (correct,
  // just an allocation in the rare race).
  std::size_t ring_hint = 0;
  std::size_t region_hint = 0;
  std::size_t events_hint = 0;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    ring_hint = ring_count_;
    region_hint = region_waits_.size();
    events_hint = events_count_;
  }
  const double cpu_after_probe = thread_cpu_ms_obs();
  out.copy_reserve_probe_cpu_ms = cpu_after_probe - cpu_started;
  records.reserve(ring_hint);
  const double cpu_after_records_reserve = thread_cpu_ms_obs();
  out.copy_reserve_records_cpu_ms =
      cpu_after_records_reserve - cpu_after_probe;
  out.region_waits.reserve(region_hint);
  const double cpu_after_region_reserve = thread_cpu_ms_obs();
  out.copy_reserve_region_cpu_ms =
      cpu_after_region_reserve - cpu_after_records_reserve;
  out.anomaly_events.reserve(events_hint);
  const double cpu_after_reserve = thread_cpu_ms_obs();
  out.copy_reserve_events_cpu_ms =
      cpu_after_reserve - cpu_after_region_reserve;
  out.copy_reserve_cpu_ms = cpu_after_reserve - cpu_started;
  const auto lock_wait_started = std::chrono::steady_clock::now();
  double cpu_events_end = cpu_after_reserve;
  {
    // One bounded copy under the lock; percentile computation
    // runs outside it so a UI-thread snapshot never stalls the
    // physics writer beyond the copy (WF-M5-009 P2). Ring and
    // event copies are at most two contiguous segments each
    // (memcpy-class range insert, no per-element modulo).
    std::lock_guard<std::mutex> lock(mutex_);
    out.copy_lock_wait_wall_ms =
        std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - lock_wait_started)
            .count();
    const double cpu_lock_acquired = thread_cpu_ms_obs();
    out.copy_lock_cpu_ms = cpu_lock_acquired - cpu_after_reserve;
    out.level = level_;
    out.step_index = has_current_ ? current_.step_index : 0;
    out.current = current_;
    if (ring_count_ > 0) {
      const std::size_t first =
          (ring_head_ + kObservatoryRingCapacity - ring_count_) %
          kObservatoryRingCapacity;
      const std::size_t tail = std::min(ring_count_, kObservatoryRingCapacity - first);
      records.insert(records.end(), ring_.begin() + static_cast<std::ptrdiff_t>(first),
                     ring_.begin() + static_cast<std::ptrdiff_t>(first + tail));
      out.copy_ring_seg1_cpu_ms =
          thread_cpu_ms_obs() - cpu_lock_acquired;
      if (tail < ring_count_) {
        records.insert(records.end(), ring_.begin(),
                       ring_.begin() +
                           static_cast<std::ptrdiff_t>(ring_count_ - tail));
      }
    }
    const double cpu_ring_end = thread_cpu_ms_obs();
    out.copy_ring_cpu_ms = cpu_ring_end - cpu_lock_acquired;
    out.copy_ring_seg2_cpu_ms =
        out.copy_ring_cpu_ms - out.copy_ring_seg1_cpu_ms;
    const double cpu_after_ring = thread_cpu_ms_obs();
    out.ring_overwrites = ring_overwrites_;
    out.anomalies = anomalies_;
    out.persistence = persistence_;
    for (const auto& [coord, record] : region_waits_) {
      (void)coord;
      out.region_waits.push_back(record);
    }
    out.region_wait_evictions = region_wait_evictions_;
    const double cpu_region_end = thread_cpu_ms_obs();
    out.copy_region_cpu_ms = cpu_region_end - cpu_after_ring;
    const double cpu_after_region = thread_cpu_ms_obs();
    out.copy_stamp_gap_cpu_ms =
        (cpu_after_ring - cpu_ring_end) +
        (cpu_after_region - cpu_region_end);
    if (events_count_ > 0) {
      const std::size_t first =
          (events_head_ + kAnomalyEventRingCapacity - events_count_) %
          kAnomalyEventRingCapacity;
      const std::size_t tail =
          std::min(events_count_, kAnomalyEventRingCapacity - first);
      out.anomaly_events.insert(
          out.anomaly_events.end(),
          events_.begin() + static_cast<std::ptrdiff_t>(first),
          events_.begin() + static_cast<std::ptrdiff_t>(first + tail));
      out.copy_events_seg1_cpu_ms =
          thread_cpu_ms_obs() - cpu_after_region;
      if (tail < events_count_) {
        out.anomaly_events.insert(
            out.anomaly_events.end(), events_.begin(),
            events_.begin() +
                static_cast<std::ptrdiff_t>(events_count_ - tail));
      }
    }
    cpu_events_end = thread_cpu_ms_obs();
    out.copy_events_cpu_ms = cpu_events_end - cpu_after_region;
    out.copy_events_seg2_cpu_ms =
        out.copy_events_cpu_ms - out.copy_events_seg1_cpu_ms;
  }
  out.snapshot_copy_ms =
      std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started)
          .count();
  const double cpu_after_copy = thread_cpu_ms_obs();
  out.copy_tail_cpu_ms = cpu_after_copy - cpu_events_end;
  out.snapshot_copy_cpu_ms = cpu_after_copy - cpu_started;
  out.window_steps = records.size();
  out.window_first_step = records.empty() ? 0 : records.front().step_index;
  out.window_last_step = records.empty() ? 0 : records.back().step_index;
  // A8 allocation reduction: percentile scratch is
  // thread-local and reused across snapshots (was a
  // fresh allocation + page faults per snapshot).
  // Returned snapshot vectors remain owned copies.
  thread_local std::vector<double> percentile_scratch;
  for (std::size_t stage = 0; stage < kPhysicsStageCount; ++stage) {
    out.stages[stage] =
        compute_percentiles(records, stage, percentile_scratch);
  }
  out.percentile_compute_ms =
      std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started)
          .count();
  out.percentile_cpu_ms = thread_cpu_ms_obs() - cpu_after_copy;
  out.percentile_wall_ms =
      out.percentile_compute_ms - out.snapshot_copy_ms;
  out.regions = regions;
  out.memory = memory;
  out.cook = cook;
  if (out.level == ObservatoryLevel::Full) {
    out.region_splits = std::move(region_splits);
  }
  out.window_records = std::move(records);
  return out;
}

std::vector<PhysicsBudgetViolation> physics_evaluate_budgets(const PhysicsSnapshot& snapshot,
                                                             const PhysicsBudgets& budgets) {
  std::vector<PhysicsBudgetViolation> violations;
  const auto check = [&](const char* metric, double value, double budget) {
    if (value > budget) violations.push_back(PhysicsBudgetViolation{metric, value, budget});
  };
  const StagePercentiles& step =
      snapshot.stages[static_cast<std::size_t>(PhysicsStage::StepTotal)];
  check("step_p95_ms", step.p95, budgets.step_p95_ms);
  if (step.p50 > 0.0) {
    for (std::size_t stage = 0; stage < kPhysicsStageCount; ++stage) {
      if (static_cast<PhysicsStage>(stage) == PhysicsStage::StepTotal) continue;
      const double share = snapshot.stages[stage].p50 / step.p50;
      if (share > budgets.max_stage_share) {
        violations.push_back(PhysicsBudgetViolation{
            std::string("stage_share.") + to_string(static_cast<PhysicsStage>(stage)), share,
            budgets.max_stage_share});
      }
    }
  }
  check("false_positive_rate", snapshot.current.false_positive_rate(),
        budgets.max_false_positive_rate);
  if (budgets.max_memory_bytes > 0) {
    check("memory_bytes",
          static_cast<double>(snapshot.memory.total_in_use + snapshot.memory.total_evictable),
          static_cast<double>(budgets.max_memory_bytes));
  }
  check("activation_wait_p95_ms", snapshot.regions.activation_wait_p95_ms,
        budgets.max_activation_wait_p95_ms);
  std::uint64_t queue_samples = 0;
  double queue_total = 0.0;
  for (const CookKindStats& kind : snapshot.cook.by_kind) {
    queue_samples += kind.queue_samples;
    queue_total += kind.total_queue_ms;
  }
  if (queue_samples > 0) {
    check("cook_queue_mean_ms", queue_total / static_cast<double>(queue_samples),
          budgets.max_cook_queue_mean_ms);
  }
  return violations;
}

world::PhysicsStatsView make_physics_stats_view(const PhysicsSnapshot& snapshot) {
  world::PhysicsStatsView view;
  view.present = snapshot.level != ObservatoryLevel::Off;
  view.step_index = snapshot.step_index;
  const StagePercentiles& step =
      snapshot.stages[static_cast<std::size_t>(PhysicsStage::StepTotal)];
  view.step_p50_ms = step.p50;
  view.step_p95_ms = step.p95;
  view.step_p99_ms = step.p99;
  view.broadphase_p50_ms =
      snapshot.stages[static_cast<std::size_t>(PhysicsStage::Broadphase)].p50;
  view.narrowphase_p50_ms =
      snapshot.stages[static_cast<std::size_t>(PhysicsStage::Narrowphase)].p50;
  view.velocity_solve_p50_ms =
      snapshot.stages[static_cast<std::size_t>(PhysicsStage::VelocitySolve)].p50;
  view.bodies_total = snapshot.current.bodies_total;
  view.bodies_awake = snapshot.current.bodies_awake;
  view.bodies_sleeping = snapshot.current.bodies_sleeping;
  view.islands = snapshot.current.islands;
  view.constraints = snapshot.current.constraints;
  view.manifolds = snapshot.current.manifolds;
  view.false_positive_rate = snapshot.current.false_positive_rate();
  view.regions_active = snapshot.regions.regions_active;
  view.regions_static_pending = snapshot.regions.regions_static_pending;
  view.activation_wait_p95_ms = snapshot.regions.activation_wait_p95_ms;
  view.memory_bytes = snapshot.memory.total_in_use + snapshot.memory.total_evictable;
  for (std::uint64_t count : snapshot.anomalies.counts) view.anomaly_total += count;
  view.cooks_total = snapshot.cook.total_cooks;
  return view;
}

std::string physics_build_id() {
  return std::string("wf-") + build_info::kVersion + "-" + build_info::kGitRevision;
}

namespace {

std::string fmt_double(double value) {
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%.6f", value);
  return buffer;
}

std::string json_escape(const std::string& value) {
  std::string out;
  for (char c : value) {
    if (c == '"' || c == '\\') out += '\\';
    out += c;
  }
  return out;
}

}  // namespace

std::string physics_export_json(const PhysicsSnapshot& s, const DiagnosticMetadata& m) {
  std::string out;
  out += "{\"schema_version\":";
  out += std::to_string(m.schema_version);
  out += ",\"build_id\":\"" + json_escape(m.build_id) + "\"";
  out += ",\"physics_config_hash\":\"" + json_escape(m.physics_config_hash) + "\"";
  out += ",\"benchmark_id\":\"" + json_escape(m.benchmark_id) + "\"";
  out += ",\"level\":\"";
  out += to_string(m.level);
  out += "\",\"step_range\":[";
  out += std::to_string(m.step_begin);
  out += ",";
  out += std::to_string(m.step_end);
  out += "],\"window_steps\":";
  out += std::to_string(s.window_steps);
  out += ",\"ring_overwrites\":";
  out += std::to_string(s.ring_overwrites);
  out += ",\"stages_ms\":{";
  for (std::size_t stage = 0; stage < kPhysicsStageCount; ++stage) {
    if (stage > 0) out += ",";
    out += "\"";
    out += to_string(static_cast<PhysicsStage>(stage));
    out += "\":{\"p50\":";
    out += fmt_double(s.stages[stage].p50);
    out += ",\"p95\":";
    out += fmt_double(s.stages[stage].p95);
    out += ",\"p99\":";
    out += fmt_double(s.stages[stage].p99);
    out += ",\"mean\":";
    out += fmt_double(s.stages[stage].mean);
    out += "}";
  }
  out += "},\"counts\":{\"bodies\":";
  out += std::to_string(s.current.bodies_total);
  out += ",\"awake\":";
  out += std::to_string(s.current.bodies_awake);
  out += ",\"sleeping\":";
  out += std::to_string(s.current.bodies_sleeping);
  out += ",\"islands\":";
  out += std::to_string(s.current.islands);
  out += ",\"largest_island\":";
  out += std::to_string(s.current.largest_island);
  out += ",\"constraints\":";
  out += std::to_string(s.current.constraints);
  out += ",\"manifolds\":";
  out += std::to_string(s.current.manifolds);
  out += ",\"points\":";
  out += std::to_string(s.current.contact_points);
  out += ",\"pairs_emitted\":";
  out += std::to_string(s.current.candidate_pairs_emitted);
  out += ",\"false_positive_rate\":";
  out += fmt_double(s.current.false_positive_rate());
  out += ",\"velocity_iterations_used\":";
  out += std::to_string(s.current.velocity_iterations_used);
  out += ",\"position_iterations_used\":";
  out += std::to_string(s.current.position_iterations_used);
  out += "},\"memory_bytes\":{";
  for (std::size_t category = 0; category < kMemoryCategoryCount; ++category) {
    if (category > 0) out += ",";
    out += "\"";
    out += to_string(static_cast<MemoryCategory>(category));
    out += "\":{\"in_use\":";
    out += std::to_string(s.memory.categories[category].in_use);
    out += ",\"evictable\":";
    out += std::to_string(s.memory.categories[category].evictable);
    out += ",\"exact\":";
    out += s.memory.categories[category].exact ? "true" : "false";
    out += "}";
  }
  out += "},\"memory_total_in_use\":";
  out += std::to_string(s.memory.total_in_use);
  out += ",\"memory_total_evictable\":";
  out += std::to_string(s.memory.total_evictable);
  out += ",\"allocator_overhead_tracked\":";
  out += s.memory.allocator_overhead_tracked ? "true" : "false";
  out += ",\"cook\":{\"total_cooks\":";
  out += std::to_string(s.cook.total_cooks);
  out += ",\"total_cook_ms\":";
  out += fmt_double(s.cook.total_cook_ms);
  out += ",\"cooking_peak\":";
  out += std::to_string(s.cook.cooking_peak);
  out += "},\"regions\":{\"present\":";
  out += std::to_string(s.regions.regions_present);
  out += ",\"active\":";
  out += std::to_string(s.regions.regions_active);
  out += ",\"static_pending\":";
  out += std::to_string(s.regions.regions_static_pending);
  out += ",\"quiescent\":";
  out += std::to_string(s.regions.regions_quiescent);
  out += ",\"activation_wait_p95_ms\":";
  out += fmt_double(s.regions.activation_wait_p95_ms);
  out += "},\"persistence\":{\"saves\":";
  out += std::to_string(s.persistence.saves);
  out += ",\"loads\":";
  out += std::to_string(s.persistence.loads);
  out += ",\"bytes_written\":";
  out += std::to_string(s.persistence.total_bytes_written);
  out += ",\"bytes_read\":";
  out += std::to_string(s.persistence.total_bytes_read);
  out += ",\"peak_snapshot_bytes\":";
  out += std::to_string(s.persistence.peak_snapshot_bytes);
  out += "},\"anomalies\":{";
  for (std::size_t kind = 0; kind < kAnomalyKindCount; ++kind) {
    if (kind > 0) out += ",";
    out += "\"";
    out += to_string(static_cast<AnomalyKind>(kind));
    out += "\":";
    out += std::to_string(s.anomalies.counts[kind]);
  }
  out += ",\"events_emitted\":";
  out += std::to_string(s.anomalies.events_emitted);
  out += ",\"events_dropped_overflow\":";
  out += std::to_string(s.anomalies.events_dropped_overflow);
  out += ",\"events_retained\":";
  out += std::to_string(s.anomalies.events_retained());
  out += ",\"record_failures\":";
  out += std::to_string(s.anomalies.record_failures);
  out += ",\"events\":[";
  for (std::size_t i = 0; i < s.anomaly_events.size(); ++i) {
    const AnomalyEvent& event = s.anomaly_events[i];
    if (i > 0) out += ",";
    out += "{\"kind\":\"";
    out += to_string(event.kind);
    out += "\",\"sequence\":";
    out += std::to_string(event.sequence);
    out += ",\"step\":";
    out += std::to_string(event.step_index);
    out += ",\"body\":\"";
    out += event.body.to_string();
    out += "\",\"region\":[";
    out += std::to_string(event.region.cx);
    out += ",";
    out += std::to_string(event.region.cz);
    out += "],\"stage\":";
    out += std::to_string(event.stage);
    out += ",\"count\":";
    out += std::to_string(event.count);
    out += "}";
  }
  out += "]}";
  out += "}";
  return out;
}

std::string physics_export_text(const PhysicsSnapshot& s, const DiagnosticMetadata& m) {
  char buffer[2560];
  const StagePercentiles& step =
      s.stages[static_cast<std::size_t>(PhysicsStage::StepTotal)];
  std::snprintf(
      buffer, sizeof(buffer),
      "PHYSICS_OBSERVATORY schema=%u build=%s config_hash=%s benchmark=%s level=%s "
      "steps=%llu..%llu window=%zu step_ms p50=%.3f p95=%.3f p99=%.3f bodies=%u awake=%u "
      "sleeping=%u islands=%u constraints=%llu manifolds=%llu fp_rate=%.4f "
      "vel_iter=%u pos_iter=%u memory_in_use=%llu memory_evictable=%llu cooks=%llu "
      "regions_active=%zu activation_wait_p95_ms=%.3f saves=%llu loads=%llu "
      "anomalies=%llu events_emitted=%llu events_lost=%llu record_failures=%llu",
      m.schema_version, m.build_id.c_str(), m.physics_config_hash.c_str(),
      m.benchmark_id.c_str(), to_string(m.level),
      static_cast<unsigned long long>(m.step_begin),
      static_cast<unsigned long long>(m.step_end), s.window_steps, step.p50, step.p95, step.p99,
      s.current.bodies_total, s.current.bodies_awake, s.current.bodies_sleeping,
      s.current.islands, static_cast<unsigned long long>(s.current.constraints),
      static_cast<unsigned long long>(s.current.manifolds), s.current.false_positive_rate(),
      s.current.velocity_iterations_used, s.current.position_iterations_used,
      static_cast<unsigned long long>(s.memory.total_in_use),
      static_cast<unsigned long long>(s.memory.total_evictable),
      static_cast<unsigned long long>(s.cook.total_cooks), s.regions.regions_active,
      s.regions.activation_wait_p95_ms,
      static_cast<unsigned long long>(s.persistence.saves),
      static_cast<unsigned long long>(s.persistence.loads),
      static_cast<unsigned long long>(s.anomalies.total_counts()),
      static_cast<unsigned long long>(s.anomalies.events_emitted),
      static_cast<unsigned long long>(s.anomalies.events_dropped_overflow),
      static_cast<unsigned long long>(s.anomalies.record_failures));
  return std::string(buffer);
}

}  // namespace wf::physics
