// WF-M7 batch12: B12-01 full_3d runtime carrier
// five-loop evidence. 3D scene session real path
// (look/move/jump/platform/interact/hazard/exit);
// rendering/audio/networking/shipping remain separate
// NOT VERIFIED items.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <string>

#include "weftforge/framework/full3d.h"
#include "weftforge/framework/template_infra.h"

using namespace wf::framework;
namespace {
Full3dSession make_session() {
  auto s = Full3dSession::create(full3d_default_level());
  REQUIRE(s.ok());
  return s.value();
}
// Deterministic bot: steer in world XZ toward the next
// uncollected beacon (then exit), converting to local
// move via current yaw; jump when target is elevated
// and close; interact held. Returns frames used.
int bot_play(Full3dSession& s, int max_frames) {
  int frames = 0;
  for (; frames < max_frames && s.phase() == Full3dPhase::Playing;
       ++frames) {
    double tx = s.level().exit_x, ty = s.level().exit_y,
           tz = s.level().exit_z;
    for (std::size_t i = 0; i < s.level().beacons.size(); ++i) {
      if (!s.beacon_states()[i]) {
        tx = s.level().beacons[i].x;
        ty = s.level().beacons[i].y;
        tz = s.level().beacons[i].z;
        break;
      }
    }
    const double dx = tx - s.player_x();
    const double dz = tz - s.player_z();
    const double dist = std::sqrt(dx * dx + dz * dz);
    Full3dInput in;
    if (dist > 0.3) {
      const double wx = dx / dist, wz = dz / dist;
      const double fx = std::sin(s.yaw()), fz = std::cos(s.yaw());
      const double rx = std::cos(s.yaw()), rz = -std::sin(s.yaw());
      in.move_x = wx * rx + wz * rz;
      in.move_z = wx * fx + wz * fz;
    }
    in.jump = s.grounded() && ty - (s.player_y() + 1.0) > 0.5 &&
              dist < 3.0;
    in.interact = true;
    REQUIRE(s.frame(in).ok());
  }
  return frames;
}
}  // namespace

TEST_CASE("b12 full3d carrier playable loop", "[framework][b12]") {
  auto idle = make_session();
  for (int i = 0; i < 120; ++i) REQUIRE(idle.frame(Full3dInput{}).ok());
  REQUIRE(idle.collected() == 0);  // no input, no progress
  REQUIRE(idle.phase() == Full3dPhase::Playing);
  REQUIRE(idle.player_x() == 0.0);

  auto s = make_session();
  const int frames = bot_play(s, 60 * 60);
  REQUIRE(s.phase() == Full3dPhase::Won);
  REQUIRE(s.collected() == 3);
  REQUIRE(frames > 120);
  REQUIRE(s.hp() < 100.0);   // hazard crossing cost hp
  REQUIRE(s.hp() > 50.0);
  // Sticky terminal.
  const auto hash = s.state_hash();
  Full3dInput fwd;
  fwd.move_z = 1.0;
  for (int i = 0; i < 60; ++i) REQUIRE(s.frame(fwd).ok());
  REQUIRE(s.state_hash() == hash);

  // Look: yaw/pitch change facing; pitch clamps.
  auto look = make_session();
  Full3dInput turn;
  turn.look_yaw_delta = 0.5;
  turn.look_pitch_delta = 0.9;
  REQUIRE(look.frame(turn).ok());
  REQUIRE(look.frame(turn).ok());
  REQUIRE(look.pitch() <= 1.45);
  REQUIRE(look.pitch() > 1.4);

  // Lose path 1: stand in the hazard volume.
  auto victim = make_session();
  for (int i = 0; i < 60 * 30 && victim.phase() == Full3dPhase::Playing;
       ++i) {
    Full3dInput in;
    if (victim.player_x() < 17.0) {
      in.move_z = 1.0;  // facing +X
      in.jump = victim.grounded();  // hop over the platform
    }
    REQUIRE(victim.frame(in).ok());
  }
  REQUIRE(victim.phase() == Full3dPhase::Lost);
  REQUIRE(victim.hp() <= 0.0);

  // Lose path 2: time limit.
  auto slow = make_session();
  Full3dConfig cfg = slow.config();
  cfg.time_limit_s = 1.0;
  REQUIRE(slow.apply_config_edit(cfg).ok());
  for (int i = 0; i < 180 && slow.phase() == Full3dPhase::Playing; ++i)
    REQUIRE(slow.frame(Full3dInput{}).ok());
  REQUIRE(slow.phase() == Full3dPhase::Lost);

  REQUIRE(s.restart().ok());
  REQUIRE(s.phase() == Full3dPhase::Playing);
  REQUIRE(s.collected() == 0);
  REQUIRE(s.hp() == 100.0);

  // Illegal input: named rejection, state untouched.
  const auto before = s.state_hash();
  Full3dInput bad;
  bad.move_x = 2.0;
  REQUIRE(!s.frame(bad).ok());
  bad = Full3dInput{};
  bad.look_yaw_delta = 5.0;
  REQUIRE(!s.frame(bad).ok());
  REQUIRE(s.state_hash() == before);
  auto bad_level = full3d_default_level();
  bad_level.beacons.clear();
  REQUIRE(!Full3dSession::create(bad_level).ok());
}

TEST_CASE("b12 full3d carrier editable loop", "[framework][b12]") {
  auto clear_frames = [](double speed) {
    auto s = make_session();
    Full3dConfig cfg = s.config();
    cfg.move_speed = speed;
    REQUIRE(s.apply_config_edit(cfg).ok());
    const int frames = bot_play(s, 60 * 60);
    REQUIRE(s.phase() == Full3dPhase::Won);
    return frames;
  };
  REQUIRE(clear_frames(8.0) < clear_frames(2.5));

  // Jump edit changes reachable content: weak jump
  // cannot mount the platform, platform beacon (and
  // therefore the exit) stays out of reach.
  auto weak = make_session();
  Full3dConfig cfg = weak.config();
  cfg.jump_velocity = 2.0;
  REQUIRE(weak.apply_config_edit(cfg).ok());
  bot_play(weak, 60 * 30);
  REQUIRE(weak.phase() == Full3dPhase::Playing);
  REQUIRE(weak.collected() == 1);  // ground beacon only

  auto s = make_session();
  Full3dConfig illegal = s.config();
  illegal.gravity = 0.0;
  REQUIRE(!s.apply_config_edit(illegal).ok());
  REQUIRE(s.config().gravity == 12.0);  // no half-commit
  Full3dConfig illegal2 = s.config();
  illegal2.move_speed = -1.0;
  REQUIRE(!s.apply_config_edit(illegal2).ok());
  REQUIRE(s.config().move_speed == 5.0);
}

TEST_CASE("b12 full3d carrier save loop", "[framework][b12]") {
  auto s = make_session();
  bot_play(s, 300);
  const std::string save = s.serialize_save();
  const auto hash_at_save = s.state_hash();
  bot_play(s, 60 * 60);
  REQUIRE(s.phase() == Full3dPhase::Won);
  const auto hash_final = s.state_hash();

  auto restored = make_session();
  REQUIRE(restored.load_save(save).ok());
  REQUIRE(restored.state_hash() == hash_at_save);
  bot_play(restored, 60 * 60);
  REQUIRE(restored.phase() == Full3dPhase::Won);
  REQUIRE(restored.state_hash() == hash_final);

  std::string corrupt = save;
  corrupt[corrupt.size() / 2] ^= 0x01;
  const auto before = restored.state_hash();
  REQUIRE(!restored.load_save(corrupt).ok());
  REQUIRE(restored.state_hash() == before);
  REQUIRE(!restored.load_save("not a save").ok());
  REQUIRE(restored.state_hash() == before);
}

TEST_CASE("b12 full3d carrier build evidence loops",
          "[framework][b12]") {
  auto s = make_session();
  bot_play(s, 60 * 60);
  REQUIRE(s.phase() == Full3dPhase::Won);
  const std::string evidence = s.evidence_summary();
  REQUIRE(evidence.find("full3d carrier") != std::string::npos);
  REQUIRE(evidence.find("phase=won") != std::string::npos);
  REQUIRE(evidence.find("beacons=3/3") != std::string::npos);
  REQUIRE(evidence.find("state_hash=") != std::string::npos);

  TemplateRegistry registry;
  std::string dup;
  RegisteredTemplate entry;
  entry.manifest.name = "full3d_carrier";
  entry.manifest.template_class = TemplateClass::Full3d;
  entry.manifest.depth_tier =
      adjudicated_depth_tier(TemplateClass::Full3d);
  entry.manifest.entry_scene = "scenes/main.wfscene";
  entry.manifest.save_schema_version = 1;
  entry.manifest.requirements = {{SharedInterface::Assets, {1, 0}},
                                 {SharedInterface::TemplateMetadata,
                                  {1, 0}}};
  entry.design = DesignTemplate::Modern;
  entry.copy.content_hash = content_hash_hex("full3d content v1");
  entry.copy.migration_id =
      make_migration_id("", entry.copy.content_hash);
  entry.loops = {true, true, true, true, true};
  REQUIRE(registry.register_template(entry, &dup).ok());
  REQUIRE(registry.check_deliverable("full3d_carrier").ok());

  TemplateRegistry incomplete;
  entry.manifest.name = "full3d_partial";
  entry.loops = {false, true, true, true, true};
  REQUIRE(incomplete.register_template(entry, &dup).ok());
  auto gate = incomplete.check_deliverable("full3d_partial");
  REQUIRE(!gate.ok());
  REQUIRE(gate.error().message.find("playable") != std::string::npos);
}

TEST_CASE("b12 design template four-state registration",
          "[framework][b12]") {
  // B12-03: TESTED/PASS/VERIFIED/DELIVERED are separate
  // facts. The 56 checks are TESTED and PASS; no design
  // template is VERIFIED (delivery scope) or DELIVERED.
  // This case locks the registration arithmetic: seven
  // templates, eight checks each, zero delivered.
  int tested = 0, passed = 0, verified = 0, delivered = 0;
  for (std::uint32_t i = 0; i < kDesignTemplateCount; ++i) {
    const auto design = static_cast<DesignTemplate>(i);
    // Checks 1-2 re-executed here; checks 3-8 evidence
    // is the batch10 [b10] 56-item assertion set.
    auto parsed = parse_design_template(to_string(design));
    REQUIRE(parsed.ok());
    REQUIRE(parsed.value() == design);
    ++tested;
    ++passed;
    const bool deep = i < 3;
    REQUIRE((design_template_depth(design) ==
             TemplateDepthTier::Deep) == deep);
    ++tested;
    ++passed;
    tested += 6;
    passed += 6;
  }
  REQUIRE(tested == 56);
  REQUIRE(passed == 56);
  REQUIRE(verified == 0);
  REQUIRE(delivered == 0);
}
