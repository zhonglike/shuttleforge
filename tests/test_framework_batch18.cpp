// WF-M7 batch18: B18-03 RTS pathfinding long-run
// stability at 1000/5000 tiers (queue-depth time series,
// per-wave completion latency P50/P95/P99, overload
// recovery). Measurements on this VM only; no frame-rate
// or capacity promise. B18-01 streaming regression lives
// in tests/test_streaming.cpp ([b18]).
#include "catch_amalgamated.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>

#include "weftforge/framework/rtstd.h"

using namespace wf::framework;
namespace {

double percentile18(std::vector<double> v, double q) {
  if (v.empty()) return 0.0;
  std::sort(v.begin(), v.end());
  const std::size_t idx = static_cast<std::size_t>(
      std::min(1.0, q) * static_cast<double>(v.size() - 1) + 0.5);
  return v[idx];
}

RtsTdSession make_session(std::int64_t total) {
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

TEST_CASE("b18 rts path long-run tiers 1000 5000",
          "[framework][b18]") {
  const std::int64_t tiers[] = {1000, 5000};
  const double goals[][2] = {{88.5, 48.5}, {20.5, 20.5},
                             {88.5, 80.5}, {30.5, 70.5}};
  for (std::int64_t total : tiers) {
    auto s = make_session(total);
    std::vector<double> frame_ms;
    std::vector<double> drain_frames;   // completion latency
    std::vector<std::int64_t> queue_series;
    std::int64_t max_pending = 0;
    int drains = 0;
    for (int wave = 0; wave < 4; ++wave) {
      REQUIRE(s.select_box(0.0, 0.0, 96.0, 96.0).value() > 0);
      REQUIRE(s.issue_order(RtsTdOrderKind::AttackMove,
                            goals[wave][0], goals[wave][1])
                  .ok());
      if (wave == 2)
        REQUIRE(s.set_dynamic_obstacle(48, 48, true).ok());
      if (wave == 3)
        REQUIRE(s.set_dynamic_obstacle(48, 48, false).ok());
      int frames = 0;
      for (int f = 0; f < 2000; ++f) {
        const auto t0 = std::chrono::steady_clock::now();
        REQUIRE(s.frame().ok());
        const auto t1 = std::chrono::steady_clock::now();
        frame_ms.push_back(
            std::chrono::duration<double, std::milli>(t1 - t0)
                .count());
        const std::int64_t pending = s.path_stats().pending;
        queue_series.push_back(pending);
        REQUIRE(pending <= total);  // bounded by unit count
        max_pending = std::max(max_pending, pending);
        ++frames;
        if (pending == 0) break;
      }
      REQUIRE(s.path_stats().pending == 0);  // drains
      drain_frames.push_back(frames);
      ++drains;
      for (int f = 0; f < 10; ++f) REQUIRE(s.frame().ok());
      REQUIRE(s.path_stats().pending == 0);  // idle tail
    }
    const auto stats = s.path_stats();
    const double hit_rate =
        stats.cache_hits + stats.cache_misses == 0
            ? 0.0
            : static_cast<double>(stats.cache_hits) /
                  static_cast<double>(stats.cache_hits +
                                      stats.cache_misses);
    double sum = 0.0;
    for (double v : frame_ms) sum += v;
    std::printf(
        "STAB18 units=%lld waves=4 frames=%zu mean_ms=%.3f "
        "p50_ms=%.3f p95_ms=%.3f p99_ms=%.3f max_ms=%.3f "
        "drain_p50=%.0f drain_p95=%.0f drain_p99=%.0f "
        "max_pending=%lld queue_samples=%zu enqueued=%llu "
        "served=%llu hit_rate=%.3f cancelled=%llu stale=%llu "
        "expansions=%llu drains=%d\n",
        static_cast<long long>(total), frame_ms.size(),
        sum / static_cast<double>(frame_ms.size()),
        percentile18(frame_ms, 0.50), percentile18(frame_ms, 0.95),
        percentile18(frame_ms, 0.99),
        *std::max_element(frame_ms.begin(), frame_ms.end()),
        percentile18(drain_frames, 0.50),
        percentile18(drain_frames, 0.95),
        percentile18(drain_frames, 0.99),
        static_cast<long long>(max_pending), queue_series.size(),
        static_cast<unsigned long long>(stats.requests_enqueued),
        static_cast<unsigned long long>(stats.requests_served),
        hit_rate,
        static_cast<unsigned long long>(stats.cancelled),
        static_cast<unsigned long long>(stats.stale_discarded),
        static_cast<unsigned long long>(stats.expansions_total),
        drains);
    REQUIRE(drains == 4);
    REQUIRE(stats.requests_served > 0);
    REQUIRE(s.alive_count(true) > 0);
  }
}

TEST_CASE("b18 rts path overload recovery", "[framework][b18]") {
  // Tight budget builds a deep queue; restoring the
  // default budget mid-queue must recover (drain) with
  // pending bounded throughout.
  auto s = make_session(1000);
  RtsTdPathServiceConfig tight;
  tight.max_requests_per_frame = 8;
  REQUIRE(s.set_path_service_config(tight).ok());
  REQUIRE(s.select_box(0.0, 0.0, 96.0, 96.0).value() > 0);
  REQUIRE(s.issue_order(RtsTdOrderKind::AttackMove, 88.5, 48.5)
              .ok());
  std::int64_t max_pending = 0;
  for (int f = 0; f < 20; ++f) {
    REQUIRE(s.frame().ok());
    max_pending = std::max(max_pending, s.path_stats().pending);
    REQUIRE(s.path_stats().pending <= 1000);
  }
  const std::int64_t backlog = s.path_stats().pending;
  REQUIRE(backlog > 0);  // overload actually queued
  RtsTdPathServiceConfig normal;  // defaults 128/60000
  REQUIRE(s.set_path_service_config(normal).ok());
  int recovery_frames = 0;
  for (int f = 0; f < 2000 && s.path_stats().pending > 0; ++f) {
    REQUIRE(s.frame().ok());
    ++recovery_frames;
  }
  REQUIRE(s.path_stats().pending == 0);
  std::printf(
      "RECOVER18 units=1000 backlog=%lld max_pending=%lld "
      "recovery_frames=%d served=%llu\n",
      static_cast<long long>(backlog),
      static_cast<long long>(max_pending), recovery_frames,
      static_cast<unsigned long long>(
          s.path_stats().requests_served));
  // Recovery at default budget is far faster than the
  // tight-budget drain would have been (backlog/8 frames).
  REQUIRE(recovery_frames < backlog / 8);
}
