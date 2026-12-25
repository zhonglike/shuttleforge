// Gameplay data-layer tests (2026-12-25): transactional
// inventory, crafting/cooking, typed quests, dialogue
// graph, save round-trip. Data layer only; UI/world/game
// feel NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <set>
#include <string>

#include "weftforge/framework/gameplay_data.h"

using namespace wf::gameplay;

namespace {
bool near(double a, double b, double eps = 1e-9) {
  return std::fabs(a - b) <= eps;
}
ItemRegistry make_registry() {
  ItemRegistry reg;
  ItemDef steak;
  steak.id = "steak_raw";
  steak.name_key = "item.steak_raw";
  steak.max_stack = 8;
  steak.weight_kg = 0.4;
  steak.tags = {"food", "meat"};
  steak.freshness_half_life_hours = 24.0;
  REQUIRE(reg.define(steak) == GameplayError::None);
  ItemDef cooked = steak;
  cooked.id = "steak_cooked";
  cooked.name_key = "item.steak_cooked";
  REQUIRE(reg.define(cooked) == GameplayError::None);
  ItemDef salt;
  salt.id = "salt";
  salt.name_key = "item.salt";
  salt.max_stack = 99;
  salt.weight_kg = 0.01;
  REQUIRE(reg.define(salt) == GameplayError::None);
  ItemDef knife;
  knife.id = "knife";
  knife.name_key = "item.knife";
  knife.max_stack = 1;
  knife.weight_kg = 0.3;
  knife.max_durability = 100.0;
  knife.tags = {"tool"};
  REQUIRE(reg.define(knife) == GameplayError::None);
  ItemDef log;
  log.id = "log";
  log.name_key = "item.log";
  log.max_stack = 16;
  log.weight_kg = 5.0;
  REQUIRE(reg.define(log) == GameplayError::None);
  ItemDef plank;
  plank.id = "plank";
  plank.name_key = "item.plank";
  plank.max_stack = 16;
  plank.weight_kg = 2.0;
  REQUIRE(reg.define(plank) == GameplayError::None);
  ItemDef bone;
  bone.id = "bone";
  bone.name_key = "item.bone";
  bone.max_stack = 16;
  REQUIRE(reg.define(bone) == GameplayError::None);
  return reg;
}
}  // namespace

TEST_CASE("registry validation and duplicates", "[gameplay]") {
  ItemRegistry reg = make_registry();
  ItemDef bad;
  bad.id = "x";  // no name_key
  REQUIRE(reg.define(bad) == GameplayError::InvalidDef);
  ItemDef dup;
  dup.id = "salt";
  dup.name_key = "item.salt2";
  REQUIRE(reg.define(dup) == GameplayError::DuplicateId);
  ItemDef zero_stack;
  zero_stack.id = "y";
  zero_stack.name_key = "item.y";
  zero_stack.max_stack = 0;
  REQUIRE(reg.define(zero_stack) == GameplayError::InvalidDef);
  REQUIRE(reg.find("nope") == nullptr);
  REQUIRE(reg.size() == 7);
}

TEST_CASE("inventory add merge overflow is transactional",
          "[gameplay]") {
  ItemRegistry reg = make_registry();
  InventoryConfig cfg;
  cfg.slot_count = 3;
  cfg.hotbar_count = 2;
  Inventory inv(reg, cfg);
  REQUIRE(inv.add("steak_raw", 8) == GameplayError::None);
  REQUIRE(inv.slot(0)->count == 8);
  // Second stack spills to slot 1, merges first when room.
  REQUIRE(inv.add("steak_raw", 5) == GameplayError::None);
  REQUIRE(inv.slot(1)->count == 5);
  REQUIRE(inv.remove("steak_raw", 4) == GameplayError::None);
  REQUIRE(inv.slot(0)->count == 4);
  REQUIRE(inv.add("steak_raw", 4) == GameplayError::None);
  REQUIRE(inv.slot(0)->count == 8);  // merged into first stack
  REQUIRE(inv.count_of("steak_raw") == 13);
  // Fill remaining slot, then an add that cannot fit whole
  // must change nothing (conservation).
  REQUIRE(inv.add("log", 16) == GameplayError::None);
  const std::int64_t before = inv.total_items();
  REQUIRE(inv.add("salt", 1) == GameplayError::NoSpace);
  REQUIRE(inv.total_items() == before);
  REQUIRE(inv.count_of("salt") == 0);
  // Remove beyond held rejects, unchanged.
  REQUIRE(inv.remove("steak_raw", 99) ==
          GameplayError::InsufficientItems);
  REQUIRE(inv.count_of("steak_raw") == 13);
  REQUIRE(inv.add("ghost", 1) == GameplayError::UnknownItem);
  REQUIRE(inv.add("salt", 0) == GameplayError::InvalidCount);
  // Metadata mismatch does not merge: spoiled steak gets
  // its own stack once a slot frees up.
  REQUIRE(inv.remove("log", 16) == GameplayError::None);
  ItemStack old;
  old.item_id = "steak_raw";
  old.count = 2;
  old.freshness = 0.01;
  REQUIRE(inv.add(old) == GameplayError::None);
  REQUIRE(inv.slot(2)->freshness < 0.05);
  REQUIRE(inv.slot(2)->spoiled());
  REQUIRE(inv.slot(0)->freshness == 1.0);
}

TEST_CASE("inventory move split merge swap hotbar", "[gameplay]") {
  ItemRegistry reg = make_registry();
  InventoryConfig cfg;
  cfg.slot_count = 6;
  cfg.hotbar_count = 3;
  Inventory inv(reg, cfg);
  REQUIRE(inv.add("salt", 50) == GameplayError::None);
  REQUIRE(inv.add("knife", 1) == GameplayError::None);
  const std::int64_t before = inv.total_items();
  // Split 20 salt into slot 3.
  REQUIRE(inv.move_slot(0, 3, 20) == GameplayError::None);
  REQUIRE(inv.slot(0)->count == 30);
  REQUIRE(inv.slot(3)->count == 20);
  // Merge back partially.
  REQUIRE(inv.move_slot(3, 0, 5) == GameplayError::None);
  REQUIRE(inv.slot(0)->count == 35);
  REQUIRE(inv.slot(3)->count == 15);
  // Partial move onto different item rejects, unchanged.
  REQUIRE(inv.move_slot(0, 1, 1) == GameplayError::NotMergeable);
  REQUIRE(inv.slot(0)->count == 35);
  // Whole-stack move onto different item swaps.
  REQUIRE(inv.move_slot(1, 3, 1) == GameplayError::None);
  REQUIRE(inv.slot(3)->item_id == "knife");
  REQUIRE(inv.slot(1)->item_id == "salt");
  REQUIRE(inv.slot(1)->count == 15);
  REQUIRE(inv.total_items() == before);  // conserved
  REQUIRE(inv.move_slot(0, 0, 1) == GameplayError::SameSlot);
  REQUIRE(inv.move_slot(5, 0, 1) == GameplayError::EmptySlot);
  REQUIRE(inv.move_slot(0, 99, 1) ==
          GameplayError::SlotOutOfRange);
  REQUIRE(inv.move_slot(0, 4, 999) == GameplayError::InvalidCount);
  // Merge into a full stack reports NoSpace, unchanged.
  REQUIRE(inv.add("steak_raw", 8) == GameplayError::None);
  REQUIRE(inv.add("steak_raw", 3) == GameplayError::None);
  std::size_t full = 99, partial = 99;
  for (std::size_t i = 0; i < inv.slot_count(); ++i) {
    if (inv.slot(i) && inv.slot(i)->item_id == "steak_raw") {
      if (inv.slot(i)->count == 8) full = i;
      if (inv.slot(i)->count == 3) partial = i;
    }
  }
  REQUIRE(full != 99);
  REQUIRE(partial != 99);
  REQUIRE(inv.move_slot(partial, full, 3) ==
          GameplayError::NoSpace);
  REQUIRE(inv.slot(partial)->count == 3);
  // Hotbar selection bounds.
  REQUIRE(inv.select_hotbar(2) == GameplayError::None);
  REQUIRE(inv.selected_hotbar() == 2);
  REQUIRE(inv.select_hotbar(3) == GameplayError::SlotOutOfRange);
}

TEST_CASE("unlimited backpack and weight limit modes",
          "[gameplay]") {
  ItemRegistry reg = make_registry();
  InventoryConfig cfg;
  cfg.unlimited = true;
  cfg.hotbar_count = 9;
  cfg.weight_limit_kg = 1.0;  // ignored in unlimited mode
  Inventory inv(reg, cfg);
  REQUIRE(inv.add("log", 1000) == GameplayError::None);
  REQUIRE(inv.count_of("log") == 1000);
  REQUIRE(inv.slot_count() > 9);  // grew
  REQUIRE(inv.total_weight_kg() > 1000.0);

  InventoryConfig wcfg;
  wcfg.slot_count = 40;
  wcfg.weight_limit_kg = 10.0;
  Inventory winv(reg, wcfg);
  REQUIRE(winv.add("log", 2) == GameplayError::None);  // 10kg
  REQUIRE(winv.add("salt", 1) == GameplayError::OverWeight);
  REQUIRE(winv.count_of("salt") == 0);  // unchanged
  REQUIRE(winv.remove("log", 1) == GameplayError::None);
  REQUIRE(winv.add("salt", 1) == GameplayError::None);
}

TEST_CASE("freshness decay half-life and durability break",
          "[gameplay]") {
  ItemRegistry reg = make_registry();
  Inventory inv(reg, InventoryConfig{});
  REQUIRE(inv.add("steak_raw", 4) == GameplayError::None);
  REQUIRE(inv.add("knife", 1) == GameplayError::None);
  // One half-life (24 game hours): freshness 0.5.
  REQUIRE(inv.advance_time(24.0) == GameplayError::None);
  REQUIRE(near(inv.slot(0)->freshness, 0.5, 1e-12));
  REQUIRE(near(inv.slot(0)->quality, std::sqrt(0.5), 1e-12));
  REQUIRE(!inv.slot(0)->spoiled());
  // Knife has no half-life: untouched.
  REQUIRE(inv.slot(1)->freshness == 1.0);
  REQUIRE(inv.advance_time(24.0 * 5) == GameplayError::None);
  REQUIRE(inv.slot(0)->spoiled());
  REQUIRE(inv.advance_time(-1.0) ==
          GameplayError::InvalidArgument);
  // Durability: wear to break removes the stack.
  bool broke = false;
  REQUIRE(inv.damage_slot(1, 60.0, &broke) == GameplayError::None);
  REQUIRE(!broke);
  REQUIRE(near(inv.slot(1)->durability, 40.0));
  REQUIRE(inv.damage_slot(1, 40.0, &broke) == GameplayError::None);
  REQUIRE(broke);
  REQUIRE(!inv.slot(1).has_value());
  REQUIRE(inv.damage_slot(0, 1.0, &broke) ==
          GameplayError::InvalidArgument);  // steak: no durability
}

TEST_CASE("crafting report, gates, transactional output",
          "[gameplay]") {
  ItemRegistry reg = make_registry();
  RecipeBook book(reg);
  Recipe planks;
  planks.id = "planks";
  planks.inputs = {{"log", 1}};
  planks.outputs = {{"plank", 4}};
  REQUIRE(book.define(planks) == GameplayError::None);
  Recipe seasoned;
  seasoned.id = "seasoned_steak";
  seasoned.inputs = {{"steak_raw", 1}, {"salt", 2}};
  seasoned.tool_item = "knife";
  seasoned.station_tag = "campfire";
  seasoned.duration_sec = 30.0;
  seasoned.outputs = {{"steak_cooked", 1}};
  seasoned.byproducts = {{"bone", 1}};
  seasoned.starts_unlocked = false;
  REQUIRE(book.define(seasoned) == GameplayError::None);
  Recipe bad;
  bad.id = "bad";
  bad.inputs = {{"ghost", 1}};
  bad.outputs = {{"plank", 1}};
  REQUIRE(book.define(bad) == GameplayError::UnknownItem);

  Inventory inv(reg, InventoryConfig{});
  REQUIRE(inv.add("log", 2) == GameplayError::None);
  REQUIRE(book.craft(inv, "planks", {}).ok());
  REQUIRE(inv.count_of("log") == 1);
  REQUIRE(inv.count_of("plank") == 4);

  // Locked, then station, then tool, then missing report.
  REQUIRE(book.can_craft(inv, "seasoned_steak", {"campfire"})
              .error == GameplayError::RecipeLocked);
  REQUIRE(book.unlock("seasoned_steak") == GameplayError::None);
  REQUIRE(book.can_craft(inv, "seasoned_steak", {}).error ==
          GameplayError::WrongStation);
  REQUIRE(book.can_craft(inv, "seasoned_steak", {"campfire"})
              .error == GameplayError::MissingTool);
  REQUIRE(inv.add("knife", 1) == GameplayError::None);
  CraftReport rep =
      book.can_craft(inv, "seasoned_steak", {"campfire"});
  REQUIRE(rep.error == GameplayError::MissingMaterials);
  REQUIRE(rep.missing.size() == 2);
  // map order: salt before steak_raw
  REQUIRE(rep.missing[0].first == "salt");
  REQUIRE(rep.missing[0].second == 2);
  REQUIRE(rep.missing[1].first == "steak_raw");
  REQUIRE(rep.missing[1].second == 1);
  REQUIRE(inv.add("steak_raw", 1) == GameplayError::None);
  REQUIRE(inv.add("salt", 3) == GameplayError::None);
  REQUIRE(book.craft(inv, "seasoned_steak", {"campfire"}).ok());
  REQUIRE(inv.count_of("steak_raw") == 0);
  REQUIRE(inv.count_of("salt") == 1);
  REQUIRE(inv.count_of("steak_cooked") == 1);
  REQUIRE(inv.count_of("bone") == 1);   // byproduct
  REQUIRE(inv.count_of("knife") == 1);  // tool kept

  // Output that cannot fit consumes nothing.
  InventoryConfig tiny;
  tiny.slot_count = 1;
  tiny.hotbar_count = 1;
  Inventory tinv(reg, tiny);
  REQUIRE(tinv.add("log", 1) == GameplayError::None);
  // planks: log consumed frees the slot, 4 planks fit.
  REQUIRE(book.craft(tinv, "planks", {}).ok());
  REQUIRE(tinv.count_of("plank") == 4);
  Recipe greedy;
  greedy.id = "greedy";
  greedy.inputs = {{"plank", 1}};
  greedy.outputs = {{"log", 16}, {"bone", 16}};  // needs 2 slots
  REQUIRE(book.define(greedy) == GameplayError::None);
  const std::int64_t before = tinv.total_items();
  REQUIRE(book.craft(tinv, "greedy", {}).error ==
          GameplayError::OutputNoSpace);
  REQUIRE(tinv.total_items() == before);
  REQUIRE(tinv.count_of("plank") == 4);  // input not consumed
}

TEST_CASE("cooking doneness window, flip evenness, burnt",
          "[gameplay]") {
  // Below 60C nothing cooks.
  REQUIRE(CookSession::rate_per_sec(50.0) == 0.0);
  REQUIRE(near(CookSession::rate_per_sec(160.0), 0.01, 1e-12));

  // Even cooking with flips into the quality window.
  CookSession even("steak_raw");
  for (int i = 0; i < 10; ++i) {
    REQUIRE(even.advance(20.0, 160.0) == GameplayError::None);
    even.flip();
  }
  CookResult er = even.result();
  // 200s at 0.01/s exposed, mean rate 0.00675/s -> 1.35.
  REQUIRE(near(er.doneness, 1.35, 1e-9));
  REQUIRE(er.state == CookState::Done);
  REQUIRE(er.evenness > 0.95);
  REQUIRE(er.quality > 0.95);

  // Same total time, never flipped: uneven, lower quality,
  // one side overdone while mean is in window.
  CookSession uneven("steak_raw");
  REQUIRE(uneven.advance(200.0, 160.0) == GameplayError::None);
  CookResult ur = uneven.result();
  REQUIRE(near(ur.doneness, er.doneness, 1e-9));
  REQUIRE(ur.evenness < 0.55);
  REQUIRE(ur.quality < er.quality - 0.2);

  // Raw / underdone / burnt states.
  CookSession raw("steak_raw");
  REQUIRE(raw.advance(10.0, 160.0) == GameplayError::None);
  REQUIRE(raw.result().state == CookState::Raw);
  REQUIRE(raw.result().quality < 0.2);
  CookSession under("steak_raw");
  REQUIRE(under.advance(90.0, 160.0) == GameplayError::None);
  under.flip();
  REQUIRE(under.advance(0.0, 160.0) == GameplayError::None);
  REQUIRE(under.result().state == CookState::Underdone);
  CookSession burnt("steak_raw");
  REQUIRE(burnt.advance(600.0, 220.0) == GameplayError::None);
  CookResult br = burnt.result();
  REQUIRE(br.state == CookState::Burnt);
  REQUIRE(br.quality <= 0.1);
  REQUIRE(burnt.advance(-1.0, 160.0) ==
          GameplayError::InvalidArgument);
}

TEST_CASE("quest typed objectives and deliver turn-in",
          "[gameplay]") {
  ItemRegistry reg = make_registry();
  Inventory inv(reg, InventoryConfig{});
  QuestBook quests;
  QuestDef2 intro;
  intro.id = "intro";
  intro.title_key = "quest.intro";
  intro.objectives = {{ObjectiveKind::ReachZone, "camp", 1}};
  REQUIRE(quests.define(intro) == GameplayError::None);
  QuestDef2 dinner;
  dinner.id = "dinner";
  dinner.title_key = "quest.dinner";
  dinner.prerequisite_quest = "intro";
  dinner.objectives = {
      {ObjectiveKind::Counter, "chop_wood", 3},
      {ObjectiveKind::DeliverItem, "steak_cooked", 2},
  };
  REQUIRE(quests.define(dinner) == GameplayError::None);
  QuestDef2 bad;
  bad.id = "bad";
  bad.title_key = "quest.bad";
  REQUIRE(quests.define(bad) == GameplayError::InvalidDef);

  // Prerequisite gate.
  REQUIRE(quests.accept("dinner") ==
          GameplayError::PrerequisiteUnmet);
  REQUIRE(quests.accept("intro") == GameplayError::None);
  REQUIRE(quests.phase("intro") == QuestPhase::Active);
  REQUIRE(quests.enter_zone("elsewhere") == GameplayError::None);
  REQUIRE(quests.phase("intro") == QuestPhase::Active);
  REQUIRE(quests.enter_zone("camp") == GameplayError::None);
  REQUIRE(quests.phase("intro") == QuestPhase::ReadyToTurnIn);
  REQUIRE(quests.turn_in("intro", inv) == GameplayError::None);
  REQUIRE(quests.phase("intro") == QuestPhase::Completed);
  REQUIRE(quests.accept("intro") == GameplayError::BadQuestState);

  REQUIRE(quests.accept("dinner") == GameplayError::None);
  REQUIRE(quests.report_counter("chop_wood", 2) ==
          GameplayError::None);
  REQUIRE(quests.progress("dinner")[0] == 2);
  REQUIRE(quests.phase("dinner") == QuestPhase::Active);
  REQUIRE(quests.report_counter("chop_wood", 5) ==
          GameplayError::None);
  REQUIRE(quests.progress("dinner")[0] == 3);  // clamped
  // Deliver not yet held: turn-in refuses, nothing consumed.
  REQUIRE(inv.add("steak_cooked", 1) == GameplayError::None);
  REQUIRE(quests.turn_in("dinner", inv) ==
          GameplayError::ObjectivesUnmet);
  REQUIRE(inv.count_of("steak_cooked") == 1);
  REQUIRE(inv.add("steak_cooked", 1) == GameplayError::None);
  quests.refresh_deliveries(inv);
  REQUIRE(quests.phase("dinner") == QuestPhase::ReadyToTurnIn);
  // Losing the items drops it back to Active.
  REQUIRE(inv.remove("steak_cooked", 1) == GameplayError::None);
  quests.refresh_deliveries(inv);
  REQUIRE(quests.phase("dinner") == QuestPhase::Active);
  REQUIRE(inv.add("steak_cooked", 1) == GameplayError::None);
  REQUIRE(quests.turn_in("dinner", inv) == GameplayError::None);
  REQUIRE(inv.count_of("steak_cooked") == 0);  // consumed
  REQUIRE(quests.phase("dinner") == QuestPhase::Completed);

  bool saw_ready = false, saw_completed = false;
  for (const QuestEvent& e : quests.drain_events()) {
    if (e.name == "ready" && e.quest_id == "dinner")
      saw_ready = true;
    if (e.name == "completed" && e.quest_id == "dinner")
      saw_completed = true;
  }
  REQUIRE(saw_ready);
  REQUIRE(saw_completed);
  REQUIRE(quests.accept("ghost") == GameplayError::UnknownQuest);
  REQUIRE(quests.report_counter("x", 0) ==
          GameplayError::InvalidArgument);
}

TEST_CASE("dialogue graph validation and session effects",
          "[gameplay]") {
  DialogueGraph graph;
  DialogueNode hub;
  hub.id = "hub";
  hub.speaker_key = "npc.elder";
  hub.line_key = "dlg.hub";
  DialogueChoice ask;
  ask.text_key = "dlg.ask_quest";
  ask.target_node = "quest_offer";
  ask.condition.blackboard_key = "met_elder";
  ask.condition.op = DialogueCondition::Op::Has;
  DialogueChoice bye;
  bye.text_key = "dlg.bye";
  bye.target_node = "end";
  hub.choices = {ask, bye};
  REQUIRE(graph.add_node(hub) == GameplayError::None);
  DialogueNode offer;
  offer.id = "quest_offer";
  offer.speaker_key = "npc.elder";
  offer.line_key = "dlg.offer";
  DialogueChoice accept;
  accept.text_key = "dlg.accept";
  accept.target_node = "hub";  // cycle back: legal
  accept.effects = {{"quest_accepted", true},
                    {"elder_trust", std::int64_t{2}}};
  offer.choices = {accept};
  REQUIRE(graph.add_node(offer) == GameplayError::None);
  DialogueNode end;
  end.id = "end";
  end.line_key = "dlg.end";
  end.terminal = true;
  REQUIRE(graph.add_node(end) == GameplayError::None);
  DialogueNode orphan;
  orphan.id = "orphan";
  orphan.line_key = "dlg.orphan";  // dead end + unreachable
  REQUIRE(graph.add_node(orphan) == GameplayError::None);
  REQUIRE(graph.add_node(end) == GameplayError::DuplicateId);

  std::set<std::string> keys = {"npc.elder", "dlg.hub",
                                "dlg.ask_quest", "dlg.bye",
                                "dlg.offer",   "dlg.accept",
                                "dlg.end"};
  DialogueValidation v = graph.validate("hub", keys);
  REQUIRE(v.ok());
  bool dead = false, unreach = false;
  for (const std::string& w : v.warnings) {
    if (w == "dead_end:orphan") dead = true;
    if (w == "unreachable:orphan") unreach = true;
  }
  REQUIRE(dead);
  REQUIRE(unreach);
  REQUIRE(v.missing_l10n_keys.size() == 1);
  REQUIRE(v.missing_l10n_keys[0] == "dlg.orphan");
  REQUIRE(!graph.validate("ghost").ok());

  wf::ai::Blackboard bb;
  DialogueSession session(graph, "hub");
  REQUIRE(session.valid());
  // Quest choice hidden until met_elder is set.
  REQUIRE(session.available_choices(bb).size() == 1);
  REQUIRE(session.choose(0, bb) == GameplayError::BadChoice);
  bb.set("met_elder", true);
  REQUIRE(session.available_choices(bb).size() == 2);
  REQUIRE(session.choose(0, bb) == GameplayError::None);
  REQUIRE(session.current_id() == "quest_offer");
  REQUIRE(session.choose(0, bb) == GameplayError::None);
  REQUIRE(session.current_id() == "hub");  // cycle works
  REQUIRE(bb.get_as<bool>("quest_accepted") == true);
  REQUIRE(bb.get_as<std::int64_t>("elder_trust") == 2);
  REQUIRE(session.choose(1, bb) == GameplayError::None);
  REQUIRE(session.ended());
  REQUIRE(session.advance() == GameplayError::BadChoice);

  // GreaterThan condition.
  DialogueCondition trust;
  trust.blackboard_key = "elder_trust";
  trust.op = DialogueCondition::Op::GreaterThan;
  trust.expected = std::int64_t{1};
  REQUIRE(condition_met(trust, bb));
  trust.expected = std::int64_t{5};
  REQUIRE(!condition_met(trust, bb));
}

TEST_CASE("gameplay save round-trip and tamper rejection",
          "[gameplay]") {
  ItemRegistry reg = make_registry();
  InventoryConfig cfg;
  cfg.slot_count = 12;
  cfg.hotbar_count = 4;
  Inventory inv(reg, cfg);
  REQUIRE(inv.add("steak_raw", 3) == GameplayError::None);
  REQUIRE(inv.add("knife", 1) == GameplayError::None);
  REQUIRE(inv.move_slot(0, 5, 1) == GameplayError::None);
  REQUIRE(inv.select_hotbar(1) == GameplayError::None);
  REQUIRE(inv.advance_time(12.0) == GameplayError::None);

  QuestBook quests;
  QuestDef2 q;
  q.id = "dinner";
  q.title_key = "quest.dinner";
  q.objectives = {{ObjectiveKind::Counter, "chop_wood", 3}};
  REQUIRE(quests.define(q) == GameplayError::None);
  REQUIRE(quests.accept("dinner") == GameplayError::None);
  REQUIRE(quests.report_counter("chop_wood", 2) ==
          GameplayError::None);

  RecipeBook book(reg);
  Recipe planks;
  planks.id = "planks";
  planks.inputs = {{"log", 1}};
  planks.outputs = {{"plank", 4}};
  planks.starts_unlocked = false;
  REQUIRE(book.define(planks) == GameplayError::None);
  REQUIRE(book.unlock("planks") == GameplayError::None);

  const wf::world::SaveValue doc =
      gameplay_to_save(inv, quests, book);
  const std::string bytes =
      wf::world::pack_save(wf::world::kSaveDocCurrentVersion, doc);
  wf::world::UnpackedSave unpacked = wf::world::unpack_save(bytes);
  REQUIRE(unpacked.ok());

  Inventory inv2(reg, cfg);
  QuestBook quests2;
  REQUIRE(quests2.define(q) == GameplayError::None);
  RecipeBook book2(reg);
  REQUIRE(book2.define(planks) == GameplayError::None);
  REQUIRE(!book2.known("planks"));
  REQUIRE(gameplay_from_save(unpacked.doc, inv2, quests2, book2) ==
          GameplayError::None);
  REQUIRE(inv2.count_of("steak_raw") == 3);
  REQUIRE(inv2.slot(5)->count == 1);
  REQUIRE(inv2.selected_hotbar() == 1);
  REQUIRE(near(inv2.slot(0)->freshness,
               inv.slot(0)->freshness, 1e-12));
  REQUIRE(quests2.phase("dinner") == QuestPhase::Active);
  REQUIRE(quests2.progress("dinner")[0] == 2);
  REQUIRE(book2.known("planks"));
  // Re-serializing the restored state is byte-identical.
  const std::string bytes2 = wf::world::pack_save(
      wf::world::kSaveDocCurrentVersion,
      gameplay_to_save(inv2, quests2, book2));
  REQUIRE(bytes2 == bytes);

  // Tampered envelope: CRC rejects before gameplay sees it.
  std::string tampered = bytes;
  tampered[tampered.size() - 1] ^= 0x01;
  REQUIRE(!wf::world::unpack_save(tampered).ok());

  // Structurally bad document: named rejection, live state
  // untouched.
  wf::world::SaveObject bad_root;
  bad_root["version"] = wf::world::SaveValue(std::int64_t{99});
  const std::int64_t before = inv2.total_items();
  REQUIRE(gameplay_from_save(wf::world::SaveValue(bad_root), inv2,
                             quests2, book2) ==
          GameplayError::BadSaveData);
  REQUIRE(inv2.total_items() == before);
  REQUIRE(quests2.progress("dinner")[0] == 2);
}
