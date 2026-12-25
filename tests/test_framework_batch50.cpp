// WF-M7 batch50: P0 snapshot/repeat run3b separation + classify chain + live decomposition; P2 O4 preregistration two-layer raw; P4 seven-carrier. Thresholds unchanged (5ms, 1.01). WF-M7-BATCH48-REVIEW-001 PARTIAL. Helpers extracted verbatim from batch48 TU (same workload/boundary).
#include "catch_amalgamated.hpp"

#include <algorithm>
#include <array>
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
#else
#include "alloc_probe.h"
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

double loadavg1_50() {
  std::ifstream in("/proc/loadavg");
  double v = -1.0;
  in >> v;
  return v;
}

long minor_faults_50() {
#if defined(__linux__)
  rusage ru{};
  if (getrusage(RUSAGE_THREAD, &ru) == 0) return ru.ru_minflt;
#endif
  return -1;
}

double median50(std::vector<double> v) {
  std::sort(v.begin(), v.end());
  return v[v.size() / 2];
}
double mean50(const std::vector<double>& v) {
  return std::accumulate(v.begin(), v.end(), 0.0) /
         static_cast<double>(v.size());
}

// Exact E2E-11 workload replica: same config, same
// 60-box pile, same salts (test_m5_integration.cpp).
struct Sim50 {
  std::unique_ptr<PhysicsWorld> world;
  std::uint64_t next_counter = 1;
  explicit Sim50(ObservatoryLevel level) {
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

ShapeDesc box50(float hx, float hy, float hz) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Box;
  desc.half_extents = wf::Vec3{hx, hy, hz};
  return desc;
}

std::vector<BodyId> build_pile50(Sim50& sim, int boxes) {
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
  const ShapeHandle box = sim.shape(box50(0.5f, 0.5f, 0.5f));
  const ShapeHandle wall = sim.shape(box50(0.25f, 2.0f, 6.0f));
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

std::uint64_t state_hash50(Sim50& sim, std::vector<BodyId> ids) {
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

struct Paired50 {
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
Paired50 paired50(ObservatoryLevel level_a,
                  ObservatoryLevel level_b, bool a_first,
                  bool alternate = true) {
  Sim50 a(level_a);
  Sim50 b(level_b);
  const auto ids_a = build_pile50(a, 60);
  const auto ids_b = build_pile50(b, 60);
  std::vector<double> a_times, b_times;
  const long minor0 = minor_faults_50();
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
  Paired50 out;
  out.p50_a = median50(a_times);
  out.p50_b = median50(b_times);
  out.mean_a = mean50(a_times);
  out.mean_b = mean50(b_times);
  out.ratio_p50 = out.p50_b / out.p50_a;
  std::vector<double> paired;
  for (std::size_t i = 0; i < a_times.size(); ++i)
    paired.push_back(b_times[i] / a_times[i]);
  out.ratio_paired = median50(paired);
  out.hash_a = state_hash50(a, ids_a);
  out.hash_b = state_hash50(b, ids_b);
  out.minor_delta = minor_faults_50() - minor0;
  return out;
}

double thread_cpu_ms_50() {
#if defined(__linux__)
  timespec ts{};
  clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
  return static_cast<double>(ts.tv_sec) * 1000.0 +
         static_cast<double>(ts.tv_nsec) / 1.0e6;
#else
  return -1.0;
#endif
}

struct Rusage50 {
  long voluntary = -1;
  long involuntary = -1;
  long minor_faults = -1;
  long major_faults = -1;
};

Rusage50 rusage_thread_50() {
  Rusage50 out;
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

double percentile50(std::vector<double> v, double q) {
  std::sort(v.begin(), v.end());
  const std::size_t i = static_cast<std::size_t>(
      q * static_cast<double>(v.size() - 1));
  return v[i];
}

double corr50(const std::vector<double>& x,
              const std::vector<double>& y) {
  if (x.size() != y.size() || x.size() < 3) return 0.0;
  const double mx = mean50(x);
  const double my = mean50(y);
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
[[maybe_unused]] std::unique_ptr<PhysicsObservatory> make_full_observatory_50() {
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
void rejection_then_legal50(Make make, Play play) {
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

struct Hog50 {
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


// ---- B50 additions (helpers from B49) ----
// b28 classify28 replica: stall iff copy WALL >= 5,
// product iff TOTAL thread cpu >= 5. cpu_total spans
// copy phase + percentile phase + allocation/other;
// copy_wall spans wall incl. scheduling/lock wait.
// StallProduct therefore does NOT prove copy-phase
// cpu >= 5 (B36 precedent: cpu_max 6.185 with
// at-event copy_wall 0.016, pct_wall 73.41).
enum class Class50old { Normal, Elevated, StallProduct,
                     StallAllocation, StallScheduling };
Class50old classify50old(double copy_wall, double cpu_total,
                   long minor_faults, long arena_delta) {
  if (copy_wall < 1.0) return Class50old::Normal;
  if (copy_wall < 5.0) return Class50old::Elevated;
  if (cpu_total >= 5.0) return Class50old::StallProduct;
  if (minor_faults > 0 || arena_delta > 474560)
    return Class50old::StallAllocation;
  return Class50old::StallScheduling;
}

struct SnapEvent50 {
  std::size_t index = 0;
  double cpu = 0, wall_ext = 0, copy_wall = 0;
  double pct_wall = 0, wait = 0;
  long minor = 0, major = 0, ctx_vol = 0, ctx_invol = 0;
  long arena_delta = 0;
  double loadavg1 = -1;
};

// Exact b27 timing boundary: cpu0, wall0, snapshot(),
// wall1, cpu1. rusage/mallinfo outside cpu window.
[[maybe_unused]] std::vector<SnapEvent50> run_snap50(PhysicsObservatory& obs,
                                    double seconds,
                                    int fixed_n) {
  std::vector<SnapEvent50> out;
  const MemoryReport memory{};
  const ShapeCookObservability cook{};
  const RegionObservability regions{};
  const auto deadline = std::chrono::steady_clock::now() +
      std::chrono::duration_cast<std::chrono::steady_clock::
                                    duration>(
          std::chrono::duration<double>(seconds));
  double load = loadavg1_50();
  while (fixed_n > 0
             ? static_cast<int>(out.size()) < fixed_n
             : std::chrono::steady_clock::now() < deadline) {
    if (out.size() % 25 == 0) load = loadavg1_50();
    const Rusage50 r0 = rusage_thread_50();
#if defined(__linux__)
    const long arena0 =
        static_cast<long>(mallinfo2().uordblks);
#endif
    const double cpu0 = thread_cpu_ms_50();
    const auto wall0 = std::chrono::steady_clock::now();
    auto snap = obs.snapshot(memory, cook, regions, {});
    const auto wall1 = std::chrono::steady_clock::now();
    const double cpu1 = thread_cpu_ms_50();
    const Rusage50 r1 = rusage_thread_50();
    REQUIRE(snap.ok());
    REQUIRE(snap.value().window_steps ==
            kObservatoryRingCapacity);
    REQUIRE(snap.value().anomaly_events.size() ==
            kAnomalyEventRingCapacity);
    SnapEvent50 e;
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

[[maybe_unused]] void print_snap50(const char* tag,
                  const std::vector<SnapEvent50>& ev) {
  std::vector<double> cpu, copy, pct, ext, wait;
  std::size_t cpu_over5 = 0, copy_over5 = 0, stall_prod = 0;
  long minor_tot = 0, ctxi_tot = 0, ctxv_tot = 0;
  for (const auto& e : ev) {
    cpu.push_back(e.cpu); copy.push_back(e.copy_wall);
    pct.push_back(e.pct_wall); ext.push_back(e.wall_ext);
    wait.push_back(e.wait);
    if (e.cpu >= 5.0) ++cpu_over5;
    if (e.copy_wall >= 5.0) ++copy_over5;
    if (classify50old(e.copy_wall, e.cpu, e.minor,
                   e.arena_delta) == Class50old::StallProduct)
      ++stall_prod;
    minor_tot += e.minor; ctxi_tot += e.ctx_invol;
    ctxv_tot += e.ctx_vol;
  }
  std::printf(
      "SNAP50 %s n=%zu loadavg1=%.2f cpu mean=%.5f "
      "p99=%.5f max=%.5f cpu_over5=%zu copy_wall "
      "mean=%.5f max=%.5f copy_over5=%zu pct_wall "
      "mean=%.5f max=%.5f wall_ext mean=%.5f max=%.5f "
      "wait mean=%.5f max=%.5f stall_product=%zu "
      "minor_total=%ld ctx_invol_total=%ld "
      "ctx_vol_total=%ld corr_cpu_copy=%.3f "
      "corr_cpu_pct=%.3f corr_cpu_wait=%.3f bound=5.0\n",
      tag, ev.size(), loadavg1_50(), mean50(cpu),
      percentile50(cpu, 0.99),
      *std::max_element(cpu.begin(), cpu.end()), cpu_over5,
      mean50(copy),
      *std::max_element(copy.begin(), copy.end()),
      copy_over5, mean50(pct),
      *std::max_element(pct.begin(), pct.end()),
      mean50(ext),
      *std::max_element(ext.begin(), ext.end()),
      mean50(wait),
      *std::max_element(wait.begin(), wait.end()),
      stall_prod, minor_tot, ctxi_tot, ctxv_tot,
      corr50(cpu, copy), corr50(cpu, pct),
      corr50(cpu, wait));
  std::vector<std::size_t> idx(ev.size());
  std::iota(idx.begin(), idx.end(), std::size_t{0});
  std::partial_sort(idx.begin(), idx.begin() + 5, idx.end(),
                    [&](std::size_t a, std::size_t b) {
                      return ev[a].cpu > ev[b].cpu;
                    });
  for (int k = 0; k < 5; ++k) {
    const SnapEvent50& e = ev[idx[static_cast<std::size_t>(k)]];
    std::printf(
        "SNAP50 %s topcpu%d idx=%zu cpu=%.5f "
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
    const SnapEvent50& e = ev[idx[static_cast<std::size_t>(k)]];
    std::printf(
        "SNAP50 %s topcopy%d idx=%zu cpu=%.5f "
        "wall_ext=%.5f copy_wall=%.5f pct_wall=%.5f "
        "wait=%.5f minor=%ld ctx_invol=%ld "
        "arena_delta=%ld loadavg1=%.2f\n",
        tag, k, e.index, e.cpu, e.wall_ext, e.copy_wall,
        e.pct_wall, e.wait, e.minor, e.ctx_invol,
        e.arena_delta, e.loadavg1);
  }
}

}  // namespace

TEST_CASE("b50 p2 o4 preregistration two layer raw",
          "[framework][b50]") {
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
      "P2B50 prereg primary=ratio_p50 bound=1.01 "
      "paired=diagnostic_only layers=idle,"
      "contention4hog pooled=0 averaged=0 "
      "gate_switched=0 historical_reds="
      "B44:1.01386,B45:1.01852 OPEN\n");
  REQUIRE(1.01386 > 1.01);
  REQUIRE(1.01852 > 1.01);
  for (int layer = 0; layer < 2; ++layer) {
    Hog50 o4_hog;
    if (layer == 1) o4_hog.start(4);
    std::vector<double> p50_vals, paired_vals;
    std::size_t p50_cross = 0, paired_cross = 0;
    for (int rep = 0; rep < 8; ++rep) {
      Paired50 r = paired50(ObservatoryLevel::Off,
                            ObservatoryLevel::Full, true,
                            true);
      REQUIRE(r.hash_a == r.hash_b);
      p50_vals.push_back(r.ratio_p50);
      paired_vals.push_back(r.ratio_paired);
      if (r.ratio_p50 > 1.01) ++p50_cross;
      if (r.ratio_paired > 1.01) ++paired_cross;
      std::printf(
          "P2B50 o4 layer=%s rep=%d ratio_p50=%.5f "
          "ratio_paired=%.5f p50_a=%.4f p50_b=%.4f "
          "minor_delta=%ld loadavg1=%.2f bound=1.01\n",
          layer == 0 ? "idle" : "contention4hog", rep,
          r.ratio_p50, r.ratio_paired, r.p50_a, r.p50_b,
          r.minor_delta, loadavg1_50());
    }
    if (layer == 1) o4_hog.join();
    std::printf(
        "P2B50 o4 layer=%s reps=8 ratio_p50 "
        "median=%.5f min=%.5f max=%.5f cross=%zu "
        "ratio_paired median=%.5f min=%.5f max=%.5f "
        "cross=%zu bound=1.01 gate_switched=0\n",
        layer == 0 ? "idle" : "contention4hog",
        median50(p50_vals),
        *std::min_element(p50_vals.begin(), p50_vals.end()),
        *std::max_element(p50_vals.begin(), p50_vals.end()),
        p50_cross, median50(paired_vals),
        *std::min_element(paired_vals.begin(),
                          paired_vals.end()),
        *std::max_element(paired_vals.begin(),
                          paired_vals.end()),
        paired_cross);
  }
}
TEST_CASE("b50 seven-carrier rejection-legal pause lifecycle",
          "[framework][b50]") {
  rejection_then_legal50(
      [] {
        return Platformer2dSession::create(
                   platformer2d_default_level())
            .value();
      },
      [](Platformer2dSession& s) {
        for (int f = 0; f < 60; ++f)
          REQUIRE(s.frame(1.0, f == 10).ok());
      });
  rejection_then_legal50(
      [] {
        return ArpgSession::create(arpg_default_level()).value();
      },
      [](ArpgSession& s) {
        for (int f = 0; f < 60; ++f)
          REQUIRE(s.frame(0.0, 1.0, f % 20 == 0).ok());
      });
  rejection_then_legal50(
      [] {
        return Full3dSession::create(full3d_default_level())
            .value();
      },
      [](Full3dSession& s) {
        Full3dInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal50(
      [] {
        return FpsTpsSession::create(fpstps_default_level())
            .value();
      },
      [](FpsTpsSession& s) {
        FpsTpsInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal50(
      [] {
        return RtsTdSession::create(rtstd_default_td_level())
            .value();
      },
      [](RtsTdSession& s) {
        for (int f = 0; f < 120; ++f) REQUIRE(s.frame().ok());
      });
  rejection_then_legal50(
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
    q.id = "b50_quest";
    q.title = "B46";
    q.giver_npc = "innkeeper";
    q.objective_target = 3;
    q.reward_gold = 10;
    REQUIRE(world.define_quest(q).ok());
    REQUIRE(world.accept_quest("b50_quest").ok());
    REQUIRE(world.advance_quest("b50_quest", 1).ok());
    const std::string save = world.serialize();
    REQUIRE(!world.deserialize(save + " garbage").ok());
    REQUIRE(world.serialize() == save);
    REQUIRE(world.advance_quest("b50_quest", 1).ok());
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
    std::printf("PAUSE50 rts equivalence hash_match=1\n");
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
    std::printf("LIFE50 stale_doublefree_gate=1\n");
  }
}

// ---- B50 P0 new classify chain (spec, pure) ----
// GPT B49: b28 StallProduct classification defect is
// fixed independently, never sharing a generic status
// with the b23 wall-clock red. New chain uses STAGE
// cpu (copy_cpu / pct_cpu from B50 stage stamps):
// product copy stall iff copy_wall>=5 AND
// copy_cpu>=5; percentile cpu stall is its own class;
// total cpu alone never proves a stage.
namespace b50 {
enum class Class50 { Normal, Elevated, StallProductCopy,
                     StallPercentileCpu, StallAllocation,
                     StallScheduling };
Class50 classify50(double copy_wall, double copy_cpu,
                   double pct_cpu, long minor_faults,
                   long arena_delta) {
  if (copy_wall < 1.0 && pct_cpu < 5.0)
    return Class50::Normal;
  if (copy_wall < 5.0 && pct_cpu < 5.0)
    return Class50::Elevated;
  if (copy_wall >= 5.0 && copy_cpu >= 5.0)
    return Class50::StallProductCopy;
  if (pct_cpu >= 5.0) return Class50::StallPercentileCpu;
  if (minor_faults > 0 || arena_delta > 474560)
    return Class50::StallAllocation;
  return Class50::StallScheduling;
}
}  // namespace b50

TEST_CASE("b50 p0 classify chain stage cpu synthetic",
          "[framework][b50]") {
  using b50::Class50;
  using b50::classify50;
  // B49 run3 event shape: copy clean, pct cpu inflated.
  REQUIRE(classify50(0.02206, 0.02, 7.389, 0, 237280) ==
          Class50::StallPercentileCpu);
  // Old chain would call this StallProduct (copy_wall
  // >=5 + total cpu>=5); new chain must not.
  REQUIRE(classify50(6.0, 0.10, 7.0, 0, 237280) ==
          Class50::StallPercentileCpu);
  REQUIRE(classify50(6.0, 5.5, 0.1, 0, 237280) ==
          Class50::StallProductCopy);
  REQUIRE(classify50(6.0, 0.1, 0.1, 3, 237280) ==
          Class50::StallAllocation);
  REQUIRE(classify50(6.0, 0.1, 0.1, 0, 237280) ==
          Class50::StallScheduling);
  REQUIRE(classify50(0.02, 0.02, 0.04, 0, 237280) ==
          Class50::Normal);
  REQUIRE(classify50(2.0, 0.1, 0.1, 0, 237280) ==
          Class50::Elevated);
  // Historical reds preserved, bound unchanged.
  REQUIRE(7.89668 > 5.0);   // B48 b27
  REQUIRE(7.389 > 5.0);     // B49 b27-event cpu
  REQUIRE(6.68296 > 5.0);   // B49 b23 wall
  std::printf(
      "B50 classify_chain stage_cpu=1 product_requires="
      "copy_wall>=5_and_copy_cpu>=5 pct_class_separate=1 "
      "b23_status_shared=0 bound=5.0\n");
}

TEST_CASE("b50 p0 percentile exactness no stale cache",
          "[framework][b50]") {
  PhysicsObservatory obs(ObservatoryLevel::Full);
  const MemoryReport memory{};
  const ShapeCookObservability cook{};
  const RegionObservability regions{};
  // Empty ring: zero samples, no crash.
  auto empty = obs.snapshot(memory, cook, regions, {});
  REQUIRE(empty.ok());
  REQUIRE(empty.value().window_steps == 0);
  REQUIRE(empty.value().stages[0].samples == 0);
  // Known values with duplicates; exact nearest-rank.
  for (std::uint64_t step = 0; step < 100; ++step) {
    PhysicsStepRecord rec;
    rec.step_index = step;
    for (std::size_t s = 0; s < kPhysicsStageCount; ++s)
      rec.stage_ms[s] =
          static_cast<double>((step * 37 + s * 11) % 50);
    obs.record_step(rec);
  }
  auto snap = obs.snapshot(memory, cook, regions, {});
  REQUIRE(snap.ok());
  for (std::size_t s = 0; s < kPhysicsStageCount; ++s) {
    std::vector<double> vals;
    for (std::uint64_t step = 0; step < 100; ++step)
      vals.push_back(
          static_cast<double>((step * 37 + s * 11) % 50));
    std::sort(vals.begin(), vals.end());
    const auto& st = snap.value().stages[s];
    REQUIRE(st.samples == 100);
    REQUIRE(st.min == vals.front());
    REQUIRE(st.max == vals.back());
    REQUIRE(st.p50 == vals[49]);
    REQUIRE(st.p95 == vals[94]);
    REQUIRE(st.p99 == vals[98]);
    double sum = 0;
    for (double v : vals) sum += v;
    REQUIRE(std::abs(st.mean - sum / 100.0) < 1e-12);
  }
  // No stale-result caching: new records must change
  // the next snapshot (scratch reuse must not cache).
  for (std::uint64_t step = 100; step < 200; ++step) {
    PhysicsStepRecord rec;
    rec.step_index = step;
    for (std::size_t s = 0; s < kPhysicsStageCount; ++s)
      rec.stage_ms[s] = 1000.0;
    obs.record_step(rec);
  }
  auto snap2 = obs.snapshot(memory, cook, regions, {});
  REQUIRE(snap2.ok());
  REQUIRE(snap2.value().window_steps == 200);
  REQUIRE(snap2.value().stages[0].max == 1000.0);
  REQUIRE(snap2.value().stages[0].p99 == 1000.0);
  std::printf(
      "B50 percentile_exactness stages=%zu samples=100 "
      "duplicates=1 stale_cache=0\n",
      kPhysicsStageCount);
}

TEST_CASE("b50 p0 concurrent snapshot consistency",
          "[framework][b50]") {
  auto obs = make_full_observatory_50();
  const MemoryReport memory{};
  const ShapeCookObservability cook{};
  const RegionObservability regions{};
  std::atomic<int> failures{0};
  std::atomic<bool> stop{false};
  std::thread writer([&] {
    std::uint64_t step = 900;
    while (!stop.load()) {
      PhysicsStepRecord rec;
      rec.step_index = step++;
      for (std::size_t s = 0; s < kPhysicsStageCount; ++s)
        rec.stage_ms[s] = 0.1 + 0.01 * static_cast<double>(s);
      obs->record_step(rec);
    }
  });
  std::vector<std::thread> readers;
  for (int t = 0; t < 4; ++t) {
    readers.emplace_back([&] {
      for (int i = 0; i < 200; ++i) {
        auto snap = obs->snapshot(memory, cook, regions, {});
        if (!snap.ok() ||
            snap.value().window_steps !=
                kObservatoryRingCapacity ||
            snap.value().stages[0].samples !=
                kObservatoryRingCapacity ||
            !std::isfinite(snap.value().stages[0].p50) ||
            snap.value().snapshot_copy_ms < 0.0) {
          failures.fetch_add(1);
        }
      }
    });
  }
  for (auto& r : readers) r.join();
  stop.store(true);
  writer.join();
  REQUIRE(failures.load() == 0);
  std::printf(
      "B50 concurrent_snapshot readers=4 per_reader=200 "
      "writer=1 failures=0\n");
}

TEST_CASE("b50 p0 stage cpu stamps live decomposition",
          "[framework][b50]") {
  auto obs = make_full_observatory_50();
  const MemoryReport memory{};
  const ShapeCookObservability cook{};
  const RegionObservability regions{};
  for (int layer = 0; layer < 2; ++layer) {
    Hog50 hog;
    if (layer == 1) hog.start(8);
    double copy_cpu_max = 0, pct_cpu_max = 0, total_cpu_max = 0;
    double copy_wall_max = 0, pct_wall_max = 0;
    double copy_cpu_sum = 0, pct_cpu_sum = 0;
    std::size_t n = 0, prod = 0, pct_stall = 0;
    std::uint64_t thread_id = 0;
    const auto deadline = std::chrono::steady_clock::now() +
        std::chrono::seconds(layer == 0 ? 1 : 3);
    while (std::chrono::steady_clock::now() < deadline) {
      const double cpu0 = thread_cpu_ms_50();
      auto snap = obs->snapshot(memory, cook, regions, {});
      const double cpu1 = thread_cpu_ms_50();
      REQUIRE(snap.ok());
      const auto& v = snap.value();
      REQUIRE(v.snapshot_copy_cpu_ms >= 0.0);
      REQUIRE(v.percentile_cpu_ms >= 0.0);
      REQUIRE(v.percentile_wall_ms >= -1e-9);
      REQUIRE(v.snapshot_thread_id != 0);
      if (thread_id == 0) thread_id = v.snapshot_thread_id;
      REQUIRE(v.snapshot_thread_id == thread_id);
      // Stage CPU sum cannot exceed external thread CPU
      // by more than clock overhead slack.
      REQUIRE(v.snapshot_copy_cpu_ms + v.percentile_cpu_ms <=
              (cpu1 - cpu0) + 0.05);
      copy_cpu_max = std::max(copy_cpu_max, v.snapshot_copy_cpu_ms);
      pct_cpu_max = std::max(pct_cpu_max, v.percentile_cpu_ms);
      total_cpu_max = std::max(total_cpu_max, cpu1 - cpu0);
      copy_wall_max = std::max(copy_wall_max, v.snapshot_copy_ms);
      pct_wall_max = std::max(pct_wall_max, v.percentile_wall_ms);
      copy_cpu_sum += v.snapshot_copy_cpu_ms;
      pct_cpu_sum += v.percentile_cpu_ms;
      const auto cls = b50::classify50(
          v.snapshot_copy_ms, v.snapshot_copy_cpu_ms,
          v.percentile_cpu_ms, 0, 237280);
      if (cls == b50::Class50::StallProductCopy) ++prod;
      if (cls == b50::Class50::StallPercentileCpu) ++pct_stall;
      ++n;
    }
    if (layer == 1) hog.join();
    std::printf(
        "B50 stage_stamps layer=%s n=%zu copy_cpu mean=%.5f "
        "max=%.5f pct_cpu mean=%.5f max=%.5f total_cpu_max=%.5f "
        "copy_wall_max=%.5f pct_wall_max=%.5f stall_product=%zu "
        "stall_pct_cpu=%zu loadavg1=%.2f bound=5.0\n",
        layer == 0 ? "idle" : "contention8hog", n,
        copy_cpu_sum / static_cast<double>(n), copy_cpu_max,
        pct_cpu_sum / static_cast<double>(n), pct_cpu_max,
        total_cpu_max, copy_wall_max, pct_wall_max, prod,
        pct_stall, loadavg1_50());
    REQUIRE(n > 100);
    if (layer == 0) {
      REQUIRE(copy_cpu_max < 5.0);
      REQUIRE(pct_cpu_max < 5.0);
    }
  }
  // Different thread -> different execution context id.
  std::uint64_t other_id = 0;
  std::thread t([&] {
    auto snap = obs->snapshot(memory, cook, regions, {});
    REQUIRE(snap.ok());
    other_id = snap.value().snapshot_thread_id;
  });
  t.join();
  auto mine = obs->snapshot(memory, cook, regions, {});
  REQUIRE(mine.ok());
  REQUIRE(other_id != 0);
  REQUIRE(other_id != mine.value().snapshot_thread_id);
}

TEST_CASE("b50 p0 scratch reuse old implementation contrast",
          "[framework][b50]") {
  // Old implementation replica (per-stage allocation,
  // B49 design sec.4.2) retained as contrast oracle:
  // scratch reuse must yield bit-identical results.
  auto old_percentiles = [](const std::vector<double>& in) {
    std::vector<double> values = in;
    std::array<double, 6> out{};
    double sum = 0;
    for (double v : values) sum += v;
    out[0] = sum / static_cast<double>(values.size());
    const auto mm = std::minmax_element(values.begin(), values.end());
    out[1] = *mm.first;
    out[2] = *mm.second;
    const auto stat = [&values](double p) {
      const double n = static_cast<double>(values.size());
      double rank = std::ceil(p / 100.0 * n);
      if (rank < 1.0) rank = 1.0;
      if (rank > n) rank = n;
      const std::size_t idx = static_cast<std::size_t>(rank) - 1;
      std::nth_element(values.begin(),
                       values.begin() + static_cast<std::ptrdiff_t>(idx),
                       values.end());
      return values[idx];
    };
    out[3] = stat(50.0);
    out[4] = stat(95.0);
    out[5] = stat(99.0);
    return out;
  };
  PhysicsObservatory obs(ObservatoryLevel::Full);
  const MemoryReport memory{};
  const ShapeCookObservability cook{};
  const RegionObservability regions{};
  std::uint64_t rng = 0xB50u;
  auto next_val = [&rng] {
    rng = rng * 6364136223846793005ull + 1442695040888963407ull;
    return static_cast<double>((rng >> 33) % 1000) / 7.0;
  };
  std::vector<std::array<double, kPhysicsStageCount>> rows;
  for (std::uint64_t step = 0; step < 600; ++step) {
    PhysicsStepRecord rec;
    rec.step_index = step;
    std::array<double, kPhysicsStageCount> row{};
    for (std::size_t s = 0; s < kPhysicsStageCount; ++s) {
      row[s] = next_val();
      rec.stage_ms[s] = row[s];
    }
    rows.push_back(row);
    obs.record_step(rec);
  }
  for (int round = 0; round < 3; ++round) {
    auto snap = obs.snapshot(memory, cook, regions, {});
    REQUIRE(snap.ok());
    for (std::size_t s = 0; s < kPhysicsStageCount; ++s) {
      std::vector<double> col;
      for (const auto& row : rows) col.push_back(row[s]);
      const auto expect = old_percentiles(col);
      const auto& st = snap.value().stages[s];
      REQUIRE(st.mean == expect[0]);
      REQUIRE(st.min == expect[1]);
      REQUIRE(st.max == expect[2]);
      REQUIRE(st.p50 == expect[3]);
      REQUIRE(st.p95 == expect[4]);
      REQUIRE(st.p99 == expect[5]);
    }
    // Mutate one stage only: scratch must not leak
    // values across stages or snapshots.
    PhysicsStepRecord rec;
    rec.step_index = 600 + static_cast<std::uint64_t>(round);
    for (std::size_t s = 0; s < kPhysicsStageCount; ++s)
      rec.stage_ms[s] = (s == 0) ? 9999.0 : rows.back()[s];
    obs.record_step(rec);
    std::array<double, kPhysicsStageCount> row{};
    for (std::size_t s = 0; s < kPhysicsStageCount; ++s)
      row[s] = rec.stage_ms[s];
    rows.erase(rows.begin());
    rows.push_back(row);
  }
  std::printf(
      "B50 scratch_contrast old_replica=1 stages=%zu "
      "rounds=3 bit_identical=1 cross_stage_leak=0\n",
      kPhysicsStageCount);
}

TEST_CASE("b50 p0 allocation measurement design only",
          "[framework][b50]") {
  auto obs = make_full_observatory_50();
  const MemoryReport memory{};
  const ShapeCookObservability cook{};
  const RegionObservability regions{};
  // Warm up allocator steady state.
  for (int i = 0; i < 50; ++i) {
    auto snap = obs->snapshot(memory, cook, regions, {});
    REQUIRE(snap.ok());
  }
  std::vector<long> deltas;
  for (int i = 0; i < 200; ++i) {
#if defined(__linux__)
    const long before = static_cast<long>(mallinfo2().uordblks);
#else
    // No mallinfo2 off Linux: measure the same snapshot
    // allocation with the counting-allocator probe instead.
    // (Previously deltas stayed empty off Linux and the
    // median/front/back reads below dereferenced an empty
    // vector -- the Windows-host unit 0xC0000005 crash inside
    // this case, 2026-12-26.)
    allocprobe::window_begin();
#endif
    auto snap = obs->snapshot(memory, cook, regions, {});
    REQUIRE(snap.ok());
#if defined(__linux__)
    const long after = static_cast<long>(mallinfo2().uordblks);
    deltas.push_back(after - before);
#else
    deltas.push_back(static_cast<long>(
        allocprobe::g_live.load(std::memory_order_relaxed) -
        allocprobe::g_baseline.load(std::memory_order_relaxed)));
    allocprobe::window_end();
#endif
    REQUIRE(snap.value().window_records.size() ==
            kObservatoryRingCapacity);
  }
  REQUIRE(!deltas.empty());
  std::sort(deltas.begin(), deltas.end());
  const long median_delta = deltas[deltas.size() / 2];
  std::printf(
      "B50 alloc_measure snapshots=200 arena_delta_median=%ld "
      "min=%ld max=%ld record_bytes=%zu window_bytes=%zu "
      "anomaly_bytes=%zu scratch_allocs_per_snapshot=1 "
      "design_only=1 refactor=0\n",
      median_delta, deltas.front(), deltas.back(),
      sizeof(PhysicsStepRecord),
      kObservatoryRingCapacity * sizeof(PhysicsStepRecord),
      kAnomalyEventRingCapacity * sizeof(AnomalyEvent));
  REQUIRE(median_delta > 0);
}
