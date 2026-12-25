// WF-M7 batch23: P0 snapshot_copy stability remediation
// evidence (distribution over 200 snapshots of a full
// ring + wrapped anomaly ring, 5 ms bound unchanged),
// P1 seven-carrier shared regression continuation
// (repeated save/load cycles with interleaved corrupt
// rejection), P1 GPU skeletal software-execution
// boundary completion (weight tolerance edges, joint
// index edges, dispatch group/offset edges, compare
// criteria edges). Boundary: software scope only;
// real-GPU execution/performance NOT VERIFIED,
// gpu_verified=false, weight debt OPEN.
#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <array>
#include <limits>
#include <numeric>
#include <string>
#include <vector>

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
namespace {

double percentile23(std::vector<double> v, double q) {
  std::sort(v.begin(), v.end());
  const std::size_t i = static_cast<std::size_t>(
      q * static_cast<double>(v.size() - 1));
  return v[i];
}

// Repeated cycles: play -> save -> fresh load (hash) ->
// corrupt load rejected (hash intact) -> valid load
// again (hash). Three cycles per carrier.
template <typename Session, typename Make, typename Play>
void cycle_contract(Make make, Play play) {
  auto s = make();
  for (int cycle = 0; cycle < 3; ++cycle) {
    play(s);
    const std::string save = s.serialize_save();
    const auto hash = s.state_hash();
    auto restored = make();
    REQUIRE(restored.load_save(save).ok());
    REQUIRE(restored.state_hash() == hash);
    std::string corrupt = save;
    const std::size_t body = corrupt.find('\n');
    REQUIRE(body != std::string::npos);
    for (std::size_t i = body + 1; i < corrupt.size(); ++i) {
      if (corrupt[i] >= '0' && corrupt[i] <= '9') {
        corrupt[i] = corrupt[i] == '9' ? '8' : '9';
        break;
      }
    }
    REQUIRE(!restored.load_save(corrupt).ok());
    REQUIRE(restored.state_hash() == hash);
    REQUIRE(restored.load_save(save).ok());
    REQUIRE(restored.state_hash() == hash);
    // Trailing garbage still rejected every cycle.
    REQUIRE(!restored.load_save(save + "garbage").ok());
    REQUIRE(restored.state_hash() == hash);
  }
}

}  // namespace

TEST_CASE("b23 snapshot copy distribution wraparound order",
          "[framework][b23]") {
  wf::physics::PhysicsObservatory obs(
      wf::physics::ObservatoryLevel::Full);
  // 700 steps: ring (600) wraps once, oldest retained
  // step is 100. 300 anomalies: event ring (256) wraps.
  for (std::uint64_t i = 0; i < 700; ++i) {
    wf::physics::PhysicsStepRecord rec;
    rec.step_index = i;
    rec.stage_ms[0] = 0.1 + 0.001 * static_cast<double>(i % 50);
    obs.record_step(rec);
  }
  for (std::uint64_t i = 0; i < 300; ++i) {
    obs.record_anomaly(wf::physics::AnomalyKind::VelocityClamp, i,
                       wf::physics::BodyId{1},
                       wf::world::ChunkCoord{0, 0}, 0, 1);
  }
  obs.record_region_demand(wf::world::ChunkCoord{1, 2}, 10);
  obs.record_region_demand(wf::world::ChunkCoord{3, 4}, 11);

  std::vector<double> copy_ms;
  for (int i = 0; i < 200; ++i) {
    auto snap = obs.snapshot({}, {}, {}, {});
    REQUIRE(snap.ok());
    const auto& v = snap.value();
    REQUIRE(v.window_steps == wf::physics::kObservatoryRingCapacity);
    REQUIRE(v.window_first_step == 100);
    REQUIRE(v.window_last_step == 699);
    REQUIRE(v.window_records.front().step_index == 100);
    REQUIRE(v.window_records.back().step_index == 699);
    for (std::size_t k = 1; k < v.window_records.size(); ++k)
      REQUIRE(v.window_records[k].step_index ==
              v.window_records[k - 1].step_index + 1);
    REQUIRE(v.anomaly_events.size() ==
            wf::physics::kAnomalyEventRingCapacity);
    REQUIRE(v.anomaly_events.front().step_index == 44);
    REQUIRE(v.anomaly_events.back().step_index == 299);
    REQUIRE(v.region_waits.size() == 2);
    copy_ms.push_back(v.snapshot_copy_ms);
  }
  const double mean =
      std::accumulate(copy_ms.begin(), copy_ms.end(), 0.0) /
      static_cast<double>(copy_ms.size());
  const double p95 = percentile23(copy_ms, 0.95);
  const double p99 = percentile23(copy_ms, 0.99);
  const double max = *std::max_element(copy_ms.begin(), copy_ms.end());
  std::printf(
      "SNAP23 n=200 mean=%.5f p95=%.5f p99=%.5f max=%.5f "
      "bound=5.0\n",
      mean, p95, p99, max);
  // Same 5 ms bound as the p3 gate; not relaxed.
#if defined(__SANITIZE_ADDRESS__)
  REQUIRE(max < 250.0);
#else
  REQUIRE(max < 5.0);
#endif
}

TEST_CASE("b23 seven-carrier repeated save load cycles",
          "[framework][b23]") {
  cycle_contract<Platformer2dSession>(
      [] {
        return Platformer2dSession::create(platformer2d_default_level())
            .value();
      },
      [](Platformer2dSession& s) {
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(1.0, f == 10).ok());
      });
  cycle_contract<ArpgSession>(
      [] { return ArpgSession::create(arpg_default_level()).value(); },
      [](ArpgSession& s) {
        for (int f = 0; f < 60; ++f)
          REQUIRE(s.frame(0.0, 1.0, f % 20 == 0).ok());
      });
  cycle_contract<Full3dSession>(
      [] { return Full3dSession::create(full3d_default_level()).value(); },
      [](Full3dSession& s) {
        Full3dInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  cycle_contract<FpsTpsSession>(
      [] { return FpsTpsSession::create(fpstps_default_level()).value(); },
      [](FpsTpsSession& s) {
        FpsTpsInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  cycle_contract<RtsTdSession>(
      [] { return RtsTdSession::create(rtstd_default_td_level()).value(); },
      [](RtsTdSession& s) {
        for (int f = 0; f < 120; ++f) REQUIRE(s.frame().ok());
      });
  cycle_contract<GalVnSession>(
      [] { return GalVnSession::create(galvn_default_story()).value(); },
      [](GalVnSession& s) {
        for (int f = 0; f < 3; ++f) {
          if (s.node().kind == GalVnNodeKind::Choice)
            REQUIRE(s.choose(0).ok());
          else
            REQUIRE(s.advance().ok());
        }
      });
  // Seventh carrier: rpg repeated serialize/deserialize.
  {
    RpgWorld world;
    REQUIRE(world.create_player().ok());
    QuestDef q;
    q.id = "b23_quest";
    q.title = "B23";
    q.giver_npc = "innkeeper";
    q.objective_target = 3;
    q.reward_gold = 10;
    REQUIRE(world.define_quest(q).ok());
    REQUIRE(world.accept_quest("b23_quest").ok());
    for (int cycle = 0; cycle < 3; ++cycle) {
      REQUIRE(world.advance_quest("b23_quest", 1).ok());
      const std::string save = world.serialize();
      RpgWorld restored;
      REQUIRE(restored.define_quest(q).ok());
      REQUIRE(restored.deserialize(save).ok());
      REQUIRE(restored.serialize() == save);
      REQUIRE(!restored.deserialize(save + "x").ok());
      REQUIRE(restored.serialize() == save);
    }
  }
}

TEST_CASE("b23 gpu anomaly dispatch compare boundaries",
          "[framework][b23]") {
  // Weight tolerance edges: |sum-1| <= 1e-6 prepared.
  {
    SkinMesh mesh;
    auto add = [&](std::array<std::int32_t, 4> j,
                   std::array<float, 4> w) {
      SkinVertex v;
      v.position = {1, 0, 0};
      v.normal = {0, 1, 0};
      v.joints = j;
      v.weights = w;
      mesh.vertices.push_back(v);
    };
    add({0, -1, -1, -1}, {1.0000005f, 0, 0, 0});  // in tol
    add({0, -1, -1, -1}, {0.9999995f, 0, 0, 0});  // in tol
    add({0, -1, -1, -1}, {1.000002f, 0, 0, 0});   // out
    add({0, -1, -1, -1}, {0.999998f, 0, 0, 0});   // out
    add({2, -1, -1, -1}, {1, 0, 0, 0});  // last joint ok
    add({3, -1, -1, -1}, {1, 0, 0, 0});  // == count out
    const auto r = classify_skin_weights(mesh, 3);
    REQUIRE(r.prepared == 3);
    REQUIRE(r.needs_normalize == 2);
    REQUIRE(r.joint_out_of_range == 1);
    REQUIRE(!r.gpu_verified);
  }
  // Dispatch edges: exact group bound, offset alignment.
  {
    const std::size_t max_verts =
        static_cast<std::size_t>(kSkinningMaxGroupsX) *
        kSkinningWorkgroupSize;
    const auto exact = plan_skinning_dispatch(max_verts, 128, 0);
    REQUIRE(exact.ok());
    REQUIRE(exact.value().groups_x == kSkinningMaxGroupsX);
    REQUIRE(!plan_skinning_dispatch(max_verts + 1, 128, 0).ok());
    REQUIRE(plan_skinning_dispatch(64, 1, 256).ok());
    REQUIRE(!plan_skinning_dispatch(64, 1, 255).ok());
    REQUIRE(!plan_skinning_dispatch(64, 1, 257).ok());
    REQUIRE(plan_skinning_dispatch(64, 128, 512)
                .value()
                .push.bone_offset_mat4 == 8);
  }
  // Compare criteria edges: tolerance 1e-4 * radius.
  {
    std::vector<SkinnedVertex> ref(2), cand(2);
    ref[0].position = {1, 0, 0};
    ref[0].normal = {0, 1, 0};
    ref[1] = ref[0];
    cand = ref;
    SkinCompareReport rep;
    REQUIRE(compare_skinned_vertices(ref, cand, 2.0, &rep).ok());
    REQUIRE(rep.within_criteria);
    REQUIRE(rep.max_position_error == 0.0);
    cand[0].position.x += 0.00019f;  // tol = 2e-4
    REQUIRE(compare_skinned_vertices(ref, cand, 2.0, &rep).ok());
    REQUIRE(rep.within_criteria);
    cand[0].position.x += 0.0001f;  // now beyond tol
    REQUIRE(compare_skinned_vertices(ref, cand, 2.0, &rep).ok());
    REQUIRE(!rep.within_criteria);
    cand = ref;
    cand[1].normal = {0, -1, 0};  // 180 degrees
    REQUIRE(compare_skinned_vertices(ref, cand, 2.0, &rep).ok());
    REQUIRE(!rep.within_criteria);
    REQUIRE(rep.max_normal_angle_deg > 179.0);
    // Named rejections, out untouched.
    SkinCompareReport sentinel;
    sentinel.max_position_error = -7.0;
    REQUIRE(!compare_skinned_vertices(ref, {cand[0]}, 2.0, &sentinel)
                 .ok());
    REQUIRE(sentinel.max_position_error == -7.0);
    REQUIRE(!compare_skinned_vertices(ref, cand, 0.0, &rep).ok());
    REQUIRE(!compare_skinned_vertices(
                 ref, cand,
                 std::numeric_limits<double>::quiet_NaN(), &rep)
                 .ok());
    REQUIRE(!compare_skinned_vertices(ref, cand, 2.0, nullptr).ok());
  }
}
