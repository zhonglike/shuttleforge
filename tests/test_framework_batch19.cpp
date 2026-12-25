// WF-M7 batch19: B19-01 teleport capacity quantization
// fairness (two-level kind-then-center admission in
// WorldPartition) + B19-03 RTS pathfinding long-run
// continuation (sustained 5000-unit waves, queue-depth
// series, drain latency, starvation bound, memory
// estimate stability). Cap=4 and the 2x-baseline
// capacity criterion are unchanged; the capacity test
// itself lives in tests/test_teleport_service.cpp
// ([capacity]). Measurements on this VM only; no
// frame-rate or capacity promise.
#include "catch_amalgamated.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <map>
#include <mutex>
#include <vector>

#include "weftforge/framework/rtstd.h"
#include "weftforge/world/partition.h"

using namespace wf::framework;
using namespace wf::world;
using wf::JobSystem;

namespace {

// Dependency-free instant source: admission counts are
// isolated from dependency jobs submitted outside the cap.
class FairSource final : public IChunkContentSource {
 public:
  wf::Result<ChunkContent> load(ChunkCoord coord) override {
    return inner_.load(coord);
  }
  std::vector<ChunkCoord> dependencies(ChunkCoord) const override {
    return {};
  }

 private:
  ProceduralChunkSource inner_{11};
};

LoadCenter fair_center(std::uint64_t id, LoadCenterKind kind,
                       double x, int priority = 50) {
  LoadCenter c;
  c.id = id;
  c.kind = kind;
  c.position = WorldPosition{x, 0.0, 250.0};
  c.radius_m = 1200.0;  // 25 demanded chunks
  c.priority = priority;
  return c;
}

// Runs `updates` admission rounds under `cap` submissions
// per update and returns cumulative submitted counts per
// center id. Loads complete between updates so every
// round exercises admission, not job latency.
std::map<std::uint64_t, std::uint64_t> run_admission(
    const std::vector<LoadCenter>& centers, std::size_t cap,
    int updates) {
  JobSystem jobs(2);
  jobs.start();
  FairSource source;
  PartitionConfig config;
  config.max_loaded_chunks = 4096;
  config.max_bytes = 1ull << 30;
  config.max_load_submissions_per_update = cap;
  WorldPartition partition(jobs, source, config);
  partition.set_load_centers(centers);
  bool waits_idle = true;
  for (int u = 0; u < updates; ++u) {
    partition.update();
    waits_idle = jobs.wait_idle(60.0) && waits_idle;
    partition.poll_completions();
  }
  REQUIRE(waits_idle);
  std::map<std::uint64_t, std::uint64_t> submitted;
  for (const CenterStats& cs : partition.stats().centers) {
    submitted[cs.center_id] = cs.submitted;
  }
  jobs.stop();
  return submitted;
}

double percentile19(std::vector<double> v, double q) {
  if (v.empty()) return 0.0;
  std::sort(v.begin(), v.end());
  const std::size_t idx = static_cast<std::size_t>(
      std::min(1.0, q) * static_cast<double>(v.size() - 1) + 0.5);
  return v[idx];
}

RtsTdSession make_session19(std::int64_t total) {
  RtsTdLevelDesc d;
  d.grid_w = 96;
  d.grid_h = 96;
  d.base_cell = 48 * 96 + 2;
  d.enemy_base_cell = 48 * 96 + 93;
  d.enemy_base_hp = 1e9;
  d.base_hp = 1e9;
  d.config.time_limit_s = 3600.0;
  const std::int64_t half = total / 2;
  for (std::int64_t i = 0; i < half; ++i)
    d.units.push_back({true, 6.0 + (i % 20) * 0.9,
                       std::min(8.0 + (i / 20) * 0.9, 90.0), 0.0});
  for (std::int64_t i = 0; i < total - half; ++i)
    d.units.push_back({false, 72.0 + (i % 20) * 0.9,
                       std::min(8.0 + (i / 20) * 0.9, 90.0), 0.0});
  auto created = RtsTdSession::create(d);
  REQUIRE(created.ok());
  return created.value();
}

}  // namespace

TEST_CASE("b19 admission fairness: same-kind centers cannot "
          "crowd out another kind",
          "[unit][world][b19]") {
  // One ordinary Camera center vs the shipped protection
  // cap of 4 Generic centers (priority 90, as teleport
  // protection centers are), cap 8/update, 4 updates.
  // Flat per-center round-robin gave the ordinary center
  // ~1/5 of admissions; two-level fairness gives its
  // kind half the cap regardless of Generic count.
  for (const int generic_count : {4, 8}) {
    std::vector<LoadCenter> centers;
    centers.push_back(fair_center(1, LoadCenterKind::Camera, 250.0));
    for (int i = 0; i < generic_count; ++i) {
      centers.push_back(fair_center(
          100 + static_cast<std::uint64_t>(i),
          LoadCenterKind::Generic, 10250.0 + 5000.0 * i, 90));
    }
    const auto submitted = run_admission(centers, 8, 4);
    REQUIRE(submitted.at(1) == 16);  // half of 32 admissions
    std::uint64_t generic_total = 0;
    for (int i = 0; i < generic_count; ++i) {
      generic_total +=
          submitted.at(100 + static_cast<std::uint64_t>(i));
    }
    REQUIRE(generic_total == 16);
    // Within the kind, centers share evenly (difference
    // at most one admission over the run).
    std::uint64_t lo = submitted.at(100);
    std::uint64_t hi = lo;
    for (int i = 0; i < generic_count; ++i) {
      const std::uint64_t v =
          submitted.at(100 + static_cast<std::uint64_t>(i));
      lo = std::min(lo, v);
      hi = std::max(hi, v);
    }
    REQUIRE(hi - lo <= 1);
    std::printf(
        "FAIR19 generic=%d ordinary_submitted=%llu "
        "generic_total=%llu per_generic=[%llu,%llu]\n",
        generic_count,
        static_cast<unsigned long long>(submitted.at(1)),
        static_cast<unsigned long long>(generic_total),
        static_cast<unsigned long long>(lo),
        static_cast<unsigned long long>(hi));
  }
}

TEST_CASE("b19 admission fairness: insertion order does not "
          "change shares",
          "[unit][world][b19]") {
  std::vector<LoadCenter> forward;
  forward.push_back(fair_center(1, LoadCenterKind::Camera, 250.0));
  for (int i = 0; i < 4; ++i) {
    forward.push_back(fair_center(
        100 + static_cast<std::uint64_t>(i),
        LoadCenterKind::Generic, 10250.0 + 5000.0 * i, 90));
  }
  std::vector<LoadCenter> reversed(forward.rbegin(),
                                   forward.rend());
  const auto a = run_admission(forward, 8, 4);
  const auto b = run_admission(reversed, 8, 4);
  REQUIRE(a == b);
}

TEST_CASE("b19 admission fairness: odd cap ceil slot "
          "alternates, cap=1 does not starve",
          "[unit][world][b19]") {
  // Odd cap 7 with two kinds: the ceil slot alternates
  // across updates, so 4 updates split 14/14, not 16/12
  // for a fixed first kind.
  const std::vector<LoadCenter> two = {
      fair_center(1, LoadCenterKind::Camera, 250.0),
      fair_center(2, LoadCenterKind::Generic, 10250.0, 90)};
  const auto odd = run_admission(two, 7, 4);
  REQUIRE(odd.at(1) == 14);
  REQUIRE(odd.at(2) == 14);
  // Boundary cap=1: kinds alternate updates; the
  // ordinary kind is admitted within the first 2 updates
  // despite lower priority.
  const auto single = run_admission(two, 1, 2);
  REQUIRE(single.at(1) >= 1);
  REQUIRE(single.at(2) >= 1);
  std::printf("FAIR19 odd_cap7 camera=%llu generic=%llu "
              "cap1_2updates camera=%llu generic=%llu\n",
              static_cast<unsigned long long>(odd.at(1)),
              static_cast<unsigned long long>(odd.at(2)),
              static_cast<unsigned long long>(single.at(1)),
              static_cast<unsigned long long>(single.at(2)));
}

TEST_CASE("b19 rts path sustained long-run 5000",
          "[framework][b19]") {
  // B19-03 continuation: 8 sustained reorder waves at
  // 5000 units with obstacle toggling; queue depth
  // series, per-wave drain latency, accounting identity
  // (enqueued = served + cancelled + stale at rest),
  // and state-size stability across the run.
  auto s = make_session19(5000);
  const std::uint64_t bytes_before = s.state_bytes_estimate();
  const double goals[][2] = {{88.5, 48.5}, {20.5, 20.5},
                             {88.5, 80.5}, {30.5, 70.5},
                             {88.5, 48.5}, {15.5, 48.5},
                             {70.5, 15.5}, {48.5, 88.5}};
  std::vector<double> frame_ms;
  std::vector<double> drain_frames;
  std::int64_t max_pending = 0;
  std::int64_t max_wait_frames = 0;
  int drains = 0;
  for (int wave = 0; wave < 8; ++wave) {
    REQUIRE(s.select_box(0.0, 0.0, 96.0, 96.0).value() > 0);
    REQUIRE(s.issue_order(RtsTdOrderKind::AttackMove,
                          goals[wave][0], goals[wave][1])
                .ok());
    REQUIRE(s.set_dynamic_obstacle(48, 48, wave % 2 == 0).ok());
    int frames = 0;
    for (int f = 0; f < 4000; ++f) {
      const auto t0 = std::chrono::steady_clock::now();
      REQUIRE(s.frame().ok());
      const auto t1 = std::chrono::steady_clock::now();
      frame_ms.push_back(
          std::chrono::duration<double, std::milli>(t1 - t0)
              .count());
      const std::int64_t pending = s.path_stats().pending;
      REQUIRE(pending <= 5000);  // bounded by unit count
      max_pending = std::max(max_pending, pending);
      ++frames;
      if (pending == 0) break;
    }
    REQUIRE(s.path_stats().pending == 0);  // every wave drains
    drain_frames.push_back(frames);
    max_wait_frames = std::max<std::int64_t>(max_wait_frames,
                                             frames);
    ++drains;
    for (int f = 0; f < 10; ++f) REQUIRE(s.frame().ok());
    REQUIRE(s.path_stats().pending == 0);  // idle tail clean
  }
  const auto stats = s.path_stats();
  const std::uint64_t bytes_after = s.state_bytes_estimate();
  // Accounting: at rest every enqueued request was
  // served, cancelled, or discarded as stale; none lost,
  // none double-counted (no starvation by disappearance).
  REQUIRE(stats.requests_enqueued ==
          stats.requests_served + stats.cancelled +
              stats.stale_discarded);
  REQUIRE(stats.cache_entries <= 8192);  // cache capacity cap
  double sum = 0.0;
  for (double v : frame_ms) sum += v;
  const double hit_rate =
      stats.cache_hits + stats.cache_misses == 0
          ? 0.0
          : static_cast<double>(stats.cache_hits) /
                static_cast<double>(stats.cache_hits +
                                    stats.cache_misses);
  std::printf(
      "STAB19 units=5000 waves=8 frames=%zu mean_ms=%.3f "
      "p50_ms=%.3f p95_ms=%.3f p99_ms=%.3f max_ms=%.3f "
      "drain_p50=%.0f drain_p95=%.0f drain_p99=%.0f "
      "max_pending=%lld max_wait_frames=%lld enqueued=%llu "
      "served=%llu cancelled=%llu stale=%llu hit_rate=%.3f "
      "cache_entries=%zu bytes_before=%llu bytes_after=%llu\n",
      frame_ms.size(),
      sum / static_cast<double>(frame_ms.size()),
      percentile19(frame_ms, 0.50),
      percentile19(frame_ms, 0.95),
      percentile19(frame_ms, 0.99),
      *std::max_element(frame_ms.begin(), frame_ms.end()),
      percentile19(drain_frames, 0.50),
      percentile19(drain_frames, 0.95),
      percentile19(drain_frames, 0.99),
      static_cast<long long>(max_pending),
      static_cast<long long>(max_wait_frames),
      static_cast<unsigned long long>(stats.requests_enqueued),
      static_cast<unsigned long long>(stats.requests_served),
      static_cast<unsigned long long>(stats.cancelled),
      static_cast<unsigned long long>(stats.stale_discarded),
      hit_rate, stats.cache_entries,
      static_cast<unsigned long long>(bytes_before),
      static_cast<unsigned long long>(bytes_after));
  REQUIRE(drains == 8);
  REQUIRE(s.alive_count(true) > 0);
}
