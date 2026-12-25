// WF-M7 batch49: P0 snapshot/repeat run3b separation + classify chain + live decomposition; P2 O4 preregistration two-layer raw; P4 seven-carrier. Thresholds unchanged (5ms, 1.01). WF-M7-BATCH48-REVIEW-001 PARTIAL. Helpers extracted verbatim from batch48 TU (same workload/boundary).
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


// ---- B49 additions ----
// b28 classify28 replica: stall iff copy WALL >= 5,
// product iff TOTAL thread cpu >= 5. cpu_total spans
// copy phase + percentile phase + allocation/other;
// copy_wall spans wall incl. scheduling/lock wait.
// StallProduct therefore does NOT prove copy-phase
// cpu >= 5 (B36 precedent: cpu_max 6.185 with
// at-event copy_wall 0.016, pct_wall 73.41).
enum class Class49 { Normal, Elevated, StallProduct,
                     StallAllocation, StallScheduling };
Class49 classify49(double copy_wall, double cpu_total,
                   long minor_faults, long arena_delta) {
  if (copy_wall < 1.0) return Class49::Normal;
  if (copy_wall < 5.0) return Class49::Elevated;
  if (cpu_total >= 5.0) return Class49::StallProduct;
  if (minor_faults > 0 || arena_delta > 474560)
    return Class49::StallAllocation;
  return Class49::StallScheduling;
}

struct SnapEvent49 {
  std::size_t index = 0;
  double cpu = 0, wall_ext = 0, copy_wall = 0;
  double pct_wall = 0, wait = 0;
  long minor = 0, major = 0, ctx_vol = 0, ctx_invol = 0;
  long arena_delta = 0;
  double loadavg1 = -1;
};

// Exact b27 timing boundary: cpu0, wall0, snapshot(),
// wall1, cpu1. rusage/mallinfo outside cpu window.
std::vector<SnapEvent49> run_snap49(PhysicsObservatory& obs,
                                    double seconds,
                                    int fixed_n) {
  std::vector<SnapEvent49> out;
  const MemoryReport memory{};
  const ShapeCookObservability cook{};
  const RegionObservability regions{};
  const auto deadline = std::chrono::steady_clock::now() +
      std::chrono::duration_cast<std::chrono::steady_clock::
                                    duration>(
          std::chrono::duration<double>(seconds));
  double load = loadavg1_48();
  while (fixed_n > 0
             ? static_cast<int>(out.size()) < fixed_n
             : std::chrono::steady_clock::now() < deadline) {
    if (out.size() % 25 == 0) load = loadavg1_48();
    const Rusage40 r0 = rusage_thread_48();
#if defined(__linux__)
    const long arena0 =
        static_cast<long>(mallinfo2().uordblks);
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
    REQUIRE(snap.value().anomaly_events.size() ==
            kAnomalyEventRingCapacity);
    SnapEvent49 e;
    e.index = out.size();
    e.cpu = cpu1 - cpu0;
    e.wall_ext =
        std::chrono::duration<double, std::milli>(wall1 - wall0)
            .count();
    e.copy_wall = snap.value().snapshot_copy_ms;
    e.pct_wall = snap.value().percentile_compute_ms -
                 snap.value().snapshot_copy_ms;
    e.wait = e.wall_ext - e.cpu;
    e.minor = r1.minor_faults - r0.minor_faults;
    e.major = r1.major_faults - r0.major_faults;
    e.ctx_vol = r1.voluntary - r0.voluntary;
    e.ctx_invol = r1.involuntary - r0.involuntary;
#if defined(__linux__)
    e.arena_delta =
        static_cast<long>(mallinfo2().uordblks) - arena0;
#endif
    e.loadavg1 = load;
    out.push_back(e);
  }
  return out;
}

void print_snap49(const char* tag,
                  const std::vector<SnapEvent49>& ev) {
  std::vector<double> cpu, copy, pct, ext, wait;
  std::size_t cpu_over5 = 0, copy_over5 = 0, stall_prod = 0;
  long minor_tot = 0, ctxi_tot = 0, ctxv_tot = 0;
  for (const auto& e : ev) {
    cpu.push_back(e.cpu); copy.push_back(e.copy_wall);
    pct.push_back(e.pct_wall); ext.push_back(e.wall_ext);
    wait.push_back(e.wait);
    if (e.cpu >= 5.0) ++cpu_over5;
    if (e.copy_wall >= 5.0) ++copy_over5;
    if (classify49(e.copy_wall, e.cpu, e.minor,
                   e.arena_delta) == Class49::StallProduct)
      ++stall_prod;
    minor_tot += e.minor; ctxi_tot += e.ctx_invol;
    ctxv_tot += e.ctx_vol;
  }
  std::printf(
      "SNAP49 %s n=%zu loadavg1=%.2f cpu mean=%.5f "
      "p99=%.5f max=%.5f cpu_over5=%zu copy_wall "
      "mean=%.5f max=%.5f copy_over5=%zu pct_wall "
      "mean=%.5f max=%.5f wall_ext mean=%.5f max=%.5f "
      "wait mean=%.5f max=%.5f stall_product=%zu "
      "minor_total=%ld ctx_invol_total=%ld "
      "ctx_vol_total=%ld corr_cpu_copy=%.3f "
      "corr_cpu_pct=%.3f corr_cpu_wait=%.3f bound=5.0\n",
      tag, ev.size(), loadavg1_48(), mean40(cpu),
      percentile40(cpu, 0.99),
      *std::max_element(cpu.begin(), cpu.end()), cpu_over5,
      mean40(copy),
      *std::max_element(copy.begin(), copy.end()),
      copy_over5, mean40(pct),
      *std::max_element(pct.begin(), pct.end()),
      mean40(ext),
      *std::max_element(ext.begin(), ext.end()),
      mean40(wait),
      *std::max_element(wait.begin(), wait.end()),
      stall_prod, minor_tot, ctxi_tot, ctxv_tot,
      corr40(cpu, copy), corr40(cpu, pct),
      corr40(cpu, wait));
  std::vector<std::size_t> idx(ev.size());
  std::iota(idx.begin(), idx.end(), std::size_t{0});
  std::partial_sort(idx.begin(), idx.begin() + 5, idx.end(),
                    [&](std::size_t a, std::size_t b) {
                      return ev[a].cpu > ev[b].cpu;
                    });
  for (int k = 0; k < 5; ++k) {
    const SnapEvent49& e = ev[idx[static_cast<std::size_t>(k)]];
    std::printf(
        "SNAP49 %s topcpu%d idx=%zu cpu=%.5f "
        "wall_ext=%.5f copy_wall=%.5f pct_wall=%.5f "
        "wait=%.5f minor=%ld major=%ld ctx_vol=%ld "
        "ctx_invol=%ld arena_delta=%ld loadavg1=%.2f\n",
        tag, k, e.index, e.cpu, e.wall_ext, e.copy_wall,
        e.pct_wall, e.wait, e.minor, e.major, e.ctx_vol,
        e.ctx_invol, e.arena_delta, e.loadavg1);
  }
  std::partial_sort(idx.begin(), idx.begin() + 5, idx.end(),
                    [&](std::size_t a, std::size_t b) {
                      return ev[a].copy_wall > ev[b].copy_wall;
                    });
  for (int k = 0; k < 5; ++k) {
    const SnapEvent49& e = ev[idx[static_cast<std::size_t>(k)]];
    std::printf(
        "SNAP49 %s topcopy%d idx=%zu cpu=%.5f "
        "wall_ext=%.5f copy_wall=%.5f pct_wall=%.5f "
        "wait=%.5f minor=%ld ctx_invol=%ld "
        "arena_delta=%ld loadavg1=%.2f\n",
        tag, k, e.index, e.cpu, e.wall_ext, e.copy_wall,
        e.pct_wall, e.wait, e.minor, e.ctx_invol,
        e.arena_delta, e.loadavg1);
  }
}

}  // namespace

TEST_CASE("b49 p0 run3b trace separation classify chain",
          "[framework][b49]") {
  // Recorded B48 repeat run3b (identity captured,
  // docs/evidence/m7_batch48/ctest_full19.txt):
  // b27 contention8hog3s aggregate + b28
  // StallProduct. Aggregate maxes are NOT proven to
  // be one event; ext_max-cpu_max is an aggregate
  // gap, never an event wait. Debt OPEN, 5ms bound
  // unchanged, red preserved.
  const double cpu_max = 7.89668, cpu_mean = 0.09115;
  const double copy_max = 5.46910, pct_max = 67.11213;
  const double ext_max = 67.13616, ext_mean = 0.13445;
  std::printf(
      "P0B49 run3b n=7061 loadavg=1.52 cpu_max=%.5f "
      "cpu_mean=%.5f cpu_max_over_mean=%.1f "
      "copy_wall_max=%.5f pct_wall_max=%.5f "
      "wall_ext_max=%.5f wall_ext_mean=%.5f "
      "aggregate_ext_minus_cpu=%.5f ctx_invol=316 "
      "minor_faults=0 arena_delta=262640 bound=5.0 "
      "maxes_same_event=NOT_PROVEN status=OPEN\n",
      cpu_max, cpu_mean, cpu_max / cpu_mean, copy_max,
      pct_max, ext_max, ext_mean, ext_max - cpu_max);
  REQUIRE(cpu_max > 5.0);
  REQUIRE(copy_max > 5.0);
  REQUIRE(pct_max > 5.0);
  REQUIRE(cpu_max / cpu_mean > 50.0);
  // Classify chain flaw, pinned synthetically: an
  // event with copy_wall>=5 and cpu_total>=5 is
  // StallProduct even if copy-phase cpu is ~0 and
  // all cpu sits in percentile phase (B36 shape).
  REQUIRE(classify49(5.46910, 7.89668, 0, 237280) ==
          Class49::StallProduct);
  REQUIRE(classify49(0.016, 6.185, 0, 237280) ==
          Class49::Normal);
  REQUIRE(classify49(8.62284, 1.63294, 0, 237280) ==
          Class49::StallScheduling);
  std::printf(
      "P0B49 classify_chain stall_product="
      "copy_wall>=5_and_cpu_total>=5 "
      "cpu_total=copy_cpu+pct_cpu+alloc_other "
      "copy_wall=wall_incl_sched_lock_wait "
      "proves_copy_phase_cpu_ge5=0 "
      "b36_precedent_cpu=6.185_copy_wall=0.016_"
      "pct_wall=73.41\n");
  // [b48] independent measurement vs repeat b27:
  // same nominal workload (full ring 600/256, 8 hogs
  // 3s, same cpu/wall boundary), different process
  // position/heap history/per-event instrumentation
  // (rusage+mallinfo2 per event): n 2816 vs 7061.
  std::printf(
      "P0B49 caliber_compare b48_n=2816 "
      "b48_cpu_max=0.43162 b48_copy_max=3.13517 "
      "b48_pct_max=61.52041 repeat_b27_n=7061 "
      "repeat_cpu_max=7.89668 same_workload=1 "
      "same_boundary=1 same_context=0 "
      "throughput_ratio=%.2f\n",
      7061.0 / 2816.0);
  REQUIRE(7061.0 / 2816.0 > 2.0);
  // Minimal fix design (not implemented: root cause
  // not conclusive from aggregate maxes; see
  // docs/design/M7_BATCH49_SNAPSHOT_FIX_DESIGN.md).
  std::printf(
      "P0B49 fix_design implemented=0 "
      "reason=root_cause_not_conclusive "
      "design=phase_cpu_stamps+scratch_reuse+"
      "alloc_reduction bound_unchanged=5.0\n");
}

TEST_CASE("b49 p0 live decomposition percentile replica",
          "[framework][b49]") {
  auto obs_ptr = make_full_observatory_48();
  PhysicsObservatory& obs = *obs_ptr;
  (void)run_snap49(obs, 0, 20);
  const auto idle = run_snap49(obs, 0, 200);
  print_snap49("idle200", idle);
  double idle_cpu_max = 0;
  for (const auto& e : idle)
    idle_cpu_max = std::max(idle_cpu_max, e.cpu);
  REQUIRE(idle_cpu_max < 5.0);
  Hog40 hog;
  hog.start(8);
  const auto contended = run_snap49(obs, 3.0, 0);
  print_snap49("contention8hog3s", contended);
  // External percentile-phase replica: exact product
  // algorithm (per-stage values alloc + 3x
  // nth_element over 600) on copied records, cpu
  // timed under same hogs. Bounds pct-phase cpu
  // independently of copy phase. Diagnostic only.
  const MemoryReport memory{};
  const ShapeCookObservability cook{};
  const RegionObservability regions{};
  auto snap = obs.snapshot(memory, cook, regions, {});
  REQUIRE(snap.ok());
  const auto& records = snap.value().window_records;
  REQUIRE(records.size() == kObservatoryRingCapacity);
  std::vector<double> replica_cpu;
  const auto deadline = std::chrono::steady_clock::now() +
      std::chrono::seconds(3);
  double sink = 0;
  while (std::chrono::steady_clock::now() < deadline) {
    const double cpu0 = thread_cpu_ms_48();
    for (std::size_t stage = 0;
         stage < kPhysicsStageCount; ++stage) {
      std::vector<double> values;
      values.reserve(records.size());
      for (const auto& rec : records)
        values.push_back(rec.stage_ms[stage]);
      for (double p : {50.0, 95.0, 99.0}) {
        const double n =
            static_cast<double>(values.size());
        double rank = std::ceil(p / 100.0 * n);
        if (rank < 1.0) rank = 1.0;
        if (rank > n) rank = n;
        const std::size_t index =
            static_cast<std::size_t>(rank) - 1;
        std::nth_element(
            values.begin(),
            values.begin() +
                static_cast<std::ptrdiff_t>(index),
            values.end());
        sink += values[index];
      }
    }
    replica_cpu.push_back(thread_cpu_ms_48() - cpu0);
  }
  hog.join();
  std::printf(
      "P0B49 pct_replica n=%zu cpu mean=%.5f p99=%.5f "
      "max=%.5f cpu_over5=%zu sink=%.3f "
      "diagnostic_only=1 bound=5.0\n",
      replica_cpu.size(), mean40(replica_cpu),
      percentile40(replica_cpu, 0.99),
      *std::max_element(replica_cpu.begin(),
                        replica_cpu.end()),
      static_cast<std::size_t>(std::count_if(
          replica_cpu.begin(), replica_cpu.end(),
          [](double v) { return v >= 5.0; })),
      sink);
  std::size_t cpu_over5 = 0;
  for (const auto& e : contended)
    if (e.cpu >= 5.0) ++cpu_over5;
  std::printf(
      "P0B49 live_contention cpu_over5=%zu n=%zu "
      "diagnostic_only=1 bound=5.0 debt=OPEN\n",
      cpu_over5, contended.size());
}

TEST_CASE("b49 p2 o4 preregistration two layer raw",
          "[framework][b49]") {
  // Preregistration frozen before live reps (full
  // text docs/design/M7_BATCH49_O4_PREREG.md):
  // primary metric = ratio_p50 (existing gate
  // estimator), bound 1.01 unchanged; paired =
  // diagnostic only, never selected alone, never
  // averaged with p50; layers idle/contention4hog
  // reported separately, never pooled; diagnostic
  // crossings recorded raw and preserved, formal
  // gate remains the existing unit/p3 test; B44
  // 1.01386 / B45 1.01852 historical reds OPEN.
  std::printf(
      "P2B49 prereg primary=ratio_p50 bound=1.01 "
      "paired=diagnostic_only layers=idle,"
      "contention4hog pooled=0 averaged=0 "
      "gate_switched=0 historical_reds="
      "B44:1.01386,B45:1.01852 OPEN\n");
  REQUIRE(1.01386 > 1.01);
  REQUIRE(1.01852 > 1.01);
  for (int layer = 0; layer < 2; ++layer) {
    Hog40 o4_hog;
    if (layer == 1) o4_hog.start(4);
    std::vector<double> p50_vals, paired_vals;
    std::size_t p50_cross = 0, paired_cross = 0;
    for (int rep = 0; rep < 8; ++rep) {
      Paired40 r = paired40(ObservatoryLevel::Off,
                            ObservatoryLevel::Full, true,
                            true);
      REQUIRE(r.hash_a == r.hash_b);
      p50_vals.push_back(r.ratio_p50);
      paired_vals.push_back(r.ratio_paired);
      if (r.ratio_p50 > 1.01) ++p50_cross;
      if (r.ratio_paired > 1.01) ++paired_cross;
      std::printf(
          "P2B49 o4 layer=%s rep=%d ratio_p50=%.5f "
          "ratio_paired=%.5f p50_a=%.4f p50_b=%.4f "
          "minor_delta=%ld loadavg1=%.2f bound=1.01\n",
          layer == 0 ? "idle" : "contention4hog", rep,
          r.ratio_p50, r.ratio_paired, r.p50_a, r.p50_b,
          r.minor_delta, loadavg1_48());
    }
    if (layer == 1) o4_hog.join();
    std::printf(
        "P2B49 o4 layer=%s reps=8 ratio_p50 "
        "median=%.5f min=%.5f max=%.5f cross=%zu "
        "ratio_paired median=%.5f min=%.5f max=%.5f "
        "cross=%zu bound=1.01 gate_switched=0\n",
        layer == 0 ? "idle" : "contention4hog",
        median40(p50_vals),
        *std::min_element(p50_vals.begin(), p50_vals.end()),
        *std::max_element(p50_vals.begin(), p50_vals.end()),
        p50_cross, median40(paired_vals),
        *std::min_element(paired_vals.begin(),
                          paired_vals.end()),
        *std::max_element(paired_vals.begin(),
                          paired_vals.end()),
        paired_cross);
  }
}
TEST_CASE("b49 seven-carrier rejection-legal pause lifecycle",
          "[framework][b49]") {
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
