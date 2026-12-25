#include "catch_amalgamated.hpp"

#include <string>

#include "weftforge/world/observatory.h"

using namespace wf::world;

namespace {

void settle(wf::JobSystem& jobs, WorldPartition& partition) {
  // WORLD-B-A01: accumulate loop outcomes, assert once.
  bool waits_idle = true;
  bool quiescent = false;
  for (int round = 0; round < 40; ++round) {
    waits_idle = jobs.wait_idle(60.0) && waits_idle;
    partition.poll_completions();
    if (partition.stats().loading == 0 && partition.stats().queue_depth == 0) {
      quiescent = true;
      break;
    }
    partition.update();
  }
  REQUIRE(waits_idle);
  REQUIRE(quiescent);
}

// Deterministic scripted streaming run used for reproducibility checks.
PartitionStats run_scripted_world() {
  wf::JobSystem jobs(2);
  jobs.start();
  ProceduralChunkSource source(777);
  WorldPartition partition(jobs, source);
  auto instance = WorldInstance::create("bench", 777);
  for (int step = 0; step < 12; ++step) {
    LoadCenter player;
    player.id = 1;
    player.position = WorldPosition{250.0 + step * 400.0, 0.0, 250.0};
    player.velocity = WorldPosition{40.0, 0.0, 0.0};
    player.prediction_seconds = 4.0;
    player.radius_m = 2000.0;
    player.priority = 80;
    LoadCenter teammate;
    teammate.id = 2;
    teammate.position = WorldPosition{250.0, 0.0, 3250.0};
    teammate.radius_m = 1500.0;
    partition.set_load_centers({player, teammate});
    partition.update();
    settle(jobs, partition);
    instance->time().advance(1.0 / 30.0);
  }
  const PartitionStats stats = partition.stats();
  jobs.stop();
  return stats;
}

}  // namespace

TEST_CASE("observatory snapshot gathers world, job and budget data",
          "[unit][world][observatory]") {
  wf::JobSystem jobs(2);
  jobs.start();
  ProceduralChunkSource source(42);
  WorldPartition partition(jobs, source);
  auto instance = WorldInstance::create("obs", 42);
  auto object = instance->create_object(WorldPosition{100, 0, 100});
  REQUIRE(object.ok());
  instance->time().advance(2.0);

  LoadCenter center;
  center.id = 1;
  center.position = WorldPosition{250, 0, 250};
  center.radius_m = 1500.0;
  partition.set_load_centers({center});
  partition.update();
  settle(jobs, partition);

  Observatory observatory;
  FrameTiming frame{1.0, 2.0, 3.0, 6.0};
  GpuStatsView gpu;
  gpu.allocated_bytes = 123456;
  gpu.block_bytes = 200000;
  gpu.fragmentation_ratio = 0.1;
  LodStatsView lod;
  lod.tier_chunks[0] = 3;
  lod.tier_chunks[1] = 5;
  lod.total_triangles = 9999;
  lod.draw_calls = 42;

  const ObservatorySnapshot snapshot =
      observatory.sample(partition, jobs, *instance, frame, gpu, lod);
  REQUIRE(snapshot.partition.loaded > 0);
  REQUIRE(snapshot.partition.load_wait_samples > 0);
  REQUIRE(snapshot.job_completed > 0);
  REQUIRE(snapshot.object_count == 1);
  REQUIRE(snapshot.game_seconds == Catch::Approx(24.0).margin(0.001));  // 2 s * 12x
  REQUIRE(snapshot.gpu.allocated_bytes == 123456);
  REQUIRE(snapshot.lod.total_triangles == 9999);

  const std::string json = Observatory::to_json(snapshot);
  REQUIRE(json.find("\"chunks\"") != std::string::npos);
  REQUIRE(json.find("\"load_wait_ms\"") != std::string::npos);
  REQUIRE(json.find("\"lod\"") != std::string::npos);
  const std::string text = Observatory::to_text(snapshot);
  REQUIRE(text.find("OBSERVATORY") == 0);
  jobs.stop();
}

TEST_CASE("budget evaluation names violations with values", "[unit][world][observatory]") {
  ObservatorySnapshot snapshot;
  snapshot.partition.loaded = 5000;
  snapshot.partition.bytes_loaded = 600u << 20;
  snapshot.partition.queue_depth = 900;
  snapshot.partition.load_wait_p95_ms = 900.0;
  snapshot.lod.total_triangles = 3000000;
  snapshot.lod.draw_calls = 9000;
  snapshot.frame.total_ms = 40.0;
  WorldBudgets budgets;
  const auto violations = Observatory::evaluate_budgets(snapshot, budgets);
  REQUIRE(violations.size() == 7);
  bool saw_triangles = false;
  for (const BudgetViolation& violation : violations) {
    REQUIRE(violation.value > violation.budget);
    if (violation.metric == "triangles") saw_triangles = true;
  }
  REQUIRE(saw_triangles);

  ObservatorySnapshot healthy;
  healthy.partition.loaded = 10;
  healthy.frame.total_ms = 5.0;
  REQUIRE(Observatory::evaluate_budgets(healthy, budgets).empty());
}

TEST_CASE("scripted benchmark world is reproducible", "[unit][world][observatory]") {
  const PartitionStats first = run_scripted_world();
  const PartitionStats second = run_scripted_world();
  REQUIRE(first.loaded == second.loaded);
  REQUIRE(first.total_loads == second.total_loads);
  REQUIRE(first.total_unloads == second.total_unloads);
  REQUIRE(first.bytes_loaded == second.bytes_loaded);
  REQUIRE(first.demand_count == second.demand_count);
  REQUIRE(first.centers.size() == 2);
}
