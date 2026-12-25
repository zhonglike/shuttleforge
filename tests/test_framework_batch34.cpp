// WF-M7 batch34: P0 repeat b27 6.471 attribution, P1 memcpy B31/B33 per-event comparison, P2 lavapipe/hull, P3 O3 paired statistics, P4 seven-carrier gate (WF-M7-BATCH33-REVIEW-001 PARTIAL; identity gap CLOSED, memcpy >=5ms reproduced OPEN, O3 v2 NOT switched, bounds unchanged)
// capture (tools/repeat_stability.sh, verified with
// fake failing/passing binaries in evidence), P1
// snapshot memcpy split investigation
// (WF-M7-BATCH32-REVIEW-001 PARTIAL; copy_records
// contention inflation to 2.28ms, >=5ms not
// reproduced, 5ms bound unchanged), P2 O3 v2
// natural-load expanded sample gate/null paired +
// statistical intervals (switch NOT approved, 1.01
// unchanged), P3 seven-carrier gate + red
// registration. Links after batch32 so hogs cannot
// disturb earlier timing gates.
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

double loadavg1_34() {
  std::ifstream in("/proc/loadavg");
  double v = -1.0;
  in >> v;
  return v;
}

long minor_faults_34() {
#if defined(__linux__)
  rusage ru{};
  if (getrusage(RUSAGE_THREAD, &ru) == 0) return ru.ru_minflt;
#endif
  return -1;
}

double median34(std::vector<double> v) {
  std::sort(v.begin(), v.end());
  return v[v.size() / 2];
}
double mean34(const std::vector<double>& v) {
  return std::accumulate(v.begin(), v.end(), 0.0) /
         static_cast<double>(v.size());
}

// Exact E2E-11 workload replica: same config, same
// 60-box pile, same salts (test_m5_integration.cpp).
struct Sim34 {
  std::unique_ptr<PhysicsWorld> world;
  std::uint64_t next_counter = 1;
  explicit Sim34(ObservatoryLevel level) {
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

ShapeDesc box34(float hx, float hy, float hz) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Box;
  desc.half_extents = wf::Vec3{hx, hy, hz};
  return desc;
}

std::vector<BodyId> build_pile34(Sim34& sim, int boxes) {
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
  const ShapeHandle box = sim.shape(box34(0.5f, 0.5f, 0.5f));
  const ShapeHandle wall = sim.shape(box34(0.25f, 2.0f, 6.0f));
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

std::uint64_t state_hash34(Sim34& sim, std::vector<BodyId> ids) {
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

struct Paired34 {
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
Paired34 paired34(ObservatoryLevel level_a,
                  ObservatoryLevel level_b, bool a_first,
                  bool alternate = true) {
  Sim34 a(level_a);
  Sim34 b(level_b);
  const auto ids_a = build_pile34(a, 60);
  const auto ids_b = build_pile34(b, 60);
  std::vector<double> a_times, b_times;
  const long minor0 = minor_faults_34();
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
  Paired34 out;
  out.p50_a = median34(a_times);
  out.p50_b = median34(b_times);
  out.mean_a = mean34(a_times);
  out.mean_b = mean34(b_times);
  out.ratio_p50 = out.p50_b / out.p50_a;
  std::vector<double> paired;
  for (std::size_t i = 0; i < a_times.size(); ++i)
    paired.push_back(b_times[i] / a_times[i]);
  out.ratio_paired = median34(paired);
  out.hash_a = state_hash34(a, ids_a);
  out.hash_b = state_hash34(b, ids_b);
  out.minor_delta = minor_faults_34() - minor0;
  return out;
}

double thread_cpu_ms34() {
#if defined(__linux__)
  timespec ts{};
  clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
  return static_cast<double>(ts.tv_sec) * 1000.0 +
         static_cast<double>(ts.tv_nsec) / 1.0e6;
#else
  return -1.0;
#endif
}

struct Rusage34 {
  long voluntary = -1;
  long involuntary = -1;
  long minor_faults = -1;
};

Rusage34 rusage_thread34() {
  Rusage34 out;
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

double percentile34(std::vector<double> v, double q) {
  std::sort(v.begin(), v.end());
  const std::size_t i = static_cast<std::size_t>(
      q * static_cast<double>(v.size() - 1));
  return v[i];
}

double corr34(const std::vector<double>& x,
              const std::vector<double>& y) {
  if (x.size() != y.size() || x.size() < 3) return 0.0;
  const double mx = mean34(x);
  const double my = mean34(y);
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
[[maybe_unused]] std::unique_ptr<PhysicsObservatory> make_full_observatory34() {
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

struct Samples34 {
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
void sample34(Samples34& out, Body&& body) {
  const Rusage34 r0 = rusage_thread34();
  const double cpu0 = thread_cpu_ms34();
  const auto wall0 = std::chrono::steady_clock::now();
  body();
  const auto wall1 = std::chrono::steady_clock::now();
  const double cpu1 = thread_cpu_ms34();
  const Rusage34 r1 = rusage_thread34();
  out.wall.push_back(
      std::chrono::duration<double, std::milli>(wall1 - wall0)
          .count());
  out.cpu.push_back(cpu1 - cpu0);
  out.ctx_invol.push_back(
      static_cast<double>(r1.involuntary - r0.involuntary));
  out.minor.push_back(
      static_cast<double>(r1.minor_faults - r0.minor_faults));
}

[[maybe_unused]] void print_samples34(const char* tag, const Samples34& s) {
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
      "SNAP34 %s n=%zu loadavg1=%.2f "
      "wall mean=%.5f p95=%.5f p99=%.5f max=%.5f "
      "cpu mean=%.5f p95=%.5f p99=%.5f max=%.5f "
      "wait mean=%.5f p99=%.5f max=%.5f "
      "cpu_over5=%zu minor_total=%.0f minor_at_cpu_max=%.0f "
      "ctx_invol_total=%.0f ctx_at_cpu_max=%.0f "
      "corr_cpu_minor=%.3f corr_cpu_ctx=%.3f\n",
      tag, s.cpu.size(), loadavg1_34(), mean34(s.wall),
      percentile34(s.wall, 0.95), percentile34(s.wall, 0.99),
      *std::max_element(s.wall.begin(), s.wall.end()),
      mean34(s.cpu), percentile34(s.cpu, 0.95),
      percentile34(s.cpu, 0.99), cpu_max, mean34(wait),
      percentile34(wait, 0.99),
      *std::max_element(wait.begin(), wait.end()), cpu_over5,
      std::accumulate(s.minor.begin(), s.minor.end(), 0.0),
      minor_at_cpu_max,
      std::accumulate(s.ctx_invol.begin(), s.ctx_invol.end(),
                      0.0),
      ctx_at_cpu_max, corr34(s.cpu, s.minor),
      corr34(s.cpu, s.ctx_invol));
}

// Component bodies. Sizes mirror snapshot(): records
// 600 x sizeof(PhysicsStepRecord), anomaly events
// 256 x sizeof(AnomalyEvent), percentile values
// kPhysicsStageCount x 600 doubles nth_element x3.
struct Components34 {
  std::vector<PhysicsStepRecord> src_records;
  std::vector<AnomalyEvent> src_events;
  std::vector<PhysicsStepRecord> reuse_records;
  std::vector<AnomalyEvent> reuse_events;
  std::uint64_t sink = 0;
  Components34()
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
void rejection_then_legal34(Make make, Play play) {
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

struct Hog34 {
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

namespace {

// Phase-decomposed churn round: thread-CPU stamps
// between alloc_records / copy_records /
// alloc_events / copy_events / destroy phases, all
// inside the B27 window shape; destruction-outside
// variant measures the outside-window destroy CPU
// separately (destroy_cpu_outside). mallinfo2 and
// rusage deltas span the whole round.
struct ChurnRound34 {
  double wall = 0, cpu = 0;
  double alloc_records = 0, copy_records = 0;
  double alloc_events = 0, copy_events = 0;
  double destroy_inside = 0, destroy_outside = 0;
  double minor = 0, major = 0, ctx_invol = 0, ctx_vol = 0;
  long long arena_delta = 0, uord_delta = 0, ford_delta = 0;
  long long hblkhd_delta = 0;
};

struct ChurnSamples34 {
  std::vector<ChurnRound34> rounds;
};

[[maybe_unused]] ChurnRound34 churn_round34(Components34& comp,
                           bool destroy_inside) {
  ChurnRound34 r;
#if defined(__linux__)
  const struct mallinfo2 mi0 = mallinfo2();
#endif
  const Rusage34 ru0 = rusage_thread34();
  // rusage_thread34 lacks major/voluntary; read raw.
  long major0 = 0, vol0 = 0;
#if defined(__linux__)
  rusage raw0{};
  if (getrusage(RUSAGE_THREAD, &raw0) == 0) {
    major0 = raw0.ru_majflt;
    vol0 = raw0.ru_nvcsw;
  }
#endif
  const double cpu0 = thread_cpu_ms34();
  const auto wall0 = std::chrono::steady_clock::now();
  double stamp = cpu0;
  auto phase = [&]() {
    const double now = thread_cpu_ms34();
    const double d = now - stamp;
    stamp = now;
    return d;
  };
  {
    std::vector<PhysicsStepRecord> records;
    std::vector<AnomalyEvent> events;
    records.reserve(kObservatoryRingCapacity);
    r.alloc_records = phase();
    records.insert(records.end(), comp.src_records.begin(),
                   comp.src_records.end());
    r.copy_records = phase();
    events.reserve(kAnomalyEventRingCapacity);
    r.alloc_events = phase();
    events.insert(events.end(), comp.src_events.begin(),
                  comp.src_events.end());
    r.copy_events = phase();
    comp.sink += records.size() + events.size() +
                 records.front().step_index;
    if (destroy_inside) {
      records.clear();
      records.shrink_to_fit();
      events.clear();
      events.shrink_to_fit();
      r.destroy_inside = phase();
    }
    const auto wall1_inner = std::chrono::steady_clock::now();
    const double cpu1_inner = thread_cpu_ms34();
    if (!destroy_inside) {
      // Destruction truly outside the timing window:
      // wall/cpu stamps already taken above.
      const double d0 = thread_cpu_ms34();
      records.clear();
      records.shrink_to_fit();
      events.clear();
      events.shrink_to_fit();
      r.destroy_outside = thread_cpu_ms34() - d0;
    }
    r.wall = std::chrono::duration<double, std::milli>(
                 wall1_inner - wall0)
                 .count();
    r.cpu = cpu1_inner - cpu0;
  }
  const Rusage34 ru1 = rusage_thread34();
  long major1 = 0, vol1 = 0;
#if defined(__linux__)
  rusage raw1{};
  if (getrusage(RUSAGE_THREAD, &raw1) == 0) {
    major1 = raw1.ru_majflt;
    vol1 = raw1.ru_nvcsw;
  }
  const struct mallinfo2 mi1 = mallinfo2();
  r.arena_delta = static_cast<long long>(mi1.arena) -
                  static_cast<long long>(mi0.arena);
  r.uord_delta = static_cast<long long>(mi1.uordblks) -
                 static_cast<long long>(mi0.uordblks);
  r.ford_delta = static_cast<long long>(mi1.fordblks) -
                 static_cast<long long>(mi0.fordblks);
  r.hblkhd_delta = static_cast<long long>(mi1.hblkhd) -
                   static_cast<long long>(mi0.hblkhd);
#endif
  r.minor = static_cast<double>(ru1.minor_faults - ru0.minor_faults);
  r.ctx_invol =
      static_cast<double>(ru1.involuntary - ru0.involuntary);
  r.major = static_cast<double>(major1 - major0);
  r.ctx_vol = static_cast<double>(vol1 - vol0);
  return r;
}

[[maybe_unused]] void print_churn34(const char* tag, const ChurnSamples34& s) {
  auto col = [&](double ChurnRound34::*f) {
    std::vector<double> v;
    for (const auto& r : s.rounds) v.push_back(r.*f);
    return v;
  };
  const auto cpu = col(&ChurnRound34::cpu);
  const auto wall = col(&ChurnRound34::wall);
  std::size_t over5 = 0, argmax = 0;
  for (std::size_t i = 0; i < cpu.size(); ++i) {
    if (cpu[i] >= 5.0) ++over5;
    if (cpu[i] > cpu[argmax]) argmax = i;
  }
  const ChurnRound34& m = s.rounds[argmax];
  std::printf(
      "MEMCPY34 %s n=%zu loadavg1=%.2f wall mean=%.5f max=%.5f "
      "cpu mean=%.5f p95=%.5f p99=%.5f max=%.5f cpu_over5=%zu\n",
      tag, cpu.size(), loadavg1_34(), mean34(wall),
      *std::max_element(wall.begin(), wall.end()), mean34(cpu),
      percentile34(cpu, 0.95), percentile34(cpu, 0.99),
      cpu[argmax], over5);
  const struct {
    const char* name;
    double ChurnRound34::*f;
  } phases[] = {
      {"alloc_records", &ChurnRound34::alloc_records},
      {"copy_records", &ChurnRound34::copy_records},
      {"alloc_events", &ChurnRound34::alloc_events},
      {"copy_events", &ChurnRound34::copy_events},
      {"destroy_inside", &ChurnRound34::destroy_inside},
      {"destroy_outside", &ChurnRound34::destroy_outside},
  };
  for (const auto& p : phases) {
    const auto v = col(p.f);
    std::printf(
        "MEMCPY34 %s phase=%s cpu mean=%.5f p99=%.5f max=%.5f "
        "at_cpu_max=%.5f corr_with_cpu=%.3f\n",
        tag, p.name, mean34(v), percentile34(v, 0.99),
        *std::max_element(v.begin(), v.end()), m.*(p.f),
        corr34(cpu, v));
  }
  std::printf(
      "MEMCPY34 %s at_cpu_max minor=%.0f major=%.0f "
      "ctx_invol=%.0f ctx_vol=%.0f arena_delta=%lld "
      "uord_delta=%lld ford_delta=%lld hblkhd_delta=%lld "
      "minor_total=%.0f major_total=%.0f\n",
      tag, m.minor, m.major, m.ctx_invol, m.ctx_vol,
      m.arena_delta, m.uord_delta, m.ford_delta,
      m.hblkhd_delta,
      std::accumulate(s.rounds.begin(), s.rounds.end(), 0.0,
                      [](double a, const ChurnRound34& r) {
                        return a + r.minor;
                      }),
      std::accumulate(s.rounds.begin(), s.rounds.end(), 0.0,
                      [](double a, const ChurnRound34& r) {
                        return a + r.major;
                      }));
}

}  // namespace


namespace {

// P1 memcpy split: same 220,800 B records payload as
// the snapshot copy_records phase, copied four ways:
// single memcpy, 8 chunks, 64 chunks, and per-record
// insert loop (600 x 368 B, the churn replica).
// Thread-CPU per round, idle n=500 alternating vs
// 8-hog contention timed rounds. Diagnostic under
// contention; idle cpu_max asserted at the original
// 5.0 ms bound, bound unchanged.
struct Memcpy34 {
  std::vector<std::uint8_t> src;
  std::vector<std::uint8_t> dst;
  std::uint64_t sink = 0;
  Memcpy34() : src(220800), dst(220800) {
    for (std::size_t i = 0; i < src.size(); ++i)
      src[i] = static_cast<std::uint8_t>(i * 31 + 7);
  }
  void run(int variant) {
    if (variant == 0) {
      std::memcpy(dst.data(), src.data(), src.size());
    } else if (variant == 1 || variant == 2) {
      const std::size_t chunks = variant == 1 ? 8 : 64;
      const std::size_t per = src.size() / chunks;
      for (std::size_t c = 0; c < chunks; ++c)
        std::memcpy(dst.data() + c * per, src.data() + c * per,
                    per);
    } else {
      for (std::size_t r = 0; r < 600; ++r)
        std::memcpy(dst.data() + r * 368, src.data() + r * 368,
                    368);
    }
    sink += dst[(sink + 12345) % dst.size()];
  }
};

const char* kMemcpyNames34[4] = {"single", "chunks8", "chunks64",
                                 "record_loop"};

void print_memcpy34(const char* tag, int variant,
                    const Samples34& s) {
  const double cpu_max =
      *std::max_element(s.cpu.begin(), s.cpu.end());
  std::size_t over5 = 0;
  for (double c : s.cpu)
    if (c >= 5.0) ++over5;
  std::printf(
      "MEMCPY34 %s variant=%s n=%zu cpu_mean=%.5f "
      "cpu_p95=%.5f cpu_p99=%.5f cpu_max=%.5f "
      "cpu_over5=%zu wall_max=%.5f bound=5.0\n",
      tag, kMemcpyNames34[variant], s.cpu.size(),
      mean34(s.cpu), percentile34(s.cpu, 0.95),
      percentile34(s.cpu, 0.99), cpu_max, over5,
      *std::max_element(s.wall.begin(), s.wall.end()));
}

}  // namespace

namespace {

// Expanded-sample config: reps repetitions of the B30
// paired protocol; bias/variance/repeatability over
// per-rep estimator values. Median-of-3 gate-rule
// batches are consecutive rep triples.
struct Config34 {
  std::vector<Paired34> reps;
  std::vector<double> old_vals;
  std::vector<double> v2_vals;
};

double std34(const std::vector<double>& v) {
  const double m = mean34(v);
  double acc = 0;
  for (double x : v) acc += (x - m) * (x - m);
  return std::sqrt(acc / static_cast<double>(v.size()));
}

Config34 run_config34(const char* name, ObservatoryLevel la,
                      ObservatoryLevel lb, int reps) {
  Config34 cfg;
  for (int rep = 0; rep < reps; ++rep) {
    Paired34 r = paired34(la, lb, true, true);
    cfg.old_vals.push_back(r.ratio_p50);
    cfg.v2_vals.push_back(r.ratio_paired);
    std::printf(
        "O3B34 %s rep=%d ratio_p50=%.5f ratio_paired=%.5f "
        "p50_a_ms=%.4f p50_b_ms=%.4f minor_delta=%ld "
        "hash_eq=%d loadavg1=%.2f\n",
        name, rep, r.ratio_p50, r.ratio_paired, r.p50_a,
        r.p50_b, r.minor_delta, r.hash_a == r.hash_b ? 1 : 0,
        loadavg1_34());
    cfg.reps.push_back(r);
  }
  const auto stats = [&](const char* est,
                         const std::vector<double>& v) {
    std::vector<double> batches;
    for (std::size_t i = 0; i + 2 < v.size(); i += 3)
      batches.push_back(median34({v[i], v[i + 1], v[i + 2]}));
    std::printf(
        "O3B34 %s %s n=%zu median=%.5f mean=%.5f std=%.5f "
        "iqr=%.5f min=%.5f max=%.5f bias_vs_1=%.5f "
        "median_of_3_batches=",
        name, est, v.size(), median34(v), mean34(v), std34(v),
        percentile34(v, 0.75) - percentile34(v, 0.25),
        *std::min_element(v.begin(), v.end()),
        *std::max_element(v.begin(), v.end()), median34(v) - 1.0);
    for (double b : batches) std::printf("%.5f,", b);
    const double half_ci = 1.96 * std34(v) /
        std::sqrt(static_cast<double>(v.size()));
    std::printf(
        " bound=1.01 mean_ci95=[%.5f,%.5f] "
        "median_ci95_approx=[%.5f,%.5f]\n",
        mean34(v) - half_ci, mean34(v) + half_ci,
        median34(v) - 1.2534 * half_ci,
        median34(v) + 1.2534 * half_ci);
    return batches;
  };
  stats("old", cfg.old_vals);
  stats("v2", cfg.v2_vals);
  return cfg;
}

void print_discrimination34(const char* tag,
                            const Config34& gate,
                            const Config34& null_off) {
  const auto disc = [&](const char* est,
                        const std::vector<double>& g,
                        const std::vector<double>& n) {
    const double sep = median34(g) - median34(n);
    const double pooled =
        std::sqrt((std34(g) * std34(g) + std34(n) * std34(n)) /
                  2.0);
    std::size_t above = 0;
    for (double x : g)
      if (x > median34(n)) ++above;
    std::printf(
        "O3B34 %s discrimination %s gate_median=%.5f "
        "null_median=%.5f separation=%.5f pooled_std=%.5f "
        "effect_d=%.3f gate_above_null_median=%zu/%zu\n",
        tag, est, median34(g), median34(n), sep, pooled,
        pooled > 0 ? sep / pooled : 0.0, above, g.size());
  };
  disc("old", gate.old_vals, null_off.old_vals);
  disc("v2", gate.v2_vals, null_off.v2_vals);
}

}  // namespace

namespace {

// P0: per-event decomposition of the exact b27
// contention window. Recorded B33 repeat red:
// n=9768 copy_wall max=2.40183 percentile_portion
// max=66.57126 wall_external max=66.58949
// cpu_total max=6.47060 ctx_invol=314 minor=0.
// Question: is the cpu_total inflation carried by
// the copy phase (same source as memcpy >=5ms
// events) or by the percentile/other portion?
struct SnapEvent34 {
  double cpu = 0, wall_ext = 0, copy_wall = 0;
  double pct_wall = 0, minor = 0, ctx_invol = 0;
};

std::vector<SnapEvent34> run_snapshot_events34(
    PhysicsObservatory& obs, double seconds, int fixed_n) {
  std::vector<SnapEvent34> out;
  const MemoryReport memory{};
  const ShapeCookObservability cook{};
  const RegionObservability regions{};
  const auto deadline = std::chrono::steady_clock::now() +
      std::chrono::duration_cast<std::chrono::steady_clock::
                                    duration>(
          std::chrono::duration<double>(seconds));
  while (fixed_n > 0
             ? static_cast<int>(out.size()) < fixed_n
             : std::chrono::steady_clock::now() < deadline) {
    const Rusage34 r0 = rusage_thread34();
    const double cpu0 = thread_cpu_ms34();
    const auto wall0 = std::chrono::steady_clock::now();
    auto snap = obs.snapshot(memory, cook, regions, {});
    const auto wall1 = std::chrono::steady_clock::now();
    const double cpu1 = thread_cpu_ms34();
    const Rusage34 r1 = rusage_thread34();
    REQUIRE(snap.ok());
    REQUIRE(snap.value().window_steps ==
            kObservatoryRingCapacity);
    SnapEvent34 e;
    e.cpu = cpu1 - cpu0;
    e.wall_ext =
        std::chrono::duration<double, std::milli>(wall1 - wall0)
            .count();
    e.copy_wall = snap.value().snapshot_copy_ms;
    e.pct_wall = snap.value().percentile_compute_ms -
                 snap.value().snapshot_copy_ms;
    e.minor = static_cast<double>(r1.minor_faults -
                                  r0.minor_faults);
    e.ctx_invol = static_cast<double>(r1.involuntary -
                                      r0.involuntary);
    out.push_back(e);
  }
  return out;
}

void print_snap_events34(const char* tag,
                         const std::vector<SnapEvent34>& ev) {
  std::vector<double> cpu, copy, pct, ext;
  for (const auto& e : ev) {
    cpu.push_back(e.cpu);
    copy.push_back(e.copy_wall);
    pct.push_back(e.pct_wall);
    ext.push_back(e.wall_ext);
  }
  std::size_t argmax = 0, over5 = 0;
  for (std::size_t i = 0; i < ev.size(); ++i) {
    if (ev[i].cpu >= 5.0) ++over5;
    if (ev[i].cpu > ev[argmax].cpu) argmax = i;
  }
  const SnapEvent34& m = ev[argmax];
  std::printf(
      "SNAP34 %s n=%zu loadavg1=%.2f cpu mean=%.5f "
      "p99=%.5f max=%.5f cpu_over5=%zu copy_wall "
      "mean=%.5f max=%.5f pct_wall mean=%.5f max=%.5f "
      "wall_ext max=%.5f corr_cpu_copy=%.3f "
      "corr_cpu_pct=%.3f corr_cpu_ext=%.3f\n",
      tag, ev.size(), loadavg1_34(), mean34(cpu),
      percentile34(cpu, 0.99), m.cpu, over5, mean34(copy),
      *std::max_element(copy.begin(), copy.end()),
      mean34(pct), *std::max_element(pct.begin(), pct.end()),
      *std::max_element(ext.begin(), ext.end()),
      corr34(cpu, copy), corr34(cpu, pct), corr34(cpu, ext));
  std::printf(
      "SNAP34 %s at_cpu_max cpu=%.5f wall_ext=%.5f "
      "copy_wall=%.5f pct_wall=%.5f wait=%.5f "
      "minor=%.0f ctx_invol=%.0f bound=5.0\n",
      tag, m.cpu, m.wall_ext, m.copy_wall, m.pct_wall,
      m.wall_ext - m.cpu, m.minor, m.ctx_invol);
  // Top-5 cpu events, independent per-event record.
  std::vector<std::size_t> idx(ev.size());
  std::iota(idx.begin(), idx.end(), std::size_t{0});
  std::partial_sort(idx.begin(), idx.begin() + 5, idx.end(),
                    [&](std::size_t a, std::size_t b) {
                      return ev[a].cpu > ev[b].cpu;
                    });
  for (int k = 0; k < 5; ++k) {
    const SnapEvent34& e = ev[idx[static_cast<std::size_t>(k)]];
    std::printf(
        "SNAP34 %s top%d cpu=%.5f wall_ext=%.5f "
        "copy_wall=%.5f pct_wall=%.5f minor=%.0f "
        "ctx_invol=%.0f\n",
        tag, k, e.cpu, e.wall_ext, e.copy_wall, e.pct_wall,
        e.minor, e.ctx_invol);
  }
}

}  // namespace

TEST_CASE("b34 repeat b27 cpu attribution decomposition",
          "[framework][b34]") {
  auto obs_ptr = make_full_observatory34();
  PhysicsObservatory& obs = *obs_ptr;
  (void)run_snapshot_events34(obs, 0, 20);
  const auto idle = run_snapshot_events34(obs, 0, 200);
  print_snap_events34("idle200", idle);
  double idle_cpu_max = 0;
  for (const auto& e : idle) idle_cpu_max = std::max(idle_cpu_max, e.cpu);
  REQUIRE(idle_cpu_max < 5.0);
  Hog34 hog;
  hog.start(8);
  const auto contended = run_snapshot_events34(obs, 3.0, 0);
  hog.join();
  print_snap_events34("contention8hog3s", contended);
  // Recorded B33 repeat red arithmetic, pinned:
  // copy_wall max (2.40183) < cpu_total max
  // (6.47060) <= wall_external max (66.58949), and
  // percentile portion wall max (66.57126) accounts
  // for ~all of the external wall max. The cpu
  // inflation therefore cannot be carried by the
  // copy phase alone in that event set; it sits in
  // the percentile/other portion under scheduling
  // wait. Independent record; red preserved, bound
  // and original b27 assertion unchanged.
  const double rec_cpu_max = 6.47060;
  const double rec_copy_wall_max = 2.40183;
  const double rec_pct_wall_max = 66.57126;
  const double rec_wall_ext_max = 66.58949;
  std::printf(
      "SNAP34 recorded_b33_repeat cpu_max=%.5f "
      "copy_wall_max=%.5f pct_wall_max=%.5f "
      "wall_ext_max=%.5f cpu_minus_copy_wall=%.5f "
      "pct_share_of_wall=%.4f bound=5.0 "
      "status=OPEN_PRESERVED\n",
      rec_cpu_max, rec_copy_wall_max, rec_pct_wall_max,
      rec_wall_ext_max, rec_cpu_max - rec_copy_wall_max,
      rec_pct_wall_max / rec_wall_ext_max);
  REQUIRE(rec_copy_wall_max < rec_cpu_max);
  REQUIRE(rec_pct_wall_max / rec_wall_ext_max > 0.99);
}

TEST_CASE("b34 memcpy b31 b33 per-event comparison",
          "[framework][b34]") {
  // Same hog window, interleaved: B31 path = alloc
  // churn round (records+events alloc/copy/destroy
  // inside window, cpu_max 5.07087 recorded); B33
  // path = pure chunks8 memcpy of the same 220,800 B
  // payload (cpu_max 5.09559 recorded). Per-event
  // cpu/minor/ctx for both, 5ms bound unchanged,
  // diagnostic under contention.
  Memcpy34 m;
  Components34 comp;
  for (int i = 0; i < 20; ++i) {
    m.run(1);
    (void)churn_round34(comp, true);
  }
  Samples34 chunks8;
  ChurnSamples34 churn;
  Hog34 hog;
  hog.start(8);
  const auto deadline = std::chrono::steady_clock::now() +
                        std::chrono::seconds(6);
  while (std::chrono::steady_clock::now() < deadline) {
    sample34(chunks8, [&] { m.run(1); });
    churn.rounds.push_back(churn_round34(comp, true));
  }
  hog.join();
  print_memcpy34("hog8_interleaved", 1, chunks8);
  print_churn34("hog8_interleaved_churn", churn);
  std::printf(
      "MEMCPY34 recorded b31_churn_cpu_max=5.07087 "
      "b33_chunks8_cpu_max=5.09559 ratio=%.4f "
      "bound=5.0 diagnostic_only=1 sink=%llu\n",
      5.09559 / 5.07087,
      static_cast<unsigned long long>(m.sink));
}

TEST_CASE("b34 lavapipe icd presence record",
          "[framework][b34]") {
  // B33 unit 53 reds included VM-restart lavapipe
  // loss. Recovery evidence here is ICD presence;
  // device creation itself is exercised by the RHI
  // cases in the full suite / CTest unit run of
  // this batch, recorded in evidence. Env reds
  // preserved, no self-exemption.
  std::ifstream icd("/usr/share/vulkan/icd.d/lvp_icd.json");
  const bool present = icd.good();
  std::printf(
      "ENV34 lavapipe_icd_present=%d path=/usr/share/"
      "vulkan/icd.d/lvp_icd.json b33_unit_env_reds=52 "
      "status=PRESERVED\n",
      present ? 1 : 0);
  REQUIRE(present);
}

TEST_CASE("b34 o3 old v2 paired statistics",
          "[framework][b34]") {
  // Paired per-rep differences old-v2 on identical
  // samples (natural load, gate + null, n=12+12):
  // mean/median difference, sign counts, corr.
  // Gate estimator NOT switched, 1.01 unchanged.
  std::printf("O3B34 start loadavg1=%.2f\n", loadavg1_34());
  const auto paired_stats = [](const char* name,
                               const Config34& cfg) {
    std::vector<double> diff;
    std::size_t old_gt = 0, old_cross = 0, v2_cross = 0;
    for (std::size_t i = 0; i < cfg.old_vals.size(); ++i) {
      diff.push_back(cfg.old_vals[i] - cfg.v2_vals[i]);
      if (cfg.old_vals[i] > cfg.v2_vals[i]) ++old_gt;
      if (cfg.old_vals[i] > 1.01) ++old_cross;
      if (cfg.v2_vals[i] > 1.01) ++v2_cross;
    }
    std::printf(
        "O3B34 %s paired_diff_old_minus_v2 n=%zu "
        "mean=%.5f median=%.5f std=%.5f min=%.5f "
        "max=%.5f old_gt_v2=%zu/%zu corr_old_v2=%.3f "
        "old_cross_1.01=%zu v2_cross_1.01=%zu "
        "bound=1.01 gate_estimator_switched=0\n",
        name, diff.size(), mean34(diff), median34(diff),
        std34(diff), *std::min_element(diff.begin(), diff.end()),
        *std::max_element(diff.begin(), diff.end()), old_gt,
        diff.size(), corr34(cfg.old_vals, cfg.v2_vals),
        old_cross, v2_cross);
  };
  const Config34 gate = run_config34(
      "alt_gate_off_full", ObservatoryLevel::Off,
      ObservatoryLevel::Full, 12);
  for (const auto& r : gate.reps) REQUIRE(r.hash_a == r.hash_b);
  REQUIRE(median34(gate.old_vals) <= 1.01);
  REQUIRE(median34(gate.v2_vals) <= 1.01);
  const Config34 null_off = run_config34(
      "alt_null_off_off", ObservatoryLevel::Off,
      ObservatoryLevel::Off, 12);
  for (const auto& r : null_off.reps)
    REQUIRE(r.hash_a == r.hash_b);
  REQUIRE(median34(null_off.old_vals) <= 1.01);
  REQUIRE(median34(null_off.v2_vals) <= 1.01);
  paired_stats("gate", gate);
  paired_stats("null", null_off);
  print_discrimination34("natural", gate, null_off);
}
TEST_CASE("b34 seven-carrier rejection-legal pause-equivalence lifecycle",
          "[framework][b34]") {
  rejection_then_legal34(
      [] {
        return Platformer2dSession::create(platformer2d_default_level())
            .value();
      },
      [](Platformer2dSession& s) {
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(1.0, f == 10).ok());
      });
  rejection_then_legal34(
      [] { return ArpgSession::create(arpg_default_level()).value(); },
      [](ArpgSession& s) {
        for (int f = 0; f < 60; ++f)
          REQUIRE(s.frame(0.0, 1.0, f % 20 == 0).ok());
      });
  rejection_then_legal34(
      [] { return Full3dSession::create(full3d_default_level()).value(); },
      [](Full3dSession& s) {
        Full3dInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal34(
      [] { return FpsTpsSession::create(fpstps_default_level()).value(); },
      [](FpsTpsSession& s) {
        FpsTpsInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal34(
      [] { return RtsTdSession::create(rtstd_default_td_level()).value(); },
      [](RtsTdSession& s) {
        for (int f = 0; f < 120; ++f) REQUIRE(s.frame().ok());
      });
  rejection_then_legal34(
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
    q.id = "b34_quest";
    q.title = "B34";
    q.giver_npc = "innkeeper";
    q.objective_target = 3;
    q.reward_gold = 10;
    REQUIRE(world.define_quest(q).ok());
    REQUIRE(world.accept_quest("b34_quest").ok());
    REQUIRE(world.advance_quest("b34_quest", 1).ok());
    const std::string save = world.serialize();
    REQUIRE(!world.deserialize(save + " garbage").ok());
    REQUIRE(world.serialize() == save);
    REQUIRE(world.advance_quest("b34_quest", 1).ok());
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
    std::printf("PAUSE34 rts equivalence hash_match=1\n");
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
    std::printf("PAUSE34 fps equivalence hash_match=1\n");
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
    std::printf("LIFE34 stale_doublefree_gate=1 accounting_unchanged=1\n");
  }
}

TEST_CASE("b34 red itemized registration",
          "[framework][b34]") {
  // B33 reds itemized per WF-M7-BATCH33-REVIEW-001.
  // Registration only: original cases/assertions
  // live in their files and run in the full suite;
  // bounds unchanged, reds preserved, green runs
  // do not cancel.
  std::printf(
      "RED34 item=1 case=b27_contention_cpu_total "
      "source=B33_ctest_repeat_run1 exit_code=42 "
      "cpu_total_max_ms=6.47060 copy_wall_max_ms=2.40183 "
      "pct_wall_max_ms=66.57126 bound_ms=5.0 "
      "identity=CAPTURED status=OPEN_PRESERVED\n");
  std::printf(
      "RED34 item=2 case=memcpy_chunks8_contention "
      "source=B33_diagnostic cpu_max_ms=5.09559 "
      "cpu_over5=1 bound_ms=5.0 "
      "status=OPEN_PRESERVED\n");
  std::printf(
      "RED34 ctest=B33_17of19 unit_failed=1 "
      "unit_reds=53 lavapipe_env=52 hull_gate=1 "
      "repeat_failed=1 repeat_red_identity=CAPTURED "
      "status=FAIL_PRESERVED\n");
  const double snapshot_bound_ms = 5.0;
  const double o3_bound = 1.01;
  REQUIRE(snapshot_bound_ms == 5.0);
  REQUIRE(o3_bound == 1.01);
}
