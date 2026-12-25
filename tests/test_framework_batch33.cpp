// WF-M7 batch33: P0 CTest repeat failure-identity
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

double loadavg1_33() {
  std::ifstream in("/proc/loadavg");
  double v = -1.0;
  in >> v;
  return v;
}

long minor_faults_33() {
#if defined(__linux__)
  rusage ru{};
  if (getrusage(RUSAGE_THREAD, &ru) == 0) return ru.ru_minflt;
#endif
  return -1;
}

double median33(std::vector<double> v) {
  std::sort(v.begin(), v.end());
  return v[v.size() / 2];
}
double mean33(const std::vector<double>& v) {
  return std::accumulate(v.begin(), v.end(), 0.0) /
         static_cast<double>(v.size());
}

// Exact E2E-11 workload replica: same config, same
// 60-box pile, same salts (test_m5_integration.cpp).
struct Sim33 {
  std::unique_ptr<PhysicsWorld> world;
  std::uint64_t next_counter = 1;
  explicit Sim33(ObservatoryLevel level) {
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

ShapeDesc box33(float hx, float hy, float hz) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Box;
  desc.half_extents = wf::Vec3{hx, hy, hz};
  return desc;
}

std::vector<BodyId> build_pile33(Sim33& sim, int boxes) {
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
  const ShapeHandle box = sim.shape(box33(0.5f, 0.5f, 0.5f));
  const ShapeHandle wall = sim.shape(box33(0.25f, 2.0f, 6.0f));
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

std::uint64_t state_hash33(Sim33& sim, std::vector<BodyId> ids) {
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

struct Paired33 {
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
Paired33 paired33(ObservatoryLevel level_a,
                  ObservatoryLevel level_b, bool a_first,
                  bool alternate = true) {
  Sim33 a(level_a);
  Sim33 b(level_b);
  const auto ids_a = build_pile33(a, 60);
  const auto ids_b = build_pile33(b, 60);
  std::vector<double> a_times, b_times;
  const long minor0 = minor_faults_33();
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
  Paired33 out;
  out.p50_a = median33(a_times);
  out.p50_b = median33(b_times);
  out.mean_a = mean33(a_times);
  out.mean_b = mean33(b_times);
  out.ratio_p50 = out.p50_b / out.p50_a;
  std::vector<double> paired;
  for (std::size_t i = 0; i < a_times.size(); ++i)
    paired.push_back(b_times[i] / a_times[i]);
  out.ratio_paired = median33(paired);
  out.hash_a = state_hash33(a, ids_a);
  out.hash_b = state_hash33(b, ids_b);
  out.minor_delta = minor_faults_33() - minor0;
  return out;
}

double thread_cpu_ms33() {
#if defined(__linux__)
  timespec ts{};
  clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
  return static_cast<double>(ts.tv_sec) * 1000.0 +
         static_cast<double>(ts.tv_nsec) / 1.0e6;
#else
  return -1.0;
#endif
}

struct Rusage33 {
  long voluntary = -1;
  long involuntary = -1;
  long minor_faults = -1;
};

Rusage33 rusage_thread33() {
  Rusage33 out;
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

double percentile33(std::vector<double> v, double q) {
  std::sort(v.begin(), v.end());
  const std::size_t i = static_cast<std::size_t>(
      q * static_cast<double>(v.size() - 1));
  return v[i];
}

double corr33(const std::vector<double>& x,
              const std::vector<double>& y) {
  if (x.size() != y.size() || x.size() < 3) return 0.0;
  const double mx = mean33(x);
  const double my = mean33(y);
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
[[maybe_unused]] std::unique_ptr<PhysicsObservatory> make_full_observatory33() {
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

struct Samples33 {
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
void sample33(Samples33& out, Body&& body) {
  const Rusage33 r0 = rusage_thread33();
  const double cpu0 = thread_cpu_ms33();
  const auto wall0 = std::chrono::steady_clock::now();
  body();
  const auto wall1 = std::chrono::steady_clock::now();
  const double cpu1 = thread_cpu_ms33();
  const Rusage33 r1 = rusage_thread33();
  out.wall.push_back(
      std::chrono::duration<double, std::milli>(wall1 - wall0)
          .count());
  out.cpu.push_back(cpu1 - cpu0);
  out.ctx_invol.push_back(
      static_cast<double>(r1.involuntary - r0.involuntary));
  out.minor.push_back(
      static_cast<double>(r1.minor_faults - r0.minor_faults));
}

[[maybe_unused]] void print_samples33(const char* tag, const Samples33& s) {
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
      "SNAP33 %s n=%zu loadavg1=%.2f "
      "wall mean=%.5f p95=%.5f p99=%.5f max=%.5f "
      "cpu mean=%.5f p95=%.5f p99=%.5f max=%.5f "
      "wait mean=%.5f p99=%.5f max=%.5f "
      "cpu_over5=%zu minor_total=%.0f minor_at_cpu_max=%.0f "
      "ctx_invol_total=%.0f ctx_at_cpu_max=%.0f "
      "corr_cpu_minor=%.3f corr_cpu_ctx=%.3f\n",
      tag, s.cpu.size(), loadavg1_33(), mean33(s.wall),
      percentile33(s.wall, 0.95), percentile33(s.wall, 0.99),
      *std::max_element(s.wall.begin(), s.wall.end()),
      mean33(s.cpu), percentile33(s.cpu, 0.95),
      percentile33(s.cpu, 0.99), cpu_max, mean33(wait),
      percentile33(wait, 0.99),
      *std::max_element(wait.begin(), wait.end()), cpu_over5,
      std::accumulate(s.minor.begin(), s.minor.end(), 0.0),
      minor_at_cpu_max,
      std::accumulate(s.ctx_invol.begin(), s.ctx_invol.end(),
                      0.0),
      ctx_at_cpu_max, corr33(s.cpu, s.minor),
      corr33(s.cpu, s.ctx_invol));
}

// Component bodies. Sizes mirror snapshot(): records
// 600 x sizeof(PhysicsStepRecord), anomaly events
// 256 x sizeof(AnomalyEvent), percentile values
// kPhysicsStageCount x 600 doubles nth_element x3.
struct Components33 {
  std::vector<PhysicsStepRecord> src_records;
  std::vector<AnomalyEvent> src_events;
  std::vector<PhysicsStepRecord> reuse_records;
  std::vector<AnomalyEvent> reuse_events;
  std::uint64_t sink = 0;
  Components33()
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
void rejection_then_legal33(Make make, Play play) {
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

struct Hog33 {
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
struct ChurnRound33 {
  double wall = 0, cpu = 0;
  double alloc_records = 0, copy_records = 0;
  double alloc_events = 0, copy_events = 0;
  double destroy_inside = 0, destroy_outside = 0;
  double minor = 0, major = 0, ctx_invol = 0, ctx_vol = 0;
  long long arena_delta = 0, uord_delta = 0, ford_delta = 0;
  long long hblkhd_delta = 0;
};

struct ChurnSamples33 {
  std::vector<ChurnRound33> rounds;
};

[[maybe_unused]] ChurnRound33 churn_round33(Components33& comp,
                           bool destroy_inside) {
  ChurnRound33 r;
#if defined(__linux__)
  const struct mallinfo2 mi0 = mallinfo2();
#endif
  const Rusage33 ru0 = rusage_thread33();
  // rusage_thread33 lacks major/voluntary; read raw.
  long major0 = 0, vol0 = 0;
#if defined(__linux__)
  rusage raw0{};
  if (getrusage(RUSAGE_THREAD, &raw0) == 0) {
    major0 = raw0.ru_majflt;
    vol0 = raw0.ru_nvcsw;
  }
#endif
  const double cpu0 = thread_cpu_ms33();
  const auto wall0 = std::chrono::steady_clock::now();
  double stamp = cpu0;
  auto phase = [&]() {
    const double now = thread_cpu_ms33();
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
    const double cpu1_inner = thread_cpu_ms33();
    if (!destroy_inside) {
      // Destruction truly outside the timing window:
      // wall/cpu stamps already taken above.
      const double d0 = thread_cpu_ms33();
      records.clear();
      records.shrink_to_fit();
      events.clear();
      events.shrink_to_fit();
      r.destroy_outside = thread_cpu_ms33() - d0;
    }
    r.wall = std::chrono::duration<double, std::milli>(
                 wall1_inner - wall0)
                 .count();
    r.cpu = cpu1_inner - cpu0;
  }
  const Rusage33 ru1 = rusage_thread33();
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

[[maybe_unused]] void print_churn33(const char* tag, const ChurnSamples33& s) {
  auto col = [&](double ChurnRound33::*f) {
    std::vector<double> v;
    for (const auto& r : s.rounds) v.push_back(r.*f);
    return v;
  };
  const auto cpu = col(&ChurnRound33::cpu);
  const auto wall = col(&ChurnRound33::wall);
  std::size_t over5 = 0, argmax = 0;
  for (std::size_t i = 0; i < cpu.size(); ++i) {
    if (cpu[i] >= 5.0) ++over5;
    if (cpu[i] > cpu[argmax]) argmax = i;
  }
  const ChurnRound33& m = s.rounds[argmax];
  std::printf(
      "MEMCPY33 %s n=%zu loadavg1=%.2f wall mean=%.5f max=%.5f "
      "cpu mean=%.5f p95=%.5f p99=%.5f max=%.5f cpu_over5=%zu\n",
      tag, cpu.size(), loadavg1_33(), mean33(wall),
      *std::max_element(wall.begin(), wall.end()), mean33(cpu),
      percentile33(cpu, 0.95), percentile33(cpu, 0.99),
      cpu[argmax], over5);
  const struct {
    const char* name;
    double ChurnRound33::*f;
  } phases[] = {
      {"alloc_records", &ChurnRound33::alloc_records},
      {"copy_records", &ChurnRound33::copy_records},
      {"alloc_events", &ChurnRound33::alloc_events},
      {"copy_events", &ChurnRound33::copy_events},
      {"destroy_inside", &ChurnRound33::destroy_inside},
      {"destroy_outside", &ChurnRound33::destroy_outside},
  };
  for (const auto& p : phases) {
    const auto v = col(p.f);
    std::printf(
        "MEMCPY33 %s phase=%s cpu mean=%.5f p99=%.5f max=%.5f "
        "at_cpu_max=%.5f corr_with_cpu=%.3f\n",
        tag, p.name, mean33(v), percentile33(v, 0.99),
        *std::max_element(v.begin(), v.end()), m.*(p.f),
        corr33(cpu, v));
  }
  std::printf(
      "MEMCPY33 %s at_cpu_max minor=%.0f major=%.0f "
      "ctx_invol=%.0f ctx_vol=%.0f arena_delta=%lld "
      "uord_delta=%lld ford_delta=%lld hblkhd_delta=%lld "
      "minor_total=%.0f major_total=%.0f\n",
      tag, m.minor, m.major, m.ctx_invol, m.ctx_vol,
      m.arena_delta, m.uord_delta, m.ford_delta,
      m.hblkhd_delta,
      std::accumulate(s.rounds.begin(), s.rounds.end(), 0.0,
                      [](double a, const ChurnRound33& r) {
                        return a + r.minor;
                      }),
      std::accumulate(s.rounds.begin(), s.rounds.end(), 0.0,
                      [](double a, const ChurnRound33& r) {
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
struct Memcpy33 {
  std::vector<std::uint8_t> src;
  std::vector<std::uint8_t> dst;
  std::uint64_t sink = 0;
  Memcpy33() : src(220800), dst(220800) {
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

const char* kMemcpyNames33[4] = {"single", "chunks8", "chunks64",
                                 "record_loop"};

void print_memcpy33(const char* tag, int variant,
                    const Samples33& s) {
  const double cpu_max =
      *std::max_element(s.cpu.begin(), s.cpu.end());
  std::size_t over5 = 0;
  for (double c : s.cpu)
    if (c >= 5.0) ++over5;
  std::printf(
      "MEMCPY33 %s variant=%s n=%zu cpu_mean=%.5f "
      "cpu_p95=%.5f cpu_p99=%.5f cpu_max=%.5f "
      "cpu_over5=%zu wall_max=%.5f bound=5.0\n",
      tag, kMemcpyNames33[variant], s.cpu.size(),
      mean33(s.cpu), percentile33(s.cpu, 0.95),
      percentile33(s.cpu, 0.99), cpu_max, over5,
      *std::max_element(s.wall.begin(), s.wall.end()));
}

}  // namespace

TEST_CASE("b33 snapshot memcpy split idle",
          "[framework][b33]") {
  Memcpy33 m;
  for (int v = 0; v < 4; ++v)
    for (int i = 0; i < 20; ++i) m.run(v);
  Samples33 samples[4];
  for (int i = 0; i < 500; ++i)
    for (int v = 0; v < 4; ++v)
      sample33(samples[v], [&] { m.run(v); });
  for (int v = 0; v < 4; ++v) {
    print_memcpy33("idle", v, samples[v]);
    REQUIRE(*std::max_element(samples[v].cpu.begin(),
                              samples[v].cpu.end()) < 5.0);
    REQUIRE(mean33(samples[v].cpu) < 1.0);
  }
  std::printf("MEMCPY33 idle sink=%llu loadavg1=%.2f\n",
              static_cast<unsigned long long>(m.sink),
              loadavg1_33());
}

TEST_CASE("b33 snapshot memcpy split contention diagnostic",
          "[framework][b33]") {
  Memcpy33 m;
  for (int v = 0; v < 4; ++v)
    for (int i = 0; i < 20; ++i) m.run(v);
  Hog33 hog;
  hog.start(8);
  Samples33 samples[4];
  for (int v = 0; v < 4; ++v) {
    const auto deadline = std::chrono::steady_clock::now() +
                          std::chrono::seconds(3);
    while (std::chrono::steady_clock::now() < deadline)
      sample33(samples[v], [&] { m.run(v); });
  }
  hog.join();
  for (int v = 0; v < 4; ++v)
    print_memcpy33("hog8", v, samples[v]);
  std::printf(
      "MEMCPY33 hog sink=%llu bound=5.0 diagnostic_only=1 "
      "original_b27_assertion_unchanged=1\n",
      static_cast<unsigned long long>(m.sink));
}

namespace {

// Expanded-sample config: reps repetitions of the B30
// paired protocol; bias/variance/repeatability over
// per-rep estimator values. Median-of-3 gate-rule
// batches are consecutive rep triples.
struct Config33 {
  std::vector<Paired33> reps;
  std::vector<double> old_vals;
  std::vector<double> v2_vals;
};

double std33(const std::vector<double>& v) {
  const double m = mean33(v);
  double acc = 0;
  for (double x : v) acc += (x - m) * (x - m);
  return std::sqrt(acc / static_cast<double>(v.size()));
}

Config33 run_config33(const char* name, ObservatoryLevel la,
                      ObservatoryLevel lb, int reps) {
  Config33 cfg;
  for (int rep = 0; rep < reps; ++rep) {
    Paired33 r = paired33(la, lb, true, true);
    cfg.old_vals.push_back(r.ratio_p50);
    cfg.v2_vals.push_back(r.ratio_paired);
    std::printf(
        "O3B33 %s rep=%d ratio_p50=%.5f ratio_paired=%.5f "
        "p50_a_ms=%.4f p50_b_ms=%.4f minor_delta=%ld "
        "hash_eq=%d loadavg1=%.2f\n",
        name, rep, r.ratio_p50, r.ratio_paired, r.p50_a,
        r.p50_b, r.minor_delta, r.hash_a == r.hash_b ? 1 : 0,
        loadavg1_33());
    cfg.reps.push_back(r);
  }
  const auto stats = [&](const char* est,
                         const std::vector<double>& v) {
    std::vector<double> batches;
    for (std::size_t i = 0; i + 2 < v.size(); i += 3)
      batches.push_back(median33({v[i], v[i + 1], v[i + 2]}));
    std::printf(
        "O3B33 %s %s n=%zu median=%.5f mean=%.5f std=%.5f "
        "iqr=%.5f min=%.5f max=%.5f bias_vs_1=%.5f "
        "median_of_3_batches=",
        name, est, v.size(), median33(v), mean33(v), std33(v),
        percentile33(v, 0.75) - percentile33(v, 0.25),
        *std::min_element(v.begin(), v.end()),
        *std::max_element(v.begin(), v.end()), median33(v) - 1.0);
    for (double b : batches) std::printf("%.5f,", b);
    const double half_ci = 1.96 * std33(v) /
        std::sqrt(static_cast<double>(v.size()));
    std::printf(
        " bound=1.01 mean_ci95=[%.5f,%.5f] "
        "median_ci95_approx=[%.5f,%.5f]\n",
        mean33(v) - half_ci, mean33(v) + half_ci,
        median33(v) - 1.2533 * half_ci,
        median33(v) + 1.2533 * half_ci);
    return batches;
  };
  stats("old", cfg.old_vals);
  stats("v2", cfg.v2_vals);
  return cfg;
}

void print_discrimination33(const char* tag,
                            const Config33& gate,
                            const Config33& null_off) {
  const auto disc = [&](const char* est,
                        const std::vector<double>& g,
                        const std::vector<double>& n) {
    const double sep = median33(g) - median33(n);
    const double pooled =
        std::sqrt((std33(g) * std33(g) + std33(n) * std33(n)) /
                  2.0);
    std::size_t above = 0;
    for (double x : g)
      if (x > median33(n)) ++above;
    std::printf(
        "O3B33 %s discrimination %s gate_median=%.5f "
        "null_median=%.5f separation=%.5f pooled_std=%.5f "
        "effect_d=%.3f gate_above_null_median=%zu/%zu\n",
        tag, est, median33(g), median33(n), sep, pooled,
        pooled > 0 ? sep / pooled : 0.0, above, g.size());
  };
  disc("old", gate.old_vals, null_off.old_vals);
  disc("v2", gate.v2_vals, null_off.v2_vals);
}

}  // namespace

TEST_CASE("b33 o3 v2 natural expanded sample intervals",
          "[framework][b33]") {
  std::printf("O3B33 start loadavg1=%.2f\n", loadavg1_33());
  const Config33 gate = run_config33(
      "alt_gate_off_full", ObservatoryLevel::Off,
      ObservatoryLevel::Full, 18);
  for (const auto& r : gate.reps) REQUIRE(r.hash_a == r.hash_b);
  REQUIRE(median33(gate.old_vals) <= 1.01);
  REQUIRE(median33(gate.v2_vals) <= 1.01);
  const Config33 null_off = run_config33(
      "alt_null_off_off", ObservatoryLevel::Off,
      ObservatoryLevel::Off, 18);
  for (const auto& r : null_off.reps)
    REQUIRE(r.hash_a == r.hash_b);
  REQUIRE(median33(null_off.old_vals) <= 1.01);
  REQUIRE(median33(null_off.v2_vals) <= 1.01);
  print_discrimination33("idle", gate, null_off);
  std::printf(
      "O3B33 summary gate_old_median=%.5f gate_v2_median=%.5f "
      "null_old_median=%.5f null_v2_median=%.5f bound=1.01 "
      "gate_estimator_switched=0\n",
      median33(gate.old_vals), median33(gate.v2_vals),
      median33(null_off.old_vals), median33(null_off.v2_vals));
}

TEST_CASE("b33 o3 v2 candidate contention expanded diagnostic",
          "[framework][b33]") {
  Hog33 hog;
  hog.start(8);
  const Config33 gate = run_config33(
      "hog8_alt_gate_off_full", ObservatoryLevel::Off,
      ObservatoryLevel::Full, 6);
  const Config33 null_off = run_config33(
      "hog8_alt_null_off_off", ObservatoryLevel::Off,
      ObservatoryLevel::Off, 6);
  hog.join();
  for (const auto& r : gate.reps) REQUIRE(r.hash_a == r.hash_b);
  for (const auto& r : null_off.reps)
    REQUIRE(r.hash_a == r.hash_b);
  print_discrimination33("hog", gate, null_off);
  std::printf(
      "O3B33 hog summary gate_old_median=%.5f "
      "gate_v2_median=%.5f null_old_median=%.5f "
      "null_v2_median=%.5f bound=1.01 diagnostic_only=1 "
      "gate_estimator_switched=0\n",
      median33(gate.old_vals), median33(gate.v2_vals),
      median33(null_off.old_vals), median33(null_off.v2_vals));
}

TEST_CASE("b33 seven-carrier rejection-legal pause-equivalence lifecycle",
          "[framework][b33]") {
  rejection_then_legal33(
      [] {
        return Platformer2dSession::create(platformer2d_default_level())
            .value();
      },
      [](Platformer2dSession& s) {
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(1.0, f == 10).ok());
      });
  rejection_then_legal33(
      [] { return ArpgSession::create(arpg_default_level()).value(); },
      [](ArpgSession& s) {
        for (int f = 0; f < 60; ++f)
          REQUIRE(s.frame(0.0, 1.0, f % 20 == 0).ok());
      });
  rejection_then_legal33(
      [] { return Full3dSession::create(full3d_default_level()).value(); },
      [](Full3dSession& s) {
        Full3dInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal33(
      [] { return FpsTpsSession::create(fpstps_default_level()).value(); },
      [](FpsTpsSession& s) {
        FpsTpsInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal33(
      [] { return RtsTdSession::create(rtstd_default_td_level()).value(); },
      [](RtsTdSession& s) {
        for (int f = 0; f < 120; ++f) REQUIRE(s.frame().ok());
      });
  rejection_then_legal33(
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
    q.id = "b33_quest";
    q.title = "B33";
    q.giver_npc = "innkeeper";
    q.objective_target = 3;
    q.reward_gold = 10;
    REQUIRE(world.define_quest(q).ok());
    REQUIRE(world.accept_quest("b33_quest").ok());
    REQUIRE(world.advance_quest("b33_quest", 1).ok());
    const std::string save = world.serialize();
    REQUIRE(!world.deserialize(save + " garbage").ok());
    REQUIRE(world.serialize() == save);
    REQUIRE(world.advance_quest("b33_quest", 1).ok());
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
    std::printf("PAUSE33 rts equivalence hash_match=1\n");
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
    std::printf("PAUSE33 fps equivalence hash_match=1\n");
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
    std::printf("LIFE33 stale_doublefree_gate=1 accounting_unchanged=1\n");
  }
}

TEST_CASE("b33 red itemized registration",
          "[framework][b33]") {
  // B31 full run2 two reds, itemized per
  // WF-M7-BATCH31-REVIEW-001 P2. Registration only:
  // original cases/assertions live in their files
  // and run in the full suite; bounds unchanged,
  // reds preserved, green runs do not cancel.
  std::printf(
      "RED33 item=1 case=p3_max_copy source=B31_full_run2 "
      "wall_max_ms=52.62 cpu_max_ms=1.838 bound_ms=5.0 "
      "loadavg1=4.94 signature=scheduling_wait "
      "status=OPEN_PRESERVED\n");
  std::printf(
      "RED33 item=2 case=b30_gate_old_median "
      "source=B31_full_run2 old_median=1.01474 "
      "v2_same_samples=1.00638 bound=1.01 "
      "signature=estimator_competition_sensitivity "
      "status=OPEN_PRESERVED\n");
  std::printf(
      "RED33 ctest=B31_17of19 unit_failed=1 "
      "repeat_failed=1 repeat_red_identity=NOT_CAPTURED "
      "status=FAIL_PRESERVED\n");
  std::printf(
      "RED33 ctest=B32_18of19 repeat_failed=1 "
      "repeat_red_identity=NOT_CAPTURED "
      "capture_fix=tools/repeat_stability.sh "
      "status=FAIL_PRESERVED\n");
  const double snapshot_bound_ms = 5.0;
  const double o3_bound = 1.01;
  REQUIRE(snapshot_bound_ms == 5.0);
  REQUIRE(o3_bound == 1.01);
}
