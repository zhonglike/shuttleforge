#include "weftforge/core/perf.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace wf {
namespace {

double percentile(const std::vector<double>& sorted, double p) {
  if (sorted.empty()) {
    return 0.0;
  }
  const double rank = std::ceil(p / 100.0 * static_cast<double>(sorted.size()));
  std::size_t index = rank < 1.0 ? 0 : static_cast<std::size_t>(rank) - 1;
  if (index >= sorted.size()) {
    index = sorted.size() - 1;
  }
  return sorted[index];
}

}  // namespace

void Histogram::record(double ns) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (total_count_ == 0 || ns < min_ns_) {
    min_ns_ = ns;
  }
  if (total_count_ == 0 || ns > max_ns_) {
    max_ns_ = ns;
  }
  total_count_ += 1;
  total_ns_ += ns;
  if (samples_.size() < kMaxStoredSamples) {
    samples_.push_back(ns);
  }
}

std::uint64_t Histogram::count() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return total_count_;
}

PerfSnapshot Histogram::snapshot(const std::string& name) const {
  std::lock_guard<std::mutex> lock(mutex_);
  PerfSnapshot out;
  out.name = name;
  out.count = total_count_;
  out.total_ns = total_ns_;
  out.min_ns = min_ns_;
  out.max_ns = max_ns_;
  out.mean_ns = total_count_ == 0 ? 0.0 : total_ns_ / static_cast<double>(total_count_);
  std::vector<double> sorted = samples_;
  std::sort(sorted.begin(), sorted.end());
  out.p50_ns = percentile(sorted, 50.0);
  out.p95_ns = percentile(sorted, 95.0);
  out.p99_ns = percentile(sorted, 99.0);
  return out;
}

void Histogram::reset() {
  std::lock_guard<std::mutex> lock(mutex_);
  samples_.clear();
  total_count_ = 0;
  total_ns_ = 0.0;
  min_ns_ = 0.0;
  max_ns_ = 0.0;
}

PerfRegistry& PerfRegistry::instance() {
  static PerfRegistry registry;
  return registry;
}

Histogram& PerfRegistry::histogram(const std::string& name) {
  std::lock_guard<std::mutex> lock(mutex_);
  return histograms_[name];
}

Counter& PerfRegistry::counter(const std::string& name) {
  std::lock_guard<std::mutex> lock(mutex_);
  return counters_[name];
}

std::vector<PerfSnapshot> PerfRegistry::snapshot_all() const {
  std::lock_guard<std::mutex> lock(mutex_);
  std::vector<PerfSnapshot> out;
  for (const auto& [name, histogram] : histograms_) {
    out.push_back(histogram.snapshot(name));
  }
  for (const auto& [name, counter] : counters_) {
    PerfSnapshot snap;
    snap.name = name;
    snap.counter_value = counter.value();
    out.push_back(snap);
  }
  return out;
}

std::string PerfRegistry::to_json() const {
  std::ostringstream out;
  out << "{\"metrics\":[";
  bool first = true;
  for (const auto& snap : snapshot_all()) {
    if (!first) {
      out << ",";
    }
    first = false;
    out << "{\"name\":\"" << snap.name << "\",\"count\":" << snap.count
        << ",\"total_ns\":" << snap.total_ns << ",\"mean_ns\":" << snap.mean_ns
        << ",\"p50_ns\":" << snap.p50_ns << ",\"p95_ns\":" << snap.p95_ns
        << ",\"p99_ns\":" << snap.p99_ns << ",\"min_ns\":" << snap.min_ns
        << ",\"max_ns\":" << snap.max_ns << ",\"counter\":" << snap.counter_value << "}";
  }
  out << "]}";
  return out.str();
}

void PerfRegistry::reset_all() {
  std::lock_guard<std::mutex> lock(mutex_);
  for (auto& [name, histogram] : histograms_) {
    (void)name;
    histogram.reset();
  }
  for (auto& [name, counter] : counters_) {
    (void)name;
    counter.reset();
  }
}

double measure_overhead_ns(int iterations) {
  Histogram scratch;
  const auto start = std::chrono::steady_clock::now();
  for (int i = 0; i < iterations; ++i) {
    ScopedTimer timer(scratch);
    timer.stop();
  }
  const double total =
      std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - start).count();
  return iterations > 0 ? total / static_cast<double>(iterations) : 0.0;
}

}  // namespace wf
