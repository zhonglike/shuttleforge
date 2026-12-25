// WF-M7 batch73 WF-M7-BATCH73-ICD-O4-SNAPSHOT-DELIVERY-CLOSURE-001
// GPT 2026-12-16 11:01 B72 PARTIAL. P1 O4 falsifiable:
// estimator-variance vs resource-lifecycle-accumulation
// via split-half + deterministic bootstrap on identical
// samples; P0 ICD / P2 snapshot audit shell-side.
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

double quantile50(std::vector<double> v, double q) {
  std::sort(v.begin(), v.end());
  return v[static_cast<std::size_t>(q * double(v.size() - 1))];
}
struct Paired50 {
  double ratio_p50 = 0;       // gate estimator: P50(B)/P50(A)
  double ratio_paired = 0;    // median of per-step B/A
  double ratio_mean = 0, ratio_p25 = 0, ratio_p75 = 0,
         ratio_p90 = 0;  // B66 estimator decomposition (diagnostic)
  double p50_a = 0, p50_b = 0;
  double mean_a = 0, mean_b = 0;
  std::uint64_t hash_a = 0, hash_b = 0;
  long minor_delta = 0;
  std::vector<double> a_times, b_times;  // B73 raw samples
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
  out.ratio_mean = out.mean_b / out.mean_a;
  out.ratio_p25 = quantile50(b_times, 0.25) / quantile50(a_times, 0.25);
  out.ratio_p75 = quantile50(b_times, 0.75) / quantile50(a_times, 0.75);
  out.ratio_p90 = quantile50(b_times, 0.90) / quantile50(a_times, 0.90);
  out.hash_a = state_hash50(a, ids_a);
  out.hash_b = state_hash50(b, ids_b);
  out.minor_delta = minor_faults_50() - minor0;
  out.a_times = a_times; out.b_times = b_times;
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

struct MemHog71 {
  std::atomic<bool> stop{false};
  std::atomic<std::uint64_t> sink{0};
  std::atomic<std::uint64_t> passes{0};
  std::vector<std::thread> threads;
  std::size_t elems = 1u << 20;  // 8MB default
  bool readonly = false;
  void start(int n) {
    for (int i = 0; i < n; ++i) {
      threads.emplace_back([this] {
        std::vector<std::uint64_t> buf(elems, 1);
        std::uint64_t x = 0, p = 0;
        while (!stop.load(std::memory_order_relaxed)) {
          for (std::size_t k = 0; k < buf.size(); k += 8)
            x += buf[k] + k;
          if (!readonly)
            buf[(x >> 3) & (buf.size() - 1)] = x;
          ++p;
        }
        passes.fetch_add(p, std::memory_order_relaxed);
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
double thread_cpu_ms72(){
#if defined(__linux__)
  timespec ts{}; if(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&ts)==0)
    return ts.tv_sec*1000.0+ts.tv_nsec/1e6;
#endif
  return -1;
}
}  // namespace

namespace {
struct Ru68{long minflt=0,nvcsw=0,nivcsw=0;};
Ru68 ru68(){ Ru68 r;
#if defined(__linux__)
  rusage u{}; if(getrusage(RUSAGE_THREAD,&u)==0){
    r.minflt=u.ru_minflt;r.nvcsw=u.ru_nvcsw;r.nivcsw=u.ru_nivcsw;}
#endif
  return r; }
int cpu68(){
#if defined(__linux__)
  return sched_getcpu();
#else
  return -1;
#endif
}
long rss_kb71(){
  std::ifstream in("/proc/self/status"); std::string k;
  while(in>>k){ if(k=="VmRSS:"){ long v=-1; in>>v; return v; }
    std::string rest; std::getline(in,rest); }
  return -1;
}
}  // namespace

// P1 O4 falsifiable discrimination. Preregistered
// predictions on identical 600-step samples, arms
// hog0x8 + hog8x16 (B72-comparable):
// H_var (estimator variance): split-half (n=300)
//   cross rate > full (n=600) cross rate; median
//   half ratio ~= full median; median(half2-half1)
//   ~= 0 (|.|<=0.005); bootstrap frac>1.01 tracks
//   observed cross (cross reps frac>=0.4 median).
// H_life (lifecycle accumulation): median(half2-
//   half1) > +0.005 and quarter medians increasing;
//   half cross rate not elevated vs full.
// Either may fail; both failing = root cause OPEN.
// Diagnostic only; gate 1.01 frozen, no switch.
double seg_ratio73(const std::vector<double>& a,
                   const std::vector<double>& b,
                   std::size_t lo, std::size_t hi){
  return median50(std::vector<double>(b.begin()+lo,b.begin()+hi))/
         median50(std::vector<double>(a.begin()+lo,a.begin()+hi));
}
double boot_frac73(const std::vector<double>& a,
                   const std::vector<double>& b, int boots,
                   std::uint64_t seed){
  std::uint64_t x=seed?seed:1; auto rnd=[&]{
    x^=x<<13; x^=x>>7; x^=x<<17; return x; };
  std::size_t n=a.size(), over=0;
  std::vector<double> ra(n), rb(n);
  for(int i=0;i<boots;++i){
    for(std::size_t k=0;k<n;++k) ra[k]=a[rnd()%n];
    for(std::size_t k=0;k<n;++k) rb[k]=b[rnd()%n];
    if(median50(rb)/median50(ra)>1.01) ++over;
  }
  return double(over)/double(boots);
}
TEST_CASE("b73 o4 falsifiable","[framework][b73]"){
  std::printf("B73 o4 prereg=falsifiable arms=hog0x8,hog8x16 "
    "H_var=half_cross_gt_full+median_diff_abs_le_0.005 "
    "H_life=median_half2_minus_half1_gt_0.005+quarters_rising "
    "bootstrap=200_det_lcg internal_hog_only=1 exact_name=1 "
    "primary=ratio_p50 bound=1.01 diagnostics_only=1 "
    "gate_switched=0 historical_reds=OPEN "
    "loadavg1_start=%.2f rss_kb=%ld\n",
    loadavg1_50(),rss_kb71());
  const bool order[8]={true,false,false,true,
                       true,false,false,true};
  struct Acc{std::vector<double> p50v,pairv,h1v,h2v,diffv,bootv,
      boot_cross,boot_noncross,q1v,q4v;
    std::size_t cross=0,half_cross=0;};
  auto run_arm=[&](const char* arm,int hog,int reps){
    Acc a; Hog50 h; if(hog>0)h.start(hog);
    for(int rep=0;rep<reps;++rep){
      double load0=loadavg1_50(); Ru68 r0=ru68(); int c0=cpu68();
      double cpu0=thread_cpu_ms72();
      auto w0=std::chrono::steady_clock::now();
      Paired50 r=paired50(ObservatoryLevel::Off,
          ObservatoryLevel::Full,order[rep%8],true);
      double wall=std::chrono::duration<double,std::milli>(
          std::chrono::steady_clock::now()-w0).count();
      double cpu=thread_cpu_ms72()-cpu0;
      Ru68 r1=ru68(); int c1=cpu68(); double load1=loadavg1_50();
      double h1=seg_ratio73(r.a_times,r.b_times,0,300);
      double h2=seg_ratio73(r.a_times,r.b_times,300,600);
      double q1=seg_ratio73(r.a_times,r.b_times,0,150);
      double q4=seg_ratio73(r.a_times,r.b_times,450,600);
      double bf=boot_frac73(r.a_times,r.b_times,200,
          0xB73ull+std::uint64_t(rep*7919+hog));
      int cross=r.ratio_p50>1.01?1:0;
      std::printf("B73 o4 arm=%s rep=%d order=%s ratio_p50=%.5f "
        "paired=%.5f half1=%.5f half2=%.5f half_diff=%.5f "
        "q1=%.5f q4=%.5f boot_frac_gt101=%.3f cross=%d "
        "half_cross=%d hash_eq=%d wall_ms=%.2f "
        "thread_cpu_ms=%.2f desched_frac=%.4f dnvcsw=%ld "
        "dnivcsw=%ld dminflt=%ld load_before=%.2f "
        "load_after=%.2f cpu_start=%d cpu_end=%d rss_kb=%ld\n",
        arm,rep,order[rep%8]?"AB":"BA",r.ratio_p50,
        r.ratio_paired,h1,h2,h2-h1,q1,q4,bf,cross,
        (h1>1.01)+(h2>1.01),r.hash_a==r.hash_b?1:0,wall,cpu,
        wall>0?1.0-cpu/wall:-1,r1.nvcsw-r0.nvcsw,
        r1.nivcsw-r0.nivcsw,r1.minflt-r0.minflt,load0,load1,c0,c1,rss_kb71());
      a.p50v.push_back(r.ratio_p50); a.pairv.push_back(r.ratio_paired);
      a.h1v.push_back(h1); a.h2v.push_back(h2);
      a.diffv.push_back(h2-h1); a.bootv.push_back(bf);
      a.q1v.push_back(q1); a.q4v.push_back(q4);
      (cross?a.boot_cross:a.boot_noncross).push_back(bf);
      if(cross)++a.cross;
      a.half_cross+=std::size_t((h1>1.01)+(h2>1.01));
    }
    if(hog>0)h.join();
    std::printf("B73 o4 arm=%s cross=%zu/%zu half_cross=%zu/%zu "
      "median_p50=%.5f median_paired=%.5f median_half1=%.5f "
      "median_half2=%.5f median_half_diff=%.5f median_q1=%.5f "
      "median_q4=%.5f median_boot=%.3f "
      "median_boot_cross=%.3f median_boot_noncross=%.3f "
      "loadavg1_end=%.2f\n",arm,a.cross,a.p50v.size(),
      a.half_cross,2*a.p50v.size(),median50(a.p50v),
      median50(a.pairv),median50(a.h1v),median50(a.h2v),
      median50(a.diffv),median50(a.q1v),median50(a.q4v),
      median50(a.bootv),
      a.boot_cross.empty()?-1:median50(a.boot_cross),
      a.boot_noncross.empty()?-1:median50(a.boot_noncross),
      loadavg1_50());
    return a;
  };
  run_arm("hog0",0,8);
  run_arm("hog8",8,16);
}
// P2 current-implementation snapshot baseline (separate from
// historical 7.09 audit; new samples never impersonate history).
TEST_CASE("b73 snapshot current baseline","[framework][b73]"){
  const char* e=std::getenv("WF_B73_HOG");
  const int hog=e?std::atoi(e):0;
  Hog50 h; if(hog>0)h.start(hog);
  auto obs=make_full_54();
  const MemoryReport memory{};const ShapeCookObservability cook{};
  const RegionObservability regions{};
  std::vector<double> cpu,wall; std::size_t ge5=0,stall=0;
  double ident_max=0;
  const auto deadline=std::chrono::steady_clock::now()+
      std::chrono::seconds(6);
  while(std::chrono::steady_clock::now()<deadline){
    auto snap=obs->snapshot(memory,cook,regions,{});
    REQUIRE(snap.ok());
    const auto& v=snap.value();
    cpu.push_back(v.snapshot_copy_cpu_ms);
    wall.push_back(v.snapshot_copy_ms);
    if(v.snapshot_copy_cpu_ms>=5.0)++ge5;
    if(v.snapshot_copy_ms>=5.0&&v.snapshot_copy_cpu_ms>=5.0)++stall;
    double ident=v.snapshot_copy_cpu_ms-(v.copy_reserve_cpu_ms+
      v.copy_lock_cpu_ms+v.copy_ring_cpu_ms+v.copy_region_cpu_ms+
      v.copy_events_cpu_ms+v.copy_stamp_gap_cpu_ms+
      v.copy_tail_cpu_ms);
    ident_max=std::max(ident_max,std::abs(ident));
  }
  if(hog>0)h.join();
  std::printf("B73 baseline hog=%d n=%zu copy_cpu mean=%.5f "
    "p50=%.5f p99=%.5f p999=%.5f max=%.5f ge5=%zu "
    "copy_wall_max=%.5f stall=%zu identity_max_abs=%.8f "
    "loadavg1=%.2f bound=5.0 hist_7.09082=OPEN\n",
    hog,cpu.size(),mean50(cpu),pct54(cpu,0.5),pct54(cpu,0.99),
    pct54(cpu,0.999),*std::max_element(cpu.begin(),cpu.end()),
    ge5,*std::max_element(wall.begin(),wall.end()),stall,
    ident_max,loadavg1_50());
  REQUIRE(cpu.size()>100);
  REQUIRE(ident_max<0.001);
}
