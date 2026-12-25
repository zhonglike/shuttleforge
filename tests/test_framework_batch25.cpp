// WF-M7 batch25: P0 seven-carrier shared-base
// regression (rejection then legal operation still
// works, pause resume without catch-up equivalence,
// bone-segment stale/double-free sustained gate),
// P1 RTS same-condition benchmark (baseline/contention
// load recorded and separated, 5000/10000 repeated
// runs, latency/queue/drain/recovery/starvation),
// P1 GPU weight matrix per-item traceability (input /
// expected / actual / normalize outcome per vertex).
// Boundary: software scope only; real-GPU execution/
// performance NOT VERIFIED, gpu_verified=false,
// weight debt OPEN, RTS scalability OPEN. VM
// measurements, not promises; load conditions are
// recorded, never mixed into one average.
#include "catch_amalgamated.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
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

using namespace wf::framework;
namespace {

double percentile25(std::vector<double> v, double q) {
  std::sort(v.begin(), v.end());
  const std::size_t i = static_cast<std::size_t>(
      q * static_cast<double>(v.size() - 1));
  return v[i];
}

double loadavg1_25() {
  std::ifstream in("/proc/loadavg");
  double v = -1.0;
  in >> v;
  return v;
}

// Rejection leaves hash unchanged AND the session
// still accepts legal operations afterwards; a valid
// save then restores the exact hash.
template <typename Make, typename Play>
void rejection_then_legal(Make make, Play play) {
  auto s = make();
  play(s);
  const std::string save = s.serialize_save();
  const auto hash = s.state_hash();
  REQUIRE(!s.load_save(save + " garbage").ok());
  REQUIRE(s.state_hash() == hash);
  REQUIRE(!s.load_save(save.substr(0, save.size() / 3)).ok());
  REQUIRE(s.state_hash() == hash);
  play(s);  // legal operation still works after rejection
  REQUIRE(s.load_save(save).ok());
  REQUIRE(s.state_hash() == hash);
}

SkinVertex vert25(std::array<std::int32_t, 4> j,
                  std::array<float, 4> w) {
  SkinVertex v;
  v.position = {1, 0, 0};
  v.normal = {0, 1, 0};
  v.joints = j;
  v.weights = w;
  return v;
}

const char* category_name(const SkinWeightAnomalyReport& r) {
  if (r.prepared) return "prepared";
  if (r.needs_normalize) return "needs_normalize";
  if (r.zero_sum) return "zero_sum";
  if (r.negative) return "negative";
  if (r.non_finite) return "non_finite";
  if (r.positive_without_joint) return "positive_without_joint";
  if (r.joint_out_of_range) return "joint_out_of_range";
  return "none";
}

}  // namespace

TEST_CASE("b25 seven-carrier rejection-legal pause-equivalence lifecycle",
          "[framework][b25]") {
  rejection_then_legal(
      [] {
        return Platformer2dSession::create(platformer2d_default_level())
            .value();
      },
      [](Platformer2dSession& s) {
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(1.0, f == 10).ok());
      });
  rejection_then_legal(
      [] { return ArpgSession::create(arpg_default_level()).value(); },
      [](ArpgSession& s) {
        for (int f = 0; f < 60; ++f)
          REQUIRE(s.frame(0.0, 1.0, f % 20 == 0).ok());
      });
  rejection_then_legal(
      [] { return Full3dSession::create(full3d_default_level()).value(); },
      [](Full3dSession& s) {
        Full3dInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal(
      [] { return FpsTpsSession::create(fpstps_default_level()).value(); },
      [](FpsTpsSession& s) {
        FpsTpsInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  rejection_then_legal(
      [] { return RtsTdSession::create(rtstd_default_td_level()).value(); },
      [](RtsTdSession& s) {
        for (int f = 0; f < 120; ++f) REQUIRE(s.frame().ok());
      });
  rejection_then_legal(
      [] { return GalVnSession::create(galvn_default_story()).value(); },
      [](GalVnSession& s) {
        for (int f = 0; f < 3; ++f) {
          if (s.node().kind == GalVnNodeKind::Choice)
            REQUIRE(s.choose(0).ok());
          else
            REQUIRE(s.advance().ok());
        }
      });
  // Seventh carrier: rpg rejection then legal quest op.
  {
    RpgWorld world;
    REQUIRE(world.create_player().ok());
    QuestDef q;
    q.id = "b25_quest";
    q.title = "B25";
    q.giver_npc = "innkeeper";
    q.objective_target = 3;
    q.reward_gold = 10;
    REQUIRE(world.define_quest(q).ok());
    REQUIRE(world.accept_quest("b25_quest").ok());
    REQUIRE(world.advance_quest("b25_quest", 1).ok());
    const std::string save = world.serialize();
    REQUIRE(!world.deserialize(save + " garbage").ok());
    REQUIRE(world.serialize() == save);
    REQUIRE(world.advance_quest("b25_quest", 1).ok());  // legal op
    REQUIRE(world.deserialize(save).ok());
    REQUIRE(world.serialize() == save);
  }
  // Pause resume without catch-up: a session paused
  // mid-run for 100 frames ends hash-identical to a
  // never-paused session given the same unpaused
  // frames (no paused logic time is caught up on resume).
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
    std::printf("PAUSE25 rts equivalence hash_match=1\n");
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
    std::printf("PAUSE25 fps equivalence hash_match=1\n");
  }
  // Bone-segment sustained gate: legal release once,
  // double release and stale write rejected with
  // allocator accounting unchanged, reallocation
  // reuses the slot and the old handle cannot operate
  // on the new segment.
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
    REQUIRE(!alloc.release(a.value()).ok());        // double free
    REQUIRE(!alloc.write(a.value(), packed).ok());  // stale write
    REQUIRE(alloc.allocations() == allocs);
    REQUIRE(alloc.releases() == releases);
    REQUIRE(alloc.live_segments() == 0);
    auto b = alloc.allocate(3);
    REQUIRE(b.ok());
    REQUIRE(b.value().offset == a.value().offset);
    REQUIRE(b.value().generation != a.value().generation);
    std::vector<std::uint8_t> other = packed;
    other[0] ^= 0xFF;
    REQUIRE(!alloc.write(a.value(), other).ok());  // old handle, new seg
    REQUIRE(alloc.write(b.value(), packed).ok());
    REQUIRE(alloc.live_segments() == 1);
    REQUIRE(alloc.allocations() == alloc.releases() + 1);
    std::printf("LIFE25 stale_doublefree_gate=1 accounting_unchanged=1\n");
  }
}

TEST_CASE("b25 gpu weight matrix per-item traceability",
          "[framework][b25]") {
  // Every vertex of the frozen 19-vertex matrix is
  // classified individually and printed with input,
  // expected category, actual category and normalize
  // outcome, so each row is traceable (not just the
  // aggregate counts). Software scope only.
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float inf = std::numeric_limits<float>::infinity();
  struct Item {
    SkinVertex v;
    const char* expected;
    bool normalize_ok;
  };
  const Item items[] = {
      {vert25({0, -1, -1, -1}, {1, 0, 0, 0}), "prepared", true},
      {vert25({0, 1, 2, -1}, {0.5f, 0.25f, 0.25f, 0}), "prepared", true},
      {vert25({0, -1, -1, -1}, {1.0000005f, 0, 0, 0}), "prepared", true},
      {vert25({2, -1, -1, -1}, {0.9999995f, 0, 0, 0}), "prepared", true},
      {vert25({0, -1, -1, -1}, {2, 0, 0, 0}), "needs_normalize", true},
      {vert25({0, 1, -1, -1}, {0.25f, 0.25f, 0, 0}),
       "needs_normalize", true},
      {vert25({0, -1, -1, -1}, {1.000002f, 0, 0, 0}),
       "needs_normalize", true},
      {vert25({0, -1, -1, -1}, {0, 0, 0, 0}), "zero_sum", false},
      {vert25({-1, -1, -1, -1}, {0, 0, 0, 0}), "zero_sum", false},
      {vert25({0, 1, -1, -1}, {1.5f, -0.5f, 0, 0}), "negative", false},
      {vert25({0, -1, -1, -1}, {-1, 0, 0, 0}), "negative", false},
      {vert25({0, -1, -1, -1}, {nan, 0, 0, 0}), "non_finite", false},
      {vert25({0, -1, -1, -1}, {inf, 0, 0, 0}), "non_finite", false},
      {vert25({0, 1, -1, -1}, {0.5f, -inf, 0, 0}), "non_finite", false},
      {vert25({-1, -1, -1, -1}, {1, 0, 0, 0}),
       "positive_without_joint", false},
      {vert25({0, -1, -1, -1}, {0.5f, 0.5f, 0, 0}),
       "positive_without_joint", false},
      {vert25({3, -1, -1, -1}, {1, 0, 0, 0}), "joint_out_of_range", true},
      {vert25({99, -1, -1, -1}, {1, 0, 0, 0}), "joint_out_of_range",
       true},
      {vert25({0, 7, -1, -1}, {0.5f, 0.5f, 0, 0}),
       "joint_out_of_range", true},
  };
  SkinMesh whole;
  int idx = 0;
  for (const auto& item : items) {
    whole.vertices.push_back(item.v);
    SkinMesh single;
    single.vertices.push_back(item.v);
    const auto r = classify_skin_weights(single, 3);
    REQUIRE(r.vertices == 1);
    const char* actual = category_name(r);
    SkinMesh out;
    out.vertices.push_back(vert25({0, -1, -1, -1}, {1, 0, 0, 0}));
    WeightNormReport rep;
    const bool ok = normalize_skin_weights(single, &out, &rep).ok();
    std::printf(
        "GPU25 item=%d joints=[%d %d %d %d] weights=[%.9g %.9g %.9g "
        "%.9g] expected=%s actual=%s normalize=%s renormalized=%zu "
        "gpu_verified=%d\n",
        idx, item.v.joints[0], item.v.joints[1], item.v.joints[2],
        item.v.joints[3], static_cast<double>(item.v.weights[0]),
        static_cast<double>(item.v.weights[1]),
        static_cast<double>(item.v.weights[2]),
        static_cast<double>(item.v.weights[3]), item.expected, actual,
        ok ? "ok" : "named_rejection", rep.renormalized,
        r.gpu_verified ? 1 : 0);
    REQUIRE(std::string(actual) == item.expected);
    REQUIRE(ok == item.normalize_ok);
    if (!ok) {  // rejection leaves out untouched
      REQUIRE(out.vertices.size() == 1);
      REQUIRE(out.vertices[0].weights[0] == 1.0f);
    }
    ++idx;
  }
  const auto total = classify_skin_weights(whole, 3);
  REQUIRE(total.vertices == 19);
  REQUIRE(total.prepared + total.needs_normalize + total.zero_sum +
              total.negative + total.non_finite +
              total.positive_without_joint +
              total.joint_out_of_range ==
          total.vertices);
  REQUIRE(!total.gpu_verified);
  std::printf(
      "GPU25 matrix vertices=%zu prepared=%zu needs_normalize=%zu "
      "zero_sum=%zu negative=%zu non_finite=%zu "
      "positive_without_joint=%zu joint_out_of_range=%zu "
      "tol=%.0e gpu_verified=%d\n",
      total.vertices, total.prepared, total.needs_normalize,
      total.zero_sum, total.negative, total.non_finite,
      total.positive_without_joint, total.joint_out_of_range,
      kSkinWeightSumTolerance, total.gpu_verified ? 1 : 0);
}

TEST_CASE("b25 rts same-condition benchmark 5000 10000",
          "[framework][b25]") {
  // Same config repeated back-to-back per scale; the
  // measured load condition (loadavg before/after) is
  // recorded per run and runs are reported separately,
  // never averaged across conditions. VM measurement,
  // not a promise; scalability debt stays OPEN.
  struct Scale { int units; int waves; int runs; };
  const Scale scales[] = {{5000, 4, 2}, {10000, 2, 2}};
  const double goals[][2] = {{88.5, 48.5}, {20.5, 20.5},
                             {88.5, 80.5}, {30.5, 70.5}};
  for (const auto scale : scales) {
    for (int run = 0; run < scale.runs; ++run) {
      const double load_before = loadavg1_25();
      RtsTdLevelDesc d;
      d.grid_w = 96;
      d.grid_h = 96;
      d.base_cell = 48 * 96 + 2;
      d.enemy_base_cell = 48 * 96 + 93;
      d.enemy_base_hp = 1e9;
      d.base_hp = 1e9;
      d.config.time_limit_s = 3600.0;
      const int half = scale.units / 2;
      for (int i = 0; i < half; ++i)
        d.units.push_back({true, 6.0 + (i % 20) * 0.9,
                           std::min(8.0 + (i / 20) * 0.9, 90.0), 0.0});
      for (int i = 0; i < scale.units - half; ++i)
        d.units.push_back({false, 72.0 + (i % 20) * 0.9,
                           std::min(8.0 + (i / 20) * 0.9, 90.0), 0.0});
      auto s = RtsTdSession::create(d).value();
      std::vector<double> frame_ms;
      std::vector<double> drain_frames;
      std::int64_t max_pending = 0;
      for (int wave = 0; wave < scale.waves; ++wave) {
        REQUIRE(s.select_box(0.0, 0.0, 96.0, 96.0).value() > 0);
        REQUIRE(s.issue_order(RtsTdOrderKind::AttackMove,
                              goals[wave % 4][0], goals[wave % 4][1])
                    .ok());
        REQUIRE(s.set_dynamic_obstacle(48, 48, wave % 2 == 0).ok());
        int frames = 0;
        for (int f = 0; f < 8000; ++f) {
          const auto t0 = std::chrono::steady_clock::now();
          REQUIRE(s.frame().ok());
          const auto t1 = std::chrono::steady_clock::now();
          frame_ms.push_back(
              std::chrono::duration<double, std::milli>(t1 - t0).count());
          ++frames;
          const std::int64_t pending = s.path_stats().pending;
          REQUIRE(pending <= scale.units);
          max_pending = std::max(max_pending, pending);
          if (pending == 0 && frames >= 10) break;
        }
        REQUIRE(s.path_stats().pending == 0);  // no starvation
        drain_frames.push_back(frames);
      }
      REQUIRE(s.select_box(0.0, 0.0, 96.0, 96.0).value() > 0);
      REQUIRE(s.issue_order(RtsTdOrderKind::AttackMove, 48.5, 48.5).ok());
      REQUIRE(s.frame().ok());
      int recovery_frames = 1;
      for (int f = 0; f < 8000 && s.path_stats().pending > 0; ++f) {
        REQUIRE(s.frame().ok());
        ++recovery_frames;
      }
      REQUIRE(s.path_stats().pending == 0);
      const auto stats = s.path_stats();
      REQUIRE(stats.requests_enqueued ==
              stats.requests_served + stats.cancelled +
                  stats.stale_discarded);
      REQUIRE(stats.cache_entries <= 8192);
      const double load_after = loadavg1_25();
      const double mean =
          std::accumulate(frame_ms.begin(), frame_ms.end(), 0.0) /
          static_cast<double>(frame_ms.size());
      const double hit_rate =
          stats.cache_hits + stats.cache_misses == 0
              ? 0.0
              : static_cast<double>(stats.cache_hits) /
                    static_cast<double>(stats.cache_hits +
                                        stats.cache_misses);
      std::printf(
          "BENCH25 units=%d run=%d waves=%d frames=%zu "
          "loadavg_before=%.2f loadavg_after=%.2f condition=%s "
          "mean_ms=%.3f p50_ms=%.3f p95_ms=%.3f p99_ms=%.3f "
          "max_ms=%.3f drain_p50=%.0f drain_p95=%.0f drain_p99=%.0f "
          "max_pending=%lld recovery_frames=%d enqueued=%llu "
          "served=%llu cancelled=%llu stale=%llu hit_rate=%.3f "
          "cache_entries=%zu bytes=%llu\n",
          scale.units, run, scale.waves, frame_ms.size(), load_before,
          load_after,
          (load_before < 2.0 && load_after < 2.0) ? "baseline"
                                                  : "contention",
          mean, percentile25(frame_ms, 0.50),
          percentile25(frame_ms, 0.95), percentile25(frame_ms, 0.99),
          *std::max_element(frame_ms.begin(), frame_ms.end()),
          percentile25(drain_frames, 0.50),
          percentile25(drain_frames, 0.95),
          percentile25(drain_frames, 0.99),
          static_cast<long long>(max_pending), recovery_frames,
          static_cast<unsigned long long>(stats.requests_enqueued),
          static_cast<unsigned long long>(stats.requests_served),
          static_cast<unsigned long long>(stats.cancelled),
          static_cast<unsigned long long>(stats.stale_discarded),
          hit_rate, stats.cache_entries,
          static_cast<unsigned long long>(s.state_bytes_estimate()));
      REQUIRE(s.alive_count(true) > 0);
    }
  }
}
