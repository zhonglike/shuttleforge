// WF-M7 batch76 WF-M7-BATCH76-O4-IDENTIFIABILITY-ICD-PERSISTENCE-001
// GPT 2026-12-16 12:06 B75 PARTIAL (window 6b220144).
// P1 O4 identifiability: historical cross-rate series
// power/CI analysis + live hog8x16 replication;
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

// P1 preregistered identifiability analysis.
// Historical hog8 cross counts (n=16 each, documented
// B58-B74, wall/ratio_p50 caliber; B75 n=8 excluded
// from series, recorded separately):
// 7,5,6,7,3,9,5,4,6,6,5,9,7,8 (B58..B68,B72,B73,B74)
// Questions: (a) is between-batch variance beyond
// binomial sampling? (b) Wilson 95% CI width at n=8/16
// (c) n per arm to detect delta_p=0.25 (two-sided
// alpha .05 power .8, normal approx) (d) live hog8x16
// replication inside historical prediction interval?
// H_identifiable: required_n<=16 AND live cross
// outside historical 95% PI -> single batch can
// identify. Else NOT_IDENTIFIABLE_AT_CURRENT_N:
// batch-to-batch swings are sampling-consistent and
// per-batch causal verdicts are underpowered; root
// cause stays OPEN, gate 1.01 frozen, no filtering.
TEST_CASE("b76 o4 identifiability","[framework][b76]"){
  const int hist[]={7,5,6,7,3,9,5,4,6,6,5,9,7,8};
  const int hn=14; double sum=0; for(int v:hist)sum+=v;
  double p=sum/(hn*16.0);
  double mean=sum/hn, var=0;
  for(int v:hist)var+=(v-mean)*(v-mean);
  var/=(hn-1);
  double binom_var=16*p*(1-p);
  auto wilson=[&](double ph,int n,double&lo,double&hi){
    double z=1.959964, d=1+z*z/n;
    double c=(ph+z*z/(2*n))/d;
    double h=z*std::sqrt(ph*(1-ph)/n+z*z/(4.0*n*n))/d;
    lo=c-h; hi=c+h; };
  double lo8,hi8,lo16,hi16;
  wilson(p,8,lo8,hi8); wilson(p,16,lo16,hi16);
  // required n/arm delta=0.25 around p
  double p1=p, p2=p-0.25; if(p2<0.02)p2=0.02;
  double pb=(p1+p2)/2;
  double req=std::pow(1.959964*std::sqrt(2*pb*(1-pb))+
    0.841621*std::sqrt(p1*(1-p1)+p2*(1-p2)),2)/
    std::pow(p1-p2,2);
  double pi_sd=std::sqrt(var+binom_var);
  std::printf("B76 ident prereg=historical_series_power "
    "hist_batches=%d hist_cross_sum=%.0f p=%.4f "
    "between_var=%.3f binomial_var=%.3f var_ratio=%.3f "
    "wilson95_n8=[%.3f,%.3f] width8=%.3f "
    "wilson95_n16=[%.3f,%.3f] width16=%.3f "
    "required_n_per_arm_delta025=%.1f "
    "prediction_interval95_counts=[%.2f,%.2f] "
    "bound=1.01 gate_switched=0 loadavg1=%.2f\n",
    hn,sum,p,var,binom_var,var/binom_var,lo8,hi8,hi8-lo8,
    lo16,hi16,hi16-lo16,req,mean-1.96*pi_sd,
    mean+1.96*pi_sd,loadavg1_50());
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
    std::printf("B76 o4 arm=%s rep=%d order=%s wall_ratio=%.5f "
      "cpu_ratio=%.5f paired=%.5f wall_cross=%d cpu_cross=%d "
      "hash_eq=%d dnvcsw=%ld dnivcsw=%ld dminflt=%ld "
      "load_before=%.2f load_after=%.2f cpu_start=%d cpu_end=%d "
      "rss_kb=%ld\n",arm,rep,order[rep%8]?"AB":"BA",
      r.ratio_p50,cpu_ratio,r.ratio_paired,wc,cc,
      r.hash_a==r.hash_b?1:0,r1.nvcsw-r0.nvcsw,
      r1.nivcsw-r0.nivcsw,r1.minflt-r0.minflt,load0,load1,
      c0,c1,rss_kb71());
    a.wallv.push_back(r.ratio_p50);a.cpuv.push_back(cpu_ratio);
    a.pairv.push_back(r.ratio_paired);
    if(wc)++a.wall_cross;
    if(cc)++a.cpu_cross; };
  auto summarize=[&](const char* arm,const Acc&a){
    std::printf("B76 o4 arm=%s wall_cross=%zu/%zu cpu_cross=%zu/%zu "
      "median_wall=%.5f median_cpu=%.5f median_paired=%.5f "
      "loadavg1_end=%.2f\n",arm,a.wall_cross,a.wallv.size(),
      a.cpu_cross,a.cpuv.size(),median50(a.wallv),
      median50(a.cpuv),median50(a.pairv),loadavg1_50()); };
  Acc a0; for(int rep=0;rep<8;++rep)run_rep("hog0",a0,rep);
  summarize("hog0",a0);
  Acc a8; { NiceHog75 h; h.start(8,0);
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    for(int rep=0;rep<16;++rep)run_rep("hog8",a8,rep);
    h.join(); }
  summarize("hog8",a8);
  int live=(int)a8.wall_cross;
  int inside=(live>=mean-1.96*pi_sd&&live<=mean+1.96*pi_sd)?1:0;
  std::printf("B76 ident verdict_inputs live_hog8_wall_cross=%d/16 "
    "inside_historical_PI95=%d required_n=%.1f "
    "identifiable_at_n16=%d bound=1.01 gate_switched=0\n",
    live,inside,req,(req<=16&&!inside)?1:0);
  REQUIRE(a8.wallv.size()==16);
}
// P2 current-implementation snapshot baseline (separate from
// historical 7.09 audit; new samples never impersonate history).
TEST_CASE("b76 snapshot current baseline","[framework][b76]"){
  const char* e=std::getenv("WF_B76_HOG");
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
  std::printf("B76 baseline hog=%d n=%zu copy_cpu mean=%.5f "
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
