// One-hundred-fifty-fifth cut B group: editor
// backpack / item-definition upgrade data layer
// (editor_inventory155.h), mounted as a section of
// the existing Quest / Dialogue panel (panels79
// draw_quest over quest64, below quest153 and
// dialogue154; no inventory panel exists in the
// registry and that panel already authors item
// references). Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - item definitions (id, name, category, rarity,
//     stack limit, unit weight grams, value coins,
//     description), backpacks (id, name, slot
//     capacity, max weight) with slots, stack
//     merge / split, add filling existing stacks
//     then chunking new slots, total weight /
//     value / units as pure functions withheld by
//     name;
//   - named diagnostics (duplicate item/backpack
//     id, empty item name/description/backpack
//     name, invalid stack limit/unit weight/value/
//     backpack limits, unknown slot item, empty
//     stack, stack over limit, mergeable stacks,
//     overweight, slot capacity, authored capacity)
//     healed one at a time, strictly reducing,
//     until summary ok; full-plus-partial and
//     non-collapsible partial stacks are legitimate
//     and never diagnosed;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Quest / Dialogue panel frames (the
//     real draw_quest with the quest153,
//     dialogue154 and inventory155 sections inside)
//     CPU-rasterized to PNG evidence: authored demo
//     diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime pickup NOT_DONE, economy
// NOT_DONE, persistence NOT_DONE; real window /
// real click / GPU NOT_VERIFIED (injected ImGui
// IO + CPU rasterisation only). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor155.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance155-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_dialogue154.h"
#include "weftforge/editor/editor_inventory155.h"
#include "weftforge/editor/editor_panels79.h"
#include "weftforge/editor/editor_quest153.h"
#include "weftforge/editor/editor_quest64.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_theme108.h"
#include "weftforge/editor/ui_context.h"

namespace {
int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool contains(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}

namespace inv = wf::editor::inventory155;
namespace d154 = wf::editor::dialogue154;
namespace q153 = wf::editor::quest153;
namespace q64 = wf::editor::quest64;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const inv::Diagnostic155* diag_of(
    const std::vector<inv::Diagnostic155>& diagnostics,
    inv::DiagnosticKind155 kind, const char* subject) {
  for (const inv::Diagnostic155& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

inv::ItemDef155 oil() {
  return inv::make_item155(
      "lamp_oil", "Lamp oil", inv::Category155::Consumable,
      inv::Rarity155::Common, 10, 300, 8,
      "A stoppered flask of lamp oil.");
}
inv::ItemDef155 rope() {
  return inv::make_item155(
      "harbor_rope", "Harbor rope",
      inv::Category155::Material, inv::Rarity155::Common,
      20, 500, 12, "Tarred rope, coiled for carrying.");
}
inv::ItemDef155 sword() {
  return inv::make_item155(
      "iron_sword", "Iron sword",
      inv::Category155::Equipment,
      inv::Rarity155::Uncommon, 1, 2500, 120,
      "A plain iron sword, well kept.");
}

// Clean base: three definitions, one backpack
// holding lamp_oil x8 (2400 g of 30000 g).
inv::State155 base_state() {
  inv::State155 state;
  state.items.push_back(oil());
  state.items.push_back(rope());
  state.items.push_back(sword());
  inv::Backpack155 pack =
      inv::make_backpack155("pack", "Pack", 4, 30000);
  pack.slots.push_back(inv::make_slot155("lamp_oil", 8));
  state.backpacks.push_back(pack);
  return state;
}

// A refusal must be named and leave the state
// byte-identical (serialize155).
template <typename Fn>
void expect_refusal(inv::State155& state, Fn&& edit,
                    const char* needle, const char* what) {
  const std::string before = inv::serialize155(state);
  const std::string error = edit();
  check(!error.empty() && contains(error, needle), what);
  check(inv::serialize155(state) == before,
        "refusal byte-identical");
}

void heal_to_ok(inv::State155& state, const char* what) {
  for (int step = 0; step < 32; ++step) {
    if (inv::diagnostic_count155(state) == 0) break;
    const std::size_t before =
        inv::diagnostic_count155(state);
    check(inv::heal_first155(&state, nullptr).empty(), what);
    check(inv::diagnostic_count155(state) < before,
          "heal strictly reduces");
  }
  check(inv::diagnostic_count155(state) == 0 &&
            inv::summary155(state).status == "ok",
        what);
}

void test_verdict_and_demo() {
  check(!inv::kRealWindowVerified &&
            !inv::kRealClickVerified && !inv::kGpuVerified &&
            !inv::kRegisteredAsPanel &&
            inv::kEmbeddedInQuestPanel &&
            inv::kEditorAppMounted &&
            !inv::kRuntimePickupDone &&
            !inv::kEconomyDone && !inv::kPersistenceDone &&
            inv::kAuthoredInventoryOnly &&
            inv::kAppPanelCount155 == 68 &&
            inv::kI18nEntryCount155 == 114 &&
            inv::kCjkMergeCount155 == 359 &&
            !inv::kA3Authorized && !inv::kBeyondUeClaimed,
        "verdict flags: section, not done, not verified");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  const auto codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114 &&
            codepoints.merge_codepoints.size() == 359,
        "CJK atlas merge 359 ripple zero");
  check(contains(inv::claim_runtime_pickup155(),
                 "RuntimePickupNotDone") &&
            contains(inv::claim_economy155(),
                     "EconomyNotDone") &&
            contains(inv::claim_persistence155(),
                     "PersistenceNotDone") &&
            contains(inv::claim_real_window155(),
                     "RealWindowNotVerified"),
        "honest-gap claims refused by name");

  const inv::State155 empty = inv::make_default_state155();
  check(empty.items.empty() && empty.backpacks.empty() &&
            inv::validate_state155(empty).empty() &&
            inv::diagnostics155(empty).empty() &&
            inv::summary155(empty).status == "ok",
        "empty inventory validates, summary ok");
  const inv::BackpackEvaluation155 unknown =
      inv::evaluate_backpack155(empty, "ghost_pack");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownBackpack"),
        "unknown backpack withheld by name");

  inv::State155 demo = inv::make_demo_state155();
  check(inv::validate_state155(demo).empty(),
        "demo validates structurally (diagnostics only)");
  const inv::Summary155 summary = inv::summary155(demo);
  check(summary.item_count == 5 &&
            summary.distinct_item_count == 5 &&
            summary.backpack_count == 3 &&
            summary.distinct_backpack_count == 2 &&
            summary.slot_count == 8 &&
            summary.unit_count == 28 &&
            summary.total_weight_grams == 12250 &&
            summary.total_value_coins == 422 &&
            summary.overweight_count == 1 &&
            summary.withheld_backpack_count == 2 &&
            summary.diagnostic_count == 5 &&
            summary.definition_count == 0 &&
            summary.stack_count == 3 &&
            summary.capacity_count == 1 &&
            summary.status == "diagnostics",
        "demo summary counts");
  const std::vector<inv::Diagnostic155> diagnostics =
      inv::diagnostics155(demo);
  check(diagnostics.size() == 5 &&
            diagnostics[0].kind ==
                inv::DiagnosticKind155::Overweight &&
            contains(diagnostics[0].detail, "over_by_grams=100") &&
            diag_of(diagnostics,
                    inv::DiagnosticKind155::StackOverLimit,
                    "broken_pack") != nullptr &&
            diag_of(diagnostics,
                    inv::DiagnosticKind155::UnknownSlotItem,
                    "broken_pack") != nullptr &&
            diag_of(diagnostics,
                    inv::DiagnosticKind155::MergeableStacks,
                    "broken_pack") != nullptr &&
            diag_of(diagnostics,
                    inv::DiagnosticKind155::DuplicateBackpackId,
                    "travel_pack") != nullptr,
        "demo exactly five named diagnostics");
  const inv::BackpackEvaluation155 travel =
      inv::evaluate_backpack155(demo, "travel_pack");
  check(travel.known && travel.withheld &&
            contains(travel.status, "DuplicateBackpackId") &&
            travel.total_weight_grams == 5750 &&
            travel.total_value_coins == 142 &&
            travel.unit_count == 20 && travel.slot_count == 4,
        "clean backpack withheld by duplicate row");
  const inv::BackpackEvaluation155 broken =
      inv::evaluate_backpack155(demo, "broken_pack");
  check(broken.known && broken.withheld &&
            contains(broken.status, "Overweight") &&
            broken.total_weight_grams == 6500 &&
            broken.max_weight_grams == 6400,
        "overweight backpack withheld by name");

  // Heal one at a time: 5-4-3-2-1-0, summary ok.
  const std::size_t expected[] = {4, 3, 2, 1, 0};
  for (std::size_t step = 0; step < 5; ++step) {
    std::string healed;
    check(inv::heal_first155(&demo, &healed).empty() &&
              !healed.empty(),
          "demo heal step disclosed");
    check(inv::diagnostic_count155(demo) == expected[step],
          "demo heal strictly decreasing by one");
  }
  const inv::Summary155 healed_summary =
      inv::summary155(demo);
  check(healed_summary.status == "ok" &&
            healed_summary.backpack_count == 2 &&
            healed_summary.slot_count == 7 &&
            healed_summary.unit_count == 26 &&
            healed_summary.total_weight_grams == 11950 &&
            healed_summary.total_value_coins == 414 &&
            healed_summary.withheld_backpack_count == 0,
        "healed demo summary ok");
  const inv::BackpackEvaluation155 travel_ok =
      inv::evaluate_backpack155(demo, "travel_pack");
  const inv::BackpackEvaluation155 broken_ok =
      inv::evaluate_backpack155(demo, "broken_pack");
  check(!travel_ok.withheld && travel_ok.status == "ok" &&
            travel_ok.total_weight_grams == 5750 &&
            !broken_ok.withheld && broken_ok.status == "ok" &&
            broken_ok.total_weight_grams == 6200 &&
            broken_ok.total_value_coins == 272 &&
            broken_ok.unit_count == 6 &&
            broken_ok.slot_count == 3,
        "healed backpack totals read");
  check(contains(inv::heal_first155(&demo, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
}

void test_packing_legitimacy() {
  // Full stack beside a partial one, and partials
  // that cannot collapse (12 + 12 at limit 20), are
  // legitimate packing: no diagnostics.
  inv::State155 state = base_state();
  state.backpacks[0].slot_capacity = 8;
  state.backpacks[0].slots.clear();
  state.backpacks[0].slots.push_back(
      inv::make_slot155("lamp_oil", 10));
  state.backpacks[0].slots.push_back(
      inv::make_slot155("lamp_oil", 3));
  state.backpacks[0].slots.push_back(
      inv::make_slot155("harbor_rope", 12));
  state.backpacks[0].slots.push_back(
      inv::make_slot155("harbor_rope", 12));
  check(inv::diagnostics155(state).empty(),
        "full+partial and non-collapsible partials clean");
  // Weightless quest item and zero value are authored.
  inv::ItemDef155 key = inv::make_item155(
      "brass_key", "Brass key", inv::Category155::Quest,
      inv::Rarity155::Rare, 1, 0, 0, "Weightless key.");
  state.items.push_back(key);
  state.backpacks[0].slots.push_back(
      inv::make_slot155("brass_key", 1));
  check(inv::diagnostics155(state).empty() &&
            !inv::evaluate_backpack155(state, "pack")
                 .withheld,
        "weightless zero-value item clean");
}

void test_diagnostic_kinds() {
  {
    inv::State155 state = base_state();
    state.items.push_back(oil());
    check(inv::diagnostic_count155(state) == 1 &&
              diag_of(inv::diagnostics155(state),
                      inv::DiagnosticKind155::DuplicateItemId,
                      "lamp_oil") != nullptr,
          "duplicate item id diagnosed");
    heal_to_ok(state, "duplicate item heal");
    check(state.items.size() == 3, "duplicate row dropped");
  }
  {
    inv::State155 state = base_state();
    state.backpacks.push_back(state.backpacks[0]);
    check(inv::diagnostic_count155(state) == 1,
          "duplicate backpack id diagnosed");
    heal_to_ok(state, "duplicate backpack heal");
  }
  {
    inv::State155 state = base_state();
    state.items[0].name = "  ";
    check(inv::diagnostic_count155(state) == 1,
          "empty item name diagnosed");
    heal_to_ok(state, "empty item name heal");
    check(state.items[0].name == "lamp_oil",
          "placeholder name disclosed as id");
  }
  {
    inv::State155 state = base_state();
    state.items[0].description.clear();
    check(inv::diagnostic_count155(state) == 1,
          "empty description diagnosed");
    heal_to_ok(state, "empty description heal");
  }
  {
    inv::State155 state = base_state();
    state.backpacks[0].name.clear();
    check(inv::diagnostic_count155(state) == 1,
          "empty backpack name diagnosed");
    heal_to_ok(state, "empty backpack name heal");
  }
  {
    inv::State155 state = base_state();
    state.items[0].stack_limit = 0;
    check(diag_of(inv::diagnostics155(state),
                  inv::DiagnosticKind155::InvalidStackLimit,
                  "lamp_oil") != nullptr,
          "zero stack limit diagnosed");
    heal_to_ok(state, "invalid stack limit heal");
    check(state.items[0].stack_limit == 8,
          "stack limit healed to widest carried stack");
  }
  {
    inv::State155 state = base_state();
    state.items[0].unit_weight_grams = -5;
    check(inv::diagnostic_count155(state) == 1,
          "negative unit weight diagnosed");
    check(inv::evaluate_backpack155(state, "pack").withheld,
          "invalid weight withholds backpack total");
    heal_to_ok(state, "invalid unit weight heal");
    check(state.items[0].unit_weight_grams == 0,
          "weightless placeholder disclosed");
  }
  {
    inv::State155 state = base_state();
    state.items[0].value_coins = -1;
    check(inv::diagnostic_count155(state) == 1,
          "negative value diagnosed");
    heal_to_ok(state, "invalid value heal");
  }
  {
    inv::State155 state = base_state();
    state.backpacks[0].slot_capacity = 0;
    state.backpacks[0].max_weight_grams = 0;
    check(diag_of(inv::diagnostics155(state),
                  inv::DiagnosticKind155::
                      InvalidBackpackLimits,
                  "pack") != nullptr,
          "invalid backpack limits diagnosed");
    heal_to_ok(state, "invalid backpack limits heal");
    check(state.backpacks[0].slot_capacity == 1 &&
              state.backpacks[0].max_weight_grams == 2400,
          "placeholder limits fit authored rows");
  }
  {
    inv::State155 state = base_state();
    state.backpacks[0].slots.push_back(
        inv::make_slot155("mystery_box", 2));
    check(inv::diagnostic_count155(state) == 1 &&
              inv::evaluate_backpack155(state, "pack")
                  .withheld,
          "unknown slot item diagnosed and withheld");
    heal_to_ok(state, "unknown slot item heal");
    check(state.backpacks[0].slots.size() == 1,
          "unknown slot removed disclosed");
  }
  {
    inv::State155 state = base_state();
    state.backpacks[0].slots.push_back(
        inv::make_slot155("harbor_rope", 0));
    check(inv::diagnostic_count155(state) == 1,
          "empty stack diagnosed");
    heal_to_ok(state, "empty stack heal");
  }
  {
    // Over-limit stack splits when capacity allows.
    inv::State155 state = base_state();
    state.backpacks[0].slots[0].count = 25;
    check(inv::diagnostic_count155(state) == 1,
          "stack over limit diagnosed");
    heal_to_ok(state, "stack over limit split heal");
    check(state.backpacks[0].slots.size() == 3 &&
              inv::summary155(state).unit_count == 25,
          "split preserves units 10+10+5");
  }
  {
    // No slot capacity to split into: clamp disclosed.
    inv::State155 state = base_state();
    state.backpacks[0].slot_capacity = 1;
    state.backpacks[0].slots[0].count = 25;
    std::string healed;
    check(inv::heal_first155(&state, &healed).empty() &&
              contains(healed, "clamped") &&
              state.backpacks[0].slots[0].count == 10,
          "over-limit clamp disclosed when no capacity");
    heal_to_ok(state, "clamped stack heal to ok");
  }
  {
    inv::State155 state = base_state();
    state.backpacks[0].slots[0].count = 3;
    state.backpacks[0].slots.push_back(
        inv::make_slot155("lamp_oil", 2));
    check(inv::diagnostic_count155(state) == 1,
          "mergeable stacks diagnosed");
    heal_to_ok(state, "mergeable stacks heal");
    check(state.backpacks[0].slots.size() == 1 &&
              state.backpacks[0].slots[0].count == 5,
          "merged into one slot, units preserved");
  }
  {
    inv::State155 state = base_state();
    state.backpacks[0].max_weight_grams = 2000;
    const std::vector<inv::Diagnostic155> diagnostics =
        inv::diagnostics155(state);
    check(diagnostics.size() == 1 &&
              contains(diagnostics[0].detail,
                       "over_by_grams=400"),
          "overweight named with over-by grams");
    heal_to_ok(state, "overweight heal");
    check(state.backpacks[0].slots[0].count == 6,
          "overweight trim disclosed units");
  }
  {
    inv::State155 state = base_state();
    state.backpacks[0].slot_capacity = 1;
    state.backpacks[0].slots.push_back(
        inv::make_slot155("harbor_rope", 1));
    check(inv::diagnostic_count155(state) == 1,
          "slot capacity exceeded diagnosed");
    heal_to_ok(state, "slot capacity heal");
    check(state.backpacks[0].slot_capacity == 2,
          "slot capacity raised disclosed");
  }
  {
    inv::State155 state = base_state();
    state.capacity = 2;
    check(inv::diagnostic_count155(state) == 1,
          "authored item capacity diagnosed");
    heal_to_ok(state, "item capacity heal");
  }
  {
    inv::State155 state = base_state();
    state.max_backpacks = 1;
    inv::Backpack155 other =
        inv::make_backpack155("other", "Other", 4, 1000);
    state.backpacks.push_back(other);
    check(inv::diagnostic_count155(state) == 1,
          "authored max backpacks diagnosed");
    heal_to_ok(state, "max backpacks heal");
  }
  {
    inv::State155 state = base_state();
    state.max_slots_per_backpack = 1;
    state.backpacks[0].slots.push_back(
        inv::make_slot155("harbor_rope", 1));
    check(inv::diagnostic_count155(state) == 1,
          "authored max slots diagnosed");
    heal_to_ok(state, "max slots heal");
  }
}

void test_edits_and_refusals() {
  inv::State155 state = base_state();
  check(inv::diagnostics155(state).empty(), "base clean");
  // Add fills the existing stack first, then opens
  // a chunked new slot: oil 8 + 5 -> 10 + 3.
  check(inv::add_to_backpack155(&state, "pack", "lamp_oil",
                                5)
            .empty(),
        "add fills existing stack");
  check(state.backpacks[0].slots.size() == 2 &&
            state.backpacks[0].slots[0].count == 10 &&
            state.backpacks[0].slots[1].count == 3,
        "add chunked 10+3");
  // Rope 25 chunks by its limit of 20.
  check(inv::add_to_backpack155(&state, "pack",
                                "harbor_rope", 25)
            .empty(),
        "add rope chunked");
  check(state.backpacks[0].slots.size() == 4 &&
            state.backpacks[0].slots[2].count == 20 &&
            state.backpacks[0].slots[3].count == 5,
        "rope slots 20+5");
  expect_refusal(
      state,
      [&] {
        return inv::add_to_backpack155(&state, "pack",
                                       "iron_sword", 1);
      },
      "SlotCapacityExceeded",
      "add beyond slot capacity refused by name");
  expect_refusal(
      state,
      [&] {
        return inv::add_to_backpack155(&state, "pack",
                                       "ghost_item", 1);
      },
      "ItemUnknown", "add unknown item refused");
  expect_refusal(
      state,
      [&] {
        return inv::add_to_backpack155(&state, "pack",
                                       "lamp_oil", 0);
      },
      "AddCountInvalid", "add zero refused");
  expect_refusal(
      state,
      [&] {
        return inv::add_to_backpack155(&state, "ghost",
                                       "lamp_oil", 1);
      },
      "BackpackUnknown", "add to unknown backpack refused");
  // Overweight refusal: known total is
  // 13*300 + 25*500 = 16400 g.
  check(inv::summary155(state).total_weight_grams == 16400,
        "known total weight pure function");
  check(inv::set_backpack_limits155(&state, "pack", 4,
                                    17000)
            .empty(),
        "tighten max weight above total");
  expect_refusal(
      state,
      [&] {
        return inv::add_to_backpack155(&state, "pack",
                                       "harbor_rope", 2);
      },
      "Overweight", "add making overweight refused by name");
  // Remove units from the last stacks first.
  check(inv::remove_from_backpack155(&state, "pack",
                                     "harbor_rope", 15)
            .empty(),
        "remove units");
  check(state.backpacks[0].slots.size() == 3 &&
            state.backpacks[0].slots[2].count == 10,
        "remove took last stack first");
  expect_refusal(
      state,
      [&] {
        return inv::remove_from_backpack155(
            &state, "pack", "harbor_rope", 99);
      },
      "InsufficientUnits", "remove too many refused");
  // Rename rewrites slot references atomically.
  check(inv::rename_item_id155(&state, "lamp_oil",
                               "lamp_oil_flask")
            .empty(),
        "rename item id");
  check(state.backpacks[0].slots[0].item_id ==
                "lamp_oil_flask" &&
            state.find_item("lamp_oil") == nullptr,
        "rename rewrote slots");
  expect_refusal(
      state,
      [&] {
        return inv::rename_item_id155(&state, "harbor_rope",
                                      "lamp_oil_flask");
      },
      "DuplicateItemId", "rename to existing id refused");
  expect_refusal(
      state,
      [&] { return inv::remove_item155(&state, "harbor_rope"); },
      "UnknownSlotItem",
      "remove referenced item refused by name");
  check(inv::remove_item155(&state, "iron_sword").empty(),
        "remove unreferenced item");
  expect_refusal(
      state,
      [&] {
        return inv::set_item_stack_limit155(
            &state, "lamp_oil_flask", 5);
      },
      "StackOverLimit",
      "shrink stack limit below carried refused");
  expect_refusal(
      state,
      [&] {
        return inv::set_item_unit_weight155(
            &state, "lamp_oil_flask", -1);
      },
      "InvalidUnitWeight", "negative unit weight refused");
  expect_refusal(
      state,
      [&] {
        return inv::set_item_name155(&state, "lamp_oil_flask",
                                     "");
      },
      "EmptyItemName", "blank item name refused");
  expect_refusal(
      state,
      [&] {
        return inv::set_item_value155(&state, "lamp_oil_flask",
                                      -3);
      },
      "InvalidValue", "negative value refused");
  expect_refusal(
      state, [&] { return inv::add_item155(&state, rope()); },
      "DuplicateItemId", "add duplicate item refused");
  expect_refusal(
      state,
      [&] {
        return inv::add_backpack155(
            &state,
            inv::make_backpack155("pack", "Pack", 4, 1000));
      },
      "DuplicateBackpackId", "add duplicate backpack refused");
  expect_refusal(
      state, [&] { return inv::set_capacity155(&state, 1); },
      "CapacityExceeded", "shrink capacity refused");
  expect_refusal(
      state,
      [&] {
        return inv::set_backpack_limits155(&state, "pack", 2,
                                           17000);
      },
      "SlotCapacityExceeded",
      "shrink slot capacity below slots refused");
  check(inv::set_item_category155(&state, "lamp_oil_flask",
                                  inv::Category155::Misc)
            .empty() &&
            inv::set_item_rarity155(&state, "lamp_oil_flask",
                                    inv::Rarity155::Rare)
                .empty() &&
            inv::set_item_description155(
                &state, "lamp_oil_flask", "Refilled flask.")
                .empty() &&
            inv::set_item_value155(&state, "lamp_oil_flask",
                                   9)
                .empty(),
        "definition field edits");
  check(contains(inv::add_item155(nullptr, oil()),
                 "NullTarget"),
        "null state refused by name");

  // Merge / split stacks.
  inv::State155 stacks = base_state();
  stacks.backpacks[0].slots[0].count = 3;
  stacks.backpacks[0].slots.push_back(
      inv::make_slot155("lamp_oil", 2));
  check(inv::diagnostic_count155(stacks) == 1,
        "mergeable pre-existing diagnostic");
  check(inv::merge_stacks155(&stacks, "pack", 1, 0).empty() &&
            stacks.backpacks[0].slots.size() == 1 &&
            stacks.backpacks[0].slots[0].count == 5 &&
            inv::diagnostics155(stacks).empty(),
        "merge stacks into one");
  expect_refusal(
      stacks,
      [&] { return inv::merge_stacks155(&stacks, "pack", 0, 0); },
      "MergeSameSlot", "merge same slot refused");
  check(inv::add_to_backpack155(&stacks, "pack",
                                "harbor_rope", 20)
            .empty(),
        "add full rope stack");
  expect_refusal(
      stacks,
      [&] { return inv::merge_stacks155(&stacks, "pack", 0, 1); },
      "MergeItemMismatch", "merge different items refused");
  // Splitting a full rope stack 20 -> 12 + 8 would
  // create mergeable stacks (they collapse back to
  // one slot), so it is refused by name; splitting
  // an over-limit stack 25 -> 17 + 8 cannot
  // collapse and clears the defect.
  expect_refusal(
      stacks,
      [&] { return inv::split_stack155(&stacks, "pack", 1, 8); },
      "MergeableStacks",
      "split full stack creating mergeable refused");
  stacks.backpacks[0].slots[1].count = 25;
  check(inv::diagnostic_count155(stacks) == 1,
        "over-limit stack before split");
  check(inv::split_stack155(&stacks, "pack", 1, 8).empty() &&
            stacks.backpacks[0].slots.size() == 3 &&
            stacks.backpacks[0].slots[1].count == 17 &&
            stacks.backpacks[0].slots[2].count == 8 &&
            inv::diagnostics155(stacks).empty(),
        "split over-limit stack 17+8 clean");
  expect_refusal(
      stacks,
      [&] { return inv::split_stack155(&stacks, "pack", 0, 2); },
      "MergeableStacks",
      "split creating mergeable stacks refused");
  expect_refusal(
      stacks,
      [&] { return inv::split_stack155(&stacks, "pack", 0, 5); },
      "SplitCountInvalid", "split whole stack refused");
  expect_refusal(
      stacks,
      [&] { return inv::split_stack155(&stacks, "pack", 0, 0); },
      "SplitCountInvalid", "split zero refused");
  check(inv::swap_slots155(&stacks, "pack", 0, 2).empty() &&
            stacks.backpacks[0].slots[0].item_id ==
                "harbor_rope",
        "swap slots");
  check(inv::set_slot_count155(&stacks, "pack", 2, 4)
            .empty(),
        "set slot count");
  expect_refusal(
      stacks,
      [&] {
        return inv::set_slot_count155(&stacks, "pack", 2, 0);
      },
      "EmptyStack", "set slot count zero refused");
  expect_refusal(
      stacks,
      [&] { return inv::remove_slot155(&stacks, "pack", 99); },
      "SlotUnknown", "remove unknown slot refused");
  check(inv::remove_slot155(&stacks, "pack", 2).empty(),
        "remove slot");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  inv::State155 demo = inv::make_demo_state155();
  check(inv::add_item155(
            &demo,
            inv::make_item155(
                "salt_pouch", "Salt pouch",
                inv::Category155::Material,
                inv::Rarity155::Common, 5, 100, 3,
                "A pouch of coarse salt."))
            .empty() &&
            inv::diagnostic_count155(demo) == 5,
        "unrelated edit allowed beside diagnostics");
  heal_to_ok(demo, "demo heal after unrelated edit");
  check(inv::clear155(&demo).empty() &&
            demo.items.empty() && demo.backpacks.empty(),
        "clear");
  check(inv::load_demo155(&demo).empty() &&
            inv::diagnostic_count155(demo) == 5,
        "load demo");
}

void test_serialization() {
  inv::State155 demo = inv::make_demo_state155();
  const std::string text = inv::serialize155(demo);
  inv::State155 restored;
  check(inv::deserialize155(text, &restored).empty() &&
            restored == demo &&
            inv::serialize155(restored) == text &&
            inv::diagnostic_count155(restored) == 5,
        "demo round-trip exact, diagnostics preserved");
  heal_to_ok(demo, "heal before healed round-trip");
  inv::State155 healed_restored;
  check(inv::deserialize155(inv::serialize155(demo),
                            &healed_restored)
                .empty() &&
            healed_restored == demo &&
            inv::summary155(healed_restored).status == "ok",
        "healed round-trip exact");
  // Escaped name / description round-trip exact.
  inv::State155 escaped = base_state();
  escaped.items[0].name = "Lamp oil (refilled) 100%";
  escaped.items[0].description =
      "Quote \"inside\" and a slash / here.";
  inv::State155 escaped_restored;
  check(inv::deserialize155(inv::serialize155(escaped),
                            &escaped_restored)
                .empty() &&
            escaped_restored == escaped,
        "escaped text round-trip exact");

  const std::string good =
      inv::serialize155(inv::make_demo_state155());
  const auto mutated = [&good](const char* from,
                               const char* to) {
    std::string copy = good;
    const std::size_t at = copy.find(from);
    check(at != std::string::npos, "mutation anchor present");
    if (at != std::string::npos)
      copy.replace(at, std::strlen(from), to);
    return copy;
  };
  const auto expect_malformed = [](const std::string& bad,
                                   const char* needle,
                                   const char* what) {
    inv::State155 target = base_state();
    const std::string before = inv::serialize155(target);
    const std::string error =
        inv::deserialize155(bad, &target);
    check(!error.empty() && contains(error, needle), what);
    check(inv::serialize155(target) == before,
          "malformed refusal byte-identical");
  };
  expect_malformed(mutated("weftforge-inventory155 1",
                           "weftforge-inventory155 2"),
                   "Malformed", "bad header refused");
  expect_malformed(mutated("authored_only=1",
                           "authored_only=0"),
                   "AuthoredOnlyRequired",
                   "authored_only=0 refused");
  expect_malformed(mutated("capacity=64", "capacity=064"),
                   "Malformed",
                   "non-canonical capacity refused");
  expect_malformed(mutated("capacity=64", "capacity=999"),
                   "Malformed", "capacity range refused");
  expect_malformed(mutated("items count=5",
                           "items count=999"),
                   "Malformed", "items count range refused");
  expect_malformed(mutated("items count=5", "items count=05"),
                   "Malformed",
                   "non-canonical items count refused");
  expect_malformed(mutated("category=material",
                           "category=bogus"),
                   "Malformed", "bad category refused");
  expect_malformed(mutated("rarity=common", "rarity=mythic"),
                   "Malformed", "bad rarity refused");
  expect_malformed(mutated("stack_limit=20",
                           "stack_limit=-1"),
                   "Malformed", "negative stack limit refused");
  expect_malformed(mutated("stack_limit=20",
                           "stack_limit=100001"),
                   "Malformed",
                   "stack limit range refused");
  expect_malformed(mutated("unit_weight_grams=500",
                           "unit_weight_grams=0500"),
                   "Malformed",
                   "non-canonical unit weight refused");
  expect_malformed(mutated("name=Harbor%20rope",
                           "name=Harbor rope"),
                   "Malformed", "unescaped space refused");
  expect_malformed(mutated("name=Harbor%20rope",
                           "name=Harbor%2frope"),
                   "Malformed", "lowercase escape refused");
  expect_malformed(mutated("id=harbor_rope",
                           "id=Harbor_rope"),
                   "ItemIdInvalid", "invalid item id refused");
  expect_malformed(mutated("slot_capacity=8",
                           "slot_capacity=999"),
                   "Malformed", "slot capacity range refused");
  expect_malformed(mutated("max_weight_grams=10000",
                           "max_weight_grams=10x00"),
                   "Malformed", "bad max weight refused");
  expect_malformed(mutated("slots=4", "slots=04"),
                   "Malformed",
                   "non-canonical slots count refused");
  expect_malformed(mutated("slot item=harbor_rope count=5",
                           "slot item=harbor_rope count=05"),
                   "Malformed",
                   "non-canonical slot count refused");
  expect_malformed(mutated("slot item=harbor_rope count=5",
                           "slot item=harbor_rope"),
                   "Malformed", "slot shape refused");
  expect_malformed(good.substr(0, good.size() - 4),
                   "Malformed", "missing end refused");
  expect_malformed(good + "extra\n", "Malformed",
                   "trailing text refused");
  check(contains(inv::deserialize155(good, nullptr),
                 "NullTarget"),
        "null deserialize target refused");
}

// Headless frame evidence: the real draw_quest
// with the quest153, dialogue154 and inventory155
// sections inside, CPU-rasterized.
// EditorApp::frame needs an RHI device, so this is
// the real panel window, not a captured whole
// EditorApp frame.
std::vector<std::uint8_t> rasterize(
    const std::uint8_t* atlas_rgba, int atlas_w, int atlas_h,
    const th::Color& bg, int width, int height) {
  std::vector<std::uint8_t> image(
      static_cast<std::size_t>(width) *
          static_cast<std::size_t>(height) * 4,
      255);
  for (std::size_t i = 0; i + 3 < image.size(); i += 4) {
    image[i] = bg.r;
    image[i + 1] = bg.g;
    image[i + 2] = bg.b;
    image[i + 3] = 255;
  }
  const ImDrawData* draw = ImGui::GetDrawData();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "raster draw data present");
  if (draw == nullptr) return image;
  for (int list_index = 0; list_index < draw->CmdListsCount;
       ++list_index) {
    const ImDrawList* list = draw->CmdLists[list_index];
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
      const int clip_x0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.x)));
      const int clip_y0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.y)));
      const int clip_x1 = std::min(
          width, static_cast<int>(std::ceil(cmd.ClipRect.z)));
      const int clip_y1 = std::min(
          height, static_cast<int>(std::ceil(cmd.ClipRect.w)));
      for (unsigned int e = 0; e + 2 < cmd.ElemCount; e += 3) {
        const ImDrawVert& a =
            list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset + e]];
        const ImDrawVert& b = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 1]];
        const ImDrawVert& c = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 2]];
        const float area = (b.pos.x - a.pos.x) *
                               (c.pos.y - a.pos.y) -
                           (b.pos.y - a.pos.y) *
                               (c.pos.x - a.pos.x);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(
            clip_x0,
            static_cast<int>(std::floor(std::min(
                a.pos.x, std::min(b.pos.x, c.pos.x)))));
        const int x1 = std::min(
            clip_x1,
            static_cast<int>(std::ceil(std::max(
                a.pos.x, std::max(b.pos.x, c.pos.x)))));
        const int y0 = std::max(
            clip_y0,
            static_cast<int>(std::floor(std::min(
                a.pos.y, std::min(b.pos.y, c.pos.y)))));
        const int y1 = std::min(
            clip_y1,
            static_cast<int>(std::ceil(std::max(
                a.pos.y, std::max(b.pos.y, c.pos.y)))));
        for (int y = y0; y < y1; ++y) {
          for (int x = x0; x < x1; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float w0 = ((b.pos.x - px) * (c.pos.y - py) -
                              (b.pos.y - py) * (c.pos.x - px)) /
                             area;
            const float w1 = ((c.pos.x - px) * (a.pos.y - py) -
                              (c.pos.y - py) * (a.pos.x - px)) /
                             area;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            const float u = w0 * a.uv.x + w1 * b.uv.x +
                            w2 * c.uv.x;
            const float v = w0 * a.uv.y + w1 * b.uv.y +
                            w2 * c.uv.y;
            const int tx = std::clamp(
                static_cast<int>(u * static_cast<float>(atlas_w)),
                0, atlas_w - 1);
            const int ty = std::clamp(
                static_cast<int>(v * static_cast<float>(atlas_h)),
                0, atlas_h - 1);
            const std::size_t texel =
                (static_cast<std::size_t>(ty) *
                     static_cast<std::size_t>(atlas_w) +
                 static_cast<std::size_t>(tx)) *
                4;
            const ImDrawVert* verts[3] = {&a, &b, &c};
            const float weights[3] = {w0, w1, w2};
            float src[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            for (int k = 0; k < 3; ++k) {
              const std::uint32_t col = verts[k]->col;
              src[0] += weights[k] *
                        static_cast<float>(col & 0xffu);
              src[1] += weights[k] *
                        static_cast<float>((col >> 8) & 0xffu);
              src[2] += weights[k] *
                        static_cast<float>((col >> 16) & 0xffu);
              src[3] += weights[k] *
                        static_cast<float>((col >> 24) & 0xffu);
            }
            const float alpha =
                (src[3] / 255.0f) *
                (static_cast<float>(atlas_rgba[texel + 3]) /
                 255.0f);
            if (alpha <= 0.0f) continue;
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            for (int ch = 0; ch < 3; ++ch) {
              const float tex = static_cast<float>(
                  atlas_rgba[texel + static_cast<std::size_t>(ch)]);
              const float shaded = src[ch] * tex / 255.0f;
              const float dst =
                  static_cast<float>(image[pixel + ch]);
              image[pixel + ch] = static_cast<std::uint8_t>(
                  std::clamp(shaded * alpha + dst * (1.0f - alpha),
                             0.0f, 255.0f));
            }
            image[pixel + 3] = 255;
          }
        }
      }
    }
  }
  return image;
}

std::size_t count_non_clear(const std::vector<std::uint8_t>& img,
                            const th::Color& bg) {
  std::size_t count = 0;
  for (std::size_t i = 0; i + 3 < img.size(); i += 4)
    if (img[i] != bg.r || img[i + 1] != bg.g ||
        img[i + 2] != bg.b)
      ++count;
  return count;
}

bool png_sig_ok(const std::vector<std::uint8_t>& png) {
  const std::uint8_t sig[8] = {137, 80, 78, 71,
                               13,  10, 26, 10};
  if (png.size() < 24) return false;
  for (int i = 0; i < 8; ++i)
    if (png[static_cast<std::size_t>(i)] != sig[i])
      return false;
  return true;
}
std::uint32_t png_be32(const std::vector<std::uint8_t>& png,
                       std::size_t at) {
  return (static_cast<std::uint32_t>(png[at]) << 24) |
         (static_cast<std::uint32_t>(png[at + 1]) << 16) |
         (static_cast<std::uint32_t>(png[at + 2]) << 8) |
         png[at + 3];
}

void write_evidence_png(const std::string& dir,
                        const char* name,
                        const std::vector<std::uint8_t>& image,
                        int width, int height) {
  std::filesystem::create_directories(dir);
  const std::string path = dir + "/" + name;
  const int written = stbi_write_png(
      path.c_str(), width, height, 4, image.data(), width * 4);
  check(written != 0, "evidence png written");
  std::ifstream in(path, std::ios::binary);
  std::vector<std::uint8_t> png(
      (std::istreambuf_iterator<char>(in)),
      std::istreambuf_iterator<char>());
  check(png_sig_ok(png), "evidence png signature");
  check(png_be32(png, 16) == static_cast<std::uint32_t>(width) &&
            png_be32(png, 20) ==
                static_cast<std::uint32_t>(height),
        "evidence png IHDR dimensions");
  check(png.size() > 5000, "evidence png size sane");
  std::printf("EVIDENCE png=%s bytes=%zu canvas=%dx%d\n",
              path.c_str(), png.size(), width, height);
}

q64::QuestPanel sample_panel() {
  q64::QuestPanel panel;
  q64::Quest quest;
  quest.id = "harbor_intro";
  quest.title = "Harbor intro";
  q64::Objective objective;
  objective.id = "stack_crates";
  objective.type = q64::ObjectiveType::Collect;
  objective.target_id = "harbor_crate";
  objective.required_count = 5;
  quest.objectives.push_back(objective);
  q64::Reward reward;
  reward.kind = q64::RewardKind::Xp;
  reward.amount = 100;
  quest.rewards.push_back(reward);
  check(q64::add_quest(&panel, quest).empty(),
        "frame quest64 add quest");
  q64::DialogueTree tree;
  tree.id = "keeper_talk";
  tree.quest_id = "harbor_intro";
  tree.start_node_id = "start";
  q64::DialogueNode start;
  start.id = "start";
  start.speaker = "Keeper";
  start.text = "Stack the crates, then we talk.";
  q64::DialogueChoice choice;
  choice.id = "continue";
  choice.text = "Continue";
  choice.next_node_id = "end";
  start.choices.push_back(choice);
  q64::DialogueNode end;
  end.id = "end";
  end.speaker = "Keeper";
  end.text = "Good work.";
  end.is_terminal = true;
  tree.nodes.push_back(start);
  tree.nodes.push_back(end);
  check(q64::add_dialogue(&panel, tree).empty(),
        "frame quest64 add dialogue");
  check(q64::validate_panel(panel).empty(),
        "frame quest64 panel validates");
  return panel;
}

struct Frame155 {
  p79::QuestState state;
  q64::QuestPanel panel;
  p79::QuestResult result;
};

void render_frame155(Frame155& frame, UiContext& ui, int width,
                     int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p79::draw_quest("Quest / Dialogue###quest",
                                 &frame.state, &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "quest panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 3000;
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font = ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0,
          "frame font pixels");
    const th::Color bg = th::gray(18);
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000, "frame ink");
    write_evidence_png(dir, name, image, width, height);
    return image;
  };

  Frame155 frame;
  frame.panel = sample_panel();
  frame.state.selected_dialogue = "keeper_talk";
  q153::State153& chain = frame.state.quest153;
  check(q153::load_demo153(&chain).empty(),
        "frame load quest153 demo");
  d154::State154& dialogue = frame.state.dialogue154;
  check(d154::load_demo154(&dialogue).empty(),
        "frame load dialogue154 demo");
  inv::State155& inventory = frame.state.inventory155;
  check(inv::load_demo155(&inventory).empty(),
        "frame load authored demo");
  inventory.last_status =
      "loaded authored demo (5 item definitions, 3 "
      "backpack rows, 2 distinct, 5 named diagnostics; "
      "authored data only, nothing is picked up)";
  inventory.last_error =
      "Inventory155Overweight:subject=broken_pack:field="
      "weight:total_weight_grams=6500:max_weight_grams="
      "6400:over_by_grams=100";
  render_frame155(frame, ui, width, height);
  const inv::Probe155& probe = frame.result.inventory155_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.quests_shown == 1 &&
            frame.result.dialogues_shown == 1 &&
            !frame.result.executed &&
            frame.result.quest153_probe.diagnostic_count ==
                5 &&
            frame.result.dialogue154_probe.diagnostic_count ==
                5 &&
            probe.item_count == 5 &&
            probe.backpack_count == 3 &&
            probe.slot_count == 8 &&
            probe.unit_count == 28 &&
            probe.total_weight_grams == 12250 &&
            probe.diagnostic_count == 5 &&
            probe.item_rows.size() == 5 &&
            probe.slot_rows.size() == 12 &&
            probe.diagnostics.size() == 5 &&
            probe.authored_only,
        "inventory section inside quest panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_pickup=NOT_DONE") &&
            contains(probe.footer, "economy=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("inventory155_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en quest panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 5; ++step)
    check(inv::heal_first155(&inventory, nullptr).empty(),
          "frame heal step");
  inventory.last_error.clear();
  inventory.last_status =
      "all diagnostics healed (overweight trimmed, "
      "sword stack split, unknown slot removed, "
      "lamp_oil stacks merged, duplicate dropped; "
      "runtime pickup NOT_DONE)";
  render_frame155(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.backpack_count == 2 &&
            probe.slot_count == 7 &&
            probe.unit_count == 26 &&
            probe.total_weight_grams == 11950 &&
            probe.summary.status == "ok" &&
            probe.slot_rows.size() == 7 &&
            probe.slot_rows[0].item_id == "harbor_rope" &&
            probe.slot_rows[0].status == "ok" &&
            probe.item_rows[0].carried_units == 5,
        "healed inventory stands in frame, rows read");
  (void)capture("inventory155_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::QuestResult null_result = p79::draw_quest(
      "Quest / Dialogue###quest", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "quest panel null state refused by name");
  inv::SectionResult155 null_section =
      inv::render_section155(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "inventory section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance155-20261227";
  test_verdict_and_demo();
  test_packing_legitimacy();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor155 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
