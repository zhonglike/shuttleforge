// WF-M7 batch54 WF-M7-BATCH54-SNAPSHOT-RING-O4-ICD-DELIVERY-001
// GPT 2026-12-16 07:09 B53 PARTIAL. P0 ring attribution
// distribution, P1 O4 interleaved gradient (B53 prereg).
// Thresholds 5ms/1.01 unchanged, history retained.
// Helpers extracted verbatim from batch50 TU.
#include "catch_amalgamated.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <memory>
#include <numeric>
#include <thread>
#include <vector>
#if defined(__linux__)
#include <sys/resource.h>
#endif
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
TEST_CASE("b54 ring attribution distribution", "[framework][b54]") {
  auto obs = make_full_54();
  const MemoryReport memory{}; const ShapeCookObservability cook{};
  const RegionObservability regions{};
  std::vector<double> copy,res,ring,reg,ev,lock;
  struct Top{double copy,res,ring,reg,ev,lock;};
  std::vector<Top> tops;
  std::size_t stall=0;
  const auto deadline = std::chrono::steady_clock::now() +
      std::chrono::seconds(3);
  while (std::chrono::steady_clock::now() < deadline) {
    auto snap = obs->snapshot(memory, cook, regions, {});
    REQUIRE(snap.ok());
    const auto& v = snap.value();
    copy.push_back(v.snapshot_copy_cpu_ms);
    res.push_back(v.copy_reserve_cpu_ms);
    ring.push_back(v.copy_ring_cpu_ms);
    reg.push_back(v.copy_region_cpu_ms);
    ev.push_back(v.copy_events_cpu_ms);
    lock.push_back(v.copy_lock_wait_wall_ms);
    tops.push_back({v.snapshot_copy_cpu_ms,v.copy_reserve_cpu_ms,
      v.copy_ring_cpu_ms,v.copy_region_cpu_ms,
      v.copy_events_cpu_ms,v.copy_lock_wait_wall_ms});
    if (v.snapshot_copy_ms>=5.0 && v.snapshot_copy_cpu_ms>=5.0) ++stall;
  }
  auto line=[&](const char* name, std::vector<double>& v){
    std::printf("B54 sub=%s mean=%.5f p50=%.5f p95=%.5f "
      "p99=%.5f max=%.5f\n", name, mean50(v), pct54(v,0.50),
      pct54(v,0.95), pct54(v,0.99),
      *std::max_element(v.begin(),v.end()));
  };
  std::printf("B54 ring_attribution n=%zu stall_product=%zu "
    "loadavg1=%.2f bound=5.0 hist_7.09082=OPEN\n",
    copy.size(), stall, loadavg1_50());
  line("copy_cpu",copy); line("reserve",res); line("ring",ring);
  line("region",reg); line("events",ev); line("lock_wait_wall",lock);
  double sub_mean = mean50(res)+mean50(ring)+mean50(reg)+mean50(ev);
  std::printf("B54 share ring=%.3f reserve=%.3f region=%.3f "
    "events=%.3f stamp_residual_mean=%.5f\n",
    mean50(ring)/mean50(copy), mean50(res)/mean50(copy),
    mean50(reg)/mean50(copy), mean50(ev)/mean50(copy),
    mean50(copy)-sub_mean);
  std::partial_sort(tops.begin(), tops.begin()+5, tops.end(),
    [](const Top& a,const Top& b){return a.copy>b.copy;});
  for (int k=0;k<5;++k)
    std::printf("B54 top%d copy=%.5f reserve=%.5f ring=%.5f "
      "region=%.5f events=%.5f lock_wall=%.5f\n", k,
      tops[k].copy,tops[k].res,tops[k].ring,tops[k].reg,
      tops[k].ev,tops[k].lock);
  REQUIRE(copy.size() > 100);
  REQUIRE(*std::max_element(copy.begin(),copy.end()) < 5.0);
}
TEST_CASE("b54 o4 interleaved gradient", "[framework][b54]") {
  std::printf("B54 o4 prereg=AB/BA rep-parity a_first flip "
    "primary=ratio_p50 bound=1.01 paired=diagnostic_only "
    "hog=0/2/4/8 reps=8 gate_switched=0 "
    "historical_reds=B44:1.01386,B45:1.01852 OPEN\n");
  for (int hog : {0,2,4,8}) {
    Hog50 h; if (hog>0) h.start(hog);
    std::vector<double> p50v, pairv;
    std::size_t cross=0, pcross=0;
    double cross_ab=0,cross_ba=0;
    for (int rep=0; rep<8; ++rep) {
      bool a_first = (rep % 2 == 0);
      Paired50 r = paired50(ObservatoryLevel::Off,
          ObservatoryLevel::Full, a_first, true);
      REQUIRE(r.hash_a == r.hash_b);
      p50v.push_back(r.ratio_p50); pairv.push_back(r.ratio_paired);
      if (r.ratio_p50 > 1.01) { ++cross;
        if (a_first) ++cross_ab; else ++cross_ba; }
      if (r.ratio_paired > 1.01) ++pcross;
      std::printf("B54 o4 hog=%d rep=%d order=%s ratio_p50=%.5f "
        "ratio_paired=%.5f p50_a=%.4f p50_b=%.4f "
        "loadavg1=%.2f bound=1.01\n", hog, rep,
        a_first?"AB":"BA", r.ratio_p50, r.ratio_paired,
        r.p50_a, r.p50_b, loadavg1_50());
    }
    if (hog>0) h.join();
    std::printf("B54 o4 hog=%d reps=8 ratio_p50 median=%.5f "
      "min=%.5f max=%.5f cross=%zu cross_AB=%.0f cross_BA=%.0f "
      "ratio_paired median=%.5f cross=%zu bound=1.01 "
      "gate_switched=0\n", hog, median50(p50v),
      *std::min_element(p50v.begin(),p50v.end()),
      *std::max_element(p50v.begin(),p50v.end()), cross,
      cross_ab, cross_ba, median50(pairv), pcross);
  }
}
