// WF-M7 batch29: P0 O3 ratio gate investigation
// (WF-M7-BATCH28-REVIEW-001 PARTIAL; B28 CTest unit
// red E2E-11 O3 median ratio 1.01101 vs unchanged
// 1.01 bound, ratios 1.00731/1.01101/1.01562
// preserved; snapshot_copy attribution accepted,
// debt OPEN), P1 seven-carrier shared regression
// sustained gate.
//
// The O3 gate (tests/test_m5_integration.cpp E2E-11)
// is NOT modified here: ratio of per-step P50s
// (Full/Off), fixed Off-then-Full order, 600 paired
// steps of an identical 60-box pile, median of 3
// repetitions, bound <= 1.01 unchanged, no rounding,
// no sample picking. This file replicates that exact
// workload/estimator and adds attribution controls
// the gate itself does not print:
//   gate     Off/Full, Off first  (exact replica)
//   null_off Off/Off,  first/second (order+noise null)
//   null_full Full/Full, first/second (order+noise null)
//   reversed Off/Full, Full first (arm-order effect)
//   hog      gate replica under 8 CPU hogs (diagnostic)
// Each prints absolute per-step P50/mean for both
// arms (the gate prints ratios only), the ratio-of-
// P50s estimator, and the per-step paired-ratio
// median estimator on the same samples. Workload
// consistency is asserted by identical final state
// hash Off vs Full after the same 600 steps.
// This file links after batch28 so hogs cannot
// disturb earlier timing gates.
#include "catch_amalgamated.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <memory>
#include <numeric>
#include <string>
#include <thread>
#include <vector>

#if defined(__linux__)
#include <sys/resource.h>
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
#include "weftforge/physics/physics_world.h"
#include "weftforge/world/partition.h"

using namespace wf::framework;
using namespace wf::physics;
namespace w = wf::world;
namespace {

double loadavg1_29() {
  std::ifstream in("/proc/loadavg");
  double v = -1.0;
  in >> v;
  return v;
}

long minor_faults_29() {
#if defined(__linux__)
  rusage ru{};
  if (getrusage(RUSAGE_THREAD, &ru) == 0) return ru.ru_minflt;
#endif
  return -1;
}

double median29(std::vector<double> v) {
  std::sort(v.begin(), v.end());
  return v[v.size() / 2];
}
double mean29(const std::vector<double>& v) {
  return std::accumulate(v.begin(), v.end(), 0.0) /
         static_cast<double>(v.size());
}

// Exact E2E-11 workload replica: same config, same
// 60-box pile, same salts (test_m5_integration.cpp).
struct Sim29 {
  std::unique_ptr<PhysicsWorld> world;
  std::uint64_t next_counter = 1;
  explicit Sim29(ObservatoryLevel level) {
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
    REQUIRE(world->wait_shape_ready(handle.value(), 30.0).ok());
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

ShapeDesc box29(float hx, float hy, float hz) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Box;
  desc.half_extents = wf::Vec3{hx, hy, hz};
  return desc;
}

std::vector<BodyId> build_pile29(Sim29& sim, int boxes) {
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
  const ShapeHandle box = sim.shape(box29(0.5f, 0.5f, 0.5f));
  const ShapeHandle wall = sim.shape(box29(0.25f, 2.0f, 6.0f));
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

std::uint64_t state_hash29(Sim29& sim, std::vector<BodyId> ids) {
  std::sort(ids.begin(), ids.end(),
            [](BodyId a, BodyId b) {
              return a.high != b.high ? a.high < b.high
                                      : a.low < b.low;
            });
  std::uint64_t hash = 1469598103934665603ull;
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

struct Paired29 {
  double ratio_p50 = 0;       // gate estimator: P50(B)/P50(A)
  double ratio_paired = 0;    // median of per-step B/A
  double p50_a = 0, p50_b = 0;
  double mean_a = 0, mean_b = 0;
  std::uint64_t hash_a = 0, hash_b = 0;
  long minor_delta = 0;
};

// One paired repetition, exact gate shape: two
// identical worlds, 600 lockstep steps. a_first
// selects arm order; ratio is always B/A.
Paired29 paired29(ObservatoryLevel level_a,
                  ObservatoryLevel level_b, bool a_first) {
  Sim29 a(level_a);
  Sim29 b(level_b);
  const auto ids_a = build_pile29(a, 60);
  const auto ids_b = build_pile29(b, 60);
  std::vector<double> a_times, b_times;
  const long minor0 = minor_faults_29();
  for (int i = 0; i < 600; ++i) {
    if (a_first) {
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
  Paired29 out;
  out.p50_a = median29(a_times);
  out.p50_b = median29(b_times);
  out.mean_a = mean29(a_times);
  out.mean_b = mean29(b_times);
  out.ratio_p50 = out.p50_b / out.p50_a;
  std::vector<double> paired;
  for (std::size_t i = 0; i < a_times.size(); ++i)
    paired.push_back(b_times[i] / a_times[i]);
  out.ratio_paired = median29(paired);
  out.hash_a = state_hash29(a, ids_a);
  out.hash_b = state_hash29(b, ids_b);
  out.minor_delta = minor_faults_29() - minor0;
  return out;
}

struct Config29 {
  double median_ratio = 0;
  std::vector<Paired29> reps;
};

// Median of 3 repetitions, exactly the gate rule.
Config29 run_config29(const char* name, ObservatoryLevel la,
                      ObservatoryLevel lb, bool a_first) {
  Config29 cfg;
  std::vector<double> ratios;
  for (int rep = 0; rep < 3; ++rep) {
    Paired29 r = paired29(la, lb, a_first);
    ratios.push_back(r.ratio_p50);
    std::printf(
        "O3B29 %s rep=%d ratio_p50=%.5f ratio_paired=%.5f "
        "p50_a_ms=%.4f p50_b_ms=%.4f mean_a_ms=%.4f "
        "mean_b_ms=%.4f minor_delta=%ld hash_eq=%d "
        "loadavg1=%.2f\n",
        name, rep, r.ratio_p50, r.ratio_paired, r.p50_a,
        r.p50_b, r.mean_a, r.mean_b, r.minor_delta,
        r.hash_a == r.hash_b ? 1 : 0, loadavg1_29());
    cfg.reps.push_back(r);
  }
  cfg.median_ratio = median29(ratios);
  std::printf("O3B29 %s median_ratio=%.5f bound=1.01\n", name,
              cfg.median_ratio);
  return cfg;
}

template <typename Make, typename Play>
void rejection_then_legal29(Make make, Play play) {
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

TEST_CASE("b29 o3 ratio gate attribution controls",
          "[framework][b29]") {
  std::printf("O3B29 start loadavg1=%.2f\n", loadavg1_29());
  // Exact gate replica at the original 1.01 bound.
  const Config29 gate = run_config29(
      "gate_off_full_off_first", ObservatoryLevel::Off,
      ObservatoryLevel::Full, true);
  for (const auto& r : gate.reps)
    REQUIRE(r.hash_a == r.hash_b);  // workload identical
  REQUIRE(gate.median_ratio <= 1.01);
  // Null controls: identical arms, same estimator and
  // order. Any systematic deviation from 1.0 here is
  // estimator/order/noise, not observatory overhead.
  const Config29 null_off = run_config29(
      "null_off_off", ObservatoryLevel::Off,
      ObservatoryLevel::Off, true);
  REQUIRE(null_off.median_ratio <= 1.01);
  const Config29 null_full = run_config29(
      "null_full_full", ObservatoryLevel::Full,
      ObservatoryLevel::Full, true);
  REQUIRE(null_full.median_ratio <= 1.01);
  // Arm-order effect: Full stepped first.
  const Config29 reversed = run_config29(
      "reversed_off_full_full_first", ObservatoryLevel::Off,
      ObservatoryLevel::Full, false);
  for (const auto& r : reversed.reps)
    REQUIRE(r.hash_a == r.hash_b);
  std::printf(
      "O3B29 summary gate=%.5f null_off=%.5f null_full=%.5f "
      "reversed=%.5f order_effect=%.5f bound=1.01\n",
      gate.median_ratio, null_off.median_ratio,
      null_full.median_ratio, reversed.median_ratio,
      gate.median_ratio - reversed.median_ratio);
}

TEST_CASE("b29 o3 gate replica under contention diagnostic",
          "[framework][b29]") {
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
  // Diagnostic only (no bound asserted): does suite
  // contention move the median-of-3 estimator across
  // the 1.01 bound with identical workload?
  const Config29 hog = run_config29(
      "hog8_gate_replica", ObservatoryLevel::Off,
      ObservatoryLevel::Full, true);
  // Null control under the same contention: identical
  // Off/Off arms. A median across 1.01 here cannot be
  // observatory overhead by construction.
  const Config29 hog_null = run_config29(
      "hog8_null_off_off", ObservatoryLevel::Off,
      ObservatoryLevel::Off, true);
  stop.store(true, std::memory_order_relaxed);
  for (auto& t : hogs) t.join();
  for (const auto& r : hog.reps) REQUIRE(r.hash_a == r.hash_b);
  for (const auto& r : hog_null.reps)
    REQUIRE(r.hash_a == r.hash_b);
  std::printf("O3B29 hog_null median_ratio=%.5f bound=1.01 "
              "diagnostic_only=1\n",
              hog_null.median_ratio);
  std::printf("O3B29 hog median_ratio=%.5f bound=1.01 "
              "diagnostic_only=1\n",
              hog.median_ratio);
}

TEST_CASE("b29 seven-carrier rejection-legal pause-equivalence lifecycle",
          "[framework][b29]") {
  rejection_then_legal29(
      [] {
        return Platformer2dSession::create(platformer2d_default_level())
            .value();
      },
      [](Platformer2dSession& s) {
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(1.0, f == 10).ok());
      });
  rejection_then_legal29(
      [] { return ArpgSession::create(arpg_default_level()).value(); },
      [](ArpgSession& s) {
        for (int f = 0; f < 60; ++f)
          REQUIRE(s.frame(0.0, 1.0, f % 20 == 0).ok());
      });
  rejection_then_legal29(
      [] { return Full3dSession::create(full3d_default_level()).value(); },
      [](Full3dSession& s) {
        Full3dInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal29(
      [] { return FpsTpsSession::create(fpstps_default_level()).value(); },
      [](FpsTpsSession& s) {
        FpsTpsInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal29(
      [] { return RtsTdSession::create(rtstd_default_td_level()).value(); },
      [](RtsTdSession& s) {
        for (int f = 0; f < 120; ++f) REQUIRE(s.frame().ok());
      });
  rejection_then_legal29(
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
    q.id = "b29_quest";
    q.title = "B29";
    q.giver_npc = "innkeeper";
    q.objective_target = 3;
    q.reward_gold = 10;
    REQUIRE(world.define_quest(q).ok());
    REQUIRE(world.accept_quest("b29_quest").ok());
    REQUIRE(world.advance_quest("b29_quest", 1).ok());
    const std::string save = world.serialize();
    REQUIRE(!world.deserialize(save + " garbage").ok());
    REQUIRE(world.serialize() == save);
    REQUIRE(world.advance_quest("b29_quest", 1).ok());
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
    std::printf("PAUSE29 rts equivalence hash_match=1\n");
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
    std::printf("PAUSE29 fps equivalence hash_match=1\n");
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
    std::printf("LIFE29 stale_doublefree_gate=1 accounting_unchanged=1\n");
  }
}
