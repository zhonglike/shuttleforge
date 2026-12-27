// One-hundred-sixtieth cut B group: editor loot
// table definition upgrade data layer
// (editor_loot160.h), mounted as a section of
// the existing Quest / Dialogue panel (panels79
// draw_quest over quest64, directly below the
// craft159 section and above the skill156
// section; no loot panel exists in the registry
// and tables reference the item table that panel
// already authors). Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - loot table definitions (id, name, rolls,
//     pity threshold and pity entry) with
//     weighted entries (item reference, weight,
//     quantity range, rarity tier) over the
//     inventory155 item definitions; weight
//     share, tier share, expected quantity /
//     value per open and pity expectation as
//     pure functions withheld by name;
//   - named diagnostics (duplicate item / table
//     id, empty names, invalid item value, empty
//     entries, invalid rolls, unknown item,
//     duplicate entry, invalid weight, invalid
//     quantity range, pity threshold / entry
//     defects, authored capacity) healed one at
//     a time, strictly reducing, until summary
//     ok; no pity authored and an entry tier
//     differing from the item rarity are
//     legitimate and never diagnosed;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Quest / Dialogue panel frames (the
//     real draw_quest with the loot160 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime loot NOT_DONE,
// persistence NOT_DONE; real window / real click
// / GPU NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor160.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance160-20261227).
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
#include "weftforge/editor/editor_craft159.h"
#include "weftforge/editor/editor_dialogue154.h"
#include "weftforge/editor/editor_inventory155.h"
#include "weftforge/editor/editor_loot160.h"
#include "weftforge/editor/editor_panels79.h"
#include "weftforge/editor/editor_quest153.h"
#include "weftforge/editor/editor_quest64.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_shop158.h"
#include "weftforge/editor/editor_skill156.h"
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
bool near(double a, double b) {
  return std::fabs(a - b) < 1e-9;
}

namespace lt = wf::editor::loot160;
namespace cr = wf::editor::craft159;
namespace q64 = wf::editor::quest64;
namespace q153 = wf::editor::quest153;
namespace d154 = wf::editor::dialogue154;
namespace inv = wf::editor::inventory155;
namespace sh = wf::editor::shop158;
namespace sk = wf::editor::skill156;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const lt::Diagnostic160* diag_of(
    const std::vector<lt::Diagnostic160>& diagnostics,
    lt::DiagnosticKind160 kind, const char* subject) {
  for (const lt::Diagnostic160& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

lt::ItemDef160 herb() {
  return lt::make_item160("herb", "Herb",
                          lt::Category160::Material,
                          lt::Rarity160::Common, 50, 40, 12,
                          "A bitter field herb.");
}
lt::ItemDef160 gem() {
  return lt::make_item160("gem", "Gem", lt::Category160::Misc,
                          lt::Rarity160::Rare, 5, 60, 200,
                          "A cut gem.");
}

// A clean two-item, one-table state: rolls 2,
// pity threshold 4 on gem, herb weight 3 qty
// 1-2 common, gem weight 1 qty 1-1 rare.
lt::State160 clean_state() {
  lt::State160 state;
  state.items.push_back(herb());
  state.items.push_back(gem());
  lt::Table160 table =
      lt::make_table160("cache", "Cache", 2, 4, "gem");
  table.entries.push_back(
      lt::make_entry160("herb", 3, 1, 2, lt::Tier160::Common));
  table.entries.push_back(
      lt::make_entry160("gem", 1, 1, 1, lt::Tier160::Rare));
  state.tables.push_back(table);
  return state;
}

void test_verdict_and_demo() {
  check(!lt::kRealWindowVerified && !lt::kRealClickVerified &&
            !lt::kGpuVerified && !lt::kRegisteredAsPanel &&
            lt::kEmbeddedInQuestPanel &&
            lt::kEditorAppMounted && !lt::kRuntimeLootDone &&
            !lt::kPersistenceDone && lt::kAuthoredLootOnly &&
            lt::kAppPanelCount160 == 68 &&
            lt::kI18nEntryCount160 == 114 &&
            lt::kCjkMergeCount160 == 359 &&
            !lt::kA3Authorized && !lt::kBeyondUeClaimed,
        "verdict flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  const auto codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114 &&
            codepoints.merge_codepoints.size() == 359,
        "CJK atlas merge 359 ripple zero");
  check(contains(lt::claim_runtime_loot160(),
                 "RuntimeLootNotDone"),
        "runtime loot claim named");
  check(contains(lt::claim_persistence160(),
                 "PersistenceNotDone"),
        "persistence claim named");
  check(contains(lt::claim_real_window160(),
                 "RealWindowNotVerified"),
        "real window claim named");

  lt::State160 demo = lt::make_demo_state160();
  check(lt::validate_state160(demo).empty(),
        "demo validates structurally");
  const lt::Summary160 summary = lt::summary160(demo);
  check(summary.item_count == 6 &&
            summary.distinct_item_count == 6 &&
            summary.table_count == 5 &&
            summary.distinct_table_count == 4 &&
            summary.entry_count == 11 &&
            near(summary.total_expected_units, 21.35) &&
            near(summary.total_expected_value, 158.4) &&
            summary.withheld_table_count == 4 &&
            summary.pity_withheld_count == 4 &&
            summary.diagnostic_count == 6 &&
            summary.definition_count == 1 &&
            summary.reference_count == 3 &&
            summary.pity_count == 1 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo summary exact");
  const std::vector<lt::Diagnostic160> diagnostics =
      lt::diagnostics160(demo);
  check(diagnostics.size() == 6 &&
            diagnostics[0].kind ==
                lt::DiagnosticKind160::UnknownItem &&
            diagnostics[0].subject == "goblin_cache" &&
            diagnostics[1].kind ==
                lt::DiagnosticKind160::InvalidQuantityRange &&
            diagnostics[1].subject == "boss_chest" &&
            diagnostics[2].kind ==
                lt::DiagnosticKind160::DuplicateEntry &&
            diagnostics[2].subject == "herb_patch" &&
            diagnostics[3].kind ==
                lt::DiagnosticKind160::InvalidRolls &&
            diagnostics[3].subject == "shrine_offering" &&
            diagnostics[4].kind ==
                lt::DiagnosticKind160::PityEntryDangling &&
            diagnostics[4].subject == "shrine_offering" &&
            diagnostics[5].kind ==
                lt::DiagnosticKind160::DuplicateTableId &&
            diagnostics[5].subject == "goblin_cache",
        "demo exactly six diagnostics in order");
  check(contains(diagnostics[0].detail,
                 "Loot160UnknownItem:subject=goblin_cache") &&
            contains(diagnostics[4].detail,
                     "pity_item=gem:not_an_entry"),
        "demo diagnostics named in detail");
  const lt::TableEvaluation160 goblin =
      lt::evaluate_table160(demo, "goblin_cache");
  check(goblin.known && goblin.withheld &&
            contains(goblin.status,
                     "reason=DuplicateTableId") &&
            goblin.pity_withheld &&
            contains(goblin.pity_status,
                     "reason=DuplicateTableId") &&
            goblin.total_weight == 100 &&
            near(goblin.expected_units, 15.15) &&
            near(goblin.expected_value, 89.7),
        "goblin withheld by name, known totals stand");
  const lt::TableEvaluation160 shrine =
      lt::evaluate_table160(demo, "shrine_offering");
  check(shrine.withheld &&
            contains(shrine.status, "reason=InvalidRolls") &&
            shrine.pity_withheld &&
            contains(shrine.pity_status,
                     "reason=PityEntryDangling"),
        "shrine totals and pity withheld by name");
  const lt::TableEvaluation160 unknown =
      lt::evaluate_table160(demo, "no_such_table");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "reason=UnknownTable"),
        "unknown table evaluation withheld by name");
  check(contains(lt::describe160(demo), "loot160") &&
            contains(lt::describe160(demo), "registry=68") &&
            contains(lt::describe160(demo),
                     "runtime_loot=NOT_DONE") &&
            contains(lt::describe160(demo),
                     "diagnostics=6"),
        "describe demo caliber");

  // Heal one at a time, strictly reducing 6..0.
  const char* healed_kinds[6] = {
      "UnknownItem:", "InvalidQuantityRange:",
      "DuplicateEntry:", "InvalidRolls:",
      "PityEntryDangling:", "DuplicateTableId:"};
  for (int step = 0; step < 6; ++step) {
    std::string healed;
    check(lt::heal_first160(&demo, &healed).empty(),
          "demo heal step succeeds");
    check(contains(healed, healed_kinds[step]),
          "demo heal names its kind");
    check(lt::diagnostic_count160(demo) ==
              static_cast<std::size_t>(5 - step),
          "demo heal strictly reduces");
  }
  const lt::Summary160 healed_summary = lt::summary160(demo);
  check(healed_summary.status == "ok" &&
            healed_summary.table_count == 4 &&
            healed_summary.entry_count == 9 &&
            near(healed_summary.total_expected_units, 22.75) &&
            near(healed_summary.total_expected_value, 228.4) &&
            healed_summary.withheld_table_count == 0 &&
            healed_summary.pity_withheld_count == 1,
        "healed demo summary ok exact");
  std::string healed;
  const std::string before = lt::serialize160(demo);
  check(contains(lt::heal_first160(&demo, &healed),
                 "NoDiagnostic") &&
            lt::serialize160(demo) == before,
        "heal with no diagnostic refused byte-identical");
}

void test_probability() {
  lt::State160 state = lt::make_demo_state160();
  for (int step = 0; step < 6; ++step)
    check(lt::heal_first160(&state, nullptr).empty(),
          "probability heal step");
  const lt::Table160* goblin = state.find_table("goblin_cache");
  check(goblin != nullptr, "goblin table present");
  if (goblin == nullptr) return;
  check(lt::total_weight160(state, *goblin) == 100 &&
            near(lt::entry_share160(state, *goblin, 0), 0.6) &&
            near(lt::entry_share160(state, *goblin, 1), 0.3) &&
            near(lt::entry_share160(state, *goblin, 2), 0.1) &&
            near(lt::tier_share160(state, *goblin,
                                   lt::Tier160::Common),
                 0.9) &&
            near(lt::tier_share160(state, *goblin,
                                   lt::Tier160::Rare),
                 0.1) &&
            near(lt::tier_share160(state, *goblin,
                                   lt::Tier160::Epic),
                 0.0),
        "weight shares and tier shares exact");
  check(near(lt::average_quantity160(goblin->entries[0]),
             7.5) &&
            near(lt::expected_quantity_per_open160(
                     state, *goblin, 0),
                 13.5) &&
            near(lt::expected_quantity_per_open160(
                     state, *goblin, 2),
                 0.3) &&
            near(lt::expected_units_per_open160(state, *goblin),
                 15.15) &&
            near(lt::expected_value_per_open160(state, *goblin),
                 89.7),
        "expected quantity and value per open exact");
  const lt::TableEvaluation160 goblin_eval =
      lt::evaluate_table160(state, "goblin_cache");
  check(!goblin_eval.withheld && !goblin_eval.pity_withheld &&
            goblin_eval.status == "ok" &&
            goblin_eval.pity_status == "ok" &&
            near(goblin_eval.pity_share, 0.1) &&
            near(goblin_eval.pity_open_probability, 0.271) &&
            std::fabs(goblin_eval.expected_opens_to_pity -
                      3.5760031203592892) < 1e-12 &&
            std::fabs(goblin_eval.expected_pity_quantity -
                      0.27964181415466094) < 1e-12,
        "goblin pity expectation exact");
  // Independent loop form of the pity expectation.
  double loop_sum = 0.0;
  double dry_power = 1.0;
  for (int k = 0; k <= 10; ++k) {
    loop_sum += dry_power;
    dry_power *= 0.729;
  }
  check(std::fabs(loop_sum -
                  goblin_eval.expected_opens_to_pity) < 1e-12,
        "pity expectation matches dry-run sum");
  const lt::TableEvaluation160 boss =
      lt::evaluate_table160(state, "boss_chest");
  check(near(boss.expected_units, 4.3) &&
            near(boss.expected_value, 71.0) &&
            near(boss.pity_share, 0.3) &&
            near(boss.pity_open_probability, 0.51) &&
            std::fabs(boss.expected_opens_to_pity -
                      1.9336445349) < 1e-9 &&
            std::fabs(boss.expected_pity_quantity -
                      0.7757372013970364) < 1e-12,
        "boss pity expectation exact");
  const lt::TableEvaluation160 herb_patch =
      lt::evaluate_table160(state, "herb_patch");
  check(!herb_patch.withheld && herb_patch.pity_withheld &&
            contains(herb_patch.pity_status,
                     "reason=NoPityAuthored") &&
            near(herb_patch.expected_units, 2.3) &&
            near(herb_patch.expected_value, 17.7),
        "no pity authored legitimate, pity withheld named");
  const lt::TableEvaluation160 shrine =
      lt::evaluate_table160(state, "shrine_offering");
  check(!shrine.withheld && !shrine.pity_withheld &&
            near(shrine.pity_share, 1.0) &&
            near(shrine.expected_opens_to_pity, 1.0) &&
            near(shrine.expected_pity_quantity, 1.0) &&
            shrine.pity_item_id == "potion",
        "certain pity entry expectation exact");
  // Entry tier differing from item rarity is
  // authored and legitimate (shrine potion is a
  // common item at uncommon tier, healed clean).
  check(lt::diagnostic_count160(state) == 0,
        "tier differing from item rarity not diagnosed");
  const std::vector<lt::EntryRow160> rows =
      lt::entry_rows160(state);
  check(rows.size() == 9 && rows[2].item_id == "gem" &&
            rows[2].pity_entry && near(rows[2].share, 0.1) &&
            rows[2].tier == "rare" &&
            near(rows[2].expected_value, 60.0) &&
            rows[0].status == "ok",
        "entry rows read");
  const std::vector<lt::ItemRow160> item_rows =
      lt::item_rows160(state);
  check(item_rows.size() == 6 &&
            item_rows[5].item_id == "gem" &&
            item_rows[5].tables == 1 &&
            near(item_rows[5].expected_units, 0.3),
        "item rows read");
  // Known weight excludes unknown / duplicate /
  // non-positive entries, never guesses them in.
  lt::State160 messy = clean_state();
  messy.tables[0].entries.push_back(lt::make_entry160(
      "mystery", 100, 1, 1, lt::Tier160::Epic));
  messy.tables[0].entries.push_back(
      lt::make_entry160("herb", 100, 1, 1, lt::Tier160::Epic));
  check(lt::total_weight160(messy, messy.tables[0]) == 4 &&
            near(lt::entry_share160(messy, messy.tables[0], 1),
                 0.25) &&
            near(lt::entry_share160(messy, messy.tables[0], 2),
                 0.0) &&
            near(lt::entry_share160(messy, messy.tables[0], 3),
                 0.0),
        "known weight excludes unknown and duplicate");
  check(std::string(lt::tier_name160(lt::Tier160::Common)) ==
                "common" &&
            std::string(lt::tier_name160(
                lt::Tier160::Legendary)) == "legendary" &&
            lt::tier_rank160(lt::Tier160::Epic) == 3,
        "tier names and ranks");
  check(std::string(lt::diagnostic_kind_name160(
            lt::DiagnosticKind160::PityEntryDangling)) ==
            "PityEntryDangling",
        "diagnostic kind name");
  const lt::State160 demo = lt::make_demo_state160();
  const std::vector<lt::EntryRow160> demo_rows =
      lt::entry_rows160(demo);
  check(demo_rows.size() == 15 &&
            demo_rows[3].item_id == "mystery_relic" &&
            demo_rows[3].status == "UnknownItem" &&
            demo_rows[6].status == "InvalidQuantityRange" &&
            demo_rows[9].status == "DuplicateEntry" &&
            demo_rows[11].status == "DuplicateTableId",
        "demo entry row statuses named");
  const std::vector<lt::ItemRow160> demo_items =
      lt::item_rows160(demo);
  check(demo_items.size() == 6 &&
            demo_items[0].tables == 2 &&
            demo_items[2].tables == 2 &&
            demo_items[5].tables == 1,
        "demo item row table counts");
  const lt::Table160* shrine_table =
      demo.find_table("shrine_offering");
  check(shrine_table != nullptr &&
            lt::pity_entry160(*shrine_table) == nullptr &&
            near(lt::pity_share160(demo, *shrine_table), 0.0) &&
            near(lt::expected_opens_to_pity160(
                     demo, *shrine_table),
                 4.0),
        "dangling pity share zero, guarantee bound stands");
  lt::State160 clean = clean_state();
  check(lt::diagnostic_count160(clean) == 0 &&
            near(lt::entry_share160(clean, clean.tables[0], 0),
                 0.75) &&
            near(lt::pity_open_probability160(
                     clean, clean.tables[0]),
                 0.4375),
        "clean state shares and pity probability");
  check(contains(lt::describe160(clean), "summary=ok") &&
            contains(lt::describe160(clean),
                     "pity_withheld=0"),
        "describe clean caliber");
  check(lt::validate_state160(lt::State160()).empty() &&
            lt::summary160(lt::State160()).status == "ok",
        "default state clean");
  lt::State160 invalid = clean_state();
  invalid.authored_only = false;
  check(contains(lt::validate_state160(invalid),
                 "AuthoredOnlyRequired"),
        "authored-only structural refusal");
  invalid = clean_state();
  invalid.tables[0].rolls = lt::kMaxRolls160 + 1;
  check(contains(lt::validate_state160(invalid),
                 "RollsInvalid"),
        "rolls structural cap refusal");
  invalid = clean_state();
  invalid.tables[0].entries[0].weight =
      lt::kMaxWeight160 + 1;
  check(contains(lt::validate_state160(invalid),
                 "WeightInvalid"),
        "weight structural cap refusal");
}

// Heal a state carrying exactly the named kind
// (plus only diagnostics the heal is documented
// to leave), asserting strict reduction.
void heal_one(lt::State160* state, const char* what) {
  const std::size_t before = lt::diagnostic_count160(*state);
  std::string healed;
  check(before > 0 && lt::heal_first160(state, &healed).empty() &&
            lt::diagnostic_count160(*state) < before,
        what);
}

void test_diagnostic_kinds() {
  {
    lt::State160 state = clean_state();
    state.items.push_back(herb());
    check(diag_of(lt::diagnostics160(state),
                  lt::DiagnosticKind160::DuplicateItemId,
                  "herb") != nullptr,
          "duplicate item id diagnosed");
    heal_one(&state, "duplicate item id healed");
    check(lt::summary160(state).status == "ok",
          "duplicate item heal to ok");
  }
  {
    lt::State160 state = clean_state();
    state.tables.push_back(state.tables[0]);
    check(diag_of(lt::diagnostics160(state),
                  lt::DiagnosticKind160::DuplicateTableId,
                  "cache") != nullptr,
          "duplicate table id diagnosed");
    heal_one(&state, "duplicate table id healed");
    check(lt::summary160(state).status == "ok",
          "duplicate table heal to ok");
  }
  {
    lt::State160 state = clean_state();
    state.items[0].name = "  ";
    state.tables[0].name.clear();
    check(diag_of(lt::diagnostics160(state),
                  lt::DiagnosticKind160::EmptyItemName,
                  "herb") != nullptr &&
              diag_of(lt::diagnostics160(state),
                      lt::DiagnosticKind160::EmptyTableName,
                      "cache") != nullptr,
          "empty names diagnosed");
    // Empty names do not withhold totals.
    check(!lt::evaluate_table160(state, "cache").withheld,
          "empty names do not withhold totals");
    heal_one(&state, "empty item name healed");
    heal_one(&state, "empty table name healed");
    check(state.items[0].name == "herb" &&
              state.tables[0].name == "cache" &&
              lt::summary160(state).status == "ok",
          "placeholder names disclosed by value");
  }
  {
    lt::State160 state = clean_state();
    state.items[1].value_coins = -5;
    check(diag_of(lt::diagnostics160(state),
                  lt::DiagnosticKind160::InvalidItemValue,
                  "gem") != nullptr,
          "invalid item value diagnosed");
    const lt::TableEvaluation160 evaluation =
        lt::evaluate_table160(state, "cache");
    check(evaluation.withheld &&
              contains(evaluation.status,
                       "reason=InvalidItemValue"),
          "negative referenced value withholds by name");
    heal_one(&state, "invalid item value healed");
    check(state.items[1].value_coins == 0 &&
              lt::summary160(state).status == "ok",
          "placeholder value zero");
  }
  {
    lt::State160 state = clean_state();
    state.tables[0].entries.clear();
    state.tables[0].pity_threshold = 0;
    state.tables[0].pity_item_id.clear();
    check(diag_of(lt::diagnostics160(state),
                  lt::DiagnosticKind160::EmptyEntries,
                  "cache") != nullptr,
          "empty entries diagnosed");
    heal_one(&state, "empty entries healed");
    check(state.tables[0].entries.size() == 1 &&
              state.tables[0].entries[0].item_id == "herb" &&
              lt::summary160(state).status == "ok",
          "placeholder entry cheapest known");
  }
  {
    // Empty entries with no item definitions at
    // all authors a disclosed placeholder item.
    lt::State160 state;
    state.tables.push_back(
        lt::make_table160("cache", "Cache", 1, 0, ""));
    heal_one(&state, "empty entries no items healed");
    check(state.items.size() == 1 &&
              state.items[0].id == "placeholder_item" &&
              lt::summary160(state).status == "ok",
          "placeholder item authored and disclosed");
  }
  {
    lt::State160 state = clean_state();
    state.tables[0].rolls = -2;
    check(diag_of(lt::diagnostics160(state),
                  lt::DiagnosticKind160::InvalidRolls,
                  "cache") != nullptr,
          "invalid rolls diagnosed");
    heal_one(&state, "invalid rolls healed");
    check(state.tables[0].rolls == 1 &&
              lt::summary160(state).status == "ok",
          "placeholder rolls one");
  }
  {
    lt::State160 state = clean_state();
    state.tables[0].entries.push_back(lt::make_entry160(
        "mystery", 2, 1, 1, lt::Tier160::Epic));
    check(diag_of(lt::diagnostics160(state),
                  lt::DiagnosticKind160::UnknownItem,
                  "cache") != nullptr,
          "unknown item diagnosed");
    heal_one(&state, "unknown item healed by removal");
    check(state.tables[0].entries.size() == 2 &&
              lt::summary160(state).status == "ok",
          "unknown entry removed disclosed");
  }
  {
    // Unknown sole entry that is also the pity
    // entry: reassigned, pity reference follows.
    lt::State160 state = clean_state();
    state.tables[0].entries.clear();
    state.tables[0].entries.push_back(lt::make_entry160(
        "mystery", 2, 1, 1, lt::Tier160::Epic));
    state.tables[0].pity_item_id = "mystery";
    check(lt::diagnostic_count160(state) == 1,
          "unknown sole pity entry one diagnostic");
    heal_one(&state, "unknown sole entry healed");
    check(state.tables[0].entries[0].item_id == "herb" &&
              state.tables[0].pity_item_id == "herb" &&
              lt::summary160(state).status == "ok",
          "unknown sole entry reassigned, pity follows");
  }
  {
    lt::State160 state = clean_state();
    state.tables[0].entries.push_back(
        lt::make_entry160("herb", 9, 1, 1, lt::Tier160::Epic));
    check(diag_of(lt::diagnostics160(state),
                  lt::DiagnosticKind160::DuplicateEntry,
                  "cache") != nullptr,
          "duplicate entry diagnosed");
    heal_one(&state, "duplicate entry healed");
    check(state.tables[0].entries.size() == 2 &&
              state.tables[0].entries[0].weight == 3 &&
              lt::summary160(state).status == "ok",
          "duplicate entry first kept");
  }
  {
    lt::State160 state = clean_state();
    state.tables[0].entries[0].weight = 0;
    check(diag_of(lt::diagnostics160(state),
                  lt::DiagnosticKind160::InvalidWeight,
                  "cache") != nullptr,
          "invalid weight diagnosed");
    heal_one(&state, "invalid weight healed");
    check(state.tables[0].entries[0].weight == 1 &&
              lt::summary160(state).status == "ok",
          "placeholder weight one");
  }
  {
    lt::State160 state = clean_state();
    state.tables[0].entries[0].qty_min = 3;
    state.tables[0].entries[0].qty_max = 2;
    check(diag_of(lt::diagnostics160(state),
                  lt::DiagnosticKind160::InvalidQuantityRange,
                  "cache") != nullptr,
          "inverted quantity range diagnosed");
    heal_one(&state, "inverted quantity range healed");
    check(state.tables[0].entries[0].qty_min == 3 &&
              state.tables[0].entries[0].qty_max == 3 &&
              lt::summary160(state).status == "ok",
          "placeholder range clamped disclosed");
    state.tables[0].entries[0].qty_min = 0;
    state.tables[0].entries[0].qty_max = 5;
    heal_one(&state, "zero quantity min healed");
    check(state.tables[0].entries[0].qty_min == 1 &&
              state.tables[0].entries[0].qty_max == 5,
          "placeholder range floor one");
  }
  {
    lt::State160 state = clean_state();
    state.tables[0].pity_threshold = -1;
    check(diag_of(lt::diagnostics160(state),
                  lt::DiagnosticKind160::PityThresholdInvalid,
                  "cache") != nullptr,
          "invalid pity threshold diagnosed");
    const lt::TableEvaluation160 evaluation =
        lt::evaluate_table160(state, "cache");
    check(!evaluation.withheld && evaluation.pity_withheld &&
              contains(evaluation.pity_status,
                       "reason=PityThresholdInvalid"),
          "pity defect withholds pity only");
    heal_one(&state, "invalid pity threshold healed");
    check(state.tables[0].pity_threshold == 0 &&
              state.tables[0].pity_item_id.empty() &&
              lt::summary160(state).status == "ok",
          "placeholder no pity, entry cleared");
  }
  {
    lt::State160 state = clean_state();
    state.tables[0].pity_item_id.clear();
    check(diag_of(lt::diagnostics160(state),
                  lt::DiagnosticKind160::PityEntryMissing,
                  "cache") != nullptr,
          "pity entry missing diagnosed");
    heal_one(&state, "pity entry missing healed");
    check(state.tables[0].pity_item_id == "gem" &&
              lt::summary160(state).status == "ok",
          "pity reassigned highest-tier entry");
  }
  {
    lt::State160 state = clean_state();
    state.tables[0].pity_item_id = "herb";
    state.items.push_back(lt::make_item160(
        "potion", "Potion", lt::Category160::Consumable,
        lt::Rarity160::Common, 20, 300, 50, "Restores."));
    state.tables[0].pity_item_id = "potion";
    check(diag_of(lt::diagnostics160(state),
                  lt::DiagnosticKind160::PityEntryDangling,
                  "cache") != nullptr,
          "pity entry dangling diagnosed");
    heal_one(&state, "pity entry dangling healed");
    check(state.tables[0].pity_item_id == "gem" &&
              lt::summary160(state).status == "ok",
          "dangling pity reassigned highest tier");
  }
  {
    lt::State160 state = clean_state();
    state.tables[0].pity_threshold = 0;
    check(diag_of(lt::diagnostics160(state),
                  lt::DiagnosticKind160::PityEntryWithoutThreshold,
                  "cache") != nullptr,
          "pity entry without threshold diagnosed");
    heal_one(&state, "pity without threshold healed");
    check(state.tables[0].pity_item_id.empty() &&
              lt::summary160(state).status == "ok",
          "pity entry cleared disclosed");
  }
  {
    lt::State160 state = clean_state();
    state.capacity = 1;
    state.max_tables = 1;
    state.tables.push_back(state.tables[0]);
    state.tables[1].id = "cache_two";
    state.max_entries_per_table = 1;
    const std::vector<lt::Diagnostic160> diagnostics =
        lt::diagnostics160(state);
    int capacity_kinds = 0;
    for (const lt::Diagnostic160& diagnostic : diagnostics)
      if (diagnostic.kind ==
          lt::DiagnosticKind160::CapacityExceeded)
        ++capacity_kinds;
    check(capacity_kinds == 4,
          "capacity exceeded items tables entries x2");
    // Raising the entries bound heals both tables'
    // entry-capacity diagnostics in one disclosed
    // limit change, so three heals clear all four.
    for (int step = 0; step < 3; ++step)
      heal_one(&state, "capacity healed one at a time");
    check(lt::summary160(state).status == "ok" &&
              state.capacity == 2 && state.max_tables == 2 &&
              state.max_entries_per_table == 2,
          "authored limits raised disclosed");
  }
}

void test_edits_and_refusals() {
  lt::State160 state = clean_state();
  check(lt::set_table_rolls160(&state, "cache", 3).empty() &&
            state.tables[0].rolls == 3,
        "set rolls edit");
  check(lt::set_entry_weight160(&state, "cache", 0, 5)
                .empty() &&
            lt::set_entry_quantity_range160(&state, "cache", 0,
                                            2, 4)
                .empty() &&
            lt::set_entry_tier160(&state, "cache", 0,
                                  lt::Tier160::Uncommon)
                .empty(),
        "entry field edits");
  check(lt::swap_entries160(&state, "cache", 0, 1).empty() &&
            state.tables[0].entries[0].item_id == "gem",
        "swap entries edit");
  check(lt::rename_item_id160(&state, "gem", "ruby").empty() &&
            state.tables[0].entries[0].item_id == "ruby" &&
            state.tables[0].pity_item_id == "ruby" &&
            state.find_item("ruby") != nullptr,
        "rename item rewrites entry and pity references");
  check(lt::set_pity160(&state, "cache", 0, "").empty() &&
            lt::set_pity160(&state, "cache", 6, "ruby")
                .empty(),
        "set pity atomic both directions");
  check(lt::set_pity_threshold160(&state, "cache", 7)
                .empty() &&
            lt::set_pity_item160(&state, "cache", "herb")
                .empty() &&
            lt::set_pity_item160(&state, "cache", "ruby")
                .empty(),
        "pity field edits");
  check(lt::add_item160(&state, lt::make_item160(
                                    "potion", "Potion",
                                    lt::Category160::Consumable,
                                    lt::Rarity160::Common, 20,
                                    300, 50, "Restores."))
                .empty() &&
            lt::add_entry160(&state, "cache",
                             lt::make_entry160(
                                 "potion", 2, 1, 1,
                                 lt::Tier160::Common))
                .empty() &&
            lt::set_entry_item160(&state, "cache", 2, "herb")
                .empty() == false,
        "add item and entry; duplicate reassign refused");
  check(lt::remove_entry160(&state, "cache", 2).empty() &&
            lt::remove_item160(&state, "potion").empty(),
        "remove entry and item edits");
  check(lt::set_item_name160(&state, "herb", "Field herb")
                .empty() &&
            lt::set_item_category160(
                &state, "herb", lt::Category160::Consumable)
                .empty() &&
            lt::set_item_rarity160(&state, "herb",
                                   lt::Rarity160::Uncommon)
                .empty() &&
            lt::set_item_stack_limit160(&state, "herb", 99)
                .empty() &&
            lt::set_item_unit_weight160(&state, "herb", 45)
                .empty() &&
            lt::set_item_value160(&state, "herb", 15).empty() &&
            lt::set_item_description160(&state, "herb",
                                        "Bitter.")
                .empty(),
        "item field edits");
  lt::Table160 second =
      lt::make_table160("vault", "Vault", 1, 0, "");
  second.entries.push_back(
      lt::make_entry160("ruby", 1, 1, 1, lt::Tier160::Rare));
  check(lt::add_table160(&state, second).empty() &&
            lt::rename_table_id160(&state, "vault", "vault_two")
                .empty() &&
            lt::set_table_name160(&state, "vault_two", "Vault 2")
                .empty() &&
            lt::remove_table160(&state, "vault_two").empty(),
        "table add rename remove edits");
  check(lt::set_capacity160(&state, 8).empty() &&
            lt::set_limits160(&state, 8, 4, 8).empty() &&
            lt::diagnostic_count160(state) == 0,
        "capacity and limits edits stay clean");

  // Refusals are named and byte-identical.
  const auto refused = [&state](const std::string& error,
                                const char* needle,
                                const char* what) {
    check(contains(error, needle), what);
  };
  std::string before = lt::serialize160(state);
  refused(lt::set_table_rolls160(&state, "cache", 0),
          "EditCreatesDiagnostic", "zero rolls edit refused");
  check(lt::serialize160(state) == before,
        "zero rolls refusal byte-identical");
  refused(lt::set_entry_weight160(&state, "cache", 0, 0),
          "InvalidWeight", "zero weight edit refused named");
  refused(lt::set_entry_quantity_range160(&state, "cache", 0,
                                          4, 2),
          "InvalidQuantityRange",
          "inverted range edit refused named");
  refused(lt::set_pity160(&state, "cache", 5, "potion"),
          "PityEntryDangling",
          "dangling pity edit refused named");
  refused(lt::set_pity_threshold160(&state, "cache", 0),
          "PityEntryWithoutThreshold",
          "threshold-only clear refused named");
  refused(lt::add_entry160(&state, "cache",
                           lt::make_entry160(
                               "mystery", 1, 1, 1,
                               lt::Tier160::Common)),
          "UnknownItem", "unknown entry edit refused named");
  refused(lt::remove_item160(&state, "ruby"), "UnknownItem",
          "remove referenced item refused named");
  refused(lt::rename_item_id160(&state, "ruby", "herb"),
          "DuplicateItemId",
          "rename onto existing refused named");
  refused(lt::set_table_rolls160(&state, "nope", 2),
          "TableUnknown", "unknown table refused named");
  refused(lt::remove_entry160(&state, "cache", 99),
          "EntryUnknown", "unknown entry refused named");
  refused(lt::remove_item160(&state, "nope"), "ItemUnknown",
          "unknown item refused named");
  refused(lt::set_capacity160(&state, 1),
          "CapacityExceeded", "capacity shrink refused named");
  check(lt::serialize160(state) == before,
        "all refusals byte-identical");
  check(contains(lt::add_item160(nullptr, herb()),
                 "NullTarget") &&
            contains(lt::load_demo160(nullptr), "NullTarget") &&
            contains(lt::clear160(nullptr), "NullTarget") &&
            contains(lt::heal_first160(nullptr, nullptr),
                     "NullTarget"),
        "null targets refused named");

  // Pre-existing diagnostics never block
  // unrelated edits or heals.
  lt::State160 demo = lt::make_demo_state160();
  check(lt::set_table_name160(&demo, "boss_chest",
                              "Boss chest II")
            .empty(),
        "unrelated edit allowed beside diagnostics");
  check(lt::load_demo160(&demo).empty() &&
            lt::diagnostic_count160(demo) == 6 &&
            lt::clear160(&demo).empty() &&
            demo.items.empty() && demo.tables.empty() &&
            lt::summary160(demo).status == "ok",
        "load demo and clear edits");
}

std::string replaced(std::string text, const char* from,
                     const char* to) {
  const std::size_t at = text.find(from);
  if (at != std::string::npos)
    text.replace(at, std::strlen(from), to);
  return text;
}

void test_serialization() {
  lt::State160 demo = lt::make_demo_state160();
  const std::string text = lt::serialize160(demo);
  check(text.rfind("weftforge-loot160 1\n", 0) == 0 &&
            contains(text, "pity_item=gem") &&
            contains(text, "tier=rare") &&
            contains(text, "qty_min=0"),
        "serialized demo shape");
  lt::State160 round_trip;
  check(lt::deserialize160(text, &round_trip).empty() &&
            round_trip == demo &&
            lt::serialize160(round_trip) == text &&
            lt::diagnostic_count160(round_trip) == 6,
        "diagnostic state round-trips exact");
  lt::State160 healed = demo;
  for (int step = 0; step < 6; ++step)
    lt::heal_first160(&healed, nullptr);
  lt::State160 healed_round_trip;
  check(lt::deserialize160(lt::serialize160(healed),
                           &healed_round_trip)
                .empty() &&
            healed_round_trip == healed,
        "healed state round-trips exact");
  lt::State160 empty;
  lt::State160 empty_round_trip;
  check(lt::deserialize160(lt::serialize160(empty),
                           &empty_round_trip)
                .empty() &&
            empty_round_trip == empty,
        "empty state round-trips exact");
  // Percent-encoded names with spaces round-trip.
  lt::State160 spaced = clean_state();
  spaced.tables[0].name = "Cache of 100% luck";
  lt::State160 spaced_round_trip;
  check(lt::deserialize160(lt::serialize160(spaced),
                           &spaced_round_trip)
                .empty() &&
            spaced_round_trip.tables[0].name ==
                "Cache of 100% luck",
        "percent-encoded name round-trips");

  const auto malformed = [&text](const std::string& bad,
                                 const char* needle,
                                 const char* what) {
    lt::State160 target = clean_state();
    const std::string before = lt::serialize160(target);
    const std::string error = lt::deserialize160(bad, &target);
    check(contains(error, needle) &&
              lt::serialize160(target) == before,
          what);
  };
  malformed(replaced(text, "weftforge-loot160 1",
                     "weftforge-loot160 2"),
            "Malformed:header", "bad header refused");
  malformed(replaced(text, "authored_only=1",
                     "authored_only=0"),
            "AuthoredOnlyRequired", "authored-only refused");
  malformed(replaced(text, "capacity=64", "capacity=064"),
            "Malformed:settings_capacity",
            "noncanonical number refused");
  malformed(replaced(text, "capacity=64", "capacity=9999"),
            "Malformed:settings_capacity",
            "capacity range refused");
  malformed(replaced(text, "items count=6", "items count=7"),
            "Malformed", "item count mismatch refused");
  malformed(replaced(text, "tables count=5",
                     "tables count=999"),
            "Malformed:tables_count_range",
            "table count range refused");
  malformed(replaced(text, "category=misc", "category=weird"),
            "Malformed:item_category", "bad category refused");
  malformed(replaced(text, "rarity=rare", "rarity=mythic"),
            "Malformed:item_rarity", "bad rarity refused");
  malformed(replaced(text, "tier=rare", "tier=mythic"),
            "Malformed:entry_tier", "bad tier refused");
  malformed(replaced(text, "rolls=3", "rolls=three"),
            "Malformed:table_rolls", "bad rolls refused");
  malformed(replaced(text, "pity_threshold=10",
                     "pity_threshold=-"),
            "Malformed:table_pity_threshold",
            "bad pity threshold refused");
  malformed(replaced(text, "weight=60", "weight=6o"),
            "Malformed:entry_weight", "bad weight refused");
  malformed(replaced(text, "qty_min=5", "qty_min=05"),
            "Malformed:entry_qty_min",
            "noncanonical qty refused");
  malformed(replaced(text, "name=Copper%20coin",
                     "name=Copper%2fcoin"),
            "Malformed:item_name_escape",
            "lowercase escape refused");
  malformed(replaced(text, "name=Copper%20coin",
                     "name=Copper coin"),
            "Malformed:item_shape",
            "unescaped space refused");
  malformed(replaced(text, "id=copper_coin", "id=Copper"),
            "ItemIdInvalid", "invalid id refused");
  malformed(replaced(text, "pity_item=gem", "pity_item=Gem"),
            "PityItemIdInvalid", "invalid pity id refused");
  malformed(replaced(text, "entries=4", "entries=3"),
            "Malformed", "entry count mismatch refused");
  malformed(text.substr(0, text.size() - 4),
            "Malformed:missing_end", "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
  check(contains(lt::deserialize160(text, nullptr),
                 "NullTarget"),
        "deserialize null target refused");
}

// Headless frame evidence: the real draw_quest
// with the loot160 section inside,
// CPU-rasterized. EditorApp::frame needs an RHI
// device, so this is the real panel window, not a
// captured whole EditorApp frame.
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

struct Frame160 {
  p79::QuestState state;
  q64::QuestPanel panel;
  p79::QuestResult result;
};

void render_frame160(Frame160& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p79::draw_quest(
      "Quest / Dialogue###quest", &frame.state, &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "quest panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 6400;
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

  Frame160 frame;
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
        "frame load inventory155 demo");
  sh::State158& shop = frame.state.shop158;
  check(sh::load_demo158(&shop).empty(),
        "frame load shop158 demo");
  cr::State159& craft = frame.state.craft159;
  check(cr::load_demo159(&craft).empty(),
        "frame load craft159 demo");
  lt::State160& loot = frame.state.loot160;
  check(lt::load_demo160(&loot).empty(),
        "frame load authored demo");
  loot.last_status =
      "loaded authored demo (6 item definitions, 5 "
      "table rows, 4 distinct, 6 named diagnostics; "
      "authored data only, nothing is rolled)";
  loot.last_error =
      "Loot160UnknownItem:subject=goblin_cache:field="
      "entry:mystery_relic:entry=3:item=unknown:weight=5";
  sk::State156& skill = frame.state.skill156;
  check(sk::load_demo156(&skill).empty(),
        "frame load skill156 demo");
  render_frame160(frame, ui, width, height);
  const lt::Probe160& probe = frame.result.loot160_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.quests_shown == 1 &&
            frame.result.dialogues_shown == 1 &&
            !frame.result.executed &&
            frame.result.quest153_probe.diagnostic_count ==
                5 &&
            frame.result.dialogue154_probe
                    .diagnostic_count == 5 &&
            frame.result.inventory155_probe
                    .diagnostic_count == 5 &&
            frame.result.shop158_probe.diagnostic_count ==
                5 &&
            frame.result.craft159_probe.diagnostic_count ==
                5 &&
            frame.result.skill156_probe.diagnostic_count ==
                5 &&
            probe.item_count == 6 && probe.table_count == 5 &&
            probe.entry_count == 11 &&
            near(probe.total_expected_units, 21.35) &&
            near(probe.total_expected_value, 158.4) &&
            probe.diagnostic_count == 6 &&
            probe.item_rows.size() == 6 &&
            probe.entry_rows.size() == 15 &&
            probe.diagnostics.size() == 6 &&
            probe.authored_only,
        "loot section inside quest panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_loot=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("loot160_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en quest panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(lt::heal_first160(&loot, nullptr).empty(),
          "frame heal step");
  loot.last_error.clear();
  loot.last_status =
      "all diagnostics healed (unknown entry removed, "
      "quantity range authored, duplicate entry removed, "
      "rolls authored, pity entry reassigned, duplicate "
      "table dropped; runtime loot NOT_DONE)";
  render_frame160(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.table_count == 4 &&
            probe.entry_count == 9 &&
            near(probe.total_expected_units, 22.75) &&
            near(probe.total_expected_value, 228.4) &&
            probe.summary.status == "ok" &&
            probe.entry_rows.size() == 9 &&
            probe.entry_rows[2].item_id == "gem" &&
            probe.entry_rows[2].pity_entry &&
            probe.entry_rows[2].status == "ok" &&
            near(probe.item_rows[5].expected_units, 0.3),
        "healed loot stands in frame, rows read");
  (void)capture("loot160_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::QuestResult null_result = p79::draw_quest(
      "Quest / Dialogue###quest", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "quest panel null state refused by name");
  lt::SectionResult160 null_section =
      lt::render_section160(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "loot section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance160-20261227";
  test_verdict_and_demo();
  test_probability();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor160 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
