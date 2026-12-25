// WF-M7 batch30: P0 O3 estimator robustness, p3 v2
// alignment experiment (WF-M7-BATCH29-REVIEW-001
// PASS WITH CONDITIONS; O3/snapshot debts OPEN,
// bounds unchanged), P1 seven-carrier shared
// regression sustained gate.
//
// The O3 gate (tests/test_m5_integration.cpp E2E-11)
// is NOT modified and its estimator is NOT switched:
// ratio of per-step P50s (Full/Off), fixed
// Off-then-Full order, 600 paired steps, median of
// 3 repetitions, bound <= 1.01 unchanged. This file
// runs an alignment experiment only: on ONE sample
// batch per repetition (identical 60-box pile, 600
// lockstep steps, AB/BA arm order alternated per
// step as in p3 method v2), BOTH estimators are
// computed in parallel from the identical samples:
//   old  ratio-of-P50s P50(B)/P50(A) (gate estimator)
//   v2   per-step paired-ratio median median(B_i/A_i)
// Configs are paired gate (Off/Full) vs null
// (Off/Off, identical arms) under the same protocol,
// plus a fixed-order gate reference for continuity
// with B29. Conditions are separated by invocation:
// isolated [b30] run = idle set, full-suite run =
// natural set, 8-hog case = contention set
// (diagnostic, no bound asserted). Workload
// consistency asserted by identical final state hash.
// Links after batch29 so hogs cannot disturb earlier
// timing gates.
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

double loadavg1_30() {
  std::ifstream in("/proc/loadavg");
  double v = -1.0;
  in >> v;
  return v;
}

long minor_faults_30() {
#if defined(__linux__)
  rusage ru{};
  if (getrusage(RUSAGE_THREAD, &ru) == 0) return ru.ru_minflt;
#endif
  return -1;
}

double median30(std::vector<double> v) {
  std::sort(v.begin(), v.end());
  return v[v.size() / 2];
}
double mean30(const std::vector<double>& v) {
  return std::accumulate(v.begin(), v.end(), 0.0) /
         static_cast<double>(v.size());
}

// Exact E2E-11 workload replica: same config, same
// 60-box pile, same salts (test_m5_integration.cpp).
struct Sim30 {
  std::unique_ptr<PhysicsWorld> world;
  std::uint64_t next_counter = 1;
  explicit Sim30(ObservatoryLevel level) {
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

ShapeDesc box30(float hx, float hy, float hz) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Box;
  desc.half_extents = wf::Vec3{hx, hy, hz};
  return desc;
}

std::vector<BodyId> build_pile30(Sim30& sim, int boxes) {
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
  const ShapeHandle box = sim.shape(box30(0.5f, 0.5f, 0.5f));
  const ShapeHandle wall = sim.shape(box30(0.25f, 2.0f, 6.0f));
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

std::uint64_t state_hash30(Sim30& sim, std::vector<BodyId> ids) {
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

struct Paired30 {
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
Paired30 paired30(ObservatoryLevel level_a,
                  ObservatoryLevel level_b, bool a_first,
                  bool alternate = true) {
  Sim30 a(level_a);
  Sim30 b(level_b);
  const auto ids_a = build_pile30(a, 60);
  const auto ids_b = build_pile30(b, 60);
  std::vector<double> a_times, b_times;
  const long minor0 = minor_faults_30();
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
  Paired30 out;
  out.p50_a = median30(a_times);
  out.p50_b = median30(b_times);
  out.mean_a = mean30(a_times);
  out.mean_b = mean30(b_times);
  out.ratio_p50 = out.p50_b / out.p50_a;
  std::vector<double> paired;
  for (std::size_t i = 0; i < a_times.size(); ++i)
    paired.push_back(b_times[i] / a_times[i]);
  out.ratio_paired = median30(paired);
  out.hash_a = state_hash30(a, ids_a);
  out.hash_b = state_hash30(b, ids_b);
  out.minor_delta = minor_faults_30() - minor0;
  return out;
}

struct Config30 {
  double median_ratio = 0;        // old estimator median-of-3
  double median_ratio_v2 = 0;     // v2 estimator median-of-3
  std::vector<Paired30> reps;
};

// Median of 3 repetitions, exactly the gate rule.
Config30 run_config30(const char* name, ObservatoryLevel la,
                      ObservatoryLevel lb, bool a_first,
                      bool alternate = true) {
  Config30 cfg;
  std::vector<double> ratios;
  std::vector<double> ratios_v2;
  for (int rep = 0; rep < 3; ++rep) {
    Paired30 r = paired30(la, lb, a_first, alternate);
    ratios.push_back(r.ratio_p50);
    ratios_v2.push_back(r.ratio_paired);
    std::printf(
        "O3B30 %s rep=%d ratio_p50=%.5f ratio_paired=%.5f "
        "p50_a_ms=%.4f p50_b_ms=%.4f mean_a_ms=%.4f "
        "mean_b_ms=%.4f minor_delta=%ld hash_eq=%d "
        "loadavg1=%.2f\n",
        name, rep, r.ratio_p50, r.ratio_paired, r.p50_a,
        r.p50_b, r.mean_a, r.mean_b, r.minor_delta,
        r.hash_a == r.hash_b ? 1 : 0, loadavg1_30());
    cfg.reps.push_back(r);
  }
  cfg.median_ratio = median30(ratios);
  cfg.median_ratio_v2 = median30(ratios_v2);
  std::printf(
      "O3B30 %s median_old=%.5f median_v2=%.5f "
      "estimator_delta=%.5f bound=1.01\n",
      name, cfg.median_ratio, cfg.median_ratio_v2,
      cfg.median_ratio - cfg.median_ratio_v2);
  return cfg;
}

template <typename Make, typename Play>
void rejection_then_legal30(Make make, Play play) {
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

TEST_CASE("b30 o3 estimator alignment old vs p3v2 same samples",
          "[framework][b30]") {
  std::printf("O3B30 start loadavg1=%.2f\n", loadavg1_30());
  // Paired configs, identical protocol (AB/BA per-step
  // alternation), both estimators on identical samples.
  const Config30 gate = run_config30(
      "alt_gate_off_full", ObservatoryLevel::Off,
      ObservatoryLevel::Full, true);
  for (const auto& r : gate.reps)
    REQUIRE(r.hash_a == r.hash_b);  // workload identical
  REQUIRE(gate.median_ratio <= 1.01);      // old estimator
  REQUIRE(gate.median_ratio_v2 <= 1.01);   // v2 candidate
  const Config30 null_off = run_config30(
      "alt_null_off_off", ObservatoryLevel::Off,
      ObservatoryLevel::Off, true);
  for (const auto& r : null_off.reps)
    REQUIRE(r.hash_a == r.hash_b);
  REQUIRE(null_off.median_ratio <= 1.01);
  REQUIRE(null_off.median_ratio_v2 <= 1.01);
  // Fixed-order gate reference (exact E2E-11 shape) for
  // continuity with B29; both estimators still printed.
  const Config30 fixed = run_config30(
      "fixed_gate_off_full", ObservatoryLevel::Off,
      ObservatoryLevel::Full, true, false);
  for (const auto& r : fixed.reps)
    REQUIRE(r.hash_a == r.hash_b);
  REQUIRE(fixed.median_ratio <= 1.01);
  std::printf(
      "O3B30 summary gate_old=%.5f gate_v2=%.5f "
      "null_old=%.5f null_v2=%.5f fixed_old=%.5f "
      "fixed_v2=%.5f bound=1.01 gate_estimator_switched=0\n",
      gate.median_ratio, gate.median_ratio_v2,
      null_off.median_ratio, null_off.median_ratio_v2,
      fixed.median_ratio, fixed.median_ratio_v2);
}

TEST_CASE("b30 o3 estimator alignment under contention diagnostic",
          "[framework][b30]") {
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
  // Diagnostic only (no bound asserted for either
  // estimator): under identical contention, does the
  // v2 paired median stay inside 1.01 where the old
  // ratio-of-P50s crossed it in B29 (gate 1.01136,
  // identical-arm null 1.01633)?
  const Config30 hog = run_config30(
      "hog8_alt_gate_off_full", ObservatoryLevel::Off,
      ObservatoryLevel::Full, true);
  const Config30 hog_null = run_config30(
      "hog8_alt_null_off_off", ObservatoryLevel::Off,
      ObservatoryLevel::Off, true);
  stop.store(true, std::memory_order_relaxed);
  for (auto& t : hogs) t.join();
  for (const auto& r : hog.reps) REQUIRE(r.hash_a == r.hash_b);
  for (const auto& r : hog_null.reps)
    REQUIRE(r.hash_a == r.hash_b);
  std::printf(
      "O3B30 hog summary gate_old=%.5f gate_v2=%.5f "
      "null_old=%.5f null_v2=%.5f bound=1.01 "
      "diagnostic_only=1 gate_estimator_switched=0\n",
      hog.median_ratio, hog.median_ratio_v2,
      hog_null.median_ratio, hog_null.median_ratio_v2);
}

TEST_CASE("b30 seven-carrier rejection-legal pause-equivalence lifecycle",
          "[framework][b30]") {
  rejection_then_legal30(
      [] {
        return Platformer2dSession::create(platformer2d_default_level())
            .value();
      },
      [](Platformer2dSession& s) {
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(1.0, f == 10).ok());
      });
  rejection_then_legal30(
      [] { return ArpgSession::create(arpg_default_level()).value(); },
      [](ArpgSession& s) {
        for (int f = 0; f < 60; ++f)
          REQUIRE(s.frame(0.0, 1.0, f % 20 == 0).ok());
      });
  rejection_then_legal30(
      [] { return Full3dSession::create(full3d_default_level()).value(); },
      [](Full3dSession& s) {
        Full3dInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal30(
      [] { return FpsTpsSession::create(fpstps_default_level()).value(); },
      [](FpsTpsSession& s) {
        FpsTpsInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal30(
      [] { return RtsTdSession::create(rtstd_default_td_level()).value(); },
      [](RtsTdSession& s) {
        for (int f = 0; f < 120; ++f) REQUIRE(s.frame().ok());
      });
  rejection_then_legal30(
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
    q.id = "b30_quest";
    q.title = "B30";
    q.giver_npc = "innkeeper";
    q.objective_target = 3;
    q.reward_gold = 10;
    REQUIRE(world.define_quest(q).ok());
    REQUIRE(world.accept_quest("b30_quest").ok());
    REQUIRE(world.advance_quest("b30_quest", 1).ok());
    const std::string save = world.serialize();
    REQUIRE(!world.deserialize(save + " garbage").ok());
    REQUIRE(world.serialize() == save);
    REQUIRE(world.advance_quest("b30_quest", 1).ok());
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
    std::printf("PAUSE30 rts equivalence hash_match=1\n");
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
    std::printf("PAUSE30 fps equivalence hash_match=1\n");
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
    std::printf("LIFE30 stale_doublefree_gate=1 accounting_unchanged=1\n");
  }
}
