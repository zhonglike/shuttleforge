#include <algorithm>
#include <thread>
#include <vector>

#include "catch_amalgamated.hpp"
#include "weftforge/core/perf.h"

TEST_CASE("histogram percentiles are exact over stored samples", "[unit]") {
  wf::Histogram histogram;
  for (int i = 1; i <= 100; ++i) {
    histogram.record(static_cast<double>(i));
  }
  const auto snap = histogram.snapshot("test");
  REQUIRE(snap.count == 100);
  REQUIRE(snap.min_ns == Catch::Approx(1.0));
  REQUIRE(snap.max_ns == Catch::Approx(100.0));
  REQUIRE(snap.mean_ns == Catch::Approx(50.5));
  REQUIRE(snap.p50_ns == Catch::Approx(50.0));
  REQUIRE(snap.p95_ns == Catch::Approx(95.0));
  REQUIRE(snap.p99_ns == Catch::Approx(99.0));
  histogram.reset();
  REQUIRE(histogram.count() == 0);
}

TEST_CASE("counter adds and resets", "[unit]") {
  wf::Counter counter;
  counter.add();
  counter.add(41);
  REQUIRE(counter.value() == 42);
  counter.reset();
  REQUIRE(counter.value() == 0);
}

TEST_CASE("scoped timer records elapsed nanoseconds", "[unit]") {
  wf::Histogram histogram;
  {
    wf::ScopedTimer timer(histogram);
    volatile double sink = 0.0;
    for (int i = 0; i < 10000; ++i) {
      sink += i * 0.5;
    }
    (void)sink;
  }
  REQUIRE(histogram.count() == 1);
  const auto snap = histogram.snapshot("scoped");
  REQUIRE(snap.total_ns > 0.0);
}

TEST_CASE("perf registry exports structured json", "[unit]") {
  auto& registry = wf::PerfRegistry::instance();
  registry.reset_all();
  registry.histogram("unit.test_latency").record(123.0);
  registry.counter("unit.test_events").add(7);
  const std::string json = registry.to_json();
  REQUIRE(json.find("unit.test_latency") != std::string::npos);
  REQUIRE(json.find("unit.test_events") != std::string::npos);
  REQUIRE(json.find("\"count\":1") != std::string::npos);
  REQUIRE(json.find("\"counter\":7") != std::string::npos);
  const auto snapshots = registry.snapshot_all();
  REQUIRE(snapshots.size() >= 2);
}

TEST_CASE("scoped timer overhead is measurable and small", "[unit]") {
  // Median of 5 runs: single-run timing on a shared VM CPU is dominated by
  // scheduler noise (observed run-to-run variance > 10x), so the sanity
  // bound is applied to the median, which rejects spikes while still
  // catching a genuinely slow timer path.
  double runs[5];
  for (double& run : runs) {
    run = wf::measure_overhead_ns(5000);
  }
  std::sort(runs, runs + 5);
  const double median = runs[2];
  REQUIRE(median > 0.0);
  REQUIRE(median < 10000.0);  // sanity bound; exact value goes to evidence
}

TEST_CASE("histogram is thread safe under contention", "[stress]") {
  wf::Histogram histogram;
  std::vector<std::thread> threads;
  for (int t = 0; t < 4; ++t) {
    threads.emplace_back([&histogram]() {
      for (int i = 0; i < 5000; ++i) {
        histogram.record(10.0);
      }
    });
  }
  for (auto& thread : threads) {
    thread.join();
  }
  REQUIRE(histogram.count() == 20000);
  const auto snap = histogram.snapshot("stress");
  REQUIRE(snap.mean_ns == Catch::Approx(10.0));
}
