#pragma once

// WEFTFORGE core: performance counters (WF-M1-002).
//
// Unified measurement foundation for allocators, jobs and later systems:
// monotonic timers, atomic counters and latency histograms with exact
// percentiles over stored samples. All durations are nanoseconds (double).
// Statistics are thread-safe and exportable as structured JSON. Overhead is
// measurable via measure_overhead_ns(); numbers are never fabricated.

#include <atomic>
#include <chrono>
#include <cstdint>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace wf {

struct PerfSnapshot {
  std::string name;
  std::uint64_t count = 0;
  double total_ns = 0.0;
  double min_ns = 0.0;
  double max_ns = 0.0;
  double mean_ns = 0.0;
  double p50_ns = 0.0;
  double p95_ns = 0.0;
  double p99_ns = 0.0;
  std::uint64_t counter_value = 0;
};

class Histogram {
 public:
  void record(double ns);
  std::uint64_t count() const;
  PerfSnapshot snapshot(const std::string& name) const;
  void reset();

 private:
  mutable std::mutex mutex_;
  std::vector<double> samples_;
  std::uint64_t total_count_ = 0;
  double total_ns_ = 0.0;
  double min_ns_ = 0.0;
  double max_ns_ = 0.0;
  static constexpr std::size_t kMaxStoredSamples = 1u << 20;
};

class Counter {
 public:
  void add(std::uint64_t delta = 1) { value_.fetch_add(delta, std::memory_order_relaxed); }
  std::uint64_t value() const { return value_.load(std::memory_order_relaxed); }
  void reset() { value_.store(0, std::memory_order_relaxed); }

 private:
  std::atomic<std::uint64_t> value_{0};
};

class PerfRegistry {
 public:
  static PerfRegistry& instance();

  Histogram& histogram(const std::string& name);
  Counter& counter(const std::string& name);
  std::vector<PerfSnapshot> snapshot_all() const;
  std::string to_json() const;
  void reset_all();

 private:
  mutable std::mutex mutex_;
  std::map<std::string, Histogram> histograms_;
  std::map<std::string, Counter> counters_;
};

// RAII timer recording elapsed nanoseconds into a histogram on destruction
// (or earlier via stop()).
class ScopedTimer {
 public:
  explicit ScopedTimer(Histogram& histogram)
      : histogram_(histogram), start_(std::chrono::steady_clock::now()) {}
  ~ScopedTimer() { stop(); }

  ScopedTimer(const ScopedTimer&) = delete;
  ScopedTimer& operator=(const ScopedTimer&) = delete;

  double stop() {
    if (stopped_) {
      return elapsed_ns_;
    }
    stopped_ = true;
    elapsed_ns_ =
        std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - start_)
            .count();
    histogram_.record(elapsed_ns_);
    return elapsed_ns_;
  }

 private:
  Histogram& histogram_;
  std::chrono::steady_clock::time_point start_;
  bool stopped_ = false;
  double elapsed_ns_ = 0.0;
};

// Measures the average cost of an empty ScopedTimer scope, in nanoseconds.
double measure_overhead_ns(int iterations = 10000);

}  // namespace wf
