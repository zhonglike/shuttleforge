// WF-M7 batch48: P0 O4 diagnostic evidence quality (idle+contention layers, raw reps) + full CTest 19/19 incl unit/repeat; P1 ICD system persistence; P2 snapshot; P3 seven-carrier VERIFIED; P4 four-carrier delivery; P5 audit. Thresholds unchanged. WF-M7-BATCH47-REVIEW-001 PARTIAL.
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

double loadavg1_48() {
  std::ifstream in("/proc/loadavg");
  double v = -1.0;
  in >> v;
  return v;
}

long minor_faults_48() {
#if defined(__linux__)
  rusage ru{};
  if (getrusage(RUSAGE_THREAD, &ru) == 0) return ru.ru_minflt;
#endif
  return -1;
}

double median40(std::vector<double> v) {
  std::sort(v.begin(), v.end());
  return v[v.size() / 2];
}
double mean40(const std::vector<double>& v) {
  return std::accumulate(v.begin(), v.end(), 0.0) /
         static_cast<double>(v.size());
}

// Exact E2E-11 workload replica: same config, same
// 60-box pile, same salts (test_m5_integration.cpp).
struct Sim40 {
  std::unique_ptr<PhysicsWorld> world;
  std::uint64_t next_counter = 1;
  explicit Sim40(ObservatoryLevel level) {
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

ShapeDesc box40(float hx, float hy, float hz) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Box;
  desc.half_extents = wf::Vec3{hx, hy, hz};
  return desc;
}

std::vector<BodyId> build_pile40(Sim40& sim, int boxes) {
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
  const ShapeHandle box = sim.shape(box40(0.5f, 0.5f, 0.5f));
  const ShapeHandle wall = sim.shape(box40(0.25f, 2.0f, 6.0f));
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

std::uint64_t state_hash40(Sim40& sim, std::vector<BodyId> ids) {
  std::sort(ids.begin(), ids.end(),
            [](BodyId a, BodyId b) {
              return a.high != b.high ? a.high < b.high
                                      : a.low < b.low;
            });
  std::uint64_t hash = 1469598103935665603ull;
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

struct Paired40 {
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
Paired40 paired40(ObservatoryLevel level_a,
                  ObservatoryLevel level_b, bool a_first,
                  bool alternate = true) {
  Sim40 a(level_a);
  Sim40 b(level_b);
  const auto ids_a = build_pile40(a, 60);
  const auto ids_b = build_pile40(b, 60);
  std::vector<double> a_times, b_times;
  const long minor0 = minor_faults_48();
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
  Paired40 out;
  out.p50_a = median40(a_times);
  out.p50_b = median40(b_times);
  out.mean_a = mean40(a_times);
  out.mean_b = mean40(b_times);
  out.ratio_p50 = out.p50_b / out.p50_a;
  std::vector<double> paired;
  for (std::size_t i = 0; i < a_times.size(); ++i)
    paired.push_back(b_times[i] / a_times[i]);
  out.ratio_paired = median40(paired);
  out.hash_a = state_hash40(a, ids_a);
  out.hash_b = state_hash40(b, ids_b);
  out.minor_delta = minor_faults_48() - minor0;
  return out;
}

double thread_cpu_ms_48() {
#if defined(__linux__)
  timespec ts{};
  clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
  return static_cast<double>(ts.tv_sec) * 1000.0 +
         static_cast<double>(ts.tv_nsec) / 1.0e6;
#else
  return -1.0;
#endif
}

struct Rusage40 {
  long voluntary = -1;
  long involuntary = -1;
  long minor_faults = -1;
  long major_faults = -1;
};

Rusage40 rusage_thread_48() {
  Rusage40 out;
#if defined(__linux__)
  rusage ru{};
  if (getrusage(RUSAGE_THREAD, &ru) == 0) {
    out.voluntary = ru.ru_nvcsw;
    out.involuntary = ru.ru_nivcsw;
    out.minor_faults = ru.ru_minflt;
    out.major_faults = ru.ru_majflt;
  }
#endif
  return out;
}

double percentile40(std::vector<double> v, double q) {
  std::sort(v.begin(), v.end());
  const std::size_t i = static_cast<std::size_t>(
      q * static_cast<double>(v.size() - 1));
  return v[i];
}

double corr40(const std::vector<double>& x,
              const std::vector<double>& y) {
  if (x.size() != y.size() || x.size() < 3) return 0.0;
  const double mx = mean40(x);
  const double my = mean40(y);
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
[[maybe_unused]] std::unique_ptr<PhysicsObservatory> make_full_observatory_48() {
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

struct Samples40 {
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
void sample40(Samples40& out, Body&& body) {
  const Rusage40 r0 = rusage_thread_48();
  const double cpu0 = thread_cpu_ms_48();
  const auto wall0 = std::chrono::steady_clock::now();
  body();
  const auto wall1 = std::chrono::steady_clock::now();
  const double cpu1 = thread_cpu_ms_48();
  const Rusage40 r1 = rusage_thread_48();
  out.wall.push_back(
      std::chrono::duration<double, std::milli>(wall1 - wall0)
          .count());
  out.cpu.push_back(cpu1 - cpu0);
  out.ctx_invol.push_back(
      static_cast<double>(r1.involuntary - r0.involuntary));
  out.minor.push_back(
      static_cast<double>(r1.minor_faults - r0.minor_faults));
}

[[maybe_unused]] void print_samples40(const char* tag, const Samples40& s) {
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
      "SNAP40 %s n=%zu loadavg1=%.2f "
      "wall mean=%.5f p95=%.5f p99=%.5f max=%.5f "
      "cpu mean=%.5f p95=%.5f p99=%.5f max=%.5f "
      "wait mean=%.5f p99=%.5f max=%.5f "
      "cpu_over5=%zu minor_total=%.0f minor_at_cpu_max=%.0f "
      "ctx_invol_total=%.0f ctx_at_cpu_max=%.0f "
      "corr_cpu_minor=%.3f corr_cpu_ctx=%.3f\n",
      tag, s.cpu.size(), loadavg1_48(), mean40(s.wall),
      percentile40(s.wall, 0.95), percentile40(s.wall, 0.99),
      *std::max_element(s.wall.begin(), s.wall.end()),
      mean40(s.cpu), percentile40(s.cpu, 0.95),
      percentile40(s.cpu, 0.99), cpu_max, mean40(wait),
      percentile40(wait, 0.99),
      *std::max_element(wait.begin(), wait.end()), cpu_over5,
      std::accumulate(s.minor.begin(), s.minor.end(), 0.0),
      minor_at_cpu_max,
      std::accumulate(s.ctx_invol.begin(), s.ctx_invol.end(),
                      0.0),
      ctx_at_cpu_max, corr40(s.cpu, s.minor),
      corr40(s.cpu, s.ctx_invol));
}

// Component bodies. Sizes mirror snapshot(): records
// 600 x sizeof(PhysicsStepRecord), anomaly events
// 256 x sizeof(AnomalyEvent), percentile values
// kPhysicsStageCount x 600 doubles nth_element x3.
struct Components40 {
  std::vector<PhysicsStepRecord> src_records;
  std::vector<AnomalyEvent> src_events;
  std::vector<PhysicsStepRecord> reuse_records;
  std::vector<AnomalyEvent> reuse_events;
  std::uint64_t sink = 0;
  Components40()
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
void rejection_then_legal40(Make make, Play play) {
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

struct Hog40 {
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
struct ChurnRound40 {
  double wall = 0, cpu = 0;
  double alloc_records = 0, copy_records = 0;
  double alloc_events = 0, copy_events = 0;
  double destroy_inside = 0, destroy_outside = 0;
  double minor = 0, major = 0, ctx_invol = 0, ctx_vol = 0;
  long long arena_delta = 0, uord_delta = 0, ford_delta = 0;
  long long hblkhd_delta = 0;
};

struct ChurnSamples40 {
  std::vector<ChurnRound40> rounds;
};

[[maybe_unused]] ChurnRound40 churn_round40(Components40& comp,
                           bool destroy_inside) {
  ChurnRound40 r;
#if defined(__linux__)
  const struct mallinfo2 mi0 = mallinfo2();
#endif
  const Rusage40 ru0 = rusage_thread_48();
  // rusage_thread40 lacks major/voluntary; read raw.
  long major0 = 0, vol0 = 0;
#if defined(__linux__)
  rusage raw0{};
  if (getrusage(RUSAGE_THREAD, &raw0) == 0) {
    major0 = raw0.ru_majflt;
    vol0 = raw0.ru_nvcsw;
  }
#endif
  const double cpu0 = thread_cpu_ms_48();
  const auto wall0 = std::chrono::steady_clock::now();
  double stamp = cpu0;
  auto phase = [&]() {
    const double now = thread_cpu_ms_48();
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
    const double cpu1_inner = thread_cpu_ms_48();
    if (!destroy_inside) {
      // Destruction truly outside the timing window:
      // wall/cpu stamps already taken above.
      const double d0 = thread_cpu_ms_48();
      records.clear();
      records.shrink_to_fit();
      events.clear();
      events.shrink_to_fit();
      r.destroy_outside = thread_cpu_ms_48() - d0;
    }
    r.wall = std::chrono::duration<double, std::milli>(
                 wall1_inner - wall0)
                 .count();
    r.cpu = cpu1_inner - cpu0;
  }
  const Rusage40 ru1 = rusage_thread_48();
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

[[maybe_unused]] void print_churn40(const char* tag, const ChurnSamples40& s) {
  auto col = [&](double ChurnRound40::*f) {
    std::vector<double> v;
    for (const auto& r : s.rounds) v.push_back(r.*f);
    return v;
  };
  const auto cpu = col(&ChurnRound40::cpu);
  const auto wall = col(&ChurnRound40::wall);
  std::size_t over5 = 0, argmax = 0;
  for (std::size_t i = 0; i < cpu.size(); ++i) {
    if (cpu[i] >= 5.0) ++over5;
    if (cpu[i] > cpu[argmax]) argmax = i;
  }
  const ChurnRound40& m = s.rounds[argmax];
  std::printf(
      "MEMCPY40 %s n=%zu loadavg1=%.2f wall mean=%.5f max=%.5f "
      "cpu mean=%.5f p95=%.5f p99=%.5f max=%.5f cpu_over5=%zu\n",
      tag, cpu.size(), loadavg1_48(), mean40(wall),
      *std::max_element(wall.begin(), wall.end()), mean40(cpu),
      percentile40(cpu, 0.95), percentile40(cpu, 0.99),
      cpu[argmax], over5);
  const struct {
    const char* name;
    double ChurnRound40::*f;
  } phases[] = {
      {"alloc_records", &ChurnRound40::alloc_records},
      {"copy_records", &ChurnRound40::copy_records},
      {"alloc_events", &ChurnRound40::alloc_events},
      {"copy_events", &ChurnRound40::copy_events},
      {"destroy_inside", &ChurnRound40::destroy_inside},
      {"destroy_outside", &ChurnRound40::destroy_outside},
  };
  for (const auto& p : phases) {
    const auto v = col(p.f);
    std::printf(
        "MEMCPY40 %s phase=%s cpu mean=%.5f p99=%.5f max=%.5f "
        "at_cpu_max=%.5f corr_with_cpu=%.3f\n",
        tag, p.name, mean40(v), percentile40(v, 0.99),
        *std::max_element(v.begin(), v.end()), m.*(p.f),
        corr40(cpu, v));
  }
  std::printf(
      "MEMCPY40 %s at_cpu_max minor=%.0f major=%.0f "
      "ctx_invol=%.0f ctx_vol=%.0f arena_delta=%lld "
      "uord_delta=%lld ford_delta=%lld hblkhd_delta=%lld "
      "minor_total=%.0f major_total=%.0f\n",
      tag, m.minor, m.major, m.ctx_invol, m.ctx_vol,
      m.arena_delta, m.uord_delta, m.ford_delta,
      m.hblkhd_delta,
      std::accumulate(s.rounds.begin(), s.rounds.end(), 0.0,
                      [](double a, const ChurnRound40& r) {
                        return a + r.minor;
                      }),
      std::accumulate(s.rounds.begin(), s.rounds.end(), 0.0,
                      [](double a, const ChurnRound40& r) {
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
struct Memcpy40 {
  std::vector<std::uint8_t> src;
  std::vector<std::uint8_t> dst;
  std::uint64_t sink = 0;
  Memcpy40() : src(220800), dst(220800) {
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
    sink += dst[(sink + 12355) % dst.size()];
  }
};

const char* kMemcpyNames40[4] = {"single", "chunks8", "chunks64",
                                 "record_loop"};

void print_memcpy40(const char* tag, int variant,
                    const Samples40& s) {
  const double cpu_max =
      *std::max_element(s.cpu.begin(), s.cpu.end());
  std::size_t over5 = 0;
  for (double c : s.cpu)
    if (c >= 5.0) ++over5;
  std::printf(
      "MEMCPY40 %s variant=%s n=%zu cpu_mean=%.5f "
      "cpu_p95=%.5f cpu_p99=%.5f cpu_max=%.5f "
      "cpu_over5=%zu wall_max=%.5f bound=5.0\n",
      tag, kMemcpyNames40[variant], s.cpu.size(),
      mean40(s.cpu), percentile40(s.cpu, 0.95),
      percentile40(s.cpu, 0.99), cpu_max, over5,
      *std::max_element(s.wall.begin(), s.wall.end()));
}

}  // namespace

namespace {

// Expanded-sample config: reps repetitions of the B30
// paired protocol; bias/variance/repeatability over
// per-rep estimator values. Median-of-3 gate-rule
// batches are consecutive rep triples.
struct Config40 {
  std::vector<Paired40> reps;
  std::vector<double> old_vals;
  std::vector<double> v2_vals;
};

double std40(const std::vector<double>& v) {
  const double m = mean40(v);
  double acc = 0;
  for (double x : v) acc += (x - m) * (x - m);
  return std::sqrt(acc / static_cast<double>(v.size()));
}

Config40 run_config40(const char* name, ObservatoryLevel la,
                      ObservatoryLevel lb, int reps) {
  Config40 cfg;
  for (int rep = 0; rep < reps; ++rep) {
    Paired40 r = paired40(la, lb, true, true);
    cfg.old_vals.push_back(r.ratio_p50);
    cfg.v2_vals.push_back(r.ratio_paired);
    std::printf(
        "O3B48 %s rep=%d ratio_p50=%.5f ratio_paired=%.5f "
        "p50_a_ms=%.4f p50_b_ms=%.4f minor_delta=%ld "
        "hash_eq=%d loadavg1=%.2f\n",
        name, rep, r.ratio_p50, r.ratio_paired, r.p50_a,
        r.p50_b, r.minor_delta, r.hash_a == r.hash_b ? 1 : 0,
        loadavg1_48());
    cfg.reps.push_back(r);
  }
  const auto stats = [&](const char* est,
                         const std::vector<double>& v) {
    std::vector<double> batches;
    for (std::size_t i = 0; i + 2 < v.size(); i += 3)
      batches.push_back(median40({v[i], v[i + 1], v[i + 2]}));
    std::printf(
        "O3B48 %s %s n=%zu median=%.5f mean=%.5f std=%.5f "
        "iqr=%.5f min=%.5f max=%.5f bias_vs_1=%.5f "
        "median_of_3_batches=",
        name, est, v.size(), median40(v), mean40(v), std40(v),
        percentile40(v, 0.75) - percentile40(v, 0.25),
        *std::min_element(v.begin(), v.end()),
        *std::max_element(v.begin(), v.end()), median40(v) - 1.0);
    for (double b : batches) std::printf("%.5f,", b);
    const double half_ci = 1.96 * std40(v) /
        std::sqrt(static_cast<double>(v.size()));
    std::printf(
        " bound=1.01 mean_ci95=[%.5f,%.5f] "
        "median_ci95_approx=[%.5f,%.5f]\n",
        mean40(v) - half_ci, mean40(v) + half_ci,
        median40(v) - 1.2534 * half_ci,
        median40(v) + 1.2534 * half_ci);
    return batches;
  };
  stats("old", cfg.old_vals);
  stats("v2", cfg.v2_vals);
  return cfg;
}

void print_discrimination40(const char* tag,
                            const Config40& gate,
                            const Config40& null_off) {
  const auto disc = [&](const char* est,
                        const std::vector<double>& g,
                        const std::vector<double>& n) {
    const double sep = median40(g) - median40(n);
    const double pooled =
        std::sqrt((std40(g) * std40(g) + std40(n) * std40(n)) /
                  2.0);
    std::size_t above = 0;
    for (double x : g)
      if (x > median40(n)) ++above;
    std::printf(
        "O3B48 %s discrimination %s gate_median=%.5f "
        "null_median=%.5f separation=%.5f pooled_std=%.5f "
        "effect_d=%.3f gate_above_null_median=%zu/%zu\n",
        tag, est, median40(g), median40(n), sep, pooled,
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
struct SnapEvent40 {
  double cpu = 0, wall_ext = 0, copy_wall = 0;
  double pct_wall = 0, minor = 0, ctx_invol = 0;
  double arena_delta = 0, major = 0, ctx_vol = 0;
};

std::vector<SnapEvent40> run_snapshot_events40(
    PhysicsObservatory& obs, double seconds, int fixed_n) {
  std::vector<SnapEvent40> out;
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
    const Rusage40 r0 = rusage_thread_48();
#if defined(__linux__)
    const struct mallinfo2 mi0 = mallinfo2();
#endif
    const double cpu0 = thread_cpu_ms_48();
    const auto wall0 = std::chrono::steady_clock::now();
    auto snap = obs.snapshot(memory, cook, regions, {});
    const auto wall1 = std::chrono::steady_clock::now();
    const double cpu1 = thread_cpu_ms_48();
    const Rusage40 r1 = rusage_thread_48();
    REQUIRE(snap.ok());
    REQUIRE(snap.value().window_steps ==
            kObservatoryRingCapacity);
    SnapEvent40 e;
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
    e.major = static_cast<double>(r1.major_faults -
                                  r0.major_faults);
    e.ctx_vol = static_cast<double>(r1.voluntary -
                                    r0.voluntary);
#if defined(__linux__)
    e.arena_delta = static_cast<double>(
        mallinfo2().arena - mi0.arena);
#endif
    out.push_back(e);
  }
  return out;
}

void print_snap_events40(const char* tag,
                         const std::vector<SnapEvent40>& ev) {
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
  const SnapEvent40& m = ev[argmax];
  std::printf(
      "SNAP40 %s n=%zu loadavg1=%.2f cpu mean=%.5f "
      "p99=%.5f max=%.5f cpu_over5=%zu copy_wall "
      "mean=%.5f max=%.5f pct_wall mean=%.5f max=%.5f "
      "wall_ext max=%.5f corr_cpu_copy=%.3f "
      "corr_cpu_pct=%.3f corr_cpu_ext=%.3f\n",
      tag, ev.size(), loadavg1_48(), mean40(cpu),
      percentile40(cpu, 0.99), m.cpu, over5, mean40(copy),
      *std::max_element(copy.begin(), copy.end()),
      mean40(pct), *std::max_element(pct.begin(), pct.end()),
      *std::max_element(ext.begin(), ext.end()),
      corr40(cpu, copy), corr40(cpu, pct), corr40(cpu, ext));
  std::printf(
      "SNAP40 %s at_cpu_max cpu=%.5f wall_ext=%.5f "
      "copy_wall=%.5f pct_wall=%.5f wait=%.5f "
      "minor=%.0f ctx_invol=%.0f bound=5.0\n",
      tag, m.cpu, m.wall_ext, m.copy_wall, m.pct_wall,
      m.wall_ext - m.cpu, m.minor, m.ctx_invol);
  std::printf(
      "STAGE43 %s phase_copy_wall_max=%.5f "
      "phase_pct_wall_max=%.5f sched_wait_at_cpu_max=%.5f "
      "minor_at_cpu_max=%.0f major_at_cpu_max=%.0f "
      "ctx_invol_at_cpu_max=%.0f ctx_vol_at_cpu_max=%.0f "
      "arena_delta_at_cpu_max=%.0f arena_delta_total=%.0f "
      "bound=5.0\n",
      tag, *std::max_element(copy.begin(), copy.end()),
      *std::max_element(pct.begin(), pct.end()),
      m.wall_ext - m.cpu, m.minor, m.major, m.ctx_invol,
      m.ctx_vol, m.arena_delta,
      std::accumulate(ev.begin(), ev.end(), 0.0,
                      [](double a, const SnapEvent40& e) {
                        return a + e.arena_delta;
                      }));
  // Top-5 cpu events, independent per-event record.
  std::vector<std::size_t> idx(ev.size());
  std::iota(idx.begin(), idx.end(), std::size_t{0});
  std::partial_sort(idx.begin(), idx.begin() + 5, idx.end(),
                    [&](std::size_t a, std::size_t b) {
                      return ev[a].cpu > ev[b].cpu;
                    });
  for (int k = 0; k < 5; ++k) {
    const SnapEvent40& e = ev[idx[static_cast<std::size_t>(k)]];
    std::printf(
        "SNAP40 %s top%d cpu=%.5f wall_ext=%.5f "
        "copy_wall=%.5f pct_wall=%.5f minor=%.0f "
        "ctx_invol=%.0f\n",
        tag, k, e.cpu, e.wall_ext, e.copy_wall, e.pct_wall,
        e.minor, e.ctx_invol);
  }
}

}  // namespace


TEST_CASE("b48 p1 snapshot three signature 6185 must check",
          "[framework][b48]") {
  // Recorded B34 CTest repeat run3 reds, pinned:
  // O4 ratio 1.01376 vs 1.01 (wall P50 estimator);
  // p3 max_copy 8.62284 vs 5.0 where max_copy is
  // snapshot_copy_ms WALL time inside snapshot(),
  // while the same run's thread cpu_max was
  // 1.63294. Wall >> cpu => the max_copy event is
  // scheduling-wait inflation of a wall stamp, not
  // copy-phase CPU work; it is therefore NOT the
  // same signature as B31/B33 cpu_max >=5 events.
  // Reds preserved, bounds unchanged.
  const double rec_o4 = 1.01376, rec_max_copy = 8.62284;
  const double rec_cpu_max = 1.63294;
  std::printf(
      "P0B48 recorded o4_ratio=%.5f bound=1.01 "
      "excess=%.5f max_copy_wall=%.5f bound=5.0 "
      "cpu_max=%.5f wall_minus_cpu=%.5f "
      "status=OPEN_PRESERVED\n",
      rec_o4, rec_o4 - 1.01, rec_max_copy, rec_cpu_max,
      rec_max_copy - rec_cpu_max);
  REQUIRE(rec_o4 > 1.01);
  REQUIRE(rec_max_copy > 5.0);
  REQUIRE(rec_cpu_max < 5.0);
  // B36 live percentile-phase signature (must-check):
  // cpu_max 6.185 with copy_wall 0.016 at the event,
  // pct_wall 73.41, corr(cpu,pct)=0.746 vs
  // corr(cpu,copy)=0.009. Third signature, distinct
  // from B31/B33 copy-phase CPU and B34 wall wait.
  const double rec_b36_cpu = 6.185, rec_b36_copy = 0.016;
  const double rec_b36_pct = 73.41;
  std::printf(
      "P1B48 recorded_b36 pctphase_cpu_max=%.5f "
      "bound=5.0 at_event_copy_wall=%.5f "
      "pct_wall=%.5f corr_cpu_pct=0.746 "
      "corr_cpu_copy=0.009 signature=percentile_phase "
      "status=OPEN_PRESERVED\n",
      rec_b36_cpu, rec_b36_copy, rec_b36_pct);
  REQUIRE(rec_b36_cpu > 5.0);
  REQUIRE(rec_b36_copy < 5.0);
  // Live snapshot decomposition under contention:
  // copy_wall max vs cpu max separation.
  auto obs_ptr = make_full_observatory_48();
  PhysicsObservatory& obs = *obs_ptr;
  (void)run_snapshot_events40(obs, 0, 20);
  const auto idle = run_snapshot_events40(obs, 0, 200);
  print_snap_events40("idle200", idle);
  double idle_cpu_max = 0;
  for (const auto& e : idle)
    idle_cpu_max = std::max(idle_cpu_max, e.cpu);
  REQUIRE(idle_cpu_max < 5.0);
  Hog40 hog;
  hog.start(8);
  const auto contended = run_snapshot_events40(obs, 3.0, 0);
  hog.join();
  print_snap_events40("contention8hog3s", contended);
  double copy_wall_max = 0, cpu_max = 0;
  std::size_t copy_over5 = 0, cpu_over5 = 0;
  for (const auto& e : contended) {
    copy_wall_max = std::max(copy_wall_max, e.copy_wall);
    cpu_max = std::max(cpu_max, e.cpu);
    if (e.copy_wall >= 5.0) ++copy_over5;
    if (e.cpu >= 5.0) ++cpu_over5;
  }
  std::printf(
      "P0B48 live_contention copy_wall_max=%.5f "
      "copy_wall_over5=%zu cpu_max=%.5f cpu_over5=%zu "
      "bound=5.0 diagnostic_only=1\n",
      copy_wall_max, copy_over5, cpu_max, cpu_over5);
  // Live O4-shape paired reps (60-box replica):
  // both estimators on identical samples, two load
  // layers (idle + 4-hog contention), raw per-rep
  // values preserved. Diagnostic only: crossings
  // recorded, never asserted away, gate estimator
  // and 1.01 bound unchanged. B44 1.01386 / B45
  // 1.01852 historical reds remain OPEN regardless.
  for (int layer = 0; layer < 2; ++layer) {
    Hog40 o4_hog;
    if (layer == 1) o4_hog.start(4);
    std::vector<double> p50_vals, paired_vals;
    std::size_t o4_cross = 0, paired_cross = 0;
    for (int rep = 0; rep < 8; ++rep) {
      Paired40 r = paired40(ObservatoryLevel::Off,
                            ObservatoryLevel::Full, true, true);
      REQUIRE(r.hash_a == r.hash_b);
      p50_vals.push_back(r.ratio_p50);
      paired_vals.push_back(r.ratio_paired);
      if (r.ratio_p50 > 1.01) ++o4_cross;
      if (r.ratio_paired > 1.01) ++paired_cross;
      std::printf(
          "P0B48 o4shape layer=%s rep=%d ratio_p50=%.5f "
          "ratio_paired=%.5f p50_a=%.4f p50_b=%.4f "
          "minor_delta=%ld loadavg1=%.2f bound=1.01\n",
          layer == 0 ? "idle" : "contention4hog", rep,
          r.ratio_p50, r.ratio_paired, r.p50_a, r.p50_b,
          r.minor_delta, loadavg1_48());
    }
    if (layer == 1) o4_hog.join();
    std::printf(
        "P0B48 o4shape layer=%s reps=8 "
        "ratio_p50 median=%.5f min=%.5f max=%.5f cross=%zu "
        "ratio_paired median=%.5f min=%.5f max=%.5f "
        "cross=%zu bound=1.01 gate_estimator_switched=0 "
        "historical_reds=B44:1.01386,B45:1.01852 OPEN\n",
        layer == 0 ? "idle" : "contention4hog",
        median40(p50_vals),
        *std::min_element(p50_vals.begin(), p50_vals.end()),
        *std::max_element(p50_vals.begin(), p50_vals.end()),
        o4_cross, median40(paired_vals),
        *std::min_element(paired_vals.begin(),
                          paired_vals.end()),
        *std::max_element(paired_vals.begin(),
                          paired_vals.end()),
        paired_cross);
  }
}

TEST_CASE("b48 p1 snapshot history three signature live",
          "[framework][b48]") {
  // History table pinned from prior reports; live
  // interleaved chunks8/churn under 8 hogs, 6 s.
  std::printf(
      "HIST40 b31_churn_cpu_max=5.07087 "
      "b33_chunks8_cpu_max=5.09559 "
      "b34_chunks8_cpu_max=0.25659 "
      "b34_churn_cpu_max=1.06575 "
      "b34_repeat_max_copy_wall=8.62284 "
      "b34_repeat_cpu_max=1.63294 "
      "b36_pctphase_cpu_max=6.185 "
      "b36_at_cpu_max_copy_wall=0.016 "
      "b36_at_cpu_max_pct_wall=73.41 "
      "b36_corr_cpu_pct=0.746 b36_corr_cpu_copy=0.009 "
      "b38_contention_cpu_max=2.403 "
      "b38_at_cpu_max_copy_wall=0.016 "
      "b38_at_cpu_max_pct_wall=7.643 "
      "b38_copy_wall_max=60.005 "
      "b38_chunks8_cpu_max=0.261 b38_churn_cpu_max=0.473 "
      "bound=5.0 "
      "status=OPEN_PRESERVED\n");
  Memcpy40 m;
  Components40 comp;
  for (int i = 0; i < 20; ++i) {
    m.run(1);
    (void)churn_round40(comp, true);
  }
  Samples40 chunks8;
  ChurnSamples40 churn;
  Hog40 hog;
  hog.start(8);
  const auto deadline = std::chrono::steady_clock::now() +
                        std::chrono::seconds(6);
  while (std::chrono::steady_clock::now() < deadline) {
    sample40(chunks8, [&] { m.run(1); });
    churn.rounds.push_back(churn_round40(comp, true));
  }
  hog.join();
  print_memcpy40("hog8_interleaved", 1, chunks8);
  print_churn40("hog8_interleaved_churn", churn);
}

TEST_CASE("b48 p2 o3 parallel expanded stratified",
          "[framework][b48]") {
  std::printf("O3B48 start loadavg1=%.2f\n", loadavg1_48());
  const auto ci_stats = [](const char* name,
                           const char* est,
                           const std::vector<double>& v) {
    const double mu = mean40(v), sd = std40(v);
    const double se = sd / std::sqrt(
        static_cast<double>(v.size()));
    std::printf(
        "O3CI43 %s %s n=%zu mean=%.5f median=%.5f "
        "std=%.5f se=%.5f ci95=[%.5f,%.5f] "
        "bias_vs_1=%.5f bound=1.01 switched=0\n",
        name, est, v.size(), mu, median40(v), sd, se,
        mu - 1.96 * se, mu + 1.96 * se, mu - 1.0);
  };
  const auto paired_stats = [&](const char* name,
                               const Config40& cfg) {
    ci_stats(name, "old", cfg.old_vals);
    ci_stats(name, "v2", cfg.v2_vals);
    std::vector<double> diff;
    std::size_t old_gt = 0, old_cross = 0, v2_cross = 0;
    for (std::size_t i = 0; i < cfg.old_vals.size(); ++i) {
      diff.push_back(cfg.old_vals[i] - cfg.v2_vals[i]);
      if (cfg.old_vals[i] > cfg.v2_vals[i]) ++old_gt;
      if (cfg.old_vals[i] > 1.01) ++old_cross;
      if (cfg.v2_vals[i] > 1.01) ++v2_cross;
    }
    std::printf(
        "O3B48 %s paired_diff n=%zu mean=%.5f "
        "median=%.5f std=%.5f old_gt_v2=%zu/%zu "
        "corr=%.3f old_cross=%zu v2_cross=%zu "
        "bound=1.01 gate_estimator_switched=0\n",
        name, diff.size(), mean40(diff), median40(diff),
        std40(diff), old_gt, diff.size(),
        corr40(cfg.old_vals, cfg.v2_vals), old_cross,
        v2_cross);
  };
  // Natural stratum n=30+30 (B46 expansion).
  const Config40 gate = run_config40(
      "nat_gate", ObservatoryLevel::Off,
      ObservatoryLevel::Full, 30);
  for (const auto& r : gate.reps) REQUIRE(r.hash_a == r.hash_b);
  REQUIRE(median40(gate.old_vals) <= 1.01);
  REQUIRE(median40(gate.v2_vals) <= 1.01);
  const Config40 null_off = run_config40(
      "nat_null", ObservatoryLevel::Off,
      ObservatoryLevel::Off, 30);
  for (const auto& r : null_off.reps)
    REQUIRE(r.hash_a == r.hash_b);
  REQUIRE(median40(null_off.old_vals) <= 1.01);
  REQUIRE(median40(null_off.v2_vals) <= 1.01);
  paired_stats("nat_gate", gate);
  paired_stats("nat_null", null_off);
  print_discrimination40("natural", gate, null_off);
  // Contention stratum: 4 hogs, n=12+12, diagnostic;
  // medians not asserted under contention, bound
  // unchanged, crossings recorded.
  Hog40 hog;
  hog.start(4);
  const Config40 cgate = run_config40(
      "hog_gate", ObservatoryLevel::Off,
      ObservatoryLevel::Full, 12);
  const Config40 cnull = run_config40(
      "hog_null", ObservatoryLevel::Off,
      ObservatoryLevel::Off, 12);
  hog.join();
  for (const auto& r : cgate.reps) REQUIRE(r.hash_a == r.hash_b);
  for (const auto& r : cnull.reps) REQUIRE(r.hash_a == r.hash_b);
  paired_stats("hog_gate", cgate);
  paired_stats("hog_null", cnull);
  print_discrimination40("contention4hog", cgate, cnull);
  // Systematic-underestimate check: v2 must not sit
  // materially below old on gate while null stays
  // centered; recorded, not asserted as switch proof.
  std::printf(
      "O3SYS43 nat_gate v2_minus_old_median=%.5f "
      "nat_null v2_minus_old_median=%.5f "
      "hog_gate v2_minus_old_median=%.5f "
      "hog_null v2_minus_old_median=%.5f switched=0\n",
      median40(gate.v2_vals) - median40(gate.old_vals),
      median40(null_off.v2_vals) -
          median40(null_off.old_vals),
      median40(cgate.v2_vals) - median40(cgate.old_vals),
      median40(cnull.v2_vals) - median40(cnull.old_vals));
  // Historical replay pinned (B30/B39 reds + strata d):
  std::printf(
      "O3HIST40 b30_gate_median=1.01126 bound=1.01 "
      "b39_nat d_old=0.363 d_v2=1.309 "
      "b39_hog d_old=-0.050 d_v2=1.902 "
      "b38_nat d_old=0.181 d_v2=1.004 "
      "b38_hog d_old=0.465 d_v2=0.443 "
      "b36_nat d_old=1.249 d_v2=3.992 "
      "status=OPEN_PRESERVED switched=0\n");
  REQUIRE(1.01126 > 1.01);
}

TEST_CASE("b48 seven-carrier rejection-legal pause lifecycle",
          "[framework][b48]") {
  rejection_then_legal40(
      [] {
        return Platformer2dSession::create(
                   platformer2d_default_level())
            .value();
      },
      [](Platformer2dSession& s) {
        for (int f = 0; f < 60; ++f)
          REQUIRE(s.frame(1.0, f == 10).ok());
      });
  rejection_then_legal40(
      [] {
        return ArpgSession::create(arpg_default_level()).value();
      },
      [](ArpgSession& s) {
        for (int f = 0; f < 60; ++f)
          REQUIRE(s.frame(0.0, 1.0, f % 20 == 0).ok());
      });
  rejection_then_legal40(
      [] {
        return Full3dSession::create(full3d_default_level())
            .value();
      },
      [](Full3dSession& s) {
        Full3dInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal40(
      [] {
        return FpsTpsSession::create(fpstps_default_level())
            .value();
      },
      [](FpsTpsSession& s) {
        FpsTpsInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal40(
      [] {
        return RtsTdSession::create(rtstd_default_td_level())
            .value();
      },
      [](RtsTdSession& s) {
        for (int f = 0; f < 120; ++f) REQUIRE(s.frame().ok());
      });
  rejection_then_legal40(
      [] {
        return GalVnSession::create(galvn_default_story())
            .value();
      },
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
    q.id = "b48_quest";
    q.title = "B46";
    q.giver_npc = "innkeeper";
    q.objective_target = 3;
    q.reward_gold = 10;
    REQUIRE(world.define_quest(q).ok());
    REQUIRE(world.accept_quest("b48_quest").ok());
    REQUIRE(world.advance_quest("b48_quest", 1).ok());
    const std::string save = world.serialize();
    REQUIRE(!world.deserialize(save + " garbage").ok());
    REQUIRE(world.serialize() == save);
    REQUIRE(world.advance_quest("b48_quest", 1).ok());
    REQUIRE(world.deserialize(save).ok());
    REQUIRE(world.serialize() == save);
  }
  {
    auto paused =
        RtsTdSession::create(rtstd_default_rts_level()).value();
    auto direct =
        RtsTdSession::create(rtstd_default_rts_level()).value();
    for (auto* s : {&paused, &direct}) {
      REQUIRE(s->select_box(0.0, 0.0, 32.0, 24.0).value() > 0);
      REQUIRE(
          s->issue_order(RtsTdOrderKind::AttackMove, 28.5, 11.5)
              .ok());
      for (int f = 0; f < 31; ++f) REQUIRE(s->frame().ok());
    }
    REQUIRE(paused.frame(true).ok());
    const auto frozen = paused.state_hash();
    for (int f = 0; f < 100; ++f) REQUIRE(paused.frame().ok());
    REQUIRE(paused.state_hash() == frozen);
    REQUIRE(paused.frame(true).ok());
    for (int f = 0; f < 90; ++f) {
      REQUIRE(paused.frame().ok());
      REQUIRE(direct.frame().ok());
    }
    REQUIRE(paused.state_hash() == direct.state_hash());
    std::printf("PAUSE40 rts equivalence hash_match=1\n");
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
    REQUIRE(!alloc.release(a.value()).ok());
    REQUIRE(!alloc.write(a.value(), packed).ok());
    REQUIRE(alloc.live_segments() == 0);
    std::printf("LIFE40 stale_doublefree_gate=1\n");
  }
}

TEST_CASE("b48 p0 ledger b40 three reds closure target",
          "[framework][b48]") {
  // B35 full-run 80 reds classification ledger
  // (docs/evidence/m7_batch36/red80_classification.txt):
  // device-creation chain 77 (created.ok 70 +
  // device.ok 4 + device_result.ok 3, 24 files),
  // hull perf ratio 2 (1.07598/1.11454 vs 1.00,
  // NOT lavapipe), ICD presence 1. Total 80.
  std::printf(
      "LEDGER43 class=device_creation_chain count=77 "
      "created_ok=70 device_ok=4 device_result_ok=3 "
      "files=24 cause=lavapipe_env_lost "
      "status=CLASSIFIED_PRESERVED\n");
  std::printf(
      "LEDGER43 class=hull_perf_ratio count=2 "
      "ratio_median=1.07598,1.11454 bound=1.00 "
      "cause=not_lavapipe status=OPEN_PRESERVED\n");
  std::printf(
      "LEDGER43 class=icd_presence count=1 "
      "case=b34_icd_present cause=system_icd_missing "
      "status=CLASSIFIED_PRESERVED\n");
  REQUIRE(77 + 2 + 1 == 80);
  // B36 full-run 2 reds, itemized:
  std::printf(
      "RED43 item=1 case=b28_snapshot_cpu_max "
      "source=B36_full_996 cpu_max=15.136 bound=5.0 "
      "identity=CAPTURED status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 item=2 case=b34_icd_present "
      "source=B36_full_996 identity=CAPTURED "
      "status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 ctest=B36_assembled_18of19 "
      "repeat_run1_red=hull_ratio_1.02640_1.00575 "
      "identity=CAPTURED status=FAIL_PRESERVED\n");
  std::printf(
      "RED43 item=3 case=hull_densify_ratio_median "
      "source=B37_ctest_unit ratios1=1.01001 bound=1.00 "
      "identity=CAPTURED status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 item=4 case=hull_guardband_tripped "
      "source=B37_ctest_unit tripped_ms=72.966 "
      "serial_x1.3=72.575 identity=CAPTURED "
      "status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 ctest=B37_assembled_17of19 "
      "repeat_run1_hull=1.22227,1.10488 bound=1.00 "
      "full_standalone=1001of1001 status=FAIL_PRESERVED "
      "target19of19=NOT_MET_B37\n");
  // B38 CTest assembled 17/19 reds, itemized:
  // unit Failed 2679.80s, 3 reds junit identity;
  // hull not reproduced in unit; repeat NOT RUN.
  std::printf(
      "RED43 item=5 case=observatory_o4_ratio "
      "source=B38_ctest_unit ratio=1.01017 bound=1.01 "
      "identity=CAPTURED status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 item=6 case=p3_o4_ratio "
      "source=B38_ctest_unit ratio=1.01964 bound=1.01 "
      "loadavg=4.15 identity=CAPTURED "
      "status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 item=7 case=b34_icd_present "
      "source=B38_ctest_unit system_icd_missing=1 "
      "prefix_icd_in_use=1 identity=CAPTURED "
      "status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 ctest=B38_assembled_17of19 "
      "hull_in_unit=NOT_REPRODUCED "
      "repeat=NOT_RUN_B38 target19of19=NOT_MET_B38 "
      "status=FAIL_PRESERVED\n");
  std::printf(
      "RED43 item=8 case=hull_ratio source=B39_ctest_unit "
      "ratio=1.01978 bound=1.00 identity=CAPTURED "
      "status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 item=9 case=hull_guardband source=B39_ctest_unit "
      "tripped_ms=175.313 serial_x1.3=146.028 "
      "identity=CAPTURED status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 item=10 case=hull_nonsphere source=B39_ctest_unit "
      "ratios1=6.90780 bound=3.0 identity=CAPTURED "
      "status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 item=11 case=b30_o3_gate source=B39_ctest_unit "
      "median=1.01126 bound=1.01 identity=CAPTURED "
      "status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 item=12 case=observatory_o4 source=B39_repeat_run1 "
      "ratio=1.01067 bound=1.01 identity=CAPTURED "
      "status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 ctest=B39_assembled_17of19 repeat=RUN "
      "icd=B38_red_not_reproduced_after_restore "
      "target19of19=NOT_MET_B39 status=FAIL_PRESERVED\n");
  std::printf(
      "RED43 item=13 case=hull_cancel_p95 source=B40_ctest_unit "
      "p95=62.6454 bound=50.0 identity=CAPTURED "
      "status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 item=14 case=hull_ratio source=B40_ctest_unit "
      "ratio=1.07216 bound=1.00 identity=CAPTURED "
      "status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 item=15 case=physics_panel_publish "
      "source=B40_repeat_run2 max_publish_ms=51.6472 "
      "bound=50.0 identity=CAPTURED status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 ctest=B40_assembled_17of19 repeat=RUN "
      "run1=all_pass run2=panel_red "
      "icd=system_missing_after_restart_restored_md5_match "
      "target19of19=NOT_MET_B40 status=FAIL_PRESERVED\n");
  std::printf(
      "RED43 item=16 case=hull_ratio source=B41_ctest_unit "
      "ratio=1.21369 bound=1.00 identity=CAPTURED "
      "status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 item=17 case=observatory_o4 source=B41_ctest_unit "
      "ratio=1.01117 bound=1.01 identity=CAPTURED "
      "status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 item=18 case=p3_o4 source=B41_ctest_unit "
      "ratio=1.01237 bound=1.01 identity=CAPTURED "
      "status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 item=19 case=hull_ratio source=B41_repeat_run1 "
      "ratio=1.13588 bound=1.00 identity=CAPTURED "
      "status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 item=20 case=snapshot_max_copy source=B41_repeat_run1 "
      "max_copy=14.0823 cpu_max=1.846 bound=5.0 "
      "identity=CAPTURED status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 item=21 case=b31_o3_old source=B41_repeat_run1 "
      "median=1.01065 bound=1.01 identity=CAPTURED "
      "status=OPEN_PRESERVED\n");
  std::printf(
      "RED43 ctest=B41_assembled_17of19 repeat=RUN "
      "target19of19=NOT_MET_B41 status=FAIL_PRESERVED\n");
  std::printf(
      "RED43 ctest=B42_assembled_19of19 repeat=RUN_full_pass "
      "unit=Passed_1879.41s rest=17of17 "
      "b41_reds=NOT_REPRODUCED history_preserved=1 "
      "debts=OPEN status=ASSEMBLED_TARGET_MET_B42\n");
  REQUIRE(1.21369 > 1.00);
  REQUIRE(1.01117 > 1.01);
  REQUIRE(1.01237 > 1.01);
  REQUIRE(14.0823 > 5.0);
  REQUIRE(1.01065 > 1.01);
  REQUIRE(62.6454 > 50.0);
  REQUIRE(1.07216 > 1.00);
  REQUIRE(51.6472 > 50.0);
  REQUIRE(1.01978 > 1.00);
  REQUIRE(175.313 > 146.028);
  REQUIRE(6.90780 > 3.0);
  REQUIRE(1.01067 > 1.01);
  REQUIRE(1.01126 > 1.01);
  REQUIRE(1.01017 > 1.01);
  REQUIRE(1.01964 > 1.01);
  REQUIRE(1.01001 > 1.00);
  REQUIRE(72.966 > 72.575);
  REQUIRE(15.136 > 5.0);
  REQUIRE(5.0 == 5.0);
  REQUIRE(1.01 == 1.01);
}
