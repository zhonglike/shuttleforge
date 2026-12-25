#include "catch_amalgamated.hpp"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <map>
#include <mutex>
#include <thread>

#include "weftforge/world/partition.h"

using namespace wf::world;
using wf::JobSystem;

namespace {

void settle(JobSystem& jobs, WorldPartition& partition) {
  // WORLD-B-A01: accumulate loop outcomes, assert once.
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

// Instant source with per-chunk call counting and no dependencies, so
// multi-center scheduling behavior is isolated from dependency jobs.
class CountingSource final : public IChunkContentSource {
 public:
  wf::Result<ChunkContent> load(ChunkCoord coord) override {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      ++calls_[coord];
    }
    return inner_.load(coord);
  }
  std::vector<ChunkCoord> dependencies(ChunkCoord) const override { return {}; }
  int calls(ChunkCoord coord) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = calls_.find(coord);
    return it == calls_.end() ? 0 : it->second;
  }

 private:
  ProceduralChunkSource inner_{11};
  mutable std::mutex mutex_;
  std::map<ChunkCoord, int> calls_;
};

// Source whose loads block until released (keeps chunks in Loading).
class GatedSource final : public IChunkContentSource {
 public:
  wf::Result<ChunkContent> load(ChunkCoord coord) override {
    entered_ = true;
    std::unique_lock<std::mutex> lock(mutex_);
    cv_.wait(lock, [this] { return released_; });
    return inner_.load(coord);
  }
  std::vector<ChunkCoord> dependencies(ChunkCoord) const override { return {}; }
  bool entered() const { return entered_.load(); }
  void release() {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      released_ = true;
    }
    cv_.notify_all();
  }

 private:
  ProceduralChunkSource inner_{13};
  std::atomic<bool> entered_{false};
  std::mutex mutex_;
  std::condition_variable cv_;
  bool released_ = false;
};

LoadCenter center(std::uint64_t id, double x, double z, double radius, int priority = 50) {
  LoadCenter c;
  c.id = id;
  c.position = WorldPosition{x, 0.0, z};
  c.radius_m = radius;
  c.priority = priority;
  return c;
}

const CenterStats* find_center(const PartitionStats& stats, std::uint64_t id) {
  for (const CenterStats& cs : stats.centers) {
    if (cs.center_id == id) return &cs;
  }
  return nullptr;
}

}  // namespace

TEST_CASE("multi-center demands deduplicate into one load", "[unit][world][streaming]") {
  JobSystem jobs(2);
  jobs.start();
  CountingSource source;
  WorldPartition partition(jobs, source);
  partition.set_load_centers({center(1, 250, 250, 600), center(2, 300, 300, 600)});
  partition.update();
  settle(jobs, partition);

  const ChunkCoord shared{0, 0};
  REQUIRE(partition.state(shared) == ChunkState::Loaded);
  REQUIRE(source.calls(shared) == 1);          // one load job, not two
  REQUIRE(partition.load_count(shared) == 1);
  REQUIRE(partition.chunk_centers(shared).size() == 2);
  REQUIRE(partition.stats().merged_requests >= 1);
  jobs.stop();
}

TEST_CASE("one center leaving never unloads another center's chunks",
          "[unit][world][streaming]") {
  JobSystem jobs(2);
  jobs.start();
  CountingSource source;
  WorldPartition partition(jobs, source);
  partition.set_load_centers({center(1, 250, 250, 100), center(2, 250, 250, 100)});
  partition.update();
  settle(jobs, partition);
  const ChunkCoord chunk{0, 0};
  REQUIRE(partition.state(chunk) == ChunkState::Loaded);

  // Center 1 teleports far away; center 2 still needs the chunk.
  partition.upsert_load_center(center(1, 100250, 250, 100));
  partition.update();
  settle(jobs, partition);
  REQUIRE(partition.state(chunk) == ChunkState::Loaded);
  REQUIRE(partition.stats().total_unloads == 0);

  // Center 2 also leaves: now the chunk unloads.
  partition.upsert_load_center(center(2, 100250, 250, 100));
  partition.update();
  settle(jobs, partition);
  REQUIRE(partition.state(chunk) == ChunkState::Unloaded);
  REQUIRE(partition.stats().total_unloads >= 1);
  jobs.stop();
}

TEST_CASE("a loading chunk is not cancelled while another center needs it",
          "[unit][world][streaming]") {
  JobSystem jobs(1);
  jobs.start();
  GatedSource source;
  WorldPartition partition(jobs, source);
  partition.set_load_centers({center(1, 250, 250, 100), center(2, 250, 250, 100)});
  partition.update();
  // Time-bounded wait (not spin-count) for the load to start.
  const auto entered_deadline =
      std::chrono::steady_clock::now() + std::chrono::seconds(30);
  while (!source.entered() &&
         std::chrono::steady_clock::now() < entered_deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
  REQUIRE(source.entered());
  REQUIRE(partition.state(ChunkCoord{0, 0}) == ChunkState::Loading);

  partition.remove_load_center(1);
  partition.update();  // must not cancel: center 2 still demands it
  REQUIRE(partition.state(ChunkCoord{0, 0}) == ChunkState::Loading);
  REQUIRE(partition.stats().cancelled == 0);

  source.release();
  settle(jobs, partition);
  REQUIRE(partition.state(ChunkCoord{0, 0}) == ChunkState::Loaded);
  jobs.stop();
}

TEST_CASE("movement prediction preloads chunks ahead of a moving center",
          "[unit][world][streaming]") {
  JobSystem jobs(2);
  jobs.start();
  CountingSource source;
  WorldPartition partition(jobs, source);
  LoadCenter moving = center(1, 250, 250, 100);
  moving.velocity = WorldPosition{100.0, 0.0, 0.0};
  moving.prediction_seconds = 10.0;  // predicted x = 1250 -> chunk (2,0)
  partition.set_load_centers({moving});
  partition.update();
  settle(jobs, partition);

  const ChunkCoord ahead{2, 0};
  REQUIRE(partition.chunk_demanded(ahead));
  REQUIRE(partition.chunk_predicted_only(ahead));
  REQUIRE(partition.state(ahead) == ChunkState::Loaded);
  const CenterStats* cs = find_center(partition.stats(), 1);
  REQUIRE(cs != nullptr);
  REQUIRE(cs->predicted_chunks >= 1);

  // Control: without prediction the same chunk is out of range.
  moving.prediction_seconds = 0.0;
  partition.set_load_centers({moving});
  partition.update();
  REQUIRE_FALSE(partition.chunk_demanded(ahead));
  jobs.stop();
}

TEST_CASE("round-robin admission prevents low-priority starvation",
          "[unit][world][streaming]") {
  JobSystem jobs(2);
  jobs.start();
  CountingSource source;
  PartitionConfig config;
  config.max_load_submissions_per_update = 1;  // one admission per update
  WorldPartition partition(jobs, source, config);
  // High-priority center demands many chunks; low-priority center one.
  partition.set_load_centers(
      {center(1, 250, 250, 2000, 100), center(2, 10250, 250, 100, 0)});

  const ChunkCoord low_chunk{20, 0};
  bool low_loaded = false;
  bool waits_idle = true;
  for (int update = 0; update < 4 && !low_loaded; ++update) {
    partition.update();
    waits_idle = jobs.wait_idle(60.0) && waits_idle;
    partition.poll_completions();
    low_loaded = partition.state(low_chunk) == ChunkState::Loaded;
  }
  REQUIRE(waits_idle);
  REQUIRE(low_loaded);  // admitted within 4 updates despite priority 0
  const PartitionStats stats = partition.stats();
  REQUIRE(stats.queue_depth > 0);  // high center still has pending work
  const CenterStats* low = find_center(stats, 2);
  REQUIRE(low != nullptr);
  REQUIRE(low->submitted >= 1);
  jobs.stop();
}

TEST_CASE("budget attribution splits shared chunks across centers",
          "[unit][world][streaming]") {
  JobSystem jobs(2);
  jobs.start();
  CountingSource source;
  WorldPartition partition(jobs, source);
  partition.set_load_centers({center(1, 250, 250, 600), center(2, 250, 250, 600)});
  partition.update();
  settle(jobs, partition);

  const PartitionStats stats = partition.stats();
  const CenterStats* a = find_center(stats, 1);
  const CenterStats* b = find_center(stats, 2);
  REQUIRE(a != nullptr);
  REQUIRE(b != nullptr);
  REQUIRE(a->loaded_chunks >= 1);
  REQUIRE(b->loaded_chunks >= 1);
  // Identical centers share every chunk: attributed bytes sum to the
  // unique resident total (no double counting in the budget).
  REQUIRE(a->bytes_attributed + b->bytes_attributed ==
          Catch::Approx(static_cast<double>(stats.bytes_loaded)).epsilon(0.001));
  jobs.stop();
}

TEST_CASE("multi-center hysteresis: boundary oscillation loads once",
          "[unit][world][streaming]") {
  JobSystem jobs(2);
  jobs.start();
  CountingSource source;
  WorldPartition partition(jobs, source);
  const ChunkCoord chunk{1, 0};
  partition.set_load_centers({center(1, 450, 250, 100), center(2, 750, 250, 100)});
  partition.update();
  settle(jobs, partition);
  REQUIRE(partition.state(chunk) == ChunkState::Loaded);

  for (int i = 0; i < 20; ++i) {
    partition.upsert_load_center(center(1, i % 2 == 0 ? 350 : 450, 250, 100));
    partition.update();
    settle(jobs, partition);
  }
  REQUIRE(partition.state(chunk) == ChunkState::Loaded);
  REQUIRE(partition.load_count(chunk) == 1);
  jobs.stop();
}

TEST_CASE("three centers all receive admissions under a tight cap",
          "[unit][world][streaming]") {
  JobSystem jobs(2);
  jobs.start();
  CountingSource source;
  PartitionConfig config;
  config.max_load_submissions_per_update = 1;
  WorldPartition partition(jobs, source, config);
  partition.set_load_centers({center(1, 250, 250, 100, 100), center(2, 5250, 250, 100, 50),
                              center(3, 10250, 250, 100, 0)});
  for (int update = 0; update < 3; ++update) {
    partition.update();
    REQUIRE(jobs.wait_idle(60.0));
    partition.poll_completions();
  }
  REQUIRE(partition.state(ChunkCoord{0, 0}) == ChunkState::Loaded);
  REQUIRE(partition.state(ChunkCoord{10, 0}) == ChunkState::Loaded);
  REQUIRE(partition.state(ChunkCoord{20, 0}) == ChunkState::Loaded);
  jobs.stop();
}

// WF-M7-STREAMING-REPEAT-STABILITY-FLAKE-001 regression:
// poll_completions racing worker completion must never
// misclassify a finished load as "job ended without
// content" and retry it (duplicate source load). A tight
// concurrent poller maximizes the check-then-probe window
// across many chunks and partition lifecycles; every chunk
// must load exactly once with zero retries.
TEST_CASE("concurrent polling never duplicates a completed load",
          "[unit][world][streaming][b18]") {
  int violations = 0;
  std::uint64_t total_retries = 0;
  for (int iter = 0; iter < 60; ++iter) {
    JobSystem jobs(4);
    jobs.start();
    CountingSource source;
    WorldPartition partition(jobs, source);
    partition.set_load_centers(
        {center(1, 250, 250, 1600), center(2, 300, 300, 1600)});
    partition.update();
    std::atomic<bool> stop{false};
    std::thread poller([&] {
      while (!stop.load(std::memory_order_relaxed)) {
        partition.poll_completions();
      }
    });
    bool idle = true;
    idle = jobs.wait_idle(60.0) && idle;
    stop.store(true, std::memory_order_relaxed);
    poller.join();
    partition.poll_completions();
    REQUIRE(idle);
    REQUIRE(partition.stats().loading == 0);
    total_retries += partition.stats().retries;
    for (ChunkCoord coord : partition.loaded_chunks()) {
      if (source.calls(coord) != 1 || partition.load_count(coord) != 1) {
        ++violations;
      }
    }
    jobs.stop();
  }
  std::printf("FLAKE18 iterations=60 violations=%d retries=%llu\n",
              violations, static_cast<unsigned long long>(total_retries));
  REQUIRE(violations == 0);
  REQUIRE(total_retries == 0);
}
