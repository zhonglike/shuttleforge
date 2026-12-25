#include "weftforge/world/observatory.h"

#include <cstdio>

namespace wf::world {

ObservatorySnapshot Observatory::sample(const WorldPartition& partition, const JobSystem& jobs,
                                        const WorldInstance& instance, const FrameTiming& frame,
                                        const GpuStatsView& gpu, const LodStatsView& lod) {
  ObservatorySnapshot snapshot;
  snapshot.frame_index = frame_counter_++;
  snapshot.frame = frame;
  snapshot.partition = partition.stats();
  snapshot.job_pending = jobs.pending_count();
  snapshot.job_completed = jobs.completed_count();
  snapshot.job_failed = jobs.failed_count();
  snapshot.job_records = jobs.record_count();
  snapshot.game_seconds = instance.time().game_seconds();
  snapshot.game_rate = instance.time().game_rate();
  snapshot.object_count = instance.object_count();
  snapshot.dirty_chunks = instance.dirty_chunks().size();
  snapshot.gpu = gpu;
  snapshot.lod = lod;
  return snapshot;
}

std::string Observatory::to_json(const ObservatorySnapshot& s) {
  char buffer[4096];
  std::snprintf(
      buffer, sizeof(buffer),
      "{\"frame\":%llu,\"frame_ms\":{\"update\":%.3f,\"streaming\":%.3f,\"render_cpu\":%.3f,"
      "\"total\":%.3f},\"chunks\":{\"loaded\":%zu,\"loading\":%zu,\"failed\":%zu,\"demanded\":%zu,"
      "\"queue_depth\":%zu,\"bytes\":%zu,\"loads\":%llu,\"unloads\":%llu,\"cancelled\":%llu,"
      "\"retries\":%llu,\"merged\":%llu,\"deferred\":%llu,\"dirty_blocked\":%llu},"
      "\"load_wait_ms\":{\"avg\":%.3f,\"p95\":%.3f,\"max\":%.3f,\"samples\":%llu},"
      "\"jobs\":{\"pending\":%zu,\"completed\":%zu,\"failed\":%zu,\"records\":%zu},"
      "\"time\":{\"game_seconds\":%.3f,\"rate\":%.3f},\"objects\":%zu,\"dirty_chunks\":%zu,"
      "\"gpu\":{\"allocated\":%llu,\"block\":%llu,\"budget\":%llu,\"fragmentation\":%.4f,"
      "\"live_allocations\":%llu,\"validation_errors\":%u},"
      "\"lod\":{\"chunks\":[%zu,%zu,%zu,%zu],\"triangles\":%llu,\"draw_calls\":%llu,"
      "\"culled\":{\"frustum\":%zu,\"occlusion\":%zu,\"horizon\":%zu,\"distance\":%zu},"
      "\"cpu_build_ms\":%.3f,\"gpu_bytes\":%llu}}",
      static_cast<unsigned long long>(s.frame_index), s.frame.update_ms, s.frame.streaming_ms,
      s.frame.render_cpu_ms, s.frame.total_ms, s.partition.loaded, s.partition.loading,
      s.partition.failed, s.partition.demand_count, s.partition.queue_depth,
      s.partition.bytes_loaded, static_cast<unsigned long long>(s.partition.total_loads),
      static_cast<unsigned long long>(s.partition.total_unloads),
      static_cast<unsigned long long>(s.partition.cancelled),
      static_cast<unsigned long long>(s.partition.retries),
      static_cast<unsigned long long>(s.partition.merged_requests),
      static_cast<unsigned long long>(s.partition.deferred_by_budget),
      static_cast<unsigned long long>(s.partition.dirty_unload_blocked),
      s.partition.load_wait_avg_ms, s.partition.load_wait_p95_ms, s.partition.load_wait_max_ms,
      static_cast<unsigned long long>(s.partition.load_wait_samples), s.job_pending,
      s.job_completed, s.job_failed, s.job_records, s.game_seconds, s.game_rate, s.object_count,
      s.dirty_chunks, static_cast<unsigned long long>(s.gpu.allocated_bytes),
      static_cast<unsigned long long>(s.gpu.block_bytes),
      static_cast<unsigned long long>(s.gpu.budget_bytes), s.gpu.fragmentation_ratio,
      static_cast<unsigned long long>(s.gpu.live_allocations), s.gpu.validation_errors,
      s.lod.tier_chunks[0], s.lod.tier_chunks[1], s.lod.tier_chunks[2], s.lod.tier_chunks[3],
      static_cast<unsigned long long>(s.lod.total_triangles),
      static_cast<unsigned long long>(s.lod.draw_calls), s.lod.culled_frustum,
      s.lod.culled_occlusion, s.lod.culled_horizon, s.lod.culled_distance, s.lod.cpu_build_ms,
      static_cast<unsigned long long>(s.lod.gpu_bytes));
  std::string result(buffer);
  if (s.physics.present) {
    char physics_buffer[1024];
    std::snprintf(
        physics_buffer, sizeof(physics_buffer),
        ",\"physics\":{\"step\":%llu,\"step_ms\":{\"p50\":%.3f,\"p95\":%.3f,\"p99\":%.3f},"
        "\"bodies\":%llu,\"awake\":%llu,\"sleeping\":%llu,\"islands\":%llu,"
        "\"constraints\":%llu,\"manifolds\":%llu,\"false_positive_rate\":%.4f,"
        "\"regions_active\":%llu,\"regions_static_pending\":%llu,"
        "\"activation_wait_p95_ms\":%.3f,\"memory_bytes\":%llu,\"anomalies\":%llu,"
        "\"cooks\":%llu}",
        static_cast<unsigned long long>(s.physics.step_index), s.physics.step_p50_ms,
        s.physics.step_p95_ms, s.physics.step_p99_ms,
        static_cast<unsigned long long>(s.physics.bodies_total),
        static_cast<unsigned long long>(s.physics.bodies_awake),
        static_cast<unsigned long long>(s.physics.bodies_sleeping),
        static_cast<unsigned long long>(s.physics.islands),
        static_cast<unsigned long long>(s.physics.constraints),
        static_cast<unsigned long long>(s.physics.manifolds), s.physics.false_positive_rate,
        static_cast<unsigned long long>(s.physics.regions_active),
        static_cast<unsigned long long>(s.physics.regions_static_pending),
        s.physics.activation_wait_p95_ms,
        static_cast<unsigned long long>(s.physics.memory_bytes),
        static_cast<unsigned long long>(s.physics.anomaly_total),
        static_cast<unsigned long long>(s.physics.cooks_total));
    result.pop_back();  // closing brace of the base object
    result += physics_buffer;
    result += '}';
  }
  return result;
}

std::string Observatory::to_text(const ObservatorySnapshot& s) {
  char buffer[1024];
  std::snprintf(
      buffer, sizeof(buffer),
      "OBSERVATORY frame=%llu total_ms=%.2f chunks loaded=%zu loading=%zu queue=%zu "
      "bytes=%zu loads=%llu unloads=%llu retries=%llu wait_p95_ms=%.2f jobs pending=%zu "
      "failed=%zu triangles=%llu draws=%llu culled f=%zu o=%zu h=%zu gpu_alloc=%llu "
      "frag=%.3f validation=%u",
      static_cast<unsigned long long>(s.frame_index), s.frame.total_ms, s.partition.loaded,
      s.partition.loading, s.partition.queue_depth, s.partition.bytes_loaded,
      static_cast<unsigned long long>(s.partition.total_loads),
      static_cast<unsigned long long>(s.partition.total_unloads),
      static_cast<unsigned long long>(s.partition.retries), s.partition.load_wait_p95_ms,
      s.job_pending, s.job_failed, static_cast<unsigned long long>(s.lod.total_triangles),
      static_cast<unsigned long long>(s.lod.draw_calls), s.lod.culled_frustum,
      s.lod.culled_occlusion, s.lod.culled_horizon,
      static_cast<unsigned long long>(s.gpu.allocated_bytes), s.gpu.fragmentation_ratio,
      s.gpu.validation_errors);
  std::string result(buffer);
  if (s.physics.present) {
    char physics_buffer[512];
    std::snprintf(physics_buffer, sizeof(physics_buffer),
                  " physics step=%llu step_p95_ms=%.2f bodies=%llu awake=%llu islands=%llu "
                  "constraints=%llu anomalies=%llu",
                  static_cast<unsigned long long>(s.physics.step_index), s.physics.step_p95_ms,
                  static_cast<unsigned long long>(s.physics.bodies_total),
                  static_cast<unsigned long long>(s.physics.bodies_awake),
                  static_cast<unsigned long long>(s.physics.islands),
                  static_cast<unsigned long long>(s.physics.constraints),
                  static_cast<unsigned long long>(s.physics.anomaly_total));
    result += physics_buffer;
  }
  return result;
}

std::vector<BudgetViolation> Observatory::evaluate_budgets(const ObservatorySnapshot& s,
                                                           const WorldBudgets& budgets) {
  std::vector<BudgetViolation> violations;
  const auto check = [&](const char* metric, double value, double budget) {
    if (value > budget) {
      violations.push_back(BudgetViolation{metric, value, budget});
    }
  };
  check("loaded_chunks", static_cast<double>(s.partition.loaded),
        static_cast<double>(budgets.max_loaded_chunks));
  check("chunk_bytes", static_cast<double>(s.partition.bytes_loaded),
        static_cast<double>(budgets.max_bytes));
  check("triangles", static_cast<double>(s.lod.total_triangles),
        static_cast<double>(budgets.max_triangles));
  check("draw_calls", static_cast<double>(s.lod.draw_calls),
        static_cast<double>(budgets.max_draw_calls));
  check("frame_cpu_ms", s.frame.total_ms, budgets.frame_cpu_budget_ms);
  check("load_wait_p95_ms", s.partition.load_wait_p95_ms, budgets.load_wait_p95_budget_ms);
  check("queue_depth", static_cast<double>(s.partition.queue_depth),
        static_cast<double>(budgets.max_queue_depth));
  if (s.gpu.budget_bytes > 0) {
    check("gpu_allocated_bytes", static_cast<double>(s.gpu.allocated_bytes),
          static_cast<double>(s.gpu.budget_bytes));
  }
  return violations;
}

}  // namespace wf::world
