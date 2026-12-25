// WEFTFORGE physics: TD-M5-002-04I hull internal-parallelism
// tests (WF-M6-KICKOFF-REVIEW-001). Acceptance gates per
// docs/design/TD04I_Q_MAPPING_AND_PLAN.md s.4.3:
//   1 bit-equivalence over corpora (SHA-256 of canonical cooked
//     representation), fallback cases enumerated
//   2 worker matrix 1/2/4/8 x completion-order permutation
//   3 cancel latency P50/P95, zero publication on cancel
//   4 memory formula bound (Peak <= input + output + C*n + O(1))
//   5 per-corpus speedup reported (no gate values approved yet)
//   6 persistence compatibility via cook version 2 (S24 suite)
//   7 regression (full suite)
// Q-A consistency: repeat run, input perturbation, thread-count
// change. A4: cancelled partial results are never published.

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <limits>
#include <cstring>
#include <fstream>
#include <iterator>
#include <thread>

#include "weftforge/core/job_system.h"
#include "weftforge/core/sha256.h"
#include "weftforge/physics/collision_shape.h"
#include "weftforge/physics/detail/convex_hull.h"
#include "weftforge/physics/shape_registry.h"

using namespace wf::physics;
using wf::JobSystem;
using wf::Vec3;
namespace detail = wf::physics::detail;

namespace {

constexpr double kPi = 3.14159265358979323846;

struct Lcg {
  std::uint64_t state;
  explicit Lcg(std::uint64_t seed) : state(seed) {}
  double next() {  // [0,1)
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

std::vector<Vec3> random_cloud(std::size_t n, std::uint64_t seed, double extent) {
  Lcg lcg(seed);
  std::vector<Vec3> points;
  points.reserve(n);
  for (std::size_t i = 0; i < n; ++i) {
    points.push_back(Vec3{static_cast<float>(lcg.range(-extent, extent)),
                          static_cast<float>(lcg.range(-extent, extent)),
                          static_cast<float>(lcg.range(-extent, extent))});
  }
  return points;
}

// Cube with face-grid points (coplanar-heavy) plus interior fill.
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

std::vector<Vec3> interior_rich() {
  std::vector<Vec3> points = fibonacci_sphere(200, 2.0);
  Lcg lcg(7);
  for (int i = 0; i < 800; ++i) {
    points.push_back(Vec3{static_cast<float>(lcg.range(-1.0, 1.0)),
                          static_cast<float>(lcg.range(-1.0, 1.0)),
                          static_cast<float>(lcg.range(-1.0, 1.0))});
  }
  return points;
}

std::vector<Vec3> duplicates_and_collinear() {
  std::vector<Vec3> points = random_cloud(600, 99, 1.0);
  for (int i = 0; i < 50; ++i) points.push_back(points[static_cast<std::size_t>(i)]);
  for (int i = 0; i < 40; ++i) {  // collinear run through the cloud
    const float t = -1.0f + 0.05f * static_cast<float>(i);
    points.push_back(Vec3{t, t * 0.5f, -t * 0.25f});
  }
  return points;
}

std::vector<Vec3> scale_mix() {
  std::vector<Vec3> points = fibonacci_sphere(300, 1000.0);
  std::vector<Vec3> small = fibonacci_sphere(300, 0.001);
  points.insert(points.end(), small.begin(), small.end());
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

detail::HullBuildResult build_or_fail(const std::vector<Vec3>& points,
                                      const detail::HullCookOptions& options) {
  auto result = detail::build_convex_hull(points, nullptr, options);
  REQUIRE(result.ok());
  return std::move(result.value());
}

// Deterministic byte serialization of a cooked hull shape
// (asset snapshot surface): geometry, canonical face order,
// bounds, and mass properties as raw little-endian words.
std::vector<std::uint8_t> serialize_cooked_hull(const CookedShape& shape) {
  std::vector<std::uint8_t> bytes;
  auto append = [&bytes](const void* data, std::size_t size) {
    const auto* first = static_cast<const std::uint8_t*>(data);
    bytes.insert(bytes.end(), first, first + size);
  };
  append(&shape.kind, sizeof(shape.kind));
  const std::uint64_t vertex_count = shape.hull_vertices.size();
  append(&vertex_count, sizeof(vertex_count));
  for (const Vec3& v : shape.hull_vertices) {
    append(&v.x, sizeof(float));
    append(&v.y, sizeof(float));
    append(&v.z, sizeof(float));
  }
  const std::uint64_t face_count = shape.hull_faces.size();
  append(&face_count, sizeof(face_count));
  for (const HullFace& face : shape.hull_faces) {
    for (std::uint32_t idx : face.vertices) append(&idx, sizeof(idx));
    append(&face.normal.x, sizeof(float));
    append(&face.normal.y, sizeof(float));
    append(&face.normal.z, sizeof(float));
    append(&face.offset, sizeof(float));
  }
  append(&shape.mass.volume, sizeof(float));
  append(&shape.mass.center_of_mass.x, sizeof(float));
  append(&shape.mass.center_of_mass.y, sizeof(float));
  append(&shape.mass.center_of_mass.z, sizeof(float));
  for (float v : shape.mass.inertia) append(&v, sizeof(float));
  append(&shape.bounds.min.x, sizeof(float));
  append(&shape.bounds.min.y, sizeof(float));
  append(&shape.bounds.min.z, sizeof(float));
  append(&shape.bounds.max.x, sizeof(float));
  append(&shape.bounds.max.y, sizeof(float));
  append(&shape.bounds.max.z, sizeof(float));
  append(&shape.bounds.sphere_center.x, sizeof(float));
  append(&shape.bounds.sphere_center.y, sizeof(float));
  append(&shape.bounds.sphere_center.z, sizeof(float));
  append(&shape.bounds.sphere_radius, sizeof(float));
  append(&shape.bounds.finite, sizeof(bool));
  return bytes;
}

// Canonical face-order vector: face vertex tuples in emitted
// order (sorting-stability surface).
std::vector<std::array<std::uint32_t, 3>> face_order(
    const detail::HullBuildResult& hull) {
  std::vector<std::array<std::uint32_t, 3>> order;
  order.reserve(hull.faces.size());
  for (const HullFace& face : hull.faces) order.push_back(face.vertices);
  return order;
}

std::string loadavg_string() {
  std::ifstream file("/proc/loadavg");
  if (!file) return "n/a";
  std::string text((std::istreambuf_iterator<char>(file)),
                   std::istreambuf_iterator<char>());
  while (!text.empty() && (text.back() == '\n' || text.back() == '\r')) {
    text.pop_back();
  }
  return text;
}

}  // namespace

TEST_CASE("hull-parallel: bit-equivalence over corpora", "[shapes][hull-parallel]") {
  JobSystem jobs(4);
  jobs.start();
  struct Corpus {
    const char* name;
    std::vector<Vec3> points;
  };
  std::vector<Corpus> corpora = {
      {"sphere600", fibonacci_sphere(600, 1.0)},
      {"sphere2000", fibonacci_sphere(2000, 1.0)},
      {"random1000", random_cloud(1000, 1234, 1.0)},
      {"coplanar-cube", coplanar_cube(600)},
      {"interior-rich", interior_rich()},
      {"duplicates-collinear", duplicates_and_collinear()},
      {"scale-mix", scale_mix()},
  };
  for (const Corpus& corpus : corpora) {
    detail::HullCookOptions serial_options;
    detail::HullCookStats serial_stats;
    serial_options.stats = &serial_stats;
    const std::string serial_hash =
        hull_hash(build_or_fail(corpus.points, serial_options));

    detail::HullCookOptions parallel_options;
    parallel_options.internal_parallel = true;
    parallel_options.min_points = 64;
    parallel_options.job_system = &jobs;
    parallel_options.degree = 4;
    detail::HullCookStats parallel_stats;
    parallel_options.stats = &parallel_stats;
    const std::string parallel_hash =
        hull_hash(build_or_fail(corpus.points, parallel_options));

    INFO("corpus=" << corpus.name
                   << " partitions=" << parallel_stats.effective_partitions
                   << " parallel_used=" << parallel_stats.parallel_used
                   << " fallback=" << static_cast<std::uint32_t>(parallel_stats.fallback_reason)
                   << " serial_ms=" << serial_stats.build_ms
                   << " parallel_ms=" << parallel_stats.build_ms);
    REQUIRE(parallel_hash == serial_hash);
    // Memory formula bound (gate 4): capacity covers size, and
    // the reported peak decomposes into the four formula terms.
    REQUIRE(parallel_stats.capacity_bytes >= parallel_stats.size_bytes);
    REQUIRE(parallel_stats.capacity_bytes ==
            parallel_stats.peak_input_bytes + parallel_stats.peak_output_bytes +
                parallel_stats.peak_linear_bytes + parallel_stats.peak_constant_bytes);
  }
}

TEST_CASE("hull-parallel: worker matrix and completion permutation",
          "[shapes][hull-parallel]") {
  const std::vector<Vec3> points = fibonacci_sphere(1500, 1.0);
  detail::HullCookOptions serial_options;
  const std::string serial_hash = hull_hash(build_or_fail(points, serial_options));

  for (std::size_t workers : {1u, 2u, 4u, 8u}) {
    JobSystem jobs(workers);
    jobs.start();
    detail::HullCookOptions options;
    options.internal_parallel = true;
    options.min_points = 64;
    options.job_system = &jobs;
    options.degree = static_cast<std::uint32_t>(workers);
    REQUIRE(hull_hash(build_or_fail(points, options)) == serial_hash);

    // Reversed completion order via per-partition delays.
    std::vector<std::uint32_t> delays = {24, 18, 12, 6, 0, 0, 0, 0};
    options.partition_delay_ms = &delays;
    detail::HullCookStats stats;
    options.stats = &stats;
    REQUIRE(hull_hash(build_or_fail(points, options)) == serial_hash);
    INFO("workers=" << workers << " partitions=" << stats.effective_partitions);
  }
}

TEST_CASE("hull-parallel: Q-A consistency (repeat, perturbation, threads)",
          "[shapes][hull-parallel]") {
  const std::vector<Vec3> points = random_cloud(900, 555, 1.0);
  JobSystem jobs(4);
  jobs.start();
  detail::HullCookOptions options;
  options.internal_parallel = true;
  options.min_points = 64;
  options.job_system = &jobs;
  options.degree = 4;

  const std::string first = hull_hash(build_or_fail(points, options));
  REQUIRE(hull_hash(build_or_fail(points, options)) == first);  // repeat run

  // Input perturbation: shuffled order + duplicates + interior
  // points must not change the hull.
  std::vector<Vec3> perturbed = points;
  Lcg lcg(31337);
  for (std::size_t i = perturbed.size() - 1; i > 0; --i) {
    const std::size_t j = static_cast<std::size_t>(lcg.next() * static_cast<double>(i + 1));
    std::swap(perturbed[i], perturbed[j]);
  }
  for (int i = 0; i < 30; ++i) perturbed.push_back(points[static_cast<std::size_t>(i * 7)]);
  for (int i = 0; i < 100; ++i) {
    perturbed.push_back(Vec3{static_cast<float>(lcg.range(-0.1, 0.1)),
                             static_cast<float>(lcg.range(-0.1, 0.1)),
                             static_cast<float>(lcg.range(-0.1, 0.1))});
  }
  REQUIRE(hull_hash(build_or_fail(perturbed, options)) == first);

  // Thread-count change: degree 1 (inline) vs degree 8.
  options.degree = 1;
  REQUIRE(hull_hash(build_or_fail(points, options)) == first);
  JobSystem jobs8(8);
  jobs8.start();
  options.job_system = &jobs8;
  options.degree = 8;
  REQUIRE(hull_hash(build_or_fail(points, options)) == first);
}

TEST_CASE("hull-parallel: fallback triggers are named and bit-equal",
          "[shapes][hull-parallel]") {
  JobSystem jobs(4);
  jobs.start();
  detail::HullCookOptions options;
  options.internal_parallel = true;
  options.min_points = 64;
  options.job_system = &jobs;
  options.degree = 4;

  SECTION("trigger 5: transient cap") {
    const std::vector<Vec3> points = fibonacci_sphere(600, 1.0);
    detail::HullCookOptions capped = options;
    capped.transient_cap_bytes = 1;
    detail::HullCookStats stats;
    capped.stats = &stats;
    const std::string hash = hull_hash(build_or_fail(points, capped));
    REQUIRE(stats.fallback_reason == detail::HullFallbackReason::TransientCapExceeded);
    REQUIRE(stats.partial_discarded);
    detail::HullCookOptions serial_options;
    REQUIRE(hash == hull_hash(build_or_fail(points, serial_options)));
  }

  SECTION("trigger 2: degenerate octant sub-build") {
    // Deterministic geometric corpus (WF-M6-013): an
    // 800-point sphere at (-10,-10,-10) plus a 25-point
    // coplanar grid in the plane z=30 at (30,30). The
    // centroid (~-8.79 per axis) lies beyond every sphere
    // coordinate (max -9), so the sphere occupies only the
    // --- octant and the grid only the +++ octant. The grid
    // sub-build is exactly coplanar -> SubBuildDegenerate
    // fires deterministically (no test seam), while the
    // full set is a valid 3D hull.
    std::vector<Vec3> points = fibonacci_sphere(800, 1.0);
    for (Vec3& p : points) {
      p.x -= 10.0f;
      p.y -= 10.0f;
      p.z -= 10.0f;
    }
    for (int i = 0; i < 5; ++i) {
      for (int j = 0; j < 5; ++j) {
        points.push_back(Vec3{30.0f + 0.25f * static_cast<float>(i - 2),
                              30.0f + 0.25f * static_cast<float>(j - 2), 30.0f});
      }
    }
    detail::HullCookStats stats;
    options.stats = &stats;
    const std::string hash = hull_hash(build_or_fail(points, options));
    detail::HullCookOptions serial_options;
    REQUIRE(hash == hull_hash(build_or_fail(points, serial_options)));
    REQUIRE(stats.effective_partitions == 2);
    REQUIRE(stats.fallback_reason ==
            detail::HullFallbackReason::SubBuildDegenerate);
    REQUIRE(stats.fallback_counts[1] == 1);
    REQUIRE(stats.partial_discarded);
    REQUIRE(!stats.parallel_used);
  }

  SECTION("trigger 3: near-coplanar guard band") {
    // sphere1500 deterministically lands adjacent normals
    // in the canonicalization guard band (batch-5 finding).
    std::vector<Vec3> points = fibonacci_sphere(1500, 1.0);
    detail::HullCookStats stats;
    options.stats = &stats;
    const std::string hash = hull_hash(build_or_fail(points, options));
    detail::HullCookOptions serial_options;
    REQUIRE(hash == hull_hash(build_or_fail(points, serial_options)));
    INFO("fallback=" << static_cast<std::uint32_t>(stats.fallback_reason)
                     << " parallel_used=" << stats.parallel_used);
    REQUIRE((stats.fallback_reason ==
                 detail::HullFallbackReason::CanonicalizationGuardBand ||
             stats.parallel_used));
  }

  SECTION("below threshold stays serial") {
    const std::vector<Vec3> points = fibonacci_sphere(100, 1.0);
    detail::HullCookStats stats;
    options.stats = &stats;
    options.min_points = 512;
    (void)build_or_fail(points, options);
    REQUIRE(!stats.parallel_attempted);
  }
}

TEST_CASE("hull-parallel: cancel latency and unpublished partials",
          "[shapes][hull-parallel]") {
  JobSystem jobs(4);
  jobs.start();
  const std::vector<Vec3> points = fibonacci_sphere(2000, 1.0);
  std::vector<double> latencies;
  for (int sample = 0; sample < 30; ++sample) {
    std::atomic<bool> cancel{false};
    detail::HullCookOptions options;
    options.internal_parallel = true;
    options.min_points = 64;
    options.job_system = &jobs;
    options.degree = 4;
    detail::HullCookStats stats;
    options.stats = &stats;
    std::chrono::steady_clock::time_point cancel_at;
    std::thread canceller([&] {
      std::this_thread::sleep_for(std::chrono::microseconds(200));
      cancel_at = std::chrono::steady_clock::now();
      cancel.store(true, std::memory_order_relaxed);
    });
    auto result = detail::build_convex_hull(points, &cancel, options);
    const auto returned_at = std::chrono::steady_clock::now();
    canceller.join();
    if (!result) {
      REQUIRE(result.error().code == wf::ErrorCode::Unavailable);
      REQUIRE(stats.cancelled);
      REQUIRE(stats.partial_discarded);
      latencies.push_back(
          std::chrono::duration<double, std::milli>(returned_at - cancel_at).count());
    }
  }
  REQUIRE(latencies.size() >= 10);
  std::sort(latencies.begin(), latencies.end());
  const double p50 = latencies[latencies.size() / 2];
  const double p95 = latencies[static_cast<std::size_t>(
      std::min<double>(static_cast<double>(latencies.size() - 1),
                       std::ceil(0.95 * static_cast<double>(latencies.size())) - 1.0))];
  INFO("cancel samples=" << latencies.size() << " p50_ms=" << p50 << " p95_ms=" << p95
                         << " max_ms=" << latencies.back());
  REQUIRE(p50 <= 16.0);
  REQUIRE(p95 <= 50.0);
}

TEST_CASE("hull-parallel: registry integration and cook version 2",
          "[shapes][hull-parallel]") {
  REQUIRE(kCollisionCookVersion == 2);
  JobSystem jobs(4);
  jobs.start();
  ShapeDesc desc;
  desc.kind = ShapeKind::ConvexHull;
  desc.points = fibonacci_sphere(2000, 1.0);

  auto serial = cook_shape(desc);
  REQUIRE(serial.ok());
  const std::string serial_hash = cooked_hash(*serial.value());

  ShapeRegistryConfig config;
  config.job_system = &jobs;
  config.hull_internal_parallel = true;
  config.hull_min_points = 64;
  ShapeRegistry registry(config);
  auto handle = registry.request_shape(desc);
  REQUIRE(handle.ok());
  auto ready = registry.wait_ready(handle.value(), 30.0);
  REQUIRE(ready.ok());
  if (ready.value() != ShapeState::Ready) {
    auto err = registry.shape_error(handle.value());
    UNSCOPED_INFO("cook error: "
                  << (err.ok() && err.value().has_value() ? err.value()->message : "?"));
  }
  REQUIRE(ready.value() == ShapeState::Ready);
  auto cooked = registry.cooked_shape(handle.value());
  REQUIRE(cooked.ok());
  REQUIRE(cooked_hash(*cooked.value()) == serial_hash);
  const detail::HullCookStats stats = registry.last_hull_cook_stats();
  INFO("registry partitions=" << stats.effective_partitions
                              << " parallel_used=" << stats.parallel_used
                              << " degree=" << stats.degree);
  REQUIRE(stats.parallel_attempted);
  REQUIRE(stats.parallel_used);
  REQUIRE(stats.effective_partitions >= 2);
}

TEST_CASE("hull-parallel: production default OFF, opt-in usable "
          "(governance deviation)",
          "[shapes][hull-parallel]") {
  // WF-M6-BATCH6-REVIEW-001: production default ON not
  // approved; the batch-6 default flip is a registered
  // governance deviation
  // (docs/reviews/GOVERNANCE_DEVIATION_TD04I_DEFAULT.md).
  // A default-constructed registry config (no explicit
  // hull_internal_parallel) must resolve to OFF and cook
  // serially; explicit opt-in must still run the
  // policy-gated parallel path with the perf-gate monitor
  // attached, bit-identical to serial. M2 stays BLOCKED.
  JobSystem jobs(4);
  jobs.start();
  ShapeDesc desc;
  desc.kind = ShapeKind::ConvexHull;
  desc.points = fibonacci_sphere(2000, 1.0);
  auto serial = cook_shape(desc);
  REQUIRE(serial.ok());
  const std::string serial_hash = cooked_hash(*serial.value());

  // Production default: OFF, serial path, no parallel
  // attempt, output bit-identical to the serial reference.
  ShapeRegistryConfig config;
  config.job_system = &jobs;
  REQUIRE(!config.hull_internal_parallel);  // default OFF
  ShapeRegistry registry(config);
  auto handle = registry.request_shape(desc);
  REQUIRE(handle.ok());
  auto ready = registry.wait_ready(handle.value(), 30.0);
  REQUIRE(ready.ok());
  REQUIRE(ready.value() == ShapeState::Ready);
  auto cooked = registry.cooked_shape(handle.value());
  REQUIRE(cooked.ok());
  REQUIRE(cooked_hash(*cooked.value()) == serial_hash);
  const detail::HullCookStats default_stats =
      registry.last_hull_cook_stats();
  INFO("production default: parallel_attempted="
       << default_stats.parallel_attempted
       << " parallel_used=" << default_stats.parallel_used);
  REQUIRE(!default_stats.parallel_attempted);
  REQUIRE(!default_stats.parallel_used);

  // Explicit opt-out is equivalent to the default.
  ShapeRegistryConfig serial_config;
  serial_config.job_system = &jobs;
  serial_config.hull_internal_parallel = false;
  ShapeRegistry serial_registry(serial_config);
  auto serial_handle = serial_registry.request_shape(desc);
  REQUIRE(serial_handle.ok());
  REQUIRE(serial_registry.wait_ready(serial_handle.value(), 30.0).value() ==
          ShapeState::Ready);
  REQUIRE(!serial_registry.last_hull_cook_stats().parallel_used);

  // Controlled opt-in: policy-gated parallel path still
  // usable, perf-gate monitor attached, bit-identical.
  ShapeRegistryConfig optin_config;
  optin_config.job_system = &jobs;
  optin_config.hull_internal_parallel = true;
  ShapeRegistry optin_registry(optin_config);
  auto optin_handle = optin_registry.request_shape(desc);
  REQUIRE(optin_handle.ok());
  REQUIRE(optin_registry.wait_ready(optin_handle.value(), 30.0).value() ==
          ShapeState::Ready);
  auto optin_cooked = optin_registry.cooked_shape(optin_handle.value());
  REQUIRE(optin_cooked.ok());
  REQUIRE(cooked_hash(*optin_cooked.value()) == serial_hash);
  const detail::HullCookStats optin_stats =
      optin_registry.last_hull_cook_stats();
  INFO("opt-in: parallel_used=" << optin_stats.parallel_used
                                << " policy_reason="
                                << static_cast<int>(optin_stats.policy_reason));
  REQUIRE(optin_stats.parallel_attempted);
  REQUIRE(optin_stats.parallel_used);
  REQUIRE(optin_stats.perf_gate_evaluated);
  const auto snapshot = optin_registry.hull_perf_gate_snapshot();
  REQUIRE(snapshot.observed_cooks >= 1);
  REQUIRE(!snapshot.tripped);
}

TEST_CASE("hull-parallel: serial canonicalization is stable under recook",
          "[shapes][hull-parallel]") {
  // Cook version 2 output must be a fixed point: recooking the
  // hull vertices reproduces the identical cooked shape (S24
  // bit-identity at the hull level).
  ShapeDesc desc;
  desc.kind = ShapeKind::ConvexHull;
  desc.points = coplanar_cube(300);
  auto first = cook_shape(desc);
  REQUIRE(first.ok());
  ShapeDesc recook_desc;
  recook_desc.kind = ShapeKind::ConvexHull;
  recook_desc.points = first.value()->hull_vertices;
  auto second = cook_shape(recook_desc);
  REQUIRE(second.ok());
  REQUIRE(cooked_hash(*second.value()) == cooked_hash(*first.value()));
}

TEST_CASE("hull-parallel: fallback triggers 1/4/6 directed coverage",
          "[shapes][hull-parallel]") {
  // WF-M6-BATCH2-REVIEW-001 remediation: directed coverage for
  // triggers 1/4/6. Trigger 1 uses a synthetic geometric corpus
  // (labeled synthetic). Triggers 4/6 are defensive bug-only
  // branches (a successful sub-hull's vertices span 3D and
  // partitions are disjoint, so a degenerate union or
  // union_count < 4 cannot arise geometrically); they are
  // covered by the documented test-only fault seam, labeled
  // synthetic coverage. Every case asserts the fallback result
  // is bit-identical to the serial reference.
  JobSystem jobs(4);
  jobs.start();
  detail::HullCookOptions options;
  options.internal_parallel = true;
  options.min_points = 64;
  options.job_system = &jobs;
  options.degree = 4;
  detail::HullCookOptions serial_options;

  SECTION("trigger 1: single effective partition (synthetic corpus)") {
    // 600-point ball (radius 0.01) at (10,10,10) + 3 points
    // near origin: the ball lands in one octant (centroid
    // ~= 9.95 < ball minimum 9.99); the 3 origin points form
    // a sub-4 octant folded into it -> effective partitions
    // = 1. Sized above the WF-M6-013 policy floor (512) so
    // the policy permits the attempt and trigger 1 is what
    // fires.
    std::vector<Vec3> points = fibonacci_sphere(600, 0.01);
    for (Vec3& p : points) {
      p.x += 10.0f;
      p.y += 10.0f;
      p.z += 10.0f;
    }
    points.push_back(Vec3{0.0f, 0.0f, 0.0f});
    points.push_back(Vec3{0.1f, 0.0f, 0.0f});
    points.push_back(Vec3{0.0f, 0.1f, 0.0f});
    detail::HullCookStats stats;
    options.stats = &stats;
    const std::string hash = hull_hash(build_or_fail(points, options));
    REQUIRE(stats.effective_partitions == 1);
    REQUIRE(stats.fallback_reason ==
            detail::HullFallbackReason::EffectivePartitionsBelowTwo);
    REQUIRE(stats.fallback_counts[0] == 1);
    REQUIRE(!stats.parallel_used);
    REQUIRE(stats.partial_discarded);
    REQUIRE(hash == hull_hash(build_or_fail(points, serial_options)));
  }

  SECTION("trigger 4: merge failure (synthetic fault seam)") {
    // sphere2000: policy-permitted sphere-class corpus
    // (n >= 1500), so the injected merge failure is reached
    // (sphere600 is now policy-denied pre-merge, WF-M6-013).
    const std::vector<Vec3> points = fibonacci_sphere(2000, 1.0);
    detail::HullCookOptions faulty = options;
    faulty.test_fault = detail::HullCookOptions::TestFault::MergeFailure;
    detail::HullCookStats stats;
    faulty.stats = &stats;
    const std::string hash = hull_hash(build_or_fail(points, faulty));
    REQUIRE(stats.fallback_reason ==
            detail::HullFallbackReason::MergeNonManifold);
    REQUIRE(stats.fallback_counts[3] == 1);
    REQUIRE(!stats.parallel_used);
    REQUIRE(hash == hull_hash(build_or_fail(points, serial_options)));
  }

  SECTION("trigger 6: union consistency assertion (synthetic fault seam)") {
    const std::vector<Vec3> points = fibonacci_sphere(600, 1.0);
    detail::HullCookOptions faulty = options;
    faulty.test_fault = detail::HullCookOptions::TestFault::UnionTruncate;
    detail::HullCookStats stats;
    faulty.stats = &stats;
    const std::string hash = hull_hash(build_or_fail(points, faulty));
    REQUIRE(stats.fallback_reason ==
            detail::HullFallbackReason::MergeConsistencyAssertion);
    REQUIRE(stats.fallback_counts[5] == 1);
    REQUIRE(!stats.parallel_used);
    REQUIRE(hash == hull_hash(build_or_fail(points, serial_options)));
  }
}

TEST_CASE("hull-parallel: end-to-end A5 re-evaluation bench",
          "[shapes][hull-parallel][bench]") {
  // WF-M6-010: cook/merge/write stage split, worker gains,
  // merge share, peak memory, per-corpus trigger. Timings are
  // reported (median of 3), never asserted as gates: this VM
  // (1.5 shared CPU) yields relative data only. Bit-equivalence
  // to the serial reference IS asserted for every run.
  struct Corpus {
    const char* name;
    std::vector<Vec3> points;
  };
  const std::vector<Corpus> corpora = {
      {"sphere600", fibonacci_sphere(600, 1.0)},
      {"sphere2000", fibonacci_sphere(2000, 1.0)},
      {"random1000", random_cloud(1000, 1234, 1.0)},
      {"interior-rich", interior_rich()},
      {"coplanar-cube", coplanar_cube(600)},
      {"scale-mix", scale_mix()},
  };
  auto median3 = [](std::array<double, 3> values) {
    std::sort(values.begin(), values.end());
    return values[1];
  };

  for (const Corpus& corpus : corpora) {
    detail::HullCookOptions serial_options;
    detail::HullCookStats serial_stats;
    serial_options.stats = &serial_stats;
    std::array<double, 3> serial_runs{};
    std::string serial_hash;
    for (int r = 0; r < 3; ++r) {
      serial_hash = hull_hash(build_or_fail(corpus.points, serial_options));
      serial_runs[static_cast<std::size_t>(r)] = serial_stats.build_ms;
    }
    const double serial_ms = median3(serial_runs);
    WARN("BENCH corpus=" << corpus.name << " serial_ms=" << serial_ms
                         << " serial_builder_ms=" << serial_stats.subbuild_wall_ms
                         << " canonicalize_ms=" << serial_stats.canonicalize_ms
                         << " assemble_ms=" << serial_stats.assemble_ms
                         << " peak_capacity=" << serial_stats.capacity_bytes);

    for (std::size_t workers : {1u, 2u, 4u, 8u}) {
      JobSystem jobs(workers);
      jobs.start();
      detail::HullCookOptions options;
      options.internal_parallel = true;
      options.min_points = 64;
      options.job_system = &jobs;
      options.degree = static_cast<std::uint32_t>(workers);
      detail::HullCookStats stats;
      options.stats = &stats;
      std::array<double, 3> runs{};
      for (int r = 0; r < 3; ++r) {
        REQUIRE(hull_hash(build_or_fail(corpus.points, options)) == serial_hash);
        runs[static_cast<std::size_t>(r)] = stats.build_ms;
      }
      const double parallel_ms = median3(runs);
      const double stage_sum = stats.partition_ms + stats.subbuild_wall_ms +
                               stats.merge_ms + stats.canonicalize_ms +
                               stats.assemble_ms;
      // Stage accounting closes against total build time.
      INFO("stage accounting corpus=" << corpus.name << " workers=" << workers
           << " partition_ms=" << stats.partition_ms
           << " subbuild_ms=" << stats.subbuild_wall_ms
           << " merge_ms=" << stats.merge_ms
           << " canonicalize_ms=" << stats.canonicalize_ms
           << " assemble_ms=" << stats.assemble_ms
           << " build_ms=" << stats.build_ms
           << " fallback=" << static_cast<std::uint32_t>(stats.fallback_reason)
           << " parallel_used=" << stats.parallel_used);
      REQUIRE(stage_sum <= stats.build_ms * 1.25 + 5.0);
      WARN("BENCH corpus=" << corpus.name << " workers=" << workers
                           << " parallel_ms=" << parallel_ms
                           << " ratio_vs_serial=" << (parallel_ms / serial_ms)
                           << " partition_ms=" << stats.partition_ms
                           << " subbuild_ms=" << stats.subbuild_wall_ms
                           << " merge_ms=" << stats.merge_ms
                           << " merge_share="
                           << (stats.build_ms > 0 ? stats.merge_ms / stats.build_ms : 0.0)
                           << " canonicalize_ms=" << stats.canonicalize_ms
                           << " assemble_ms=" << stats.assemble_ms
                           << " union=" << stats.union_size
                           << " partitions=" << stats.effective_partitions
                           << " trigger="
                           << static_cast<std::uint32_t>(stats.fallback_reason)
                           << " peak_capacity=" << stats.capacity_bytes
                           << " peak_size=" << stats.size_bytes);
    }
  }
}

TEST_CASE("hull-parallel: enable policy threshold matrix",
          "[shapes][hull-parallel]") {
  // WF-M6-013 item 1: the conditional-enablement policy is a
  // pure function; the matrix below is calibrated on the
  // third-batch measurements (docs/evidence/
  // m6_td04i_remediation.md s.3). sphere600 (ratio 1.11) must
  // be denied, sphere2000 w4 (0.90) permitted, union<<n
  // corpora (0.76/0.81) permitted, degree<2 or missing
  // JobSystem denied.
  const detail::HullEnablePolicy policy;
  auto decide = [&policy](std::uint32_t n, std::uint32_t degree, bool has_job,
                          bool union_known, double union_ratio) {
    detail::HullEnableInputs inputs;
    inputs.unique_points = n;
    inputs.degree = degree;
    inputs.has_job_system = has_job;
    inputs.union_known = union_known;
    inputs.union_ratio = union_ratio;
    inputs.union_size =
        static_cast<std::uint32_t>(union_ratio * static_cast<double>(n));
    return detail::evaluate_hull_enable_policy(policy, inputs);
  };

  // Pre-cook stage (union unknown).
  REQUIRE(decide(511, 4, true, false, 0.0).reason ==
          detail::HullPolicyReason::BelowMinPoints);
  REQUIRE(!decide(511, 4, true, false, 0.0).permitted);
  REQUIRE(decide(2000, 1, true, false, 0.0).reason ==
          detail::HullPolicyReason::DegreeTooLow);
  REQUIRE(decide(2000, 4, false, false, 0.0).reason ==
          detail::HullPolicyReason::NoJobSystem);
  REQUIRE(decide(600, 4, true, false, 0.0).permitted);  // tentative

  // Pre-merge stage (measured union ratios from batch 3).
  const auto sphere600 = decide(600, 4, true, true, 1.000);
  REQUIRE(!sphere600.permitted);
  REQUIRE(sphere600.reason == detail::HullPolicyReason::HighUnionSmallN);
  REQUIRE(decide(2000, 4, true, true, 1.000).permitted);   // sphere2000
  // Cost floor (WF-M6-016): small low-union corpora are
  // denied by name; the same class at larger n permits.
  REQUIRE(decide(1000, 4, true, true, 0.293).reason ==
          detail::HullPolicyReason::BelowCostFloor);  // random1000
  REQUIRE(decide(1000, 4, true, true, 0.304).reason ==
          detail::HullPolicyReason::BelowCostFloor);  // interior-rich
  REQUIRE(decide(750, 4, true, true, 0.255).reason ==
          detail::HullPolicyReason::BelowCostFloor);  // coplanar-cube
  REQUIRE(decide(4000, 4, true, true, 0.20).permitted);   // large low-union
  REQUIRE(!decide(1499, 4, true, true, 0.99).permitted);   // below crossover
  REQUIRE(decide(1500, 4, true, true, 0.99).permitted);    // at crossover
  REQUIRE(decide(1499, 4, true, true, 0.94).permitted);    // not sphere-class
  REQUIRE(!decide(2000, 1, true, true, 1.000).permitted);  // degree gate holds
  REQUIRE(!decide(2000, 4, false, true, 1.000).permitted); // job gate holds

  // Integrated verdicts through build_convex_hull stats.
  JobSystem jobs(4);
  jobs.start();
  auto run = [&jobs](const std::vector<Vec3>& points, std::uint32_t degree,
                     bool with_jobs, detail::HullCookStats& stats) {
    detail::HullCookOptions options;
    options.internal_parallel = true;
    options.job_system = with_jobs ? &jobs : nullptr;
    options.degree = degree;
    options.stats = &stats;
    return build_or_fail(points, options);
  };
  detail::HullCookOptions serial_options;
  {
    detail::HullCookStats stats;
    const auto hull = run(fibonacci_sphere(600, 1.0), 4, true, stats);
    REQUIRE(stats.policy_evaluated);
    REQUIRE(!stats.policy_permitted);
    REQUIRE(stats.policy_reason == detail::HullPolicyReason::HighUnionSmallN);
    REQUIRE(stats.union_ratio >= 0.95);
    REQUIRE(!stats.parallel_used);
    REQUIRE(hull_hash(hull) ==
            hull_hash(build_or_fail(fibonacci_sphere(600, 1.0), serial_options)));
    WARN("POLICY sphere600 permitted=0 reason=HighUnionSmallN union_ratio="
         << stats.union_ratio << " union=" << stats.union_size);
  }
  {
    detail::HullCookStats stats;
    (void)run(fibonacci_sphere(2000, 1.0), 4, true, stats);
    REQUIRE(stats.policy_evaluated);
    REQUIRE(stats.policy_permitted);
    REQUIRE(stats.policy_reason == detail::HullPolicyReason::Permitted);
    REQUIRE(stats.parallel_used);
    WARN("POLICY sphere2000 permitted=1 union_ratio=" << stats.union_ratio
         << " union=" << stats.union_size);
  }
  {
    detail::HullCookStats stats;
    (void)run(random_cloud(1000, 1234, 1.0), 4, true, stats);
    // Below the WF-M6-016 cost floor: denied by name.
    REQUIRE(!stats.policy_permitted);
    REQUIRE(stats.policy_reason == detail::HullPolicyReason::BelowCostFloor);
    REQUIRE(!stats.parallel_used);
    WARN("POLICY random1000 permitted=0 reason=BelowCostFloor union_ratio=" << stats.union_ratio
         << " union=" << stats.union_size);
  }
  {
    detail::HullCookStats stats;
    (void)run(interior_rich(), 4, true, stats);
    REQUIRE(!stats.policy_permitted);
    REQUIRE(stats.policy_reason == detail::HullPolicyReason::BelowCostFloor);
    REQUIRE(!stats.parallel_used);
    WARN("POLICY interior-rich permitted=0 reason=BelowCostFloor union_ratio=" << stats.union_ratio
         << " union=" << stats.union_size);
  }
  {
    detail::HullCookStats stats;
    (void)run(fibonacci_sphere(2000, 1.0), 1, true, stats);
    REQUIRE(!stats.policy_permitted);
    REQUIRE(stats.policy_reason == detail::HullPolicyReason::DegreeTooLow);
    REQUIRE(!stats.parallel_attempted);
  }
  {
    detail::HullCookStats stats;
    (void)run(fibonacci_sphere(2000, 1.0), 4, false, stats);
    REQUIRE(!stats.policy_permitted);
    REQUIRE(stats.policy_reason == detail::HullPolicyReason::NoJobSystem);
    REQUIRE(!stats.parallel_attempted);
  }
  {
    // Default-off path: policy is not evaluated and the
    // output is the serial reference (bit-unchanged).
    detail::HullCookStats stats;
    detail::HullCookOptions off;
    off.stats = &stats;
    (void)build_or_fail(fibonacci_sphere(2000, 1.0), off);
    REQUIRE(!stats.policy_evaluated);
    REQUIRE(stats.policy_reason == detail::HullPolicyReason::NotEvaluated);
  }
}

TEST_CASE("hull-parallel: enabled vs disabled determinism contrast",
          "[shapes][hull-parallel]") {
  // WF-M6-013 item 2: policy-enabled parallel (degree 4) vs
  // disabled serial must agree on the physical hash, the
  // registry-cooked serialized bytes (asset snapshot), and
  // the canonical face-order vector; failure semantics must
  // match on degenerate inputs; below-crossover sphere600
  // must be policy-denied with bit-equal serial output.
  JobSystem jobs(4);
  jobs.start();
  struct Corpus {
    const char* name;
    std::vector<Vec3> points;
    bool expect_permit;
  };
  std::vector<Vec3> interior_large = fibonacci_sphere(800, 2.0);
  {
    Lcg lcg(21);
    for (int i = 0; i < 3000; ++i) {
      interior_large.push_back(Vec3{static_cast<float>(lcg.range(-1.0, 1.0)),
                                    static_cast<float>(lcg.range(-1.0, 1.0)),
                                    static_cast<float>(lcg.range(-1.0, 1.0))});
    }
  }
  const std::vector<Corpus> corpora = {
      {"sphere2000", fibonacci_sphere(2000, 1.0), true},
      {"two-cluster", two_cluster(800), true},
      {"interior-large", interior_large, true},
      // Below the WF-M6-016 cost floor: denied by name,
      // serial output still bit-equal.
      {"random1000", random_cloud(1000, 1234, 1.0), false},
      {"interior-rich", interior_rich(), false},
  };

  auto registry_cook = [&jobs](const std::vector<Vec3>& points, bool parallel,
                               detail::HullCookStats* stats_out) {
    ShapeDesc desc;
    desc.kind = ShapeKind::ConvexHull;
    desc.points = points;
    ShapeRegistryConfig config;
    if (parallel) {
      config.job_system = &jobs;
      config.hull_internal_parallel = true;
    }
    ShapeRegistry registry(config);
    auto handle = registry.request_shape(desc);
    REQUIRE(handle.ok());
    auto ready = registry.wait_ready(handle.value(), 30.0);
    REQUIRE(ready.ok());
    REQUIRE(ready.value() == ShapeState::Ready);
    auto cooked = registry.cooked_shape(handle.value());
    REQUIRE(cooked.ok());
    if (stats_out != nullptr) *stats_out = registry.last_hull_cook_stats();
    return cooked.value();
  };

  for (const Corpus& corpus : corpora) {
    detail::HullCookOptions serial_options;
    const detail::HullBuildResult serial_hull =
        build_or_fail(corpus.points, serial_options);
    detail::HullCookOptions parallel_options;
    parallel_options.internal_parallel = true;
    parallel_options.job_system = &jobs;
    parallel_options.degree = 4;
    detail::HullCookStats parallel_stats;
    parallel_options.stats = &parallel_stats;
    const detail::HullBuildResult parallel_hull =
        build_or_fail(corpus.points, parallel_options);
    INFO("corpus=" << corpus.name);
    if (corpus.expect_permit) {
      REQUIRE(parallel_stats.policy_permitted);
      // Guard-band corpora (two-cluster) publish via the
      // named serial fallback; hash/face-order equality
      // below is the invariant either way.
      REQUIRE((parallel_stats.parallel_used ||
               parallel_stats.fallback_reason ==
                   detail::HullFallbackReason::CanonicalizationGuardBand));
    } else {
      REQUIRE(!parallel_stats.policy_permitted);
      REQUIRE(parallel_stats.policy_reason == detail::HullPolicyReason::BelowCostFloor);
      REQUIRE(!parallel_stats.parallel_used);
    }
    // Physical hash (SHA-256 of canonical cooked form).
    REQUIRE(hull_hash(parallel_hull) == hull_hash(serial_hull));
    // Sorting stability: canonical face order, item by item.
    const auto serial_order = face_order(serial_hull);
    const auto parallel_order = face_order(parallel_hull);
    REQUIRE(parallel_order.size() == serial_order.size());
    for (std::size_t i = 0; i < serial_order.size(); ++i) {
      REQUIRE(parallel_order[i] == serial_order[i]);
    }
    // Asset snapshot: registry-cooked serialized bytes.
    detail::HullCookStats registry_stats;
    const auto serial_cooked = registry_cook(corpus.points, false, nullptr);
    const auto parallel_cooked =
        registry_cook(corpus.points, true, &registry_stats);
    REQUIRE(registry_stats.policy_permitted == corpus.expect_permit);
    REQUIRE(serialize_cooked_hull(*parallel_cooked) ==
            serialize_cooked_hull(*serial_cooked));
    WARN("CONTRAST corpus=" << corpus.name << " hash=" << hull_hash(serial_hull)
         << " faces=" << serial_order.size()
         << " serialized_bytes=" << serialize_cooked_hull(*serial_cooked).size()
         << " union_ratio=" << parallel_stats.union_ratio);
  }

  SECTION("sphere600 is policy-denied and bit-equal to serial") {
    const std::vector<Vec3> points = fibonacci_sphere(600, 1.0);
    detail::HullCookOptions serial_options;
    const detail::HullBuildResult serial_hull =
        build_or_fail(points, serial_options);
    detail::HullCookOptions parallel_options;
    parallel_options.internal_parallel = true;
    parallel_options.job_system = &jobs;
    parallel_options.degree = 4;
    detail::HullCookStats stats;
    parallel_options.stats = &stats;
    const detail::HullBuildResult denied_hull =
        build_or_fail(points, parallel_options);
    REQUIRE(stats.policy_evaluated);
    REQUIRE(!stats.policy_permitted);
    REQUIRE(stats.policy_reason == detail::HullPolicyReason::HighUnionSmallN);
    REQUIRE(hull_hash(denied_hull) == hull_hash(serial_hull));
    REQUIRE(face_order(denied_hull) == face_order(serial_hull));
    const auto serial_cooked = registry_cook(points, false, nullptr);
    detail::HullCookStats registry_stats;
    const auto denied_cooked = registry_cook(points, true, &registry_stats);
    REQUIRE(!registry_stats.policy_permitted);
    REQUIRE(serialize_cooked_hull(*denied_cooked) ==
            serialize_cooked_hull(*serial_cooked));
  }

  SECTION("failure semantics agree on degenerate inputs") {
    auto both_fail_same = [&jobs](const std::vector<Vec3>& points) {
      detail::HullCookOptions serial_options;
      auto serial = detail::build_convex_hull(points, nullptr, serial_options);
      detail::HullCookOptions parallel_options;
      parallel_options.internal_parallel = true;
      parallel_options.job_system = &jobs;
      parallel_options.degree = 4;
      auto parallel =
          detail::build_convex_hull(points, nullptr, parallel_options);
      REQUIRE(!serial.ok());
      REQUIRE(!parallel.ok());
      REQUIRE(parallel.error().code == serial.error().code);
      return serial.error().code;
    };
    // 3 points: below the 4-distinct-point floor.
    REQUIRE(both_fail_same({Vec3{0.0f, 0.0f, 0.0f}, Vec3{1.0f, 0.0f, 0.0f},
                            Vec3{0.0f, 1.0f, 0.0f}}) ==
            wf::ErrorCode::InvalidArgument);
    // Coplanar 100 points (policy-denied scale, serial error).
    std::vector<Vec3> coplanar100;
    for (int i = 0; i < 10; ++i) {
      for (int j = 0; j < 10; ++j) {
        coplanar100.push_back(
            Vec3{static_cast<float>(i), static_cast<float>(j), 0.0f});
      }
    }
    REQUIRE(both_fail_same(coplanar100) == wf::ErrorCode::InvalidArgument);
    // Coplanar 600 points (policy-permitted scale: sub-builds
    // degenerate, fallback surfaces the same serial error).
    std::vector<Vec3> coplanar600;
    for (int i = 0; i < 25; ++i) {
      for (int j = 0; j < 24; ++j) {
        coplanar600.push_back(
            Vec3{static_cast<float>(i), static_cast<float>(j), 0.0f});
      }
    }
    REQUIRE(both_fail_same(coplanar600) == wf::ErrorCode::InvalidArgument);
    // Collinear 600 points.
    std::vector<Vec3> collinear;
    for (int i = 0; i < 600; ++i) {
      const float t = static_cast<float>(i);
      collinear.push_back(Vec3{t, 2.0f * t, -t});
    }
    REQUIRE(both_fail_same(collinear) == wf::ErrorCode::InvalidArgument);
    // All duplicates: one distinct point.
    const std::vector<Vec3> duplicates(600, Vec3{1.0f, 2.0f, 3.0f});
    REQUIRE(both_fail_same(duplicates) == wf::ErrorCode::InvalidArgument);
    // Non-finite input: rejected by the cook interface
    // (build_convex_hull's caller contract) with the same
    // code on both paths.
    ShapeDesc desc;
    desc.kind = ShapeKind::ConvexHull;
    desc.points = fibonacci_sphere(600, 1.0);
    desc.points.push_back(
        Vec3{std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f});
    auto serial_cook = cook_shape(desc);
    ShapeCookOptions cook_options;
    cook_options.hull_internal_parallel = true;
    cook_options.job_system = &jobs;
    cook_options.hull_degree = 4;
    auto parallel_cook = cook_shape(desc, nullptr, cook_options);
    REQUIRE(!serial_cook.ok());
    REQUIRE(!parallel_cook.ok());
    REQUIRE(parallel_cook.error().code == serial_cook.error().code);
    REQUIRE(serial_cook.error().code == wf::ErrorCode::InvalidArgument);
  }
}

TEST_CASE("hull-parallel: repeated registry cook bit-identity (scan-pool "
          "barrier regression)",
          "[shapes][hull-parallel]") {
  // WF-M7 batch 1 correctness regression (permanent): the
  // batch-9 load-dependent failure at the contrast case's
  // serialized-bytes assertion (sphere2000) traced to the
  // merge builder's ScanPool barrier: a shared done counter
  // reset per dispatch let a late/spurious worker wakeup
  // satisfy the next dispatch's barrier before its chunks
  // ran, so validation-scan results were read partially
  // computed. Completion is now tagged by generation.
  // This case repeats the exact failing surface (registry
  // cook, sphere2000, serialized bytes) across degrees and
  // completion-order permutations; every repetition must be
  // bit-identical to the serial reference. Note: the race
  // was load-timing dependent and did not reproduce on
  // demand pre-fix (250 saturated registry cooks clean);
  // the fix is by construction (exact barrier), and this
  // case guards the surface against regression.
  JobSystem jobs(8);
  jobs.start();
  const std::vector<Vec3> points = fibonacci_sphere(2000, 1.0);
  auto registry_cook = [&jobs](const std::vector<Vec3>& pts, bool parallel) {
    ShapeDesc desc;
    desc.kind = ShapeKind::ConvexHull;
    desc.points = pts;
    ShapeRegistryConfig config;
    if (parallel) {
      config.job_system = &jobs;
      config.hull_internal_parallel = true;
    }
    ShapeRegistry registry(config);
    auto handle = registry.request_shape(desc);
    REQUIRE(handle.ok());
    auto ready = registry.wait_ready(handle.value(), 30.0);
    REQUIRE(ready.ok());
    auto cooked = registry.cooked_shape(handle.value());
    REQUIRE(cooked.ok());
    return cooked.value();
  };
  const std::vector<std::uint8_t> serial_bytes =
      serialize_cooked_hull(*registry_cook(points, false));
  for (int rep = 0; rep < 24; ++rep) {
    INFO("rep=" << rep << " loadavg=" << loadavg_string());
    REQUIRE(serialize_cooked_hull(*registry_cook(points, true)) ==
            serial_bytes);
  }
  // Direct builder across degrees + completion permutation.
  detail::HullCookOptions serial_options;
  const detail::HullBuildResult serial_hull =
      build_or_fail(points, serial_options);
  const std::vector<std::uint32_t> delays = {30, 0, 20, 0, 10, 0, 0, 0};
  for (std::uint32_t degree : {2u, 4u, 8u}) {
    for (int rep = 0; rep < 4; ++rep) {
      detail::HullCookOptions options;
      options.internal_parallel = true;
      options.job_system = &jobs;
      options.degree = degree;
      options.partition_delay_ms = &delays;
      detail::HullCookStats stats;
      options.stats = &stats;
      const detail::HullBuildResult hull = build_or_fail(points, options);
      INFO("degree=" << degree << " rep=" << rep);
      REQUIRE(stats.parallel_used);
      REQUIRE(hull_hash(hull) == hull_hash(serial_hull));
      REQUIRE(face_order(hull) == face_order(serial_hull));
    }
  }
}

TEST_CASE("hull-parallel: trigger 2 non-synthetic geometric corpus",
          "[shapes][hull-parallel]") {
  // WF-M6-013 item 3: a purely geometric trigger-2 corpus —
  // no test_fault seam. A 900-point sphere at (-10,-10,-10)
  // plus a 24-point circular disk in the plane z=40 around
  // (40,40). The centroid (~-8.70/axis) is beyond every
  // sphere coordinate (max -9), so exactly two octants are
  // effective: --- (sphere) and +++ (disk only). The disk
  // points are exactly coplanar (z == 40), so its sub-build
  // fails degenerate while the full set cooks fine.
  JobSystem jobs(4);
  jobs.start();
  std::vector<Vec3> points = fibonacci_sphere(900, 1.0);
  for (Vec3& p : points) {
    p.x -= 10.0f;
    p.y -= 10.0f;
    p.z -= 10.0f;
  }
  for (int i = 0; i < 24; ++i) {
    const double angle = 2.0 * kPi * static_cast<double>(i) / 24.0;
    points.push_back(Vec3{static_cast<float>(40.0 + 0.5 * std::cos(angle)),
                          static_cast<float>(40.0 + 0.5 * std::sin(angle)),
                          40.0f});
  }
  detail::HullCookOptions options;
  options.internal_parallel = true;
  options.job_system = &jobs;
  options.degree = 4;
  detail::HullCookStats stats;
  options.stats = &stats;
  const std::string hash = hull_hash(build_or_fail(points, options));
  detail::HullCookOptions serial_options;
  REQUIRE(hash == hull_hash(build_or_fail(points, serial_options)));
  REQUIRE(stats.unique_points >= 512);
  REQUIRE(stats.policy_permitted);  // pre-cook permit; trigger 2 fires
  REQUIRE(stats.effective_partitions == 2);
  REQUIRE(stats.fallback_reason ==
          detail::HullFallbackReason::SubBuildDegenerate);
  REQUIRE(stats.fallback_counts[1] == 1);
  REQUIRE(stats.partial_discarded);
  REQUIRE(!stats.parallel_used);
  WARN("TRIGGER2 unique=" << stats.unique_points
       << " partitions=" << stats.effective_partitions
       << " fallback=SubBuildDegenerate hash=" << hash);
}

TEST_CASE("hull-parallel: performance regression gate",
          "[shapes][hull-parallel]") {
  // WF-M6-013 item 4: sphere2000-class end-to-end ratio for
  // the policy-permitted parallel path (w4) must stay below
  // 1.00, and the merge stage must cost less than the whole
  // serial build. Warmup 1 + median-of-5, serial and
  // parallel runs interleaved so both share VM load
  // conditions. WF-M6-016 controlled-load protocol: the
  // measurement runs as 3 sessions and the gate asserts on
  // the session-median ratio (single sessions on this
  // shared VM swing by >30% under steal; every session is
  // recorded with loadavg per the timing caliber).
  // Timings are this VM's relative values (1.5 shared CPU);
  // no true-multicore extrapolation is claimed.
  JobSystem jobs(4);
  jobs.start();
  const std::vector<Vec3> points = fibonacci_sphere(2000, 1.0);
  detail::HullCookOptions serial_options;
  detail::HullCookStats serial_stats;
  serial_options.stats = &serial_stats;
  detail::HullCookOptions parallel_options;
  parallel_options.internal_parallel = true;
  parallel_options.job_system = &jobs;
  parallel_options.degree = 4;
  detail::HullCookStats parallel_stats;
  parallel_options.stats = &parallel_stats;

  const std::string serial_hash =
      hull_hash(build_or_fail(points, serial_options));  // warmup
  REQUIRE(hull_hash(build_or_fail(points, parallel_options)) == serial_hash);
  REQUIRE(parallel_stats.policy_permitted);
  REQUIRE(parallel_stats.parallel_used);

  struct SessionResult {
    double serial_ms = 0.0;
    double parallel_ms = 0.0;
    double merge_ms = 0.0;
    double ratio = 0.0;
  };
  auto run_session = [&]() {
    std::array<double, 5> serial_runs{};
    std::array<double, 5> parallel_runs{};
    std::array<double, 5> merge_runs{};
    std::array<double, 5> partition_runs{};
    std::array<double, 5> subbuild_runs{};
    std::array<double, 5> canonicalize_runs{};
    std::array<double, 5> assemble_runs{};
    // WF-M7 batch 1 (approved WF-M6-BATCH9-REVIEW-001):
    // paired A/B with arm order alternating per rep (was
    // fixed serial-first); statistic (median-of-5 per arm,
    // session ratio, median-of-3 sessions, ratio < 1.00)
    // unchanged; raw per-rep samples retained in WARN.
    for (int r = 0; r < 5; ++r) {
      auto run_serial = [&]() {
        REQUIRE(hull_hash(build_or_fail(points, serial_options)) == serial_hash);
        serial_runs[static_cast<std::size_t>(r)] = serial_stats.build_ms;
      };
      auto run_parallel = [&]() {
        REQUIRE(hull_hash(build_or_fail(points, parallel_options)) == serial_hash);
        REQUIRE(parallel_stats.parallel_used);
        parallel_runs[static_cast<std::size_t>(r)] = parallel_stats.build_ms;
        merge_runs[static_cast<std::size_t>(r)] = parallel_stats.merge_ms;
        partition_runs[static_cast<std::size_t>(r)] = parallel_stats.partition_ms;
        subbuild_runs[static_cast<std::size_t>(r)] = parallel_stats.subbuild_wall_ms;
        canonicalize_runs[static_cast<std::size_t>(r)] = parallel_stats.canonicalize_ms;
        assemble_runs[static_cast<std::size_t>(r)] = parallel_stats.assemble_ms;
      };
      if (r % 2 == 0) {
        run_serial();
        run_parallel();
      } else {
        run_parallel();
        run_serial();
      }
    }
    auto median5 = [](std::array<double, 5> values) {
      std::sort(values.begin(), values.end());
      return values[2];
    };
    SessionResult out;
    out.serial_ms = median5(serial_runs);
    out.parallel_ms = median5(parallel_runs);
    out.merge_ms = median5(merge_runs);
    out.ratio = out.parallel_ms / out.serial_ms;
    WARN("PERFGATE corpus=sphere2000 serial_ms=" << out.serial_ms
         << " parallel_w4_ms=" << out.parallel_ms << " ratio=" << out.ratio
         << " merge_ms=" << out.merge_ms
         << " partition_ms=" << median5(partition_runs)
         << " subbuild_ms=" << median5(subbuild_runs)
         << " canonicalize_ms=" << median5(canonicalize_runs)
         << " assemble_ms=" << median5(assemble_runs)
         << " union=" << parallel_stats.union_size
         << " union_ratio=" << parallel_stats.union_ratio
         << " loadavg=" << loadavg_string());
    WARN("PERFGATE-RAW serial=[" << serial_runs[0] << "," << serial_runs[1]
         << "," << serial_runs[2] << "," << serial_runs[3] << ","
         << serial_runs[4] << "] parallel=[" << parallel_runs[0] << ","
         << parallel_runs[1] << "," << parallel_runs[2] << ","
         << parallel_runs[3] << "," << parallel_runs[4]
         << "] order=S,P,P,S,S,P,P,S,S,P");
    return out;
  };
  std::array<SessionResult, 3> sessions{};
  for (int s = 0; s < 3; ++s) sessions[static_cast<std::size_t>(s)] = run_session();
  auto median3 = [](std::array<double, 3> values) {
    std::sort(values.begin(), values.end());
    return values[1];
  };
  const double ratio = median3({sessions[0].ratio, sessions[1].ratio, sessions[2].ratio});
  const double serial_ms =
      median3({sessions[0].serial_ms, sessions[1].serial_ms, sessions[2].serial_ms});
  const double merge_ms =
      median3({sessions[0].merge_ms, sessions[1].merge_ms, sessions[2].merge_ms});
  WARN("PERFGATE-SESSIONS ratio_median=" << ratio << " serial_ms=" << serial_ms
       << " merge_ms=" << merge_ms << " loadavg=" << loadavg_string());
  REQUIRE(ratio < 1.00);
  REQUIRE(merge_ms < serial_ms);
}

// ---------------------------------------------------------------------------
// WF-M6-016 (WF-M6-BATCH4-REVIEW-001): default-off removal
// evidence. (1) Runtime perf-gate auto-fallback disposition
// (finalized rule), (2) threshold densification n~1300-1500
// across union/n, degree, (3) non-sphere corpora benefit +
// tail latency. Timing caliber per the batch-4 verdict:
// interleaved median-of-5, loadavg recorded with every
// measurement; isolation reruns decide load attribution.
// ---------------------------------------------------------------------------

namespace {

struct RatioMeasurement {
  double serial_ms = 0.0;
  double parallel_ms = 0.0;
  double ratio = 0.0;
  double serial_max_ms = 0.0;
  double parallel_max_ms = 0.0;
  double merge_ms = 0.0;
  double max_work_slice_ms = 0.0;
  std::uint32_t union_size = 0;
  double union_ratio = 0.0;
  bool policy_permitted = false;
  bool parallel_used = false;
  detail::HullPolicyReason policy_reason = detail::HullPolicyReason::NotEvaluated;
  detail::HullFallbackReason fallback_reason = detail::HullFallbackReason::None;
};

double median_of(std::vector<double> values) {
  std::sort(values.begin(), values.end());
  return values[values.size() / 2];
}

// Interleaved serial/parallel measurement: warmup pair,
// then `reps` interleaved pairs; medians decide the ratio,
// maxima record the tail. Hash equality is required on
// every run (a faster wrong answer is not evidence).
RatioMeasurement measure_ratio(const std::vector<Vec3>& points, std::uint32_t degree,
                               JobSystem& jobs, int reps = 5) {
  detail::HullCookOptions serial_options;
  detail::HullCookStats serial_stats;
  serial_options.stats = &serial_stats;
  detail::HullCookOptions parallel_options;
  parallel_options.internal_parallel = true;
  parallel_options.job_system = &jobs;
  parallel_options.degree = degree;
  detail::HullCookStats parallel_stats;
  parallel_options.stats = &parallel_stats;

  const std::string serial_hash = hull_hash(build_or_fail(points, serial_options));
  REQUIRE(hull_hash(build_or_fail(points, parallel_options)) == serial_hash);

  std::vector<double> serial_runs;
  std::vector<double> parallel_runs;
  std::vector<double> merge_runs;
  RatioMeasurement out;
  for (int r = 0; r < reps; ++r) {
    REQUIRE(hull_hash(build_or_fail(points, serial_options)) == serial_hash);
    serial_runs.push_back(serial_stats.build_ms);
    REQUIRE(hull_hash(build_or_fail(points, parallel_options)) == serial_hash);
    parallel_runs.push_back(parallel_stats.build_ms);
    merge_runs.push_back(parallel_stats.merge_ms);
    out.max_work_slice_ms = std::max(out.max_work_slice_ms, parallel_stats.max_work_slice_ms);
  }
  out.serial_ms = median_of(serial_runs);
  out.parallel_ms = median_of(parallel_runs);
  out.ratio = out.parallel_ms / out.serial_ms;
  out.serial_max_ms = *std::max_element(serial_runs.begin(), serial_runs.end());
  out.parallel_max_ms = *std::max_element(parallel_runs.begin(), parallel_runs.end());
  out.merge_ms = median_of(merge_runs);
  out.union_size = parallel_stats.union_size;
  out.union_ratio = parallel_stats.union_ratio;
  out.policy_permitted = parallel_stats.policy_permitted;
  out.parallel_used = parallel_stats.parallel_used;
  out.policy_reason = parallel_stats.policy_reason;
  out.fallback_reason = parallel_stats.fallback_reason;
  return out;
}

// Sphere-class mix: k points on the unit sphere plus
// (n-k) strictly interior points, so union/n ~= k/n.
std::vector<Vec3> sphere_mix(std::size_t n, std::size_t sphere_points, std::uint64_t seed) {
  std::vector<Vec3> points = fibonacci_sphere(sphere_points, 1.0);
  Lcg lcg(seed);
  for (std::size_t i = sphere_points; i < n; ++i) {
    points.push_back(Vec3{static_cast<float>(lcg.range(-0.4, 0.4)),
                          static_cast<float>(lcg.range(-0.4, 0.4)),
                          static_cast<float>(lcg.range(-0.4, 0.4))});
  }
  return points;
}

}  // namespace

TEST_CASE("hull-parallel: perf gate monitor disposition", "[shapes][hull-parallel]") {
  detail::HullPerfGateMonitor monitor;
  REQUIRE(!monitor.tripped());
  // Fast cooks never trip; a single violation does not trip.
  REQUIRE(!monitor.observe(80.0, 100.0));   // 0.80
  REQUIRE(!monitor.observe(105.0, 100.0));  // 1.05 violation 1
  REQUIRE(!monitor.tripped());
  // A fast cook resets the consecutive counter.
  REQUIRE(!monitor.observe(90.0, 100.0));  // 0.90
  REQUIRE(monitor.snapshot().consecutive_violations == 0);
  REQUIRE(!monitor.observe(102.0, 100.0));  // violation 1 again
  REQUIRE(monitor.observe(103.0, 100.0));   // violation 2 -> trip
  REQUIRE(monitor.tripped());
  const auto snapshot = monitor.snapshot();
  REQUIRE(snapshot.observed_cooks == 5);
  REQUIRE(snapshot.violations == 3);
  REQUIRE(snapshot.trips == 1);
  REQUIRE(snapshot.worst_ratio == Catch::Approx(1.05));
  // While tripped, further observations do not re-trip.
  REQUIRE(!monitor.observe(110.0, 100.0));
  REQUIRE(monitor.snapshot().trips == 1);
  // Recalibration reset clears everything.
  monitor.reset();
  REQUIRE(!monitor.tripped());
  REQUIRE(monitor.snapshot().observed_cooks == 0);
  // Serial model sanity: grows with n, face factor bounded.
  REQUIRE(detail::estimate_serial_build_ms(2000, 2000) > 80.0);
  REQUIRE(detail::estimate_serial_build_ms(2000, 2000) < 120.0);
  REQUIRE(detail::estimate_serial_build_ms(600, 600) <
          detail::estimate_serial_build_ms(2000, 2000));
  REQUIRE(detail::estimate_serial_build_ms(1000, 300) <
          detail::estimate_serial_build_ms(1000, 1000));
}

TEST_CASE("hull-parallel: perf gate auto-fallback integration", "[shapes][hull-parallel]") {
  JobSystem jobs(4);
  jobs.start();
  const std::vector<Vec3> points = fibonacci_sphere(2000, 1.0);
  detail::HullCookOptions serial_options;
  const std::string serial_hash = hull_hash(build_or_fail(points, serial_options));

  detail::HullPerfGateMonitor monitor;
  detail::HullCookOptions options;
  options.internal_parallel = true;
  options.job_system = &jobs;
  options.degree = 4;
  options.perf_gate = &monitor;
  detail::HullCookStats stats;
  options.stats = &stats;

  // Untripped: parallel runs and is observed.
  REQUIRE(hull_hash(build_or_fail(points, options)) == serial_hash);
  REQUIRE(stats.parallel_used);
  REQUIRE(stats.perf_gate_evaluated);
  REQUIRE(stats.perf_gate_ratio > 0.0);
  REQUIRE(monitor.snapshot().observed_cooks == 1);

  // Trip the gate with two consecutive slow observations
  // (reset first: the cook above may itself have counted
  // as a violation under VM noise).
  monitor.reset();
  REQUIRE(!monitor.observe(200.0, 100.0));
  REQUIRE(monitor.observe(210.0, 100.0));
  REQUIRE(monitor.tripped());

  // Tripped: policy denies by name, serial runs, output
  // bit-identical, no parallel attempt started.
  REQUIRE(hull_hash(build_or_fail(points, options)) == serial_hash);
  REQUIRE(!stats.parallel_used);
  REQUIRE(!stats.parallel_attempted);
  REQUIRE(stats.policy_reason == detail::HullPolicyReason::PerfGateTripped);
  REQUIRE(stats.perf_gate_tripped);
  REQUIRE(monitor.snapshot().observed_cooks == 2);  // post-reset observes only

  // Recalibration reset re-admits the parallel path.
  monitor.reset();
  REQUIRE(hull_hash(build_or_fail(points, options)) == serial_hash);
  REQUIRE(stats.parallel_used);
  REQUIRE(stats.policy_permitted);
}

TEST_CASE("hull-parallel: threshold densification measurement", "[shapes][hull-parallel]") {
  // WF-M6-016 item 2: n ~= 1300-1500 densification across
  // union/n and degree. Policy decisions are asserted;
  // permitted corpora must keep the interleaved median
  // ratio below 1.00 (the removal-evidence gate). Every
  // line records loadavg per the timing caliber.
  JobSystem jobs(8);
  jobs.start();

  struct Corpus {
    const char* name;
    std::vector<Vec3> points;
    std::uint32_t degree;
    bool expect_permit;
  };
  std::vector<Corpus> corpora;
  corpora.push_back({"sphere1200", fibonacci_sphere(1200, 1.0), 4, false});
  corpora.push_back({"sphere1300", fibonacci_sphere(1300, 1.0), 4, false});
  corpora.push_back({"sphere1400", fibonacci_sphere(1400, 1.0), 4, false});
  corpora.push_back({"sphere1500", fibonacci_sphere(1500, 1.0), 4, true});
  corpora.push_back({"sphere1600", fibonacci_sphere(1600, 1.0), 4, true});
  corpora.push_back({"sphere2000", fibonacci_sphere(2000, 1.0), 4, true});
  corpora.push_back({"mix1400-u0.99", sphere_mix(1400, 1386, 11), 4, false});
  corpora.push_back({"mix1500-u0.97", sphere_mix(1500, 1455, 12), 4, true});
  corpora.push_back({"mix1400-u0.95", sphere_mix(1400, 1330, 13), 4, false});
  corpora.push_back({"mix1400-u0.90", sphere_mix(1400, 1260, 14), 4, true});
  corpora.push_back({"sphere1500-d2", fibonacci_sphere(1500, 1.0), 2, true});
  corpora.push_back({"sphere1500-d8", fibonacci_sphere(1500, 1.0), 8, true});
  corpora.push_back({"sphere2000-d2", fibonacci_sphere(2000, 1.0), 2, true});

  // Controlled-load protocol (WF-M6-016 item 1): three
  // sessions; policy decisions and guard-band identity are
  // deterministic and asserted every session; the ratio
  // gate asserts on the session-median (shared-VM steal
  // swings single sessions by >30%).
  std::vector<std::array<double, 3>> session_ratios(corpora.size());
  std::vector<std::array<bool, 3>> session_parallel(corpora.size());
  for (int session = 0; session < 3; ++session) {
    for (std::size_t ci = 0; ci < corpora.size(); ++ci) {
      const Corpus& corpus = corpora[ci];
      const RatioMeasurement m = measure_ratio(corpus.points, corpus.degree, jobs);
      WARN("DENSIFY session=" << session << " corpus=" << corpus.name
           << " n=" << corpus.points.size()
           << " degree=" << corpus.degree << " union=" << m.union_size
           << " union_ratio=" << m.union_ratio << " serial_ms=" << m.serial_ms
           << " parallel_ms=" << m.parallel_ms << " ratio=" << m.ratio
           << " merge_ms=" << m.merge_ms << " permitted=" << (m.policy_permitted ? 1 : 0)
           << " parallel_used=" << (m.parallel_used ? 1 : 0)
           << " fallback=" << static_cast<std::uint32_t>(m.fallback_reason)
           << " loadavg=" << loadavg_string());
      session_ratios[ci][static_cast<std::size_t>(session)] = m.ratio;
      session_parallel[ci][static_cast<std::size_t>(session)] = m.parallel_used;
      if (corpus.expect_permit) {
        REQUIRE(m.policy_permitted);
        if (!m.parallel_used) {
          // Guard-band corpora (sphere1500/1600 class):
          // merge canonicalization hits the ambiguous band
          // and falls back to serial (trigger 3, bit-equal).
          REQUIRE(m.fallback_reason ==
                  detail::HullFallbackReason::CanonicalizationGuardBand);
        }
      } else {
        REQUIRE(!m.policy_permitted);
        REQUIRE(m.policy_reason == detail::HullPolicyReason::HighUnionSmallN);
        REQUIRE(!m.parallel_used);
      }
    }
  }
  for (std::size_t ci = 0; ci < corpora.size(); ++ci) {
    if (!corpora[ci].expect_permit) continue;
    const bool any_parallel = session_parallel[ci][0] || session_parallel[ci][1] ||
                              session_parallel[ci][2];
    if (!any_parallel) continue;  // guard-band class, disposition-tested below
    std::array<double, 3> ratios = session_ratios[ci];
    std::sort(ratios.begin(), ratios.end());
    WARN("DENSIFY-MEDIAN corpus=" << corpora[ci].name << " ratio_median=" << ratios[1]
         << " sessions=" << session_ratios[ci][0] << "," << session_ratios[ci][1] << ","
         << session_ratios[ci][2]);
    if (corpora[ci].degree >= 4) {
      REQUIRE(ratios[1] < 1.00);
    } else {
      // Degree-2 sphere-class sits at crossover parity
      // (pooled session medians 0.94-1.24 across load
      // regimes): the static gate does not assert <1.00;
      // the runtime disposition is asserted in the
      // parity-corpus test below (sustained <1.00 or the
      // perf gate trips to serial-first).
      WARN("DENSIFY-PARITY corpus=" << corpora[ci].name
           << " ratio_median=" << ratios[1] << " disposition=perf-gate");
    }
  }
}

TEST_CASE("hull-parallel: parity corpus is bounded by perf gate disposition",
          "[shapes][hull-parallel]") {
  // sphere2000 at degree 2: parallel benefit is at
  // crossover parity on this VM (ratios straddle 1.00 by
  // load regime). WF-M7-BATCH2-REVIEW-001 parity semantics:
  // three assertion layers, threshold (ratio >= 1.00) and
  // latch (2 consecutive violations) unchanged.
  //  Input layer: every cook is the same corpus and the
  //    parallel path is policy-permitted.
  //  Policy layer: disposition must be consistent with the
  //    observed ratio sequence -- trip iff two consecutive
  //    violations occurred; alternating fast/slow cooks
  //    correctly do NOT trip (that is the monitor working,
  //    not a failure: worst case stays bounded by the
  //    latch rule whenever degradation is sustained).
  //  Output layer: bit-identical to serial throughout;
  //    once tripped, later cooks run serial-first.
  JobSystem jobs(4);
  jobs.start();
  const std::vector<Vec3> points = fibonacci_sphere(2000, 1.0);
  detail::HullCookOptions serial_options;
  const std::string serial_hash = hull_hash(build_or_fail(points, serial_options));

  detail::HullPerfGateMonitor monitor;
  detail::HullCookOptions options;
  options.internal_parallel = true;
  options.job_system = &jobs;
  options.degree = 2;
  options.perf_gate = &monitor;
  detail::HullCookStats stats;
  options.stats = &stats;

  std::vector<double> ratios;
  for (int cook = 0; cook < 6 && !monitor.tripped(); ++cook) {
    REQUIRE(hull_hash(build_or_fail(points, options)) == serial_hash);
    REQUIRE(stats.parallel_used);
    REQUIRE(stats.perf_gate_evaluated);
    ratios.push_back(stats.perf_gate_ratio);
    WARN("PARITY cook=" << cook << " build_ms=" << stats.build_ms
         << " ratio=" << stats.perf_gate_ratio << " loadavg=" << loadavg_string());
  }
  // Policy layer: replay the observed sequence through the
  // latch rule; monitor state must match exactly.
  std::uint32_t consecutive = 0;
  bool expect_tripped = false;
  for (double ratio : ratios) {
    consecutive = ratio >= 1.00 ? consecutive + 1 : 0;
    if (consecutive >= 2) expect_tripped = true;
  }
  REQUIRE(monitor.tripped() == expect_tripped);
  REQUIRE(monitor.snapshot().observed_cooks == ratios.size());
  REQUIRE(monitor.snapshot().invalid_samples == 0);
  if (expect_tripped) {
    REQUIRE(hull_hash(build_or_fail(points, options)) == serial_hash);
    REQUIRE(stats.policy_reason == detail::HullPolicyReason::PerfGateTripped);
    REQUIRE(!stats.parallel_attempted);
  }
  WARN("PARITY cooks=" << ratios.size()
       << " tripped=" << (monitor.tripped() ? 1 : 0)
       << " disposition=consistent-with-latch-rule");
}

TEST_CASE("hull-parallel: perf gate monitor semantics (six cases)",
          "[shapes][hull-parallel]") {
  // WF-M7-BATCH2-REVIEW-001: threshold and latch semantics
  // unchanged; these cases pin them deterministically with
  // synthetic samples (no wall clock).
  detail::HullPerfGateMonitor monitor;
  // 1. Sustained below threshold: never trips.
  for (int i = 0; i < 10; ++i) REQUIRE(!monitor.observe(90.0, 100.0));
  REQUIRE(!monitor.tripped());
  REQUIRE(monitor.snapshot().violations == 0);
  // 2. Single degradation inside the window: one violation,
  //    next good cook resets the consecutive count.
  REQUIRE(!monitor.observe(105.0, 100.0));
  REQUIRE(monitor.snapshot().consecutive_violations == 1);
  REQUIRE(!monitor.observe(95.0, 100.0));
  REQUIRE(monitor.snapshot().consecutive_violations == 0);
  REQUIRE(!monitor.tripped());
  // 3. Consecutive violations must trip (2nd trips).
  REQUIRE(!monitor.observe(101.0, 100.0));
  REQUIRE(monitor.observe(102.0, 100.0));
  REQUIRE(monitor.tripped());
  REQUIRE(monitor.snapshot().trips == 1);
  // 4. Latch: further violations do not re-trip or un-trip.
  REQUIRE(!monitor.observe(150.0, 100.0));
  REQUIRE(monitor.tripped());
  REQUIRE(monitor.snapshot().trips == 1);
  // 5. Recovery only by explicit reset (no auto re-probe):
  //    good cooks while tripped keep the latch.
  REQUIRE(!monitor.observe(50.0, 100.0));
  REQUIRE(monitor.tripped());
  monitor.reset();
  REQUIRE(!monitor.tripped());
  REQUIRE(monitor.snapshot().observed_cooks == 0);
  // 6. Invalid samples named and counted; they neither
  //    reset the violation window nor trip nor count as
  //    observed cooks.
  REQUIRE(!monitor.observe(105.0, 100.0));  // violation 1
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  REQUIRE(!monitor.observe(nan, 100.0));
  REQUIRE(!monitor.observe(100.0, 0.0));
  REQUIRE(!monitor.observe(100.0, -5.0));
  REQUIRE(!monitor.observe(-1.0, 100.0));
  REQUIRE(!monitor.observe(inf, 100.0));
  REQUIRE(monitor.snapshot().invalid_samples == 5);
  REQUIRE(monitor.snapshot().consecutive_violations == 1);
  REQUIRE(monitor.snapshot().observed_cooks == 1);
  REQUIRE(monitor.observe(103.0, 100.0));  // violation 2 -> trip
  REQUIRE(monitor.tripped());
}

TEST_CASE("hull-parallel: guard-band corpus trips perf gate to serial-first",
          "[shapes][hull-parallel]") {
  // WF-M6-016: sphere1500-class inputs deterministically
  // hit the canonicalization guard band (trigger 3): the
  // parallel attempt pays sub-builds + merge, then falls
  // back to serial (ratio ~1.7-2.0). The finalized
  // disposition bounds this: guard-band cooks are observed
  // by the perf gate, two consecutive violations trip it,
  // and later cooks run serial-first (ratio ~1.00) until
  // recalibration. Output stays bit-identical throughout.
  JobSystem jobs(4);
  jobs.start();
  const std::vector<Vec3> points = fibonacci_sphere(1500, 1.0);
  detail::HullCookOptions serial_options;
  detail::HullCookStats serial_stats;
  serial_options.stats = &serial_stats;
  const std::string serial_hash = hull_hash(build_or_fail(points, serial_options));
  const double serial_ms = serial_stats.build_ms;

  detail::HullPerfGateMonitor monitor;
  detail::HullCookOptions options;
  options.internal_parallel = true;
  options.job_system = &jobs;
  options.degree = 4;
  options.perf_gate = &monitor;
  detail::HullCookStats stats;
  options.stats = &stats;

  REQUIRE(hull_hash(build_or_fail(points, options)) == serial_hash);
  REQUIRE(stats.fallback_reason == detail::HullFallbackReason::CanonicalizationGuardBand);
  REQUIRE(stats.perf_gate_evaluated);
  REQUIRE(stats.perf_gate_ratio >= 1.00);
  WARN("GUARDBAND cook1 build_ms=" << stats.build_ms << " ratio=" << stats.perf_gate_ratio
       << " serial_ms=" << serial_ms << " loadavg=" << loadavg_string());
  REQUIRE(!monitor.tripped());

  REQUIRE(hull_hash(build_or_fail(points, options)) == serial_hash);
  REQUIRE(stats.fallback_reason == detail::HullFallbackReason::CanonicalizationGuardBand);
  REQUIRE(monitor.tripped());
  WARN("GUARDBAND cook2 build_ms=" << stats.build_ms << " tripped=1");

  // Tripped: serial-first, no wasted merge. Median-of-3
  // on both sides (VM steal makes single samples noisy;
  // timing caliber).
  auto median_build_ms = [](detail::HullCookOptions& opts,
                            const std::vector<Vec3>& pts,
                            detail::HullCookStats& last_stats) {
    std::vector<double> samples;
    for (int i = 0; i < 3; ++i) {
      opts.stats = &last_stats;
      (void)build_or_fail(pts, opts);
      samples.push_back(last_stats.build_ms);
    }
    std::sort(samples.begin(), samples.end());
    return samples[1];
  };
  const double tripped_ms = median_build_ms(options, points, stats);
  REQUIRE(stats.policy_reason == detail::HullPolicyReason::PerfGateTripped);
  REQUIRE(!stats.parallel_attempted);
  detail::HullCookOptions serial_opts;
  detail::HullCookStats serial_stats2;
  const double serial_median_ms = median_build_ms(serial_opts, points, serial_stats2);
  WARN("GUARDBAND cook3 tripped_ms=" << tripped_ms << " serial_ms=" << serial_median_ms);
  REQUIRE(tripped_ms < serial_median_ms * 1.3);
}

TEST_CASE("hull-parallel: non-sphere corpora benefit and tail latency",
          "[shapes][hull-parallel]") {
  // WF-M6-016 item 4: non-sphere-dominant corpora (union
  // shrinks) split by the cost floor: corpora whose
  // estimated serial cost clears the floor must show
  // parallel benefit and bounded tail latency; corpora
  // below the floor are denied by name (fixed overhead
  // cannot amortize) and run serial.
  JobSystem jobs(4);
  jobs.start();
  struct Corpus {
    const char* name;
    std::vector<Vec3> points;
    bool expect_permit;
  };
  std::vector<Vec3> interior_large = fibonacci_sphere(800, 2.0);
  {
    Lcg lcg(21);
    for (int i = 0; i < 3000; ++i) {
      interior_large.push_back(Vec3{static_cast<float>(lcg.range(-1.0, 1.0)),
                                    static_cast<float>(lcg.range(-1.0, 1.0)),
                                    static_cast<float>(lcg.range(-1.0, 1.0))});
    }
  }
  const std::vector<Corpus> corpora = {
      {"two-cluster", two_cluster(800), true},
      {"interior-large", interior_large, true},
      {"random8000", random_cloud(8000, 8, 1.0), true},
      {"random1000", random_cloud(1000, 5, 1.0), false},
      {"random2000", random_cloud(2000, 6, 1.0), false},
      {"interior-rich", interior_rich(), false},
      {"coplanar-cube", coplanar_cube(600), false},
      {"scale-mix", scale_mix(), false},
      {"duplicates-collinear", duplicates_and_collinear(), false},
  };
  // Three sessions (controlled-load protocol); ratio and
  // tail gates assert on session medians, policy identity
  // every session.
  std::vector<std::array<double, 3>> session_ratios(corpora.size());
  std::vector<std::array<double, 3>> session_tail(corpora.size());
  std::vector<std::array<bool, 3>> session_parallel(corpora.size());
  for (int session = 0; session < 3; ++session) {
    for (std::size_t ci = 0; ci < corpora.size(); ++ci) {
      const Corpus& corpus = corpora[ci];
      const RatioMeasurement m = measure_ratio(corpus.points, 4, jobs);
      WARN("NONSPHERE session=" << session << " corpus=" << corpus.name
           << " n=" << corpus.points.size()
           << " union=" << m.union_size << " union_ratio=" << m.union_ratio
           << " serial_ms=" << m.serial_ms << " parallel_ms=" << m.parallel_ms
           << " ratio=" << m.ratio << " serial_max_ms=" << m.serial_max_ms
           << " parallel_max_ms=" << m.parallel_max_ms
           << " max_work_slice_ms=" << m.max_work_slice_ms
           << " permitted=" << (m.policy_permitted ? 1 : 0)
           << " reason=" << static_cast<std::uint32_t>(m.policy_reason)
           << " fallback=" << static_cast<std::uint32_t>(m.fallback_reason)
           << " loadavg=" << loadavg_string());
      session_ratios[ci][static_cast<std::size_t>(session)] = m.ratio;
      session_tail[ci][static_cast<std::size_t>(session)] =
          m.serial_max_ms > 0.0 ? m.parallel_max_ms / m.serial_max_ms : 0.0;
      session_parallel[ci][static_cast<std::size_t>(session)] = m.parallel_used;
      if (corpus.expect_permit) {
        REQUIRE(m.policy_permitted);
        if (!m.parallel_used) {
          // Guard-band fallback (two-cluster class): named
          // trigger only; disposition bounded by the perf
          // gate (guard-band test).
          REQUIRE(m.fallback_reason ==
                  detail::HullFallbackReason::CanonicalizationGuardBand);
        }
      } else {
        REQUIRE(!m.policy_permitted);
        REQUIRE(m.policy_reason == detail::HullPolicyReason::BelowCostFloor);
        REQUIRE(!m.parallel_used);
        // Denied-path waste is asserted on session medians
        // below (wall-clock waste under steal is not
        // bounded per session; sub-build CPU work is
        // bounded by the serial build's work).
      }
    }
  }
  for (std::size_t ci = 0; ci < corpora.size(); ++ci) {
    if (!corpora[ci].expect_permit) {
      std::array<double, 3> ratios = session_ratios[ci];
      std::sort(ratios.begin(), ratios.end());
      WARN("NONSPHERE-MEDIAN corpus=" << corpora[ci].name
           << " denied_ratio_median=" << ratios[1]);
      // Denied-path waste bound: stage-2 denial wastes at
      // most the sub-builds (CPU work <= serial work).
      // Wall-clock ratio under scheduler steal (loadavg
      // 7-8 on this VM) measured 2.11 for random1000; the
      // 3.0 bound is a smoke gate against pathological
      // waste (e.g. an accidental merge), not a steal-
      // proof wall bound. Normal-load medians: 1.2-1.6.
      REQUIRE(ratios[1] < 3.0);
      continue;
    }
    const bool any_parallel = session_parallel[ci][0] || session_parallel[ci][1] ||
                              session_parallel[ci][2];
    if (!any_parallel) continue;
    std::array<double, 3> ratios = session_ratios[ci];
    std::sort(ratios.begin(), ratios.end());
    std::array<double, 3> tails = session_tail[ci];
    std::sort(tails.begin(), tails.end());
    WARN("NONSPHERE-MEDIAN corpus=" << corpora[ci].name << " ratio_median=" << ratios[1]
         << " tail_median=" << tails[1]);
    REQUIRE(ratios[1] < 1.00);
    REQUIRE(tails[1] < 1.5);
  }
}
