// WF-M7 batch57 WF-M7-BATCH57-SNAPSHOT-RESIDUAL-O4-CLEAN-CROSS-ICD-001
// GPT 2026-12-16 07:36 B56 PARTIAL. P0 residual
// decomposition + clock quantization probe, P2 O4 clean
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
#include <fstream>
#include <memory>
#include <numeric>
#include <thread>
#include <vector>
#if defined(__linux__)
#include <sys/resource.h>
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

TEST_CASE("b57 residual decomposition", "[framework][b57]") {
  auto obs = make_full_54();
  const MemoryReport memory{}; const ShapeCookObservability cook{};
  const RegionObservability regions{};
  struct Ev{double copy,res,lockcpu,ring,reg,ev,gap,tail,wall,lockwall;
    long minflt,nivcsw;};
  std::vector<Ev> evs; std::size_t stall=0;
  double ident_max=0;
  const auto deadline = std::chrono::steady_clock::now() +
      std::chrono::seconds(3);
  while (std::chrono::steady_clock::now() < deadline) {
    rusage r0{}, r1{};
#if defined(__linux__)
    getrusage(RUSAGE_THREAD, &r0);
#endif
    auto snap = obs->snapshot(memory, cook, regions, {});
#if defined(__linux__)
    getrusage(RUSAGE_THREAD, &r1);
#endif
    REQUIRE(snap.ok());
    const auto& v = snap.value();
    double ident = v.snapshot_copy_cpu_ms -
        (v.copy_reserve_cpu_ms + v.copy_lock_cpu_ms +
         v.copy_ring_cpu_ms + v.copy_region_cpu_ms +
         v.copy_events_cpu_ms + v.copy_stamp_gap_cpu_ms +
         v.copy_tail_cpu_ms);
    ident_max = std::max(ident_max, std::abs(ident));
    evs.push_back({v.snapshot_copy_cpu_ms,v.copy_reserve_cpu_ms,
      v.copy_lock_cpu_ms,v.copy_ring_cpu_ms,v.copy_region_cpu_ms,
      v.copy_events_cpu_ms,v.copy_stamp_gap_cpu_ms,
      v.copy_tail_cpu_ms,v.snapshot_copy_ms,
      v.copy_lock_wait_wall_ms,
      r1.ru_minflt-r0.ru_minflt, r1.ru_nivcsw-r0.ru_nivcsw});
    if (v.snapshot_copy_ms>=5.0 && v.snapshot_copy_cpu_ms>=5.0) ++stall;
  }
  std::vector<double> copy;
  for (auto& e:evs) copy.push_back(e.copy);
  double p99=pct54(copy,0.99);
  // Residual = lockcpu+gap+tail (intervals between the
  // four B53 sub-stamps). Classify tail events by which
  // component dominates the whole copy_cpu.
  struct Cls{std::size_t n=0; double copy=0,res=0,lockcpu=0,ring=0,
    reg=0,ev=0,gap=0,tail=0,wall=0,max=0; long niv=0;
    std::size_t dom_res=0,dom_lock=0,dom_ring=0,dom_reg=0,
    dom_ev=0,dom_gap=0,dom_tail=0;};
  Cls tailc, norm;
  for (auto& e:evs){
    Cls& c = e.copy>=p99 ? tailc : norm;
    ++c.n; c.copy+=e.copy; c.res+=e.res; c.lockcpu+=e.lockcpu;
    c.ring+=e.ring; c.reg+=e.reg; c.ev+=e.ev; c.gap+=e.gap;
    c.tail+=e.tail; c.wall+=e.wall; c.niv+=e.nivcsw;
    c.max=std::max(c.max,e.copy);
    double m=e.res; int dom=0;
    const double vals[7]={e.res,e.lockcpu,e.ring,e.reg,e.ev,e.gap,e.tail};
    for(int i=1;i<7;++i) if(vals[i]>m){m=vals[i];dom=i;}
    if(dom==0)++c.dom_res; else if(dom==1)++c.dom_lock;
    else if(dom==2)++c.dom_ring; else if(dom==3)++c.dom_reg;
    else if(dom==4)++c.dom_ev; else if(dom==5)++c.dom_gap;
    else ++c.dom_tail;
  }
  auto report=[&](const char* name,const Cls& c){
    double n=c.n?double(c.n):1;
    std::printf("B57 class=%s n=%zu copy_mean=%.5f copy_max=%.5f "
      "wall_mean=%.5f reserve=%.5f lock_cpu=%.5f ring=%.5f "
      "region=%.5f events=%.5f stamp_gap=%.5f tail=%.5f "
      "residual_share=%.3f nivcsw_mean=%.4f dom_reserve=%zu "
      "dom_lock=%zu dom_ring=%zu dom_region=%zu dom_events=%zu "
      "dom_gap=%zu dom_tail=%zu\n", name,c.n,c.copy/n,c.max,
      c.wall/n,c.res/n,c.lockcpu/n,c.ring/n,c.reg/n,c.ev/n,
      c.gap/n,c.tail/n,
      c.copy?(c.lockcpu+c.gap+c.tail)/c.copy:0,
      double(c.niv)/n,c.dom_res,c.dom_lock,c.dom_ring,c.dom_reg,
      c.dom_ev,c.dom_gap,c.dom_tail);
  };
  std::printf("B57 residual n=%zu stall=%zu loadavg1=%.2f "
    "bound=5.0 hist_7.09082=OPEN p99=%.5f max=%.5f "
    "identity_max_abs=%.8f\n", evs.size(),stall,
    loadavg1_50(),p99,*std::max_element(copy.begin(),copy.end()),
    ident_max);
  report("tail",tailc);
  report("normal",norm);
  std::partial_sort(evs.begin(),evs.begin()+10,evs.end(),
    [](const Ev& a,const Ev& b){return a.copy>b.copy;});
  for(int k=0;k<10;++k)
    std::printf("B57 top%d copy=%.5f wall=%.5f reserve=%.5f "
      "lock_cpu=%.5f ring=%.5f region=%.5f events=%.5f "
      "stamp_gap=%.5f tail=%.5f lock_wall=%.6f minflt=%ld "
      "nivcsw=%ld\n", k,evs[k].copy,evs[k].wall,evs[k].res,
      evs[k].lockcpu,evs[k].ring,evs[k].reg,evs[k].ev,
      evs[k].gap,evs[k].tail,evs[k].lockwall,evs[k].minflt,
      evs[k].nivcsw);
  REQUIRE(evs.size()>100);
  REQUIRE(ident_max < 0.001);
  REQUIRE(*std::max_element(copy.begin(),copy.end()) < 5.0);
}
TEST_CASE("b57 clock quantization probe", "[framework][b57]") {
  // Consecutive-read deltas of the exact stamp clock
  // (CLOCK_THREAD_CPUTIME_ID) vs steady_clock: if thread
  // CPU accounting is tick-quantized in this VM, deltas
  // cluster at 0 with occasional ~tick jumps, and a
  // jump landing in any copy sub-interval inflates that
  // segment (or the residual) by ~1 tick regardless of
  // work done. Reporting only.
  auto probe=[&](const char* name, auto read_ms){
    const int n=200000;
    std::vector<double> d; d.reserve(n);
    double prev=read_ms();
    for(int i=0;i<n;++i){ double cur=read_ms(); d.push_back(cur-prev); prev=cur; }
    std::size_t zero=0,lt10us=0,mid=0,tick=0,big=0,neg=0;
    double mx=0,sum=0;
    for(double x:d){ sum+=x; mx=std::max(mx,x);
      if(x<0)++neg; else if(x==0)++zero;
      else if(x<0.010)++lt10us; else if(x<0.5)++mid;
      else if(x<1.5)++tick; else ++big; }
    std::sort(d.begin(),d.end());
    std::printf("B57 clock=%s n=%d zero=%zu lt10us=%zu "
      "10us_0.5ms=%zu 0.5_1.5ms=%zu gt1.5ms=%zu neg=%zu "
      "mean_us=%.3f p50_us=%.3f p99_us=%.3f max_ms=%.5f\n",
      name,n,zero,lt10us,mid,tick,big,neg,
      sum/n*1000.0,d[n/2]*1000.0,d[std::size_t(0.99*n)]*1000.0,mx);
    return mx;
  };
  double mx_cpu = probe("thread_cputime", []{
#if defined(__linux__)
    timespec ts{}; clock_gettime(CLOCK_THREAD_CPUTIME_ID,&ts);
    return double(ts.tv_sec)*1000.0+double(ts.tv_nsec)/1.0e6;
#else
    return 0.0;
#endif
  });
  double mx_wall = probe("steady", []{
    return std::chrono::duration<double,std::milli>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
  });
  std::printf("B57 clock_probe done loadavg1=%.2f "
    "note=quantization_is_measurement_property_not_gate_change\n",
    loadavg1_50());
  REQUIRE(mx_cpu>=0.0);
  REQUIRE(mx_wall>=0.0);
}
TEST_CASE("b57 o4 clean abba", "[framework][b57]") {
  std::printf("B57 o4 prereg=ABBA-clean internal_hog_only=1 "
    "exact_name_invocation=1 primary=ratio_p50 bound=1.01 "
    "paired=diagnostic_only hog=0/2/4/8 reps=8 "
    "gate_switched=0 historical_reds=OPEN loadavg1_start=%.2f\n",
    loadavg1_50());
  for (int hog : {0,2,4,8}) {
    Hog50 h; if (hog>0) h.start(hog);
    std::vector<double> p50v, pairv;
    std::size_t cross=0;
    const bool order[8]={true,false,false,true,true,false,false,true};
    for (int rep=0; rep<8; ++rep) {
      Paired50 r = paired50(ObservatoryLevel::Off,
          ObservatoryLevel::Full, order[rep], true);
      p50v.push_back(r.ratio_p50); pairv.push_back(r.ratio_paired);
      if (r.ratio_p50 > 1.01) ++cross;
      std::printf("B57 o4 hog=%d rep=%d order=%s ratio_p50=%.5f "
        "paired=%.5f cross=%d loadavg1=%.2f\n", hog, rep,
        order[rep]?"AB":"BA", r.ratio_p50, r.ratio_paired,
        r.ratio_p50>1.01?1:0, loadavg1_50());
    }
    if (hog>0) h.join();
    std::printf("B57 o4 hog=%d cross=%zu/8 median_p50=%.5f "
      "median_paired=%.5f\n", hog, cross, median50(p50v),
      median50(pairv));
  }
}
