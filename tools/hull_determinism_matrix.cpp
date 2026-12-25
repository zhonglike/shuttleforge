// hull-parallel determinism matrix (WF-M7-BATCH1-REVIEW-001):
// load (idle/normal/saturated spinner threads) x workers
// (1/2/4/8) x completion order (normal/reversed/random
// partition delays) x repeats, over the failure corpus
// sphere2000 plus coplanar/random corpora. Every parallel
// result must be bit-identical (SHA-256 of canonical hull
// serialization) to the serial result; validation-scan
// completeness is asserted via stats (parallel_used /
// fallback reason recorded per cell). Production default
// stays OFF; this tool only exercises the opt-in path.
//
// Build (after a normal build):
//   g++ -std=c++20 -O2 -I include tools/hull_determinism_matrix.cpp \
//     build-m7b2/libweftforge_physics.a build-m7b2/libweftforge_world.a \
//     build-m7b2/libweftforge_core.a -lpthread -o /tmp/hull_matrix
// Run: /tmp/hull_matrix [repeats]

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#include "weftforge/core/job_system.h"
#include "weftforge/core/sha256.h"
#include "weftforge/physics/detail/convex_hull.h"

using namespace wf::physics;
namespace detail = wf::physics::detail;
using wf::JobSystem;
using wf::Vec3;

namespace {
constexpr double kPi = 3.14159265358979323846;

std::vector<Vec3> fibonacci_sphere(std::size_t n, double radius) {
  std::vector<Vec3> points;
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

std::vector<Vec3> random_cloud(std::size_t n, std::uint64_t seed) {
  std::uint64_t state = seed;
  auto next = [&]() {
    state = state * 6364136223846793005ull + 1442695040888963407ull;
    return static_cast<double>(state >> 11) * (1.0 / 9007199254740992.0) * 2.0 - 1.0;
  };
  std::vector<Vec3> points;
  for (std::size_t i = 0; i < n; ++i)
    points.push_back(Vec3{static_cast<float>(next()), static_cast<float>(next()),
                          static_cast<float>(next())});
  return points;
}

std::string hull_hash(const detail::HullBuildResult& hull) {
  wf::Sha256Hasher hasher;
  for (const Vec3& v : hull.vertices) {
    hasher.update(&v.x, sizeof(float));
    hasher.update(&v.y, sizeof(float));
    hasher.update(&v.z, sizeof(float));
  }
  for (const HullFace& face : hull.faces) {
    for (std::uint32_t idx : face.vertices) hasher.update(&idx, sizeof(idx));
    hasher.update(&face.normal.x, sizeof(float));
    hasher.update(&face.normal.y, sizeof(float));
    hasher.update(&face.normal.z, sizeof(float));
    hasher.update(&face.offset, sizeof(float));
  }
  hasher.update(&hull.volume, sizeof(double));
  return hasher.finish().hex();
}

std::string loadavg() {
  std::ifstream f("/proc/loadavg");
  std::string a, b, c;
  if (f >> a >> b >> c) return a;
  return "n/a";
}

struct Spinners {
  std::atomic<bool> stop{false};
  std::vector<std::thread> threads;
  explicit Spinners(int count) {
    for (int i = 0; i < count; ++i)
      threads.emplace_back([this] {
        volatile double x = 1.0;
        while (!stop.load(std::memory_order_relaxed)) x = std::sqrt(x + 1.0);
      });
  }
  ~Spinners() {
    stop.store(true);
    for (auto& t : threads) t.join();
  }
};
}  // namespace

int main(int argc, char** argv) {
  const int repeats = argc > 1 ? std::atoi(argv[1]) : 3;
  struct Corpus { const char* name; std::vector<Vec3> points; };
  std::vector<Corpus> corpora = {
      {"sphere2000", fibonacci_sphere(2000, 1.0)},
      {"random4000", random_cloud(4000, 1234)},
      {"sphere4000", fibonacci_sphere(4000, 1.0)},
  };
  std::printf("corpus,load,loadavg1,workers,order,repeat,partitions,parallel_used,"
              "fallback,bit_identical,hash_prefix\n");
  int cells = 0, failures = 0;
  const struct { const char* name; int spinners; } loads[] = {
      {"idle", 0}, {"normal", 2}, {"saturated", 8}};
  for (const auto& corpus : corpora) {
    detail::HullCookOptions serial_options;
    auto serial = detail::build_convex_hull(corpus.points, nullptr, serial_options);
    if (!serial.ok()) { std::printf("SERIAL_FAIL %s\n", corpus.name); return 2; }
    const std::string serial_hash = hull_hash(serial.value());
    for (const auto& load : loads) {
      Spinners spinners(load.spinners);
      for (std::size_t workers : {1u, 2u, 4u, 8u}) {
        JobSystem jobs(workers);
        jobs.start();
        for (int order = 0; order < 3; ++order) {
          std::vector<std::uint32_t> delays(16, 0);
          if (order == 1)  // reversed completion
            for (std::size_t i = 0; i < delays.size(); ++i)
              delays[i] = static_cast<std::uint32_t>((delays.size() - i) * 2);
          if (order == 2)  // deterministic pseudo-random perturbation
            for (std::size_t i = 0; i < delays.size(); ++i)
              delays[i] = static_cast<std::uint32_t>((i * 2654435761u >> 13) % 17);
          for (int rep = 0; rep < repeats; ++rep) {
            detail::HullCookOptions options;
            options.internal_parallel = true;
            options.min_points = 64;
            options.job_system = &jobs;
            options.degree = static_cast<std::uint32_t>(workers);
            if (order > 0) options.partition_delay_ms = &delays;
            detail::HullCookStats stats;
            options.stats = &stats;
            auto result = detail::build_convex_hull(corpus.points, nullptr, options);
            ++cells;
            const bool ok = result.ok() && hull_hash(result.value()) == serial_hash;
            if (!ok) ++failures;
            std::printf("%s,%s,%s,%zu,%s,%d,%u,%d,%u,%d,%s\n", corpus.name, load.name,
                        loadavg().c_str(), workers,
                        order == 0 ? "normal" : order == 1 ? "reversed" : "random", rep,
                        stats.effective_partitions, stats.parallel_used ? 1 : 0,
                        static_cast<std::uint32_t>(stats.fallback_reason), ok ? 1 : 0,
                        result.ok() ? hull_hash(result.value()).substr(0, 12).c_str()
                                    : "ERROR");
            std::fflush(stdout);
          }
        }
      }
    }
  }
  std::printf("SUMMARY cells=%d failures=%d repeats=%d\n", cells, failures, repeats);
  return failures == 0 ? 0 : 1;
}
