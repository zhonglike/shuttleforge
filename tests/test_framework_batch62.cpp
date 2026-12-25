// WF-M7 batch62 WF-M7-BATCH62-CLOCK-TAIL-SNAPSHOT-CORRELATION-O4-HOG8-ICD-001
// GPT 2026-12-16 08:45 B61 PARTIAL. P0 clock-tail x snapshot
// event correlation, P1 clock mechanism fair reference,
// P2 O4 hog8 focus
// (internal hog only, exact-name invocation).
// Thresholds 5ms/1.01 unchanged, history retained.
// Helpers extracted verbatim from batch50 TU.
#include "catch_amalgamated.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <numeric>
#include <thread>
#include <vector>
#if defined(__linux__)
#include <sys/resource.h>
#include <sched.h>
#endif
#include "wf_win_rusage_shim.h"
#include "weftforge/physics/physics_observatory.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/world/partition.h"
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

double pct54(std::vector<double> v, double q) {
  std::sort(v.begin(), v.end());
  std::size_t i = static_cast<std::size_t>(q * double(v.size()-1));
  return v[i];
}
std::unique_ptr<PhysicsObservatory> make_full_54() {
  auto p = std::make_unique<PhysicsObservatory>(ObservatoryLevel::Full);
  for (std::uint64_t step = 0; step < 900; ++step) {
    PhysicsStepRecord rec; rec.step_index = step;
    for (std::size_t s = 0; s < kPhysicsStageCount; ++s)
      rec.stage_ms[s] = 0.1 + 0.01 * static_cast<double>(s);
    rec.bodies_total = 257; rec.bodies_awake = 128;
    p->record_step(rec);
  }
  for (int i = 0; i < 256; ++i)
    p->record_anomaly(AnomalyKind::VelocityClamp,
        static_cast<std::uint64_t>(i), BodyId{1},
        wf::world::ChunkCoord{0, 0}, 0, 1);
  return p;
}
}  // namespace



namespace {
double thread_cpu59() {
#if defined(__linux__)
  timespec ts{};
  clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
  return double(ts.tv_sec)*1000.0 + double(ts.tv_nsec)/1e6;
#else
  return 0.0;
#endif
}
struct ArmEv{double cpu,wall,usr,sys,seg; long minflt,nivcsw;};
}  // namespace

// P0 event-level correlation: each iteration = clock burst A
// (100 single-call THREAD_CPUTIME diffs), snapshot event
// (product copy cpu + external bracket), clock burst B,
// empty 2-stamp control. Monotonic seq per iteration.
// Contingency: snapshot spike vs adjacent clock tail.
TEST_CASE("b62 clock snapshot event correlation",
          "[framework][b62]") {
  const char* hog_env = std::getenv("WF_B62_HOG");
  const int hog = hog_env ? std::atoi(hog_env) : 0;
  Hog50 h; if (hog > 0) h.start(hog);
  auto obs = make_full_54();
  const MemoryReport memory{}; const ShapeCookObservability cook{};
  const RegionObservability regions{};
  struct Ev { std::uint64_t seq; double prod, ext, empty;
              double clkA_max, clkB_max; int clkA_tail, clkB_tail;
              int cpu; };
  std::vector<Ev> evs; evs.reserve(20000);
  std::size_t stall = 0; double ident_max = 0;
  auto burst = [](double& mx, int& tail) {
    mx = 0; tail = 0;
    double prev = thread_cpu59();
    for (int k = 0; k < 100; ++k) {
      double t = thread_cpu59();
      double d = t - prev; prev = t;
      mx = std::max(mx, d);
      if (d > 0.100) ++tail;  // >100us
    }
  };
  const auto deadline = std::chrono::steady_clock::now() +
      std::chrono::seconds(6);
  std::uint64_t seq = 0;
  while (std::chrono::steady_clock::now() < deadline) {
    Ev e; e.seq = seq++;
    burst(e.clkA_max, e.clkA_tail);
    const double c0 = thread_cpu59();
    auto snap = obs->snapshot(memory, cook, regions, {});
    REQUIRE(snap.ok());
    const double c1 = thread_cpu59();
    const auto& v = snap.value();
    double ident = v.snapshot_copy_cpu_ms -
        (v.copy_reserve_cpu_ms + v.copy_lock_cpu_ms +
         v.copy_ring_cpu_ms + v.copy_region_cpu_ms +
         v.copy_events_cpu_ms + v.copy_stamp_gap_cpu_ms +
         v.copy_tail_cpu_ms);
    ident_max = std::max(ident_max, std::abs(ident));
    if (v.snapshot_copy_ms >= 5.0 &&
        v.snapshot_copy_cpu_ms >= 5.0) ++stall;
    e.prod = v.snapshot_copy_cpu_ms; e.ext = c1 - c0;
    burst(e.clkB_max, e.clkB_tail);
    const double e0 = thread_cpu59();
    const double e1 = thread_cpu59();
    e.empty = e1 - e0;
#if defined(__linux__)
    e.cpu = sched_getcpu();
#else
    e.cpu = -1;
#endif
    evs.push_back(e);
  }
  if (hog > 0) h.join();
  auto col = [&](auto f) {
    std::vector<double> v; v.reserve(evs.size());
    for (auto& e : evs) v.push_back(f(e));
    return v;
  };
  auto line = [&](const char* name, std::vector<double> v) {
    std::printf("B62 hog=%d series=%s n=%zu mean=%.5f p50=%.5f "
      "p99=%.5f p999=%.5f max=%.5f\n", hog, name, v.size(),
      mean50(v), pct54(v, 0.5), pct54(v, 0.99),
      pct54(v, 0.999), *std::max_element(v.begin(), v.end()));
  };
  line("prod", col([](const Ev& e){return e.prod;}));
  line("ext", col([](const Ev& e){return e.ext;}));
  line("empty", col([](const Ev& e){return e.empty;}));
  line("clkA_max", col([](const Ev& e){return e.clkA_max;}));
  line("clkB_max", col([](const Ev& e){return e.clkB_max;}));
  // contingency at preregistered thresholds:
  // snapshot spike prod>0.2ms; clock tail = any >100us in burst
  for (double thr : {0.1, 0.2, 0.5}) {
    long ss_ct = 0, ss_nc = 0, ns_ct = 0, ns_nc = 0;
    for (auto& e : evs) {
      bool spike = e.prod > thr;
      bool ct = (e.clkA_tail + e.clkB_tail) > 0;
      if (spike && ct) ++ss_ct; else if (spike) ++ss_nc;
      else if (ct) ++ns_ct; else ++ns_nc;
    }
    double p_ct_given_spike =
        (ss_ct + ss_nc) ? double(ss_ct) / (ss_ct + ss_nc) : 0;
    double p_ct_given_normal =
        (ns_ct + ns_nc) ? double(ns_ct) / (ns_ct + ns_nc) : 0;
    double p_spike_given_ct =
        (ss_ct + ns_ct) ? double(ss_ct) / (ss_ct + ns_ct) : 0;
    double p_spike_given_noct =
        (ss_nc + ns_nc) ? double(ss_nc) / (ss_nc + ns_nc) : 0;
    std::printf("B62 hog=%d contingency thr=%.1f spike_ct=%ld "
      "spike_noct=%ld normal_ct=%ld normal_noct=%ld "
      "P(ct|spike)=%.4f P(ct|normal)=%.4f "
      "P(spike|ct)=%.4f P(spike|noct)=%.4f\n",
      hog, thr, ss_ct, ss_nc, ns_ct, ns_nc,
      p_ct_given_spike, p_ct_given_normal,
      p_spike_given_ct, p_spike_given_noct);
  }
  // Pearson prod vs adjacent clock max (log1p to tame extremes)
  {
    std::vector<double> x, y;
    for (auto& e : evs) {
      x.push_back(std::log1p(e.prod * 1000.0));
      y.push_back(std::log1p(
          std::max(e.clkA_max, e.clkB_max) * 1000.0));
    }
    double mx = mean50(x), my = mean50(y), cov = 0, vx = 0, vy = 0;
    for (std::size_t i = 0; i < x.size(); ++i) {
      cov += (x[i] - mx) * (y[i] - my);
      vx += (x[i] - mx) * (x[i] - mx);
      vy += (y[i] - my) * (y[i] - my);
    }
    double r = (vx > 0 && vy > 0) ? cov / std::sqrt(vx * vy) : 0;
    std::printf("B62 hog=%d pearson_log1p_prod_vs_clkmax=%.4f\n",
                hog, r);
  }
  // top-8 snapshot events with full context (raw retained)
  std::vector<Ev> top = evs;
  std::partial_sort(top.begin(), top.begin() + 8, top.end(),
      [](const Ev& a, const Ev& b){ return a.prod > b.prod; });
  for (int k = 0; k < 8; ++k)
    std::printf("B62 hog=%d top%d seq=%llu prod=%.5f ext=%.5f "
      "empty=%.5f clkA_max=%.5f clkB_max=%.5f clkA_tail=%d "
      "clkB_tail=%d cpu=%d\n", hog, k,
      (unsigned long long)top[k].seq, top[k].prod, top[k].ext,
      top[k].empty, top[k].clkA_max, top[k].clkB_max,
      top[k].clkA_tail, top[k].clkB_tail, top[k].cpu);
  std::printf("B62 hog=%d stall=%zu identity_max_abs=%.8f "
    "loadavg1=%.2f bound=5.0 hist_7.09082=OPEN\n",
    hog, stall, ident_max, loadavg1_50());
  REQUIRE(evs.size() > 100);
  REQUIRE(ident_max < 0.001);
}
// P1 fair-reference mechanism: THREAD_CPUTIME vs
// MONOTONIC_RAW vs MONOTONIC vs PROCESS_CPUTIME, identical
// single-call diff protocol, round-robin interleaved in one
// loop (same boundary, same thread). Tail >100us events
// tallied by sched_getcpu.
TEST_CASE("b62 clock mechanism fair reference",
          "[framework][b62]") {
  const char* hog_env = std::getenv("WF_B62_HOG");
  const int hog = hog_env ? std::atoi(hog_env) : 0;
  Hog50 h; if (hog > 0) h.start(hog);
  auto clk = [](clockid_t id) {
    timespec ts{}; clock_gettime(id, &ts);
    return double(ts.tv_sec) * 1000.0 + double(ts.tv_nsec) / 1e6;
  };
  struct Arm { const char* name; clockid_t id;
               std::vector<double> d; long tail_by_cpu[64] = {}; };
  std::vector<Arm> arms = {
      {"thread_cputime", CLOCK_THREAD_CPUTIME_ID, {}},
      {"monotonic_raw", CLOCK_MONOTONIC_RAW, {}},
      {"monotonic", CLOCK_MONOTONIC, {}},
      {"process_cputime", CLOCK_PROCESS_CPUTIME_ID, {}},
  };
  const int rounds = 200000;
  for (auto& a : arms) a.d.reserve(rounds);
  double prev[4];
  for (int i = 0; i < 4; ++i) prev[i] = clk(arms[i].id);
  for (int r = 0; r < rounds; ++r) {
    for (int i = 0; i < 4; ++i) {
      double t = clk(arms[i].id);
      double d = t - prev[i]; prev[i] = t;
      arms[i].d.push_back(d);
      if (d > 0.100) {
#if defined(__linux__)
        int c = sched_getcpu();
        if (c >= 0 && c < 64) arms[i].tail_by_cpu[c]++;
#endif
      }
    }
  }
  if (hog > 0) h.join();
  for (auto& a : arms) {
    auto& v = a.d;
    std::printf("B62 hog=%d clock=%s n=%zu mean_us=%.3f "
      "p50_us=%.3f p95_us=%.3f p99_us=%.3f p999_us=%.3f "
      "max_us=%.3f gt10us=%zu gt100us=%zu gt1000us=%zu "
      "tail_cpu_hist=", hog, a.name, v.size(),
      mean50(v) * 1000, pct54(v, 0.5) * 1000,
      pct54(v, 0.95) * 1000, pct54(v, 0.99) * 1000,
      pct54(v, 0.999) * 1000,
      *std::max_element(v.begin(), v.end()) * 1000,
      size_t(std::count_if(v.begin(), v.end(),
          [](double x){ return x > 0.010; })),
      size_t(std::count_if(v.begin(), v.end(),
          [](double x){ return x > 0.100; })),
      size_t(std::count_if(v.begin(), v.end(),
          [](double x){ return x > 1.000; })));
    bool any = false;
    for (int c = 0; c < 64; ++c)
      if (a.tail_by_cpu[c]) {
        std::printf("%s%d:%ld", any ? "," : "", c,
                    a.tail_by_cpu[c]);
        any = true;
      }
    std::printf("%s\n", any ? "" : "none");
  }
  std::printf("B62 hog=%d loadavg1=%.2f bound=5.0 "
    "hist_7.09082=OPEN\n", hog, loadavg1_50());
}
TEST_CASE("b62 o4 hog8 focus", "[framework][b62]") {
  std::printf("B62 o4 prereg=ABBA-clean internal_hog_only=1 "
    "exact_name_invocation=1 primary=ratio_p50 bound=1.01 "
    "paired=diagnostic_only hog=0/2/4 reps=8 hog8_reps=16 "
    "gate_switched=0 historical_reds=OPEN loadavg1_start=%.2f\n",
    loadavg1_50());
  for (int hog : {0, 2, 4, 8}) {
    const int reps = hog == 8 ? 16 : 8;
    Hog50 h; if (hog > 0) h.start(hog);
    std::vector<double> p50v, pairv;
    std::size_t cross = 0;
    const bool order[8] = {true, false, false, true,
                           true, false, false, true};
    for (int rep = 0; rep < reps; ++rep) {
      Paired50 r = paired50(ObservatoryLevel::Off,
          ObservatoryLevel::Full, order[rep % 8], true);
      p50v.push_back(r.ratio_p50);
      pairv.push_back(r.ratio_paired);
      if (r.ratio_p50 > 1.01) ++cross;
      std::printf("B62 o4 hog=%d rep=%d order=%s ratio_p50=%.5f "
        "paired=%.5f cross=%d loadavg1=%.2f\n", hog, rep,
        order[rep % 8] ? "AB" : "BA", r.ratio_p50,
        r.ratio_paired, r.ratio_p50 > 1.01 ? 1 : 0,
        loadavg1_50());
    }
    if (hog > 0) h.join();
    std::printf("B62 o4 hog=%d cross=%zu/%d median_p50=%.5f "
      "median_paired=%.5f\n", hog, cross, reps,
      median50(p50v), median50(pairv));
  }
}
