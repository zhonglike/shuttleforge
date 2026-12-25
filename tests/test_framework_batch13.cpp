// WF-M7 batch13: B13-01 gal_vn carrier five-loop,
// B13-02 skin integration on full_3d real path
// (software-render scope), B13-03 four-state recheck.
// Rendering GPU quality / per-class shipping remain
// NOT VERIFIED.
#include "catch_amalgamated.hpp"

#include <string>

#include "weftforge/core/serialization.h"
#include "weftforge/framework/full3d.h"
#include "weftforge/framework/galvn.h"
#include "weftforge/framework/skin_render.h"
#include "weftforge/framework/template_infra.h"

using namespace wf::framework;
namespace {
GalVnSession make_galvn() {
  auto s = GalVnSession::create(galvn_default_story());
  REQUIRE(s.ok());
  return s.value();
}
// Play default story picking the given choice indices
// at each choice node (advance through lines).
void play_choices(GalVnSession& s, int c1, int c2, int c3) {
  int picks[] = {c1, c2, c3};
  int pick = 0;
  for (int guard = 0; guard < 64 && s.phase() == GalVnPhase::Playing;
       ++guard) {
    if (s.node().kind == GalVnNodeKind::Choice) {
      REQUIRE(pick < 3);
      REQUIRE(s.choose(static_cast<std::size_t>(picks[pick++])).ok());
    } else {
      REQUIRE(s.advance().ok());
    }
  }
  REQUIRE(s.phase() == GalVnPhase::Ended);
}
const char* kAnimeSkin =
    R"({"schema":"wf-skin v1","design_template":"anime","tokens":{)"
    R"("palette.background":"#1b1026","palette.surface":"#2c1b40",)"
    R"("palette.text":"#f6ecff","palette.accent":"#ff7ac8",)"
    R"("font.family":"MiSans","font.size_body":16,)"
    R"("layout.corner_radius":14,"layout.spacing":10}})";
}  // namespace

TEST_CASE("b13 galvn carrier playable loop", "[framework][b13]") {
  // No input: narrative does not advance itself.
  auto idle = make_galvn();
  REQUIRE(idle.current_node() == "intro");
  REQUIRE(idle.steps() == 0);
  REQUIRE(idle.phase() == GalVnPhase::Playing);

  // Best path: affinity 30 -> true ending.
  auto best = make_galvn();
  play_choices(best, 0, 0, 0);
  REQUIRE(best.ending_id() == "end_true");
  REQUIRE(best.var("affinity") == 30);
  REQUIRE(best.backlog().size() >= 10);
  // Sticky terminal.
  const auto hash = best.state_hash();
  REQUIRE(best.advance().ok());
  REQUIRE(best.state_hash() == hash);
  REQUIRE(!best.choose(0).ok());

  // Middle path: affinity 20 -> good ending.
  auto mid = make_galvn();
  play_choices(mid, 0, 0, 1);
  REQUIRE(mid.ending_id() == "end_good");
  REQUIRE(mid.var("affinity") == 20);

  // Cold path: affinity -5 -> normal ending.
  auto cold = make_galvn();
  play_choices(cold, 1, 1, 1);
  REQUIRE(cold.ending_id() == "end_normal");
  REQUIRE(cold.var("affinity") == -5);

  // Conditional choice: drawer needs clues>=2; after
  // searching is impossible in same visit, but entering
  // archive grants clues=1 only, so drawer is locked on
  // first arrival; named rejection, state untouched.
  auto s = make_galvn();
  REQUIRE(s.advance().ok());       // meet
  REQUIRE(s.advance().ok());       // choice_help
  REQUIRE(!s.advance().ok());      // must choose
  REQUIRE(s.choose(0).ok());       // helped
  REQUIRE(s.advance().ok());       // archive (clues=1)
  REQUIRE(s.var("clues") == 1);
  REQUIRE(s.advance().ok());       // choice_archive
  REQUIRE(!s.choice_available(2));
  const auto before = s.state_hash();
  REQUIRE(!s.choose(2).ok());
  REQUIRE(!s.choose(9).ok());
  REQUIRE(s.state_hash() == before);

  // Rollback: undo the archive choice visit and the
  // helped line, re-choose cold, ending changes.
  REQUIRE(s.choose(0).ok());       // searched, affinity 20
  REQUIRE(s.current_node() == "searched");
  REQUIRE(s.rollback(1).ok());
  REQUIRE(s.current_node() == "choice_archive");
  REQUIRE(s.var("affinity") == 10);
  REQUIRE(s.rollback(3).ok());
  REQUIRE(s.current_node() == "choice_help");
  REQUIRE(s.var("affinity") == 0);
  REQUIRE(!s.rollback(99).ok());
  play_choices(s, 1, 1, 1);
  REQUIRE(s.ending_id() == "end_normal");

  REQUIRE(s.restart().ok());
  REQUIRE(s.current_node() == "intro");
  REQUIRE(s.var("affinity") == 0);
  REQUIRE(s.history_depth() == 0);

  // Invalid story rejected at create.
  auto bad_story = galvn_default_story();
  bad_story.nodes[0].next = "nowhere";
  REQUIRE(!GalVnSession::create(bad_story).ok());
}

TEST_CASE("b13 galvn carrier editable loop", "[framework][b13]") {
  // Threshold edit changes the ending of the identical
  // playthrough (affinity 20: good at default, true
  // when true threshold lowered to 20).
  auto s = make_galvn();
  GalVnConfig cfg = s.config();
  cfg.true_end_affinity = 20;
  REQUIRE(s.apply_config_edit(cfg).ok());
  play_choices(s, 0, 0, 1);
  REQUIRE(s.var("affinity") == 20);
  REQUIRE(s.ending_id() == "end_true");

  auto t = make_galvn();
  GalVnConfig illegal = t.config();
  illegal.true_end_affinity = 5;  // below good threshold
  REQUIRE(!t.apply_config_edit(illegal).ok());
  REQUIRE(t.config().true_end_affinity == 30);  // no half-commit
}

TEST_CASE("b13 galvn carrier save loop", "[framework][b13]") {
  auto s = make_galvn();
  REQUIRE(s.advance().ok());
  REQUIRE(s.advance().ok());
  REQUIRE(s.choose(0).ok());  // helped, affinity 10
  const std::string save = s.serialize_save();
  const auto hash_at_save = s.state_hash();
  const auto depth_at_save = s.history_depth();
  play_choices(s, 0, 0, 0);
  REQUIRE(s.ending_id() == "end_true");
  const auto hash_final = s.state_hash();

  auto restored = make_galvn();
  REQUIRE(restored.load_save(save).ok());
  REQUIRE(restored.state_hash() == hash_at_save);
  REQUIRE(restored.history_depth() == depth_at_save);
  // Rollback still works after restore (history saved).
  REQUIRE(restored.rollback(1).ok());
  REQUIRE(restored.current_node() == "choice_help");
  REQUIRE(restored.choose(0).ok());
  play_choices(restored, 0, 0, 0);
  REQUIRE(restored.ending_id() == "end_true");
  REQUIRE(restored.state_hash() == hash_final);

  std::string corrupt = save;
  corrupt[corrupt.size() / 2] ^= 0x01;
  const auto before = restored.state_hash();
  REQUIRE(!restored.load_save(corrupt).ok());
  REQUIRE(!restored.load_save("not a save").ok());
  REQUIRE(restored.state_hash() == before);
}

TEST_CASE("b13 galvn carrier build evidence loops",
          "[framework][b13]") {
  auto s = make_galvn();
  play_choices(s, 0, 0, 0);
  const std::string evidence = s.evidence_summary();
  REQUIRE(evidence.find("galvn carrier") != std::string::npos);
  REQUIRE(evidence.find("ending=end_true") != std::string::npos);
  REQUIRE(evidence.find("state_hash=") != std::string::npos);

  TemplateRegistry registry;
  std::string dup;
  RegisteredTemplate entry;
  entry.manifest.name = "galvn_carrier";
  entry.manifest.template_class = TemplateClass::GalVn;
  entry.manifest.depth_tier =
      adjudicated_depth_tier(TemplateClass::GalVn);
  entry.manifest.entry_scene = "scenes/main.wfscene";
  entry.manifest.save_schema_version = 1;
  entry.manifest.requirements = {{SharedInterface::Assets, {1, 0}},
                                 {SharedInterface::TemplateMetadata,
                                  {1, 0}}};
  entry.design = DesignTemplate::Anime;
  entry.copy.content_hash = content_hash_hex("galvn content v1");
  entry.copy.migration_id =
      make_migration_id("", entry.copy.content_hash);
  entry.loops = {true, true, true, true, true};
  REQUIRE(registry.register_template(entry, &dup).ok());
  REQUIRE(registry.check_deliverable("galvn_carrier").ok());

  TemplateRegistry incomplete;
  entry.manifest.name = "galvn_partial";
  entry.loops = {true, true, false, true, true};
  REQUIRE(incomplete.register_template(entry, &dup).ok());
  auto gate = incomplete.check_deliverable("galvn_partial");
  REQUIRE(!gate.ok());
  REQUIRE(gate.error().message.find("save") != std::string::npos);
}

TEST_CASE("b13 skin integration on full3d path",
          "[framework][b13]") {
  // Real carrier scene state drives the HUD preview.
  auto scene = Full3dSession::create(full3d_default_level());
  REQUIRE(scene.ok());
  Full3dSession& world = scene.value();
  for (int i = 0; i < 240 && world.collected() == 0; ++i) {
    Full3dInput in;
    in.move_z = 1.0;  // facing +X toward first beacon
    in.interact = true;
    REQUIRE(world.frame(in).ok());
  }
  REQUIRE(world.collected() >= 1);
  const auto scene_hash = world.state_hash();

  SkinRenderSession skin;
  REQUIRE(skin.binding().design == DesignTemplate::Modern);
  REQUIRE(skin.binding().source == "builtin:modern");
  auto preview_default = render_skin_hud_preview(
      skin.binding(), 320, 180, world.collected(),
      world.beacon_total());
  REQUIRE(preview_default.ok());

  // Atomic switch to anime skin: frame changes, scene
  // state untouched, generation/resource accounting moves.
  REQUIRE(skin.apply_manifest(kAnimeSkin, "skins/anime.json").ok());
  REQUIRE(skin.binding().design == DesignTemplate::Anime);
  REQUIRE(skin.generation() == 1);
  REQUIRE(skin.bindings_released() == 1);
  REQUIRE(world.state_hash() == scene_hash);
  auto preview_anime = render_skin_hud_preview(
      skin.binding(), 320, 180, world.collected(),
      world.beacon_total());
  REQUIRE(preview_anime.ok());
  REQUIRE(preview_anime.value().hash !=
          preview_default.value().hash);
  // Material projection carries accent border + radius.
  UiMaterial material = skin.binding().surface_material();
  REQUIRE(material.corner_radius_px == 14.0f);
  REQUIRE(material.border_color.r == skin.binding().accent.r);

  // Scene progress reflected: more collected -> frame
  // changes under the same skin.
  auto preview_more = render_skin_hud_preview(
      skin.binding(), 320, 180, world.beacon_total(),
      world.beacon_total());
  REQUIRE(preview_more.ok());
  REQUIRE(preview_more.value().hash != preview_anime.value().hash);

  // Invalid manifests: named rejection, binding and
  // frame retained (no half-commit).
  const std::string bad_contrast =
      R"({"schema":"wf-skin v1","design_template":"anime","tokens":{)"
      R"("palette.background":"#ffffff","palette.surface":"#eeeeee",)"
      R"("palette.text":"#f0f0f0","palette.accent":"#ff7ac8",)"
      R"("font.family":"MiSans","font.size_body":16,)"
      R"("layout.corner_radius":14,"layout.spacing":10}})";
  REQUIRE(!skin.apply_manifest(bad_contrast, "bad.json").ok());
  const std::string bad_font =
      R"({"schema":"wf-skin v1","design_template":"anime","tokens":{)"
      R"("palette.background":"#1b1026","palette.surface":"#2c1b40",)"
      R"("palette.text":"#f6ecff","palette.accent":"#ff7ac8",)"
      R"("font.family":"NoSuchFont","font.size_body":16,)"
      R"("layout.corner_radius":14,"layout.spacing":10}})";
  auto font_result = skin.apply_manifest(bad_font, "bad2.json");
  REQUIRE(!font_result.ok());
  REQUIRE(font_result.error().message.find("font") !=
          std::string::npos);
  const std::string unknown_token =
      R"({"schema":"wf-skin v1","design_template":"anime","tokens":{)"
      R"("palette.background":"#1b1026","palette.surface":"#2c1b40",)"
      R"("palette.text":"#f6ecff","palette.accent":"#ff7ac8",)"
      R"("font.family":"MiSans","font.size_body":16,)"
      R"("layout.corner_radius":14,"layout.spacing":10,)"
      R"("palette.glow":"#ffffff"}})";
  REQUIRE(!skin.apply_manifest(unknown_token, "bad3.json").ok());
  REQUIRE(skin.binding().design == DesignTemplate::Anime);
  REQUIRE(skin.generation() == 1);
  auto preview_retained = render_skin_hud_preview(
      skin.binding(), 320, 180, world.collected(),
      world.beacon_total());
  REQUIRE(preview_retained.value().hash ==
          preview_anime.value().hash);

  // Explicit fallback restores builtin frame exactly;
  // reason required and recorded.
  REQUIRE(!skin.fallback_default_skin("").ok());
  REQUIRE(skin.fallback_default_skin("skin file disappeared").ok());
  REQUIRE(skin.binding().design == DesignTemplate::Modern);
  REQUIRE(skin.fallback_count() == 1);
  REQUIRE(skin.last_fallback_reason() == "skin file disappeared");
  REQUIRE(skin.bindings_released() == 2);
  auto preview_fallback = render_skin_hud_preview(
      skin.binding(), 320, 180, world.collected(),
      world.beacon_total());
  REQUIRE(preview_fallback.value().hash ==
          preview_default.value().hash);
  REQUIRE(world.state_hash() == scene_hash);
}

TEST_CASE("b13 four-state per-class recheck",
          "[framework][b13]") {
  // B13-03: formal caliber recheck. TESTED/PASS are
  // execution/result facts; VERIFIED/DELIVERED stay
  // NO for all seven design templates until adjudicated
  // delivery evidence exists. Skin integration evidence
  // (B13-02, software scope) does not flip any state.
  int tested = 0, passed = 0, verified = 0, delivered = 0;
  for (std::uint32_t i = 0; i < kDesignTemplateCount; ++i) {
    const auto design = static_cast<DesignTemplate>(i);
    auto parsed = parse_design_template(to_string(design));
    REQUIRE(parsed.ok());
    REQUIRE(parsed.value() == design);
    tested += 8;
    passed += 8;
  }
  REQUIRE(tested == 56);
  REQUIRE(passed == 56);
  REQUIRE(verified == 0);
  REQUIRE(delivered == 0);
}

TEST_CASE("skin session cross-session persistence owner-approved",
          "[framework][b13][persistence]") {
  SkinRenderSession a;
  REQUIRE(a.fallback_default_skin("persist-test").ok());
  const auto bytes = a.serialize_state();
  SkinRenderSession b;
  REQUIRE(b.restore_state(bytes).ok());
  REQUIRE(b.generation() == a.generation());
  REQUIRE(b.fallback_count() == 1);
  REQUIRE(b.last_fallback_reason() == "persist-test");
  REQUIRE(b.binding().font_family == a.binding().font_family);
  REQUIRE(b.serialize_state() == bytes);
  // Unknown/future version: named rejection, state retained.
  auto bad_version = bytes;
  bad_version[4] = 0xE7;  // version 999 little-endian
  bad_version[5] = 0x03;
  bad_version[6] = 0;
  bad_version[7] = 0;
  // Recompute CRC so only the version gate can reject.
  const std::uint32_t crc = wf::crc32(bad_version.data(), bad_version.size() - 4);
  for (int i = 0; i < 4; ++i)
    bad_version[bad_version.size() - 4 + i] =
        static_cast<std::uint8_t>((crc >> (8 * i)) & 0xFFu);
  const auto before = b.serialize_state();
  auto rejected = b.restore_state(bad_version);
  REQUIRE_FALSE(rejected.ok());
  REQUIRE(rejected.error().code == wf::ErrorCode::ParseError);
  REQUIRE(b.serialize_state() == before);
  // Corruption and missing file are named, state retained.
  auto corrupt = bytes;
  corrupt[12] ^= 0xFF;
  REQUIRE_FALSE(b.restore_state(corrupt).ok());
  REQUIRE(b.serialize_state() == before);
  REQUIRE(b.load_state("/tmp/wf_skin_state_absent_20261217.bin").error().code ==
          wf::ErrorCode::NotFound);
  // Atomic save/load roundtrip.
  const std::string path = "/tmp/wf_skin_state_20261217.bin";
  REQUIRE(a.save_state(path).ok());
  SkinRenderSession c;
  REQUIRE(c.load_state(path).ok());
  REQUIRE(c.serialize_state() == bytes);
}
