// WF-M7 batch77 WF-M7-BATCH77-O4-POWER-IDENTIFIABILITY-ICD-CLOSURE-001
// GPT 2026-12-16 12:22 B76 PARTIAL (window 6b220144).
// P1 O4 powered identifiability: nice intervention
// n=48/arm (B76 required 47.5) + continuous analysis;
// P0/P2 shell-side.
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
#include <sys/syscall.h>
#include <unistd.h>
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
  std::vector<double> a_times, b_times;  // raw wall samples
  std::vector<double> a_cpu, b_cpu;  // B74 thread-CPU samples
};

// One paired repetition: two identical worlds, 600
// lockstep steps. alternate=true alternates AB/BA
// arm order per step (p3 v2 protocol); alternate=
// false with a_first=true is the exact fixed-order
// gate shape. Ratio is always B/A; both estimators
// are computed from the identical sample arrays.
double thread_cpu_ms74(){
#if defined(__linux__)
  timespec ts{}; if(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&ts)==0)
    return ts.tv_sec*1000.0+ts.tv_nsec/1e6;
#endif
  return -1;
}
Paired50 paired50(ObservatoryLevel level_a,
                  ObservatoryLevel level_b, bool a_first,
                  bool alternate = true) {
  Sim50 a(level_a);
  Sim50 b(level_b);
  const auto ids_a = build_pile50(a, 60);
  const auto ids_b = build_pile50(b, 60);
  std::vector<double> a_times, b_times, a_cpu, b_cpu;
  const long minor0 = minor_faults_50();
  for (int i = 0; i < 600; ++i) {
    const bool a_first_now =
        alternate ? ((i % 2 == 0) == a_first) : a_first;
    if (a_first_now) {
      auto t0 = std::chrono::steady_clock::now();
      double c0 = thread_cpu_ms74();
      a.world->step_once();
      double c1 = thread_cpu_ms74();
      auto t1 = std::chrono::steady_clock::now();
      b.world->step_once();
      double c2 = thread_cpu_ms74();
      auto t2 = std::chrono::steady_clock::now();
      a_cpu.push_back(c1 - c0);
      b_cpu.push_back(c2 - c1);
      a_times.push_back(
          std::chrono::duration<double, std::milli>(t1 - t0)
              .count());
      b_times.push_back(
          std::chrono::duration<double, std::milli>(t2 - t1)
              .count());
    } else {
      auto t0 = std::chrono::steady_clock::now();
      double c0 = thread_cpu_ms74();
      b.world->step_once();
      double c1 = thread_cpu_ms74();
      auto t1 = std::chrono::steady_clock::now();
      a.world->step_once();
      double c2 = thread_cpu_ms74();
      auto t2 = std::chrono::steady_clock::now();
      b_cpu.push_back(c1 - c0);
      a_cpu.push_back(c2 - c1);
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
  out.a_cpu = a_cpu; out.b_cpu = b_cpu;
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

// P1 O4 scheduler-causality intervention.
// B74: hog8 wall_cross 8/16 cpu_cross 2/16,
// median_cpu 1.00529 above prereg 1.005 line ->
// SCHEDULING-DOMINANT, NOT CONFIRMED. Correlation
// only. B75 manipulates scheduler arbitration while
// holding hog workload identical: hog threads at
// nice +15 vs nice 0, block-interleaved (4-rep
// blocks, ABBA) to cancel time drift. Hog CPU work
// per iteration unchanged; only CFS priority differs.
// Preregistered:
// H_sched_causal: niced wall_cross <= normal/2 AND
//   median_wall_niced <= median_wall_normal-0.005
//   AND |median_cpu diff| <=0.003 (work unchanged).
// H_sched_falsified: niced wall_cross >= normal-2
//   AND median_wall diff >-0.002 despite verified
//   nice application -> arbitration not main cause.
// Else inconclusive/interaction, root OPEN.
// Nice application verified per hog thread via
// getpriority; failure recorded, not hidden.
// Diagnostic only; gate 1.01 frozen, no switch.
namespace {
struct NiceHog75 {
  std::atomic<bool> stop{false};
  std::atomic<std::uint64_t> sink{0};
  std::atomic<int> nice_ok{0}, nice_fail{0};
  std::vector<std::thread> threads;
  void start(int n, int nice_val) {
    for (int i = 0; i < n; ++i) {
      threads.emplace_back([this, nice_val] {
#if defined(__linux__)
        if (nice_val != 0) {
          pid_t tid = static_cast<pid_t>(syscall(SYS_gettid));
          int rc = setpriority(PRIO_PROCESS, tid, nice_val);
          errno = 0;
          int got = getpriority(PRIO_PROCESS, tid);
          if (rc == 0 && got == nice_val) nice_ok.fetch_add(1);
          else nice_fail.fetch_add(1);
        }
#endif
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

// P1 preregistered powered identifiability.
// B76: required_n=47.5/arm for delta_p=0.25, NOT_IDENTIFIABLE
// at n=8-16. B77 runs the B75 nice intervention at powered
// n=48/arm, block-interleaved (8-rep blocks ABBA x3), hog
// workload identical, only CFS priority differs (nice+15 vs 0,
// verified per thread). Continuous wall_ratio primary alongside
// cross counts: median diff + Mann-Whitney U z (normal approx,
// tie-uncorrected, recorded as such).
// H_sched_causal_powered: niced cross <= normal cross-12
//   (delta_p>=0.25) AND median_wall diff <=-0.005 AND
//   |median_cpu diff|<=0.003.
// H_sched_falsified_powered: cross diff >=-4 AND median_wall
//   diff >-0.002 despite verified nice -> arbitration not
//   main cause at powered n.
// Else INCONCLUSIVE/interaction. Root OPEN unless causal line
// met; gate 1.01 frozen, no filtering, raw reps retained.
TEST_CASE("b77 o4 powered nice intervention","[framework][b77]"){
  const bool order[8]={true,false,false,true,
                       true,false,false,true};
  struct Acc{std::vector<double> wallv,cpuv,pairv;
    std::size_t wall_cross=0,cpu_cross=0;};
  auto run_rep=[&](const char* arm,Acc&a,int rep){
    double load0=loadavg1_50(); Ru68 r0=ru68(); int c0=cpu68();
    Paired50 r=paired50(ObservatoryLevel::Off,
        ObservatoryLevel::Full,order[rep%8],true);
    Ru68 r1=ru68(); int c1=cpu68(); double load1=loadavg1_50();
    double cpu_ratio=median50(r.b_cpu)/median50(r.a_cpu);
    int wc=r.ratio_p50>1.01?1:0;
    int cc=cpu_ratio>1.01?1:0;
    std::printf("B77 o4 arm=%s rep=%d order=%s wall_ratio=%.5f "
      "cpu_ratio=%.5f paired=%.5f wall_cross=%d cpu_cross=%d "
      "hash_eq=%d dnvcsw=%ld dnivcsw=%ld dminflt=%ld "
      "load_before=%.2f load_after=%.2f cpu_start=%d cpu_end=%d "
      "rss_kb=%ld\n",arm,rep,order[rep%8]?"AB":"BA",
      r.ratio_p50,cpu_ratio,r.ratio_paired,wc,cc,
      r.hash_a==r.hash_b?1:0,r1.nvcsw-r0.nvcsw,
      r1.nivcsw-r0.nivcsw,r1.minflt-r0.minflt,load0,load1,
      c0,c1,rss_kb71());
    std::fflush(stdout);
    a.wallv.push_back(r.ratio_p50);a.cpuv.push_back(cpu_ratio);
    a.pairv.push_back(r.ratio_paired);
    if(wc)++a.wall_cross;
    if(cc)++a.cpu_cross; };
  auto summarize=[&](const char* arm,const Acc&a){
    std::printf("B77 o4 arm=%s wall_cross=%zu/%zu cpu_cross=%zu/%zu "
      "median_wall=%.5f median_cpu=%.5f median_paired=%.5f "
      "mean_wall=%.5f loadavg1_end=%.2f\n",arm,a.wall_cross,
      a.wallv.size(),a.cpu_cross,a.cpuv.size(),median50(a.wallv),
      median50(a.cpuv),median50(a.pairv),mean50(a.wallv),
      loadavg1_50()); std::fflush(stdout); };
  std::printf("B77 power prereg=n48_per_arm delta_p=0.25 "
    "required_n_b76=47.5 bound=1.01 gate_switched=0 "
    "loadavg1=%.2f\n",loadavg1_50()); std::fflush(stdout);
  Acc a0; for(int rep=0;rep<8;++rep)run_rep("hog0",a0,rep);
  summarize("hog0",a0);
  Acc an,ai; int nice_ok_total=0,nice_fail_total=0;
  // 6 blocks x 8 reps/arm-block-pair: ABBA pattern over blocks
  const int blk_arm[6]={0,1,1,0,0,1}; // 0=normal first
  for(int blk=0;blk<6;++blk){
    for(int half=0;half<2;++half){
      int arm=(half==0)?blk_arm[blk]:1-blk_arm[blk];
      NiceHog75 h; h.start(8,arm?15:0);
      std::this_thread::sleep_for(std::chrono::milliseconds(200));
      for(int rep=0;rep<8;++rep)
        run_rep(arm?"niced15":"normal",arm?ai:an,blk*8+rep);
      h.join();
      nice_ok_total+=h.nice_ok.load();
      nice_fail_total+=h.nice_fail.load();
      std::printf("B77 block=%d arm=%s nice_ok=%d nice_fail=%d\n",
        blk,arm?"niced15":"normal",h.nice_ok.load(),
        h.nice_fail.load()); std::fflush(stdout);
    }
  }
  summarize("normal",an); summarize("niced15",ai);
  // Mann-Whitney U on wall_ratio (niced vs normal)
  std::vector<std::pair<double,int>> all;
  for(double v:an.wallv)all.push_back({v,0});
  for(double v:ai.wallv)all.push_back({v,1});
  std::sort(all.begin(),all.end());
  double rank_sum_niced=0;
  for(std::size_t i=0;i<all.size();){
    std::size_t j=i;
    while(j<all.size()&&all[j].first==all[i].first)++j;
    double avg_rank=(i+1+j)/2.0;
    for(std::size_t k=i;k<j;++k)
      if(all[k].second==1)rank_sum_niced+=avg_rank;
    i=j; }
  double n1=static_cast<double>(ai.wallv.size()),n2=static_cast<double>(an.wallv.size());
  double U=rank_sum_niced-n1*(n1+1)/2;
  double mu=n1*n2/2, sd=std::sqrt(n1*n2*(n1+n2+1)/12);
  double z=(U-mu)/sd;
  double med_diff=median50(ai.wallv)-median50(an.wallv);
  double cpu_diff=median50(ai.cpuv)-median50(an.cpuv);
  long cross_diff=(long)ai.wall_cross-(long)an.wall_cross;
  int causal=(cross_diff<=-12&&med_diff<=-0.005&&
              std::abs(cpu_diff)<=0.003)?1:0;
  int falsified=(cross_diff>=-4&&med_diff>-0.002)?1:0;
  std::printf("B77 power verdict_inputs normal_cross=%zu/48 "
    "niced_cross=%zu/48 cross_diff=%ld median_wall_diff=%.5f "
    "median_cpu_diff=%.5f mannwhitney_U=%.1f z=%.3f "
    "nice_ok_total=%d nice_fail_total=%d causal_line=%d "
    "falsified_line=%d bound=1.01 gate_switched=0\n",
    an.wall_cross,ai.wall_cross,cross_diff,med_diff,cpu_diff,
    U,z,nice_ok_total,nice_fail_total,causal,falsified);
  REQUIRE(an.wallv.size()==48);
  REQUIRE(ai.wallv.size()==48);
}
// P2 current-implementation snapshot baseline (separate from
// historical 7.09 audit; new samples never impersonate history).
TEST_CASE("b77 snapshot current baseline","[framework][b77]"){
  const char* e=std::getenv("WF_B77_HOG");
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
  std::printf("B77 baseline hog=%d n=%zu copy_cpu mean=%.5f "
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
