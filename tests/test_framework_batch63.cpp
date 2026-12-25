// WF-M7 batch63 WF-M7-BATCH63-SNAPSHOT-ROOT-CAUSE-RESET-O4-HOG8-ICD-001
// GPT 2026-12-16 08:55 B62 PARTIAL. P0 snapshot root-cause
// reset: stage-path audit + historical 7.09 scene replication,
// clock tail decoupled; P1 O4 hog8 focus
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
struct Ru63{long minflt=0,nvcsw=0,nivcsw=0;};
Ru63 ru63(){
  Ru63 r;
#if defined(__linux__)
  rusage u{}; if(getrusage(RUSAGE_THREAD,&u)==0){
    r.minflt=u.ru_minflt;r.nvcsw=u.ru_nvcsw;r.nivcsw=u.ru_nivcsw;}
#endif
  return r;
}
}  // namespace

// P0a stage-path audit: every snapshot event with all copy
// subsegments, lock wait wall (sync wait), rusage deltas
// (minflt/nvcsw/nivcsw), cpu migration. Clock tail NOT used
// as explanatory variable (B62 decoupling).
TEST_CASE("b63 snapshot stage path audit","[framework][b63]"){
  const char* e=std::getenv("WF_B63_HOG");
  const int hog=e?std::atoi(e):0;
  Hog50 h; if(hog>0)h.start(hog);
  auto obs=make_full_54();
  const MemoryReport memory{};const ShapeCookObservability cook{};
  const RegionObservability regions{};
  struct Ev{double copy,wall,reserve,lock,ring,region,events,gap,
    tail,lockwait; long dminflt,dnvcsw,dnivcsw; int migrated;};
  std::vector<Ev> evs; evs.reserve(30000);
  std::size_t stall=0; double ident_max=0;
  const auto deadline=std::chrono::steady_clock::now()+
      std::chrono::seconds(6);
  while(std::chrono::steady_clock::now()<deadline){
    Ru63 r0=ru63();
#if defined(__linux__)
    int cpu0=sched_getcpu();
#else
    int cpu0=-1;
#endif
    auto snap=obs->snapshot(memory,cook,regions,{});
    REQUIRE(snap.ok());
    Ru63 r1=ru63();
#if defined(__linux__)
    int cpu1=sched_getcpu();
#else
    int cpu1=-1;
#endif
    const auto& v=snap.value();
    double ident=v.snapshot_copy_cpu_ms-(v.copy_reserve_cpu_ms+
      v.copy_lock_cpu_ms+v.copy_ring_cpu_ms+v.copy_region_cpu_ms+
      v.copy_events_cpu_ms+v.copy_stamp_gap_cpu_ms+
      v.copy_tail_cpu_ms);
    ident_max=std::max(ident_max,std::abs(ident));
    if(v.snapshot_copy_ms>=5.0&&v.snapshot_copy_cpu_ms>=5.0)++stall;
    evs.push_back({v.snapshot_copy_cpu_ms,v.snapshot_copy_ms,
      v.copy_reserve_cpu_ms,v.copy_lock_cpu_ms,v.copy_ring_cpu_ms,
      v.copy_region_cpu_ms,v.copy_events_cpu_ms,
      v.copy_stamp_gap_cpu_ms,v.copy_tail_cpu_ms,
      v.copy_lock_wait_wall_ms,r1.minflt-r0.minflt,
      r1.nvcsw-r0.nvcsw,r1.nivcsw-r0.nivcsw,cpu0!=cpu1?1:0});
  }
  if(hog>0)h.join();
  auto line=[&](const char* n,auto f){
    std::vector<double> v; for(auto&x:evs)v.push_back(f(x));
    std::printf("B63 hog=%d seg=%s n=%zu mean=%.5f p50=%.5f "
      "p99=%.5f p999=%.5f max=%.5f\n",hog,n,v.size(),mean50(v),
      pct54(v,0.5),pct54(v,0.99),pct54(v,0.999),
      *std::max_element(v.begin(),v.end()));};
  line("copy_cpu",[](const Ev&x){return x.copy;});
  line("copy_wall",[](const Ev&x){return x.wall;});
  line("reserve",[](const Ev&x){return x.reserve;});
  line("lock_cpu",[](const Ev&x){return x.lock;});
  line("ring",[](const Ev&x){return x.ring;});
  line("region",[](const Ev&x){return x.region;});
  line("events",[](const Ev&x){return x.events;});
  line("stamp_gap",[](const Ev&x){return x.gap;});
  line("tail",[](const Ev&x){return x.tail;});
  line("lock_wait_wall",[](const Ev&x){return x.lockwait;});
  // spike (>0.2ms) vs normal: rusage/migration rates
  for(double thr:{0.2,0.5}){
    long sn=0,sm=0,si=0,sg=0,nn=0,nm=0,ni=0,ng=0;
    for(auto&x:evs){
      bool spike=x.copy>thr;
      long&N=spike?sn:nn; long&M=spike?sm:nm;
      long&I=spike?si:ni; long&G=spike?sg:ng;
      ++N; if(x.dminflt>0)++M; if(x.dnivcsw>0)++I;
      if(x.migrated)++G;
    }
    std::printf("B63 hog=%d thr=%.1f spike_n=%ld "
      "spike_minflt=%.4f spike_nivcsw=%.4f spike_migr=%.4f "
      "normal_n=%ld normal_minflt=%.4f normal_nivcsw=%.4f "
      "normal_migr=%.4f\n",hog,thr,sn,
      sn?double(sm)/sn:0,sn?double(si)/sn:0,sn?double(sg)/sn:0,
      nn,nn?double(nm)/nn:0,nn?double(ni)/nn:0,
      nn?double(ng)/nn:0);
  }
  std::vector<Ev> top=evs;
  std::partial_sort(top.begin(),top.begin()+10,top.end(),
    [](const Ev&a,const Ev&b){return a.copy>b.copy;});
  for(int k=0;k<10;++k){
    auto&x=top[k];
    std::printf("B63 hog=%d top%d copy=%.5f wall=%.5f "
      "reserve=%.5f lock=%.5f ring=%.5f region=%.5f "
      "events=%.5f gap=%.5f tail=%.5f lockwait=%.5f "
      "dminflt=%ld dnvcsw=%ld dnivcsw=%ld migr=%d\n",hog,k,
      x.copy,x.wall,x.reserve,x.lock,x.ring,x.region,x.events,
      x.gap,x.tail,x.lockwait,x.dminflt,x.dnvcsw,x.dnivcsw,
      x.migrated);
  }
  std::printf("B63 hog=%d stall=%zu identity_max_abs=%.8f "
    "loadavg1=%.2f bound=5.0 hist_7.09082=OPEN\n",
    hog,stall,ident_max,loadavg1_50());
  REQUIRE(evs.size()>100);
  REQUIRE(ident_max<0.001);
}
// P0b historical-scene replication: B51 run5 shape (hog4,
// repeated snapshot, copy_cpu max 7.09082 wall 17.14,
// loadavg 0.39, n=1871, no per-event subsegments then).
// Attempt reproduction under hog4 and hog0; retain outcome.
TEST_CASE("b63 historical 7.09 replication","[framework][b63]"){
  const char* e=std::getenv("WF_B63_HOG");
  const int hog=e?std::atoi(e):4;
  Hog50 h; if(hog>0)h.start(hog);
  auto obs=make_full_54();
  const MemoryReport memory{};const ShapeCookObservability cook{};
  const RegionObservability regions{};
  std::vector<double> cpu,wall;
  std::size_t ge5=0,stall=0;
  const auto deadline=std::chrono::steady_clock::now()+
      std::chrono::seconds(10);
  while(std::chrono::steady_clock::now()<deadline){
    auto snap=obs->snapshot(memory,cook,regions,{});
    REQUIRE(snap.ok());
    const auto& v=snap.value();
    cpu.push_back(v.snapshot_copy_cpu_ms);
    wall.push_back(v.snapshot_copy_ms);
    if(v.snapshot_copy_cpu_ms>=5.0)++ge5;
    if(v.snapshot_copy_ms>=5.0&&v.snapshot_copy_cpu_ms>=5.0)++stall;
  }
  if(hog>0)h.join();
  std::printf("B63 repl hog=%d n=%zu copy_cpu mean=%.5f "
    "p99=%.5f p999=%.5f max=%.5f ge5=%zu copy_wall_max=%.5f "
    "stall=%zu loadavg1=%.2f bound=5.0 hist_7.09082=OPEN\n",
    hog,cpu.size(),mean50(cpu),pct54(cpu,0.99),pct54(cpu,0.999),
    *std::max_element(cpu.begin(),cpu.end()),ge5,
    *std::max_element(wall.begin(),wall.end()),stall,
    loadavg1_50());
  REQUIRE(cpu.size()>100);
}
TEST_CASE("b63 o4 hog8 focus","[framework][b63]"){
  std::printf("B63 o4 prereg=ABBA-clean internal_hog_only=1 "
    "exact_name_invocation=1 primary=ratio_p50 bound=1.01 "
    "paired=diagnostic_only hog=0/2/4 reps=8 hog8_reps=16 "
    "gate_switched=0 historical_reds=OPEN loadavg1_start=%.2f\n",
    loadavg1_50());
  for(int hog:{0,2,4,8}){
    const int reps=hog==8?16:8;
    Hog50 h; if(hog>0)h.start(hog);
    std::vector<double> p50v,pairv; std::size_t cross=0;
    const bool order[8]={true,false,false,true,
                         true,false,false,true};
    for(int rep=0;rep<reps;++rep){
      Paired50 r=paired50(ObservatoryLevel::Off,
          ObservatoryLevel::Full,order[rep%8],true);
      p50v.push_back(r.ratio_p50); pairv.push_back(r.ratio_paired);
      if(r.ratio_p50>1.01)++cross;
      std::printf("B63 o4 hog=%d rep=%d order=%s ratio_p50=%.5f "
        "paired=%.5f cross=%d loadavg1=%.2f\n",hog,rep,
        order[rep%8]?"AB":"BA",r.ratio_p50,r.ratio_paired,
        r.ratio_p50>1.01?1:0,loadavg1_50());
    }
    if(hog>0)h.join();
    std::printf("B63 o4 hog=%d cross=%zu/%d median_p50=%.5f "
      "median_paired=%.5f\n",hog,cross,reps,median50(p50v),
      median50(pairv));
  }
}
