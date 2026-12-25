// WF-M7 batch26: P0 RTS idle benchmark (5000/10000,
// >=3 runs each, per-run loadavg recorded, separated
// from B25 contention data, never mixed), P1
// 100.866ms single-frame spike analysis (B25 raw data
// preserved and re-analysed; per-frame wall/profile/
// queue/expansions instrumentation for association),
// P1 seven-carrier shared regression sustained gate.
// Boundary: VM measurements, not promises; RTS
// scalability OPEN; GPU NOT VERIFIED, weight debt
// OPEN, DELIVERED 0/4 unchanged.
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

double percentile26(std::vector<double> v, double q) {
  std::sort(v.begin(), v.end());
  const std::size_t i = static_cast<std::size_t>(
      q * static_cast<double>(v.size() - 1));
  return v[i];
}

std::array<double, 3> loadavg26() {
  std::ifstream in("/proc/loadavg");
  std::array<double, 3> v{-1, -1, -1};
  in >> v[0] >> v[1] >> v[2];
  return v;
}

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
  play(s);
  REQUIRE(s.load_save(save).ok());
  REQUIRE(s.state_hash() == hash);
}

}  // namespace


TEST_CASE("b26 rts idle benchmark 5000 10000 spike instrumentation",
          "[framework][b26]") {
  // Same config as B25 (5000x4 waves / 10000x2 waves),
  // 3 runs per scale back-to-back. Condition is the
  // measured loadavg (baseline = both ends < 2.0, the
  // B25 criterion; otherwise contention), recorded per
  // run and never averaged across conditions or with
  // B25 contention data. Per-frame wall time is paired
  // with the session frame profile, pending queue and
  // expansions delta so any spike can be associated
  // with path work vs external scheduling.
  struct Scale { int units; int waves; int runs; };
  const Scale scales[] = {{5000, 4, 3}, {10000, 2, 3}};
  const double goals[][2] = {{88.5, 48.5}, {20.5, 20.5},
                             {88.5, 80.5}, {30.5, 70.5}};
  for (const auto scale : scales) {
    for (int run = 0; run < scale.runs; ++run) {
      const auto load_before = loadavg26();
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
      // Top-frame (spike) instrumentation.
      double top_wall = 0, top_profile_total = 0, top_path = 0;
      double top_units_ms = 0;
      int top_wave = -1, top_frame = -1;
      std::int64_t top_pending_before = 0, top_pending_after = 0;
      std::uint64_t top_expansions_delta = 0, top_served_delta = 0;
      std::size_t top_cache_before = 0, top_cache_after = 0;
      int frames_over_50ms = 0;
      for (int wave = 0; wave < scale.waves; ++wave) {
        REQUIRE(s.select_box(0.0, 0.0, 96.0, 96.0).value() > 0);
        REQUIRE(s.issue_order(RtsTdOrderKind::AttackMove,
                              goals[wave % 4][0], goals[wave % 4][1])
                    .ok());
        REQUIRE(s.set_dynamic_obstacle(48, 48, wave % 2 == 0).ok());
        int frames = 0;
        for (int f = 0; f < 8000; ++f) {
          const auto pre = s.path_stats();
          const auto t0 = std::chrono::steady_clock::now();
          REQUIRE(s.frame().ok());
          const auto t1 = std::chrono::steady_clock::now();
          const double wall =
              std::chrono::duration<double, std::milli>(t1 - t0).count();
          frame_ms.push_back(wall);
          if (wall > 50.0) ++frames_over_50ms;
          const auto post = s.path_stats();
          if (wall > top_wall) {
            const auto& prof = s.last_frame_profile();
            top_wall = wall;
            top_profile_total = prof.total_ms;
            top_path = prof.path_ms;
            top_units_ms = prof.units_ms;
            top_wave = wave;
            top_frame = f;
            top_pending_before = pre.pending;
            top_pending_after = post.pending;
            top_expansions_delta =
                post.expansions_total - pre.expansions_total;
            top_served_delta =
                post.requests_served - pre.requests_served;
            top_cache_before = pre.cache_entries;
            top_cache_after = post.cache_entries;
          }
          ++frames;
          const std::int64_t pending = post.pending;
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
      const auto load_after = loadavg26();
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
          "BENCH26 units=%d run=%d waves=%d frames=%zu "
          "loadavg_before=%.2f/%.2f/%.2f "
          "loadavg_after=%.2f/%.2f/%.2f condition=%s "
          "mean_ms=%.3f p50_ms=%.3f p95_ms=%.3f p99_ms=%.3f "
          "max_ms=%.3f drain_p50=%.0f drain_p95=%.0f drain_p99=%.0f "
          "max_pending=%lld recovery_frames=%d enqueued=%llu "
          "served=%llu cancelled=%llu stale=%llu hit_rate=%.3f "
          "cache_entries=%zu bytes=%llu frames_over_50ms=%d\n",
          scale.units, run, scale.waves, frame_ms.size(),
          load_before[0], load_before[1], load_before[2],
          load_after[0], load_after[1], load_after[2],
          (load_before[0] < 2.0 && load_after[0] < 2.0) ? "baseline"
                                                        : "contention",
          mean, percentile26(frame_ms, 0.50),
          percentile26(frame_ms, 0.95), percentile26(frame_ms, 0.99),
          *std::max_element(frame_ms.begin(), frame_ms.end()),
          percentile26(drain_frames, 0.50),
          percentile26(drain_frames, 0.95),
          percentile26(drain_frames, 0.99),
          static_cast<long long>(max_pending), recovery_frames,
          static_cast<unsigned long long>(stats.requests_enqueued),
          static_cast<unsigned long long>(stats.requests_served),
          static_cast<unsigned long long>(stats.cancelled),
          static_cast<unsigned long long>(stats.stale_discarded),
          hit_rate, stats.cache_entries,
          static_cast<unsigned long long>(s.state_bytes_estimate()),
          frames_over_50ms);
      std::printf(
          "SPIKE26 units=%d run=%d top_wave=%d top_frame=%d "
          "top_wall_ms=%.3f profile_total_ms=%.3f path_ms=%.3f "
          "units_ms=%.3f wall_minus_profile_ms=%.3f "
          "pending_before=%lld pending_after=%lld "
          "expansions_delta=%llu served_delta=%llu "
          "cache_before=%zu cache_after=%zu\n",
          scale.units, run, top_wave, top_frame, top_wall,
          top_profile_total, top_path, top_units_ms,
          top_wall - top_profile_total,
          static_cast<long long>(top_pending_before),
          static_cast<long long>(top_pending_after),
          static_cast<unsigned long long>(top_expansions_delta),
          static_cast<unsigned long long>(top_served_delta),
          top_cache_before, top_cache_after);
      REQUIRE(s.alive_count(true) > 0);
    }
  }
}

TEST_CASE("b26 spike25 reanalysis preserved raw data",
          "[framework][b26]") {
  // B25 preserved BENCH25 lines (docs/evidence/
  // m7_batch25/b25_tests.txt), 5000 units contention:
  // run0 mean 12.163 p50 13.034 p95 17.596 p99 18.270
  // max 19.003; run1 mean 13.174 p50 13.142 p95 17.647
  // p99 18.873 max 100.866; both frames=137, drain
  // 21/32/32, max_pending 2487, recovery 22,
  // enqueued=served=12500, hit_rate 0.391,
  // cache 3070, bytes 2131864, loadavg 2.62 both ends
  // of run1. Recompute the spike contribution; the
  // original sample is retained, never deleted.
  const double frames = 137.0;
  const double spike = 100.866, p99 = 18.873;
  const double excess = spike - p99;
  const double mean_contrib = excess / frames;
  const double mean_run0 = 12.163, mean_run1 = 13.174;
  std::printf(
      "SPIKE25_REANALYSIS excess_over_p99_ms=%.3f "
      "mean_contribution_ms=%.3f mean_diff_run1_run0_ms=%.3f "
      "share_of_mean_diff=%.3f p50_diff_ms=%.3f "
      "p95_diff_ms=%.3f p99_diff_ms=%.3f\n",
      excess, mean_contrib, mean_run1 - mean_run0,
      mean_contrib / (mean_run1 - mean_run0), 13.142 - 13.034,
      17.647 - 17.596, 18.873 - 18.270);
  REQUIRE(excess > 80.0);
  REQUIRE(mean_contrib > 0.5);
  REQUIRE(mean_contrib < mean_run1 - mean_run0);
  // Scheduling accounting was identical across runs
  // (drain/queue/recovery/enqueued/served/hit/cache/
  // bytes), so the spike is not a queue/algorithmic
  // divergence; B25 kept no per-frame profile, so the
  // scheduling-vs-allocation cause is not proven by
  // B25 data alone (B26 instrumentation above).
}

TEST_CASE("b26 seven-carrier rejection-legal pause-equivalence lifecycle",
          "[framework][b26]") {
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
    q.id = "b26_quest";
    q.title = "B26";
    q.giver_npc = "innkeeper";
    q.objective_target = 3;
    q.reward_gold = 10;
    REQUIRE(world.define_quest(q).ok());
    REQUIRE(world.accept_quest("b26_quest").ok());
    REQUIRE(world.advance_quest("b26_quest", 1).ok());
    const std::string save = world.serialize();
    REQUIRE(!world.deserialize(save + " garbage").ok());
    REQUIRE(world.serialize() == save);
    REQUIRE(world.advance_quest("b26_quest", 1).ok());  // legal op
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
    std::printf("PAUSE26 rts equivalence hash_match=1\n");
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
    std::printf("PAUSE26 fps equivalence hash_match=1\n");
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
    std::printf("LIFE26 stale_doublefree_gate=1 accounting_unchanged=1\n");
  }
}

