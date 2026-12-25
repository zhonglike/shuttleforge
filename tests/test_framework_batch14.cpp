// WF-M7 batch14: B14-01/02/03 fps_tps carrier
// five-loop, B14-04 skin classes 1-2 (base material +
// static model, CPU/GPU evidence grading), B14-05
// gal_vn node presentation (software scope).
// GPU quality / per-class shipping remain NOT VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <string>

#include "weftforge/framework/fpstps.h"
#include "weftforge/framework/galvn.h"
#include "weftforge/framework/galvn_present.h"
#include "weftforge/framework/skin_render.h"
#include "weftforge/framework/template_infra.h"

using namespace wf::framework;
namespace {
FpsTpsSession make_fps() {
  auto s = FpsTpsSession::create(fpstps_default_level());
  REQUIRE(s.ok());
  return s.value();
}
void aim_at(FpsTpsSession& s, double tx, double ty, double tz) {
  const double dx = tx - s.player_x();
  const double dy = ty - (s.player_y() + 1.6);
  const double dz = tz - s.player_z();
  const double want_yaw = std::atan2(dx, dz);
  const double want_pitch =
      std::atan2(dy, std::sqrt(dx * dx + dz * dz));
  for (int guard = 0; guard < 16; ++guard) {
    double dyaw = want_yaw - s.yaw();
    while (dyaw > 3.141592653589793) dyaw -= 2 * 3.141592653589793;
    while (dyaw < -3.141592653589793) dyaw += 2 * 3.141592653589793;
    const double dpitch = want_pitch - s.pitch();
    if (std::abs(dyaw) < 1e-9 && std::abs(dpitch) < 1e-9) return;
    FpsTpsInput in;
    in.look_yaw_delta = std::max(-0.9, std::min(0.9, dyaw));
    in.look_pitch_delta = std::max(-0.9, std::min(0.9, dpitch));
    REQUIRE(s.frame(in).ok());
  }
}
void shoot_until_down(FpsTpsSession& s, std::size_t idx) {
  const auto& t = s.level().targets[idx];
  for (int guard = 0; guard < 600 && s.target_hp(idx) > 0.0; ++guard) {
    aim_at(s, t.x, t.y, t.z);
    FpsTpsInput in;
    in.fire = true;
    REQUIRE(s.frame(in).ok());
  }
  REQUIRE(s.target_hp(idx) <= 0.0);
}
void walk_to_x(FpsTpsSession& s, double target_x) {
  aim_at(s, target_x, s.player_y() + 1.6, s.player_z());
  for (int guard = 0; guard < 1200 && s.player_x() < target_x &&
       s.phase() == FpsTpsPhase::Playing;
       ++guard) {
    FpsTpsInput in;
    in.move_z = 1.0;
    REQUIRE(s.frame(in).ok());
  }
  REQUIRE((s.player_x() >= target_x - 0.2 ||
           s.phase() == FpsTpsPhase::Won));
}
const char* kAnimeSkin =
    R"({"schema":"wf-skin v1","design_template":"anime","tokens":{)"
    R"("palette.background":"#1b1026","palette.surface":"#2c1b40",)"
    R"("palette.text":"#f6ecff","palette.accent":"#ff7ac8",)"
    R"("font.family":"MiSans","font.size_body":16,)"
    R"("layout.corner_radius":14,"layout.spacing":10}})";
}  // namespace

TEST_CASE("b14 fpstps carrier playable loop", "[framework][b14]") {
  auto s = make_fps();
  // No input: no self-advance, no shots.
  REQUIRE(s.steps() == 0);
  REQUIRE(s.phase() == FpsTpsPhase::Playing);
  REQUIRE(s.camera_mode() == FpsTpsCameraMode::FirstPerson);
  REQUIRE(s.camera_distance_actual() == 0.0);
  REQUIRE(s.camera_x() == Catch::Approx(s.player_x()));

  // Camera switch + collision pull-in: wall behind spawn
  // at x in [-2,-1.5]; desired 4.0 m pulls in to ~1.3 m.
  FpsTpsInput toggle;
  toggle.toggle_camera = true;
  REQUIRE(s.frame(toggle).ok());
  REQUIRE(s.camera_mode() == FpsTpsCameraMode::ThirdPerson);
  REQUIRE(s.camera_distance_actual() < 2.0);
  REQUIRE(s.camera_distance_actual() > 0.5);
  REQUIRE(s.camera_x() > -1.5);  // not inside the wall
  REQUIRE(s.frame(toggle).ok());
  REQUIRE(s.camera_mode() == FpsTpsCameraMode::FirstPerson);

  // Weapon: target 1 straight ahead, 50 hp / 25 dmg.
  shoot_until_down(s, 0);
  REQUIRE(s.targets_down() == 1);
  REQUIRE(s.shots_hit() == 2);
  // Target 2 off-axis: aim + fire.
  shoot_until_down(s, 1);
  REQUIRE(s.targets_down() == 2);
  REQUIRE(!s.exit_open());  // switch still off

  // Player collision: wall behind spawn stops movement.
  {
    auto wall_s = make_fps();
    aim_at(wall_s, -10.0, 1.6, 0.0);
    for (int i = 0; i < 240; ++i) {
      FpsTpsInput in;
      in.move_z = 1.0;
      REQUIRE(wall_s.frame(in).ok());
    }
    REQUIRE(wall_s.player_x() > -1.25);  // radius-expanded wall face
    REQUIRE(wall_s.player_x() < -0.9);
  }
  // Jump: airborne then lands back grounded.
  FpsTpsInput jump;
  jump.jump = true;
  REQUIRE(s.frame(jump).ok());
  bool airborne = false;
  for (int i = 0; i < 120 && !s.grounded(); ++i) {
    airborne = airborne || s.player_y() > 0.1;
    REQUIRE(s.frame(FpsTpsInput{}).ok());
  }
  REQUIRE(airborne);
  REQUIRE(s.grounded());
  REQUIRE(s.player_y() == Catch::Approx(0.0));

  // Interact switch, then exit -> Won, sticky.
  walk_to_x(s, 5.0);
  FpsTpsInput interact;
  interact.interact = true;
  REQUIRE(s.frame(interact).ok());
  REQUIRE(s.switches_on() == 1);
  REQUIRE(s.exit_open());
  walk_to_x(s, 23.0);
  REQUIRE(s.phase() == FpsTpsPhase::Won);
  const auto hash = s.state_hash();
  REQUIRE(s.frame(FpsTpsInput{}).ok());
  REQUIRE(s.state_hash() == hash);

  // Lost path: short time limit, idle.
  auto desc = fpstps_default_level();
  desc.config.time_limit_s = 0.5;
  auto created = FpsTpsSession::create(desc);
  REQUIRE(created.ok());
  auto loser = created.value();
  for (int i = 0; i < 120 && loser.phase() == FpsTpsPhase::Playing;
       ++i)
    REQUIRE(loser.frame(FpsTpsInput{}).ok());
  REQUIRE(loser.phase() == FpsTpsPhase::Lost);

  // Occlusion: wall between player and target blocks hit.
  auto occ_desc = fpstps_default_level();
  occ_desc.obstacles.push_back({5.0, 0.0, -2.0, 5.5, 3.0, 2.0});
  auto occ_created = FpsTpsSession::create(occ_desc);
  REQUIRE(occ_created.ok());
  auto occ = occ_created.value();
  aim_at(occ, 10.0, 1.6, 0.0);
  FpsTpsInput fire;
  fire.fire = true;
  REQUIRE(occ.frame(fire).ok());
  REQUIRE(occ.shots_fired() == 1);
  REQUIRE(occ.shots_hit() == 0);
  REQUIRE(occ.target_hp(0) == Catch::Approx(50.0));

  // Illegal input named rejection, state untouched.
  auto bad_s = make_fps();
  const auto before = bad_s.state_hash();
  FpsTpsInput bad_in;
  bad_in.move_x = 2.0;
  REQUIRE(!bad_s.frame(bad_in).ok());
  REQUIRE(bad_s.state_hash() == before);
}

TEST_CASE("b14 fpstps pause contract and editable loop",
          "[framework][b14]") {
  auto s = make_fps();
  walk_to_x(s, 2.0);
  FpsTpsInput pause;
  pause.pause_toggle = true;
  REQUIRE(s.frame(pause).ok());
  REQUIRE(s.paused());
  const auto frozen = s.state_hash();
  const auto frozen_steps = s.steps();
  // Paused frames inert: move/fire/look/camera do nothing.
  for (int i = 0; i < 30; ++i) {
    FpsTpsInput in;
    in.move_z = 1.0;
    in.fire = true;
    in.look_yaw_delta = 0.5;
    in.toggle_camera = true;
    REQUIRE(s.frame(in).ok());
  }
  REQUIRE(s.state_hash() == frozen);
  REQUIRE(s.steps() == frozen_steps);
  REQUIRE(s.shots_fired() == 0);
  // Resume: simulation advances again.
  REQUIRE(s.frame(pause).ok());
  REQUIRE(!s.paused());
  FpsTpsInput move;
  move.move_z = 1.0;
  REQUIRE(s.frame(move).ok());
  REQUIRE(s.steps() == frozen_steps + 1);

  // Editable: damage 25 -> 50 makes target 1 one-shot.
  auto edited = make_fps();
  auto cfg = edited.config();
  cfg.weapon_damage = 50.0;
  REQUIRE(edited.apply_config_edit(cfg).ok());
  shoot_until_down(edited, 0);
  REQUIRE(edited.shots_hit() == 1);
  // Illegal edit rejected, config retained.
  cfg.weapon_damage = -1.0;
  REQUIRE(!edited.apply_config_edit(cfg).ok());
  REQUIRE(edited.config().weapon_damage == Catch::Approx(50.0));
  cfg = edited.config();
  cfg.camera_distance = 0.0;
  REQUIRE(!edited.apply_config_edit(cfg).ok());
}

TEST_CASE("b14 fpstps carrier save loop", "[framework][b14]") {
  auto s = make_fps();
  FpsTpsInput toggle;
  toggle.toggle_camera = true;
  REQUIRE(s.frame(toggle).ok());
  shoot_until_down(s, 0);
  walk_to_x(s, 3.0);
  const std::string save = s.serialize_save();
  const auto hash = s.state_hash();

  auto restored = make_fps();
  REQUIRE(restored.load_save(save).ok());
  REQUIRE(restored.state_hash() == hash);
  REQUIRE(restored.camera_mode() == FpsTpsCameraMode::ThirdPerson);
  REQUIRE(restored.targets_down() == 1);
  // Continue both identically: hashes stay equal.
  for (int i = 0; i < 60; ++i) {
    FpsTpsInput in;
    in.move_z = 1.0;
    REQUIRE(s.frame(in).ok());
    REQUIRE(restored.frame(in).ok());
  }
  REQUIRE(restored.state_hash() == s.state_hash());

  // Corrupt save: named rejection, live session untouched.
  std::string corrupt = save;
  corrupt[corrupt.size() / 2] ^= 0x01;
  const auto live = restored.state_hash();
  REQUIRE(!restored.load_save(corrupt).ok());
  REQUIRE(restored.state_hash() == live);
  REQUIRE(!restored.load_save("nonsense").ok());
  REQUIRE(restored.state_hash() == live);
}

TEST_CASE("b14 fpstps carrier build evidence loops",
          "[framework][b14]") {
  auto s = make_fps();
  shoot_until_down(s, 0);
  const std::string evidence = s.evidence_summary();
  REQUIRE(evidence.find("fpstps carrier") != std::string::npos);
  REQUIRE(evidence.find("targets=1/2") != std::string::npos);
  REQUIRE(evidence.find("state_hash=") != std::string::npos);

  TemplateRegistry registry;
  std::string dup;
  RegisteredTemplate entry;
  entry.manifest.name = "fpstps_carrier";
  entry.manifest.template_class = TemplateClass::FpsTps;
  entry.manifest.depth_tier =
      adjudicated_depth_tier(TemplateClass::FpsTps);
  entry.manifest.entry_scene = "scenes/main.wfscene";
  entry.manifest.save_schema_version = 1;
  entry.manifest.requirements = {{SharedInterface::Assets, {1, 0}},
                                 {SharedInterface::TemplateMetadata,
                                  {1, 0}}};
  entry.design = DesignTemplate::SciFi;
  entry.copy.content_hash = content_hash_hex("fpstps content v1");
  entry.copy.migration_id =
      make_migration_id("", entry.copy.content_hash);
  entry.loops = {true, true, true, true, true};
  REQUIRE(registry.register_template(entry, &dup).ok());
  REQUIRE(registry.check_deliverable("fpstps_carrier").ok());

  TemplateRegistry incomplete;
  entry.manifest.name = "fpstps_partial";
  entry.loops = {true, true, false, true, true};
  REQUIRE(incomplete.register_template(entry, &dup).ok());
  auto gate = incomplete.check_deliverable("fpstps_partial");
  REQUIRE(!gate.ok());
  REQUIRE(gate.error().message.find("save") != std::string::npos);
}

TEST_CASE("b14 skin classes 1-2 material and static model",
          "[framework][b14]") {
  SkinRenderSession skin;
  const auto builtin = skin.binding();
  // Class 1: base material projection + grading.
  const SkinBaseMaterial modern = skin_base_material(builtin);
  REQUIRE(modern.albedo.r == Catch::Approx(builtin.surface.r));
  REQUIRE(modern.accent.r == Catch::Approx(builtin.accent.r));
  REQUIRE(modern.roughness > 0.0f);
  REQUIRE(modern.roughness <= 1.0f);
  REQUIRE(modern.grade == SkinEvidenceGrade::CpuSoftware);
  REQUIRE(!modern.gpu_verified);
  REQUIRE(std::string(to_string(modern.grade)) == "cpu_software");

  REQUIRE(skin.apply_manifest(kAnimeSkin, "test").ok());
  const SkinBaseMaterial anime = skin_base_material(skin.binding());
  REQUIRE(anime.roughness != Catch::Approx(modern.roughness));
  REQUIRE(anime.albedo.r != Catch::Approx(modern.albedo.r));

  // Class 2: static model software raster.
  auto model = render_skin_static_model_preview(skin.binding(), 160,
                                                120, 0.6);
  REQUIRE(model.ok());
  REQUIRE(model.value().triangles_drawn >= 4);
  REQUIRE(model.value().pixels_covered > 500);
  REQUIRE(model.value().grade == SkinEvidenceGrade::CpuSoftware);
  REQUIRE(!model.value().gpu_verified);
  // Deterministic; skin switch changes frame; yaw changes frame.
  auto again = render_skin_static_model_preview(skin.binding(), 160,
                                                120, 0.6);
  REQUIRE(again.ok());
  REQUIRE(again.value().hash == model.value().hash);
  auto builtin_model =
      render_skin_static_model_preview(builtin, 160, 120, 0.6);
  REQUIRE(builtin_model.ok());
  REQUIRE(builtin_model.value().hash != model.value().hash);
  auto turned = render_skin_static_model_preview(skin.binding(), 160,
                                                 120, 1.4);
  REQUIRE(turned.ok());
  REQUIRE(turned.value().hash != model.value().hash);
  // Fallback restores builtin frame exactly.
  REQUIRE(skin.fallback_default_skin("b14 test").ok());
  auto restored = render_skin_static_model_preview(skin.binding(),
                                                   160, 120, 0.6);
  REQUIRE(restored.ok());
  REQUIRE(restored.value().hash == builtin_model.value().hash);
  // Illegal arguments rejected.
  REQUIRE(!render_skin_static_model_preview(builtin, 8, 120, 0.6)
               .ok());
}

TEST_CASE("b14 galvn node presentation", "[framework][b14]") {
  auto created = GalVnSession::create(galvn_default_story());
  REQUIRE(created.ok());
  auto s = created.value();
  SkinRenderSession skin;
  const auto binding = skin.binding();

  // Line node presentation.
  auto line = render_galvn_presentation(s, binding, 320, 180);
  REQUIRE(line.ok());
  REQUIRE(line.value().node_id == "intro");
  REQUIRE(line.value().node_kind == GalVnNodeKind::Line);
  REQUIRE(line.value().choices_shown == 0);
  REQUIRE(!line.value().gpu_verified);
  REQUIRE(line.value().grade == SkinEvidenceGrade::CpuSoftware);
  auto line_again = render_galvn_presentation(s, binding, 320, 180);
  REQUIRE(line_again.value().hash == line.value().hash);

  // Advance to first choice node.
  REQUIRE(s.advance().ok());  // meet
  REQUIRE(s.advance().ok());  // choice_help
  REQUIRE(s.node().kind == GalVnNodeKind::Choice);
  auto choice = render_galvn_presentation(s, binding, 320, 180);
  REQUIRE(choice.ok());
  REQUIRE(choice.value().choices_shown == 2);
  REQUIRE(choice.value().choices_available == 2);
  REQUIRE(choice.value().hash != line.value().hash);
  // Selection highlight changes frame; bad selection rejected.
  auto selected = render_galvn_presentation(s, binding, 320, 180, 1);
  REQUIRE(selected.ok());
  REQUIRE(selected.value().selected == 1);
  REQUIRE(selected.value().hash != choice.value().hash);
  REQUIRE(!render_galvn_presentation(s, binding, 320, 180, 5).ok());

  // Conditional choice locked presentation: archive
  // choice has drawer locked (clues=1 < 2).
  REQUIRE(s.choose(0).ok());  // helped
  REQUIRE(s.advance().ok());  // archive (clues=1)
  REQUIRE(s.advance().ok());  // choice_archive
  auto locked = render_galvn_presentation(s, binding, 320, 180);
  REQUIRE(locked.ok());
  REQUIRE(locked.value().choices_shown == 3);
  REQUIRE(locked.value().choices_available == 2);

  // Skin switch changes presentation frame.
  REQUIRE(skin.apply_manifest(kAnimeSkin, "test").ok());
  auto anime = render_galvn_presentation(s, skin.binding(), 320, 180);
  REQUIRE(anime.ok());
  REQUIRE(anime.value().hash != locked.value().hash);

  // Ending presentation differs from choice/line.
  REQUIRE(s.choose(0).ok());  // searched, clues=2 affinity=20
  REQUIRE(s.advance().ok());  // choice_farewell
  REQUIRE(s.choose(0).ok());  // promise, affinity=30
  REQUIRE(s.advance().ok());  // finale_gate -> ending
  REQUIRE(s.phase() == GalVnPhase::Ended);
  auto ending = render_galvn_presentation(s, binding, 320, 180);
  REQUIRE(ending.ok());
  REQUIRE(ending.value().node_kind == GalVnNodeKind::Ending);
  REQUIRE(ending.value().hash != choice.value().hash);
  REQUIRE(ending.value().hash != line.value().hash);
}
