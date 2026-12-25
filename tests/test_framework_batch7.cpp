// WF-M7 batch7 P7 five-loop integration acceptance.
// Definitions frozen verbatim in docs/design/M7_P7_FIVE_LOOP.md
// (admission package section 5 + framework prep section 6):
// L1 playable, L2 editable, L3 save, L4 build, L5 evidence,
// plus P7-X cross-module integration. Real modules only;
// HQ screenshots / real-hardware baselines NOT VERIFIED on
// this VM (lavapipe functional only), Win32 NOT VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <vector>

#include "weftforge/core/filesystem.h"
#include "weftforge/framework/audio.h"
#include "weftforge/framework/minimap_lease.h"
#include "weftforge/framework/physics2d.h"
#include "weftforge/framework/racing.h"
#include "weftforge/framework/rpg.h"
#include "weftforge/framework/template_infra.h"
#include "weftforge/framework/tuning_ui.h"

using namespace wf::framework;
namespace {
constexpr double kPi = 3.14159265358979323846;

Track circular_track(double radius, int gates) {
  std::vector<TrackGate> g;
  for (int i = 0; i < gates; ++i) {
    const double a = 2 * kPi * i / gates;
    g.push_back({radius * std::cos(a), radius * std::sin(a)});
  }
  return Track(g, 12.0);
}

DriverInput drive_toward(const Vehicle& v, const TrackGate& gate,
                         double target_speed) {
  const VehicleState& s = v.state();
  const double desired = std::atan2(gate.z - s.z, gate.x - s.x);
  double err = desired - s.heading_rad;
  while (err > kPi) err -= 2 * kPi;
  while (err < -kPi) err += 2 * kPi;
  DriverInput in;
  in.steer = std::clamp(err * 1.5, -1.0, 1.0);
  const double speed = s.forward_speed_mps();
  in.throttle = speed < target_speed ? 1.0 : 0.0;
  in.brake = speed > target_speed + 4.0 ? 0.7 : 0.0;
  return in;
}

void define_quest(RpgWorld& world) {
  QuestDef q;
  q.id = "rats_in_cellar";
  q.title = "Rats in the Cellar";
  q.giver_npc = "innkeeper";
  q.objective_target = 5;
  q.reward_xp = 120;
  q.reward_gold = 30;
  q.reward_item = "healing_potion";
  q.reward_item_count = 2;
  REQUIRE(world.define_quest(q).ok());
}

Physics2DWorld floor_world() {
  Physics2DWorld world;
  Body2DDesc floor;
  floor.is_static = true;
  floor.shape = Shape2DKind::Box;
  floor.half_x = 50.0;
  floor.half_y = 0.5;
  floor.y = -0.5;
  floor.friction = 0.8;
  REQUIRE(world.add_body(floor).ok());
  return world;
}

RegisteredTemplate make_entry(const std::string& name, TemplateClass cls,
                              FiveLoopEvidence loops) {
  RegisteredTemplate entry;
  entry.manifest.name = name;
  entry.manifest.template_class = cls;
  entry.manifest.depth_tier = adjudicated_depth_tier(cls);
  entry.manifest.entry_scene = "scenes/main.wfscene";
  entry.manifest.save_schema_version = 1;
  entry.manifest.requirements = {{SharedInterface::Assets, {1, 0}},
                                 {SharedInterface::TemplateMetadata, {1, 0}}};
  entry.copy.content_hash = content_hash_hex(name + " content v1");
  entry.copy.migration_id = make_migration_id("", entry.copy.content_hash);
  entry.loops = loops;
  return entry;
}
}  // namespace

// P7-L1 playable: complete minimal game loops, no code.
TEST_CASE("p7 loop1 playable racing rpg physics2d", "[framework][m7][p7]") {
  // Racing: start -> drive -> lap goal -> restart state.
  Track track = circular_track(120.0, 8);
  Vehicle v(VehicleTuning{});
  VehicleState start;
  start.x = 120.0;
  start.heading_rad = kPi / 2.0;
  v.reset_state(start);
  LapTimer timer(track);
  for (int i = 0; i < 60 * 180 && timer.progress().laps_completed < 1; ++i) {
    auto t = v.step(
        drive_toward(v, track.gate(timer.progress().next_gate), 26.0),
        1.0 / 60.0);
    REQUIRE(t.ok());
    timer.update(v.state().x, v.state().z, 1.0 / 60.0);
  }
  REQUIRE(timer.progress().laps_completed == 1);
  REQUIRE(timer.progress().best_lap_s > 15.0);
  v.reset_state(start);  // restart loop
  REQUIRE(v.state().speed_mps() == 0.0);

  // RPG: offer -> accept -> advance -> turn in -> reward once.
  RpgWorld world;
  REQUIRE(world.create_player().ok());
  define_quest(world);
  REQUIRE(world.interact("innkeeper").value() == "offer:rats_in_cellar");
  REQUIRE(world.accept_quest("rats_in_cellar").ok());
  REQUIRE(world.advance_quest("rats_in_cellar", 5).ok());
  REQUIRE(world.turn_in_quest("rats_in_cellar").ok());
  REQUIRE(world.player_state().value().gold == 30);
  REQUIRE(world.item_count("healing_potion") == 2);
  REQUIRE_FALSE(world.turn_in_quest("rats_in_cellar").ok());  // once only

  // 2D physics: ball falls, rests, sleeps (Q8 actual behavior).
  Physics2DWorld pw = floor_world();
  Body2DDesc ball;
  ball.radius = 0.5;
  ball.y = 3.0;
  auto idx = pw.add_body(ball);
  REQUIRE(idx.ok());
  for (int i = 0; i < 600; ++i) REQUIRE(pw.step(1.0 / 60.0).ok());
  REQUIRE(pw.body_state(idx.value()).value().sleeping);
}

// P7-L2 editable: core parameter edits take real effect;
// illegal edits named-rejected without half-commit.
TEST_CASE("p7 loop2 editable tuning and fields", "[framework][m7][p7]") {
  Vehicle vehicle(VehicleTuning{});
  TuningPanel panel(vehicle);
  auto run = [](Vehicle& veh) {
    veh.reset_state(VehicleState{});
    DriverInput in;
    in.throttle = 1.0;
    for (int i = 0; i < 600; ++i) (void)veh.step(in, 1.0 / 60.0);
    return veh.state().speed_mps();
  };
  const double baseline = run(vehicle);
  REQUIRE(panel.set_field_text("engine_force_n", "24000").ok());
  REQUIRE(panel.apply().ok());
  REQUIRE(run(vehicle) > baseline + 5.0);
  // Illegal edit: draft and applied state unchanged.
  REQUIRE_FALSE(panel.set_field_text("engine_force_n", "99999").ok());
  REQUIRE(panel.applied_value("engine_force_n").value() == 24000.0);
  REQUIRE_FALSE(panel.dirty());

  RpgWorld world;
  REQUIRE(world.create_player().ok());
  REQUIRE(world.add_gold(77).ok());
  REQUIRE(world.player_state().value().gold == 77);
  REQUIRE_FALSE(world.spend_gold(78).ok());  // insufficient: named rejection
  REQUIRE(world.player_state().value().gold == 77);
  REQUIRE_FALSE(world.add_item("", 1).ok());
}

// P7-L3 save: formal persistence path, reload state equal;
// corrupt input rejected, prior state intact.
TEST_CASE("p7 loop3 save round trip and corruption", "[framework][m7][p7]") {
  RpgWorld world;
  REQUIRE(world.create_player().ok());
  define_quest(world);
  REQUIRE(world.accept_quest("rats_in_cellar").ok());
  REQUIRE(world.advance_quest("rats_in_cellar", 3).ok());
  REQUIRE(world.add_gold(45).ok());
  const std::string saved = world.serialize();

  RpgWorld reloaded;
  define_quest(reloaded);
  REQUIRE(reloaded.deserialize(saved).ok());
  REQUIRE(reloaded.serialize() == saved);
  REQUIRE(reloaded.quest_progress("rats_in_cellar").value() == 3);

  std::string corrupt = saved;
  corrupt[corrupt.size() / 2] ^= 0x01;
  REQUIRE_FALSE(reloaded.deserialize(corrupt).ok());
  REQUIRE(reloaded.serialize() == saved);  // no half-replace
  REQUIRE_FALSE(reloaded.deserialize(saved.substr(0, 20)).ok());
  REQUIRE(reloaded.serialize() == saved);

  // Tuning setup save/restore across instances.
  Vehicle v1(VehicleTuning{});
  TuningPanel p1(v1);
  REQUIRE(p1.set_field_text("mass_kg", "950").ok());
  Vehicle v2(VehicleTuning{});
  TuningPanel p2(v2);
  REQUIRE(p2.deserialize_setup(p1.serialize_setup()).ok());
  REQUIRE(p2.apply().ok());
  REQUIRE(v2.tuning().mass_kg == 950.0);
}

// P7-L4 build: shipping package independent, no editor
// symbols (audit), manifest present with hashes.
TEST_CASE("p7 loop4 shipping build audit", "[framework][m7][p7]") {
  auto dir = wf::fs::make_temp_directory("wf_p7_ship");
  REQUIRE(dir.ok());
  const std::string package_dir = dir.value() + "/package";
  const std::string package_cmd =
      "python3 " + std::string(WF_SOURCE_DIR) +
      "/tools/package_shipping.py --binary " + WF_GAME_BINARY + " --out " +
      package_dir + " --license " + std::string(WF_SOURCE_DIR) + "/LICENSE";
  REQUIRE(std::system(package_cmd.c_str()) == 0);
  REQUIRE(std::filesystem::exists(std::filesystem::path(package_dir) /
                                  "manifest.json"));
  const std::string audit_cmd = "python3 " + std::string(WF_SOURCE_DIR) +
                                "/tools/shipping_audit.py --package " +
                                package_dir;
  REQUIRE(std::system(audit_cmd.c_str()) == 0);
  std::error_code ec;
  std::filesystem::remove_all(dir.value(), ec);
}

// P7-L5 evidence gate: five-loop deliverable gate names
// missing loops at every depth tier; complete passes.
// (HQ screenshots / real-hardware baselines NOT VERIFIED
// on this VM; recorded in report, not claimed here.)
TEST_CASE("p7 loop5 evidence gate named rejection", "[framework][m7][p7]") {
  TemplateRegistry registry;
  std::string dup;
  REQUIRE(registry
              .register_template(make_entry("p7_complete", TemplateClass::Racing,
                                            {true, true, true, true, true}),
                                 &dup)
              .ok());
  REQUIRE(registry.check_deliverable("p7_complete").ok());

  const char* names[5] = {"playable", "editable", "save", "build",
                          "evidence"};
  for (int miss = 0; miss < 5; ++miss) {
    FiveLoopEvidence loops{true, true, true, true, true};
    bool* flags[5] = {&loops.playable, &loops.editable, &loops.save,
                      &loops.build, &loops.evidence};
    *flags[miss] = false;
    const std::string name = std::string("p7_missing_") + names[miss];
    REQUIRE(registry
                .register_template(
                    make_entry(name, TemplateClass::CardTurnBasedTactical,
                               loops),
                    &dup)
                .ok());
    auto gate = registry.check_deliverable(name);
    REQUIRE_FALSE(gate.ok());
    REQUIRE(gate.error().message.find(names[miss]) != std::string::npos);
  }
  REQUIRE_FALSE(registry.check_deliverable("no_such_template").ok());
}

// P7-X cross-module: template registry -> RPG world +
// session loopback + minimap bake + lease teleport
// protection + audio mix + 2D physics in one scenario;
// a mid-path failure leaves prior state consistent.
TEST_CASE("p7 cross-module integration", "[framework][m7][p7]") {
  TemplateRegistry registry;
  std::string dup;
  REQUIRE(registry
              .register_template(make_entry("p7_rpg", TemplateClass::Arpg,
                                            {true, true, true, true, true}),
                                 &dup)
              .ok());
  REQUIRE(registry.check_deliverable("p7_rpg").ok());

  // Session host + replica converge on authoritative state.
  RpgSessionHost host;
  REQUIRE(host.world().create_player().ok());
  define_quest(host.world());
  auto client = host.join("player1");
  REQUIRE(client.ok());
  ClientIntent intent;
  intent.client_id = client.value();
  intent.sequence = 1;
  intent.kind = IntentKind::AcceptQuest;
  intent.target = "rats_in_cellar";
  REQUIRE(host.submit_intent(intent).accepted);
  // Stale sequence rejected, state unchanged.
  REQUIRE_FALSE(host.submit_intent(intent).accepted);
  REQUIRE(host.world().quest_state("rats_in_cellar").value() ==
          QuestState::Active);
  RpgClientReplica replica;
  define_quest(replica.world_mut());
  REQUIRE(replica.apply_snapshot(host.snapshot()).ok());
  REQUIRE(replica.world().serialize() == host.world().serialize());

  // Minimap bake + lease: teleport wait non-preemptible
  // while minimap prefetch yields.
  MinimapBaker baker;
  auto sampler = [](double x, double z) {
    MinimapSample s;
    s.height_m = std::sin(x * 0.001) * 50 + std::cos(z * 0.001) * 30;
    s.r = 128;
    s.g = 160;
    s.b = 90;
    return s;
  };
  REQUIRE(baker.bake_tile(sampler, 0, 0, 2, 32, MinimapSource::FarHorizon)
              .ok());
  REQUIRE_FALSE(
      baker.bake_tile(sampler, 0, 0, 5, 32, MinimapSource::FarHorizon).ok());
  InterestLeaseManager leases(1);
  LeaseRequest tp;
  tp.kind = LeaseKind::Teleport;
  tp.owner = "teleport1";
  tp.ttl_seconds = 5;
  auto tp_id = leases.acquire(tp);
  REQUIRE(tp_id.ok());
  REQUIRE(leases.commit_teleport_wait(tp_id.value()).ok());
  LeaseRequest mm;
  mm.kind = LeaseKind::MinimapPrefetch;
  mm.owner = "minimap";
  REQUIRE_FALSE(leases.acquire(mm).ok());  // cannot preempt teleport
  leases.tick(100.0);
  REQUIRE(leases.lease_info(tp_id.value()).value().state ==
          LeaseState::CommittedWait);

  // Audio software mix (Null/headless labeled) + 2D physics
  // run alongside; failure in one does not corrupt others.
  AudioMixer mixer;
  REQUIRE(mixer.add_bus({"sfx", 1.0f, false, false}).ok());
  AudioClipData tone;
  tone.format = {48000, 1};
  tone.samples.assign(4800, 0.4f);
  AudioVoice voice;
  voice.id = "quest_accept";
  voice.bus = "sfx";
  voice.clip = &tone;
  voice.loop = true;
  REQUIRE(mixer.add_voice(voice).ok());
  REQUIRE(mixer.play("quest_accept").ok());
  std::vector<float> out(480 * 2, 0.0f);
  REQUIRE(mixer.render(out.data(), 480, 48000).ok());
  REQUIRE(out[0] == Catch::Approx(0.4f).margin(1e-5));

  Physics2DWorld pw = floor_world();
  Body2DDesc bad;
  bad.radius = -1;
  REQUIRE_FALSE(pw.add_body(bad).ok());  // named rejection
  Body2DDesc ball;
  ball.radius = 0.5;
  ball.y = 2.0;
  REQUIRE(pw.add_body(ball).ok());
  for (int i = 0; i < 300; ++i) REQUIRE(pw.step(1.0 / 60.0).ok());
  // RPG authoritative state untouched by physics/audio path.
  REQUIRE(host.world().quest_state("rats_in_cellar").value() ==
          QuestState::Active);
}
