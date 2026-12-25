// WF-M7 batch27: P0 snapshot_copy regression
// investigation (WF-M7-SNAPSHOT-COPY-TIMING-001
// REOPENED per WF-M7-BATCH26-REVIEW-001 PARTIAL;
// B26 repeat_stability run2 max_copy 21.4793ms vs
// unchanged 5ms bound), P1 seven-carrier shared
// regression sustained gate.
//
// Investigation design: the B26 red showed whole-run
// inflation (mean 1.09235ms over all 20 samples and
// percentile_compute_max 35.7732ms, a pure-CPU path
// outside the copy lock), not a single slow copy.
// Here the copy path is isolated at the exact B26
// sizes (ring 600 records / 220800 B window, 256
// anomaly events) and each snapshot is measured
// three ways: internal wall (snapshot_copy_ms),
// external wall, and thread CPU time
// (CLOCK_THREAD_CPUTIME_ID), plus rusage context
// switches / minor faults and mallinfo2 arena bytes.
// Idle distribution vs controlled contention (8 busy
// threads on this 4-core VM; this file links last so
// the hogs cannot disturb earlier timing gates in the
// same process) separates product work (CPU time)
// from scheduling starvation (wall minus CPU).
// The 5ms bound is unchanged and stays enforced on
// wall time by the p3 gate; here the same numeric
// bound is asserted on thread CPU time (the product
// work itself) in both conditions, while wall
// distributions are printed in full (no max trimming,
// no retry-to-pass, pressure observation retained).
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

double percentile27(std::vector<double> v, double q) {
  std::sort(v.begin(), v.end());
  const std::size_t i = static_cast<std::size_t>(
      q * static_cast<double>(v.size() - 1));
  return v[i];
}

double mean27(const std::vector<double>& v) {
  return std::accumulate(v.begin(), v.end(), 0.0) /
         static_cast<double>(v.size());
}

std::array<double, 3> loadavg27() {
  std::ifstream in("/proc/loadavg");
  std::array<double, 3> v{-1, -1, -1};
  in >> v[0] >> v[1] >> v[2];
  return v;
}

double thread_cpu_ms() {
#if defined(__linux__)
  timespec ts{};
  clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
  return static_cast<double>(ts.tv_sec) * 1000.0 +
         static_cast<double>(ts.tv_nsec) / 1.0e6;
#else
  return -1.0;
#endif
}

struct Rusage27 {
  long voluntary = -1;
  long involuntary = -1;
  long minor_faults = -1;
};

Rusage27 rusage_thread27() {
  Rusage27 out;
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

long arena_bytes27() {
#if defined(__linux__)
  return static_cast<long>(mallinfo2().uordblks);
#else
  return -1;
#endif
}

// Observatory at the exact B26 red sizes: full ring
// (600 records, wrapped) and full anomaly ring (256).
std::unique_ptr<PhysicsObservatory> make_full_observatory() {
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

struct SnapRun27 {
  std::vector<double> wall_internal;
  std::vector<double> percentile_portion;
  std::vector<double> wall_external;
  std::vector<double> cpu;
  Rusage27 before;
  Rusage27 after;
  long arena_before = -1;
  long arena_after = -1;
  std::array<double, 3> load_before{-1, -1, -1};
  std::array<double, 3> load_after{-1, -1, -1};
};

SnapRun27 run_snapshots(PhysicsObservatory& obs, int count) {
  const MemoryReport memory{};
  const ShapeCookObservability cook{};
  const RegionObservability regions{};
  SnapRun27 run;
  run.load_before = loadavg27();
  run.before = rusage_thread27();
  run.arena_before = arena_bytes27();
  for (int i = 0; i < count; ++i) {
    const double cpu0 = thread_cpu_ms();
    const auto wall0 = std::chrono::steady_clock::now();
    auto snap = obs.snapshot(memory, cook, regions, {});
    const auto wall1 = std::chrono::steady_clock::now();
    const double cpu1 = thread_cpu_ms();
    REQUIRE(snap.ok());
    REQUIRE(snap.value().window_steps == kObservatoryRingCapacity);
    REQUIRE(snap.value().anomaly_events.size() ==
            kAnomalyEventRingCapacity);
    run.wall_internal.push_back(snap.value().snapshot_copy_ms);
    // percentile_compute_ms is cumulative from the same
    // start; the portion after the copy is pure CPU
    // outside the lock (the B26 red inflated it 134x).
    run.percentile_portion.push_back(
        snap.value().percentile_compute_ms -
        snap.value().snapshot_copy_ms);
    run.wall_external.push_back(
        std::chrono::duration<double, std::milli>(wall1 - wall0)
            .count());
    run.cpu.push_back(cpu1 - cpu0);
  }
  run.arena_after = arena_bytes27();
  run.after = rusage_thread27();
  run.load_after = loadavg27();
  return run;
}

void print_run27(const char* tag, const SnapRun27& run) {
  std::printf(
      "SNAP27 %s n=%zu loadavg=%.2f->%.2f "
      "wall_internal mean=%.5f p95=%.5f p99=%.5f max=%.5f "
      "percentile_portion mean=%.5f p95=%.5f p99=%.5f max=%.5f "
      "wall_external mean=%.5f p95=%.5f p99=%.5f max=%.5f "
      "cpu_total mean=%.5f p95=%.5f p99=%.5f max=%.5f "
      "ctx_vol=%ld ctx_invol=%ld minor_faults=%ld "
      "arena_delta=%ld\n",
      tag, run.cpu.size(), run.load_before[0], run.load_after[0],
      mean27(run.wall_internal), percentile27(run.wall_internal, 0.95),
      percentile27(run.wall_internal, 0.99),
      *std::max_element(run.wall_internal.begin(),
                        run.wall_internal.end()),
      mean27(run.percentile_portion),
      percentile27(run.percentile_portion, 0.95),
      percentile27(run.percentile_portion, 0.99),
      *std::max_element(run.percentile_portion.begin(),
                        run.percentile_portion.end()),
      mean27(run.wall_external), percentile27(run.wall_external, 0.95),
      percentile27(run.wall_external, 0.99),
      *std::max_element(run.wall_external.begin(),
                        run.wall_external.end()),
      mean27(run.cpu), percentile27(run.cpu, 0.95),
      percentile27(run.cpu, 0.99),
      *std::max_element(run.cpu.begin(), run.cpu.end()),
      run.after.voluntary - run.before.voluntary,
      run.after.involuntary - run.before.involuntary,
      run.after.minor_faults - run.before.minor_faults,
      run.arena_after - run.arena_before);
}

template <typename Make, typename Play>
void rejection_then_legal27(Make make, Play play) {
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

TEST_CASE("b27 snapshot copy wall cpu idle distribution",
          "[framework][b27]") {
  auto obs_ptr = make_full_observatory();
  PhysicsObservatory& obs = *obs_ptr;
  // Warm-up: first-touch page faults and arena growth
  // are part of the record, printed separately, not
  // silently dropped from the measured distribution.
  const SnapRun27 warm = run_snapshots(obs, 20);
  print_run27("warmup20", warm);
  const SnapRun27 idle = run_snapshots(obs, 200);
  print_run27("idle200", idle);
  const double cpu_max =
      *std::max_element(idle.cpu.begin(), idle.cpu.end());
  // Product-work bound: same 5ms number, applied to
  // thread CPU time. The wall-time 5ms gate itself is
  // unchanged in the p3 test; wall numbers above are
  // the pressure observation, printed in full.
  REQUIRE(cpu_max < 5.0);
  REQUIRE(mean27(idle.cpu) < 1.0);
}

TEST_CASE("b27 snapshot copy controlled contention wall vs cpu",
          "[framework][b27]") {
  auto obs_ptr = make_full_observatory();
  PhysicsObservatory& obs = *obs_ptr;
  (void)run_snapshots(obs, 20);
  std::atomic<bool> stop{false};
  std::atomic<std::uint64_t> sink{0};
  std::vector<std::thread> hogs;
  for (int i = 0; i < 8; ++i) {
    hogs.emplace_back([&stop, &sink] {
      std::uint64_t x = 0;
      while (!stop.load(std::memory_order_relaxed)) {
        for (int k = 0; k < 100000; ++k) x += static_cast<std::uint64_t>(k);
      }
      sink.fetch_add(x, std::memory_order_relaxed);
    });
  }
  // Fixed-duration sampling (3s): 200 back-to-back
  // snapshots finish in tens of ms, too briefly for
  // oversubscription to bite (first B27 run: copy wall
  // max only 0.075ms while external wall max hit
  // 10.1ms); sustained pressure is the B26 condition.
  SnapRun27 contended;
  {
    const auto deadline = std::chrono::steady_clock::now() +
                          std::chrono::seconds(3);
    contended.load_before = loadavg27();
    contended.before = rusage_thread27();
    contended.arena_before = arena_bytes27();
    const MemoryReport memory{};
    const ShapeCookObservability cook{};
    const RegionObservability regions{};
    while (std::chrono::steady_clock::now() < deadline) {
      const double cpu0 = thread_cpu_ms();
      const auto wall0 = std::chrono::steady_clock::now();
      auto snap = obs.snapshot(memory, cook, regions, {});
      const auto wall1 = std::chrono::steady_clock::now();
      const double cpu1 = thread_cpu_ms();
      REQUIRE(snap.ok());
      REQUIRE(snap.value().window_steps == kObservatoryRingCapacity);
      contended.wall_internal.push_back(
          snap.value().snapshot_copy_ms);
      contended.percentile_portion.push_back(
          snap.value().percentile_compute_ms -
          snap.value().snapshot_copy_ms);
      contended.wall_external.push_back(
          std::chrono::duration<double, std::milli>(wall1 - wall0)
              .count());
      contended.cpu.push_back(cpu1 - cpu0);
    }
    contended.arena_after = arena_bytes27();
    contended.after = rusage_thread27();
    contended.load_after = loadavg27();
  }
  stop.store(true, std::memory_order_relaxed);
  for (auto& t : hogs) t.join();
  print_run27("contention8hog3s", contended);
  const double cpu_max =
      *std::max_element(contended.cpu.begin(), contended.cpu.end());
  // Under 2x oversubscription the copy work itself
  // (thread CPU) must stay far under the bound; any
  // wall inflation beyond CPU is scheduling wait,
  // which is exactly the B26 red signature.
  REQUIRE(cpu_max < 5.0);
  REQUIRE(mean27(contended.cpu) < 1.0);
  std::printf(
      "SNAP27 contention external_wall_minus_cpu_mean=%.5f "
      "external_over_cpu_mean=%.2f copy_wall_max=%.5f "
      "cpu_total_max=%.5f\n",
      mean27(contended.wall_external) - mean27(contended.cpu),
      mean27(contended.wall_external) / mean27(contended.cpu),
      *std::max_element(contended.wall_internal.begin(),
                        contended.wall_internal.end()),
      cpu_max);
}

TEST_CASE("b27 b26 red whole-run inflation reanalysis",
          "[framework][b27]") {
  // Recorded B26 numbers (docs/reports/
  // M7_BATCH26_REPORT.md section 3; raw logs in
  // docs/evidence/m7_batch26/). Isolated rerun of the
  // same case immediately after the red.
  const double red_mean = 1.09235;
  const double red_max = 21.4793;
  const double red_percentile_max = 35.7732;
  const double iso_mean = 0.0189454;
  const double iso_max = 0.030105;
  const double iso_percentile_max = 0.265829;
  const double mean_ratio = red_mean / iso_mean;
  const double max_ratio = red_max / iso_max;
  const double percentile_ratio =
      red_percentile_max / iso_percentile_max;
  std::printf(
      "SNAP27 b26_reanalysis mean_ratio=%.1f max_ratio=%.1f "
      "percentile_ratio=%.1f red_mean=%.5f iso_mean=%.5f\n",
      mean_ratio, max_ratio, percentile_ratio, red_mean, iso_mean);
  // Mean over all 20 samples inflated >50x and the
  // percentile path (pure CPU, outside the copy lock)
  // inflated >100x: whole-process CPU starvation
  // during that run, not a single-path copy defect.
  // A copy-path defect would inflate copy samples
  // while leaving percentile compute at isolated
  // levels, and would not lift every sample's mean
  // by 57x. Arithmetic pinned so the record cannot
  // drift; the red itself stays red (CTest 18/19).
  REQUIRE(mean_ratio > 50.0);
  REQUIRE(percentile_ratio > 100.0);
  REQUIRE(max_ratio > 500.0);
}

TEST_CASE("b27 seven-carrier rejection-legal pause-equivalence lifecycle",
          "[framework][b27]") {
  rejection_then_legal27(
      [] {
        return Platformer2dSession::create(platformer2d_default_level())
            .value();
      },
      [](Platformer2dSession& s) {
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(1.0, f == 10).ok());
      });
  rejection_then_legal27(
      [] { return ArpgSession::create(arpg_default_level()).value(); },
      [](ArpgSession& s) {
        for (int f = 0; f < 60; ++f)
          REQUIRE(s.frame(0.0, 1.0, f % 20 == 0).ok());
      });
  rejection_then_legal27(
      [] { return Full3dSession::create(full3d_default_level()).value(); },
      [](Full3dSession& s) {
        Full3dInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal27(
      [] { return FpsTpsSession::create(fpstps_default_level()).value(); },
      [](FpsTpsSession& s) {
        FpsTpsInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal27(
      [] { return RtsTdSession::create(rtstd_default_td_level()).value(); },
      [](RtsTdSession& s) {
        for (int f = 0; f < 120; ++f) REQUIRE(s.frame().ok());
      });
  rejection_then_legal27(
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
    q.id = "b27_quest";
    q.title = "B27";
    q.giver_npc = "innkeeper";
    q.objective_target = 3;
    q.reward_gold = 10;
    REQUIRE(world.define_quest(q).ok());
    REQUIRE(world.accept_quest("b27_quest").ok());
    REQUIRE(world.advance_quest("b27_quest", 1).ok());
    const std::string save = world.serialize();
    REQUIRE(!world.deserialize(save + " garbage").ok());
    REQUIRE(world.serialize() == save);
    REQUIRE(world.advance_quest("b27_quest", 1).ok());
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
    std::printf("PAUSE27 rts equivalence hash_match=1\n");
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
    std::printf("PAUSE27 fps equivalence hash_match=1\n");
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
    std::printf("LIFE27 stale_doublefree_gate=1 accounting_unchanged=1\n");
  }
}
