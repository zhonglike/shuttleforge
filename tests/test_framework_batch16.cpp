// WF-M7 batch16: B16-01 RTS pathfinding service
// (budget amortization / cache obstacle version /
// cancel+stale / profiler split / tiered retest),
// B16-02 skeletal CPU skinning (LBS determinism),
// B16-04 cross-template shared-base regression,
// B16-05 four VERIFIED carriers independent launch.
// Scale numbers are measurements on this VM, not
// performance promises. GPU / per-class shipping
// remain NOT VERIFIED.
#include "catch_amalgamated.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/framework/animation.h"
#include "weftforge/framework/arpg.h"
#include "weftforge/framework/fpstps.h"
#include "weftforge/framework/full3d.h"
#include "weftforge/framework/galvn.h"
#include "weftforge/framework/platformer2d.h"
#include "weftforge/framework/racing.h"
#include "weftforge/framework/rtstd.h"
#include "weftforge/framework/template_infra.h"

using namespace wf::framework;
namespace {

RtsTdSession make_army(std::int64_t total, std::int64_t budget) {
  RtsTdLevelDesc d;
  d.grid_w = 96;
  d.grid_h = 96;
  d.base_cell = 48 * 96 + 2;
  d.enemy_base_cell = 48 * 96 + 93;
  d.enemy_base_hp = 1e9;
  d.base_hp = 1e9;
  d.config.time_limit_s = 3600.0;
  const std::int64_t half = total / 2;
  for (std::int64_t i = 0; i < half; ++i)
    d.units.push_back({true, 6.0 + (i % 20) * 0.9,
                       std::min(8.0 + (i / 20) * 0.9, 90.0), 0.0});
  for (std::int64_t i = 0; i < total - half; ++i)
    d.units.push_back({false, 72.0 + (i % 20) * 0.9,
                       std::min(8.0 + (i / 20) * 0.9, 90.0), 0.0});
  auto created = RtsTdSession::create(d);
  REQUIRE(created.ok());
  auto s = created.value();
  RtsTdPathServiceConfig cfg;
  cfg.max_requests_per_frame = budget;
  REQUIRE(s.set_path_service_config(cfg).ok());
  REQUIRE(s.select_box(0.0, 0.0, 48.0, 96.0).value() == half);
  REQUIRE(s.issue_order(RtsTdOrderKind::AttackMove, 88.5, 48.5).ok());
  return s;
}

double percentile(std::vector<double> v, double q) {
  if (v.empty()) return 0.0;
  std::sort(v.begin(), v.end());
  const std::size_t idx = static_cast<std::size_t>(
      std::min(1.0, q) * static_cast<double>(v.size() - 1) + 0.5);
  return v[idx];
}

template <typename Session, typename Make, typename Run>
void save_unload_restore(Make make, Run run) {
  std::string save;
  std::uint64_t hash = 0;
  {
    Session s = make();
    run(s);
    save = s.serialize_save();
    hash = s.state_hash();
  }  // scene unload: session destroyed
  Session restored = make();
  REQUIRE(restored.load_save(save).ok());
  REQUIRE(restored.state_hash() == hash);
  std::string corrupt = save;
  corrupt[corrupt.size() / 2] ^= 0x01;
  REQUIRE(!restored.load_save(corrupt).ok());
  REQUIRE(restored.state_hash() == hash);
}

}  // namespace

TEST_CASE("b16 path budget amortization and profiler",
          "[framework][b16]") {
  auto s = make_army(400, 16);  // 200 player requests
  std::int64_t frames_to_drain = 0;
  for (int f = 0; f < 60; ++f) {
    REQUIRE(s.frame().ok());
    const auto& prof = s.last_frame_profile();
    REQUIRE(prof.path_requests_served <= 16);
    REQUIRE(prof.path_ms >= 0.0);
    REQUIRE(prof.total_ms + 1e-9 >= prof.path_ms);
    REQUIRE(prof.total_ms + 1e-9 >= prof.units_ms);
    if (s.path_stats().pending == 0) {
      frames_to_drain = f + 1;
      break;
    }
  }
  // 200 requests / 16 per frame = 13 frames, not 1:
  // the spike is spread, total work still counted.
  REQUIRE(frames_to_drain >= 12);
  REQUIRE(frames_to_drain <= 14);
  const auto stats = s.path_stats();
  REQUIRE(stats.requests_enqueued >= 200);
  REQUIRE(stats.requests_served >= 200);
  REQUIRE(stats.expansions_total > 0);
  REQUIRE(stats.pending == 0);
  // Illegal service config: named rejection, retained.
  RtsTdPathServiceConfig bad;
  bad.max_requests_per_frame = 0;
  REQUIRE(!s.set_path_service_config(bad).ok());
  REQUIRE(s.path_service_config().max_requests_per_frame == 16);
}

TEST_CASE("b16 path cache obstacle version cancel stale",
          "[framework][b16]") {
  // Cache: two units same start cell + same goal.
  auto created = RtsTdSession::create(rtstd_default_rts_level());
  REQUIRE(created.ok());
  auto s = created.value();
  const std::uint64_t v0 = s.path_stats().obstacle_version;
  REQUIRE(s.select_box(0.0, 0.0, 10.0, 24.0).value() == 6);
  REQUIRE(s.issue_order(RtsTdOrderKind::Move, 12.5, 11.5).ok());
  REQUIRE(s.frame().ok());
  REQUIRE(s.path_stats().cache_entries > 0);
  // Dynamic obstacle bumps version and invalidates cache.
  REQUIRE(s.set_dynamic_obstacle(14, 5, true).ok());
  REQUIRE(s.path_stats().obstacle_version == v0 + 1);
  REQUIRE(s.path_stats().cache_entries == 0);
  REQUIRE(s.path_stats().cache_invalidations >= 1);
  // No-op toggle does not bump.
  REQUIRE(s.set_dynamic_obstacle(14, 5, true).ok());
  REQUIRE(s.path_stats().obstacle_version == v0 + 1);

  // Cancel: budget 1 leaves a pending queue; Stop
  // cancels it explicitly and counts it.
  auto army = make_army(200, 1);
  REQUIRE(army.frame().ok());
  REQUIRE(army.path_stats().pending > 50);
  REQUIRE(army.select_box(0.0, 0.0, 48.0, 96.0).value() > 0);
  REQUIRE(army.issue_order(RtsTdOrderKind::Stop, 0.0, 0.0).ok());
  REQUIRE(army.path_stats().cancelled > 50);
  REQUIRE(army.path_stats().pending == 0);

  // Stale: superseding order for pending units discards
  // the old requests; queue still drains to the new goal.
  auto army2 = make_army(200, 4);
  REQUIRE(army2.frame().ok());
  REQUIRE(army2.path_stats().pending > 50);
  REQUIRE(army2.select_box(0.0, 0.0, 48.0, 96.0).value() > 0);
  REQUIRE(army2.issue_order(RtsTdOrderKind::Move, 20.5, 20.5).ok());
  for (int f = 0; f < 120 && army2.path_stats().pending > 0; ++f)
    REQUIRE(army2.frame().ok());
  REQUIRE(army2.path_stats().pending == 0);
  REQUIRE(army2.path_stats().cancelled +
              army2.path_stats().stale_discarded >
          0);
}

TEST_CASE("b16 path tiered scale retest", "[framework][b16]") {
  // Measurements only. Budget 128/frame (default);
  // frame-time distribution over the drain window.
  const std::int64_t tiers[] = {10, 100, 500, 1000, 5000};
  for (std::int64_t total : tiers) {
    auto s = make_army(total, 128);
    std::vector<double> frame_ms;
    for (int f = 0; f < 300; ++f) {
      const auto t0 = std::chrono::steady_clock::now();
      REQUIRE(s.frame().ok());
      const auto t1 = std::chrono::steady_clock::now();
      frame_ms.push_back(
          std::chrono::duration<double, std::milli>(t1 - t0).count());
      if (f >= 59 && s.path_stats().pending == 0) break;
    }
    double sum = 0.0;
    for (double v : frame_ms) sum += v;
    const auto stats = s.path_stats();
    std::printf(
        "SCALE16 n=%lld frames=%zu mean_ms=%.3f median_ms=%.3f "
        "p95_ms=%.3f p99_ms=%.3f max_ms=%.3f bytes=%llu "
        "served=%llu hits=%llu expansions=%llu pending=%lld\n",
        static_cast<long long>(total), frame_ms.size(),
        sum / static_cast<double>(frame_ms.size()),
        percentile(frame_ms, 0.5), percentile(frame_ms, 0.95),
        percentile(frame_ms, 0.99),
        *std::max_element(frame_ms.begin(), frame_ms.end()),
        static_cast<unsigned long long>(s.state_bytes_estimate()),
        static_cast<unsigned long long>(stats.requests_served),
        static_cast<unsigned long long>(stats.cache_hits),
        static_cast<unsigned long long>(stats.expansions_total),
        static_cast<long long>(stats.pending));
    REQUIRE(stats.pending == 0);  // queue provably drains
    REQUIRE(s.alive_count(true) > 0);
  }
}

TEST_CASE("b16 skeletal cpu skinning lbs", "[framework][b16]") {
  Skeleton skel;
  skel.joint_names = {"root", "elbow", "tip"};
  skel.parents = {-1, 0, 1};
  skel.bind_pose = {JointPose{}, JointPose{}, JointPose{}};
  skel.bind_pose[1].translation = {1, 0, 0};
  skel.bind_pose[2].translation = {1, 0, 0};
  REQUIRE(skel.validate().ok());

  SkinMesh mesh;
  SkinVertex a;  // fully on tip, at tip bind position
  a.position = {2, 0, 0};
  a.joints = {2, -1, -1, -1};
  a.weights = {1, 0, 0, 0};
  SkinVertex b;  // 50/50 elbow/tip blend point
  b.position = {1.5f, 0, 0};
  b.joints = {1, 2, -1, -1};
  b.weights = {2, 2, 0, 0};  // normalized at evaluation
  mesh.vertices = {a, b};

  // Bind pose is identity.
  std::vector<SkinnedVertex> out;
  REQUIRE(skin_mesh_cpu(skel, skel.bind_pose, mesh, &out).ok());
  REQUIRE(out.size() == 2);
  REQUIRE(std::fabs(out[0].position.x - 2.0f) < 1e-5f);
  REQUIRE(std::fabs(out[1].position.x - 1.5f) < 1e-5f);

  // Rotate elbow +90 deg about Z: tip vertex (1,0) from
  // elbow goes to elbow + (0,1) = (1,1).
  auto pose = skel.bind_pose;
  const float half = 0.70710678f;
  pose[1].rotation = {0, 0, half, half};
  REQUIRE(skin_mesh_cpu(skel, pose, mesh, &out).ok());
  REQUIRE(std::fabs(out[0].position.x - 1.0f) < 1e-4f);
  REQUIRE(std::fabs(out[0].position.y - 1.0f) < 1e-4f);
  // Blend vertex sits between elbow-only and tip results.
  REQUIRE(out[1].position.y > 0.0f);
  REQUIRE(out[1].position.y < out[0].position.y);
  // Normal stays unit length.
  const float nl = std::sqrt(out[0].normal.x * out[0].normal.x +
                             out[0].normal.y * out[0].normal.y +
                             out[0].normal.z * out[0].normal.z);
  REQUIRE(std::fabs(nl - 1.0f) < 1e-4f);
  // Deterministic: bit-identical repeat.
  std::vector<SkinnedVertex> again;
  REQUIRE(skin_mesh_cpu(skel, pose, mesh, &again).ok());
  REQUIRE(again[0].position.x == out[0].position.x);
  REQUIRE(again[0].position.y == out[0].position.y);
  REQUIRE(again[1].position.x == out[1].position.x);

  // Invalid inputs: named rejection, out untouched.
  const std::size_t before = out.size();
  SkinMesh bad = mesh;
  bad.vertices[0].weights = {0, 0, 0, 0};
  REQUIRE(!skin_mesh_cpu(skel, pose, bad, &out).ok());
  bad = mesh;
  bad.vertices[0].joints = {99, -1, -1, -1};
  REQUIRE(!skin_mesh_cpu(skel, pose, bad, &out).ok());
  bad = mesh;
  bad.vertices[0].weights = {-1, 0, 0, 0};
  REQUIRE(!skin_mesh_cpu(skel, pose, bad, &out).ok());
  REQUIRE(!skin_mesh_cpu(skel, {JointPose{}}, mesh, &out).ok());
  REQUIRE(out.size() == before);
}

TEST_CASE("b16 shared base pause save unload restore",
          "[framework][b16]") {
  // Pause contract (carriers that expose it): paused
  // frames inert, hash and steps frozen, resume works.
  {
    auto s = FpsTpsSession::create(fpstps_default_level()).value();
    FpsTpsInput in;
    in.move_z = 1.0;
    for (int f = 0; f < 30; ++f) REQUIRE(s.frame(in).ok());
    FpsTpsInput toggle;
    toggle.pause_toggle = true;
    REQUIRE(s.frame(toggle).ok());
    REQUIRE(s.paused());
    const auto hash = s.state_hash();
    const auto steps = s.steps();
    for (int f = 0; f < 30; ++f) REQUIRE(s.frame(in).ok());
    REQUIRE(s.state_hash() == hash);
    REQUIRE(s.steps() == steps);
    REQUIRE(s.frame(toggle).ok());
    REQUIRE(!s.paused());
  }
  {
    auto s = RtsTdSession::create(rtstd_default_rts_level()).value();
    for (int f = 0; f < 30; ++f) REQUIRE(s.frame().ok());
    REQUIRE(s.frame(true).ok());
    const auto hash = s.state_hash();
    const auto steps = s.steps();
    for (int f = 0; f < 30; ++f) REQUIRE(s.frame().ok());
    REQUIRE(s.state_hash() == hash);
    REQUIRE(s.steps() == steps);
    REQUIRE(s.frame(true).ok());
    REQUIRE(!s.paused());
  }
  // Save interface + scene unload/restore across all
  // session carriers: destroy, recreate, load, hash
  // equal; corrupt save rejected, live state intact.
  save_unload_restore<Platformer2dSession>(
      [] {
        return Platformer2dSession::create(
                   platformer2d_default_level())
            .value();
      },
      [](Platformer2dSession& s) {
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(1.0, f == 10).ok());
      });
  save_unload_restore<ArpgSession>(
      [] {
        return ArpgSession::create(arpg_default_level()).value();
      },
      [](ArpgSession& s) {
        for (int f = 0; f < 60; ++f)
          REQUIRE(s.frame(0.0, 1.0, f % 20 == 0).ok());
      });
  save_unload_restore<Full3dSession>(
      [] {
        return Full3dSession::create(full3d_default_level()).value();
      },
      [](Full3dSession& s) {
        Full3dInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  save_unload_restore<FpsTpsSession>(
      [] {
        return FpsTpsSession::create(fpstps_default_level()).value();
      },
      [](FpsTpsSession& s) {
        FpsTpsInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  save_unload_restore<RtsTdSession>(
      [] {
        return RtsTdSession::create(rtstd_default_td_level()).value();
      },
      [](RtsTdSession& s) {
        REQUIRE(s.build_tower(20, 9).ok());
        REQUIRE(s.start_next_wave().ok());
        for (int f = 0; f < 240; ++f) REQUIRE(s.frame().ok());
      });
  save_unload_restore<GalVnSession>(
      [] { return GalVnSession::create(galvn_default_story()).value(); },
      [](GalVnSession& s) {
        for (int f = 0; f < 6; ++f) {
          if (s.node().kind == GalVnNodeKind::Choice)
            REQUIRE(s.choose(0).ok());
          else
            REQUIRE(s.advance().ok());
        }
      });
}

TEST_CASE("b16 four verified carriers independent launch",
          "[framework][b16]") {
  // Each VERIFIED carrier launches standalone from its
  // default content, advances, and emits evidence;
  // registry delivery gate passes per class. This is
  // build/launch evidence, not per-class Shipping.
  struct Launch {
    const char* name;
    TemplateClass cls;
    std::string evidence;
  };
  std::vector<Launch> launches;
  {
    Vehicle vehicle(VehicleTuning{});
    Track track({{0, 0}, {100, 0}, {100, 100}, {0, 100}}, 8.0);
    REQUIRE(track.validate().ok());
    LapTimer timer(track);
    DriverInput in;
    in.throttle = 1.0;
    for (int f = 0; f < 240; ++f) {
      auto tele = vehicle.step(in, 1.0 / 60.0);
      REQUIRE(tele.ok());
      timer.update(vehicle.state().x, vehicle.state().z, 1.0 / 60.0);
    }
    REQUIRE(vehicle.state().speed_mps() > 1.0);
    launches.push_back(
        {"racing_carrier", TemplateClass::Racing,
         "speed=" + std::to_string(vehicle.state().speed_mps())});
  }
  {
    auto s = Platformer2dSession::create(platformer2d_default_level())
                 .value();
    for (int f = 0; f < 120; ++f) REQUIRE(s.frame(1.0, f == 30).ok());
    REQUIRE(s.steps() == 120);
    launches.push_back({"platformer2d_carrier",
                        TemplateClass::Platformer2d,
                        s.evidence_summary()});
  }
  {
    auto s = ArpgSession::create(arpg_default_level()).value();
    for (int f = 0; f < 120; ++f)
      REQUIRE(s.frame(0.0, 1.0, f % 20 == 0).ok());
    REQUIRE(s.steps() == 120);
    launches.push_back(
        {"arpg_carrier", TemplateClass::Arpg, s.evidence_summary()});
  }
  {
    auto s = Full3dSession::create(full3d_default_level()).value();
    Full3dInput in;
    in.move_z = 1.0;
    for (int f = 0; f < 120; ++f) REQUIRE(s.frame(in).ok());
    REQUIRE(s.steps() == 120);
    launches.push_back(
        {"full3d_carrier", TemplateClass::Full3d,
         s.evidence_summary()});
  }
  REQUIRE(launches.size() == 4);
  TemplateRegistry registry;
  for (const auto& launch : launches) {
    REQUIRE(!launch.evidence.empty());
    RegisteredTemplate entry;
    entry.manifest.name = launch.name;
    entry.manifest.template_class = launch.cls;
    entry.manifest.depth_tier = adjudicated_depth_tier(launch.cls);
    entry.manifest.entry_scene = "scenes/main.wfscene";
    entry.manifest.save_schema_version = 1;
    entry.manifest.requirements = {
        {SharedInterface::Assets, {1, 0}},
        {SharedInterface::TemplateMetadata, {1, 0}}};
    entry.design = DesignTemplate::Modern;
    entry.copy.content_hash =
        content_hash_hex(std::string(launch.name) + " content v1");
    entry.copy.migration_id =
        make_migration_id("", entry.copy.content_hash);
    entry.loops = {true, true, true, true, true};
    std::string dup;
    REQUIRE(registry.register_template(entry, &dup).ok());
    REQUIRE(registry.check_deliverable(launch.name).ok());
    std::printf("LAUNCH16 %s class=%s evidence=%s\n", launch.name,
                to_string(launch.cls), launch.evidence.c_str());
  }
}
