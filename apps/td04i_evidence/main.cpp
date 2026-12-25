// TD-04I full performance-gate evidence runner (WF-M6-022,
// M6 batch 7). Produces the evidence package for a
// default-enablement re-application: target-corpus P50/P95
// (serial vs controlled opt-in), full-load control,
// worst-input boundary, memory boundary, and the p3
// parallel_cook ordering-sensitivity diagnostic. Ratios are
// reported, not gated here; correctness (bit-identity, named
// outcomes) gates the exit code. The p3 gate test itself is
// unchanged (no gate relaxation, no statistics-caliber
// change); this runner's interleaved diagnostic is evidence
// only.
//
// Usage: weftforge_td04i_evidence [--samples N] [--quick]

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <thread>
#include <vector>

#if defined(__linux__)
#include <sys/resource.h>
#endif

#include "weftforge/core/job_system.h"
#include "weftforge/core/sha256.h"
#include "weftforge/physics/collision_shape.h"
#include "weftforge/physics/detail/convex_hull.h"
#include "weftforge/physics/shape_registry.h"

using namespace wf::physics;
using wf::Vec3;
namespace detail = wf::physics::detail;

namespace {

constexpr double kPi = 3.14159265358979323846;
int g_failures = 0;

void check(bool ok, const std::string& what) {
  std::printf("CHECK %s %s\n", ok ? "PASS" : "FAIL", what.c_str());
  if (!ok) ++g_failures;
}

double now_ms() {
  return std::chrono::duration<double, std::milli>(
             std::chrono::steady_clock::now().time_since_epoch())
      .count();
}

std::string loadavg_string() {
#if defined(__linux__)
  std::FILE* f = std::fopen("/proc/loadavg", "r");
  if (f == nullptr) return "n/a";
  char buffer[128] = {};
  const std::size_t read = std::fread(buffer, 1, sizeof(buffer) - 1, f);
  std::fclose(f);
  if (read == 0) return "n/a";
  return std::string(buffer, std::strcspn(buffer, "\n"));
#else
  return "n/a";
#endif
}

std::uint64_t peak_rss_bytes() {
#if defined(__linux__)
  struct rusage usage {};
  if (getrusage(RUSAGE_SELF, &usage) == 0) {
    return static_cast<std::uint64_t>(usage.ru_maxrss) * 1024ull;
  }
#endif
  return 0;
}

struct Lcg {
  std::uint64_t state;
  explicit Lcg(std::uint64_t seed) : state(seed) {}
  double next() {
    state = state * 6364136223846793005ull + 1442695040888963407ull;
    return static_cast<double>(state >> 11) * (1.0 / 9007199254740992.0);
  }
  double range(double lo, double hi) { return lo + (hi - lo) * next(); }
};

std::vector<Vec3> fibonacci_sphere(std::size_t n, double radius) {
  std::vector<Vec3> points;
  points.reserve(n);
  const double golden = kPi * (3.0 - std::sqrt(5.0));
  for (std::size_t i = 0; i < n; ++i) {
    const double y = 1.0 - (static_cast<double>(i) + 0.5) * 2.0 / static_cast<double>(n);
    const double r = std::sqrt(std::max(0.0, 1.0 - y * y));
    const double theta = golden * static_cast<double>(i);
    points.push_back(Vec3{static_cast<float>(radius * r * std::cos(theta)),
                          static_cast<float>(radius * y),
                          static_cast<float>(radius * r * std::sin(theta))});
  }
  return points;
}

std::vector<Vec3> interior_large() {
  std::vector<Vec3> points = fibonacci_sphere(1000, 2.0);
  Lcg lcg(7);
  for (int i = 0; i < 4000; ++i) {
    points.push_back(Vec3{static_cast<float>(lcg.range(-1.0, 1.0)),
                          static_cast<float>(lcg.range(-1.0, 1.0)),
                          static_cast<float>(lcg.range(-1.0, 1.0))});
  }
  return points;
}

std::vector<Vec3> coplanar_cube(std::size_t interior) {
  std::vector<Vec3> points;
  const float coords[] = {-1.0f, -0.5f, 0.0f, 0.5f, 1.0f};
  for (float a : coords) {
    for (float b : coords) {
      points.push_back(Vec3{a, b, -1.0f});
      points.push_back(Vec3{a, b, 1.0f});
      points.push_back(Vec3{a, -1.0f, b});
      points.push_back(Vec3{a, 1.0f, b});
      points.push_back(Vec3{-1.0f, a, b});
      points.push_back(Vec3{1.0f, a, b});
    }
  }
  Lcg lcg(42);
  for (std::size_t i = 0; i < interior; ++i) {
    points.push_back(Vec3{static_cast<float>(lcg.range(-0.9, 0.9)),
                          static_cast<float>(lcg.range(-0.9, 0.9)),
                          static_cast<float>(lcg.range(-0.9, 0.9))});
  }
  return points;
}

std::vector<Vec3> two_cluster(std::size_t per_cluster) {
  std::vector<Vec3> points = fibonacci_sphere(per_cluster, 1.0);
  std::vector<Vec3> second = fibonacci_sphere(per_cluster, 0.7);
  for (Vec3& p : second) {
    p.x += 3.0f;
    p.y += 1.0f;
    points.push_back(p);
  }
  return points;
}

std::vector<Vec3> duplicates_collinear() {
  std::vector<Vec3> points;
  Lcg lcg(99);
  for (int i = 0; i < 600; ++i) {
    points.push_back(Vec3{static_cast<float>(lcg.range(-1.0, 1.0)),
                          static_cast<float>(lcg.range(-1.0, 1.0)),
                          static_cast<float>(lcg.range(-1.0, 1.0))});
  }
  for (int i = 0; i < 50; ++i) points.push_back(points[static_cast<std::size_t>(i)]);
  for (int i = 0; i < 40; ++i) {
    const float t = -1.0f + 0.05f * static_cast<float>(i);
    points.push_back(Vec3{t, t * 0.5f, -t * 0.25f});
  }
  return points;
}

std::string cooked_hash(const CookedShape& shape) {
  wf::Sha256Hasher hasher;
  for (const Vec3& v : shape.hull_vertices) {
    hasher.update(&v.x, sizeof(float));
    hasher.update(&v.y, sizeof(float));
    hasher.update(&v.z, sizeof(float));
  }
  for (const HullFace& face : shape.hull_faces) {
    for (std::uint32_t idx : face.vertices) hasher.update(&idx, sizeof(idx));
    hasher.update(&face.normal.x, sizeof(float));
    hasher.update(&face.normal.y, sizeof(float));
    hasher.update(&face.normal.z, sizeof(float));
    hasher.update(&face.offset, sizeof(float));
  }
  hasher.update(&shape.mass.volume, sizeof(float));
  hasher.update(&shape.mass.center_of_mass.x, sizeof(float));
  hasher.update(&shape.mass.center_of_mass.y, sizeof(float));
  hasher.update(&shape.mass.center_of_mass.z, sizeof(float));
  for (float v : shape.mass.inertia) hasher.update(&v, sizeof(float));
  return hasher.finish().hex();
}

double percentile(std::vector<double> values, double q) {
  if (values.empty()) return 0.0;
  std::sort(values.begin(), values.end());
  const double rank = q * static_cast<double>(values.size() - 1);
  const std::size_t lo = static_cast<std::size_t>(std::floor(rank));
  const std::size_t hi = static_cast<std::size_t>(std::ceil(rank));
  if (lo == hi) return values[lo];
  return values[lo] + (values[hi] - values[lo]) * (rank - static_cast<double>(lo));
}

struct CorpusResult {
  std::string name;
  std::size_t points = 0;
  double serial_p50 = 0, serial_p95 = 0, serial_min = 0;
  double optin_p50 = 0, optin_p95 = 0, optin_min = 0;
  bool bit_identical = true;
  bool parallel_used_any = false;
  bool policy_permitted_any = false;
  std::uint64_t peak_formula_bytes = 0;
  std::uint64_t capacity_bytes = 0;
};

ShapeDesc hull_desc(std::vector<Vec3> points) {
  ShapeDesc desc;
  desc.kind = ShapeKind::ConvexHull;
  desc.points = std::move(points);
  return desc;
}

CorpusResult measure_corpus(const std::string& name, const std::vector<Vec3>& points,
                            int samples, wf::JobSystem& jobs) {
  CorpusResult result;
  result.name = name;
  result.points = points.size();
  ShapeDesc desc = hull_desc(points);

  std::vector<double> serial_times;
  std::string reference_hash;
  for (int i = 0; i < samples; ++i) {
    const double start = now_ms();
    auto cooked = cook_shape(desc);
    serial_times.push_back(now_ms() - start);
    if (!cooked.ok()) {
      check(false, name + " serial cook failed: " + cooked.error().message);
      return result;
    }
    const std::string hash = cooked_hash(*cooked.value());
    if (reference_hash.empty()) reference_hash = hash;
    if (hash != reference_hash) result.bit_identical = false;
  }

  std::vector<double> optin_times;
  std::uint32_t fallback_reason_last = 0;
  for (int i = 0; i < samples; ++i) {
    ShapeRegistryConfig config;
    config.job_system = &jobs;
    config.hull_internal_parallel = true;  // controlled opt-in
    ShapeRegistry registry(config);
    const double start = now_ms();
    auto handle = registry.request_shape(desc);
    if (!handle.ok()) {
      check(false, name + " opt-in request failed");
      return result;
    }
    auto ready = registry.wait_ready(handle.value(), 120.0);
    optin_times.push_back(now_ms() - start);
    if (!ready.ok() || ready.value() != ShapeState::Ready) {
      check(false, name + " opt-in cook not ready");
      return result;
    }
    auto cooked = registry.cooked_shape(handle.value());
    if (!cooked.ok() || cooked_hash(*cooked.value()) != reference_hash) {
      result.bit_identical = false;
    }
    const detail::HullCookStats stats = registry.last_hull_cook_stats();
    result.parallel_used_any = result.parallel_used_any || stats.parallel_used;
    result.policy_permitted_any = result.policy_permitted_any || stats.policy_permitted;
    fallback_reason_last = static_cast<std::uint32_t>(stats.fallback_reason);
    const std::uint64_t formula = stats.peak_input_bytes + stats.peak_output_bytes +
                                  stats.peak_linear_bytes + stats.peak_constant_bytes;
    result.peak_formula_bytes = std::max(result.peak_formula_bytes, formula);
    result.capacity_bytes = std::max(result.capacity_bytes, stats.capacity_bytes);
  }

  result.serial_p50 = percentile(serial_times, 0.50);
  result.serial_p95 = percentile(serial_times, 0.95);
  result.serial_min = *std::min_element(serial_times.begin(), serial_times.end());
  result.optin_p50 = percentile(optin_times, 0.50);
  result.optin_p95 = percentile(optin_times, 0.95);
  result.optin_min = *std::min_element(optin_times.begin(), optin_times.end());
  std::printf(
      "EVIDENCE corpus=%s points=%zu serial_p50_ms=%.3f serial_p95_ms=%.3f "
      "serial_min_ms=%.3f optin_p50_ms=%.3f optin_p95_ms=%.3f optin_min_ms=%.3f "
      "ratio_p50=%.3f ratio_p95=%.3f parallel_used=%d policy_permitted=%d "
      "fallback_reason=%u "
      "peak_formula_bytes=%llu capacity_bytes=%llu bit_identical=%d loadavg=%s\n",
      name.c_str(), result.points, result.serial_p50, result.serial_p95, result.serial_min,
      result.optin_p50, result.optin_p95, result.optin_min,
      result.serial_p50 > 0 ? result.optin_p50 / result.serial_p50 : 0.0,
      result.serial_p95 > 0 ? result.optin_p95 / result.serial_p95 : 0.0,
      result.parallel_used_any ? 1 : 0, result.policy_permitted_any ? 1 : 0,
      fallback_reason_last,
      static_cast<unsigned long long>(result.peak_formula_bytes),
      static_cast<unsigned long long>(result.capacity_bytes), result.bit_identical ? 1 : 0,
      loadavg_string().c_str());
  check(result.bit_identical, name + " opt-in bit-identical to serial");
  return result;
}

// Warm-monitor measurement: one long-lived registry (the
// production shape), distinct input variants per cook so the
// content cache never short-circuits. The perf-gate monitor
// accumulates observations across cooks; steady-state cooks
// after a trip run serial-first (AUTO-FALLBACK bound).
void measure_warm_monitor(const std::string& name,
                          const std::function<std::vector<Vec3>(int)>& variant,
                          int samples, wf::JobSystem& jobs) {
  ShapeRegistryConfig config;
  config.job_system = &jobs;
  config.hull_internal_parallel = true;
  ShapeRegistry registry(config);
  std::vector<double> ratios;
  std::vector<double> optin_times;
  bool identical = true;
  for (int i = 0; i < samples; ++i) {
    ShapeDesc desc = hull_desc(variant(i));
    const double serial_start = now_ms();
    auto serial = cook_shape(desc);
    const double serial_ms = now_ms() - serial_start;
    if (!serial.ok()) {
      check(false, name + " warm serial reference failed");
      return;
    }
    const std::string reference_hash = cooked_hash(*serial.value());
    const double start = now_ms();
    auto handle = registry.request_shape(desc);
    if (!handle.ok()) {
      check(false, name + " warm request failed");
      return;
    }
    auto ready = registry.wait_ready(handle.value(), 120.0);
    const double optin_ms = now_ms() - start;
    if (!ready.ok() || ready.value() != ShapeState::Ready) {
      check(false, name + " warm cook not ready");
      return;
    }
    auto cooked = registry.cooked_shape(handle.value());
    if (!cooked.ok() || cooked_hash(*cooked.value()) != reference_hash) identical = false;
    const detail::HullCookStats stats = registry.last_hull_cook_stats();
    const auto snapshot = registry.hull_perf_gate_snapshot();
    ratios.push_back(serial_ms > 0 ? optin_ms / serial_ms : 0.0);
    optin_times.push_back(optin_ms);
    std::printf(
        "WARM corpus=%s cook=%d serial_ms=%.3f optin_ms=%.3f ratio=%.3f "
        "parallel_used=%d fallback_reason=%u gate_tripped=%d gate_observed=%llu "
        "gate_violations=%llu\n",
        name.c_str(), i, serial_ms, optin_ms, ratios.back(), stats.parallel_used ? 1 : 0,
        static_cast<std::uint32_t>(stats.fallback_reason), snapshot.tripped ? 1 : 0,
        static_cast<unsigned long long>(snapshot.observed_cooks),
        static_cast<unsigned long long>(snapshot.violations));
  }
  std::vector<double> steady_ratios;
  for (std::size_t i = 3; i < ratios.size(); ++i) steady_ratios.push_back(ratios[i]);
  std::printf(
      "WARM_SUMMARY corpus=%s first_ratio=%.3f steady_p50_ratio=%.3f steady_p95_ratio=%.3f "
      "steady_max_ratio=%.3f bit_identical=%d loadavg=%s\n",
      name.c_str(), ratios.empty() ? 0.0 : ratios[0], percentile(steady_ratios, 0.50),
      percentile(steady_ratios, 0.95),
      steady_ratios.empty() ? 0.0 : *std::max_element(steady_ratios.begin(), steady_ratios.end()),
      identical ? 1 : 0, loadavg_string().c_str());
  check(identical, name + " warm-monitor bit-identical to serial");
}

// p3 diagnostic: 16x hull700 scheduling burst, sequential
// blocks (gate procedure replica) vs interleaved A/B.
void p3_diagnostic(wf::JobSystem& jobs) {
  std::vector<ShapeDesc> descs;
  for (int i = 0; i < 16; ++i) {
    descs.push_back(hull_desc(fibonacci_sphere(700, 0.9 + 0.01 * i)));
  }
  auto serial_burst = [&]() {
    const double start = now_ms();
    for (const auto& desc : descs) {
      auto cooked = cook_shape(desc);
      if (!cooked.ok()) check(false, "p3-diag serial cook failed");
    }
    return now_ms() - start;
  };
  auto parallel_burst = [&]() {
    ShapeRegistryConfig config;
    config.job_system = &jobs;
    ShapeRegistry registry(config);
    const double start = now_ms();
    std::vector<ShapeHandle> handles;
    for (const auto& desc : descs) {
      auto handle = registry.request_shape(desc);
      if (handle.ok()) handles.push_back(handle.value());
    }
    for (auto handle : handles) {
      auto ready = registry.wait_ready(handle, 120.0);
      if (!ready.ok() || ready.value() != ShapeState::Ready) {
        check(false, "p3-diag parallel cook not ready");
      }
    }
    return now_ms() - start;
  };

  // Sequential blocks, min-of-3 (replica of the gate
  // procedure's measurement shape, registry-burst level).
  for (int round = 0; round < 3; ++round) {
    double serial_min = 1e18;
    double parallel_min = 1e18;
    for (int rep = 0; rep < 3; ++rep) serial_min = std::min(serial_min, serial_burst());
    for (int rep = 0; rep < 3; ++rep) parallel_min = std::min(parallel_min, parallel_burst());
    std::printf(
        "P3DIAG sequential round=%d serial_min_ms=%.3f parallel_min_ms=%.3f "
        "parallel_lt_serial=%d loadavg=%s\n",
        round, serial_min, parallel_min, parallel_min < serial_min ? 1 : 0,
        loadavg_string().c_str());
  }
  // Interleaved A/B: ordering sensitivity control.
  std::vector<double> serial_times;
  std::vector<double> parallel_times;
  for (int rep = 0; rep < 6; ++rep) {
    serial_times.push_back(serial_burst());
    parallel_times.push_back(parallel_burst());
    std::printf("P3DIAG interleaved rep=%d serial_ms=%.3f parallel_ms=%.3f loadavg=%s\n", rep,
                serial_times.back(), parallel_times.back(), loadavg_string().c_str());
  }
  const double serial_min = *std::min_element(serial_times.begin(), serial_times.end());
  const double parallel_min = *std::min_element(parallel_times.begin(), parallel_times.end());
  std::printf(
      "P3DIAG interleaved_summary serial_min_ms=%.3f parallel_min_ms=%.3f "
      "serial_p50_ms=%.3f parallel_p50_ms=%.3f\n",
      serial_min, parallel_min, percentile(serial_times, 0.50),
      percentile(parallel_times, 0.50));
}

}  // namespace

int main(int argc, char** argv) {
  int samples = 9;
  bool quick = false;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--samples" && i + 1 < argc) samples = std::stoi(argv[++i]);
    else if (arg == "--quick") quick = true;
  }
  if (quick) samples = 5;

  std::printf("TD04I_EVIDENCE start loadavg=%s peak_rss_bytes=%llu\n",
              loadavg_string().c_str(),
              static_cast<unsigned long long>(peak_rss_bytes()));

  wf::JobSystem jobs(4);
  jobs.start();

  // Target + guard-band + benefit + reject-class corpora.
  measure_corpus("sphere2000", fibonacci_sphere(2000, 1.0), samples, jobs);
  measure_corpus("sphere1500-guardband", fibonacci_sphere(1500, 1.0), samples, jobs);
  measure_corpus("sphere1600-guardband", fibonacci_sphere(1600, 1.0), samples, jobs);
  measure_corpus("interior-large", interior_large(), samples, jobs);
  measure_corpus("coplanar-cube", coplanar_cube(600), samples, jobs);
  measure_corpus("two-cluster", two_cluster(800), samples, jobs);

  // Warm-monitor (production-shaped) measurements for the
  // corpora where cold opt-in attempts fall back: the
  // AUTO-FALLBACK bound only exists once the monitor has
  // observed cooks, so cold-registry ratios alone would
  // misstate production behavior.
  measure_warm_monitor("sphere1500-guardband",
                       [](int i) { return fibonacci_sphere(1500, 1.0 + 0.001 * i); },
                       samples, jobs);
  measure_warm_monitor("sphere2000",
                       [](int i) { return fibonacci_sphere(2000, 1.0 + 0.001 * i); },
                       samples, jobs);
  measure_warm_monitor("two-cluster",
                       [](int i) { return two_cluster(800 + 10 * i); }, samples, jobs);

  // Degree-2 configuration row (parity class): low-level
  // cook with hull_degree=2 vs serial, sphere2000.
  {
    ShapeDesc desc = hull_desc(fibonacci_sphere(2000, 1.0));
    auto serial = cook_shape(desc);
    check(serial.ok(), "sphere2000-d2 serial reference");
    const std::string reference_hash = serial.ok() ? cooked_hash(*serial.value()) : "";
    std::vector<double> serial_times;
    std::vector<double> d2_times;
    bool identical = true;
    bool used = false;
    for (int i = 0; i < samples; ++i) {
      const double start = now_ms();
      auto cooked = cook_shape(desc);
      serial_times.push_back(now_ms() - start);
      if (!cooked.ok() || cooked_hash(*cooked.value()) != reference_hash) identical = false;
    }
    for (int i = 0; i < samples; ++i) {
      ShapeCookOptions options;
      options.hull_internal_parallel = true;
      options.job_system = &jobs;
      options.hull_degree = 2;
      detail::HullCookStats stats;
      options.hull_stats = &stats;
      const double start = now_ms();
      auto cooked = cook_shape(desc, nullptr, options);
      d2_times.push_back(now_ms() - start);
      if (!cooked.ok() || cooked_hash(*cooked.value()) != reference_hash) identical = false;
      used = used || stats.parallel_used;
    }
    std::printf(
        "EVIDENCE corpus=sphere2000-d2 points=2000 serial_p50_ms=%.3f serial_p95_ms=%.3f "
        "d2_p50_ms=%.3f d2_p95_ms=%.3f ratio_p50=%.3f parallel_used=%d bit_identical=%d "
        "loadavg=%s\n",
        percentile(serial_times, 0.50), percentile(serial_times, 0.95),
        percentile(d2_times, 0.50), percentile(d2_times, 0.95),
        percentile(d2_times, 0.50) / percentile(serial_times, 0.50), used ? 1 : 0,
        identical ? 1 : 0, loadavg_string().c_str());
    check(identical, "sphere2000-d2 bit-identical to serial");
  }

  // Worst-input boundary.
  {
    const std::uint64_t rss_before = peak_rss_bytes();
    measure_corpus("sphere8000-worst", fibonacci_sphere(8000, 1.0), quick ? 3 : 5, jobs);
    measure_corpus("duplicates-collinear", duplicates_collinear(), samples, jobs);
    const std::uint64_t rss_after = peak_rss_bytes();
    std::printf("MEMORY worst_input_rss_before=%llu worst_input_rss_after=%llu delta=%llu\n",
                static_cast<unsigned long long>(rss_before),
                static_cast<unsigned long long>(rss_after),
                static_cast<unsigned long long>(rss_after - rss_before));
    // Cap boundary: kMaxHullInputPoints+1 must be a named
    // InvalidArgument, never a crash or silent truncation.
    ShapeDesc over = hull_desc(fibonacci_sphere(kMaxHullInputPoints + 1, 1.0));
    auto over_result = cook_shape(over);
    check(!over_result.ok() && over_result.error().code == wf::ErrorCode::InvalidArgument,
          "over-cap hull input named InvalidArgument");
    std::printf("BOUNDARY over_cap_error=%s\n",
                over_result ? "none" : over_result.error().message.c_str());
  }

  // Full-load control: busy threads saturate the VM; the
  // opt-in path must stay bounded (perf-gate AUTO-FALLBACK
  // disposition) and bit-identical.
  {
    std::atomic<bool> stop{false};
    std::vector<std::thread> burners;
    const unsigned burn_count = std::max(2u, std::thread::hardware_concurrency());
    for (unsigned i = 0; i < burn_count; ++i) {
      burners.emplace_back([&stop]() {
        volatile double sink = 0.0;
        while (!stop.load(std::memory_order_relaxed)) {
          for (int k = 0; k < 10000; ++k) sink += std::sqrt(static_cast<double>(k) + sink);
        }
        (void)sink;
      });
    }
    std::printf("FULLLOAD burners=%u loadavg=%s\n", burn_count, loadavg_string().c_str());
    CorpusResult loaded = measure_corpus("sphere2000-fullload", fibonacci_sphere(2000, 1.0),
                                         quick ? 3 : 5, jobs);
    CorpusResult loaded_guard = measure_corpus(
        "sphere1500-fullload", fibonacci_sphere(1500, 1.0), quick ? 3 : 5, jobs);
    stop.store(true);
    for (auto& thread : burners) thread.join();
    std::printf(
        "FULLLOAD_SUMMARY sphere2000 ratio_p50=%.3f ratio_p95=%.3f guardband ratio_p50=%.3f "
        "ratio_p95=%.3f (bounded = opt-in p95 within 1.3x serial p95 under saturation)\n",
        loaded.serial_p50 > 0 ? loaded.optin_p50 / loaded.serial_p50 : 0.0,
        loaded.serial_p95 > 0 ? loaded.optin_p95 / loaded.serial_p95 : 0.0,
        loaded_guard.serial_p50 > 0 ? loaded_guard.optin_p50 / loaded_guard.serial_p50 : 0.0,
        loaded_guard.serial_p95 > 0 ? loaded_guard.optin_p95 / loaded_guard.serial_p95 : 0.0);
  }

  p3_diagnostic(jobs);
  jobs.stop();

  std::printf("TD04I_EVIDENCE done failures=%d peak_rss_bytes=%llu loadavg=%s\n", g_failures,
              static_cast<unsigned long long>(peak_rss_bytes()), loadavg_string().c_str());
  return g_failures == 0 ? 0 : 1;
}
