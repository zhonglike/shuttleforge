// WF-M7-002 / WF-M7-009 closure evidence additions
// (WF-M7-BATCH2-REVIEW-001). Remaining gaps registered in
// M7_BATCH3_REPORT: 009 four-material rendering evidence
// (renderer-side) and Win32 visible-window acceptance
// NOT VERIFIED.

#include "catch_amalgamated.hpp"

#include <cmath>
#include <string>
#include <vector>

#include "weftforge/framework/logic.h"
#include "weftforge/framework/template_infra.h"
#include "weftforge/framework/ui_foundation.h"
#include "weftforge/framework/ui_ledger.h"

namespace fw = wf::framework;

namespace {
fw::LogicWorld make_world() {
  fw::LogicWorld world;
  REQUIRE(world.register_component(
      {"health",
       {{"hp", fw::LogicFieldType::F64, 100.0},
        {"alive", fw::LogicFieldType::Bool, true}}}).ok());
  REQUIRE(world.register_component(
      {"score", {{"points", fw::LogicFieldType::I64, std::int64_t{0}}}}).ok());
  return world;
}
}  // namespace

TEST_CASE("logic evidence: generation expiry/destroy/reuse/cross-generation",
          "[framework][m7][logic][evidence]") {
  fw::LogicWorld world = make_world();
  fw::EntityId a = world.create_entity();
  REQUIRE(world.add_component(a, "health").ok());
  REQUIRE(world.destroy_entity(a).ok());
  REQUIRE(!world.destroy_entity(a).ok());       // double destroy named
  REQUIRE(!world.alive(a));
  fw::EntityId b = world.create_entity();       // slot reuse
  REQUIRE(b.index == a.index);
  REQUIRE(b.generation == a.generation + 1);
  REQUIRE(!world.alive(a));                     // cross-generation stale
  REQUIRE(!world.set_field(a, "health", "hp", 1.0).ok());
  REQUIRE(world.add_component(b, "health").ok());
  REQUIRE(std::get<double>(world.get_field(b, "health", "hp").value()) ==
          100.0);  // fresh defaults, no aliasing of destroyed state
  // Several generations deep: only the latest handle lives.
  fw::EntityId handles[4] = {b, {}, {}, {}};
  for (int i = 1; i < 4; ++i) {
    REQUIRE(world.destroy_entity(handles[i - 1]).ok());
    handles[i] = world.create_entity();
  }
  for (int i = 0; i < 3; ++i) REQUIRE(!world.alive(handles[i]));
  REQUIRE(world.alive(handles[3]));
}

TEST_CASE("logic evidence: rule determinism and save compatibility matrix",
          "[framework][m7][logic][evidence]") {
  auto build = [] {
    fw::LogicWorld world = make_world();
    fw::LogicRule rule;
    rule.name = "death";
    rule.component = "health";
    rule.field = "hp";
    rule.op = fw::RuleOp::LessEq;
    rule.threshold = 0.0;
    rule.actions = {{fw::RuleAction::Kind::SetField, "health", "alive", false, ""},
                    {fw::RuleAction::Kind::EmitEvent, "", "", 0.0, "died"}};
    REQUIRE(world.add_rule(rule).ok());
    for (int i = 0; i < 5; ++i) {
      fw::EntityId e = world.create_entity();
      REQUIRE(world.add_component(e, "health").ok());
      REQUIRE(world.set_field(e, "health", "hp", 10.0 * (i - 2)).ok());
    }
    return world;
  };
  fw::LogicWorld w1 = build();
  fw::LogicWorld w2 = build();
  auto events1 = w1.evaluate_rules();
  auto events2 = w2.evaluate_rules();
  REQUIRE(events1.size() == events2.size());
  REQUIRE(events1.size() == 3);  // hp -20, -10, 0
  REQUIRE(w1.serialize() == w2.serialize());  // deterministic

  // Compatibility matrix: each corruption named, live state
  // untouched on failure.
  const std::string good = w1.serialize();
  fw::LogicWorld target = make_world();
  REQUIRE(target.deserialize(good).ok());
  REQUIRE(target.serialize() == good);
  auto rejected = [&](const std::string& text) {
    fw::LogicWorld probe = make_world();
    REQUIRE(probe.deserialize(good).ok());
    REQUIRE(!probe.deserialize(text).ok());
    REQUIRE(probe.serialize() == good);  // no half-replace
  };
  rejected("wf_logic_save 99\nend\n");                    // future version
  rejected("nonsense\nend\n");                            // bad header
  rejected(good.substr(0, good.size() - 4));              // truncated
  std::string unknown_component = good;
  unknown_component.replace(unknown_component.find("health"), 6, "mana_x");
  rejected(unknown_component);
  std::string unknown_field = good;
  unknown_field.replace(unknown_field.find("field hp"), 8, "field mp");
  rejected(unknown_field);
  // Schema migration: save predating a field loads with the
  // registered default for the missing field.
  fw::LogicWorld migrated = make_world();
  REQUIRE(migrated.deserialize(
      "wf_logic_save 1\nentity 0 0\ncomponent health\nfield hp f:42\nend\n")
              .ok());
  auto alive = migrated.get_field({0, 0}, "health", "alive");
  REQUIRE(alive.ok());
  REQUIRE(std::get<bool>(alive.value()) == true);  // default filled
}

TEST_CASE("logic evidence: one template path manifest->registry->world",
          "[framework][m7][logic][evidence]") {
  // 001 interface integration + template path: manifest
  // parses, validates against frozen contracts, registers
  // with Q11 record, and its logic world runs a save loop.
  auto manifest = fw::parse_template_manifest(
      "name = evidence_gal\n"
      "class = gal_vn\n"
      "depth_tier = deep\n"
      "entry_scene = scenes/main.wfscene\n"
      "save_schema_version = 1\n"
      "requires = assets>=1.0\n"
      "requires = save>=1.0\n"
      "requires = template_metadata>=1.0\n");
  REQUIRE(manifest.ok());
  fw::TemplateRegistry registry;
  fw::RegisteredTemplate entry;
  entry.manifest = manifest.value();
  entry.design = fw::DesignTemplate::Anime;
  entry.copy.content_hash = fw::content_hash_hex("evidence_gal content");
  entry.loops = {true, true, true, true, true};
  std::string dup;
  REQUIRE(registry.register_template(entry, &dup).ok());
  REQUIRE(registry.check_deliverable("evidence_gal").ok());

  fw::LogicWorld world = make_world();
  fw::EntityId hero = world.create_entity();
  REQUIRE(world.add_component(hero, "score").ok());
  REQUIRE(world.set_field(hero, "score", "points", std::int64_t{7}).ok());
  fw::LogicWorld loaded = make_world();
  REQUIRE(loaded.deserialize(world.serialize()).ok());
  REQUIRE(std::get<std::int64_t>(
              loaded.get_field(hero, "score", "points").value()) == 7);
}

TEST_CASE("ui evidence: contrast automation sweep and four materials",
          "[framework][m7][ui][evidence]") {
  // Contrast: enforced foreground meets AA floor across a
  // background luminance sweep, or named failure.
  int enforced = 0, named_failures = 0;
  for (int i = 0; i <= 20; ++i) {
    const float v = static_cast<float>(i) / 20.0f;
    fw::UiColor bg{v, v, v, 1};
    auto fg = fw::enforce_text_contrast({0.5f, 0.5f, 0.5f, 1}, bg, 4.5f);
    if (fg.ok()) {
      REQUIRE(fw::ui_contrast_ratio(fg.value(), bg) >= 4.5f - 1e-4f);
      ++enforced;
    } else {
      ++named_failures;
    }
  }
  REQUIRE(enforced > 0);
  // Four Q3 materials validate; glass opaque+no-blur warns.
  for (fw::UiMaterialKind kind :
       {fw::UiMaterialKind::Glass, fw::UiMaterialKind::Metal,
        fw::UiMaterialKind::Paper, fw::UiMaterialKind::Flat}) {
    fw::UiMaterial material;
    material.kind = kind;
    material.opacity = kind == fw::UiMaterialKind::Glass ? 0.6f : 1.0f;
    material.blur_radius_px = kind == fw::UiMaterialKind::Glass ? 12.0f : 0.0f;
    std::string warning;
    REQUIRE(fw::validate_ui_material(material, &warning).ok());
    REQUIRE(warning.empty());
  }
  fw::UiMaterial flat_glass;
  flat_glass.kind = fw::UiMaterialKind::Glass;
  std::string warning;
  REQUIRE(fw::validate_ui_material(flat_glass, &warning).ok());
  REQUIRE(!warning.empty());
  fw::UiMaterial invalid;
  invalid.opacity = 2.0f;
  REQUIRE(!fw::validate_ui_material(invalid, &warning).ok());
}

TEST_CASE("ui evidence: focus scenarios and input-family consistency",
          "[framework][m7][ui][evidence]") {
  auto make_nav = [] {
    fw::UiFocusNavigator nav;
    REQUIRE(nav.add_item({"a", {0, 0, 100, 40}, true}).ok());
    REQUIRE(nav.add_item({"b", {120, 0, 100, 40}, true}).ok());
    REQUIRE(nav.add_item({"c", {0, 60, 100, 40}, false}).ok());  // disabled
    REQUIRE(nav.add_item({"d", {120, 60, 100, 40}, true}).ok());
    REQUIRE(nav.set_focus("a").ok());
    return nav;
  };
  // Keyboard arrows and gamepad d-pad share one model:
  // same direction sequence -> same focus trace.
  fw::UiFocusNavigator keyboard = make_nav();
  fw::UiFocusNavigator gamepad = make_nav();
  const fw::UiNavDirection sequence[] = {fw::UiNavDirection::Right,
                                         fw::UiNavDirection::Down,
                                         fw::UiNavDirection::Left,
                                         fw::UiNavDirection::Next,
                                         fw::UiNavDirection::Previous};
  for (fw::UiNavDirection direction : sequence) {
    REQUIRE(keyboard.move(direction) == gamepad.move(direction));
    REQUIRE(keyboard.focused_id() != "c");  // disabled never focused
  }
  // Directional move with no candidate: focus unchanged.
  fw::UiFocusNavigator nav = make_nav();
  REQUIRE(nav.move(fw::UiNavDirection::Left).empty());
  REQUIRE(nav.focused_id() == "a");
  REQUIRE(!nav.set_focus("c").ok());  // disabled named rejection
}

TEST_CASE("ui evidence: ledger/meter consistency, scale and resolution",
          "[framework][m7][ui][evidence]") {
  fw::UiCostMeter meter;
  fw::UiLedger ledger;
  for (int frame = 0; frame < 50; ++frame) {
    meter.record_frame(2.0, 1.0);  // ms, over caller budget
    std::array<double, fw::kUiCostCategoryCount> costs{};
    costs[0] = 2000000.0;  // same 2 ms in ns
    ledger.record_frame(costs, 1000000.0);
  }
  REQUIRE(meter.over_limit_frames == 50);
  REQUIRE(ledger.over_limit_count(fw::UiCostCategory::Layout) == 50);
  REQUIRE(ledger.stats(fw::UiCostCategory::Layout).mean_ns() ==
          Catch::Approx(meter.mean_ms() * 1e6));

  // Layout quality independent of world tier by
  // construction (no tier input); verify scale/resolution
  // behavior: anchor fractions track parent, offsets scale.
  fw::UiAnchorLayout layout;
  layout.anchor_min_x = layout.anchor_max_x = 0.5f;
  layout.offset_min_x = -100;
  layout.offset_max_x = 100;
  layout.min_w = 80;
  for (fw::UiRect parent :
       {fw::UiRect{0, 0, 1280, 720}, fw::UiRect{0, 0, 1920, 1080},
        fw::UiRect{0, 0, 3840, 2160}}) {
    auto rect = fw::resolve_anchor_layout(parent, layout, 1.0f);
    REQUIRE(rect.ok());
    REQUIRE(rect.value().center_x() == Catch::Approx(parent.w / 2));
    REQUIRE(rect.value().w == Catch::Approx(200.0f));
  }
  auto scaled = fw::resolve_anchor_layout({0, 0, 1920, 1080}, layout, 2.0f);
  REQUIRE(scaled.ok());
  REQUIRE(scaled.value().w == Catch::Approx(400.0f));
}
