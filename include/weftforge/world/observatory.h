#pragma once

// WEFTFORGE world: runtime budgets and Observatory (WF-M4-007).
//
// One snapshot type gathers the numbers the M4 acceptance gates ask
// for: CPU frame breakdown, GPU allocation (passed in as a plain
// view from the render layer), chunk residency, LOD distribution,
// load-queue depth and wait latency, job backlog, failure/retry
// counts, multi-center attribution, and persistence-relevant state.
// Snapshots export as JSON or text; budgets evaluate to named
// violations. Benchmarks built on snapshots are reproducible: fixed
// seed + scripted path -> identical residency outcomes.

#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/world/partition.h"
#include "weftforge/world/world_instance.h"

namespace wf::world {

// Render-layer statistics passed in without an RHI dependency.
struct GpuStatsView {
  std::uint64_t allocated_bytes = 0;
  std::uint64_t block_bytes = 0;
  std::uint64_t budget_bytes = 0;
  double fragmentation_ratio = 0.0;
  std::uint64_t live_allocations = 0;
  std::uint32_t validation_errors = 0;
};

struct LodStatsView {
  std::size_t tier_chunks[4] = {};
  std::uint64_t tier_triangles[4] = {};
  std::uint64_t total_triangles = 0;
  std::uint64_t draw_calls = 0;
  std::size_t culled_frustum = 0;
  std::size_t culled_occlusion = 0;
  std::size_t culled_horizon = 0;
  std::size_t culled_distance = 0;
  double cpu_build_ms = 0.0;
  std::uint64_t gpu_bytes = 0;
};

// Physics-layer statistics passed in without a physics
// dependency (WF-M5-009 plain-view bridge, GpuStatsView pattern).
// `present` is false when no physics observatory snapshot was
// supplied (level Off or no physics world).
struct PhysicsStatsView {
  bool present = false;
  std::uint64_t step_index = 0;
  double step_p50_ms = 0.0;
  double step_p95_ms = 0.0;
  double step_p99_ms = 0.0;
  double broadphase_p50_ms = 0.0;
  double narrowphase_p50_ms = 0.0;
  double velocity_solve_p50_ms = 0.0;
  std::uint64_t bodies_total = 0;
  std::uint64_t bodies_awake = 0;
  std::uint64_t bodies_sleeping = 0;
  std::uint64_t islands = 0;
  std::uint64_t constraints = 0;
  std::uint64_t manifolds = 0;
  double false_positive_rate = 0.0;
  std::uint64_t regions_active = 0;
  std::uint64_t regions_static_pending = 0;
  double activation_wait_p95_ms = 0.0;
  std::uint64_t memory_bytes = 0;
  std::uint64_t anomaly_total = 0;
  std::uint64_t cooks_total = 0;
};

struct FrameTiming {
  double update_ms = 0.0;     // game/world logic
  double streaming_ms = 0.0;  // partition update + completion polling
  double render_cpu_ms = 0.0; // scene sync + command recording (CPU)
  double total_ms = 0.0;
};

struct ObservatorySnapshot {
  std::uint64_t frame_index = 0;
  FrameTiming frame;
  PartitionStats partition;
  std::size_t job_pending = 0;
  std::size_t job_completed = 0;
  std::size_t job_failed = 0;
  std::size_t job_records = 0;
  double game_seconds = 0.0;
  double game_rate = 1.0;
  std::size_t object_count = 0;
  std::size_t dirty_chunks = 0;
  GpuStatsView gpu;
  LodStatsView lod;
  PhysicsStatsView physics;
};

struct WorldBudgets {
  std::size_t max_loaded_chunks = 2048;
  std::size_t max_bytes = 512u << 20;
  std::uint64_t max_triangles = 2000000;
  std::uint64_t max_draw_calls = 4096;
  double frame_cpu_budget_ms = 16.6;
  double load_wait_p95_budget_ms = 250.0;
  std::size_t max_queue_depth = 512;
};

struct BudgetViolation {
  std::string metric;
  double value = 0.0;
  double budget = 0.0;
};

class Observatory {
 public:
  ObservatorySnapshot sample(const WorldPartition& partition, const JobSystem& jobs,
                             const WorldInstance& instance, const FrameTiming& frame,
                             const GpuStatsView& gpu, const LodStatsView& lod);

  static std::string to_json(const ObservatorySnapshot& snapshot);
  static std::string to_text(const ObservatorySnapshot& snapshot);
  static std::vector<BudgetViolation> evaluate_budgets(const ObservatorySnapshot& snapshot,
                                                       const WorldBudgets& budgets);

 private:
  std::uint64_t frame_counter_ = 0;
};

}  // namespace wf::world
