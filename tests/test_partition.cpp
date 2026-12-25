#include "catch_amalgamated.hpp"

#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <mutex>
#include <thread>

#include "weftforge/world/partition.h"

using namespace wf::world;
using wf::JobSystem;

namespace {

void settle(JobSystem& jobs, WorldPartition& partition) {
  // Drive to quiescence: poll may submit retries, whose jobs then need
  // another wait+poll round. Generous timeouts: the VM is shared, and
  // thousands of procedural chunk loads must not flake under load.
  // WORLD-B-A01: accumulate loop outcomes, assert once (round
  // counts depend on async completion timing).
  bool waits_idle = true;
  bool quiescent = false;
  for (int round = 0; round < 40; ++round) {
    waits_idle = jobs.wait_idle(60.0) && waits_idle;
    partition.poll_completions();
    if (partition.stats().loading == 0) {
      quiescent = true;
      break;
    }
  }
  REQUIRE(waits_idle);
  REQUIRE(quiescent);
}

class FlakySource final : public IChunkContentSource {
 public:
  explicit FlakySource(int failures_before_success)
      : failures_(failures_before_success) {}
  wf::Result<ChunkContent> load(ChunkCoord coord) override {
    ++attempts;
    if (failures_ > 0) {
      --failures_;
      return wf::make_error(wf::ErrorCode::Unavailable, "flaky failure");
    }
    return inner_.load(coord);
  }
  void fix() { failures_ = 0; }
  std::atomic<int> attempts{0};

 private:
  int failures_;
  ProceduralChunkSource inner_{7};
};

class SlowSource final : public IChunkContentSource {
 public:
  wf::Result<ChunkContent> load(ChunkCoord coord) override {
    entered_ = true;
    std::unique_lock<std::mutex> lock(mutex_);
    cv_.wait(lock, [this] { return released_; });
    return inner_.load(coord);
  }
  bool entered() const { return entered_.load(); }
  void release() {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      released_ = true;
    }
    cv_.notify_all();
  }

 private:
  ProceduralChunkSource inner_{9};
  std::atomic<bool> entered_{false};
  std::mutex mutex_;
  std::condition_variable cv_;
  bool released_ = false;
};

}  // namespace

TEST_CASE("procedural chunk source is deterministic", "[unit][world]") {
  ProceduralChunkSource a(42), b(42), other(43);
  auto first = a.load(ChunkCoord{3, -2});
  auto second = b.load(ChunkCoord{3, -2});
  auto different = other.load(ChunkCoord{3, -2});
  REQUIRE(first.ok());
  REQUIRE(second.ok());
  REQUIRE(first.value().height_grid == second.value().height_grid);
  REQUIRE(first.value().objects.size() == second.value().objects.size());
  REQUIRE(first.value().objects.size() >= 8);
  REQUIRE(first.value().objects.size() <= 24);
  REQUIRE(first.value().height_grid.size() == 17u * 17u);
  for (float h : first.value().height_grid) {
    REQUIRE(std::isfinite(h));
  }
  REQUIRE(first.value().height_grid != different.value().height_grid);
  // Neighboring chunk heights are continuous at the shared edge
  // (world-space noise), within float tolerance.
  auto east = a.load(ChunkCoord{4, -2});
  REQUIRE(east.ok());
  for (int gz = 0; gz < 17; ++gz) {
    const float west_edge = first.value().height_grid[gz * 17 + 16];
    const float east_edge = east.value().height_grid[gz * 17 + 0];
    REQUIRE(std::abs(west_edge - east_edge) < 1e-3f);
  }
}

TEST_CASE("partition loads by straight-line distance, not rings", "[unit][world]") {
  JobSystem jobs(2);
  jobs.start();
  ProceduralChunkSource source(1);
  PartitionConfig config;
  config.max_loaded_chunks = 100000;
  config.max_bytes = 1ull << 30;
  WorldPartition partition(jobs, source, config);
  const WorldPosition center{250.0, 0.0, 250.0};

  SECTION("R=100 loads only the containing chunk") {
    partition.set_load_radius_meters(100.0);
    REQUIRE(partition.radius_units() == 1);
    partition.update(center);
    settle(jobs, partition);
    REQUIRE(partition.stats().loaded == 1);
    REQUIRE(partition.state(ChunkCoord{0, 0}) == ChunkState::Loaded);
    REQUIRE(partition.state(ChunkCoord{1, 0}) == ChunkState::Unloaded);
  }
  SECTION("R=300 excludes diagonal chunks at 353m") {
    partition.set_load_radius_meters(300.0);
    REQUIRE(partition.radius_units() == 1);
    partition.update(center);
    settle(jobs, partition);
    // Plus shape: center + 4 edge neighbors; diagonals excluded.
    REQUIRE(partition.stats().loaded == 5);
    REQUIRE(partition.state(ChunkCoord{1, 1}) == ChunkState::Unloaded);
    REQUIRE(partition.state(ChunkCoord{1, 0}) == ChunkState::Loaded);
  }
  SECTION("R=500 loads the full 3x3 neighborhood") {
    partition.set_load_radius_meters(500.0);
    REQUIRE(partition.radius_units() == 1);
    partition.update(center);
    settle(jobs, partition);
    REQUIRE(partition.stats().loaded == 9);
  }
  SECTION("R=501 reaches two units along axes but not far corners") {
    partition.set_load_radius_meters(501.0);
    REQUIRE(partition.radius_units() == 2);
    partition.update(center);
    settle(jobs, partition);
    REQUIRE(partition.state(ChunkCoord{2, 0}) == ChunkState::Unloaded);  // 750m
    REQUIRE(partition.state(ChunkCoord{1, 1}) == ChunkState::Loaded);    // 353m
    REQUIRE(partition.stats().loaded == 9);
  }
  SECTION("R=16000 is 32 units with corners excluded") {
    partition.set_load_radius_meters(16000.0);
    REQUIRE(partition.radius_units() == 32);
    partition.update(center);
    settle(jobs, partition);
    REQUIRE(partition.state(ChunkCoord{32, 0}) == ChunkState::Loaded);   // 15750m
    REQUIRE(partition.state(ChunkCoord{32, 32}) == ChunkState::Unloaded);  // ~22274m
    const std::size_t loaded = partition.stats().loaded;
    REQUIRE(loaded > 3000);
    REQUIRE(loaded < 65u * 65u);
  }
  jobs.stop();
}

TEST_CASE("hysteresis prevents boundary load oscillation", "[unit][world]") {
  JobSystem jobs(2);
  jobs.start();
  ProceduralChunkSource source(2);
  PartitionConfig config;
  config.load_radius_m = 500.0;
  config.hysteresis_m = 250.0;
  WorldPartition partition(jobs, source, config);
  const ChunkCoord edge{1, 0};

  partition.update(WorldPosition{250.0, 0.0, 250.0});  // 250m from edge chunk
  settle(jobs, partition);
  REQUIRE(partition.state(edge) == ChunkState::Loaded);
  REQUIRE(partition.load_count(edge) == 1);

  // Alternate across the load boundary 100 times: at x=-200 the edge
  // chunk is 700m away (>R, <=R+H), so it must stay resident.
  for (int i = 0; i < 100; ++i) {
    partition.update(WorldPosition{-200.0, 0.0, 250.0});
    settle(jobs, partition);
    partition.update(WorldPosition{250.0, 0.0, 250.0});
    settle(jobs, partition);
  }
  REQUIRE(partition.state(edge) == ChunkState::Loaded);
  REQUIRE(partition.load_count(edge) == 1);

  // Beyond R+H (900m) it unloads.
  partition.update(WorldPosition{-400.0, 0.0, 250.0});
  settle(jobs, partition);
  REQUIRE(partition.state(edge) == ChunkState::Unloaded);
  REQUIRE(partition.stats().total_unloads >= 1);
  jobs.stop();
}

TEST_CASE("duplicate load requests merge into one job", "[unit][world]") {
  JobSystem jobs(1);
  jobs.start();
  SlowSource source;
  WorldPartition partition(jobs, source);
  const ChunkCoord coord{0, 0};
  partition.request_load(coord);
  partition.request_load(coord);
  partition.request_load(coord);
  partition.request_load(coord);
  partition.request_load(coord);
  REQUIRE(partition.stats().merged_requests >= 4);
  source.release();
  settle(jobs, partition);
  REQUIRE(partition.state(coord) == ChunkState::Loaded);
  REQUIRE(partition.stats().total_loads == 1);
  jobs.stop();
}

TEST_CASE("moving away cancels an in-flight load", "[unit][world]") {
  JobSystem jobs(1);
  jobs.start();
  SlowSource source;
  PartitionConfig config;
  config.load_radius_m = 500.0;
  config.hysteresis_m = 100.0;
  WorldPartition partition(jobs, source, config);
  partition.update(WorldPosition{250.0, 0.0, 250.0});
  // Wait until the slow load is actually running (time-bounded,
  // not spin-count: a loaded host may not start the worker
  // within a fixed iteration budget).
  const auto entered_deadline =
      std::chrono::steady_clock::now() + std::chrono::seconds(30);
  while (!source.entered() &&
         std::chrono::steady_clock::now() < entered_deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }
  REQUIRE(source.entered());
  partition.update(WorldPosition{100000.0, 0.0, 100000.0});  // far away
  REQUIRE(partition.state(ChunkCoord{0, 0}) == ChunkState::Unloaded);
  REQUIRE(partition.stats().cancelled >= 1);
  source.release();
  settle(jobs, partition);
  // Late completion is discarded; the chunk stays unloaded.
  REQUIRE(partition.state(ChunkCoord{0, 0}) == ChunkState::Unloaded);
  REQUIRE(partition.content(ChunkCoord{0, 0}) == nullptr);
  jobs.stop();
}

TEST_CASE("failed loads retry with a cap, then recover via retry_failed", "[unit][world]") {
  JobSystem jobs(1);
  jobs.start();
  FlakySource source(2);  // fails twice, then succeeds
  WorldPartition partition(jobs, source);
  partition.request_load(ChunkCoord{0, 0});
  settle(jobs, partition);
  // Retries are submitted from poll; drive until loaded.
  for (int i = 0; i < 10 && partition.state(ChunkCoord{0, 0}) != ChunkState::Loaded; ++i) {
    settle(jobs, partition);
  }
  REQUIRE(partition.state(ChunkCoord{0, 0}) == ChunkState::Loaded);
  REQUIRE(partition.stats().retries == 2);

  FlakySource always_fail(1000);
  WorldPartition failing(jobs, always_fail);
  failing.request_load(ChunkCoord{5, 5});
  for (int i = 0; i < 12 && failing.state(ChunkCoord{5, 5}) != ChunkState::Failed; ++i) {
    settle(jobs, failing);
  }
  REQUIRE(failing.state(ChunkCoord{5, 5}) == ChunkState::Failed);
  always_fail.fix();
  failing.retry_failed();
  settle(jobs, failing);
  REQUIRE(failing.state(ChunkCoord{5, 5}) == ChunkState::Loaded);
  jobs.stop();
}

TEST_CASE("budget clamps residency to the nearest chunks", "[unit][world]") {
  JobSystem jobs(2);
  jobs.start();
  ProceduralChunkSource source(3);
  PartitionConfig config;
  config.load_radius_m = 5000.0;
  config.max_loaded_chunks = 4;
  config.max_bytes = 1ull << 30;
  WorldPartition partition(jobs, source, config);
  partition.update(WorldPosition{250.0, 0.0, 250.0});
  settle(jobs, partition);
  REQUIRE(partition.stats().loaded <= 4);
  REQUIRE(partition.stats().deferred_by_budget > 0);
  REQUIRE(partition.state(ChunkCoord{0, 0}) == ChunkState::Loaded);
  REQUIRE(partition.state(ChunkCoord{9, 0}) == ChunkState::Unloaded);
  jobs.stop();
}

TEST_CASE("dirty chunks are saved before unload; save failure blocks it", "[unit][world]") {
  JobSystem jobs(1);
  jobs.start();
  ProceduralChunkSource source(4);
  PartitionConfig config;
  config.load_radius_m = 500.0;
  config.hysteresis_m = 0.0;
  WorldPartition partition(jobs, source, config);
  bool save_succeeds = false;
  int save_calls = 0;
  partition.set_dirty_hooks(
      [](ChunkCoord) { return true; },
      [&](ChunkCoord) -> wf::Status {
        ++save_calls;
        if (save_succeeds) return wf::ok_status();
        return wf::make_error(wf::ErrorCode::IoError, "disk full (test)");
      });
  partition.update(WorldPosition{250.0, 0.0, 250.0});
  settle(jobs, partition);
  REQUIRE(partition.state(ChunkCoord{0, 0}) == ChunkState::Loaded);

  partition.update(WorldPosition{50000.0, 0.0, 50000.0});
  REQUIRE(partition.state(ChunkCoord{0, 0}) == ChunkState::Loaded);  // blocked
  REQUIRE(partition.stats().dirty_unload_blocked >= 1);
  REQUIRE(save_calls >= 1);

  save_succeeds = true;
  partition.update(WorldPosition{50000.0, 0.0, 50000.0});
  REQUIRE(partition.state(ChunkCoord{0, 0}) == ChunkState::Unloaded);
  jobs.stop();
}

TEST_CASE("chunk dependencies load before their dependents", "[unit][world]") {
  JobSystem jobs(2);
  jobs.start();
  ProceduralChunkSource source(42);
  // Find a chunk with a declared dependency.
  ChunkCoord dependent{0, 0};
  bool found = false;
  for (int cx = -5; cx < 20 && !found; ++cx) {
    if (!source.dependencies(ChunkCoord{cx, 0}).empty()) {
      dependent = ChunkCoord{cx, 0};
      found = true;
    }
  }
  REQUIRE(found);
  const ChunkCoord dependency = source.dependencies(dependent).front();
  WorldPartition partition(jobs, source);
  partition.request_load(dependent);
  settle(jobs, partition);
  REQUIRE(partition.state(dependency) == ChunkState::Loaded);
  REQUIRE(partition.state(dependent) == ChunkState::Loaded);
  jobs.stop();
}

TEST_CASE("a failed dependency never leaves its dependent stuck loading", "[unit][world]") {
  // Regression: a job whose dependency fails reaches a terminal state
  // without running its load function; the partition must resolve it
  // (retry/fail) instead of leaving the chunk in Loading forever.
  class DepFailSource final : public IChunkContentSource {
   public:
    wf::Result<ChunkContent> load(ChunkCoord coord) override {
      if (coord == ChunkCoord{0, 0}) {
        return wf::make_error(wf::ErrorCode::Unavailable, "dependency always fails");
      }
      return inner_.load(coord);
    }
    std::vector<ChunkCoord> dependencies(ChunkCoord coord) const override {
      if (coord == ChunkCoord{1, 0}) {
        return {ChunkCoord{0, 0}};
      }
      return {};
    }

   private:
    ProceduralChunkSource inner_{11};
  };
  JobSystem jobs(2);
  jobs.start();
  DepFailSource source;
  WorldPartition partition(jobs, source);
  partition.request_load(ChunkCoord{1, 0});
  settle(jobs, partition);
  REQUIRE(partition.stats().loading == 0);
  REQUIRE(partition.state(ChunkCoord{0, 0}) == ChunkState::Failed);
  // The dependent resolves one way or the other; it must not stick.
  const ChunkState dependent_state = partition.state(ChunkCoord{1, 0});
  REQUIRE((dependent_state == ChunkState::Loaded || dependent_state == ChunkState::Failed));
  jobs.stop();
}

TEST_CASE("partition survives concurrent update storms", "[stress][world]") {
  JobSystem jobs(4);
  jobs.start();
  ProceduralChunkSource source(5);
  PartitionConfig config;
  config.load_radius_m = 1000.0;
  config.hysteresis_m = 250.0;
  config.max_loaded_chunks = 64;
  WorldPartition partition(jobs, source, config);
  std::atomic<bool> stop{false};
  std::vector<std::thread> threads;
  for (int t = 0; t < 4; ++t) {
    threads.emplace_back([&, t] {
      std::uint64_t x = 12345 + static_cast<std::uint64_t>(t) * 977;
      while (!stop.load()) {
        x ^= x << 13;
        x ^= x >> 7;
        x ^= x << 17;
        const double cx = static_cast<double>(x % 4000) - 2000.0;
        const double cz = static_cast<double>((x >> 20) % 4000) - 2000.0;
        partition.update(WorldPosition{cx, 0.0, cz});
        partition.request_load(chunk_of(WorldPosition{cx, 0.0, cz}));
        partition.poll_completions();
      }
    });
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(1500));
  stop = true;
  for (auto& thread : threads) {
    thread.join();
  }
  settle(jobs, partition);
  const PartitionStats stats = partition.stats();
  REQUIRE(stats.loaded <= 64);
  REQUIRE(stats.total_loads >= stats.loaded);
  // Every loaded chunk has content; no chunk is stuck Loading.
  REQUIRE(stats.loading == 0);
  jobs.stop();
}
