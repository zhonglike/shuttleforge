// WF-M7 batch17: B17-01 four VERIFIED carriers core
// smoke (delivery-package evidence lines), B17-02
// skeletal animation CPU chain (sample/blend/
// transition/skin-switch pose retention/unload-
// restore), B17-03 RTS pathfinding long-run stability
// (queue depth/wait/P95P99/cache hit/bounded overload).
// Measurements on this VM only; GPU performance and
// per-carrier DELIVERED remain NOT VERIFIED / not
// self-judged.
#include "catch_amalgamated.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/framework/animation.h"
#include "weftforge/framework/arpg.h"
#include "weftforge/framework/full3d.h"
#include "weftforge/framework/platformer2d.h"
#include "weftforge/framework/racing.h"
#include "weftforge/framework/rtstd.h"

using namespace wf::framework;
namespace {

double percentile17(std::vector<double> v, double q) {
  if (v.empty()) return 0.0;
  std::sort(v.begin(), v.end());
  const std::size_t idx = static_cast<std::size_t>(
      std::min(1.0, q) * static_cast<double>(v.size() - 1) + 0.5);
  return v[idx];
}

Skeleton chain_skeleton() {
  Skeleton skel;
  skel.joint_names = {"root", "elbow", "tip"};
  skel.parents = {-1, 0, 1};
  skel.bind_pose = {JointPose{}, JointPose{}, JointPose{}};
  skel.bind_pose[1].translation = {1, 0, 0};
  skel.bind_pose[2].translation = {1, 0, 0};
  return skel;
}

AnimClip elbow_clip(const char* name, float z, float w) {
  AnimClip clip;
  clip.name = name;
  clip.duration_s = 1.0f;
  clip.loop = false;  // clamp at end key (t==duration)
  AnimTrack track;
  track.joint = 1;
  JointPose start;
  start.translation = {1, 0, 0};
  JointPose end = start;
  end.rotation = {0, 0, z, w};
  track.keys = {{0.0f, start}, {1.0f, end}};
  clip.tracks = {track};
  return clip;
}

SkinMesh chain_mesh(float tip_x, float w_tip) {
  SkinMesh mesh;
  SkinVertex v;
  v.position = {tip_x, 0, 0};
  v.joints = {1, 2, -1, -1};
  v.weights = {1.0f - w_tip, w_tip, 0, 0};
  mesh.vertices = {v};
  return mesh;
}

AnimStateMachine chain_machine() {
  AnimStateMachine machine;
  REQUIRE(machine.add_state("idle", elbow_clip("idle", 0.0f, 1.0f)).ok());
  REQUIRE(machine
              .add_state("wave", elbow_clip("wave", 0.70710678f, 0.70710678f))
              .ok());
  AnimTransition tr;
  tr.from_state = "idle";
  tr.to_state = "wave";
  tr.condition = "wave_now";
  tr.crossfade_s = 0.4f;
  REQUIRE(machine.add_transition(tr).ok());
  REQUIRE(machine.set_initial("idle").ok());
  return machine;
}

}  // namespace

TEST_CASE("b17 four carriers core smoke", "[framework][b17]") {
  // One independent core smoke per VERIFIED carrier;
  // SMOKE17 lines feed tools/delivery_package.py.
  // Smoke pass is not DELIVERED (checklist 09/10 open).
  {
    Vehicle vehicle(VehicleTuning{});
    Track track({{0, 0}, {100, 0}, {100, 100}, {0, 100}}, 8.0);
    REQUIRE(track.validate().ok());
    LapTimer timer(track);
    DriverInput in;
    in.throttle = 1.0;
    for (int f = 0; f < 240; ++f) {
      REQUIRE(vehicle.step(in, 1.0 / 60.0).ok());
      timer.update(vehicle.state().x, vehicle.state().z, 1.0 / 60.0);
    }
    REQUIRE(vehicle.state().speed_mps() > 1.0);
    std::printf("SMOKE17 racing steps=240 speed=%.3f hash=%llu\n",
                vehicle.state().speed_mps(),
                static_cast<unsigned long long>(
                    static_cast<std::uint64_t>(vehicle.state().x * 1000.0)));
  }
  {
    auto s = Platformer2dSession::create(platformer2d_default_level())
                 .value();
    for (int f = 0; f < 120; ++f) REQUIRE(s.frame(1.0, f == 30).ok());
    REQUIRE(s.steps() == 120);
    std::printf("SMOKE17 platformer_2d steps=120 hash=%llu %s\n",
                static_cast<unsigned long long>(s.state_hash()),
                s.evidence_summary().c_str());
  }
  {
    auto s = ArpgSession::create(arpg_default_level()).value();
    for (int f = 0; f < 120; ++f)
      REQUIRE(s.frame(0.0, 1.0, f % 20 == 0).ok());
    REQUIRE(s.steps() == 120);
    std::printf("SMOKE17 arpg steps=120 hash=%llu %s\n",
                static_cast<unsigned long long>(s.state_hash()),
                s.evidence_summary().c_str());
  }
  {
    auto s = Full3dSession::create(full3d_default_level()).value();
    Full3dInput in;
    in.move_z = 1.0;
    for (int f = 0; f < 120; ++f) REQUIRE(s.frame(in).ok());
    REQUIRE(s.steps() == 120);
    std::printf("SMOKE17 full_3d steps=120 hash=%llu %s\n",
                static_cast<unsigned long long>(s.state_hash()),
                s.evidence_summary().c_str());
  }
}

TEST_CASE("b17 skeletal cpu chain", "[framework][b17]") {
  const Skeleton skel = chain_skeleton();
  REQUIRE(skel.validate().ok());
  const SkinMesh mesh_a = chain_mesh(2.0f, 1.0f);
  const SkinMesh mesh_b = chain_mesh(1.5f, 0.5f);
  REQUIRE(mesh_a.validate(skel).ok());
  REQUIRE(mesh_b.validate(skel).ok());

  // Sample + blend: mid-blend pose skins between ends.
  std::vector<JointPose> idle_pose, wave_pose, mid_pose;
  REQUIRE(sample_clip(skel, elbow_clip("idle", 0.0f, 1.0f), 1.0f,
                      &idle_pose)
              .ok());
  REQUIRE(sample_clip(skel,
                      elbow_clip("wave", 0.70710678f, 0.70710678f), 1.0f,
                      &wave_pose)
              .ok());
  REQUIRE(blend_poses(idle_pose, wave_pose, 0.5f, &mid_pose).ok());
  std::vector<SkinnedVertex> out_idle, out_wave, out_mid;
  REQUIRE(skin_mesh_cpu(skel, idle_pose, mesh_a, &out_idle).ok());
  REQUIRE(skin_mesh_cpu(skel, wave_pose, mesh_a, &out_wave).ok());
  REQUIRE(skin_mesh_cpu(skel, mid_pose, mesh_a, &out_mid).ok());
  REQUIRE(out_idle[0].position.y < out_mid[0].position.y);
  REQUIRE(out_mid[0].position.y < out_wave[0].position.y);

  // Transition: condition fires crossfade, pose moves
  // monotonically toward wave, then settles in wave.
  auto run_chain = [&]() {
    AnimStateMachine machine = chain_machine();
    std::vector<JointPose> pose;
    float prev_y = -1.0f;
    for (int f = 0; f < 30; ++f) REQUIRE(machine.update(skel, 1.0f / 60.0f, &pose).ok());
    REQUIRE(machine.current_state() == "idle");
    machine.set_condition("wave_now", true);
    bool saw_fade = false;
    for (int f = 0; f < 60; ++f) {
      REQUIRE(machine.update(skel, 1.0f / 60.0f, &pose).ok());
      saw_fade = saw_fade || machine.transitioning();
      std::vector<SkinnedVertex> out;
      REQUIRE(skin_mesh_cpu(skel, pose, mesh_a, &out).ok());
      REQUIRE(out[0].position.y + 1e-5f >= prev_y);
      prev_y = out[0].position.y;
    }
    REQUIRE(saw_fade);
    REQUIRE(machine.current_state() == "wave");
    REQUIRE(!machine.transitioning());
    return pose;
  };
  const std::vector<JointPose> pose = run_chain();

  // Skin switch keeps pose: same pose, other mesh,
  // output changes with mesh, pose bit-unchanged;
  // switching back reproduces the original output.
  std::vector<SkinnedVertex> out_a, out_b, out_a2;
  REQUIRE(skin_mesh_cpu(skel, pose, mesh_a, &out_a).ok());
  const std::vector<JointPose> pose_before = pose;
  REQUIRE(skin_mesh_cpu(skel, pose, mesh_b, &out_b).ok());
  REQUIRE(pose[1].rotation.z == pose_before[1].rotation.z);
  REQUIRE(pose[1].rotation.w == pose_before[1].rotation.w);
  REQUIRE(std::fabs(out_a[0].position.x - out_b[0].position.x) +
              std::fabs(out_a[0].position.y - out_b[0].position.y) >
          1e-4f);
  REQUIRE(skin_mesh_cpu(skel, pose, mesh_a, &out_a2).ok());
  REQUIRE(out_a2[0].position.x == out_a[0].position.x);
  REQUIRE(out_a2[0].position.y == out_a[0].position.y);
  // Invalid mesh switch rejected, previous output kept.
  SkinMesh bad = mesh_b;
  bad.vertices[0].weights = {0, 0, 0, 0};
  std::vector<SkinnedVertex> kept = out_a;
  REQUIRE(!skin_mesh_cpu(skel, pose, bad, &kept).ok());
  REQUIRE(kept[0].position.x == out_a[0].position.x);

  // Unload/restore: destroy machine+meshes, recreate
  // and replay the same dt/condition sequence; pose
  // and skinned output bit-identical.
  const std::vector<JointPose> restored = run_chain();
  REQUIRE(restored[1].rotation.z == pose[1].rotation.z);
  REQUIRE(restored[1].rotation.w == pose[1].rotation.w);
  std::vector<SkinnedVertex> out_restored;
  REQUIRE(skin_mesh_cpu(skel, restored, chain_mesh(2.0f, 1.0f),
                        &out_restored)
              .ok());
  REQUIRE(out_restored[0].position.x == out_a[0].position.x);
  REQUIRE(out_restored[0].position.y == out_a[0].position.y);
  std::printf("CHAIN17 sample/blend/transition/switch/restore "
              "tip=(%.4f,%.4f)\n",
              static_cast<double>(out_a[0].position.x),
              static_cast<double>(out_a[0].position.y));
}

TEST_CASE("b17 rts path long-run stability", "[framework][b17]") {
  // Long run with periodic re-orders and obstacle
  // toggles under a tight budget: queue depth stays
  // bounded by unit count, drains between waves, cache
  // hits accumulate, frame distribution recorded.
  RtsTdLevelDesc d;
  d.grid_w = 96;
  d.grid_h = 96;
  d.base_cell = 48 * 96 + 2;
  d.enemy_base_cell = 48 * 96 + 93;
  d.enemy_base_hp = 1e9;
  d.base_hp = 1e9;
  d.config.time_limit_s = 3600.0;
  const std::int64_t half = 250;
  for (std::int64_t i = 0; i < half; ++i)
    d.units.push_back({true, 6.0 + (i % 20) * 0.9,
                       std::min(8.0 + (i / 20) * 0.9, 90.0), 0.0});
  for (std::int64_t i = 0; i < half; ++i)
    d.units.push_back({false, 72.0 + (i % 20) * 0.9,
                       std::min(8.0 + (i / 20) * 0.9, 90.0), 0.0});
  auto s = RtsTdSession::create(d).value();
  RtsTdPathServiceConfig cfg;
  cfg.max_requests_per_frame = 8;  // tight: overload arm
  REQUIRE(s.set_path_service_config(cfg).ok());

  std::vector<double> frame_ms;
  std::int64_t max_pending = 0;
  std::int64_t wait_frames_total = 0;
  int drains = 0;
  const double goals[][2] = {{88.5, 48.5}, {20.5, 20.5},
                             {88.5, 80.5}, {30.5, 70.5}};
  for (int wave = 0; wave < 4; ++wave) {
    REQUIRE(s.select_box(0.0, 0.0, 96.0, 96.0).value() > 0);
    REQUIRE(s.issue_order(RtsTdOrderKind::AttackMove, goals[wave][0],
                          goals[wave][1])
                .ok());
    if (wave == 2) REQUIRE(s.set_dynamic_obstacle(48, 48, true).ok());
    if (wave == 3) REQUIRE(s.set_dynamic_obstacle(48, 48, false).ok());
    int wait = 0;
    for (int f = 0; f < 600; ++f) {
      const auto t0 = std::chrono::steady_clock::now();
      REQUIRE(s.frame().ok());
      const auto t1 = std::chrono::steady_clock::now();
      frame_ms.push_back(
          std::chrono::duration<double, std::milli>(t1 - t0).count());
      const std::int64_t pending = s.path_stats().pending;
      // Bounded overload: never more pending than units.
      REQUIRE(pending <= 2 * half);
      REQUIRE(s.last_frame_profile().path_requests_served <= 8);
      max_pending = std::max(max_pending, pending);
      if (pending == 0) break;
      ++wait;
    }
    REQUIRE(s.path_stats().pending == 0);  // drains every wave
    wait_frames_total += wait;
    ++drains;
    // Idle tail: queue stays empty, no phantom requests.
    for (int f = 0; f < 30; ++f) REQUIRE(s.frame().ok());
    REQUIRE(s.path_stats().pending == 0);
  }
  const auto stats = s.path_stats();
  const double hit_rate =
      stats.cache_hits + stats.cache_misses == 0
          ? 0.0
          : static_cast<double>(stats.cache_hits) /
                static_cast<double>(stats.cache_hits + stats.cache_misses);
  double sum = 0.0;
  for (double v : frame_ms) sum += v;
  std::printf(
      "STAB17 units=500 waves=4 frames=%zu mean_ms=%.3f p95_ms=%.3f "
      "p99_ms=%.3f max_ms=%.3f max_pending=%lld wait_frames=%lld "
      "enqueued=%llu served=%llu hits=%llu misses=%llu hit_rate=%.3f "
      "cancelled=%llu stale=%llu expansions=%llu drains=%d\n",
      frame_ms.size(), sum / static_cast<double>(frame_ms.size()),
      percentile17(frame_ms, 0.95), percentile17(frame_ms, 0.99),
      *std::max_element(frame_ms.begin(), frame_ms.end()),
      static_cast<long long>(max_pending),
      static_cast<long long>(wait_frames_total),
      static_cast<unsigned long long>(stats.requests_enqueued),
      static_cast<unsigned long long>(stats.requests_served),
      static_cast<unsigned long long>(stats.cache_hits),
      static_cast<unsigned long long>(stats.cache_misses), hit_rate,
      static_cast<unsigned long long>(stats.cancelled),
      static_cast<unsigned long long>(stats.stale_discarded),
      static_cast<unsigned long long>(stats.expansions_total), drains);
  REQUIRE(drains == 4);
  REQUIRE(stats.requests_served > 0);
  REQUIRE(stats.cache_hits > 0);
  REQUIRE(s.alive_count(true) > 0);
}
