// WF-M7-002 logic layer + WF-M7-009 UI foundation tests.
// Real workflows, headless (no Win32 visible-window claim).

#include "catch_amalgamated.hpp"

#include <cmath>

#include "weftforge/framework/logic.h"
#include "weftforge/framework/ui_foundation.h"

namespace fw = wf::framework;

namespace {
fw::LogicWorld make_world() {
  fw::LogicWorld world;
  REQUIRE(world.register_component(
      {"health",
       {{"hp", fw::LogicFieldType::F64, 100.0},
        {"alive", fw::LogicFieldType::Bool, true}}}).ok());
  REQUIRE(world.register_component(
      {"inventory",
       {{"gold", fw::LogicFieldType::I64, std::int64_t{0}},
        {"title", fw::LogicFieldType::String, std::string("none")}}}).ok());
  return world;
}
}  // namespace

TEST_CASE("logic: schema registration named rejections", "[framework][m7][logic]") {
  fw::LogicWorld world = make_world();
  REQUIRE(!world.register_component({"health", {}}).ok());  // duplicate
  REQUIRE(!world.register_component(
      {"bad", {{"x", fw::LogicFieldType::F64, std::int64_t{1}}}}).ok());
  REQUIRE(!world.register_component(
      {"bad2",
       {{"x", fw::LogicFieldType::F64, 1.0}, {"x", fw::LogicFieldType::F64, 2.0}}}).ok());
  REQUIRE(world.component_schema_count() == 2);
}

TEST_CASE("logic: entity lifecycle, stale handle rejection", "[framework][m7][logic]") {
  fw::LogicWorld world = make_world();
  fw::EntityId hero = world.create_entity();
  REQUIRE(world.add_component(hero, "health").ok());
  REQUIRE(!world.add_component(hero, "health").ok());       // duplicate instance
  REQUIRE(!world.add_component(hero, "nope").ok());         // unknown schema
  auto hp = world.get_field(hero, "health", "hp");
  REQUIRE(hp.ok());
  REQUIRE(std::get<double>(hp.value()) == 100.0);           // default applied
  REQUIRE(world.set_field(hero, "health", "hp", 42.5).ok());
  REQUIRE(!world.set_field(hero, "health", "hp", std::int64_t{1}).ok());  // type
  REQUIRE(!world.set_field(hero, "health", "mana", 1.0).ok());            // field
  REQUIRE(world.destroy_entity(hero).ok());
  REQUIRE(!world.alive(hero));
  REQUIRE(!world.get_field(hero, "health", "hp").ok());     // stale, named
  fw::EntityId reused = world.create_entity();              // slot reused
  REQUIRE(reused.index == hero.index);
  REQUIRE(reused.generation != hero.generation);
  REQUIRE(!world.alive(hero));                              // old handle stays stale
  REQUIRE(world.entity_count() == 1);
}

TEST_CASE("logic: query + data-driven rules deterministic", "[framework][m7][logic]") {
  fw::LogicWorld world = make_world();
  fw::EntityId a = world.create_entity();
  fw::EntityId b = world.create_entity();
  fw::EntityId c = world.create_entity();
  for (auto e : {a, b}) {
    REQUIRE(world.add_component(e, "health").ok());
    REQUIRE(world.add_component(e, "inventory").ok());
  }
  REQUIRE(world.add_component(c, "health").ok());
  REQUIRE(world.query({"health", "inventory"}).size() == 2);
  REQUIRE(world.query({"health"}).size() == 3);

  fw::LogicRule death;
  death.name = "death_drop";
  death.component = "health";
  death.field = "hp";
  death.op = fw::RuleOp::LessEq;
  death.threshold = 0.0;
  death.actions = {
      {fw::RuleAction::Kind::SetField, "health", "alive", false, ""},
      {fw::RuleAction::Kind::AddField, "inventory", "gold", std::int64_t{25}, ""},
      {fw::RuleAction::Kind::EmitEvent, "", "", 0.0, "entity_died"},
  };
  REQUIRE(world.add_rule(death).ok());
  fw::LogicRule bad = death;
  bad.name = "bad";
  bad.field = "mana";
  REQUIRE(!world.add_rule(bad).ok());  // unknown field rejected at registration

  REQUIRE(world.set_field(a, "health", "hp", -5.0).ok());
  REQUIRE(world.set_field(c, "health", "hp", 0.0).ok());  // no inventory: gold skipped
  auto events = world.evaluate_rules();
  REQUIRE(events.size() == 2);
  REQUIRE(events[0].entity == a);  // index order
  REQUIRE(events[1].entity == c);
  REQUIRE(std::get<bool>(world.get_field(a, "health", "alive").value()) == false);
  REQUIRE(std::get<std::int64_t>(world.get_field(a, "inventory", "gold").value()) == 25);
  REQUIRE(std::get<std::int64_t>(world.get_field(b, "inventory", "gold").value()) == 0);
  REQUIRE(world.drain_events().size() == 2);
  REQUIRE(world.drain_events().empty());
}

TEST_CASE("logic: save roundtrip + corrupt save named rejection",
          "[framework][m7][logic]") {
  fw::LogicWorld world = make_world();
  fw::EntityId hero = world.create_entity();
  REQUIRE(world.add_component(hero, "health").ok());
  REQUIRE(world.add_component(hero, "inventory").ok());
  REQUIRE(world.set_field(hero, "health", "hp", 33.25).ok());
  REQUIRE(world.set_field(hero, "inventory", "title", std::string("a \"quoted\" \\ title\nline")).ok());
  const std::string saved = world.serialize();

  fw::LogicWorld loaded = make_world();
  REQUIRE(loaded.deserialize(saved).ok());
  REQUIRE(loaded.entity_count() == 1);
  auto found = loaded.query({"health"});
  REQUIRE(found.size() == 1);
  REQUIRE(std::get<double>(loaded.get_field(found[0], "health", "hp").value()) == 33.25);
  REQUIRE(std::get<std::string>(loaded.get_field(found[0], "inventory", "title").value()) ==
          "a \"quoted\" \\ title\nline");
  REQUIRE(loaded.serialize() == saved);  // byte-stable roundtrip

  // Corrupt inputs: named rejection, live state untouched.
  REQUIRE(!loaded.deserialize("wf_logic_save 99\nend\n").ok());
  REQUIRE(!loaded.deserialize("wf_logic_save 1\nentity 0 0\ncomponent nope\nend\n").ok());
  REQUIRE(!loaded.deserialize("wf_logic_save 1\nentity 0 0\n").ok());  // truncated
  REQUIRE(loaded.entity_count() == 1);
  REQUIRE(loaded.serialize() == saved);
}

TEST_CASE("ui: material validation + contrast math", "[framework][m7][ui]") {
  std::string warning;
  fw::UiMaterial glass;
  glass.kind = fw::UiMaterialKind::Glass;
  glass.opacity = 0.6f;
  glass.blur_radius_px = 18;
  glass.corner_radius_px = 12;
  REQUIRE(fw::validate_ui_material(glass, &warning).ok());
  REQUIRE(warning.empty());
  fw::UiMaterial fake_glass;
  fake_glass.kind = fw::UiMaterialKind::Glass;
  REQUIRE(fw::validate_ui_material(fake_glass, &warning).ok());
  REQUIRE(!warning.empty());
  fw::UiMaterial bad;
  bad.blur_radius_px = 4;  // flat + blur: rejected
  REQUIRE(!fw::validate_ui_material(bad, nullptr).ok());
  bad.blur_radius_px = 0;
  bad.opacity = 1.5f;
  REQUIRE(!fw::validate_ui_material(bad, nullptr).ok());

  REQUIRE(fw::ui_contrast_ratio({0, 0, 0, 1}, {1, 1, 1, 1}) == Catch::Approx(21.0f).epsilon(0.01));
  REQUIRE(fw::ui_contrast_ratio({0.5f, 0.5f, 0.5f, 1}, {0.5f, 0.5f, 0.5f, 1}) ==
          Catch::Approx(1.0f));
  auto fixed = fw::enforce_text_contrast({0.6f, 0.6f, 0.6f, 1}, {1, 1, 1, 1}, 4.5f);
  REQUIRE(fixed.ok());
  REQUIRE(fw::ui_contrast_ratio(fixed.value(), {1, 1, 1, 1}) >= 4.5f);
  // 7:1 against mid-gray is unreachable from either pole.
  REQUIRE(!fw::enforce_text_contrast({0.5f, 0.5f, 0.5f, 1}, {0.5f, 0.5f, 0.5f, 1}, 7.0f).ok());
}

TEST_CASE("ui: accessibility clamp + anchor layout scale", "[framework][m7][ui]") {
  fw::AccessibilitySettings s;
  s.ui_scale = 5.0f;
  s.high_contrast = true;
  s = fw::clamp_accessibility(s);
  REQUIRE(s.ui_scale == 2.0f);
  REQUIRE(s.min_text_contrast >= 7.0f);
  REQUIRE(s.focus_visible);

  fw::UiAnchorLayout layout;
  layout.anchor_min_x = 0.5f;
  layout.anchor_max_x = 0.5f;
  layout.offset_min_x = -100;
  layout.offset_max_x = 100;
  layout.offset_min_y = 10;
  layout.offset_max_y = 60;
  auto rect = fw::resolve_anchor_layout({0, 0, 1920, 1080}, layout, 1.0f);
  REQUIRE(rect.ok());
  REQUIRE(rect.value().x == 860.0f);
  REQUIRE(rect.value().w == 200.0f);
  auto scaled = fw::resolve_anchor_layout({0, 0, 1920, 1080}, layout, 2.0f);
  REQUIRE(scaled.value().w == 400.0f);  // offsets scale, anchors don't
  REQUIRE(!fw::resolve_anchor_layout({0, 0, 10, 10}, layout, 0.0f).ok());
}

TEST_CASE("ui: focus navigation keyboard/gamepad shared model", "[framework][m7][ui]") {
  fw::UiFocusNavigator nav;
  REQUIRE(nav.add_item({"play", {100, 100, 200, 50}, true}).ok());
  REQUIRE(nav.add_item({"settings", {100, 170, 200, 50}, true}).ok());
  REQUIRE(nav.add_item({"quit", {100, 240, 200, 50}, false}).ok());
  REQUIRE(nav.add_item({"side", {400, 100, 200, 50}, true}).ok());
  REQUIRE(!nav.add_item({"play", {0, 0, 1, 1}, true}).ok());  // duplicate
  REQUIRE(nav.focused_id() == "play");
  REQUIRE(nav.move(fw::UiNavDirection::Down) == "settings");
  REQUIRE(nav.move(fw::UiNavDirection::Down) == "");  // quit disabled, no wrap
  REQUIRE(nav.focused_id() == "settings");
  REQUIRE(nav.move(fw::UiNavDirection::Next) == "side");   // tab skips disabled
  REQUIRE(nav.move(fw::UiNavDirection::Next) == "play");   // wraps
  REQUIRE(nav.move(fw::UiNavDirection::Right) == "side");
  REQUIRE(!nav.set_focus("quit").ok());                    // disabled: named
  REQUIRE(nav.set_enabled("quit", true).ok());
  REQUIRE(nav.set_focus("quit").ok());
  REQUIRE(nav.set_enabled("quit", false).ok());
  REQUIRE(nav.focused_id() == "play");  // focus falls to first enabled
}

TEST_CASE("ui: cost meter named over-limit accounting", "[framework][m7][ui]") {
  fw::UiCostMeter meter;
  meter.record_frame(1.0, 2.0);
  meter.record_frame(3.5, 2.0);
  REQUIRE(meter.frames == 2);
  REQUIRE(meter.over_limit_frames == 1);
  REQUIRE(meter.last_over_limit_name == "ui_frame_ms>budget");
  REQUIRE(meter.mean_ms() == Catch::Approx(2.25));
}
