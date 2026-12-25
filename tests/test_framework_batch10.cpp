// WF-M7 batch10: B10-01 platformer_2d runtime carrier
// five-loop evidence, B10-02 temp-dir lifecycle, B10-03
// seven design-template 56-item matrix (7 templates x 8
// checks, each asserted per template; runtime skin carrier
// remains NOT VERIFIED and is not claimed by these checks).
#include "catch_amalgamated.hpp"

#include <filesystem>
#include <string>
#include <vector>

#include "weftforge/core/filesystem.h"
#include "weftforge/framework/platformer2d.h"
#include "weftforge/framework/template_infra.h"

using namespace wf::framework;
namespace {
Platformer2dSession make_session() {
  auto s = Platformer2dSession::create(platformer2d_default_level());
  REQUIRE(s.ok());
  return s.value();
}
void drive_to_win(Platformer2dSession& s) {
  for (int i = 0; i < 60 * 60 && s.phase() == Platformer2dPhase::Playing;
       ++i)
    REQUIRE(s.frame(1.0, i % 90 == 0).ok());
}
RegisteredTemplate make_entry(const std::string& name, TemplateClass cls,
                              DesignTemplate design,
                              FiveLoopEvidence loops) {
  RegisteredTemplate entry;
  entry.manifest.name = name;
  entry.manifest.template_class = cls;
  entry.manifest.depth_tier = adjudicated_depth_tier(cls);
  entry.manifest.entry_scene = "scenes/main.wfscene";
  entry.manifest.save_schema_version = 1;
  entry.manifest.requirements = {{SharedInterface::Assets, {1, 0}},
                                 {SharedInterface::TemplateMetadata, {1, 0}}};
  entry.design = design;
  entry.copy.content_hash = content_hash_hex(name + " content v1");
  entry.copy.migration_id = make_migration_id("", entry.copy.content_hash);
  entry.loops = loops;
  return entry;
}
}  // namespace

// B10-01 L1 playable: carrier session (not test-local
// level code) — idle does not win, input wins, terminal
// sticky, lose path, restart.
TEST_CASE("b10 platformer2d carrier playable loop",
          "[framework][b10]") {
  auto idle = make_session();
  for (int i = 0; i < 600; ++i) REQUIRE(idle.frame(0.0, false).ok());
  REQUIRE(idle.phase() == Platformer2dPhase::Playing);
  REQUIRE(idle.player_state().x < 3.0);

  auto s = make_session();
  drive_to_win(s);
  REQUIRE(s.phase() == Platformer2dPhase::Won);
  REQUIRE(s.player_state().x >= 18.0);
  REQUIRE(s.steps() > 60);
  const double x_won = s.player_state().x;
  for (int i = 0; i < 60; ++i) REQUIRE(s.frame(1.0, true).ok());
  REQUIRE(s.player_state().x == x_won);  // sticky terminal

  auto fall = make_session();
  for (int i = 0; i < 60 * 30 && fall.phase() == Platformer2dPhase::Playing;
       ++i)
    REQUIRE(fall.frame(-1.0, false).ok());
  REQUIRE(fall.phase() == Platformer2dPhase::Lost);

  REQUIRE(s.restart().ok());
  REQUIRE(s.phase() == Platformer2dPhase::Playing);
  REQUIRE(s.steps() == 0);
  REQUIRE(s.player_state().x == 1.0);

  // Illegal input: named rejection, state untouched.
  const auto hash = s.state_hash();
  REQUIRE(!s.frame(2.0, false).ok());
  REQUIRE(s.state_hash() == hash);
  // Illegal level: named rejection at create.
  auto bad = platformer2d_default_level();
  bad.solids.clear();
  REQUIRE(!Platformer2dSession::create(bad).ok());
}

// B10-01 L2 editable: config edit changes behavior;
// illegal edit rejected with running config retained.
TEST_CASE("b10 platformer2d carrier editable loop",
          "[framework][b10]") {
  auto jump_height = [](double jump_impulse) {
    auto s = make_session();
    Platformer2dConfig cfg = s.config();
    cfg.jump_impulse = jump_impulse;
    REQUIRE(s.apply_config_edit(cfg).ok());
    double peak = 0.0;
    REQUIRE(s.frame(0.0, true).ok());
    for (int i = 0; i < 240; ++i) {
      REQUIRE(s.frame(0.0, false).ok());
      peak = std::max(peak, s.player_state().y);
    }
    return peak;
  };
  REQUIRE(jump_height(5.0) > jump_height(2.0) + 0.3);

  auto s = make_session();
  Platformer2dConfig illegal = s.config();
  illegal.gravity_y = 1.0;  // upward gravity
  REQUIRE(!s.apply_config_edit(illegal).ok());
  REQUIRE(s.config().gravity_y == -9.81);  // no half-commit

  // Gravity edit mid-session preserves player position.
  for (int i = 0; i < 120; ++i) REQUIRE(s.frame(1.0, false).ok());
  const double x_before = s.player_state().x;
  Platformer2dConfig moon = s.config();
  moon.gravity_y = -1.62;
  REQUIRE(s.apply_config_edit(moon).ok());
  REQUIRE(s.player_state().x == x_before);
  REQUIRE(s.config().gravity_y == -1.62);
}

// B10-01 L3 save: round-trip continues identically;
// corrupt save named rejection, live session untouched.
TEST_CASE("b10 platformer2d carrier save loop", "[framework][b10]") {
  auto s = make_session();
  for (int i = 0; i < 300; ++i) REQUIRE(s.frame(1.0, i % 90 == 0).ok());
  const std::string save = s.serialize_save();
  const auto hash_at_save = s.state_hash();
  const auto steps_at_save = s.steps();

  // Continue the original; record where it ends up.
  for (int i = 0; i < 300; ++i) REQUIRE(s.frame(1.0, i % 90 == 0).ok());
  const auto hash_continued = s.state_hash();

  // Fresh session loads the save and continues identically.
  auto restored = make_session();
  REQUIRE(restored.load_save(save).ok());
  REQUIRE(restored.state_hash() == hash_at_save);
  REQUIRE(restored.steps() == steps_at_save);
  for (int i = 0; i < 300; ++i)
    REQUIRE(restored.frame(1.0, i % 90 == 0).ok());
  REQUIRE(restored.state_hash() == hash_continued);

  // Corruption: named rejection, session untouched.
  std::string corrupt = save;
  corrupt[corrupt.size() / 2] ^= 0x01;
  const auto before = restored.state_hash();
  REQUIRE(!restored.load_save(corrupt).ok());
  REQUIRE(restored.state_hash() == before);
  REQUIRE(!restored.load_save("not a save").ok());
  REQUIRE(restored.state_hash() == before);
}

// B10-01 L4 build + L5 evidence: template registration
// with all five loops backed by the carrier evidence
// above; deliverable gate passes only with complete
// loops; evidence summary is auditable text.
TEST_CASE("b10 platformer2d carrier build evidence loops",
          "[framework][b10]") {
  auto s = make_session();
  drive_to_win(s);
  REQUIRE(s.phase() == Platformer2dPhase::Won);
  const std::string evidence = s.evidence_summary();
  REQUIRE(evidence.find("platformer_2d carrier") != std::string::npos);
  REQUIRE(evidence.find("phase=won") != std::string::npos);
  REQUIRE(evidence.find("state_hash=") != std::string::npos);

  TemplateRegistry registry;
  std::string dup;
  auto entry = make_entry("platformer_2d_carrier",
                          TemplateClass::Platformer2d,
                          DesignTemplate::RetroPixel,
                          {true, true, true, true, true});
  REQUIRE(registry.register_template(entry, &dup).ok());
  REQUIRE(registry.check_deliverable("platformer_2d_carrier").ok());

  // Same class without save evidence: gate names the gap.
  TemplateRegistry incomplete;
  auto partial = make_entry("platformer_2d_partial",
                            TemplateClass::Platformer2d,
                            DesignTemplate::RetroPixel,
                            {true, true, false, true, true});
  REQUIRE(incomplete.register_template(partial, &dup).ok());
  auto gate = incomplete.check_deliverable("platformer_2d_partial");
  REQUIRE(!gate.ok());
  REQUIRE(gate.error().message.find("save") != std::string::npos);
}

// B10-02: temp directories are registered for exit
// cleanup at creation (source fix; repeat-run proof is
// the batch10 evidence script counting /tmp before/after
// full test runs).
TEST_CASE("b10 temp directory registered for cleanup",
          "[framework][b10]") {
  const std::size_t before = wf::fs::temp_directories_registered();
  auto dir = wf::fs::make_temp_directory("wf_b10_lifecycle");
  REQUIRE(dir.ok());
  REQUIRE(std::filesystem::is_directory(dir.value()));
  // Registered unless WF_KEEP_TEMP_DIRS=1 debugging opt-out.
  const char* keep = std::getenv("WF_KEEP_TEMP_DIRS");
  if (keep == nullptr || keep[0] != '1')
    REQUIRE(wf::fs::temp_directories_registered() == before + 1);
}

// B10-03: 56-item matrix = 7 design templates x 8 checks.
// Each check asserted per template (no sampling):
//  1 name round-trip  2 Q12 depth tier  3 registration
//  4 coverage listing 5 edit transaction (manifest text)
//  6 illegal edit named rejection + no half-commit
//  7 deliverable gate pass with complete loops
//  8 incomplete loops named rejection naming missing loop
// Runtime skin carrier (load/switch/fallback rendering)
// is NOT among these checks and stays NOT VERIFIED.
TEST_CASE("b10 design template 56 item matrix", "[framework][b10]") {
  const DesignTemplate all[7] = {
      DesignTemplate::Anime,   DesignTemplate::Modern,
      DesignTemplate::SciFi,   DesignTemplate::Military,
      DesignTemplate::Horror,  DesignTemplate::RetroPixel,
      DesignTemplate::CinematicMinimal};
  int items = 0;
  for (int i = 0; i < 7; ++i) {
    const std::string name = "matrix_" + std::to_string(i);
    // 1: name round-trip
    auto parsed = parse_design_template(to_string(all[i]));
    REQUIRE(parsed.ok());
    REQUIRE(parsed.value() == all[i]);
    ++items;
    // 2: Q12 depth
    REQUIRE(design_template_depth(all[i]) ==
            (i < 3 ? TemplateDepthTier::Deep
                   : TemplateDepthTier::Standard));
    ++items;
    TemplateRegistry registry;
    std::string dup;
    auto entry = make_entry(name, TemplateClass::Platformer2d, all[i],
                            {true, true, true, true, true});
    // 3: registration
    REQUIRE(registry.register_template(entry, &dup).ok());
    REQUIRE(dup.empty());
    ++items;
    // 4: coverage listing contains this design template
    REQUIRE(registry.coverage_text().find(to_string(all[i])) !=
            std::string::npos);
    ++items;
    // 5: edit transaction on the registered manifest
    const std::string before =
        serialize_template_manifest(registry.find(name)->manifest);
    std::string text = before;
    const std::string old_scene = "scenes/main.wfscene";
    text.replace(text.find(old_scene), old_scene.size(),
                 "scenes/edited.wfscene");
    auto edited = parse_template_manifest(text);
    REQUIRE(edited.ok());
    REQUIRE(edited.value().entry_scene == "scenes/edited.wfscene");
    ++items;
    // 6: illegal edit named rejection, registry untouched
    std::string bad = before;
    const std::string class_line =
        std::string("class = ") + to_string(TemplateClass::Platformer2d);
    bad.replace(bad.find(class_line), class_line.size(),
                "class = no_such_class");
    REQUIRE(!parse_template_manifest(bad).ok());
    REQUIRE(serialize_template_manifest(registry.find(name)->manifest) ==
            before);
    ++items;
    // 7: deliverable gate pass with complete loops
    REQUIRE(registry.check_deliverable(name).ok());
    ++items;
    // 8: incomplete loops named rejection
    TemplateRegistry incomplete;
    auto partial = make_entry(name + "_partial",
                              TemplateClass::Platformer2d, all[i],
                              {false, true, false, false, false});
    REQUIRE(incomplete.register_template(partial, &dup).ok());
    auto gate = incomplete.check_deliverable(name + "_partial");
    REQUIRE(!gate.ok());
    REQUIRE(gate.error().message.find("playable") != std::string::npos);
    ++items;
  }
  REQUIRE(items == 56);
}
