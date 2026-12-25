// WF-M7 batch11: B11-01 arpg runtime carrier five-loop
// evidence. Character/combat/growth/save real path on
// RpgWorld; rendering/audio/networking/shipping remain
// separate NOT VERIFIED items.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <string>

#include "weftforge/framework/arpg.h"
#include "weftforge/framework/template_infra.h"

using namespace wf::framework;
namespace {
ArpgSession make_session() {
  auto s = ArpgSession::create(arpg_default_level());
  REQUIRE(s.ok());
  return s.value();
}
// Deterministic bot: walk to nearest living enemy,
// attack in range. Returns frames used.
int bot_fight(ArpgSession& s, int max_frames) {
  int frames = 0;
  for (; frames < max_frames && s.phase() == ArpgPhase::Playing;
       ++frames) {
    double best_d = 1e9, tx = 0.0, ty = 0.0;
    for (const auto& e : s.enemies()) {
      if (!e.alive) continue;
      const double dx = e.x - s.player_x();
      const double dy = e.y - s.player_y();
      const double d = std::sqrt(dx * dx + dy * dy);
      if (d < best_d) {
        best_d = d;
        tx = dx;
        ty = dy;
      }
    }
    double mx = 0.0, my = 0.0;
    if (best_d > 1.2 && best_d < 1e8) {
      mx = tx / best_d;
      my = ty / best_d;
    }
    REQUIRE(s.frame(mx, my, best_d <= 1.6).ok());
  }
  return frames;
}
}  // namespace

TEST_CASE("b11 arpg carrier playable loop", "[framework][b11]") {
  auto idle = make_session();
  for (int i = 0; i < 120; ++i) REQUIRE(idle.frame(0.0, 0.0, false).ok());
  REQUIRE(idle.kills() == 0);  // no input, no progress
  REQUIRE(idle.phase() == ArpgPhase::Playing);

  auto s = make_session();
  const int frames = bot_fight(s, 60 * 120);
  REQUIRE(s.phase() == ArpgPhase::Won);
  REQUIRE(s.kills() == 3);
  REQUIRE(frames > 60);
  auto player = s.player_state();
  REQUIRE(player.ok());
  REQUIRE(player.value().alive);
  // Growth: 3 kills xp 120 + quest reward 50 -> level >= 2;
  // gold 3*7 + 20 reward = 41; quest completed.
  REQUIRE(player.value().level >= 2);
  REQUIRE(player.value().gold == 41);
  REQUIRE(s.quest_state().value() == QuestState::Completed);
  // Sticky terminal.
  const auto hash = s.state_hash();
  for (int i = 0; i < 60; ++i) REQUIRE(s.frame(1.0, 0.0, true).ok());
  REQUIRE(s.state_hash() == hash);

  // Lose path: stand still and let enemies kill the player.
  auto victim = make_session();
  for (int i = 0; i < 60 * 60 && victim.phase() == ArpgPhase::Playing;
       ++i)
    REQUIRE(victim.frame(0.0, 0.0, false).ok());
  REQUIRE(victim.phase() == ArpgPhase::Lost);
  REQUIRE(!victim.player_state().value().alive);

  REQUIRE(s.restart().ok());
  REQUIRE(s.phase() == ArpgPhase::Playing);
  REQUIRE(s.kills() == 0);
  REQUIRE(s.player_state().value().level == 1);

  // Illegal input: named rejection, state untouched.
  const auto before = s.state_hash();
  REQUIRE(!s.frame(2.0, 0.0, false).ok());
  REQUIRE(s.state_hash() == before);
  auto bad = arpg_default_level();
  bad.enemies.clear();
  REQUIRE(!ArpgSession::create(bad).ok());
}

TEST_CASE("b11 arpg carrier editable loop", "[framework][b11]") {
  // Damage edit changes time-to-clear measurably.
  auto clear_frames = [](std::int64_t damage) {
    auto s = make_session();
    ArpgConfig cfg = s.config();
    cfg.player_damage = damage;
    REQUIRE(s.apply_config_edit(cfg).ok());
    const int frames = bot_fight(s, 60 * 120);
    REQUIRE(s.phase() == ArpgPhase::Won);
    return frames;
  };
  REQUIRE(clear_frames(100) < clear_frames(10));

  auto s = make_session();
  ArpgConfig illegal = s.config();
  illegal.player_damage = 0;
  REQUIRE(!s.apply_config_edit(illegal).ok());
  REQUIRE(s.config().player_damage == 25);  // no half-commit
  ArpgConfig illegal2 = s.config();
  illegal2.move_speed = -1.0;
  REQUIRE(!s.apply_config_edit(illegal2).ok());
  REQUIRE(s.config().move_speed == 4.0);
}

TEST_CASE("b11 arpg carrier save loop", "[framework][b11]") {
  auto s = make_session();
  bot_fight(s, 400);
  const std::string save = s.serialize_save();
  const auto hash_at_save = s.state_hash();
  bot_fight(s, 60 * 120);
  REQUIRE(s.phase() == ArpgPhase::Won);
  const auto hash_final = s.state_hash();

  auto restored = make_session();
  REQUIRE(restored.load_save(save).ok());
  REQUIRE(restored.state_hash() == hash_at_save);
  bot_fight(restored, 60 * 120);
  REQUIRE(restored.phase() == ArpgPhase::Won);
  REQUIRE(restored.state_hash() == hash_final);

  std::string corrupt = save;
  corrupt[corrupt.size() / 2] ^= 0x01;
  const auto before = restored.state_hash();
  REQUIRE(!restored.load_save(corrupt).ok());
  REQUIRE(restored.state_hash() == before);
  REQUIRE(!restored.load_save("not a save").ok());
  REQUIRE(restored.state_hash() == before);
}

TEST_CASE("b11 arpg carrier build evidence loops",
          "[framework][b11]") {
  auto s = make_session();
  bot_fight(s, 60 * 120);
  REQUIRE(s.phase() == ArpgPhase::Won);
  const std::string evidence = s.evidence_summary();
  REQUIRE(evidence.find("arpg carrier") != std::string::npos);
  REQUIRE(evidence.find("phase=won") != std::string::npos);
  REQUIRE(evidence.find("state_hash=") != std::string::npos);

  TemplateRegistry registry;
  std::string dup;
  RegisteredTemplate entry;
  entry.manifest.name = "arpg_carrier";
  entry.manifest.template_class = TemplateClass::Arpg;
  entry.manifest.depth_tier =
      adjudicated_depth_tier(TemplateClass::Arpg);
  entry.manifest.entry_scene = "scenes/main.wfscene";
  entry.manifest.save_schema_version = 1;
  entry.manifest.requirements = {{SharedInterface::Assets, {1, 0}},
                                 {SharedInterface::TemplateMetadata,
                                  {1, 0}}};
  entry.design = DesignTemplate::Anime;
  entry.copy.content_hash = content_hash_hex("arpg content v1");
  entry.copy.migration_id =
      make_migration_id("", entry.copy.content_hash);
  entry.loops = {true, true, true, true, true};
  REQUIRE(registry.register_template(entry, &dup).ok());
  REQUIRE(registry.check_deliverable("arpg_carrier").ok());

  TemplateRegistry incomplete;
  entry.manifest.name = "arpg_partial";
  entry.loops = {true, true, false, true, true};
  REQUIRE(incomplete.register_template(entry, &dup).ok());
  auto gate = incomplete.check_deliverable("arpg_partial");
  REQUIRE(!gate.ok());
  REQUIRE(gate.error().message.find("save") != std::string::npos);
}
