// WF-M7 batch6 framework tests: Racing tuning UI (Q6
// evidence), RPG/MMORPG loopback contract (P4), 2D
// physics (P5/Q8), minimap bake + interest lease
// (P6/Q9/Q10), miniaudio D4 null software-mix checks.
#include "catch_amalgamated.hpp"

#include <chrono>
#include <cmath>
#include <set>
#include <vector>

#include "weftforge/framework/audio.h"
#include "weftforge/framework/minimap_lease.h"
#include "weftforge/framework/physics2d.h"
#include "weftforge/framework/racing.h"
#include "weftforge/framework/rpg.h"
#include "weftforge/framework/tuning_ui.h"

using namespace wf::framework;

// --- B: Racing tuning UI ---

TEST_CASE("tuning panel display focus adjust apply consistency",
          "[framework][m7]") {
  Vehicle vehicle(VehicleTuning{});
  TuningPanel panel(vehicle);
  REQUIRE(panel.fields().size() == 8);
  REQUIRE(panel.focused_id() == "mass_kg");
  REQUIRE_FALSE(panel.dirty());
  auto rows = panel.display_rows();
  REQUIRE(rows.size() == 8);
  REQUIRE(rows[0].focused);
  REQUIRE(rows[0].text.find("Mass: 1200 kg") != std::string::npos);
  REQUIRE(rows[0].text.find("[600..2500]") != std::string::npos);

  // Navigation: Next wraps, Down moves spatially.
  REQUIRE(panel.move_focus(UiNavDirection::Next).ok());
  REQUIRE(panel.focused_id() == "engine_force_n");
  REQUIRE(panel.move_focus(UiNavDirection::Down).ok());
  REQUIRE(panel.focused_id() == "brake_force_n");
  REQUIRE(panel.focus_field("engine_force_n").ok());
  REQUIRE_FALSE(panel.focus_field("nope").ok());

  // Step adjust edits draft only until apply.
  auto v = panel.adjust_focused(4);  // +4*250 N
  REQUIRE(v.ok());
  REQUIRE(v.value() == 10000.0);
  REQUIRE(panel.dirty());
  REQUIRE(vehicle.tuning().engine_force_n == 9000.0);
  REQUIRE(panel.applied_value("engine_force_n").value() == 9000.0);
  rows = panel.display_rows();
  REQUIRE(rows[1].dirty);
  REQUIRE(panel.apply().ok());
  REQUIRE(vehicle.tuning().engine_force_n == 10000.0);
  REQUIRE_FALSE(panel.dirty());

  // Clamp at range ends.
  REQUIRE(panel.focus_field("grip_mu").ok());
  REQUIRE(panel.adjust_focused(1000).value() == 2.0);
  REQUIRE(panel.adjust_focused(-1000).value() == 0.3);
  panel.revert();
  REQUIRE(panel.draft_value("grip_mu").value() == 1.1);
  REQUIRE_FALSE(panel.dirty());
}

TEST_CASE("tuning panel text entry rejection and behavior change",
          "[framework][m7]") {
  Vehicle vehicle(VehicleTuning{});
  TuningPanel panel(vehicle);
  // Illegal entries: named rejection, draft unchanged.
  REQUIRE_FALSE(panel.set_field_text("engine_force_n", "99999").ok());
  REQUIRE_FALSE(panel.set_field_text("engine_force_n", "fast").ok());
  REQUIRE_FALSE(panel.set_field_text("engine_force_n", "12x").ok());
  REQUIRE_FALSE(panel.set_field_text("unknown", "1").ok());
  REQUIRE(panel.draft_value("engine_force_n").value() == 9000.0);

  // Legal edit changes vehicle behavior measurably.
  auto run = [](Vehicle& veh) {
    veh.reset_state(VehicleState{});
    DriverInput in;
    in.throttle = 1.0;
    for (int i = 0; i < 600; ++i) (void)veh.step(in, 1.0 / 60.0);
    return veh.state().speed_mps();
  };
  double baseline_speed = run(vehicle);
  REQUIRE(panel.set_field_text("engine_force_n", "24000").ok());
  REQUIRE(panel.apply().ok());
  double tuned_speed = run(vehicle);
  REQUIRE(tuned_speed > baseline_speed + 5.0);
}

TEST_CASE("tuning setup save restore all-or-nothing", "[framework][m7]") {
  Vehicle vehicle(VehicleTuning{});
  TuningPanel panel(vehicle);
  REQUIRE(panel.set_field_text("mass_kg", "950").ok());
  REQUIRE(panel.set_field_text("grip_mu", "1.4").ok());
  std::string saved = panel.serialize_setup();

  Vehicle vehicle2(VehicleTuning{});
  TuningPanel panel2(vehicle2);
  REQUIRE(panel2.deserialize_setup(saved).ok());
  REQUIRE(panel2.draft_value("mass_kg").value() == 950.0);
  REQUIRE(panel2.draft_value("grip_mu").value() == 1.4);
  REQUIRE(panel2.apply().ok());
  REQUIRE(vehicle2.tuning().mass_kg == 950.0);

  // Corrupt / out-of-range / truncated: draft intact.
  std::string bad = saved;
  bad.replace(bad.find("950"), 3, "50");
  REQUIRE_FALSE(panel2.deserialize_setup(bad).ok());
  REQUIRE(panel2.draft_value("mass_kg").value() == 950.0);
  REQUIRE_FALSE(panel2.deserialize_setup("wf-tuning-setup v99\n").ok());
  REQUIRE_FALSE(panel2.deserialize_setup(saved.substr(0, 40)).ok());
  REQUIRE(panel2.draft_value("mass_kg").value() == 950.0);

  // Minimal playable regression: tuned vehicle laps via
  // panel-applied setup (straight-line accel + brake).
  panel2.reset_draft_to_defaults();
  REQUIRE(panel2.apply().ok());
  vehicle2.reset_state(VehicleState{});
  DriverInput in;
  in.throttle = 1.0;
  for (int i = 0; i < 300; ++i) REQUIRE(vehicle2.step(in, 1.0 / 60.0).ok());
  REQUIRE(vehicle2.state().speed_mps() > 10.0);
  in.throttle = 0.0;
  in.brake = 1.0;
  for (int i = 0; i < 600; ++i) (void)vehicle2.step(in, 1.0 / 60.0);
  REQUIRE(vehicle2.state().speed_mps() < 0.5);
}

// --- C: RPG basic loop + loopback contract ---

namespace {
void define_demo_quests(RpgWorld& world) {
  QuestDef q1;
  q1.id = "rats_in_cellar";
  q1.title = "Rats in the Cellar";
  q1.giver_npc = "innkeeper";
  q1.objective_target = 5;
  q1.reward_xp = 120;
  q1.reward_gold = 30;
  q1.reward_item = "healing_potion";
  q1.reward_item_count = 2;
  REQUIRE(world.define_quest(q1).ok());
  QuestDef q2;
  q2.id = "cellar_secret";
  q2.title = "The Cellar Secret";
  q2.giver_npc = "innkeeper";
  q2.prerequisite = "rats_in_cellar";
  q2.objective_target = 1;
  q2.reward_xp = 250;
  REQUIRE(world.define_quest(q2).ok());
}
}  // namespace

TEST_CASE("rpg player xp levels damage heal gold inventory", "[framework][m7]") {
  RpgWorld world;
  REQUIRE(world.create_player().ok());
  REQUIRE_FALSE(world.create_player().ok());
  auto st = world.player_state();
  REQUIRE(st.ok());
  REQUIRE(st.value().level == 1);
  REQUIRE(st.value().hp == 100);

  auto gained = world.gain_xp(250);  // 100 to L2, 150 into L2 (needs 200)
  REQUIRE(gained.ok());
  REQUIRE(gained.value() == 1);
  st = world.player_state();
  REQUIRE(st.value().level == 2);
  REQUIRE(st.value().xp == 150);
  REQUIRE(st.value().max_hp == 110);

  REQUIRE(world.damage(40).ok());
  REQUIRE(world.player_state().value().hp == 60);
  REQUIRE(world.heal(1000).ok());
  REQUIRE(world.player_state().value().hp == 110);  // clamped
  REQUIRE(world.damage(1000).ok());
  REQUIRE_FALSE(world.player_state().value().alive);
  REQUIRE_FALSE(world.heal(10).ok());   // dead: named rejection
  REQUIRE_FALSE(world.damage(10).ok());

  RpgWorld w2;
  REQUIRE(w2.create_player().ok());
  REQUIRE(w2.add_gold(50).ok());
  REQUIRE_FALSE(w2.spend_gold(51).ok());
  REQUIRE(w2.spend_gold(50).ok());
  REQUIRE(w2.player_state().value().gold == 0);
  REQUIRE(w2.add_item("arrow", 20).ok());
  REQUIRE(w2.remove_item("arrow", 7).ok());
  REQUIRE(w2.item_count("arrow") == 13);
  REQUIRE_FALSE(w2.remove_item("arrow", 14).ok());
}

TEST_CASE("rpg quest lifecycle rewards prerequisite dialogue",
          "[framework][m7]") {
  RpgWorld world;
  REQUIRE(world.create_player().ok());
  define_demo_quests(world);
  REQUIRE(world.interact("innkeeper").value() == "offer:rats_in_cellar");
  REQUIRE(world.interact("stranger").value() == "none:stranger");
  // Prerequisite gate.
  REQUIRE_FALSE(world.accept_quest("cellar_secret").ok());
  REQUIRE(world.accept_quest("rats_in_cellar").ok());
  REQUIRE_FALSE(world.accept_quest("rats_in_cellar").ok());
  REQUIRE(world.interact("innkeeper").value() ==
          "in_progress:rats_in_cellar");
  REQUIRE(world.advance_quest("rats_in_cellar", 3).ok());
  REQUIRE(world.quest_state("rats_in_cellar").value() ==
          QuestState::Active);
  REQUIRE_FALSE(world.turn_in_quest("rats_in_cellar").ok());
  REQUIRE(world.advance_quest("rats_in_cellar", 10).ok());  // clamps
  REQUIRE(world.quest_progress("rats_in_cellar").value() == 5);
  REQUIRE(world.quest_state("rats_in_cellar").value() ==
          QuestState::ReadyToTurnIn);
  REQUIRE(world.interact("innkeeper").value() == "ready:rats_in_cellar");
  REQUIRE(world.turn_in_quest("rats_in_cellar").ok());
  REQUIRE_FALSE(world.turn_in_quest("rats_in_cellar").ok());  // once only
  auto st = world.player_state();
  REQUIRE(st.value().gold == 30);
  REQUIRE(st.value().level == 2);  // 120 xp
  REQUIRE(world.item_count("healing_potion") == 2);
  // Prerequisite now satisfied.
  REQUIRE(world.accept_quest("cellar_secret").ok());
  REQUIRE(world.fail_quest("cellar_secret").ok());
  REQUIRE(world.quest_state("cellar_secret").value() == QuestState::Failed);
}

TEST_CASE("rpg save load round trip checksum all-or-nothing",
          "[framework][m7]") {
  RpgWorld world;
  REQUIRE(world.create_player().ok());
  define_demo_quests(world);
  REQUIRE(world.accept_quest("rats_in_cellar").ok());
  REQUIRE(world.advance_quest("rats_in_cellar", 5).ok());
  REQUIRE(world.turn_in_quest("rats_in_cellar").ok());
  world.set_flag("met_innkeeper", true);
  std::string saved = world.serialize();

  RpgWorld loaded;
  define_demo_quests(loaded);
  REQUIRE(loaded.deserialize(saved).ok());
  REQUIRE(loaded.player_state().value().gold == 30);
  REQUIRE(loaded.quest_state("rats_in_cellar").value() ==
          QuestState::Completed);
  REQUIRE(loaded.item_count("healing_potion") == 2);
  REQUIRE(loaded.flag("met_innkeeper"));
  REQUIRE(loaded.serialize() == saved);

  // Corruption: checksum catches, world untouched.
  std::string bad = saved;
  bad[bad.find("gold") == std::string::npos ? 30 : 30] ^= 1;
  REQUIRE_FALSE(loaded.deserialize(bad).ok());
  REQUIRE(loaded.player_state().value().gold == 30);
  REQUIRE_FALSE(loaded.deserialize(saved.substr(0, saved.size() / 2)).ok());
}

TEST_CASE("rpg session loopback authority sequence replication",
          "[framework][m7]") {
  RpgSessionHost host;
  REQUIRE(host.world().create_player().ok());
  define_demo_quests(host.world());
  auto alice = host.join("alice");
  auto bob = host.join("bob");
  REQUIRE(alice.ok());
  REQUIRE(bob.ok());
  REQUIRE_FALSE(host.join("alice").ok());  // duplicate name

  RpgClientReplica replica;
  define_demo_quests(replica.world_mut());
  REQUIRE(replica.apply_snapshot(host.snapshot()).ok());

  ClientIntent intent;
  intent.client_id = alice.value();
  intent.sequence = 1;
  intent.kind = IntentKind::AcceptQuest;
  intent.target = "rats_in_cellar";
  IntentAck ack = host.submit_intent(intent);
  REQUIRE(ack.accepted);
  REQUIRE(replica.apply_snapshot(ack.snapshot).ok());
  REQUIRE(replica.world().quest_state("rats_in_cellar").value() ==
          QuestState::Active);

  // Stale sequence + unknown client: named rejections.
  IntentAck stale = host.submit_intent(intent);
  REQUIRE_FALSE(stale.accepted);
  REQUIRE(stale.rejection == "stale_sequence");
  intent.client_id = 999;
  intent.sequence = 5;
  REQUIRE(host.submit_intent(intent).rejection == "unknown_client");

  // Game-rule rejection through authority (prerequisite).
  intent.client_id = bob.value();
  intent.sequence = 1;
  intent.target = "cellar_secret";
  IntentAck rule = host.submit_intent(intent);
  REQUIRE_FALSE(rule.accepted);
  REQUIRE(rule.rejection.find("prerequisite") != std::string::npos);

  // Full loop over intents; replica converges to host.
  intent.client_id = alice.value();
  intent.sequence = 2;
  intent.kind = IntentKind::AdvanceQuest;
  intent.target = "rats_in_cellar";
  intent.units = 5;
  REQUIRE(host.submit_intent(intent).accepted);
  intent.sequence = 3;
  intent.kind = IntentKind::TurnInQuest;
  ack = host.submit_intent(intent);
  REQUIRE(ack.accepted);
  REQUIRE(replica.apply_snapshot(ack.snapshot).ok());
  REQUIRE(replica.world().serialize() == host.world().serialize());
  REQUIRE(replica.world().player_state().value().gold == 30);

  // Out-of-order snapshot rejected.
  REQUIRE_FALSE(replica.apply_snapshot(ack.snapshot).ok());
  REQUIRE(host.leave(bob.value()).ok());
  REQUIRE_FALSE(host.leave(bob.value()).ok());
}

// --- D: 2D physics ---

namespace {
Physics2DWorld floor_world() {
  Physics2DWorld world;
  Body2DDesc floor;
  floor.shape = Shape2DKind::Box;
  floor.half_x = 50;
  floor.half_y = 0.5;
  floor.y = -0.5;
  floor.is_static = true;
  floor.friction = 0.8;
  REQUIRE(world.add_body(floor).ok());
  return world;
}
}  // namespace

TEST_CASE("physics2d circle falls rests sleeps on floor", "[framework][m7]") {
  Physics2DWorld world = floor_world();
  Body2DDesc ball;
  ball.radius = 0.5;
  ball.y = 3.0;
  auto idx = world.add_body(ball);
  REQUIRE(idx.ok());
  for (int i = 0; i < 600; ++i) REQUIRE(world.step(1.0 / 60.0).ok());
  auto st = world.body_state(idx.value());
  REQUIRE(st.ok());
  REQUIRE(st.value().y == Catch::Approx(0.5).margin(0.02));
  REQUIRE(std::abs(st.value().vy) < 0.05);
  REQUIRE(st.value().sleeping);
  REQUIRE(world.stats().sleeping_bodies == 1);
}

TEST_CASE("physics2d box stack friction slide restitution", "[framework][m7]") {
  Physics2DWorld world = floor_world();
  for (int i = 0; i < 3; ++i) {
    Body2DDesc box;
    box.shape = Shape2DKind::Box;
    box.half_x = box.half_y = 0.5;
    box.x = 0.02 * i;
    box.y = 0.5 + i * 1.02;
    box.friction = 0.9;
    REQUIRE(world.add_body(box).ok());
  }
  for (int i = 0; i < 600; ++i) (void)world.step(1.0 / 60.0);
  auto top = world.body_state(3);
  REQUIRE(top.value().y == Catch::Approx(2.5).margin(0.05));
  REQUIRE(std::abs(top.value().x) < 0.3);

  // Friction stops a sliding box; frictionless keeps going.
  auto slide = [](double friction) {
    Physics2DWorld w = floor_world();
    Body2DDesc box;
    box.shape = Shape2DKind::Box;
    box.half_x = box.half_y = 0.5;
    box.y = 0.5;
    box.vx = 6.0;
    box.friction = friction;
    auto id = w.add_body(box).value();
    for (int i = 0; i < 300; ++i) (void)w.step(1.0 / 60.0);
    return w.body_state(id).value();
  };
  REQUIRE(std::abs(slide(0.8).vx) < 0.1);
  REQUIRE(slide(0.0).vx > 5.0);

  // Restitution bounce.
  Physics2DWorld w = floor_world();
  Body2DDesc ball;
  ball.radius = 0.5;
  ball.y = 2.0;
  ball.restitution = 0.8;
  ball.friction = 0.0;
  auto id = w.add_body(ball).value();
  double max_vy_after = 0;
  for (int i = 0; i < 240; ++i) {
    (void)w.step(1.0 / 60.0);
    max_vy_after = std::max(max_vy_after, w.body_state(id).value().vy);
  }
  REQUIRE(max_vy_after > 2.0);
}

TEST_CASE("physics2d determinism double run and benchmark", "[framework][m7]") {
  auto build = []() {
    Physics2DWorld world = floor_world();
    for (int i = 0; i < 60; ++i) {
      Body2DDesc b;
      b.shape = (i % 2) ? Shape2DKind::Box : Shape2DKind::Circle;
      b.radius = 0.4;
      b.half_x = b.half_y = 0.4;
      b.x = -6.0 + (i % 10) * 1.3;
      b.y = 1.0 + (i / 10) * 1.1;
      b.friction = 0.6;
      (void)world.add_body(b);
    }
    return world;
  };
  Physics2DWorld a = build();
  Physics2DWorld b = build();
  auto t0 = std::chrono::steady_clock::now();
  for (int i = 0; i < 600; ++i) {
    (void)a.step(1.0 / 60.0);
    (void)b.step(1.0 / 60.0);
  }
  auto t1 = std::chrono::steady_clock::now();
  REQUIRE(a.state_hash() == b.state_hash());
  double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
  UNSCOPED_INFO("physics2d bench: 61 bodies x1200 steps in " << ms << " ms");
  REQUIRE(a.stats().steps == 600);
  // Invalid inputs named.
  Body2DDesc bad;
  bad.radius = -1;
  REQUIRE_FALSE(a.add_body(bad).ok());
  REQUIRE_FALSE(a.step(0.0).ok());
  REQUIRE_FALSE(a.step(1.0).ok());
}

// --- E: minimap bake + lease ---

TEST_CASE("minimap bake detailed far-horizon zoom gate", "[framework][m7]") {
  MinimapBaker baker;
  auto sampler = [](double x, double z) {
    MinimapSample s;
    s.height_m = std::sin(x * 0.001) * 50 + std::cos(z * 0.001) * 30;
    s.r = static_cast<std::uint8_t>(std::clamp(128 + s.height_m, 0.0, 255.0));
    s.g = 160;
    s.b = 90;
    return s;
  };
  auto tile = baker.bake_tile(sampler, 0, 0, 4, 64, MinimapSource::Detailed);
  REQUIRE(tile.ok());
  REQUIRE(tile.value().rgb.size() == 64u * 64u * 3u);
  REQUIRE(tile.value().max_height_m > tile.value().min_height_m);
  auto again = baker.bake_tile(sampler, 0, 0, 4, 64, MinimapSource::Detailed);
  REQUIRE(again.value().content_hash == tile.value().content_hash);
  // Far horizon: low zoom ok, high zoom named rejection.
  REQUIRE(baker.bake_tile(sampler, 0, 0, 2, 32, MinimapSource::FarHorizon)
              .ok());
  REQUIRE_FALSE(
      baker.bake_tile(sampler, 0, 0, 3, 32, MinimapSource::FarHorizon).ok());
  REQUIRE(MinimapBaker::tile_size_m(0) == 8192.0);
  REQUIRE(MinimapBaker::tile_size_m(4) == 512.0);
}

TEST_CASE("lease priority preemption teleport protection ttl",
          "[framework][m7]") {
  InterestLeaseManager mgr(2);
  LeaseRequest minimap;
  minimap.kind = LeaseKind::MinimapPrefetch;
  minimap.owner = "minimap";
  auto mm = mgr.acquire(minimap);
  REQUIRE(mm.ok());
  LeaseRequest drone;
  drone.kind = LeaseKind::DroneVehicle;
  drone.owner = "drone1";
  auto dr = mgr.acquire(drone);
  REQUIRE(dr.ok());
  REQUIRE(mgr.admitted_count() == 2);
  // Player preempts minimap (lowest priority).
  LeaseRequest player;
  player.kind = LeaseKind::Player;
  player.owner = "player";
  auto pl = mgr.acquire(player);
  REQUIRE(pl.ok());
  REQUIRE(mgr.lease_info(mm.value()).value().state == LeaseState::Evicted);
  REQUIRE(mgr.lease_info(dr.value()).value().state == LeaseState::Active);
  // Another minimap cannot preempt anyone.
  REQUIRE_FALSE(mgr.acquire(minimap).ok());

  // Teleport committed-wait is non-preemptible + TTL exempt.
  InterestLeaseManager mgr2(1);
  LeaseRequest tp;
  tp.kind = LeaseKind::Teleport;
  tp.owner = "teleport1";
  tp.ttl_seconds = 5;
  auto t = mgr2.acquire(tp);
  REQUIRE(t.ok());
  REQUIRE(mgr2.commit_teleport_wait(t.value()).ok());
  REQUIRE_FALSE(mgr2.acquire(player).ok());  // cannot preempt
  mgr2.tick(100.0);
  REQUIRE(mgr2.lease_info(t.value()).value().state ==
          LeaseState::CommittedWait);
  mgr2.set_budget(0);
  REQUIRE(mgr2.lease_info(t.value()).value().state ==
          LeaseState::CommittedWait);
  REQUIRE(mgr2.complete_teleport(t.value()).ok());
  mgr2.set_budget(0);
  REQUIRE(mgr2.lease_info(t.value()).value().state == LeaseState::Evicted);

  // TTL expiry + renew + release.
  InterestLeaseManager mgr3(4);
  LeaseRequest req;
  req.kind = LeaseKind::DroneVehicle;
  req.owner = "drone2";
  req.ttl_seconds = 10;
  auto id = mgr3.acquire(req).value();
  mgr3.tick(6.0);
  REQUIRE(mgr3.lease_info(id).value().state == LeaseState::Active);
  REQUIRE(mgr3.renew(id, 10.0).ok());
  mgr3.tick(6.0);
  REQUIRE(mgr3.lease_info(id).value().state == LeaseState::Active);
  mgr3.tick(5.0);
  REQUIRE(mgr3.lease_info(id).value().state == LeaseState::Expired);
  REQUIRE_FALSE(mgr3.renew(id, 10.0).ok());
  auto id2 = mgr3.acquire(req).value();
  REQUIRE(mgr3.release(id2).ok());
  REQUIRE_FALSE(mgr3.release(id2).ok());
  REQUIRE(mgr3.demanded_chunks().empty());
}

TEST_CASE("lease demanded chunks and movement gate", "[framework][m7]") {
  InterestLeaseManager mgr(4);
  LeaseRequest player;
  player.kind = LeaseKind::Player;
  player.owner = "player";
  player.radius_m = 1500;
  REQUIRE(mgr.acquire(player).ok());
  auto demanded = mgr.demanded_chunks();
  REQUIRE(demanded.count(ChunkKey{0, 0}) == 1);
  REQUIRE(demanded.size() > 9);

  std::set<ChunkKey> loaded;
  for (int cx = -2; cx <= 2; ++cx)
    for (int cz = -2; cz <= 2; ++cz) loaded.insert({cx, cz});
  // Deep inside loaded area, slow: allow.
  REQUIRE(check_movement(0, 0, 5, 0, loaded).decision ==
          MoveDecision::Allow);
  // Heading at boundary 1000 m ahead loaded edge x=1500:
  // from x=900, unloaded starts ~600 m ahead -> speed limit
  // or allow depending on warn distance; from x=1400 the
  // lookahead hits unloaded within braking -> hover.
  auto near = check_movement(1400, 0, 30, 0, loaded);
  REQUIRE(near.decision == MoveDecision::Hover);
  auto mid = check_movement(1150, 0, 30, 0, loaded);
  REQUIRE(mid.decision == MoveDecision::SpeedLimit);
  REQUIRE(mid.max_speed_mps > 0);
  // Stationary: allow (hover holds position).
  REQUIRE(check_movement(1400, 0, 0, 0, loaded).decision ==
          MoveDecision::Allow);
}

// --- F: miniaudio D4 null software-mix verification ---
// Explicitly software mixing through Null backend path;
// NOT real-device output verification.

TEST_CASE("audio D4 null software mix voices buses spatial",
          "[framework][m7]") {
  AudioMixer mixer;
  REQUIRE(mixer.add_bus({"music", 0.5f, false, false}).ok());
  REQUIRE(mixer.add_bus({"sfx", 1.0f, false, false}).ok());
  AudioClipData tone;
  tone.format = {48000, 1};
  tone.samples.assign(4800, 0.4f);  // 0.1 s DC for exact math
  REQUIRE(tone.validate().ok());

  AudioVoice v1;
  v1.id = "music1";
  v1.bus = "music";
  v1.clip = &tone;
  v1.gain = 1.0f;
  v1.loop = true;
  REQUIRE(mixer.add_voice(v1).ok());
  AudioVoice v2;
  v2.id = "sfx1";
  v2.bus = "sfx";
  v2.clip = &tone;
  v2.gain = 0.25f;
  v2.loop = true;
  v2.spatialized = true;
  v2.spatial = {10.0f, 1.0f, 50.0f, -1.0f};  // far left
  REQUIRE(mixer.add_voice(v2).ok());
  REQUIRE(mixer.play("music1").ok());
  REQUIRE(mixer.play("sfx1").ok());

  std::vector<float> out(480 * 2, 0.0f);
  auto rendered = mixer.render(out.data(), 480, 48000);
  REQUIRE(rendered.ok());
  // music: 0.4*0.5 bus = 0.2 both channels.
  // sfx spatial: attenuation 1/10=0.1, gain 0.25, pan left
  // equal-power: L=1,R=0 -> L += 0.4*0.1*0.25=0.01.
  REQUIRE(out[0] == Catch::Approx(0.21f).margin(1e-5));
  REQUIRE(out[1] == Catch::Approx(0.20f).margin(1e-5));

  // Bus mute removes contribution; gain change exact.
  REQUIRE(mixer.set_bus_muted("music", true).ok());
  std::fill(out.begin(), out.end(), 0.0f);
  REQUIRE(mixer.render(out.data(), 480, 48000).ok());
  REQUIRE(out[0] == Catch::Approx(0.01f).margin(1e-5));
  REQUIRE(out[1] == Catch::Approx(0.0f).margin(1e-6));
  REQUIRE(mixer.set_bus_muted("music", false).ok());
  REQUIRE(mixer.set_bus_gain("music", 1.0f).ok());
  std::fill(out.begin(), out.end(), 0.0f);
  REQUIRE(mixer.render(out.data(), 480, 48000).ok());
  REQUIRE(out[1] == Catch::Approx(0.4f).margin(1e-5));

  // Voice lifecycle: stop -> silence; pause holds position.
  REQUIRE(mixer.stop("music1").ok());
  REQUIRE(mixer.stop("sfx1").ok());
  std::fill(out.begin(), out.end(), 0.0f);
  REQUIRE(mixer.render(out.data(), 480, 48000).ok());
  REQUIRE(out[0] == 0.0f);
  REQUIRE(mixer.find_voice("music1")->state == VoiceState::Stopped);

  // Null backend accounting (labeled headless).
  NullAudioBackend backend;
  REQUIRE(backend.open({48000, 2}).ok());
  REQUIRE(backend.submit(out.data(), 480).ok());
  REQUIRE(backend.submitted_frames() == 480);
  backend.close();
}
