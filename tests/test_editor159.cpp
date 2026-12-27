// One-hundred-fifty-ninth cut B group: editor
// crafting / recipe definition upgrade data layer
// (editor_craft159.h), mounted as a section of
// the existing Quest / Dialogue panel (panels79
// draw_quest over quest64, directly below the
// shop158 section and above the skill156 section;
// no crafting panel exists in the registry and
// recipes reference the item table that panel
// already authors). Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - recipe definitions (id, name, station kind,
//     craft duration ms) with material and output
//     entries (item reference, quantity) over the
//     inventory155 item definitions; material /
//     output units and value / net-value totals as
//     pure functions withheld by name;
//   - named diagnostics (duplicate item / recipe
//     id, empty names, invalid item value, empty
//     materials / outputs, invalid duration,
//     unknown material / output, duplicate entry,
//     invalid quantity, material-output self-loop,
//     authored capacity) healed one at a time,
//     strictly reducing, until summary ok; zero
//     duration (instant) and a negative net value
//     (value loss) are legitimate and never
//     diagnosed;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Quest / Dialogue panel frames (the
//     real draw_quest with the craft159 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime crafting NOT_DONE,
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
//   tests/test_editor159.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance159-20261227).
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

const cr::Diagnostic159* diag_of(
    const std::vector<cr::Diagnostic159>& diagnostics,
    cr::DiagnosticKind159 kind, const char* subject) {
  for (const cr::Diagnostic159& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

cr::ItemDef159 iron_ore() {
  return cr::make_item159(
      "iron_ore", "Iron ore", cr::Category159::Material,
      cr::Rarity159::Common, 20, 1500, 8,
      "Rust-red ore from a shallow seam.");
}
cr::ItemDef159 herb() {
  return cr::make_item159("herb", "Herb",
                          cr::Category159::Material,
                          cr::Rarity159::Common, 50, 40, 12,
                          "A bitter field herb.");
}
cr::ItemDef159 iron_ingot() {
  return cr::make_item159(
      "iron_ingot", "Iron ingot", cr::Category159::Material,
      cr::Rarity159::Uncommon, 10, 2000, 30,
      "A plain smelted ingot.");
}
cr::ItemDef159 potion() {
  return cr::make_item159(
      "potion", "Potion", cr::Category159::Consumable,
      cr::Rarity159::Common, 20, 300, 50,
      "Restores health when used.");
}

// Clean base: four item definitions, one recipe
// (forge, 3000 ms) smelting 2 iron ore (value 16)
// into 1 iron ingot (value 30), net +14.
cr::State159 base_state() {
  cr::State159 state;
  state.items.push_back(iron_ore());
  state.items.push_back(herb());
  state.items.push_back(iron_ingot());
  state.items.push_back(potion());
  cr::Recipe159 recipe = cr::make_recipe159(
      "smelt_iron", "Smelt iron", cr::Station159::Forge,
      3000);
  recipe.materials.push_back(cr::make_entry159("iron_ore", 2));
  recipe.outputs.push_back(cr::make_entry159("iron_ingot", 1));
  state.recipes.push_back(recipe);
  return state;
}

// A refusal must be named and leave the state
// byte-identical (serialize159).
template <typename Fn>
void expect_refusal(cr::State159& state, Fn&& edit,
                    const char* needle, const char* what) {
  const std::string before = cr::serialize159(state);
  const std::string error = edit();
  check(!error.empty() && contains(error, needle), what);
  check(cr::serialize159(state) == before,
        "refusal byte-identical");
}

void heal_to_ok(cr::State159& state, const char* what) {
  for (int step = 0; step < 32; ++step) {
    if (cr::diagnostic_count159(state) == 0) break;
    const std::size_t before =
        cr::diagnostic_count159(state);
    check(cr::heal_first159(&state, nullptr).empty(), what);
    check(cr::diagnostic_count159(state) < before,
          "heal strictly reduces");
  }
  check(cr::diagnostic_count159(state) == 0 &&
            cr::summary159(state).status == "ok",
        what);
}

void test_verdict_and_demo() {
  check(!cr::kRealWindowVerified &&
            !cr::kRealClickVerified && !cr::kGpuVerified &&
            !cr::kRegisteredAsPanel &&
            cr::kEmbeddedInQuestPanel &&
            cr::kEditorAppMounted &&
            !cr::kRuntimeCraftingDone &&
            !cr::kPersistenceDone && cr::kAuthoredRecipeOnly &&
            cr::kAppPanelCount159 == 68 &&
            cr::kI18nEntryCount159 == 114 &&
            cr::kCjkMergeCount159 == 359 &&
            !cr::kA3Authorized && !cr::kBeyondUeClaimed,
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
  check(contains(cr::claim_runtime_crafting159(),
                 "RuntimeCraftingNotDone") &&
            contains(cr::claim_persistence159(),
                     "PersistenceNotDone") &&
            contains(cr::claim_real_window159(),
                     "RealWindowNotVerified"),
        "honest-gap claims refused by name");
  check(std::string(cr::station_name159(
                cr::Station159::Workbench)) == "workbench" &&
            std::string(cr::station_name159(
                cr::Station159::Forge)) == "forge" &&
            std::string(cr::station_name159(
                cr::Station159::Alchemy)) == "alchemy" &&
            std::string(cr::station_name159(
                cr::Station159::Kitchen)) == "kitchen" &&
            std::string(cr::station_name159(
                cr::Station159::Campfire)) == "campfire" &&
            std::string(cr::station_name159(
                cr::Station159::Loom)) == "loom" &&
            std::string(cr::diagnostic_kind_name159(
                cr::DiagnosticKind159::SelfLoop)) ==
                "SelfLoop",
        "enum names");

  const cr::State159 empty = cr::make_default_state159();
  check(empty.items.empty() && empty.recipes.empty() &&
            cr::validate_state159(empty).empty() &&
            cr::diagnostics159(empty).empty() &&
            cr::summary159(empty).status == "ok",
        "empty state clean");
  const cr::RecipeEvaluation159 unknown =
      cr::evaluate_recipe159(empty, "nope");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownRecipe"),
        "unknown recipe withheld by name");

  cr::State159 demo = cr::make_demo_state159();
  check(cr::validate_state159(demo).empty(),
        "demo validates structurally");
  const cr::Summary159 summary = cr::summary159(demo);
  check(summary.item_count == 5 &&
            summary.distinct_item_count == 5 &&
            summary.recipe_count == 5 &&
            summary.distinct_recipe_count == 4 &&
            summary.material_entry_count == 5 &&
            summary.output_entry_count == 4 &&
            summary.total_material_units == 6 &&
            summary.total_output_units == 5 &&
            summary.total_material_value == 74 &&
            summary.total_output_value == 192 &&
            summary.total_net_value == 118 &&
            summary.withheld_recipe_count == 4 &&
            summary.diagnostic_count == 5 &&
            summary.definition_count == 0 &&
            summary.reference_count == 3 &&
            summary.loop_count == 1 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo summary numbers");
  const std::vector<cr::Diagnostic159> diagnostics =
      cr::diagnostics159(demo);
  check(diagnostics.size() == 5 &&
            diag_of(diagnostics,
                    cr::DiagnosticKind159::
                        InvalidMaterialQuantity,
                    "brew_potion") != nullptr &&
            diag_of(diagnostics,
                    cr::DiagnosticKind159::UnknownMaterial,
                    "brew_potion") != nullptr &&
            diag_of(diagnostics,
                    cr::DiagnosticKind159::SelfLoop,
                    "dilute_potion") != nullptr &&
            diag_of(diagnostics,
                    cr::DiagnosticKind159::EmptyOutputs,
                    "burn_wood") != nullptr &&
            diag_of(diagnostics,
                    cr::DiagnosticKind159::DuplicateRecipeId,
                    "smelt_iron") != nullptr,
        "demo exactly five named diagnostics");
  check(contains(diagnostics[0].detail, "quantity=0") &&
            contains(diagnostics[1].detail,
                     "material:mystery_root") &&
            contains(diagnostics[2].detail,
                     "self_loop:potion") &&
            contains(diagnostics[3].detail, "outputs=0"),
        "demo diagnostic details named");
  const cr::RecipeEvaluation159 smelt =
      cr::evaluate_recipe159(demo, "smelt_iron");
  check(smelt.known && smelt.withheld &&
            contains(smelt.status, "DuplicateRecipeId") &&
            smelt.material_entry_count == 1 &&
            smelt.output_entry_count == 1 &&
            smelt.material_units == 2 &&
            smelt.output_units == 1 &&
            smelt.material_value == 16 &&
            smelt.output_value == 30 &&
            smelt.net_value == 14 && smelt.station == "forge" &&
            smelt.duration_ms == 3000,
        "smelt total withheld by duplicate name");
  const cr::RecipeEvaluation159 brew =
      cr::evaluate_recipe159(demo, "brew_potion");
  check(brew.known && brew.withheld &&
            contains(brew.status,
                     "InvalidMaterialQuantity") &&
            brew.material_units == 1 &&
            brew.output_units == 1 &&
            brew.material_value == 0 &&
            brew.output_value == 50 &&
            brew.station == "alchemy",
        "brew total withheld by quantity name");
  const cr::RecipeEvaluation159 dilute =
      cr::evaluate_recipe159(demo, "dilute_potion");
  check(dilute.known && dilute.withheld &&
            contains(dilute.status, "SelfLoop") &&
            dilute.duration_ms == 0 &&
            dilute.material_value == 50 &&
            dilute.output_value == 112,
        "dilute total withheld by self-loop name");
  const std::vector<cr::ItemRow159> item_rows =
      cr::item_rows159(demo);
  const std::vector<cr::EntryRow159> entry_rows =
      cr::entry_rows159(demo);
  check(item_rows.size() == 5 && entry_rows.size() == 11 &&
            item_rows[1].material_recipes == 1 &&
            item_rows[1].material_units == 2 &&
            item_rows[2].material_recipes == 1 &&
            item_rows[2].output_recipes == 1 &&
            item_rows[4].material_recipes == 1 &&
            item_rows[4].output_recipes == 2 &&
            entry_rows[0].side == "material" &&
            entry_rows[0].line_value == 16 &&
            entry_rows[0].status == "ok" &&
            entry_rows[2].item_id == "herb" &&
            entry_rows[2].status ==
                "InvalidMaterialQuantity" &&
            entry_rows[3].item_id == "mystery_root" &&
            entry_rows[3].status == "UnknownMaterial" &&
            entry_rows[6].item_id == "potion" &&
            entry_rows[6].side == "output" &&
            entry_rows[6].status == "SelfLoop" &&
            entry_rows[9].status == "DuplicateRecipeId",
        "demo rows read with values and statuses");

  const std::size_t expected[5] = {4, 3, 2, 1, 0};
  for (int step = 0; step < 5; ++step) {
    std::string healed;
    const std::string error =
        cr::heal_first159(&demo, &healed);
    check(error.empty() && !healed.empty() &&
              contains(healed, "disclosed"),
          "demo heal step named and disclosed");
    check(cr::diagnostic_count159(demo) == expected[step],
          "demo heal strictly reduces 5-4-3-2-1-0");
  }
  const cr::Summary159 healed_summary = cr::summary159(demo);
  check(healed_summary.status == "ok" &&
            healed_summary.recipe_count == 4 &&
            healed_summary.material_entry_count == 4 &&
            healed_summary.output_entry_count == 4 &&
            healed_summary.total_material_units == 6 &&
            healed_summary.total_output_units == 4 &&
            healed_summary.total_material_value == 86 &&
            healed_summary.total_output_value == 100 &&
            healed_summary.total_net_value == 14 &&
            healed_summary.withheld_recipe_count == 0,
        "healed demo summary ok numbers");
  const cr::RecipeEvaluation159 smelt_ok =
      cr::evaluate_recipe159(demo, "smelt_iron");
  const cr::RecipeEvaluation159 brew_ok =
      cr::evaluate_recipe159(demo, "brew_potion");
  const cr::RecipeEvaluation159 dilute_ok =
      cr::evaluate_recipe159(demo, "dilute_potion");
  const cr::RecipeEvaluation159 burn_ok =
      cr::evaluate_recipe159(demo, "burn_wood");
  check(!smelt_ok.withheld && smelt_ok.status == "ok" &&
            smelt_ok.material_value == 16 &&
            smelt_ok.output_value == 30 &&
            smelt_ok.net_value == 14 &&
            !brew_ok.withheld && brew_ok.material_value == 12 &&
            brew_ok.output_value == 50 &&
            brew_ok.net_value == 38 &&
            !dilute_ok.withheld &&
            dilute_ok.material_value == 50 &&
            dilute_ok.output_value == 12 &&
            dilute_ok.net_value == -38 &&
            dilute_ok.duration_ms == 0 &&
            !burn_ok.withheld && burn_ok.material_value == 8 &&
            burn_ok.output_value == 8 &&
            burn_ok.net_value == 0 &&
            burn_ok.station == "campfire",
        "healed recipe totals stand");
  check(contains(cr::heal_first159(&demo, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
  check(contains(cr::describe159(demo), "summary=ok") &&
            contains(cr::describe159(demo),
                     "runtime_crafting=NOT_DONE") &&
            contains(cr::describe159(demo), "registry=68"),
        "describe caliber");
}

void test_legitimacy_and_values() {
  // Zero duration (instant), a negative net value
  // (value loss), a zero-value item on either side
  // and quantities above one are authored and
  // legitimate.
  cr::State159 state;
  state.items.push_back(herb());
  state.items.push_back(potion());
  state.items.push_back(cr::make_item159(
      "ash", "Ash", cr::Category159::Misc,
      cr::Rarity159::Common, 50, 10, 0, "Cold ash."));
  cr::Recipe159 instant = cr::make_recipe159(
      "dilute", "Dilute", cr::Station159::Kitchen, 0);
  instant.materials.push_back(cr::make_entry159("potion", 1));
  instant.outputs.push_back(cr::make_entry159("herb", 1));
  instant.outputs.push_back(cr::make_entry159("ash", 3));
  state.recipes.push_back(instant);
  check(cr::diagnostics159(state).empty() &&
            cr::summary159(state).status == "ok" &&
            !cr::evaluate_recipe159(state, "dilute").withheld,
        "zero duration and value loss legitimate");
  const cr::RecipeEvaluation159 dilute =
      cr::evaluate_recipe159(state, "dilute");
  check(dilute.material_units == 1 &&
            dilute.output_units == 4 &&
            dilute.material_value == 50 &&
            dilute.output_value == 12 &&
            dilute.net_value == -38,
        "value-loss totals stand");

  const cr::State159 base = base_state();
  const cr::Recipe159& recipe = base.recipes.front();
  check(cr::material_units159(recipe) == 2 &&
            cr::output_units159(recipe) == 1 &&
            cr::material_value159(base, recipe) == 16 &&
            cr::output_value159(base, recipe) == 30 &&
            cr::net_value159(base, recipe) == 14,
        "value layer pure functions");
  const cr::RecipeEvaluation159 base_eval =
      cr::evaluate_recipe159(base, "smelt_iron");
  check(!base_eval.withheld && base_eval.status == "ok" &&
            base_eval.station == "forge" &&
            base_eval.duration_ms == 3000,
        "base recipe totals are pure functions");
}

void test_diagnostic_kinds() {
  {
    cr::State159 state = base_state();
    state.items.push_back(iron_ore());
    const auto diagnostics = cr::diagnostics159(state);
    check(diagnostics.size() == 1 &&
              diagnostics[0].kind ==
                  cr::DiagnosticKind159::DuplicateItemId,
          "duplicate item id diagnosed");
    check(cr::evaluate_recipe159(state, "smelt_iron")
              .withheld &&
              contains(cr::evaluate_recipe159(state,
                                              "smelt_iron")
                           .status,
                       "DuplicateItemId"),
          "duplicated item withholds referencing recipe");
    heal_to_ok(state, "duplicate item heal");
    check(state.items.size() == 4, "duplicate item dropped");
  }
  {
    cr::State159 state = base_state();
    state.recipes.push_back(state.recipes.front());
    check(cr::diagnostic_count159(state) == 1 &&
              diag_of(cr::diagnostics159(state),
                      cr::DiagnosticKind159::DuplicateRecipeId,
                      "smelt_iron") != nullptr,
          "duplicate recipe id diagnosed");
    heal_to_ok(state, "duplicate recipe heal");
    check(state.recipes.size() == 1,
          "duplicate recipe dropped");
  }
  {
    cr::State159 state = base_state();
    state.items[0].name = "  ";
    state.recipes[0].name = "";
    check(cr::diagnostic_count159(state) == 2 &&
              diag_of(cr::diagnostics159(state),
                      cr::DiagnosticKind159::EmptyItemName,
                      "iron_ore") != nullptr &&
              diag_of(cr::diagnostics159(state),
                      cr::DiagnosticKind159::EmptyRecipeName,
                      "smelt_iron") != nullptr,
          "empty names diagnosed");
    check(!cr::evaluate_recipe159(state, "smelt_iron")
               .withheld,
          "empty names do not withhold totals");
    heal_to_ok(state, "empty name heal");
    check(state.items[0].name == "iron_ore" &&
              state.recipes[0].name == "smelt_iron",
          "placeholder names authored from ids");
  }
  {
    cr::State159 state = base_state();
    state.items[1].value_coins = -3;
    check(cr::diagnostic_count159(state) == 1 &&
              diag_of(cr::diagnostics159(state),
                      cr::DiagnosticKind159::InvalidItemValue,
                      "herb") != nullptr,
          "negative item value diagnosed");
    heal_to_ok(state, "invalid item value heal");
    check(state.items[1].value_coins == 0,
          "placeholder value zero authored");
  }
  {
    cr::State159 state = base_state();
    cr::Recipe159 bare = cr::make_recipe159(
        "bare_recipe", "Bare recipe",
        cr::Station159::Workbench, 1000);
    bare.outputs.push_back(cr::make_entry159("herb", 1));
    state.recipes.push_back(bare);
    check(cr::diagnostic_count159(state) == 1 &&
              diag_of(cr::diagnostics159(state),
                      cr::DiagnosticKind159::EmptyMaterials,
                      "bare_recipe") != nullptr,
          "empty materials diagnosed");
    std::string healed;
    check(cr::heal_first159(&state, &healed).empty() &&
              contains(healed, "placeholder material entry "
                               "iron_ore"),
          "empty materials gains cheapest placeholder");
    heal_to_ok(state, "empty materials heal");
  }
  {
    cr::State159 state = base_state();
    cr::Recipe159 bare = cr::make_recipe159(
        "bare_recipe", "Bare recipe",
        cr::Station159::Workbench, 1000);
    bare.materials.push_back(cr::make_entry159("herb", 1));
    state.recipes.push_back(bare);
    check(cr::diagnostic_count159(state) == 1 &&
              diag_of(cr::diagnostics159(state),
                      cr::DiagnosticKind159::EmptyOutputs,
                      "bare_recipe") != nullptr,
          "empty outputs diagnosed");
    std::string healed;
    check(cr::heal_first159(&state, &healed).empty() &&
              contains(healed, "placeholder output entry "
                               "iron_ore"),
          "empty outputs gains cheapest placeholder");
    heal_to_ok(state, "empty outputs heal");
  }
  {
    // Both sides empty with no items at all: heals
    // author disclosed placeholder items, strictly
    // reducing, never a self-loop.
    cr::State159 state;
    cr::Recipe159 bare = cr::make_recipe159(
        "bare_recipe", "Bare recipe",
        cr::Station159::Workbench, 1000);
    state.recipes.push_back(bare);
    check(cr::diagnostic_count159(state) == 2,
          "empty materials plus outputs diagnosed");
    heal_to_ok(state, "bare recipe heal");
    check(state.items.size() == 2 &&
              state.recipes[0].materials.size() == 1 &&
              state.recipes[0].outputs.size() == 1 &&
              state.recipes[0].materials[0].item_id !=
                  state.recipes[0].outputs[0].item_id,
          "placeholder items and entries authored");
  }
  {
    cr::State159 state = base_state();
    state.recipes[0].duration_ms = -1;
    check(cr::diagnostic_count159(state) == 1 &&
              diag_of(cr::diagnostics159(state),
                      cr::DiagnosticKind159::InvalidDuration,
                      "smelt_iron") != nullptr,
          "negative duration diagnosed");
    check(!cr::evaluate_recipe159(state, "smelt_iron")
               .withheld,
          "invalid duration does not withhold totals");
    heal_to_ok(state, "invalid duration heal");
    check(state.recipes[0].duration_ms == 0,
          "placeholder instant duration authored");
  }
  {
    cr::State159 state = base_state();
    state.recipes[0].materials.push_back(
        cr::make_entry159("mystery_root", 1));
    check(cr::diagnostic_count159(state) == 1 &&
              diag_of(cr::diagnostics159(state),
                      cr::DiagnosticKind159::UnknownMaterial,
                      "smelt_iron") != nullptr,
          "unknown material diagnosed");
    std::string healed;
    check(cr::heal_first159(&state, &healed).empty() &&
              contains(healed,
                       "removed unknown-material entry"),
          "unknown material removed when side keeps others");
    heal_to_ok(state, "unknown material heal");
    check(state.recipes[0].materials.size() == 1,
          "unknown material gone");
  }
  {
    cr::State159 state = base_state();
    state.recipes[0].outputs.push_back(
        cr::make_entry159("mystery_gem", 1));
    check(cr::diagnostic_count159(state) == 1 &&
              diag_of(cr::diagnostics159(state),
                      cr::DiagnosticKind159::UnknownOutput,
                      "smelt_iron") != nullptr,
          "unknown output diagnosed");
    heal_to_ok(state, "unknown output heal");
    check(state.recipes[0].outputs.size() == 1,
          "unknown output gone");
  }
  {
    // Unknown material as the only entry:
    // reassigned, never emptying the side and never
    // looping into the output.
    cr::State159 state;
    state.items.push_back(herb());
    state.items.push_back(potion());
    cr::Recipe159 recipe = cr::make_recipe159(
        "odd_brew", "Odd brew", cr::Station159::Alchemy,
        1000);
    recipe.materials.push_back(
        cr::make_entry159("mystery_root", 1));
    recipe.outputs.push_back(cr::make_entry159("potion", 1));
    state.recipes.push_back(recipe);
    std::string healed;
    check(cr::heal_first159(&state, &healed).empty() &&
              contains(healed, "reassigned unknown material"),
          "sole unknown material reassigned");
    heal_to_ok(state, "sole unknown material heal");
    check(state.recipes[0].materials[0].item_id == "herb",
          "material now references the known item");
  }
  {
    cr::State159 state = base_state();
    state.recipes[0].materials.push_back(
        cr::make_entry159("iron_ore", 5));
    check(cr::diagnostic_count159(state) == 1 &&
              diag_of(cr::diagnostics159(state),
                      cr::DiagnosticKind159::DuplicateMaterial,
                      "smelt_iron") != nullptr,
          "duplicate material diagnosed");
    heal_to_ok(state, "duplicate material heal");
    check(state.recipes[0].materials.size() == 1 &&
              state.recipes[0].materials[0].quantity == 2,
          "first material kept, duplicate removed");
  }
  {
    cr::State159 state = base_state();
    state.recipes[0].outputs.push_back(
        cr::make_entry159("iron_ingot", 5));
    check(cr::diagnostic_count159(state) == 1 &&
              diag_of(cr::diagnostics159(state),
                      cr::DiagnosticKind159::DuplicateOutput,
                      "smelt_iron") != nullptr,
          "duplicate output diagnosed");
    heal_to_ok(state, "duplicate output heal");
    check(state.recipes[0].outputs.size() == 1 &&
              state.recipes[0].outputs[0].quantity == 1,
          "first output kept, duplicate removed");
  }
  {
    cr::State159 state = base_state();
    state.recipes[0].materials[0].quantity = 0;
    check(cr::diagnostic_count159(state) == 1 &&
              diag_of(cr::diagnostics159(state),
                      cr::DiagnosticKind159::
                          InvalidMaterialQuantity,
                      "smelt_iron") != nullptr,
          "zero material quantity diagnosed");
    heal_to_ok(state, "invalid material quantity heal");
    check(state.recipes[0].materials[0].quantity == 1,
          "placeholder material quantity authored");
  }
  {
    cr::State159 state = base_state();
    state.recipes[0].outputs[0].quantity = -2;
    check(cr::diagnostic_count159(state) == 1 &&
              diag_of(cr::diagnostics159(state),
                      cr::DiagnosticKind159::
                          InvalidOutputQuantity,
                      "smelt_iron") != nullptr,
          "negative output quantity diagnosed");
    heal_to_ok(state, "invalid output quantity heal");
    check(state.recipes[0].outputs[0].quantity == 1,
          "placeholder output quantity authored");
  }
  {
    // Self-loop with another output standing: the
    // looped output is removed, material stands.
    cr::State159 state = base_state();
    state.recipes[0].outputs.push_back(
        cr::make_entry159("iron_ore", 1));
    const auto diagnostics = cr::diagnostics159(state);
    check(diagnostics.size() == 1 &&
              diagnostics[0].kind ==
                  cr::DiagnosticKind159::SelfLoop &&
              contains(diagnostics[0].detail,
                       "material_and_output"),
          "self-loop diagnosed by name");
    std::string healed;
    check(cr::heal_first159(&state, &healed).empty() &&
              contains(healed, "removed looped output entry"),
          "looped output removed when outputs keep others");
    heal_to_ok(state, "self-loop heal");
    check(state.recipes[0].outputs.size() == 1 &&
              state.recipes[0].materials.size() == 1,
          "loop broken, sides stand");
  }
  {
    // Self-loop with a sole output but another
    // material standing: the looped material is
    // removed, output stands.
    cr::State159 state = base_state();
    state.recipes[0].materials.push_back(
        cr::make_entry159("iron_ingot", 1));
    check(cr::diagnostic_count159(state) == 1 &&
              diag_of(cr::diagnostics159(state),
                      cr::DiagnosticKind159::SelfLoop,
                      "smelt_iron") != nullptr,
          "sole-output self-loop diagnosed");
    std::string healed;
    check(cr::heal_first159(&state, &healed).empty() &&
              contains(healed,
                       "removed looped material entry"),
          "looped material removed when materials keep "
          "others");
    heal_to_ok(state, "sole-output self-loop heal");
    check(state.recipes[0].materials.size() == 1 &&
              state.recipes[0].materials[0].item_id ==
                  "iron_ore",
          "loop broken from the material side");
  }
  {
    // Self-loop alone on both sides: the output is
    // reassigned to a disclosed placeholder, never
    // emptying a side.
    cr::State159 state;
    state.items.push_back(herb());
    cr::Recipe159 recipe = cr::make_recipe159(
        "loop_brew", "Loop brew", cr::Station159::Alchemy,
        0);
    recipe.materials.push_back(cr::make_entry159("herb", 1));
    recipe.outputs.push_back(cr::make_entry159("herb", 2));
    state.recipes.push_back(recipe);
    check(cr::diagnostic_count159(state) == 1,
          "lone self-loop diagnosed");
    std::string healed;
    check(cr::heal_first159(&state, &healed).empty() &&
              contains(healed, "reassigned looped output"),
          "lone looped output reassigned");
    heal_to_ok(state, "lone self-loop heal");
    check(state.recipes[0].outputs[0].item_id != "herb",
          "output no longer loops");
  }
  {
    cr::State159 state = base_state();
    state.capacity = 2;
    state.max_recipes = 1;
    state.recipes.push_back(state.recipes.front());
    state.recipes[1].id = "second_recipe";
    state.max_entries_per_recipe = 1;
    check(cr::diagnostic_count159(state) == 4 &&
              diag_of(cr::diagnostics159(state),
                      cr::DiagnosticKind159::CapacityExceeded,
                      "table") != nullptr &&
              diag_of(cr::diagnostics159(state),
                      cr::DiagnosticKind159::CapacityExceeded,
                      "recipes") != nullptr &&
              diag_of(cr::diagnostics159(state),
                      cr::DiagnosticKind159::CapacityExceeded,
                      "smelt_iron") != nullptr,
          "authored capacity exceeded diagnosed");
    heal_to_ok(state, "capacity heal");
    check(state.capacity == 4 && state.max_recipes == 2 &&
              state.max_entries_per_recipe == 2,
          "authored limits raised to fit");
  }
}

void test_edits_and_refusals() {
  cr::State159 state = base_state();
  check(cr::add_item159(
            &state,
            cr::make_item159("shield", "Shield",
                             cr::Category159::Equipment,
                             cr::Rarity159::Uncommon, 1, 4200,
                             220, "An oak shield."))
            .empty() &&
            state.items.size() == 5,
        "add item");
  check(cr::add_material159(&state, "smelt_iron",
                            cr::make_entry159("herb", 1))
            .empty() &&
            state.recipes[0].materials.size() == 2,
        "add material");
  check(cr::add_output159(&state, "smelt_iron",
                          cr::make_entry159("ash", 1))
                .empty() == false,
        "add unknown output refused inline");
  check(cr::add_output159(&state, "smelt_iron",
                          cr::make_entry159("shield", 1))
            .empty() &&
            state.recipes[0].outputs.size() == 2,
        "add output");
  check(cr::set_material_quantity159(&state, "smelt_iron", 1,
                                     3)
            .empty() &&
            state.recipes[0].materials[1].quantity == 3,
        "set material quantity");
  check(cr::set_output_quantity159(&state, "smelt_iron", 1, 2)
            .empty() &&
            state.recipes[0].outputs[1].quantity == 2,
        "set output quantity");
  check(cr::swap_materials159(&state, "smelt_iron", 0, 1)
            .empty() &&
            state.recipes[0].materials[0].item_id == "herb",
        "swap materials");
  check(cr::swap_outputs159(&state, "smelt_iron", 0, 1)
            .empty() &&
            state.recipes[0].outputs[0].item_id == "shield",
        "swap outputs");
  check(cr::set_material_item159(&state, "smelt_iron", 0,
                                 "iron_ore")
                .empty() == false,
        "set material to existing material refused");
  check(cr::set_output_item159(&state, "smelt_iron", 0,
                               "herb")
                .empty() == false,
        "set output to a material refused (self-loop)");
  check(cr::rename_item_id159(&state, "shield", "oak_shield")
            .empty() &&
            state.recipes[0].outputs[0].item_id ==
                "oak_shield" &&
            state.find_item("oak_shield") != nullptr,
        "rename item rewrites output references");
  check(cr::rename_item_id159(&state, "iron_ore", "raw_iron")
            .empty() &&
            state.recipes[0].materials[1].item_id ==
                "raw_iron",
        "rename item rewrites material references");
  check(cr::set_item_name159(&state, "oak_shield",
                             "Oak shield")
                .empty() &&
            cr::set_item_category159(
                &state, "oak_shield",
                cr::Category159::Equipment)
                .empty() &&
            cr::set_item_rarity159(&state, "oak_shield",
                                   cr::Rarity159::Rare)
                .empty() &&
            cr::set_item_stack_limit159(&state, "oak_shield",
                                        1)
                .empty() &&
            cr::set_item_unit_weight159(&state, "oak_shield",
                                        4000)
                .empty() &&
            cr::set_item_value159(&state, "oak_shield", 240)
                .empty() &&
            cr::set_item_description159(
                &state, "oak_shield", "Oak and iron.")
                .empty(),
        "set item fields");
  check(cr::set_recipe_name159(&state, "smelt_iron",
                               "Smelt iron and more")
                .empty() &&
            cr::set_recipe_station159(&state, "smelt_iron",
                                      cr::Station159::Forge)
                .empty() &&
            cr::set_recipe_duration159(&state, "smelt_iron",
                                       4000)
                .empty(),
        "set recipe fields");
  cr::Recipe159 second = cr::make_recipe159(
      "brew_potion", "Brew potion", cr::Station159::Alchemy,
      5000);
  second.materials.push_back(cr::make_entry159("herb", 3));
  second.outputs.push_back(cr::make_entry159("potion", 1));
  check(cr::add_recipe159(&state, second).empty() &&
            state.recipes.size() == 2,
        "add recipe");
  check(cr::rename_recipe_id159(&state, "brew_potion",
                                "brew_tonic")
            .empty() &&
            state.find_recipe("brew_tonic") != nullptr,
        "rename recipe id");
  check(cr::remove_material159(&state, "brew_tonic", 0)
                .empty() == false,
        "removing the last material refused");
  check(cr::remove_output159(&state, "brew_tonic", 0)
                .empty() == false,
        "removing the last output refused");
  check(cr::remove_recipe159(&state, "brew_tonic").empty() &&
            state.recipes.size() == 1,
        "remove recipe");
  check(cr::set_capacity159(&state, 128).empty() &&
            cr::set_limits159(&state, 128, 64, 128).empty() &&
            state.capacity == 128 && state.max_recipes == 64,
        "set capacity and limits");
  check(cr::remove_item159(&state, "oak_shield")
                .empty() == false,
        "removing a referenced item refused");
  check(cr::diagnostic_count159(state) == 0,
        "edits kept the state clean");

  // Named refusals, byte-identical.
  expect_refusal(
      state,
      [&] { return cr::add_item159(&state, herb()); },
      "DuplicateItemId", "add duplicate item refused");
  expect_refusal(
      state,
      [&] {
        return cr::add_item159(
            &state,
            cr::make_item159("Bad Id", "Bad",
                             cr::Category159::Misc,
                             cr::Rarity159::Common, 1, 0, 1,
                             "Bad."));
      },
      "ItemIdInvalid", "add invalid item id refused");
  expect_refusal(
      state,
      [&] {
        return cr::set_item_value159(&state, "potion", -1);
      },
      "InvalidItemValue", "negative item value refused");
  expect_refusal(
      state,
      [&] { return cr::remove_item159(&state, "nope"); },
      "ItemUnknown", "remove unknown item refused");
  expect_refusal(
      state,
      [&] {
        return cr::rename_item_id159(&state, "potion",
                                     "herb");
      },
      "DuplicateItemId", "rename onto existing id refused");
  expect_refusal(
      state,
      [&] {
        cr::Recipe159 bare = cr::make_recipe159(
            "bare_recipe", "Bare recipe",
            cr::Station159::Workbench, 1000);
        return cr::add_recipe159(&state, bare);
      },
      "EmptyMaterials", "add empty recipe refused");
  expect_refusal(
      state,
      [&] {
        cr::Recipe159 loop = cr::make_recipe159(
            "loop_recipe", "Loop recipe",
            cr::Station159::Alchemy, 0);
        loop.materials.push_back(cr::make_entry159("herb", 1));
        loop.outputs.push_back(cr::make_entry159("herb", 2));
        return cr::add_recipe159(&state, loop);
      },
      "SelfLoop", "add self-loop recipe refused");
  expect_refusal(
      state,
      [&] {
        return cr::set_recipe_duration159(&state,
                                          "smelt_iron", -1);
      },
      "InvalidDuration", "negative duration refused");
  expect_refusal(
      state,
      [&] {
        return cr::add_material159(
            &state, "smelt_iron",
            cr::make_entry159("mystery_root", 1));
      },
      "UnknownMaterial", "add unknown material refused");
  expect_refusal(
      state,
      [&] {
        return cr::add_output159(
            &state, "smelt_iron",
            cr::make_entry159("mystery_gem", 1));
      },
      "UnknownOutput", "add unknown output refused");
  expect_refusal(
      state,
      [&] {
        return cr::add_material159(
            &state, "smelt_iron",
            cr::make_entry159("herb", 1));
      },
      "DuplicateMaterial", "add duplicate material refused");
  expect_refusal(
      state,
      [&] {
        return cr::set_material_quantity159(
            &state, "smelt_iron", 0, 0);
      },
      "InvalidMaterialQuantity",
      "zero material quantity refused");
  expect_refusal(
      state,
      [&] {
        return cr::set_output_quantity159(&state,
                                          "smelt_iron", 0, -1);
      },
      "InvalidOutputQuantity",
      "negative output quantity refused");
  expect_refusal(
      state,
      [&] {
        return cr::remove_material159(&state, "smelt_iron",
                                      99);
      },
      "EntryUnknown", "remove unknown entry refused");
  expect_refusal(
      state,
      [&] {
        return cr::set_recipe_duration159(&state, "nope", 1);
      },
      "RecipeUnknown", "edit unknown recipe refused");
  expect_refusal(
      state, [&] { return cr::set_capacity159(&state, 2); },
      "CapacityExceeded", "capacity below rows refused");
  expect_refusal(
      state,
      [&] { return cr::set_limits159(&state, 128, 64, 2); },
      "CapacityExceeded", "entry limit below rows refused");
  check(contains(cr::add_item159(nullptr, herb()),
                 "NullTarget") &&
            contains(cr::heal_first159(nullptr, nullptr),
                     "NullTarget") &&
            contains(cr::load_demo159(nullptr),
                     "NullTarget") &&
            contains(cr::clear159(nullptr), "NullTarget"),
        "null targets refused by name");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  cr::State159 demo = cr::make_demo_state159();
  check(cr::set_recipe_duration159(&demo, "burn_wood", 2000)
            .empty() &&
            cr::diagnostic_count159(demo) == 5,
        "unrelated edit stands beside diagnostics");
  check(cr::rename_item_id159(&demo, "wood", "oak_wood")
            .empty() &&
            demo.recipes[3].materials[0].item_id == "oak_wood",
        "rename rewrites references beside diagnostics");
  expect_refusal(
      demo,
      [&] {
        return cr::set_output_quantity159(&demo,
                                          "smelt_iron", 0, 0);
      },
      "InvalidOutputQuantity",
      "new diagnostic beside old ones refused");

  // Load demo and clear.
  cr::State159 loaded;
  check(cr::load_demo159(&loaded).empty() &&
            cr::diagnostic_count159(loaded) == 5,
        "load demo");
  check(cr::clear159(&loaded).empty() &&
            loaded.items.empty() && loaded.recipes.empty() &&
            cr::diagnostic_count159(loaded) == 0,
        "clear");
}

void test_serialization() {
  const cr::State159 base = base_state();
  const std::string text = cr::serialize159(base);
  check(contains(text, "weftforge-craft159 1") &&
            contains(text, "recipe id=smelt_iron") &&
            contains(text, "material item=iron_ore "
                           "quantity=2") &&
            contains(text, "output item=iron_ingot "
                           "quantity=1"),
        "canonical text shape");
  cr::State159 back;
  check(cr::deserialize159(text, &back).empty() &&
            back == base && cr::serialize159(back) == text,
        "round-trip exact");
  // Diagnostic states round-trip as diagnostics.
  const cr::State159 demo = cr::make_demo_state159();
  const std::string demo_text = cr::serialize159(demo);
  cr::State159 demo_back;
  check(cr::deserialize159(demo_text, &demo_back).empty() &&
            demo_back == demo &&
            cr::diagnostic_count159(demo_back) == 5 &&
            cr::serialize159(demo_back) == demo_text,
        "diagnostic state round-trips");
  // Escaped text round-trips.
  cr::State159 escaped = base_state();
  escaped.recipes[0].name = "Smelt: 100% (hot)";
  escaped.items[0].description = "Line one; 50% off!";
  const std::string escaped_text = cr::serialize159(escaped);
  cr::State159 escaped_back;
  check(cr::deserialize159(escaped_text, &escaped_back)
                .empty() &&
            escaped_back == escaped,
        "escaped text round-trips");

  const auto refuse = [](const std::string& bad,
                         const char* needle,
                         const char* what) {
    cr::State159 target = base_state();
    const std::string before = cr::serialize159(target);
    const std::string error =
        cr::deserialize159(bad, &target);
    check(!error.empty() && contains(error, needle), what);
    check(cr::serialize159(target) == before,
          "malformed target byte-identical");
  };
  const auto mutated = [&text](const std::string& from,
                               const std::string& to) {
    std::string out = text;
    const std::size_t at = out.find(from);
    check(at != std::string::npos, "mutation anchor found");
    if (at != std::string::npos)
      out.replace(at, from.size(), to);
    return out;
  };
  refuse("", "Malformed:header", "empty text refused");
  refuse(mutated("weftforge-craft159 1",
                 "weftforge-craft159 2"),
         "Malformed:header", "bad header refused");
  refuse(mutated("authored_only=1", "authored_only=0"),
         "AuthoredOnlyRequired", "authored-only refused");
  refuse(mutated("authored_only=1", "authored_only=2"),
         "settings_authored_only", "bad flag refused");
  refuse(mutated("capacity=64", "capacity=064"),
         "settings_capacity", "noncanonical number refused");
  refuse(mutated("capacity=64", "capacity=999"),
         "settings_capacity", "capacity range refused");
  refuse(mutated("items count=4", "items count=5"),
         "item_shape", "item count mismatch refused");
  refuse(mutated("items count=4", "items count=999"),
         "items_count_range", "item count range refused");
  refuse(mutated("category=material", "category=drink"),
         "item_category", "bad category refused");
  refuse(mutated("rarity=common", "rarity=shiny"),
         "item_rarity", "bad rarity refused");
  refuse(mutated("value_coins=8", "value_coins=9999999999"),
         "ValueInvalid", "value range refused");
  refuse(mutated("name=Iron%20ore", "name=Iron%20ore%50"),
         "item_name_escape", "trailing escape refused");
  refuse(mutated("name=Smelt%20iron", "name=Smelt iron"),
         "recipe_shape", "unescaped space refused");
  refuse(mutated("name=Smelt%20iron",
                 "name=Smelt%2firon"),
         "recipe_name_escape", "lowercase escape refused");
  refuse(mutated("station=forge", "station=kiln"),
         "recipe_station", "bad station refused");
  refuse(mutated("duration_ms=3000",
                 "duration_ms=99999999999"),
         "DurationInvalid", "duration range refused");
  refuse(mutated("duration_ms=3000", "duration_ms=+3000"),
         "recipe_duration_ms", "signed number refused");
  refuse(mutated("materials=1", "materials=2"),
         "material_shape", "material count mismatch refused");
  refuse(mutated("outputs=1", "outputs=2"),
         "output_shape", "output count mismatch refused");
  refuse(mutated("quantity=2", "quantity=100001"),
         "QuantityInvalid", "quantity range refused");
  refuse(mutated("quantity=1", "quantity=-0"),
         "output_quantity", "negative zero refused");
  refuse(mutated("item=iron_ore", "item=Iron_ore"),
         "EntryItemIdInvalid", "invalid entry id refused");
  refuse(mutated("end\n", ""), "missing_end",
         "missing end refused");
  refuse(text + "extra\n", "trailing",
         "trailing text refused");
  check(contains(cr::deserialize159(text, nullptr),
                 "NullTarget"),
        "deserialize null target refused");
}
// Headless frame evidence: the real draw_quest
// with the craft159 section inside,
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

struct Frame159 {
  p79::QuestState state;
  q64::QuestPanel panel;
  p79::QuestResult result;
};

void render_frame159(Frame159& frame, UiContext& ui,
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
  const int height = 5500;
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

  Frame159 frame;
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
        "frame load authored demo");
  craft.last_status =
      "loaded authored demo (5 item definitions, 5 "
      "recipe rows, 4 distinct, 5 named diagnostics; "
      "authored data only, nothing is crafted)";
  craft.last_error =
      "Craft159InvalidMaterialQuantity:subject="
      "brew_potion:field=material_quantity:herb:"
      "entry=0:quantity=0";
  sk::State156& skill = frame.state.skill156;
  check(sk::load_demo156(&skill).empty(),
        "frame load skill156 demo");
  render_frame159(frame, ui, width, height);
  const cr::Probe159& probe = frame.result.craft159_probe;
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
            frame.result.skill156_probe.diagnostic_count ==
                5 &&
            probe.item_count == 5 && probe.recipe_count == 5 &&
            probe.material_entry_count == 5 &&
            probe.output_entry_count == 4 &&
            probe.total_material_units == 6 &&
            probe.total_output_units == 5 &&
            probe.total_material_value == 74 &&
            probe.total_output_value == 192 &&
            probe.total_net_value == 118 &&
            probe.diagnostic_count == 5 &&
            probe.item_rows.size() == 5 &&
            probe.entry_rows.size() == 11 &&
            probe.diagnostics.size() == 5 &&
            probe.authored_only,
        "craft section inside quest panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_crafting=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("craft159_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en quest panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 5; ++step)
    check(cr::heal_first159(&craft, nullptr).empty(),
          "frame heal step");
  craft.last_error.clear();
  craft.last_status =
      "all diagnostics healed (herb quantity authored, "
      "unknown material removed, looped output removed, "
      "placeholder output added, duplicate dropped; "
      "runtime crafting NOT_DONE)";
  render_frame159(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.recipe_count == 4 &&
            probe.material_entry_count == 4 &&
            probe.output_entry_count == 4 &&
            probe.total_material_units == 6 &&
            probe.total_output_units == 4 &&
            probe.total_material_value == 86 &&
            probe.total_output_value == 100 &&
            probe.total_net_value == 14 &&
            probe.summary.status == "ok" &&
            probe.entry_rows.size() == 8 &&
            probe.entry_rows[0].item_id == "iron_ore" &&
            probe.entry_rows[0].status == "ok" &&
            probe.item_rows[2].material_units == 1 &&
            probe.item_rows[2].output_units == 1,
        "healed craft stands in frame, rows read");
  (void)capture("craft159_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::QuestResult null_result = p79::draw_quest(
      "Quest / Dialogue###quest", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "quest panel null state refused by name");
  cr::SectionResult159 null_section =
      cr::render_section159(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "craft section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance159-20261227";
  test_verdict_and_demo();
  test_legitimacy_and_values();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor159 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
