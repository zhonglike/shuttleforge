// WF-M7 batch60 WF-M7-BATCH60-SNAPSHOT-MEASUREMENT-BASELINE-O4-HOG8-ICD-001
// GPT 2026-12-16 08:24 B59 PARTIAL. P0 measurement-chain /
// empty-interval baseline, P1 O4 hog8 focus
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


// P0 measurement baseline: interleaved arms same thread.
// A=snapshot reference, B=empty 2-stamp interval,
// C=empty 10-stamp interval, D=getrusage-only interval,
// E=steady_clock-only interval. Per-event cpu/wall/user/sys/
// minflt/nivcsw/nvcsw + sched_getcpu migration flag.
TEST_CASE("b60 measurement baseline", "[framework][b60]") {
  const char* hog_env = std::getenv("WF_B60_HOG");
  const int hog = hog_env ? std::atoi(hog_env) : 0;
  Hog50 h; if (hog>0) h.start(hog);
  auto obs = make_full_54();
  const MemoryReport memory{}; const ShapeCookObservability cook{};
  const RegionObservability regions{};
  struct Ev{double cpu,wall,usr,sys; long minflt,niv,nvc; int mig;};
  std::vector<Ev> arms[5];
  std::size_t stall=0; double ident_max=0;
  auto tv_ms=[](const auto& t){
    return double(t.tv_sec)*1000.0+double(t.tv_usec)/1000.0;};
  auto run_arm=[&](int arm)->Ev{
    rusage r0{}, r1{};
#if defined(__linux__)
    getrusage(RUSAGE_THREAD,&r0);
    const int cpu_id0=sched_getcpu();
#else
    const int cpu_id0=0;
#endif
    (void)cpu_id0;  // read only on Linux (below)
    const auto w0=std::chrono::steady_clock::now();
    const double c0=thread_cpu59();
    double cpu=0.0;
    if (arm==0) {
      auto snap=obs->snapshot(memory,cook,regions,{});
      REQUIRE(snap.ok());
      const auto& v=snap.value();
      cpu=v.snapshot_copy_cpu_ms;
      double ident=v.snapshot_copy_cpu_ms-(v.copy_reserve_cpu_ms+
        v.copy_lock_cpu_ms+v.copy_ring_cpu_ms+v.copy_region_cpu_ms+
        v.copy_events_cpu_ms+v.copy_stamp_gap_cpu_ms+v.copy_tail_cpu_ms);
      ident_max=std::max(ident_max,std::abs(ident));
      if (v.snapshot_copy_ms>=5.0 && v.snapshot_copy_cpu_ms>=5.0) ++stall;
    } else if (arm==1) {
      cpu=thread_cpu59()-c0;
    } else if (arm==2) {
      double acc=0; for(int k=0;k<8;++k) acc+=thread_cpu59();
      cpu=thread_cpu59()-c0; if(acc==-1.0) std::printf("x");
    } else if (arm==3) {
#if defined(__linux__)
      rusage rx{}; getrusage(RUSAGE_THREAD,&rx);
#endif
      cpu=thread_cpu59()-c0;
    } else {
      auto wx=std::chrono::steady_clock::now();
      cpu=thread_cpu59()-c0;
      if(wx==w0) std::printf("x");
    }
    const double wall=std::chrono::duration<double,std::milli>(
        std::chrono::steady_clock::now()-w0).count();
#if defined(__linux__)
    getrusage(RUSAGE_THREAD,&r1);
    const int mig=sched_getcpu()!=cpu_id0?1:0;
#else
    const int mig=0;
#endif
    return {cpu,wall,tv_ms(r1.ru_utime)-tv_ms(r0.ru_utime),
      tv_ms(r1.ru_stime)-tv_ms(r0.ru_stime),
      r1.ru_minflt-r0.ru_minflt,r1.ru_nivcsw-r0.ru_nivcsw,
      r1.ru_nvcsw-r0.ru_nvcsw,mig};
  };
  // clock resolution + back-to-back diff baseline
  {
    timespec res{}; clock_getres(CLOCK_THREAD_CPUTIME_ID,&res);
    std::vector<double> diffs;
    double prev=thread_cpu59();
    for(int i=0;i<200000;++i){double t=thread_cpu59();
      diffs.push_back(t-prev); prev=t;}
    std::sort(diffs.begin(),diffs.end());
    std::printf("B60 clock_res_ns=%ld diff_mean_us=%.3f "
      "diff_p50_us=%.3f diff_p99_us=%.3f diff_max_us=%.3f "
      "diff_zero_frac=%.3f\n",res.tv_nsec,
      mean50(diffs)*1000,pct54(diffs,0.5)*1000,
      pct54(diffs,0.99)*1000,diffs.back()*1000,
      double(std::count(diffs.begin(),diffs.end(),0.0))/diffs.size());
  }
  const auto deadline=std::chrono::steady_clock::now()+
      std::chrono::seconds(3);
  std::uint64_t iter=0;
  while (std::chrono::steady_clock::now()<deadline) {
    for (int k=0;k<5;++k) {
      int arm=int((iter+std::uint64_t(k))%5);
      arms[arm].push_back(run_arm(arm));
    }
    ++iter;
  }
  if (hog>0) h.join();
  const char* names[5]={"snapshot","empty2","empty10",
    "rusage_only","steady_only"};
  std::printf("B60 hog=%d stall=%zu loadavg1=%.2f bound=5.0 "
    "hist_7.09082=OPEN identity_max_abs=%.8f\n",
    hog,stall,loadavg1_50(),ident_max);
  for (int a=0;a<5;++a) {
    auto& evs=arms[a];
    std::vector<double> cpu; for(auto&e:evs)cpu.push_back(e.cpu);
    double p99=pct54(cpu,0.99);
    struct Cls{std::size_t n=0;double cpu=0,wall=0,usr=0,sys=0,
      max=0;long mflt=0,niv=0,nvc=0;std::size_t mig=0;};
    Cls tailc,norm;
    for(auto&e:evs){Cls&c=e.cpu>=p99?tailc:norm;++c.n;c.cpu+=e.cpu;
      c.wall+=e.wall;c.usr+=e.usr;c.sys+=e.sys;
      c.mflt+=e.minflt;c.niv+=e.niv;c.nvc+=e.nvc;c.mig+=e.mig;
      c.max=std::max(c.max,e.cpu);}
    auto report=[&](const char* cls,const Cls& c){
      double n=c.n?double(c.n):1;
      std::printf("B60 arm=%s class=%s n=%zu cpu_mean=%.5f "
        "cpu_max=%.5f wall_mean=%.5f user_mean=%.5f sys_mean=%.5f "
        "minflt_mean=%.4f nivcsw_mean=%.4f nvcsw_mean=%.4f "
        "mig_frac=%.4f\n",names[a],cls,c.n,c.cpu/n,c.max,c.wall/n,
        c.usr/n,c.sys/n,double(c.mflt)/n,double(c.niv)/n,
        double(c.nvc)/n,double(c.mig)/n);};
    std::printf("B60 arm=%s n=%zu p50=%.5f p99=%.5f max=%.5f\n",
      names[a],evs.size(),pct54(cpu,0.5),p99,
      *std::max_element(cpu.begin(),cpu.end()));
    report("tail",tailc); report("normal",norm);
    std::partial_sort(evs.begin(),evs.begin()+5,evs.end(),
      [](const Ev& x,const Ev& y){return x.cpu>y.cpu;});
    for(int k=0;k<5;++k)
      std::printf("B60 arm=%s top%d cpu=%.5f wall=%.5f user=%.5f "
        "sys=%.5f minflt=%ld nivcsw=%ld nvcsw=%ld mig=%d\n",
        names[a],k,evs[k].cpu,evs[k].wall,evs[k].usr,evs[k].sys,
        evs[k].minflt,evs[k].niv,evs[k].nvc,evs[k].mig);
    REQUIRE(evs.size()>100);
  }
  REQUIRE(ident_max<0.001);
}
TEST_CASE("b60 o4 hog8 focus", "[framework][b60]") {
  std::printf("B60 o4 prereg=ABBA-clean internal_hog_only=1 "
    "exact_name_invocation=1 primary=ratio_p50 bound=1.01 "
    "paired=diagnostic_only hog=0/2/4 reps=8 hog8_reps=16 "
    "gate_switched=0 historical_reds=OPEN loadavg1_start=%.2f\n",
    loadavg1_50());
  for (int hog : {0,2,4,8}) {
    const int reps = hog==8 ? 16 : 8;
    Hog50 h; if (hog>0) h.start(hog);
    std::vector<double> p50v, pairv;
    std::size_t cross=0;
    const bool order[8]={true,false,false,true,true,false,false,true};
    for (int rep=0; rep<reps; ++rep) {
      Paired50 r = paired50(ObservatoryLevel::Off,
          ObservatoryLevel::Full, order[rep%8], true);
      p50v.push_back(r.ratio_p50); pairv.push_back(r.ratio_paired);
      if (r.ratio_p50 > 1.01) ++cross;
      std::printf("B60 o4 hog=%d rep=%d order=%s ratio_p50=%.5f "
        "paired=%.5f cross=%d loadavg1=%.2f\n", hog, rep,
        order[rep%8]?"AB":"BA", r.ratio_p50, r.ratio_paired,
        r.ratio_p50>1.01?1:0, loadavg1_50());
    }
    if (hog>0) h.join();
    std::printf("B60 o4 hog=%d cross=%zu/%d median_p50=%.5f "
      "median_paired=%.5f\n", hog, cross, reps,
      median50(p50v), median50(pairv));
  }
}
