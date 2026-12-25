// WF-M7 batch31: P0 snapshot cpu_max two-red
// investigation (WF-M7-BATCH30-REVIEW-001 PARTIAL;
// B30 CTest unit + repeat run2 b27 contention
// assertion cpu_max<5.0 red, thread CPU max
// 11.172/8.279ms, bound unchanged, assertion NOT
// deleted), P1 O3 v2 candidate expanded-sample
// acceptance (switch NOT approved, 1.01 unchanged),
// P2 seven-carrier shared gate.
//
// P0 design: B27/B28 established wall stalls are
// scheduling wait (wall >> cpu). B30 reds are the
// opposite signature: thread CPU time itself
// (CLOCK_THREAD_CPUTIME_ID around snapshot())
// exceeded 5ms under 8-hog contention. CPU time
// cannot be inflated by waiting; candidates are
// (a) instrumentation overhead inside the window,
// (b) allocation/page-fault kernel work charged to
// the thread (220800B records reserve exceeds the
// 128KiB mmap threshold: mmap+fault+munmap churn
// per snapshot), (c) percentile nth_element work,
// (d) same work costing more CPU time under SMT/
// cache contention. This file decomposes the exact
// B27 window into empty-window, alloc+copy churn,
// alloc+copy with destruction outside the window
// (B27 shape), preallocated reuse, percentile
// replica, and full snapshot, per-sample wall/cpu/
// wait/ctx/minor, idle vs 8-hog contention. The
// original b27 assertion stays verbatim in
// test_framework_batch27.cpp and is re-verified by
// running it; here idle full-snapshot cpu_max<5.0
// is asserted at the same bound, contention is
// diagnostic with full distributions printed.
// P1: O3 alignment protocol of B30 with expanded
// repetitions (9 gate + 9 null idle/natural, 6+6
// contention), reporting bias (null median-1),
// variance (std/IQR/range) and repeatability
// (three independent median-of-3 gate-rule batches
// per estimator). Gate estimator NOT switched.
// Links after batch30 so hogs cannot disturb
// earlier timing gates.
#include "catch_amalgamated.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>
#include <numeric>
#include <string>
#include <thread>
#include <vector>

#if defined(__linux__)
#include <malloc.h>
#include <sys/resource.h>
#include <time.h>
#endif

#include "weftforge/framework/arpg.h"
#include "weftforge/framework/fpstps.h"
#include "weftforge/framework/full3d.h"
#include "weftforge/framework/galvn.h"
#include "weftforge/framework/gpu_skeletal.h"
#include "weftforge/framework/platformer2d.h"
#include "weftforge/framework/rpg.h"
#include "weftforge/framework/rtstd.h"
#include "weftforge/physics/physics_observatory.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/world/partition.h"

using namespace wf::framework;
using namespace wf::physics;
namespace w = wf::world;
namespace {

double loadavg1_31() {
  std::ifstream in("/proc/loadavg");
  double v = -1.0;
  in >> v;
  return v;
}

long minor_faults_31() {
#if defined(__linux__)
  rusage ru{};
  if (getrusage(RUSAGE_THREAD, &ru) == 0) return ru.ru_minflt;
#endif
  return -1;
}

double median31(std::vector<double> v) {
  std::sort(v.begin(), v.end());
  return v[v.size() / 2];
}
double mean31(const std::vector<double>& v) {
  return std::accumulate(v.begin(), v.end(), 0.0) /
         static_cast<double>(v.size());
}

// Exact E2E-11 workload replica: same config, same
// 60-box pile, same salts (test_m5_integration.cpp).
struct Sim31 {
  std::unique_ptr<PhysicsWorld> world;
  std::uint64_t next_counter = 1;
  explicit Sim31(ObservatoryLevel level) {
    PhysicsWorldConfig config;
    config.step_seconds = 1.0 / 60.0;
    config.observatory_level = level;
    config.terrain_body_id_salt =
        terrain_body_id_salt_for_world(0x010E2Eull);
    auto created = PhysicsWorld::create(config);
    REQUIRE(created.ok());
    world = std::move(created.value());
  }
  ShapeHandle shape(const ShapeDesc& desc) {
    auto handle = world->request_shape(desc);
    REQUIRE(handle.ok());
    REQUIRE(world->wait_shape_ready(handle.value(), 31.0).ok());
    return handle.value();
  }
  BodyId add(BodyType type, w::WorldPosition position,
             ShapeHandle handle, wf::Vec3 half,
             bool persistent = true) {
    BodyDesc desc;
    desc.id = BodyId{101, next_counter++};
    desc.type = type;
    desc.position = position;
    desc.shape = handle;
    desc.collider_half_extents = half;
    desc.persistent = persistent;
    REQUIRE(world->register_body(desc).ok());
    return desc.id;
  }
};

ShapeDesc box31(float hx, float hy, float hz) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Box;
  desc.half_extents = wf::Vec3{hx, hy, hz};
  return desc;
}

std::vector<BodyId> build_pile31(Sim31& sim, int boxes) {
  REQUIRE(sim.world->activate_region(w::ChunkCoord{0, 0}).ok());
  ShapeDesc plane;
  plane.kind = ShapeKind::Plane;
  plane.plane_normal = wf::Vec3{0.0f, 1.0f, 0.0f};
  plane.plane_offset = 0.0f;
  BodyDesc ground;
  ground.id = BodyId{0xFFFF0000ull,
                     static_cast<std::uint64_t>((0 + 100) * 1000 +
                                                (0 + 100))};
  ground.type = BodyType::Static;
  ground.position = w::WorldPosition{250.0, 0.0, 250.0};
  ground.shape = sim.shape(plane);
  ground.collider_half_extents = wf::Vec3{250.0f, 1.0f, 250.0f};
  ground.persistent = false;
  REQUIRE(sim.world->register_body(ground).ok());
  REQUIRE(sim.world->mark_region_static_ready(w::ChunkCoord{0, 0})
              .ok());
  const ShapeHandle box = sim.shape(box31(0.5f, 0.5f, 0.5f));
  const ShapeHandle wall = sim.shape(box31(0.25f, 2.0f, 6.0f));
  sim.add(BodyType::Static, w::WorldPosition{244.0, 2.0, 250.0},
          wall, wf::Vec3{0.25f, 2.0f, 6.0f}, false);
  sim.add(BodyType::Static, w::WorldPosition{256.0, 2.0, 250.0},
          wall, wf::Vec3{0.25f, 2.0f, 6.0f}, false);
  std::vector<BodyId> ids;
  int placed = 0;
  for (int layer = 0; placed < boxes; ++layer) {
    for (int ix = 0; ix < 6 && placed < boxes; ++ix) {
      for (int iz = 0; iz < 4 && placed < boxes; ++iz) {
        ids.push_back(sim.add(
            BodyType::Dynamic,
            w::WorldPosition{247.5 + ix * 1.05, 0.6 + layer * 1.05,
                             248.5 + iz * 1.05},
            box, wf::Vec3{0.5f, 0.5f, 0.5f}));
        ++placed;
      }
    }
  }
  return ids;
}

std::uint64_t state_hash31(Sim31& sim, std::vector<BodyId> ids) {
  std::sort(ids.begin(), ids.end(),
            [](BodyId a, BodyId b) {
              return a.high != b.high ? a.high < b.high
                                      : a.low < b.low;
            });
  std::uint64_t hash = 1469598103934665603ull;
  auto mix = [&](const void* data, std::size_t size) {
    const auto* bytes = static_cast<const std::uint8_t*>(data);
    for (std::size_t i = 0; i < size; ++i) {
      hash ^= bytes[i];
      hash *= 1099511628211ull;
    }
  };
  for (BodyId id : ids) {
    auto s = sim.world->body_state(id);
    REQUIRE(s.ok());
    mix(&s.value().position.x, sizeof(double));
    mix(&s.value().position.y, sizeof(double));
    mix(&s.value().position.z, sizeof(double));
    mix(&s.value().linear_velocity.x, sizeof(float));
    mix(&s.value().linear_velocity.y, sizeof(float));
    mix(&s.value().linear_velocity.z, sizeof(float));
    const std::uint8_t sleeping = s.value().sleeping ? 1 : 0;
    mix(&sleeping, 1);
  }
  return hash;
}

struct Paired31 {
  double ratio_p50 = 0;       // gate estimator: P50(B)/P50(A)
  double ratio_paired = 0;    // median of per-step B/A
  double p50_a = 0, p50_b = 0;
  double mean_a = 0, mean_b = 0;
  std::uint64_t hash_a = 0, hash_b = 0;
  long minor_delta = 0;
};

// One paired repetition: two identical worlds, 600
// lockstep steps. alternate=true alternates AB/BA
// arm order per step (p3 v2 protocol); alternate=
// false with a_first=true is the exact fixed-order
// gate shape. Ratio is always B/A; both estimators
// are computed from the identical sample arrays.
Paired31 paired31(ObservatoryLevel level_a,
                  ObservatoryLevel level_b, bool a_first,
                  bool alternate = true) {
  Sim31 a(level_a);
  Sim31 b(level_b);
  const auto ids_a = build_pile31(a, 60);
  const auto ids_b = build_pile31(b, 60);
  std::vector<double> a_times, b_times;
  const long minor0 = minor_faults_31();
  for (int i = 0; i < 600; ++i) {
    const bool a_first_now =
        alternate ? ((i % 2 == 0) == a_first) : a_first;
    if (a_first_now) {
      auto t0 = std::chrono::steady_clock::now();
      a.world->step_once();
      auto t1 = std::chrono::steady_clock::now();
      b.world->step_once();
      auto t2 = std::chrono::steady_clock::now();
      a_times.push_back(
          std::chrono::duration<double, std::milli>(t1 - t0)
              .count());
      b_times.push_back(
          std::chrono::duration<double, std::milli>(t2 - t1)
              .count());
    } else {
      auto t0 = std::chrono::steady_clock::now();
      b.world->step_once();
      auto t1 = std::chrono::steady_clock::now();
      a.world->step_once();
      auto t2 = std::chrono::steady_clock::now();
      b_times.push_back(
          std::chrono::duration<double, std::milli>(t1 - t0)
              .count());
      a_times.push_back(
          std::chrono::duration<double, std::milli>(t2 - t1)
              .count());
    }
  }
  Paired31 out;
  out.p50_a = median31(a_times);
  out.p50_b = median31(b_times);
  out.mean_a = mean31(a_times);
  out.mean_b = mean31(b_times);
  out.ratio_p50 = out.p50_b / out.p50_a;
  std::vector<double> paired;
  for (std::size_t i = 0; i < a_times.size(); ++i)
    paired.push_back(b_times[i] / a_times[i]);
  out.ratio_paired = median31(paired);
  out.hash_a = state_hash31(a, ids_a);
  out.hash_b = state_hash31(b, ids_b);
  out.minor_delta = minor_faults_31() - minor0;
  return out;
}

double thread_cpu_ms31() {
#if defined(__linux__)
  timespec ts{};
  clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
  return static_cast<double>(ts.tv_sec) * 1000.0 +
         static_cast<double>(ts.tv_nsec) / 1.0e6;
#else
  return -1.0;
#endif
}

struct Rusage31 {
  long voluntary = -1;
  long involuntary = -1;
  long minor_faults = -1;
};

Rusage31 rusage_thread31() {
  Rusage31 out;
#if defined(__linux__)
  rusage ru{};
  if (getrusage(RUSAGE_THREAD, &ru) == 0) {
    out.voluntary = ru.ru_nvcsw;
    out.involuntary = ru.ru_nivcsw;
    out.minor_faults = ru.ru_minflt;
  }
#endif
  return out;
}

double percentile31(std::vector<double> v, double q) {
  std::sort(v.begin(), v.end());
  const std::size_t i = static_cast<std::size_t>(
      q * static_cast<double>(v.size() - 1));
  return v[i];
}

double corr31(const std::vector<double>& x,
              const std::vector<double>& y) {
  if (x.size() != y.size() || x.size() < 3) return 0.0;
  const double mx = mean31(x);
  const double my = mean31(y);
  double sxy = 0, sxx = 0, syy = 0;
  for (std::size_t i = 0; i < x.size(); ++i) {
    sxy += (x[i] - mx) * (y[i] - my);
    sxx += (x[i] - mx) * (x[i] - mx);
    syy += (y[i] - my) * (y[i] - my);
  }
  if (sxx <= 0 || syy <= 0) return 0.0;
  return sxy / std::sqrt(sxx * syy);
}

// Observatory at the exact B26/B27 sizes: full ring
// (600 records, wrapped) and full anomaly ring (256).
std::unique_ptr<PhysicsObservatory> make_full_observatory31() {
  auto obs_ptr = std::make_unique<PhysicsObservatory>(
      ObservatoryLevel::Full);
  PhysicsObservatory& obs = *obs_ptr;
  for (std::uint64_t step = 0; step < 900; ++step) {
    PhysicsStepRecord rec;
    rec.step_index = step;
    for (std::size_t s = 0; s < kPhysicsStageCount; ++s)
      rec.stage_ms[s] = 0.1 + 0.01 * static_cast<double>(s);
    rec.bodies_total = 257;
    rec.bodies_awake = 128;
    obs.record_step(rec);
  }
  for (int i = 0; i < 256; ++i) {
    obs.record_anomaly(AnomalyKind::VelocityClamp,
                       static_cast<std::uint64_t>(i), BodyId{1},
                       wf::world::ChunkCoord{0, 0}, 0, 1);
  }
  return obs_ptr;
}

struct Samples31 {
  std::vector<double> wall;
  std::vector<double> cpu;
  std::vector<double> ctx_invol;
  std::vector<double> minor;
};

// One measured sample in the exact B27 window shape:
// cpu0, wall0, body, wall1, cpu1; rusage deltas span
// the same window (getrusage itself is outside the
// cpu window, before cpu0 / after cpu1).
template <typename Body>
void sample31(Samples31& out, Body&& body) {
  const Rusage31 r0 = rusage_thread31();
  const double cpu0 = thread_cpu_ms31();
  const auto wall0 = std::chrono::steady_clock::now();
  body();
  const auto wall1 = std::chrono::steady_clock::now();
  const double cpu1 = thread_cpu_ms31();
  const Rusage31 r1 = rusage_thread31();
  out.wall.push_back(
      std::chrono::duration<double, std::milli>(wall1 - wall0)
          .count());
  out.cpu.push_back(cpu1 - cpu0);
  out.ctx_invol.push_back(
      static_cast<double>(r1.involuntary - r0.involuntary));
  out.minor.push_back(
      static_cast<double>(r1.minor_faults - r0.minor_faults));
}

void print_samples31(const char* tag, const Samples31& s) {
  std::vector<double> wait;
  for (std::size_t i = 0; i < s.wall.size(); ++i)
    wait.push_back(s.wall[i] - s.cpu[i]);
  const double cpu_max =
      *std::max_element(s.cpu.begin(), s.cpu.end());
  std::size_t cpu_over5 = 0;
  double minor_at_cpu_max = 0, ctx_at_cpu_max = 0;
  for (std::size_t i = 0; i < s.cpu.size(); ++i) {
    if (s.cpu[i] >= 5.0) ++cpu_over5;
    if (s.cpu[i] == cpu_max) {
      minor_at_cpu_max = s.minor[i];
      ctx_at_cpu_max = s.ctx_invol[i];
    }
  }
  std::printf(
      "SNAP31 %s n=%zu loadavg1=%.2f "
      "wall mean=%.5f p95=%.5f p99=%.5f max=%.5f "
      "cpu mean=%.5f p95=%.5f p99=%.5f max=%.5f "
      "wait mean=%.5f p99=%.5f max=%.5f "
      "cpu_over5=%zu minor_total=%.0f minor_at_cpu_max=%.0f "
      "ctx_invol_total=%.0f ctx_at_cpu_max=%.0f "
      "corr_cpu_minor=%.3f corr_cpu_ctx=%.3f\n",
      tag, s.cpu.size(), loadavg1_31(), mean31(s.wall),
      percentile31(s.wall, 0.95), percentile31(s.wall, 0.99),
      *std::max_element(s.wall.begin(), s.wall.end()),
      mean31(s.cpu), percentile31(s.cpu, 0.95),
      percentile31(s.cpu, 0.99), cpu_max, mean31(wait),
      percentile31(wait, 0.99),
      *std::max_element(wait.begin(), wait.end()), cpu_over5,
      std::accumulate(s.minor.begin(), s.minor.end(), 0.0),
      minor_at_cpu_max,
      std::accumulate(s.ctx_invol.begin(), s.ctx_invol.end(),
                      0.0),
      ctx_at_cpu_max, corr31(s.cpu, s.minor),
      corr31(s.cpu, s.ctx_invol));
}

// Component bodies. Sizes mirror snapshot(): records
// 600 x sizeof(PhysicsStepRecord), anomaly events
// 256 x sizeof(AnomalyEvent), percentile values
// kPhysicsStageCount x 600 doubles nth_element x3.
struct Components31 {
  std::vector<PhysicsStepRecord> src_records;
  std::vector<AnomalyEvent> src_events;
  std::vector<PhysicsStepRecord> reuse_records;
  std::vector<AnomalyEvent> reuse_events;
  std::uint64_t sink = 0;
  Components31()
      : src_records(kObservatoryRingCapacity),
        src_events(kAnomalyEventRingCapacity) {
    for (std::size_t i = 0; i < src_records.size(); ++i) {
      src_records[i].step_index = i;
      for (std::size_t s = 0; s < kPhysicsStageCount; ++s)
        src_records[i].stage_ms[s] =
            0.1 + 0.01 * static_cast<double>(s) +
            0.0001 * static_cast<double>(i % 7);
    }
    reuse_records.reserve(kObservatoryRingCapacity);
    reuse_events.reserve(kAnomalyEventRingCapacity);
  }
};

template <typename Make, typename Play>
void rejection_then_legal31(Make make, Play play) {
  auto s = make();
  play(s);
  const std::string save = s.serialize_save();
  const auto hash = s.state_hash();
  REQUIRE(!s.load_save(save + " garbage").ok());
  REQUIRE(s.state_hash() == hash);
  REQUIRE(!s.load_save(save.substr(0, save.size() / 3)).ok());
  REQUIRE(s.state_hash() == hash);
  play(s);
  REQUIRE(s.load_save(save).ok());
  REQUIRE(s.state_hash() == hash);
}

struct Hog31 {
  std::atomic<bool> stop{false};
  std::atomic<std::uint64_t> sink{0};
  std::vector<std::thread> threads;
  void start(int n) {
    for (int i = 0; i < n; ++i) {
      threads.emplace_back([this] {
        std::uint64_t x = 0;
        while (!stop.load(std::memory_order_relaxed)) {
          for (int k = 0; k < 100000; ++k)
            x += static_cast<std::uint64_t>(k);
        }
        sink.fetch_add(x, std::memory_order_relaxed);
      });
    }
  }
  void join() {
    stop.store(true, std::memory_order_relaxed);
    for (auto& t : threads) t.join();
    threads.clear();
  }
};

}  // namespace

TEST_CASE("b31 snapshot cpu decomposition idle",
          "[framework][b31]") {
  std::printf(
      "SNAP31 sizes record_bytes=%zu records_total=%zu "
      "event_bytes=%zu events_total=%zu stages=%zu "
      "loadavg1=%.2f\n",
      sizeof(PhysicsStepRecord),
      sizeof(PhysicsStepRecord) * kObservatoryRingCapacity,
      sizeof(AnomalyEvent),
      sizeof(AnomalyEvent) * kAnomalyEventRingCapacity,
      kPhysicsStageCount, loadavg1_31());
  Components31 comp;
  auto obs_ptr = make_full_observatory31();
  PhysicsObservatory& obs = *obs_ptr;
  const MemoryReport memory{};
  const ShapeCookObservability cook{};
  const RegionObservability regions{};
  const int n = 200;
  // Warm-up printed, not dropped silently.
  {
    Samples31 warm;
    for (int i = 0; i < 20; ++i)
      sample31(warm, [&] {
        auto snap = obs.snapshot(memory, cook, regions, {});
        REQUIRE(snap.ok());
      });
    print_samples31("idle_warmup20_snapshot", warm);
  }
  Samples31 empty;
  for (int i = 0; i < n; ++i) sample31(empty, [] {});
  print_samples31("idle_empty_window", empty);
  Samples31 churn;
  for (int i = 0; i < n; ++i) {
    sample31(churn, [&] {
      std::vector<PhysicsStepRecord> records;
      records.reserve(kObservatoryRingCapacity);
      records.insert(records.end(), comp.src_records.begin(),
                     comp.src_records.end());
      std::vector<AnomalyEvent> events;
      events.reserve(kAnomalyEventRingCapacity);
      events.insert(events.end(), comp.src_events.begin(),
                    comp.src_events.end());
      comp.sink += records.size() + events.size();
    });  // destruction inside window: full churn
  }
  print_samples31("idle_alloc_copy_destroy", churn);
  Samples31 b27shape;
  for (int i = 0; i < n; ++i) {
    std::vector<PhysicsStepRecord> records;
    std::vector<AnomalyEvent> events;
    sample31(b27shape, [&] {
      records.reserve(kObservatoryRingCapacity);
      records.insert(records.end(), comp.src_records.begin(),
                     comp.src_records.end());
      events.reserve(kAnomalyEventRingCapacity);
      events.insert(events.end(), comp.src_events.begin(),
                    comp.src_events.end());
      comp.sink += records.size() + events.size();
    });  // destruction outside window: B27 shape
  }
  print_samples31("idle_alloc_copy_b27shape", b27shape);
  Samples31 reuse;
  for (int i = 0; i < n; ++i) {
    sample31(reuse, [&] {
      comp.reuse_records.clear();
      comp.reuse_records.insert(comp.reuse_records.end(),
                                comp.src_records.begin(),
                                comp.src_records.end());
      comp.reuse_events.clear();
      comp.reuse_events.insert(comp.reuse_events.end(),
                               comp.src_events.begin(),
                               comp.src_events.end());
      comp.sink += comp.reuse_records.size();
    });
  }
  print_samples31("idle_prealloc_reuse_copy", reuse);
  Samples31 pct;
  for (int i = 0; i < n; ++i) {
    sample31(pct, [&] {
      for (std::size_t stage = 0; stage < kPhysicsStageCount;
           ++stage) {
        std::vector<double> values;
        values.reserve(comp.src_records.size());
        for (const auto& rec : comp.src_records)
          values.push_back(rec.stage_ms[stage]);
        for (double p : {50.0, 95.0, 99.0}) {
          const std::size_t index = static_cast<std::size_t>(
              std::ceil(p / 100.0 *
                        static_cast<double>(values.size()))) -
              1;
          std::nth_element(values.begin(),
                           values.begin() +
                               static_cast<std::ptrdiff_t>(index),
                           values.end());
          comp.sink += static_cast<std::uint64_t>(values[index] *
                                                  1000.0);
        }
      }
    });
  }
  print_samples31("idle_percentile_replica", pct);
  Samples31 full;
  for (int i = 0; i < n; ++i) {
    sample31(full, [&] {
      auto snap = obs.snapshot(memory, cook, regions, {});
      REQUIRE(snap.ok());
      REQUIRE(snap.value().window_steps ==
              kObservatoryRingCapacity);
      REQUIRE(snap.value().anomaly_events.size() ==
              kAnomalyEventRingCapacity);
    });
  }
  print_samples31("idle_full_snapshot", full);
  std::printf("SNAP31 idle sink=%llu\n",
              static_cast<unsigned long long>(comp.sink));
  // Original bound re-verified at idle, same number:
  // thread CPU work of one snapshot < 5ms, mean < 1ms
  // (identical to the b27 idle assertion).
  REQUIRE(*std::max_element(full.cpu.begin(), full.cpu.end()) <
          5.0);
  REQUIRE(mean31(full.cpu) < 1.0);
  // Instrumentation floor: empty window CPU is orders
  // below the bound, so window overhead cannot explain
  // an 8-11ms cpu_max.
  REQUIRE(mean31(empty.cpu) < 0.05);
}

TEST_CASE("b31 snapshot cpu decomposition contention diagnostic",
          "[framework][b31]") {
  Components31 comp;
  auto obs_ptr = make_full_observatory31();
  PhysicsObservatory& obs = *obs_ptr;
  const MemoryReport memory{};
  const ShapeCookObservability cook{};
  const RegionObservability regions{};
  for (int i = 0; i < 20; ++i) {
    auto snap = obs.snapshot(memory, cook, regions, {});
    REQUIRE(snap.ok());
  }
  Hog31 hog;
  hog.start(8);
  const auto run_timed = [&](const char* tag, auto&& body) {
    Samples31 s;
    const auto deadline = std::chrono::steady_clock::now() +
                          std::chrono::seconds(3);
    while (std::chrono::steady_clock::now() < deadline)
      sample31(s, body);
    print_samples31(tag, s);
    return s;
  };
  const Samples31 empty = run_timed("hog_empty_window", [] {});
  const Samples31 churn =
      run_timed("hog_alloc_copy_destroy", [&] {
        std::vector<PhysicsStepRecord> records;
        records.reserve(kObservatoryRingCapacity);
        records.insert(records.end(), comp.src_records.begin(),
                       comp.src_records.end());
        std::vector<AnomalyEvent> events;
        events.reserve(kAnomalyEventRingCapacity);
        events.insert(events.end(), comp.src_events.begin(),
                      comp.src_events.end());
        comp.sink += records.size() + events.size();
      });
  const Samples31 reuse =
      run_timed("hog_prealloc_reuse_copy", [&] {
        comp.reuse_records.clear();
        comp.reuse_records.insert(comp.reuse_records.end(),
                                  comp.src_records.begin(),
                                  comp.src_records.end());
        comp.reuse_events.clear();
        comp.reuse_events.insert(comp.reuse_events.end(),
                                 comp.src_events.begin(),
                                 comp.src_events.end());
        comp.sink += comp.reuse_records.size();
      });
  const Samples31 pct =
      run_timed("hog_percentile_replica", [&] {
        for (std::size_t stage = 0; stage < kPhysicsStageCount;
             ++stage) {
          std::vector<double> values;
          values.reserve(comp.src_records.size());
          for (const auto& rec : comp.src_records)
            values.push_back(rec.stage_ms[stage]);
          for (double p : {50.0, 95.0, 99.0}) {
            const std::size_t index = static_cast<std::size_t>(
                std::ceil(p / 100.0 *
                          static_cast<double>(values.size()))) -
                1;
            std::nth_element(
                values.begin(),
                values.begin() + static_cast<std::ptrdiff_t>(index),
                values.end());
            comp.sink += static_cast<std::uint64_t>(
                values[index] * 1000.0);
          }
        }
      });
  const Samples31 full =
      run_timed("hog_full_snapshot", [&] {
        auto snap = obs.snapshot(memory, cook, regions, {});
        REQUIRE(snap.ok());
        REQUIRE(snap.value().window_steps ==
                kObservatoryRingCapacity);
      });
  hog.join();
  std::printf(
      "SNAP31 hog sink=%llu empty_cpu_max=%.5f "
      "churn_cpu_max=%.5f reuse_cpu_max=%.5f "
      "pct_cpu_max=%.5f full_cpu_max=%.5f bound=5.0 "
      "diagnostic_only=1 original_b27_assertion_unchanged=1\n",
      static_cast<unsigned long long>(comp.sink),
      *std::max_element(empty.cpu.begin(), empty.cpu.end()),
      *std::max_element(churn.cpu.begin(), churn.cpu.end()),
      *std::max_element(reuse.cpu.begin(), reuse.cpu.end()),
      *std::max_element(pct.cpu.begin(), pct.cpu.end()),
      *std::max_element(full.cpu.begin(), full.cpu.end()));
}

namespace {

// Expanded-sample config: reps repetitions of the B30
// paired protocol; bias/variance/repeatability over
// per-rep estimator values. Median-of-3 gate-rule
// batches are consecutive rep triples.
struct Config31 {
  std::vector<Paired31> reps;
  std::vector<double> old_vals;
  std::vector<double> v2_vals;
};

double std31(const std::vector<double>& v) {
  const double m = mean31(v);
  double acc = 0;
  for (double x : v) acc += (x - m) * (x - m);
  return std::sqrt(acc / static_cast<double>(v.size()));
}

Config31 run_config31(const char* name, ObservatoryLevel la,
                      ObservatoryLevel lb, int reps) {
  Config31 cfg;
  for (int rep = 0; rep < reps; ++rep) {
    Paired31 r = paired31(la, lb, true, true);
    cfg.old_vals.push_back(r.ratio_p50);
    cfg.v2_vals.push_back(r.ratio_paired);
    std::printf(
        "O3B31 %s rep=%d ratio_p50=%.5f ratio_paired=%.5f "
        "p50_a_ms=%.4f p50_b_ms=%.4f minor_delta=%ld "
        "hash_eq=%d loadavg1=%.2f\n",
        name, rep, r.ratio_p50, r.ratio_paired, r.p50_a,
        r.p50_b, r.minor_delta, r.hash_a == r.hash_b ? 1 : 0,
        loadavg1_31());
    cfg.reps.push_back(r);
  }
  const auto stats = [&](const char* est,
                         const std::vector<double>& v) {
    std::vector<double> batches;
    for (std::size_t i = 0; i + 2 < v.size(); i += 3)
      batches.push_back(median31({v[i], v[i + 1], v[i + 2]}));
    std::printf(
        "O3B31 %s %s n=%zu median=%.5f mean=%.5f std=%.5f "
        "iqr=%.5f min=%.5f max=%.5f bias_vs_1=%.5f "
        "median_of_3_batches=",
        name, est, v.size(), median31(v), mean31(v), std31(v),
        percentile31(v, 0.75) - percentile31(v, 0.25),
        *std::min_element(v.begin(), v.end()),
        *std::max_element(v.begin(), v.end()), median31(v) - 1.0);
    for (double b : batches) std::printf("%.5f,", b);
    std::printf(" bound=1.01\n");
    return batches;
  };
  stats("old", cfg.old_vals);
  stats("v2", cfg.v2_vals);
  return cfg;
}

}  // namespace

TEST_CASE("b31 o3 v2 candidate expanded sample acceptance",
          "[framework][b31]") {
  std::printf("O3B31 start loadavg1=%.2f\n", loadavg1_31());
  const Config31 gate = run_config31(
      "alt_gate_off_full", ObservatoryLevel::Off,
      ObservatoryLevel::Full, 9);
  for (const auto& r : gate.reps) REQUIRE(r.hash_a == r.hash_b);
  REQUIRE(median31(gate.old_vals) <= 1.01);
  REQUIRE(median31(gate.v2_vals) <= 1.01);
  const Config31 null_off = run_config31(
      "alt_null_off_off", ObservatoryLevel::Off,
      ObservatoryLevel::Off, 9);
  for (const auto& r : null_off.reps)
    REQUIRE(r.hash_a == r.hash_b);
  REQUIRE(median31(null_off.old_vals) <= 1.01);
  REQUIRE(median31(null_off.v2_vals) <= 1.01);
  std::printf(
      "O3B31 summary gate_old_median=%.5f gate_v2_median=%.5f "
      "null_old_median=%.5f null_v2_median=%.5f bound=1.01 "
      "gate_estimator_switched=0\n",
      median31(gate.old_vals), median31(gate.v2_vals),
      median31(null_off.old_vals), median31(null_off.v2_vals));
}

TEST_CASE("b31 o3 v2 candidate contention expanded diagnostic",
          "[framework][b31]") {
  Hog31 hog;
  hog.start(8);
  const Config31 gate = run_config31(
      "hog8_alt_gate_off_full", ObservatoryLevel::Off,
      ObservatoryLevel::Full, 6);
  const Config31 null_off = run_config31(
      "hog8_alt_null_off_off", ObservatoryLevel::Off,
      ObservatoryLevel::Off, 6);
  hog.join();
  for (const auto& r : gate.reps) REQUIRE(r.hash_a == r.hash_b);
  for (const auto& r : null_off.reps)
    REQUIRE(r.hash_a == r.hash_b);
  std::printf(
      "O3B31 hog summary gate_old_median=%.5f "
      "gate_v2_median=%.5f null_old_median=%.5f "
      "null_v2_median=%.5f bound=1.01 diagnostic_only=1 "
      "gate_estimator_switched=0\n",
      median31(gate.old_vals), median31(gate.v2_vals),
      median31(null_off.old_vals), median31(null_off.v2_vals));
}

TEST_CASE("b31 seven-carrier rejection-legal pause-equivalence lifecycle",
          "[framework][b31]") {
  rejection_then_legal31(
      [] {
        return Platformer2dSession::create(platformer2d_default_level())
            .value();
      },
      [](Platformer2dSession& s) {
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(1.0, f == 10).ok());
      });
  rejection_then_legal31(
      [] { return ArpgSession::create(arpg_default_level()).value(); },
      [](ArpgSession& s) {
        for (int f = 0; f < 60; ++f)
          REQUIRE(s.frame(0.0, 1.0, f % 20 == 0).ok());
      });
  rejection_then_legal31(
      [] { return Full3dSession::create(full3d_default_level()).value(); },
      [](Full3dSession& s) {
        Full3dInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal31(
      [] { return FpsTpsSession::create(fpstps_default_level()).value(); },
      [](FpsTpsSession& s) {
        FpsTpsInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal31(
      [] { return RtsTdSession::create(rtstd_default_td_level()).value(); },
      [](RtsTdSession& s) {
        for (int f = 0; f < 120; ++f) REQUIRE(s.frame().ok());
      });
  rejection_then_legal31(
      [] { return GalVnSession::create(galvn_default_story()).value(); },
      [](GalVnSession& s) {
        for (int f = 0; f < 3; ++f) {
          if (s.node().kind == GalVnNodeKind::Choice)
            REQUIRE(s.choose(0).ok());
          else
            REQUIRE(s.advance().ok());
        }
      });
  {
    RpgWorld world;
    REQUIRE(world.create_player().ok());
    QuestDef q;
    q.id = "b31_quest";
    q.title = "B31";
    q.giver_npc = "innkeeper";
    q.objective_target = 3;
    q.reward_gold = 10;
    REQUIRE(world.define_quest(q).ok());
    REQUIRE(world.accept_quest("b31_quest").ok());
    REQUIRE(world.advance_quest("b31_quest", 1).ok());
    const std::string save = world.serialize();
    REQUIRE(!world.deserialize(save + " garbage").ok());
    REQUIRE(world.serialize() == save);
    REQUIRE(world.advance_quest("b31_quest", 1).ok());
    REQUIRE(world.deserialize(save).ok());
    REQUIRE(world.serialize() == save);
  }
  {
    auto paused = RtsTdSession::create(rtstd_default_rts_level()).value();
    auto direct = RtsTdSession::create(rtstd_default_rts_level()).value();
    for (auto* s : {&paused, &direct}) {
      REQUIRE(s->select_box(0.0, 0.0, 32.0, 24.0).value() > 0);
      REQUIRE(s->issue_order(RtsTdOrderKind::AttackMove, 28.5, 11.5).ok());
      for (int f = 0; f < 31; ++f) REQUIRE(s->frame().ok());
    }
    REQUIRE(paused.frame(true).ok());
    REQUIRE(paused.paused());
    const auto frozen = paused.state_hash();
    for (int f = 0; f < 100; ++f) REQUIRE(paused.frame().ok());
    REQUIRE(paused.state_hash() == frozen);
    REQUIRE(paused.frame(true).ok());
    REQUIRE(!paused.paused());
    for (int f = 0; f < 90; ++f) {
      REQUIRE(paused.frame().ok());
      REQUIRE(direct.frame().ok());
    }
    REQUIRE(paused.state_hash() == direct.state_hash());
    std::printf("PAUSE31 rts equivalence hash_match=1\n");
  }
  {
    auto paused = FpsTpsSession::create(fpstps_default_level()).value();
    auto direct = FpsTpsSession::create(fpstps_default_level()).value();
    FpsTpsInput in;
    in.move_z = 1.0;
    for (int f = 0; f < 31; ++f) {
      REQUIRE(paused.frame(in).ok());
      REQUIRE(direct.frame(in).ok());
    }
    FpsTpsInput pause;
    pause.pause_toggle = true;
    REQUIRE(paused.frame(pause).ok());
    const auto frozen = paused.state_hash();
    for (int f = 0; f < 100; ++f) REQUIRE(paused.frame(in).ok());
    REQUIRE(paused.state_hash() == frozen);
    REQUIRE(paused.frame(pause).ok());
    for (int f = 0; f < 60; ++f) {
      REQUIRE(paused.frame(in).ok());
      REQUIRE(direct.frame(in).ok());
    }
    REQUIRE(paused.state_hash() == direct.state_hash());
    std::printf("PAUSE31 fps equivalence hash_match=1\n");
  }
  {
    BoneBufferAllocator alloc(65536);
    Skeleton skel;
    skel.joint_names = {"root", "elbow", "tip"};
    skel.parents = {-1, 0, 1};
    skel.bind_pose = {JointPose{}, JointPose{}, JointPose{}};
    skel.bind_pose[1].translation = {1, 0, 0};
    skel.bind_pose[2].translation = {1, 0, 0};
    std::vector<std::uint8_t> packed;
    REQUIRE(pack_bone_buffer(skel, skel.bind_pose, &packed).ok());
    auto a = alloc.allocate(3);
    REQUIRE(a.ok());
    REQUIRE(alloc.write(a.value(), packed).ok());
    REQUIRE(alloc.release(a.value()).ok());
    const auto allocs = alloc.allocations();
    const auto releases = alloc.releases();
    REQUIRE(!alloc.release(a.value()).ok());
    REQUIRE(!alloc.write(a.value(), packed).ok());
    REQUIRE(alloc.allocations() == allocs);
    REQUIRE(alloc.releases() == releases);
    REQUIRE(alloc.live_segments() == 0);
    auto b = alloc.allocate(3);
    REQUIRE(b.ok());
    REQUIRE(b.value().offset == a.value().offset);
    REQUIRE(b.value().generation != a.value().generation);
    std::vector<std::uint8_t> other = packed;
    other[0] ^= 0xFF;
    REQUIRE(!alloc.write(a.value(), other).ok());
    REQUIRE(alloc.write(b.value(), packed).ok());
    REQUIRE(alloc.live_segments() == 1);
    REQUIRE(alloc.allocations() == alloc.releases() + 1);
    std::printf("LIFE31 stale_doublefree_gate=1 accounting_unchanged=1\n");
  }
}
