// One-hundred-fifty-eighth cut B group: editor
// shop / economy definition upgrade data layer
// (editor_shop158.h), mounted as a section of the
// existing Quest / Dialogue panel (panels79
// draw_quest over quest64, directly below the
// inventory155 backpack / item-definition section
// and above the skill156 section; no shop panel
// exists in the registry and shops reference the
// item table that panel already authors). Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - shop definitions (id, name, currency kind,
//     markup permille, buyback permille, refresh
//     interval seconds, per-entry stock cap) with
//     stock entries (item reference, stock units,
//     base unit price, purchase limit) over the
//     inventory155 item definitions; buy / sell
//     prices and stock-value totals as pure
//     functions withheld by name;
//   - named diagnostics (duplicate item / shop
//     id, empty names, invalid item value, empty
//     shop, invalid markup / buyback, spread
//     inverted, invalid refresh / shop limits,
//     unknown item, duplicate stock entry, invalid
//     stock / price / purchase limit, purchase
//     limit over stock, stock over cap, authored
//     capacity) healed one at a time, strictly
//     reducing, until summary ok; zero stock, zero
//     base price, zero purchase limit, zero
//     buyback and zero refresh are legitimate and
//     never diagnosed;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Quest / Dialogue panel frames (the
//     real draw_quest with the shop158 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime trading NOT_DONE,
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
//   tests/test_editor158.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance158-20261227).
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

namespace sh = wf::editor::shop158;
namespace q64 = wf::editor::quest64;
namespace q153 = wf::editor::quest153;
namespace d154 = wf::editor::dialogue154;
namespace inv = wf::editor::inventory155;
namespace sk = wf::editor::skill156;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const sh::Diagnostic158* diag_of(
    const std::vector<sh::Diagnostic158>& diagnostics,
    sh::DiagnosticKind158 kind, const char* subject) {
  for (const sh::Diagnostic158& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

sh::ItemDef158 potion() {
  return sh::make_item158(
      "potion", "Potion", sh::Category158::Consumable,
      sh::Rarity158::Common, 20, 300, 50,
      "Restores health when used.");
}
sh::ItemDef158 herb() {
  return sh::make_item158("herb", "Herb",
                          sh::Category158::Material,
                          sh::Rarity158::Common, 50, 40, 12,
                          "A bitter field herb.");
}
sh::ItemDef158 sword() {
  return sh::make_item158(
      "sword", "Sword", sh::Category158::Equipment,
      sh::Rarity158::Uncommon, 1, 2400, 300,
      "A plain steel sword.");
}

// Clean base: three item definitions, one shop
// (coins, markup 1200, buyback 500, refresh 3600,
// stock cap 99) with three entries, 53 units,
// stock value 60*10 + 15*40 + 360*3 = 2280,
// buyback value 30*10 + 7*40 + 180*3 = 1120.
sh::State158 base_state() {
  sh::State158 state;
  state.items.push_back(potion());
  state.items.push_back(herb());
  state.items.push_back(sword());
  sh::Shop158 shop = sh::make_shop158(
      "general_store", "General store",
      sh::Currency158::Coins, 1200, 500, 3600, 99);
  shop.entries.push_back(sh::make_entry158("potion", 10, 50, 5));
  shop.entries.push_back(sh::make_entry158("herb", 40, 12, 0));
  shop.entries.push_back(sh::make_entry158("sword", 3, 300, 1));
  state.shops.push_back(shop);
  return state;
}

// A refusal must be named and leave the state
// byte-identical (serialize158).
template <typename Fn>
void expect_refusal(sh::State158& state, Fn&& edit,
                    const char* needle, const char* what) {
  const std::string before = sh::serialize158(state);
  const std::string error = edit();
  check(!error.empty() && contains(error, needle), what);
  check(sh::serialize158(state) == before,
        "refusal byte-identical");
}

void heal_to_ok(sh::State158& state, const char* what) {
  for (int step = 0; step < 32; ++step) {
    if (sh::diagnostic_count158(state) == 0) break;
    const std::size_t before =
        sh::diagnostic_count158(state);
    check(sh::heal_first158(&state, nullptr).empty(), what);
    check(sh::diagnostic_count158(state) < before,
          "heal strictly reduces");
  }
  check(sh::diagnostic_count158(state) == 0 &&
            sh::summary158(state).status == "ok",
        what);
}

void test_verdict_and_demo() {
  check(!sh::kRealWindowVerified &&
            !sh::kRealClickVerified && !sh::kGpuVerified &&
            !sh::kRegisteredAsPanel &&
            sh::kEmbeddedInQuestPanel &&
            sh::kEditorAppMounted &&
            !sh::kRuntimeTradingDone &&
            !sh::kPersistenceDone && sh::kAuthoredShopOnly &&
            sh::kAppPanelCount158 == 68 &&
            sh::kI18nEntryCount158 == 114 &&
            sh::kCjkMergeCount158 == 359 &&
            !sh::kA3Authorized && !sh::kBeyondUeClaimed,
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
  check(contains(sh::claim_runtime_trading158(),
                 "RuntimeTradingNotDone") &&
            contains(sh::claim_persistence158(),
                     "PersistenceNotDone") &&
            contains(sh::claim_real_window158(),
                     "RealWindowNotVerified"),
        "honest-gap claims refused by name");
  check(std::string(sh::currency_name158(
                sh::Currency158::Reputation)) ==
                "reputation" &&
            std::string(sh::diagnostic_kind_name158(
                sh::DiagnosticKind158::SpreadInverted)) ==
                "SpreadInverted",
        "enum names");

  const sh::State158 empty = sh::make_default_state158();
  check(empty.items.empty() && empty.shops.empty() &&
            sh::validate_state158(empty).empty() &&
            sh::diagnostics158(empty).empty() &&
            sh::summary158(empty).status == "ok",
        "empty state clean");
  const sh::ShopEvaluation158 unknown =
      sh::evaluate_shop158(empty, "nope");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownShop"),
        "unknown shop withheld by name");

  sh::State158 demo = sh::make_demo_state158();
  check(sh::validate_state158(demo).empty(),
        "demo validates structurally");
  const sh::Summary158 summary = sh::summary158(demo);
  check(summary.item_count == 4 &&
            summary.distinct_item_count == 4 &&
            summary.shop_count == 3 &&
            summary.distinct_shop_count == 2 &&
            summary.entry_count == 6 &&
            summary.total_units == 207 &&
            summary.total_stock_value == 11340 &&
            summary.total_buyback_value == 6112 &&
            summary.withheld_shop_count == 2 &&
            summary.diagnostic_count == 5 &&
            summary.definition_count == 0 &&
            summary.pricing_count == 2 &&
            summary.reference_count == 1 &&
            summary.capacity_count == 1 &&
            summary.status == "diagnostics",
        "demo summary numbers");
  const std::vector<sh::Diagnostic158> diagnostics =
      sh::diagnostics158(demo);
  check(diagnostics.size() == 5 &&
            diag_of(diagnostics,
                    sh::DiagnosticKind158::StockOverCap,
                    "harbor_general") != nullptr &&
            diag_of(diagnostics,
                    sh::DiagnosticKind158::SpreadInverted,
                    "night_market") != nullptr &&
            diag_of(diagnostics,
                    sh::DiagnosticKind158::UnknownItem,
                    "night_market") != nullptr &&
            diag_of(diagnostics,
                    sh::DiagnosticKind158::InvalidPrice,
                    "night_market") != nullptr &&
            diag_of(diagnostics,
                    sh::DiagnosticKind158::DuplicateShopId,
                    "harbor_general") != nullptr,
        "demo exactly five named diagnostics");
  check(contains(diagnostics[0].detail, "over_by=51") &&
            contains(diagnostics[1].detail,
                     "buyback_permille=1200") &&
            contains(diagnostics[2].detail,
                     "item:mystery_gem") &&
            contains(diagnostics[3].detail, "base_price=-5"),
        "demo diagnostic details named");
  const sh::ShopEvaluation158 harbor =
      sh::evaluate_shop158(demo, "harbor_general");
  check(harbor.known && harbor.withheld &&
            contains(harbor.status, "DuplicateShopId") &&
            harbor.entry_count == 3 &&
            harbor.total_units == 193 &&
            harbor.stock_value == 10680 &&
            harbor.buyback_value == 5320 &&
            harbor.currency == "coins" &&
            harbor.markup_permille == 1200 &&
            harbor.buyback_permille == 500 &&
            harbor.refresh_interval_seconds == 3600 &&
            harbor.stock_cap == 99,
        "harbor total withheld by duplicate name");
  const sh::ShopEvaluation158 night =
      sh::evaluate_shop158(demo, "night_market");
  check(night.known && night.withheld &&
            contains(night.status, "SpreadInverted") &&
            night.entry_count == 3 &&
            night.total_units == 14 &&
            night.stock_value == 660 &&
            night.buyback_value == 792 &&
            night.currency == "gems",
        "night total withheld by spread name");
  const std::vector<sh::ItemRow158> item_rows =
      sh::item_rows158(demo);
  const std::vector<sh::EntryRow158> entry_rows =
      sh::entry_rows158(demo);
  check(item_rows.size() == 4 && entry_rows.size() == 9 &&
            item_rows[0].stocked_shops == 1 &&
            item_rows[0].stocked_units == 150 &&
            item_rows[1].stocked_shops == 2 &&
            item_rows[1].stocked_units == 50 &&
            entry_rows[0].buy_price == 60 &&
            entry_rows[0].sell_price == 30 &&
            entry_rows[0].status == "StockOverCap" &&
            entry_rows[3].item_id == "mystery_gem" &&
            entry_rows[3].status == "UnknownItem" &&
            entry_rows[4].status == "InvalidPrice" &&
            entry_rows[6].status == "DuplicateShopId",
        "demo rows read with prices and statuses");

  const std::size_t expected[5] = {4, 3, 2, 1, 0};
  for (int step = 0; step < 5; ++step) {
    std::string healed;
    const std::string error =
        sh::heal_first158(&demo, &healed);
    check(error.empty() && !healed.empty() &&
              contains(healed, "disclosed"),
          "demo heal step named and disclosed");
    check(sh::diagnostic_count158(demo) == expected[step],
          "demo heal strictly reduces 5-4-3-2-1-0");
  }
  const sh::Summary158 healed_summary = sh::summary158(demo);
  check(healed_summary.status == "ok" &&
            healed_summary.shop_count == 2 &&
            healed_summary.entry_count == 5 &&
            healed_summary.total_units == 205 &&
            healed_summary.total_stock_value == 11520 &&
            healed_summary.total_buyback_value == 5740 &&
            healed_summary.withheld_shop_count == 0,
        "healed demo summary ok numbers");
  const sh::ShopEvaluation158 harbor_ok =
      sh::evaluate_shop158(demo, "harbor_general");
  const sh::ShopEvaluation158 night_ok =
      sh::evaluate_shop158(demo, "night_market");
  check(!harbor_ok.withheld && harbor_ok.status == "ok" &&
            harbor_ok.stock_value == 10680 &&
            harbor_ok.buyback_value == 5320 &&
            harbor_ok.total_units == 193 &&
            harbor_ok.stock_cap == 150 &&
            !night_ok.withheld && night_ok.status == "ok" &&
            night_ok.stock_value == 840 &&
            night_ok.buyback_value == 420 &&
            night_ok.total_units == 12 &&
            night_ok.buyback_permille == 500,
        "healed shop totals stand");
  check(contains(sh::heal_first158(&demo, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
  check(contains(sh::describe158(demo), "summary=ok") &&
            contains(sh::describe158(demo),
                     "runtime_trading=NOT_DONE") &&
            contains(sh::describe158(demo), "registry=68"),
        "describe caliber");
}

void test_legitimacy_and_prices() {
  // Zero stock (sold out), zero base price (free),
  // zero purchase limit (unlimited), zero buyback
  // (buys nothing back), zero refresh (never), a
  // buyback of exactly 1000 permille, stock exactly
  // at the cap and a purchase limit exactly at the
  // stock are authored and legitimate.
  sh::State158 state;
  state.items.push_back(potion());
  state.items.push_back(herb());
  sh::Shop158 free_shop = sh::make_shop158(
      "free_stall", "Free stall", sh::Currency158::Tokens,
      1000, 0, 0, 10);
  free_shop.entries.push_back(
      sh::make_entry158("potion", 0, 0, 0));
  free_shop.entries.push_back(
      sh::make_entry158("herb", 10, 12, 10));
  state.shops.push_back(free_shop);
  sh::Shop158 full = sh::make_shop158(
      "full_buyback", "Full buyback",
      sh::Currency158::Reputation, 1000, 1000, 60, 99);
  full.entries.push_back(sh::make_entry158("herb", 5, 12, 0));
  state.shops.push_back(full);
  check(sh::diagnostics158(state).empty() &&
            sh::summary158(state).status == "ok" &&
            !sh::evaluate_shop158(state, "free_stall")
                 .withheld &&
            !sh::evaluate_shop158(state, "full_buyback")
                 .withheld,
        "zero stock/price/limit/buyback/refresh legitimate");
  const sh::ShopEvaluation158 free_eval =
      sh::evaluate_shop158(state, "free_stall");
  check(free_eval.stock_value == 120 &&
            free_eval.buyback_value == 0 &&
            free_eval.total_units == 10,
        "free stall totals stand");
  const sh::ShopEvaluation158 full_eval =
      sh::evaluate_shop158(state, "full_buyback");
  check(full_eval.stock_value == 60 &&
            full_eval.buyback_value == 60,
        "full buyback totals stand");

  // Price layer rounding: buy rounds up, sell
  // rounds down, spread never inverts by rounding.
  const sh::Shop158 shop = sh::make_shop158(
      "rounding", "Rounding", sh::Currency158::Coins, 1200,
      500, 0, 99);
  const sh::StockEntry158 herb_entry =
      sh::make_entry158("herb", 1, 12, 0);
  check(sh::buy_price158(shop, herb_entry) == 15 &&
            sh::sell_price158(shop, herb_entry) == 7,
        "buy ceil 14.4 to 15, sell floor 7.5 to 7");
  const sh::StockEntry158 penny =
      sh::make_entry158("herb", 1, 1, 0);
  const sh::Shop158 thin = sh::make_shop158(
      "thin", "Thin", sh::Currency158::Coins, 1, 999, 0, 99);
  check(sh::buy_price158(thin, penny) == 1 &&
            sh::sell_price158(thin, penny) == 0,
        "positive base never prices at zero");
  const sh::StockEntry158 free_entry =
      sh::make_entry158("herb", 1, 0, 0);
  check(sh::buy_price158(shop, free_entry) == 0 &&
            sh::sell_price158(shop, free_entry) == 0,
        "free entry prices at zero");
  const sh::State158 base = base_state();
  const sh::ShopEvaluation158 base_eval =
      sh::evaluate_shop158(base, "general_store");
  check(!base_eval.withheld && base_eval.total_units == 53 &&
            base_eval.stock_value == 2280 &&
            base_eval.buyback_value == 1120,
        "base shop totals are pure functions");
}

void test_diagnostic_kinds() {
  {
    sh::State158 state = base_state();
    state.items.push_back(potion());
    const auto diagnostics = sh::diagnostics158(state);
    check(diagnostics.size() == 1 &&
              diagnostics[0].kind ==
                  sh::DiagnosticKind158::DuplicateItemId,
          "duplicate item id diagnosed");
    check(sh::evaluate_shop158(state, "general_store")
              .withheld &&
              contains(sh::evaluate_shop158(state,
                                            "general_store")
                           .status,
                       "DuplicateItemId"),
          "duplicated item withholds stocking shop");
    heal_to_ok(state, "duplicate item heal");
    check(state.items.size() == 3, "duplicate item dropped");
  }
  {
    sh::State158 state = base_state();
    state.shops.push_back(state.shops.front());
    check(sh::diagnostic_count158(state) == 1 &&
              diag_of(sh::diagnostics158(state),
                      sh::DiagnosticKind158::DuplicateShopId,
                      "general_store") != nullptr,
          "duplicate shop id diagnosed");
    heal_to_ok(state, "duplicate shop heal");
    check(state.shops.size() == 1, "duplicate shop dropped");
  }
  {
    sh::State158 state = base_state();
    state.items[0].name = "  ";
    state.shops[0].name = "";
    check(sh::diagnostic_count158(state) == 2 &&
              diag_of(sh::diagnostics158(state),
                      sh::DiagnosticKind158::EmptyItemName,
                      "potion") != nullptr &&
              diag_of(sh::diagnostics158(state),
                      sh::DiagnosticKind158::EmptyShopName,
                      "general_store") != nullptr,
          "empty names diagnosed");
    check(!sh::evaluate_shop158(state, "general_store")
               .withheld,
          "empty names do not withhold totals");
    heal_to_ok(state, "empty name heal");
    check(state.items[0].name == "potion" &&
              state.shops[0].name == "general_store",
          "placeholder names authored from ids");
  }
  {
    sh::State158 state = base_state();
    state.items[1].value_coins = -3;
    check(sh::diagnostic_count158(state) == 1 &&
              diag_of(sh::diagnostics158(state),
                      sh::DiagnosticKind158::InvalidItemValue,
                      "herb") != nullptr,
          "negative item value diagnosed");
    heal_to_ok(state, "invalid item value heal");
    check(state.items[1].value_coins == 0,
          "placeholder value zero authored");
  }
  {
    sh::State158 state = base_state();
    sh::Shop158 empty_shop = sh::make_shop158(
        "empty_stall", "Empty stall", sh::Currency158::Coins,
        1200, 500, 3600, 99);
    state.shops.push_back(empty_shop);
    check(sh::diagnostic_count158(state) == 1 &&
              diag_of(sh::diagnostics158(state),
                      sh::DiagnosticKind158::EmptyShop,
                      "empty_stall") != nullptr,
          "empty shop diagnosed");
    std::string healed;
    check(sh::heal_first158(&state, &healed).empty() &&
              contains(healed, "placeholder entry herb"),
          "empty shop gains cheapest placeholder entry");
    heal_to_ok(state, "empty shop heal");
  }
  {
    // Empty shop with no items at all and a broken
    // stock cap: one heal authors the placeholder
    // item, the placeholder entry and a cap that
    // holds it, strictly reducing.
    sh::State158 state;
    sh::Shop158 shop = sh::make_shop158(
        "bare_stall", "Bare stall", sh::Currency158::Coins,
        1200, 500, 0, 0);
    state.shops.push_back(shop);
    check(sh::diagnostic_count158(state) == 2,
          "empty shop plus invalid limits diagnosed");
    heal_to_ok(state, "bare empty shop heal");
    check(state.items.size() == 1 &&
              state.shops[0].entries.size() == 1 &&
              state.shops[0].stock_cap == 1,
          "placeholder item entry and cap authored");
  }
  {
    sh::State158 state = base_state();
    state.shops[0].markup_permille = 0;
    check(sh::diagnostic_count158(state) == 1 &&
              diag_of(sh::diagnostics158(state),
                      sh::DiagnosticKind158::InvalidMarkup,
                      "general_store") != nullptr,
          "zero markup diagnosed");
    heal_to_ok(state, "invalid markup heal");
    check(state.shops[0].markup_permille == 1000,
          "placeholder markup 1000 authored");
  }
  {
    sh::State158 state = base_state();
    state.shops[0].buyback_permille = -1;
    check(sh::diagnostic_count158(state) == 1 &&
              diag_of(sh::diagnostics158(state),
                      sh::DiagnosticKind158::InvalidBuyback,
                      "general_store") != nullptr,
          "negative buyback diagnosed");
    heal_to_ok(state, "invalid buyback heal");
    check(state.shops[0].buyback_permille == 500,
          "placeholder buyback 500 authored");
  }
  {
    sh::State158 state = base_state();
    state.shops[0].buyback_permille = 1001;
    const auto diagnostics = sh::diagnostics158(state);
    check(diagnostics.size() == 1 &&
              diagnostics[0].kind ==
                  sh::DiagnosticKind158::SpreadInverted &&
              contains(diagnostics[0].detail,
                       "sell_above_buy"),
          "spread inverted diagnosed by name");
    heal_to_ok(state, "spread inverted heal");
    check(state.shops[0].buyback_permille == 500,
          "placeholder buyback restores the spread");
  }
  {
    sh::State158 state = base_state();
    state.shops[0].refresh_interval_seconds = -60;
    check(sh::diagnostic_count158(state) == 1 &&
              diag_of(sh::diagnostics158(state),
                      sh::DiagnosticKind158::InvalidRefresh,
                      "general_store") != nullptr,
          "negative refresh diagnosed");
    check(!sh::evaluate_shop158(state, "general_store")
               .withheld,
          "invalid refresh does not withhold totals");
    heal_to_ok(state, "invalid refresh heal");
    check(state.shops[0].refresh_interval_seconds == 0,
          "placeholder refresh never authored");
  }
  {
    sh::State158 state = base_state();
    state.shops[0].stock_cap = 0;
    check(sh::diagnostic_count158(state) == 1 &&
              diag_of(sh::diagnostics158(state),
                      sh::DiagnosticKind158::InvalidShopLimits,
                      "general_store") != nullptr,
          "non-positive stock cap diagnosed once");
    heal_to_ok(state, "invalid shop limits heal");
    check(state.shops[0].stock_cap == 40,
          "placeholder cap from widest stock authored");
  }
  {
    sh::State158 state = base_state();
    state.shops[0].entries.push_back(
        sh::make_entry158("mystery_gem", 2, 999, 1));
    check(sh::diagnostic_count158(state) == 1 &&
              diag_of(sh::diagnostics158(state),
                      sh::DiagnosticKind158::UnknownItem,
                      "general_store") != nullptr,
          "unknown item diagnosed");
    std::string healed;
    check(sh::heal_first158(&state, &healed).empty() &&
              contains(healed, "removed unknown-item entry"),
          "unknown entry removed when shop keeps others");
    heal_to_ok(state, "unknown item heal");
    check(state.shops[0].entries.size() == 3,
          "unknown entry gone");
  }
  {
    // Unknown item as the only entry: reassigned,
    // never emptying the shop.
    sh::State158 state;
    state.items.push_back(herb());
    sh::Shop158 shop = sh::make_shop158(
        "odd_stall", "Odd stall", sh::Currency158::Gems,
        1500, 500, 0, 50);
    shop.entries.push_back(
        sh::make_entry158("mystery_gem", 2, 999, 1));
    state.shops.push_back(shop);
    std::string healed;
    check(sh::heal_first158(&state, &healed).empty() &&
              contains(healed, "reassigned unknown item"),
          "sole unknown entry reassigned");
    heal_to_ok(state, "sole unknown item heal");
    check(state.shops[0].entries[0].item_id == "herb",
          "entry now stocks the known item");
  }
  {
    sh::State158 state = base_state();
    state.shops[0].entries.push_back(
        sh::make_entry158("herb", 5, 12, 0));
    check(sh::diagnostic_count158(state) == 1 &&
              diag_of(
                  sh::diagnostics158(state),
                  sh::DiagnosticKind158::DuplicateStockEntry,
                  "general_store") != nullptr,
          "duplicate stock entry diagnosed");
    heal_to_ok(state, "duplicate entry heal");
    check(state.shops[0].entries.size() == 3 &&
              state.shops[0].entries[1].stock == 40,
          "first entry kept, duplicate removed");
  }
  {
    sh::State158 state = base_state();
    state.shops[0].entries[0].stock = -2;
    check(sh::diagnostic_count158(state) == 1 &&
              diag_of(sh::diagnostics158(state),
                      sh::DiagnosticKind158::InvalidStock,
                      "general_store") != nullptr,
          "negative stock diagnosed");
    heal_to_ok(state, "invalid stock heal");
    check(state.shops[0].entries[0].stock == 0,
          "placeholder sold-out stock authored");
  }
  {
    sh::State158 state = base_state();
    state.shops[0].entries[1].base_price = -5;
    check(sh::diagnostic_count158(state) == 1 &&
              diag_of(sh::diagnostics158(state),
                      sh::DiagnosticKind158::InvalidPrice,
                      "general_store") != nullptr,
          "negative price diagnosed");
    heal_to_ok(state, "invalid price heal");
    check(state.shops[0].entries[1].base_price == 12,
          "placeholder price from item value authored");
  }
  {
    sh::State158 state = base_state();
    state.shops[0].entries[0].purchase_limit = -1;
    check(sh::diagnostic_count158(state) == 1 &&
              diag_of(
                  sh::diagnostics158(state),
                  sh::DiagnosticKind158::InvalidPurchaseLimit,
                  "general_store") != nullptr,
          "negative purchase limit diagnosed");
    heal_to_ok(state, "invalid purchase limit heal");
    check(state.shops[0].entries[0].purchase_limit == 0,
          "placeholder unlimited limit authored");
  }
  {
    sh::State158 state = base_state();
    state.shops[0].entries[2].purchase_limit = 9;
    const auto diagnostics = sh::diagnostics158(state);
    check(diagnostics.size() == 1 &&
              diagnostics[0].kind ==
                  sh::DiagnosticKind158::
                      PurchaseLimitExceedsStock &&
              contains(diagnostics[0].detail, "over_by=6"),
          "purchase limit over stock diagnosed");
    heal_to_ok(state, "purchase limit heal");
    check(state.shops[0].entries[2].purchase_limit == 3,
          "purchase limit clamped to stock");
  }
  {
    sh::State158 state = base_state();
    state.shops[0].entries[1].stock = 150;
    const auto diagnostics = sh::diagnostics158(state);
    check(diagnostics.size() == 1 &&
              diagnostics[0].kind ==
                  sh::DiagnosticKind158::StockOverCap &&
              contains(diagnostics[0].detail, "over_by=51"),
          "stock over cap diagnosed");
    heal_to_ok(state, "stock over cap heal");
    check(state.shops[0].stock_cap == 150 &&
              state.shops[0].entries[1].stock == 150,
          "authored cap raised, stock stands");
  }
  {
    sh::State158 state = base_state();
    state.capacity = 2;
    state.max_shops = 1;
    state.shops.push_back(state.shops.front());
    state.shops[1].id = "second_store";
    state.max_entries_per_shop = 2;
    check(sh::diagnostic_count158(state) == 4 &&
              diag_of(sh::diagnostics158(state),
                      sh::DiagnosticKind158::CapacityExceeded,
                      "table") != nullptr &&
              diag_of(sh::diagnostics158(state),
                      sh::DiagnosticKind158::CapacityExceeded,
                      "shops") != nullptr &&
              diag_of(sh::diagnostics158(state),
                      sh::DiagnosticKind158::CapacityExceeded,
                      "general_store") != nullptr,
          "authored capacity exceeded diagnosed");
    heal_to_ok(state, "capacity heal");
    check(state.capacity == 3 && state.max_shops == 2 &&
              state.max_entries_per_shop == 3,
          "authored limits raised to fit");
  }
}

void test_edits_and_refusals() {
  sh::State158 state = base_state();
  check(sh::add_item158(&state,
                        sh::make_item158(
                            "shield", "Shield",
                            sh::Category158::Equipment,
                            sh::Rarity158::Uncommon, 1, 4200,
                            220, "An oak shield."))
            .empty() &&
            state.items.size() == 4,
        "add item");
  check(sh::add_entry158(&state, "general_store",
                         sh::make_entry158("shield", 2, 220, 1))
            .empty() &&
            state.shops[0].entries.size() == 4,
        "add entry");
  check(sh::set_entry_stock158(&state, "general_store", 3, 4)
            .empty() &&
            state.shops[0].entries[3].stock == 4,
        "set entry stock");
  check(sh::set_entry_price158(&state, "general_store", 3,
                               200)
            .empty() &&
            sh::set_entry_purchase_limit158(
                &state, "general_store", 3, 2)
                .empty(),
        "set entry price and limit");
  check(sh::swap_entries158(&state, "general_store", 0, 3)
            .empty() &&
            state.shops[0].entries[0].item_id == "shield",
        "swap entries");
  check(sh::set_entry_item158(&state, "general_store", 0,
                              "potion")
                .empty() == false,
        "set entry item to stocked item refused");
  check(sh::rename_item_id158(&state, "shield", "oak_shield")
            .empty() &&
            state.shops[0].entries[0].item_id == "oak_shield" &&
            state.find_item("oak_shield") != nullptr,
        "rename item rewrites entry references");
  check(sh::set_item_name158(&state, "oak_shield",
                             "Oak shield")
                .empty() &&
            sh::set_item_category158(
                &state, "oak_shield",
                sh::Category158::Equipment)
                .empty() &&
            sh::set_item_rarity158(&state, "oak_shield",
                                   sh::Rarity158::Rare)
                .empty() &&
            sh::set_item_stack_limit158(&state, "oak_shield",
                                        1)
                .empty() &&
            sh::set_item_unit_weight158(&state, "oak_shield",
                                        4000)
                .empty() &&
            sh::set_item_value158(&state, "oak_shield", 240)
                .empty() &&
            sh::set_item_description158(
                &state, "oak_shield", "Oak and iron.")
                .empty(),
        "set item fields");
  check(sh::set_shop_name158(&state, "general_store",
                             "General store and more")
                .empty() &&
            sh::set_shop_currency158(
                &state, "general_store",
                sh::Currency158::Coins)
                .empty() &&
            sh::set_shop_markup158(&state, "general_store",
                                   1100)
                .empty() &&
            sh::set_shop_buyback158(&state, "general_store",
                                    600)
                .empty() &&
            sh::set_shop_refresh158(&state, "general_store",
                                    7200)
                .empty() &&
            sh::set_shop_stock_cap158(&state, "general_store",
                                      120)
                .empty(),
        "set shop fields");
  sh::Shop158 second = sh::make_shop158(
      "gem_stall", "Gem stall", sh::Currency158::Gems, 1500,
      500, 0, 50);
  second.entries.push_back(
      sh::make_entry158("herb", 5, 12, 0));
  check(sh::add_shop158(&state, second).empty() &&
            state.shops.size() == 2,
        "add shop");
  check(sh::rename_shop_id158(&state, "gem_stall",
                              "gem_market")
            .empty() &&
            state.find_shop("gem_market") != nullptr,
        "rename shop id");
  check(sh::remove_entry158(&state, "gem_market", 0)
                .empty() == false,
        "removing the last entry refused (empty shop)");
  check(sh::remove_shop158(&state, "gem_market").empty() &&
            state.shops.size() == 1,
        "remove shop");
  check(sh::set_capacity158(&state, 128).empty() &&
            sh::set_limits158(&state, 128, 64, 128).empty() &&
            state.capacity == 128 && state.max_shops == 64,
        "set capacity and limits");
  check(sh::remove_item158(&state, "oak_shield")
                .empty() == false,
        "removing a stocked item refused");
  check(sh::diagnostic_count158(state) == 0,
        "edits kept the state clean");

  // Named refusals, byte-identical.
  expect_refusal(
      state,
      [&] { return sh::add_item158(&state, potion()); },
      "DuplicateItemId", "add duplicate item refused");
  expect_refusal(
      state,
      [&] {
        return sh::add_item158(
            &state,
            sh::make_item158("Bad Id", "Bad",
                             sh::Category158::Misc,
                             sh::Rarity158::Common, 1, 0, 1,
                             "Bad."));
      },
      "ItemIdInvalid", "add invalid item id refused");
  expect_refusal(
      state,
      [&] {
        return sh::set_item_value158(&state, "potion", -1);
      },
      "InvalidItemValue", "negative item value refused");
  expect_refusal(
      state,
      [&] { return sh::remove_item158(&state, "nope"); },
      "ItemUnknown", "remove unknown item refused");
  expect_refusal(
      state,
      [&] {
        return sh::rename_item_id158(&state, "potion",
                                     "herb");
      },
      "DuplicateItemId", "rename onto existing id refused");
  expect_refusal(
      state,
      [&] {
        sh::Shop158 empty_shop = sh::make_shop158(
            "empty_stall", "Empty stall",
            sh::Currency158::Coins, 1200, 500, 0, 99);
        return sh::add_shop158(&state, empty_shop);
      },
      "EmptyShop", "add empty shop refused");
  expect_refusal(
      state,
      [&] {
        return sh::set_shop_markup158(&state,
                                      "general_store", 0);
      },
      "InvalidMarkup", "zero markup refused");
  expect_refusal(
      state,
      [&] {
        return sh::set_shop_buyback158(&state,
                                       "general_store", 1001);
      },
      "SpreadInverted", "inverted spread refused");
  expect_refusal(
      state,
      [&] {
        return sh::set_shop_buyback158(&state,
                                       "general_store", -1);
      },
      "InvalidBuyback", "negative buyback refused");
  expect_refusal(
      state,
      [&] {
        return sh::set_shop_refresh158(&state,
                                       "general_store", -1);
      },
      "InvalidRefresh", "negative refresh refused");
  expect_refusal(
      state,
      [&] {
        return sh::set_shop_stock_cap158(&state,
                                         "general_store", 2);
      },
      "StockOverCap", "cap below stock refused");
  expect_refusal(
      state,
      [&] {
        return sh::add_entry158(
            &state, "general_store",
            sh::make_entry158("mystery_gem", 1, 9, 0));
      },
      "UnknownItem", "add unknown-item entry refused");
  expect_refusal(
      state,
      [&] {
        return sh::add_entry158(
            &state, "general_store",
            sh::make_entry158("herb", 1, 12, 0));
      },
      "DuplicateStockEntry", "add duplicate entry refused");
  expect_refusal(
      state,
      [&] {
        return sh::set_entry_stock158(&state,
                                      "general_store", 1, -1);
      },
      "InvalidStock", "negative stock refused");
  expect_refusal(
      state,
      [&] {
        return sh::set_entry_stock158(&state,
                                      "general_store", 1, 500);
      },
      "StockOverCap", "stock over cap refused");
  expect_refusal(
      state,
      [&] {
        return sh::set_entry_price158(&state,
                                      "general_store", 1, -1);
      },
      "InvalidPrice", "negative price refused");
  expect_refusal(
      state,
      [&] {
        return sh::set_entry_purchase_limit158(
            &state, "general_store", 1, -1);
      },
      "InvalidPurchaseLimit",
      "negative purchase limit refused");
  expect_refusal(
      state,
      [&] {
        return sh::set_entry_purchase_limit158(
            &state, "general_store", 2, 99);
      },
      "PurchaseLimitExceedsStock",
      "purchase limit over stock refused");
  expect_refusal(
      state,
      [&] {
        return sh::remove_entry158(&state, "general_store",
                                   99);
      },
      "EntryUnknown", "remove unknown entry refused");
  expect_refusal(
      state,
      [&] {
        return sh::set_entry_stock158(&state, "nope", 0, 1);
      },
      "ShopUnknown", "edit unknown shop refused");
  expect_refusal(
      state, [&] { return sh::set_capacity158(&state, 2); },
      "CapacityExceeded", "capacity below rows refused");
  expect_refusal(
      state,
      [&] { return sh::set_limits158(&state, 128, 64, 2); },
      "CapacityExceeded", "entry limit below rows refused");
  check(contains(sh::add_item158(nullptr, potion()),
                 "NullTarget") &&
            contains(sh::heal_first158(nullptr, nullptr),
                     "NullTarget") &&
            contains(sh::load_demo158(nullptr),
                     "NullTarget") &&
            contains(sh::clear158(nullptr), "NullTarget"),
        "null targets refused by name");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  sh::State158 demo = sh::make_demo_state158();
  check(sh::set_shop_refresh158(&demo, "night_market", 60)
            .empty() &&
            sh::diagnostic_count158(demo) == 5,
        "unrelated edit stands beside diagnostics");
  check(sh::rename_item_id158(&demo, "shield", "oak_shield")
            .empty() &&
            demo.shops[1].entries[2].item_id == "oak_shield",
        "rename rewrites references beside diagnostics");
  expect_refusal(
      demo,
      [&] {
        return sh::set_entry_price158(&demo, "night_market",
                                      2, -1);
      },
      "InvalidPrice",
      "new diagnostic beside old ones refused");

  // Load demo and clear.
  sh::State158 loaded;
  check(sh::load_demo158(&loaded).empty() &&
            sh::diagnostic_count158(loaded) == 5,
        "load demo");
  check(sh::clear158(&loaded).empty() &&
            loaded.items.empty() && loaded.shops.empty() &&
            sh::diagnostic_count158(loaded) == 0,
        "clear");
}

void test_serialization() {
  const sh::State158 base = base_state();
  const std::string text = sh::serialize158(base);
  check(contains(text, "weftforge-shop158 1") &&
            contains(text, "shop id=general_store") &&
            contains(text, "entry item=potion stock=10"),
        "canonical text shape");
  sh::State158 back;
  check(sh::deserialize158(text, &back).empty() &&
            back == base && sh::serialize158(back) == text,
        "round-trip exact");
  // Diagnostic states round-trip as diagnostics.
  const sh::State158 demo = sh::make_demo_state158();
  const std::string demo_text = sh::serialize158(demo);
  sh::State158 demo_back;
  check(sh::deserialize158(demo_text, &demo_back).empty() &&
            demo_back == demo &&
            sh::diagnostic_count158(demo_back) == 5 &&
            sh::serialize158(demo_back) == demo_text,
        "diagnostic state round-trips");
  // Escaped text round-trips.
  sh::State158 escaped = base_state();
  escaped.shops[0].name = "Store: 100% (east)";
  escaped.items[0].description = "Line one; 50% off!";
  const std::string escaped_text = sh::serialize158(escaped);
  sh::State158 escaped_back;
  check(sh::deserialize158(escaped_text, &escaped_back)
                .empty() &&
            escaped_back == escaped,
        "escaped text round-trips");

  const auto refuse = [](const std::string& bad,
                         const char* needle,
                         const char* what) {
    sh::State158 target = base_state();
    const std::string before = sh::serialize158(target);
    const std::string error =
        sh::deserialize158(bad, &target);
    check(!error.empty() && contains(error, needle), what);
    check(sh::serialize158(target) == before,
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
  refuse(mutated("weftforge-shop158 1",
                 "weftforge-shop158 2"),
         "Malformed:header", "bad header refused");
  refuse(mutated("authored_only=1", "authored_only=0"),
         "AuthoredOnlyRequired", "authored-only refused");
  refuse(mutated("authored_only=1", "authored_only=2"),
         "settings_authored_only", "bad flag refused");
  refuse(mutated("capacity=64", "capacity=064"),
         "settings_capacity", "noncanonical number refused");
  refuse(mutated("capacity=64", "capacity=999"),
         "settings_capacity", "capacity range refused");
  refuse(mutated("items count=3", "items count=4"),
         "item_shape", "item count mismatch refused");
  refuse(mutated("items count=3", "items count=999"),
         "items_count_range", "item count range refused");
  refuse(mutated("category=consumable", "category=drink"),
         "item_category", "bad category refused");
  refuse(mutated("rarity=common", "rarity=shiny"),
         "item_rarity", "bad rarity refused");
  refuse(mutated("value_coins=50", "value_coins=9999999999"),
         "ValueInvalid", "value range refused");
  refuse(mutated("name=Potion", "name=Potion%50"),
         "item_name_escape", "trailing escape refused");
  refuse(mutated("name=General%20store", "name=General store"),
         "shop_shape", "unescaped space refused");
  refuse(mutated("name=General%20store",
                 "name=General%2fstore"),
         "shop_name_escape", "lowercase escape refused");
  refuse(mutated("currency=coins", "currency=gold"),
         "shop_currency", "bad currency refused");
  refuse(mutated("markup_permille=1200",
                 "markup_permille=12000"),
         "MarkupInvalid", "markup range refused");
  refuse(mutated("buyback_permille=500",
                 "buyback_permille=+500"),
         "shop_buyback_permille", "signed number refused");
  refuse(mutated("entries=3", "entries=4"),
         "entry_shape", "entry count mismatch refused");
  refuse(mutated("stock=10", "stock=100001"),
         "StockInvalid", "stock range refused");
  refuse(mutated("base_price=50", "base_price=-0"),
         "entry_base_price", "negative zero refused");
  refuse(mutated("item=potion", "item=Potion"),
         "EntryItemIdInvalid", "invalid entry id refused");
  refuse(mutated("end\n", ""), "missing_end",
         "missing end refused");
  refuse(text + "extra\n", "trailing",
         "trailing text refused");
  check(contains(sh::deserialize158(text, nullptr),
                 "NullTarget"),
        "deserialize null target refused");
}
// Headless frame evidence: the real draw_quest
// with the shop158 section inside,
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

struct Frame158 {
  p79::QuestState state;
  q64::QuestPanel panel;
  p79::QuestResult result;
};

void render_frame158(Frame158& frame, UiContext& ui,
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
  const int height = 4700;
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

  Frame158 frame;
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
        "frame load authored demo");
  shop.last_status =
      "loaded authored demo (4 item definitions, 3 "
      "shop rows, 2 distinct, 5 named diagnostics; "
      "authored data only, nothing is bought or sold)";
  shop.last_error =
      "Shop158StockOverCap:subject=harbor_general:"
      "field=stock:potion:entry=0:stock=150:"
      "stock_cap=99:over_by=51";
  sk::State156& skill = frame.state.skill156;
  check(sk::load_demo156(&skill).empty(),
        "frame load skill156 demo");
  render_frame158(frame, ui, width, height);
  const sh::Probe158& probe = frame.result.shop158_probe;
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
            frame.result.skill156_probe.diagnostic_count ==
                5 &&
            probe.item_count == 4 && probe.shop_count == 3 &&
            probe.entry_count == 6 &&
            probe.total_units == 207 &&
            probe.total_stock_value == 11340 &&
            probe.total_buyback_value == 6112 &&
            probe.diagnostic_count == 5 &&
            probe.item_rows.size() == 4 &&
            probe.entry_rows.size() == 9 &&
            probe.diagnostics.size() == 5 &&
            probe.authored_only,
        "shop section inside quest panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_trading=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("shop158_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en quest panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 5; ++step)
    check(sh::heal_first158(&shop, nullptr).empty(),
          "frame heal step");
  shop.last_error.clear();
  shop.last_status =
      "all diagnostics healed (stock cap raised, "
      "buyback authored, unknown entry removed, herb "
      "price authored, duplicate dropped; runtime "
      "trading NOT_DONE)";
  render_frame158(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.shop_count == 2 && probe.entry_count == 5 &&
            probe.total_units == 205 &&
            probe.total_stock_value == 11520 &&
            probe.total_buyback_value == 5740 &&
            probe.summary.status == "ok" &&
            probe.entry_rows.size() == 5 &&
            probe.entry_rows[0].item_id == "potion" &&
            probe.entry_rows[0].status == "ok" &&
            probe.item_rows[1].stocked_units == 50,
        "healed shop stands in frame, rows read");
  (void)capture("shop158_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::QuestResult null_result = p79::draw_quest(
      "Quest / Dialogue###quest", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "quest panel null state refused by name");
  sh::SectionResult158 null_section =
      sh::render_section158(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "shop section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance158-20261227";
  test_verdict_and_demo();
  test_legitimacy_and_prices();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor158 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
