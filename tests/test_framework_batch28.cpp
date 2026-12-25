// WF-M7 batch28: P0 snapshot_copy per-event
// attribution (WF-M7-SNAPSHOT-COPY-TIMING-001 OPEN
// per WF-M7-BATCH27-REVIEW-001 PARTIAL; B27 CTest
// 17/19 two single-sample stall reds max 30.336 /
// 47.8628ms vs unchanged 5ms bound), P1
// seven-carrier shared regression sustained gate.
//
// B27 established group-level evidence: product work
// ~0.017ms mean, controlled contention inflates wall
// (max 62.4ms) while thread CPU stays <=0.63ms.
// Batch28 records every snapshot as an event with
// its own wall/cpu/wait/context-switch/minor-fault/
// arena/loadavg fields and classifies each stall
// event (copy wall >= 5ms bound) as product_cpu /
// allocation_associated / scheduling_wait, in two
// in-process groups: idle and controlled contention
// (8 hogs, 3s; this file links last so hogs cannot
// disturb earlier timing gates). The third group,
// CTest natural environment, is recorded by the p3
// gate's additive SNAP_P3_EVENT per-sample lines in
// the unit + repeat_stability runs. The 5ms bound
// is unchanged and stays enforced on wall time by
// the p3 gate; here the same numeric bound is
// asserted on thread CPU time (product work) and
// every stall must attribute to wait/allocation,
// never to product CPU. No max trimming, no retry.
#include "catch_amalgamated.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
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

using namespace wf::framework;
using namespace wf::physics;
namespace {

double percentile28(std::vector<double> v, double q) {
  std::sort(v.begin(), v.end());
  const std::size_t i = static_cast<std::size_t>(
      q * static_cast<double>(v.size() - 1));
  return v[i];
}

double mean28(const std::vector<double>& v) {
  return std::accumulate(v.begin(), v.end(), 0.0) /
         static_cast<double>(v.size());
}

double loadavg1_28() {
  std::ifstream in("/proc/loadavg");
  double v = -1.0;
  in >> v;
  return v;
}

double thread_cpu_ms28() {
#if defined(__linux__)
  timespec ts{};
  clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
  return static_cast<double>(ts.tv_sec) * 1000.0 +
         static_cast<double>(ts.tv_nsec) / 1.0e6;
#else
  return -1.0;
#endif
}

struct Rusage28 {
  long voluntary = -1;
  long involuntary = -1;
  long minor_faults = -1;
};

Rusage28 rusage_thread28() {
  Rusage28 out;
#if defined(__linux__)
  rusage ru{};
  if (getrusage(RUSAGE_THREAD, &ru) == 0) {
    out.voluntary = ru.ru_nvcsw;
    out.involuntary = ru.ru_nivcsw;
    out.minor_faults = ru.ru_minflt;
  }
#endif
  return out;
}

long arena_bytes28() {
#if defined(__linux__)
  return static_cast<long>(mallinfo2().uordblks);
#else
  return -1;
#endif
}

std::unique_ptr<PhysicsObservatory> make_full_observatory28() {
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

// One snapshot = one event. wait = external wall -
// thread CPU (time the thread was not running, plus
// measurement overhead). Deltas are per-event
// rusage/arena changes across the snapshot call.
struct Event28 {
  std::size_t index = 0;
  double copy_wall = 0.0;
  double percentile_portion = 0.0;
  double ext_wall = 0.0;
  double cpu = 0.0;
  // B50 stage CPU stamps (independent b28 fix):
  double copy_cpu = 0.0;
  double pct_cpu = 0.0;
  double wait = 0.0;
  long ctx_vol = 0;
  long ctx_invol = 0;
  long minor_faults = 0;
  long arena_delta = 0;
  double loadavg1 = -1.0;
};

enum class Class28 { Normal, Elevated, StallProduct,
                     StallAllocation, StallScheduling,
                     StallPercentileCpu };

const char* class_name28(Class28 c) {
  switch (c) {
    case Class28::Normal: return "normal";
    case Class28::Elevated: return "elevated";
    case Class28::StallProduct: return "stall_product_cpu";
    case Class28::StallAllocation:
      return "stall_allocation_associated";
    case Class28::StallScheduling:
      return "stall_scheduling_wait";
    case Class28::StallPercentileCpu:
      return "stall_percentile_cpu";
  }
  return "?";
}

// Stall = copy wall at/over the unchanged 5ms gate
// bound; elevated = >=1ms (50x product mean) but
// under the bound. Allocation association requires
// fault evidence on that same event, or arena growth
// beyond 2x the steady per-snapshot allocation
// (measured constant 237280 B/event while the
// snapshot result is alive; first B28 run showed
// arena_delta is otherwise non-discriminative,
// corr_copy_arena=0.000). A stall with low CPU and
// no allocation evidence is scheduling wait by
// elimination, with ctx/wait fields printed.
// B50 independent fix (GPT B49): old chain spliced
// copy WALL with TOTAL cpu, which never proved
// copy-stage cpu>=5 (B36/B49 precedent: cpu inflated
// in percentile phase, copy clean). New chain uses
// stage CPU stamps: StallProduct iff copy_wall>=5
// AND copy_cpu>=5; percentile cpu stall is its own
// class, never sharing a generic status with the
// b23 wall red. Historical run3b b28 red retained
// as recorded; it cannot be retroactively
// reclassified (no stage stamps existed then).
Class28 classify28(const Event28& e) {
  if (e.copy_wall < 1.0 && e.pct_cpu < 5.0)
    return Class28::Normal;
  if (e.copy_wall < 5.0 && e.pct_cpu < 5.0)
    return Class28::Elevated;
  if (e.copy_wall >= 5.0 && e.copy_cpu >= 5.0)
    return Class28::StallProduct;
  if (e.pct_cpu >= 5.0) return Class28::StallPercentileCpu;
  if (e.minor_faults > 0 || e.arena_delta > 474560)
    return Class28::StallAllocation;
  return Class28::StallScheduling;
}

struct Group28 {
  std::vector<Event28> events;
  double load_before = -1.0;
  double load_after = -1.0;
};

Group28 run_events28(PhysicsObservatory& obs, int count,
                     double duration_s) {
  const MemoryReport memory{};
  const ShapeCookObservability cook{};
  const RegionObservability regions{};
  Group28 group;
  group.load_before = loadavg1_28();
  double load = group.load_before;
  const auto deadline = std::chrono::steady_clock::now() +
      std::chrono::duration<double>(duration_s);
  std::size_t i = 0;
  while (count > 0 ? i < static_cast<std::size_t>(count)
                   : std::chrono::steady_clock::now() < deadline) {
    if (i % 25 == 0) load = loadavg1_28();
    const Rusage28 ru0 = rusage_thread28();
    const long arena0 = arena_bytes28();
    const double cpu0 = thread_cpu_ms28();
    const auto wall0 = std::chrono::steady_clock::now();
    auto snap = obs.snapshot(memory, cook, regions, {});
    const auto wall1 = std::chrono::steady_clock::now();
    const double cpu1 = thread_cpu_ms28();
    const long arena1 = arena_bytes28();
    const Rusage28 ru1 = rusage_thread28();
    REQUIRE(snap.ok());
    REQUIRE(snap.value().window_steps == kObservatoryRingCapacity);
    REQUIRE(snap.value().anomaly_events.size() ==
            kAnomalyEventRingCapacity);
    Event28 e;
    e.index = i;
    e.copy_wall = snap.value().snapshot_copy_ms;
    e.percentile_portion = snap.value().percentile_compute_ms -
                           snap.value().snapshot_copy_ms;
    e.copy_cpu = snap.value().snapshot_copy_cpu_ms;
    e.pct_cpu = snap.value().percentile_cpu_ms;
    e.ext_wall = std::chrono::duration<double, std::milli>(
                     wall1 - wall0).count();
    e.cpu = cpu1 - cpu0;
    e.wait = e.ext_wall - e.cpu;
    e.ctx_vol = ru1.voluntary - ru0.voluntary;
    e.ctx_invol = ru1.involuntary - ru0.involuntary;
    e.minor_faults = ru1.minor_faults - ru0.minor_faults;
    e.arena_delta = arena1 - arena0;
    e.loadavg1 = load;
    group.events.push_back(e);
    ++i;
  }
  group.load_after = loadavg1_28();
  return group;
}

double pearson28(const std::vector<double>& x,
                 const std::vector<double>& y) {
  const double mx = mean28(x);
  const double my = mean28(y);
  double sxy = 0.0, sxx = 0.0, syy = 0.0;
  for (std::size_t i = 0; i < x.size(); ++i) {
    sxy += (x[i] - mx) * (y[i] - my);
    sxx += (x[i] - mx) * (x[i] - mx);
    syy += (y[i] - my) * (y[i] - my);
  }
  if (sxx <= 0.0 || syy <= 0.0) return 0.0;
  return sxy / std::sqrt(sxx * syy);
}

void print_group28(const char* tag, const Group28& group) {
  std::vector<double> copy, cpu, wait, minor, arena, ctxi;
  long counts[6] = {0, 0, 0, 0, 0, 0};
  long minor_total = 0, ctxi_total = 0;
  long arena_total = 0;
  double stall_minor = 0.0, stall_ctxi = 0.0, stall_wait = 0.0;
  double norm_minor = 0.0, norm_ctxi = 0.0;
  long stall_n = 0, norm_n = 0;
  for (const Event28& e : group.events) {
    copy.push_back(e.copy_wall);
    cpu.push_back(e.cpu);
    wait.push_back(e.wait);
    minor.push_back(static_cast<double>(e.minor_faults));
    arena.push_back(static_cast<double>(e.arena_delta));
    ctxi.push_back(static_cast<double>(e.ctx_invol));
    counts[static_cast<int>(classify28(e))]++;
    minor_total += e.minor_faults;
    ctxi_total += e.ctx_invol;
    arena_total += e.arena_delta;
    if (e.copy_wall >= 5.0) {
      ++stall_n;
      stall_minor += static_cast<double>(e.minor_faults);
      stall_ctxi += static_cast<double>(e.ctx_invol);
      stall_wait += e.wait;
    } else {
      ++norm_n;
      norm_minor += static_cast<double>(e.minor_faults);
      norm_ctxi += static_cast<double>(e.ctx_invol);
    }
  }
  std::printf(
      "SNAP28 %s n=%zu loadavg=%.2f->%.2f "
      "copy_wall mean=%.5f p95=%.5f p99=%.5f max=%.5f "
      "cpu mean=%.5f p95=%.5f p99=%.5f max=%.5f "
      "wait mean=%.5f p99=%.5f max=%.5f "
      "normal=%ld elevated=%ld stall_product=%ld "
      "stall_alloc=%ld stall_sched=%ld stall_pct_cpu=%ld "
      "minor_faults_total=%ld ctx_invol_total=%ld "
      "arena_delta_total=%ld "
      "corr_copy_minor=%.3f corr_copy_arena=%.3f "
      "corr_copy_ctxinvol=%.3f corr_copy_cpu=%.3f "
      "corr_copy_wait=%.3f\n",
      tag, group.events.size(), group.load_before,
      group.load_after, mean28(copy), percentile28(copy, 0.95),
      percentile28(copy, 0.99),
      *std::max_element(copy.begin(), copy.end()), mean28(cpu),
      percentile28(cpu, 0.95), percentile28(cpu, 0.99),
      *std::max_element(cpu.begin(), cpu.end()), mean28(wait),
      percentile28(wait, 0.99),
      *std::max_element(wait.begin(), wait.end()), counts[0],
      counts[1], counts[2], counts[3], counts[4], counts[5],
      minor_total,
      ctxi_total, arena_total, pearson28(copy, minor),
      pearson28(copy, arena), pearson28(copy, ctxi),
      pearson28(copy, cpu), pearson28(copy, wait));
  std::printf(
      "SNAP28 %s association stall_n=%ld "
      "stall_mean_minor=%.3f stall_mean_ctxinvol=%.3f "
      "stall_mean_wait=%.5f nonstall_n=%ld "
      "nonstall_mean_minor=%.3f "
      "nonstall_mean_ctxinvol=%.3f\n",
      tag, stall_n,
      stall_n ? stall_minor / static_cast<double>(stall_n) : 0.0,
      stall_n ? stall_ctxi / static_cast<double>(stall_n) : 0.0,
      stall_n ? stall_wait / static_cast<double>(stall_n) : 0.0,
      norm_n,
      norm_n ? norm_minor / static_cast<double>(norm_n) : 0.0,
      norm_n ? norm_ctxi / static_cast<double>(norm_n) : 0.0);
  std::vector<Event28> worst = group.events;
  std::sort(worst.begin(), worst.end(),
            [](const Event28& a, const Event28& b) {
              return a.copy_wall > b.copy_wall;
            });
  const std::size_t top = std::min<std::size_t>(worst.size(), 10);
  for (std::size_t r = 0; r < top; ++r) {
    const Event28& e = worst[r];
    std::printf(
        "SNAP28_EVENT %s rank=%zu idx=%zu copy=%.5f pct=%.5f "
        "ext=%.5f cpu=%.5f wait=%.5f ctx_vol=%ld ctx_invol=%ld "
        "minor=%ld arena_delta=%ld loadavg1=%.2f class=%s\n",
        tag, r, e.index, e.copy_wall, e.percentile_portion,
        e.ext_wall, e.cpu, e.wait, e.ctx_vol, e.ctx_invol,
        e.minor_faults, e.arena_delta, e.loadavg1,
        class_name28(classify28(e)));
  }
  const Event28& ww = *std::max_element(
      group.events.begin(), group.events.end(),
      [](const Event28& a, const Event28& b) {
        return a.wait < b.wait;
      });
  std::printf(
      "SNAP28_WORSTWAIT %s idx=%zu copy=%.5f pct=%.5f "
      "ext=%.5f cpu=%.5f wait=%.5f ctx_invol=%ld minor=%ld "
      "arena_delta=%ld loadavg1=%.2f class=%s\n",
      tag, ww.index, ww.copy_wall, ww.percentile_portion,
      ww.ext_wall, ww.cpu, ww.wait, ww.ctx_invol,
      ww.minor_faults, ww.arena_delta, ww.loadavg1,
      class_name28(classify28(ww)));
}

void require_attribution28(const Group28& group) {
  std::vector<double> cpu;
  long classified = 0;
  for (const Event28& e : group.events) {
    cpu.push_back(e.cpu);
    ++classified;
    // No stall may attribute to product copy CPU work;
    // percentile cpu stall is classified separately.
    REQUIRE(classify28(e) != Class28::StallProduct);
    REQUIRE(e.copy_cpu < 5.0);
  }
  REQUIRE(classified ==
          static_cast<long>(group.events.size()));
  REQUIRE(*std::max_element(cpu.begin(), cpu.end()) < 5.0);
  REQUIRE(mean28(cpu) < 1.0);
}

template <typename Make, typename Play>
void rejection_then_legal28(Make make, Play play) {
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

}  // namespace

TEST_CASE("b28 snapshot per-event attribution idle",
          "[framework][b28]") {
  auto obs_ptr = make_full_observatory28();
  PhysicsObservatory& obs = *obs_ptr;
  const Group28 warm = run_events28(obs, 20, 0.0);
  print_group28("warmup20", warm);
  const Group28 idle = run_events28(obs, 500, 0.0);
  print_group28("idle500", idle);
  require_attribution28(idle);
}

TEST_CASE("b28 snapshot per-event attribution contention",
          "[framework][b28]") {
  auto obs_ptr = make_full_observatory28();
  PhysicsObservatory& obs = *obs_ptr;
  (void)run_events28(obs, 20, 0.0);
  std::atomic<bool> stop{false};
  std::atomic<std::uint64_t> sink{0};
  std::vector<std::thread> hogs;
  for (int i = 0; i < 8; ++i) {
    hogs.emplace_back([&stop, &sink] {
      std::uint64_t x = 0;
      while (!stop.load(std::memory_order_relaxed)) {
        for (int k = 0; k < 100000; ++k)
          x += static_cast<std::uint64_t>(k);
      }
      sink.fetch_add(x, std::memory_order_relaxed);
    });
  }
  const Group28 contended = run_events28(obs, 0, 3.0);
  stop.store(true, std::memory_order_relaxed);
  for (auto& t : hogs) t.join();
  print_group28("contention8hog3s", contended);
  require_attribution28(contended);
}

TEST_CASE("b28 seven-carrier rejection-legal pause-equivalence lifecycle",
          "[framework][b28]") {
  rejection_then_legal28(
      [] {
        return Platformer2dSession::create(platformer2d_default_level())
            .value();
      },
      [](Platformer2dSession& s) {
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(1.0, f == 10).ok());
      });
  rejection_then_legal28(
      [] { return ArpgSession::create(arpg_default_level()).value(); },
      [](ArpgSession& s) {
        for (int f = 0; f < 60; ++f)
          REQUIRE(s.frame(0.0, 1.0, f % 20 == 0).ok());
      });
  rejection_then_legal28(
      [] { return Full3dSession::create(full3d_default_level()).value(); },
      [](Full3dSession& s) {
        Full3dInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal28(
      [] { return FpsTpsSession::create(fpstps_default_level()).value(); },
      [](FpsTpsSession& s) {
        FpsTpsInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal28(
      [] { return RtsTdSession::create(rtstd_default_td_level()).value(); },
      [](RtsTdSession& s) {
        for (int f = 0; f < 120; ++f) REQUIRE(s.frame().ok());
      });
  rejection_then_legal28(
      [] { return GalVnSession::create(galvn_default_story()).value(); },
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
    q.id = "b28_quest";
    q.title = "B28";
    q.giver_npc = "innkeeper";
    q.objective_target = 3;
    q.reward_gold = 10;
    REQUIRE(world.define_quest(q).ok());
    REQUIRE(world.accept_quest("b28_quest").ok());
    REQUIRE(world.advance_quest("b28_quest", 1).ok());
    const std::string save = world.serialize();
    REQUIRE(!world.deserialize(save + " garbage").ok());
    REQUIRE(world.serialize() == save);
    REQUIRE(world.advance_quest("b28_quest", 1).ok());
    REQUIRE(world.deserialize(save).ok());
    REQUIRE(world.serialize() == save);
  }
  {
    auto paused = RtsTdSession::create(rtstd_default_rts_level()).value();
    auto direct = RtsTdSession::create(rtstd_default_rts_level()).value();
    for (auto* s : {&paused, &direct}) {
      REQUIRE(s->select_box(0.0, 0.0, 32.0, 24.0).value() > 0);
      REQUIRE(s->issue_order(RtsTdOrderKind::AttackMove, 28.5, 11.5).ok());
      for (int f = 0; f < 30; ++f) REQUIRE(s->frame().ok());
    }
    REQUIRE(paused.frame(true).ok());
    REQUIRE(paused.paused());
    const auto frozen = paused.state_hash();
    for (int f = 0; f < 100; ++f) REQUIRE(paused.frame().ok());
    REQUIRE(paused.state_hash() == frozen);
    REQUIRE(paused.frame(true).ok());
    REQUIRE(!paused.paused());
    for (int f = 0; f < 90; ++f) {
      REQUIRE(paused.frame().ok());
      REQUIRE(direct.frame().ok());
    }
    REQUIRE(paused.state_hash() == direct.state_hash());
    std::printf("PAUSE28 rts equivalence hash_match=1\n");
  }
  {
    auto paused = FpsTpsSession::create(fpstps_default_level()).value();
    auto direct = FpsTpsSession::create(fpstps_default_level()).value();
    FpsTpsInput in;
    in.move_z = 1.0;
    for (int f = 0; f < 30; ++f) {
      REQUIRE(paused.frame(in).ok());
      REQUIRE(direct.frame(in).ok());
    }
    FpsTpsInput pause;
    pause.pause_toggle = true;
    REQUIRE(paused.frame(pause).ok());
    const auto frozen = paused.state_hash();
    for (int f = 0; f < 100; ++f) REQUIRE(paused.frame(in).ok());
    REQUIRE(paused.state_hash() == frozen);
    REQUIRE(paused.frame(pause).ok());
    for (int f = 0; f < 60; ++f) {
      REQUIRE(paused.frame(in).ok());
      REQUIRE(direct.frame(in).ok());
    }
    REQUIRE(paused.state_hash() == direct.state_hash());
    std::printf("PAUSE28 fps equivalence hash_match=1\n");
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
    const auto allocs = alloc.allocations();
    const auto releases = alloc.releases();
    REQUIRE(!alloc.release(a.value()).ok());
    REQUIRE(!alloc.write(a.value(), packed).ok());
    REQUIRE(alloc.allocations() == allocs);
    REQUIRE(alloc.releases() == releases);
    REQUIRE(alloc.live_segments() == 0);
    auto b = alloc.allocate(3);
    REQUIRE(b.ok());
    REQUIRE(b.value().offset == a.value().offset);
    REQUIRE(b.value().generation != a.value().generation);
    std::vector<std::uint8_t> other = packed;
    other[0] ^= 0xFF;
    REQUIRE(!alloc.write(a.value(), other).ok());
    REQUIRE(alloc.write(b.value(), packed).ok());
    REQUIRE(alloc.live_segments() == 1);
    REQUIRE(alloc.allocations() == alloc.releases() + 1);
    std::printf("LIFE28 stale_doublefree_gate=1 accounting_unchanged=1\n");
  }
}
