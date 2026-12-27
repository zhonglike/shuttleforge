#pragma once

// Shuttleforge editor, 158th cut B group
// (2026-12-27): shop / economy definition upgrade
// (shop definitions, stock entries, buy / sell
// price data layer), mounted as a section of the
// existing Quest / Dialogue panel (panels79
// draw_quest over quest64, directly below the
// inventory155 backpack / item-definition section
// and above the skill156 section), not a new
// panel: no shop / economy panel exists in the
// registry, and Quest / Dialogue is the panel
// that already authors the item table (155), so
// shops and their stock entries live beside the
// item definitions they reference. Registry stays
// 68, the editor i18n table stays 114 entries and
// the CJK atlas merge stays 359 (English section
// copy, ripple zero asserted in tests).
// editor_app.cpp unchanged.
//
// What this adds (no prior shop data layer; the
// item definitions are the inventory155 rows,
// reused verbatim so a shop entry references the
// same item shape the backpack authors):
//   - item definitions: the inventory155
//     ItemDef155 rows (id / name / category /
//     rarity / stack limit / unit weight grams /
//     value coins / description). Only the fields
//     pricing reads are diagnosed here (duplicate
//     id, empty name, negative value); stack and
//     weight stay inventory155's diagnostics;
//   - shop definitions: id / name / currency kind
//     (coins, gems, tokens, reputation) / price
//     markup permille (buy price multiplier over
//     the entry base price, 1000 = 1.0x) / buyback
//     permille (sell price share of the buy price,
//     1000 = full buy price) / refresh interval
//     seconds (zero is never-refresh, legitimate)
//     / authored per-entry stock cap, holding
//     stock entries of (item reference, stock
//     units, authored base unit price, purchase
//     limit). Zero stock is sold out, zero base
//     price is a free entry, zero purchase limit
//     is unlimited and zero buyback is a shop that
//     buys nothing back; all four are authored
//     and legitimate, never diagnosed. Negative
//     stock / price / limit, a non-positive
//     markup, a negative buyback, a buyback over
//     1000 permille (sell price above buy price:
//     spread inverted) and a negative refresh are
//     diagnostics;
//   - price data layer: buy price and sell price
//     are pure integer functions of the authored
//     rows (buy = ceil(base * markup / 1000),
//     sell = floor(buy * buyback / 1000)); unit
//     totals, total stock value at buy price and
//     total buyback value are pure functions
//     withheld by name when a diagnostic makes
//     them untrustworthy, never guessed;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 paradigm), 19 kinds:
//     duplicate item / shop id, empty item / shop
//     name, invalid item value, empty shop,
//     invalid markup / buyback, spread inverted,
//     invalid refresh, invalid shop limits,
//     unknown item, duplicate stock entry, invalid
//     stock / price / purchase limit, purchase
//     limit exceeds stock, stock over the authored
//     cap and authored capacity exceeded. Each is
//     named and can be healed one at a time,
//     strictly reducing the count, until summary
//     ok; placeholder heals are disclosed in the
//     healed line;
//   - every edit transactional: the candidate is
//     validated whole and refused by name if it
//     would create a diagnostic that was not there
//     before; a refusal leaves the state
//     byte-identical (serialize158). Pre-existing
//     diagnostics never block unrelated edits or
//     heals; renaming an item id rewrites stock
//     entry references in the same transaction;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings /
//     count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: runtime trading NOT_DONE
// (nothing here buys, sells, restocks, refreshes
// or touches a game world; prices are authored
// data and pure functions only), persistence
// NOT_DONE (serialize158 is canonical in-memory
// text, not a saved format), real window / real
// click / GPU NOT_VERIFIED. A3 unauthorized, no
// AiPolicy widened, no claim of surpassing UE.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_inventory155.h"

namespace wf::editor::shop158 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInQuestPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeTradingDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredShopOnly = true;
inline constexpr std::size_t kAppPanelCount158 = 68;
inline constexpr std::size_t kI18nEntryCount158 = 114;
inline constexpr std::size_t kCjkMergeCount158 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxItems158 = 256;
inline constexpr std::size_t kMaxShops158 = 128;
inline constexpr std::size_t kMaxEntriesPerShop158 = 512;
inline constexpr std::size_t kMaxIdLength158 = 64;
inline constexpr std::size_t kMaxNameLength158 = 128;
inline constexpr std::size_t kMaxDescriptionLength158 = 512;
inline constexpr std::uint32_t kMaxStackLimit158 = 100000;
inline constexpr std::int64_t kMaxUnitWeightGrams158 =
    10000000LL;
inline constexpr std::int64_t kMaxValueCoins158 =
    1000000000LL;
inline constexpr std::int64_t kMaxStock158 = 100000LL;
inline constexpr std::int64_t kMaxBasePrice158 =
    1000000000LL;
inline constexpr std::int64_t kMaxPurchaseLimit158 =
    100000LL;
inline constexpr std::int64_t kMaxMarkupPermille158 =
    10000LL;
inline constexpr std::int64_t kMaxBuybackPermille158 =
    10000LL;
inline constexpr std::int64_t kFullPermille158 = 1000LL;
inline constexpr std::int64_t kMaxRefreshSeconds158 =
    31622400LL;
inline constexpr std::int64_t kMaxStockCap158 = 100000LL;

enum class Currency158 {
  Coins,
  Gems,
  Tokens,
  Reputation,
};

inline const char* currency_name158(Currency158 currency) {
  switch (currency) {
    case Currency158::Coins: return "coins";
    case Currency158::Gems: return "gems";
    case Currency158::Tokens: return "tokens";
    case Currency158::Reputation: return "reputation";
  }
  return "coins";
}

enum class DiagnosticKind158 {
  DuplicateItemId,
  DuplicateShopId,
  EmptyItemName,
  EmptyShopName,
  InvalidItemValue,
  EmptyShop,
  InvalidMarkup,
  InvalidBuyback,
  SpreadInverted,
  InvalidRefresh,
  InvalidShopLimits,
  UnknownItem,
  DuplicateStockEntry,
  InvalidStock,
  InvalidPrice,
  InvalidPurchaseLimit,
  PurchaseLimitExceedsStock,
  StockOverCap,
  CapacityExceeded,
};

inline const char* diagnostic_kind_name158(
    DiagnosticKind158 kind) {
  switch (kind) {
    case DiagnosticKind158::DuplicateItemId:
      return "DuplicateItemId";
    case DiagnosticKind158::DuplicateShopId:
      return "DuplicateShopId";
    case DiagnosticKind158::EmptyItemName:
      return "EmptyItemName";
    case DiagnosticKind158::EmptyShopName:
      return "EmptyShopName";
    case DiagnosticKind158::InvalidItemValue:
      return "InvalidItemValue";
    case DiagnosticKind158::EmptyShop:
      return "EmptyShop";
    case DiagnosticKind158::InvalidMarkup:
      return "InvalidMarkup";
    case DiagnosticKind158::InvalidBuyback:
      return "InvalidBuyback";
    case DiagnosticKind158::SpreadInverted:
      return "SpreadInverted";
    case DiagnosticKind158::InvalidRefresh:
      return "InvalidRefresh";
    case DiagnosticKind158::InvalidShopLimits:
      return "InvalidShopLimits";
    case DiagnosticKind158::UnknownItem:
      return "UnknownItem";
    case DiagnosticKind158::DuplicateStockEntry:
      return "DuplicateStockEntry";
    case DiagnosticKind158::InvalidStock:
      return "InvalidStock";
    case DiagnosticKind158::InvalidPrice:
      return "InvalidPrice";
    case DiagnosticKind158::InvalidPurchaseLimit:
      return "InvalidPurchaseLimit";
    case DiagnosticKind158::PurchaseLimitExceedsStock:
      return "PurchaseLimitExceedsStock";
    case DiagnosticKind158::StockOverCap:
      return "StockOverCap";
    case DiagnosticKind158::CapacityExceeded:
      return "CapacityExceeded";
  }
  return "UnknownDiagnostic";
}

namespace detail {
inline std::string err158(const char* name,
                          const std::string& ctx) {
  return std::string("Shop158") + name + ":" + ctx;
}
// Item / shop / reference id: [a-z][a-z0-9_]*
// within the length cap.
inline bool valid_id158(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength158)
    return false;
  if (id.front() < 'a' || id.front() > 'z') return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
  }
  return true;
}
inline bool blank158(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free158(const std::string& text) {
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (byte < 0x20 || byte == 0x7f) return false;
  }
  return true;
}
}  // namespace detail

// ---- Model -----------------------------------------
// Item definitions are the inventory155 rows,
// reused verbatim.
using ItemDef158 = inventory155::ItemDef155;
using Category158 = inventory155::Category155;
using Rarity158 = inventory155::Rarity155;

struct StockEntry158 {
  std::string item_id;
  // Authored stock units. Zero is sold out,
  // legitimate; negative is InvalidStock. An
  // unknown item id is UnknownItem.
  std::int64_t stock = 0;
  // Authored base unit price in the shop
  // currency, before the shop markup. Zero is a
  // free entry, legitimate; negative is
  // InvalidPrice.
  std::int64_t base_price = 0;
  // Authored per-buyer purchase limit. Zero is
  // unlimited, legitimate; negative is
  // InvalidPurchaseLimit; a positive limit above
  // positive stock is PurchaseLimitExceedsStock.
  std::int64_t purchase_limit = 0;
  bool operator==(const StockEntry158& o) const {
    return item_id == o.item_id && stock == o.stock &&
           base_price == o.base_price &&
           purchase_limit == o.purchase_limit;
  }
};

struct Shop158 {
  std::string id;
  std::string name;
  Currency158 currency = Currency158::Coins;
  // Buy price multiplier in permille over the
  // entry base price (1000 = 1.0x). Non-positive
  // is InvalidMarkup.
  std::int64_t markup_permille = 1200;
  // Sell price share of the buy price in permille
  // (1000 = full buy price, zero = buys nothing
  // back, legitimate). Negative is InvalidBuyback;
  // over 1000 the sell price sits above the buy
  // price: SpreadInverted.
  std::int64_t buyback_permille = 500;
  // Authored restock refresh interval in seconds.
  // Zero is never-refresh, legitimate; negative
  // is InvalidRefresh.
  std::int64_t refresh_interval_seconds = 3600;
  // Authored per-entry stock cap. Non-positive is
  // InvalidShopLimits; stock above it is
  // StockOverCap.
  std::int64_t stock_cap = 99;
  std::vector<StockEntry158> entries;
  bool operator==(const Shop158& o) const {
    return id == o.id && name == o.name &&
           currency == o.currency &&
           markup_permille == o.markup_permille &&
           buyback_permille == o.buyback_permille &&
           refresh_interval_seconds ==
               o.refresh_interval_seconds &&
           stock_cap == o.stock_cap && entries == o.entries;
  }
};

struct State158 {
  std::size_t capacity = 64;  // authored item rows
  std::size_t max_shops = 32;
  std::size_t max_entries_per_shop = 64;
  std::vector<ItemDef158> items;
  std::vector<Shop158> shops;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateItemId / DuplicateShopId diagnostic,
  // never silently used.
  const ItemDef158* find_item(const std::string& id) const {
    for (const ItemDef158& item : items)
      if (item.id == id) return &item;
    return nullptr;
  }
  const Shop158* find_shop(const std::string& id) const {
    for (const Shop158& shop : shops)
      if (shop.id == id) return &shop;
    return nullptr;
  }
  bool operator==(const State158& o) const {
    return capacity == o.capacity &&
           max_shops == o.max_shops &&
           max_entries_per_shop == o.max_entries_per_shop &&
           items == o.items && shops == o.shops &&
           authored_only == o.authored_only;
  }
};

inline State158 make_default_state158() {
  return State158();
}

inline ItemDef158 make_item158(
    const std::string& id, const std::string& name,
    Category158 category, Rarity158 rarity,
    std::uint32_t stack_limit,
    std::int64_t unit_weight_grams,
    std::int64_t value_coins,
    const std::string& description) {
  return inventory155::make_item155(
      id, name, category, rarity, stack_limit,
      unit_weight_grams, value_coins, description);
}

inline StockEntry158 make_entry158(
    const std::string& item_id, std::int64_t stock,
    std::int64_t base_price, std::int64_t purchase_limit) {
  StockEntry158 entry;
  entry.item_id = item_id;
  entry.stock = stock;
  entry.base_price = base_price;
  entry.purchase_limit = purchase_limit;
  return entry;
}

inline Shop158 make_shop158(
    const std::string& id, const std::string& name,
    Currency158 currency, std::int64_t markup_permille,
    std::int64_t buyback_permille,
    std::int64_t refresh_interval_seconds,
    std::int64_t stock_cap) {
  Shop158 shop;
  shop.id = id;
  shop.name = name;
  shop.currency = currency;
  shop.markup_permille = markup_permille;
  shop.buyback_permille = buyback_permille;
  shop.refresh_interval_seconds = refresh_interval_seconds;
  shop.stock_cap = stock_cap;
  return shop;
}

// ---- Price data layer ------------------------------
// Pure integer functions of the authored rows.
// Buy price rounds up so a positive base price
// never prices at zero under a positive markup;
// sell price rounds down so the spread never
// inverts through rounding. A non-positive base
// price or markup prices at zero here and is
// diagnosed / withheld by name, never guessed.
inline std::int64_t buy_price158(const Shop158& shop,
                                 const StockEntry158& entry) {
  if (entry.base_price <= 0 || shop.markup_permille <= 0)
    return 0;
  return (entry.base_price * shop.markup_permille +
          kFullPermille158 - 1) /
         kFullPermille158;
}
inline std::int64_t sell_price158(
    const Shop158& shop, const StockEntry158& entry) {
  if (shop.buyback_permille <= 0) return 0;
  return buy_price158(shop, entry) *
         shop.buyback_permille / kFullPermille158;
}

// Structural validation only. Duplicate ids,
// unknown items, inverted spreads, over-cap stock
// and friends are diagnostics (below), not
// structural invalidity, so a diagnostic state
// still validates and round-trips.
inline std::string validate_state158(const State158& state) {
  if (!state.authored_only)
    return detail::err158("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxItems158)
    return detail::err158(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_shops < 1 || state.max_shops > kMaxShops158)
    return detail::err158(
        "MaxShopsInvalid",
        "max_shops=" + std::to_string(state.max_shops));
  if (state.max_entries_per_shop < 1 ||
      state.max_entries_per_shop > kMaxEntriesPerShop158)
    return detail::err158(
        "MaxEntriesInvalid",
        "max_entries_per_shop=" +
            std::to_string(state.max_entries_per_shop));
  if (state.items.size() > kMaxItems158)
    return detail::err158(
        "ItemCountOverCap",
        "count=" + std::to_string(state.items.size()));
  if (state.shops.size() > kMaxShops158)
    return detail::err158(
        "ShopCountOverCap",
        "count=" + std::to_string(state.shops.size()));
  for (const ItemDef158& item : state.items) {
    if (!detail::valid_id158(item.id))
      return detail::err158("ItemIdInvalid",
                            "id=" + item.id);
    if (item.name.size() > kMaxNameLength158 ||
        !detail::control_free158(item.name))
      return detail::err158("ItemNameInvalid",
                            "id=" + item.id);
    if (item.stack_limit > kMaxStackLimit158)
      return detail::err158("StackLimitInvalid",
                            "id=" + item.id);
    if (item.unit_weight_grams < -kMaxUnitWeightGrams158 ||
        item.unit_weight_grams > kMaxUnitWeightGrams158)
      return detail::err158("UnitWeightInvalid",
                            "id=" + item.id);
    if (item.value_coins < -kMaxValueCoins158 ||
        item.value_coins > kMaxValueCoins158)
      return detail::err158("ValueInvalid",
                            "id=" + item.id);
    if (item.description.size() >
            kMaxDescriptionLength158 ||
        !detail::control_free158(item.description))
      return detail::err158("DescriptionInvalid",
                            "id=" + item.id);
  }
  for (const Shop158& shop : state.shops) {
    if (!detail::valid_id158(shop.id))
      return detail::err158("ShopIdInvalid",
                            "id=" + shop.id);
    if (shop.name.size() > kMaxNameLength158 ||
        !detail::control_free158(shop.name))
      return detail::err158("ShopNameInvalid",
                            "id=" + shop.id);
    if (shop.markup_permille < -kMaxMarkupPermille158 ||
        shop.markup_permille > kMaxMarkupPermille158)
      return detail::err158("MarkupInvalid",
                            "id=" + shop.id);
    if (shop.buyback_permille < -kMaxBuybackPermille158 ||
        shop.buyback_permille > kMaxBuybackPermille158)
      return detail::err158("BuybackInvalid",
                            "id=" + shop.id);
    if (shop.refresh_interval_seconds <
            -kMaxRefreshSeconds158 ||
        shop.refresh_interval_seconds > kMaxRefreshSeconds158)
      return detail::err158("RefreshInvalid",
                            "id=" + shop.id);
    if (shop.stock_cap < -kMaxStockCap158 ||
        shop.stock_cap > kMaxStockCap158)
      return detail::err158("StockCapInvalid",
                            "id=" + shop.id);
    if (shop.entries.size() > kMaxEntriesPerShop158)
      return detail::err158(
          "EntryCountOverCap",
          "id=" + shop.id + ":count=" +
              std::to_string(shop.entries.size()));
    for (const StockEntry158& entry : shop.entries) {
      if (!detail::valid_id158(entry.item_id))
        return detail::err158(
            "EntryItemIdInvalid",
            "id=" + shop.id + ":item=" + entry.item_id);
      if (entry.stock < -kMaxStock158 ||
          entry.stock > kMaxStock158)
        return detail::err158(
            "StockInvalid",
            "id=" + shop.id + ":item=" + entry.item_id);
      if (entry.base_price < -kMaxBasePrice158 ||
          entry.base_price > kMaxBasePrice158)
        return detail::err158(
            "PriceInvalid",
            "id=" + shop.id + ":item=" + entry.item_id);
      if (entry.purchase_limit < -kMaxPurchaseLimit158 ||
          entry.purchase_limit > kMaxPurchaseLimit158)
        return detail::err158(
            "PurchaseLimitInvalid",
            "id=" + shop.id + ":item=" + entry.item_id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic158 {
  DiagnosticKind158 kind = DiagnosticKind158::InvalidStock;
  std::string subject;    // item/shop id
  std::string reference;  // defect field / id named
  std::size_t index = 0;       // row in its table
  std::size_t entry_index = 0; // stock entry row
  std::string detail;          // full named line
};

namespace detail {
inline Diagnostic158 make_diagnostic158(
    DiagnosticKind158 kind, const std::string& subject,
    const std::string& reference, std::size_t index,
    std::size_t entry_index, const std::string& extra) {
  Diagnostic158 diagnostic;
  diagnostic.kind = kind;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.entry_index = entry_index;
  diagnostic.detail =
      err158(diagnostic_kind_name158(kind),
             "subject=" + subject + ":field=" + reference +
                 ":" + extra);
  return diagnostic;
}

// Authored units in one shop: positive stock only
// (a negative stock is diagnosed and contributes
// nothing, never guessed).
inline std::int64_t shop_unit_count158(const Shop158& shop) {
  std::int64_t total = 0;
  for (const StockEntry158& entry : shop.entries)
    if (entry.stock > 0) total += entry.stock;
  return total;
}
// Known stock value at buy price: entries whose
// item is defined, with positive stock and a
// non-negative base price under a positive
// markup. Unknown or invalid entries contribute
// nothing and are diagnosed / withheld by name.
inline std::int64_t known_stock_value158(
    const State158& state, const Shop158& shop) {
  std::int64_t total = 0;
  std::set<std::string> seen;
  for (const StockEntry158& entry : shop.entries) {
    if (!seen.insert(entry.item_id).second) continue;
    if (state.find_item(entry.item_id) == nullptr ||
        entry.stock <= 0 || entry.base_price < 0 ||
        shop.markup_permille <= 0)
      continue;
    total += buy_price158(shop, entry) * entry.stock;
  }
  return total;
}
// Known buyback value: the same known entries at
// sell price (zero buyback values at zero).
inline std::int64_t known_buyback_value158(
    const State158& state, const Shop158& shop) {
  std::int64_t total = 0;
  std::set<std::string> seen;
  for (const StockEntry158& entry : shop.entries) {
    if (!seen.insert(entry.item_id).second) continue;
    if (state.find_item(entry.item_id) == nullptr ||
        entry.stock <= 0 || entry.base_price < 0 ||
        shop.markup_permille <= 0 ||
        shop.buyback_permille < 0)
      continue;
    total += sell_price158(shop, entry) * entry.stock;
  }
  return total;
}
}  // namespace detail

inline std::vector<Diagnostic158> diagnostics158(
    const State158& state) {
  std::vector<Diagnostic158> out;
  if (state.items.size() > state.capacity) {
    out.push_back(detail::make_diagnostic158(
        DiagnosticKind158::CapacityExceeded, "table",
        "capacity", state.items.size(), 0,
        "items=" + std::to_string(state.items.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  if (state.shops.size() > state.max_shops) {
    out.push_back(detail::make_diagnostic158(
        DiagnosticKind158::CapacityExceeded, "shops",
        "max_shops", state.shops.size(), 0,
        "shops=" + std::to_string(state.shops.size()) +
            ":max_shops=" + std::to_string(state.max_shops)));
  }
  std::set<std::string> seen_items;
  for (std::size_t i = 0; i < state.items.size(); ++i) {
    const ItemDef158& item = state.items[i];
    if (!seen_items.insert(item.id).second) {
      out.push_back(detail::make_diagnostic158(
          DiagnosticKind158::DuplicateItemId, item.id, "id",
          i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank158(item.name)) {
      out.push_back(detail::make_diagnostic158(
          DiagnosticKind158::EmptyItemName, item.id, "name",
          i, 0, "name=empty"));
    }
    if (item.value_coins < 0) {
      out.push_back(detail::make_diagnostic158(
          DiagnosticKind158::InvalidItemValue, item.id,
          "value_coins", i, 0,
          "value_coins=" + std::to_string(item.value_coins)));
    }
  }
  std::set<std::string> seen_shops;
  for (std::size_t i = 0; i < state.shops.size(); ++i) {
    const Shop158& shop = state.shops[i];
    if (!seen_shops.insert(shop.id).second) {
      out.push_back(detail::make_diagnostic158(
          DiagnosticKind158::DuplicateShopId, shop.id, "id",
          i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (shop.entries.size() > state.max_entries_per_shop) {
      out.push_back(detail::make_diagnostic158(
          DiagnosticKind158::CapacityExceeded, shop.id,
          "entries", i, shop.entries.size(),
          "entries=" + std::to_string(shop.entries.size()) +
              ":max_entries_per_shop=" +
              std::to_string(state.max_entries_per_shop)));
    }
    if (detail::blank158(shop.name)) {
      out.push_back(detail::make_diagnostic158(
          DiagnosticKind158::EmptyShopName, shop.id, "name",
          i, shop.entries.size(), "name=empty"));
    }
    if (shop.entries.empty()) {
      out.push_back(detail::make_diagnostic158(
          DiagnosticKind158::EmptyShop, shop.id, "entries",
          i, 0, "entries=0"));
    }
    if (shop.markup_permille <= 0) {
      out.push_back(detail::make_diagnostic158(
          DiagnosticKind158::InvalidMarkup, shop.id,
          "markup_permille", i, shop.entries.size(),
          "markup_permille=" +
              std::to_string(shop.markup_permille)));
    }
    if (shop.buyback_permille < 0) {
      out.push_back(detail::make_diagnostic158(
          DiagnosticKind158::InvalidBuyback, shop.id,
          "buyback_permille", i, shop.entries.size(),
          "buyback_permille=" +
              std::to_string(shop.buyback_permille)));
    }
    if (shop.buyback_permille > kFullPermille158) {
      out.push_back(detail::make_diagnostic158(
          DiagnosticKind158::SpreadInverted, shop.id,
          "buyback_permille", i, shop.entries.size(),
          "buyback_permille=" +
              std::to_string(shop.buyback_permille) +
              ":full_permille=1000:sell_above_buy"));
    }
    if (shop.refresh_interval_seconds < 0) {
      out.push_back(detail::make_diagnostic158(
          DiagnosticKind158::InvalidRefresh, shop.id,
          "refresh_interval_seconds", i, shop.entries.size(),
          "refresh_interval_seconds=" +
              std::to_string(shop.refresh_interval_seconds)));
    }
    if (shop.stock_cap <= 0) {
      out.push_back(detail::make_diagnostic158(
          DiagnosticKind158::InvalidShopLimits, shop.id,
          "stock_cap", i, shop.entries.size(),
          "stock_cap=" + std::to_string(shop.stock_cap)));
    }
    std::set<std::string> seen_entries;
    for (std::size_t e = 0; e < shop.entries.size(); ++e) {
      const StockEntry158& entry = shop.entries[e];
      if (!seen_entries.insert(entry.item_id).second) {
        out.push_back(detail::make_diagnostic158(
            DiagnosticKind158::DuplicateStockEntry, shop.id,
            "entry:" + entry.item_id, i, e,
            "entry=" + std::to_string(e) +
                ":stock=" + std::to_string(entry.stock)));
        continue;  // duplicate entries not re-diagnosed
      }
      if (state.find_item(entry.item_id) == nullptr) {
        out.push_back(detail::make_diagnostic158(
            DiagnosticKind158::UnknownItem, shop.id,
            "item:" + entry.item_id, i, e,
            "entry=" + std::to_string(e) +
                ":item=unknown:stock=" +
                std::to_string(entry.stock)));
      }
      if (entry.stock < 0) {
        out.push_back(detail::make_diagnostic158(
            DiagnosticKind158::InvalidStock, shop.id,
            "stock:" + entry.item_id, i, e,
            "entry=" + std::to_string(e) +
                ":stock=" + std::to_string(entry.stock)));
      }
      if (entry.base_price < 0) {
        out.push_back(detail::make_diagnostic158(
            DiagnosticKind158::InvalidPrice, shop.id,
            "base_price:" + entry.item_id, i, e,
            "entry=" + std::to_string(e) +
                ":base_price=" +
                std::to_string(entry.base_price)));
      }
      if (entry.purchase_limit < 0) {
        out.push_back(detail::make_diagnostic158(
            DiagnosticKind158::InvalidPurchaseLimit,
            shop.id, "purchase_limit:" + entry.item_id, i, e,
            "entry=" + std::to_string(e) +
                ":purchase_limit=" +
                std::to_string(entry.purchase_limit)));
      }
      if (entry.purchase_limit > 0 && entry.stock > 0 &&
          entry.purchase_limit > entry.stock) {
        out.push_back(detail::make_diagnostic158(
            DiagnosticKind158::PurchaseLimitExceedsStock,
            shop.id, "purchase_limit:" + entry.item_id, i, e,
            "entry=" + std::to_string(e) +
                ":purchase_limit=" +
                std::to_string(entry.purchase_limit) +
                ":stock=" + std::to_string(entry.stock) +
                ":over_by=" +
                std::to_string(entry.purchase_limit -
                               entry.stock)));
      }
      if (shop.stock_cap > 0 && entry.stock > shop.stock_cap) {
        out.push_back(detail::make_diagnostic158(
            DiagnosticKind158::StockOverCap, shop.id,
            "stock:" + entry.item_id, i, e,
            "entry=" + std::to_string(e) +
                ":stock=" + std::to_string(entry.stock) +
                ":stock_cap=" + std::to_string(shop.stock_cap) +
                ":over_by=" +
                std::to_string(entry.stock - shop.stock_cap)));
      }
    }
  }
  return out;
}

inline std::size_t diagnostic_count158(
    const State158& state) {
  return diagnostics158(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A shop total
// is withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, empty shop,
// invalid markup / buyback, spread inverted,
// invalid shop limits, unknown or duplicate
// entry, invalid stock / price / purchase limit,
// purchase limit over stock, stock over cap, or
// a referenced item definition that is duplicated
// or negatively valued); it is never guessed.
// Empty names and a negative refresh do not
// withhold a total.
struct ShopEvaluation158 {
  std::string shop_id;
  bool known = false;
  bool withheld = true;
  std::size_t entry_count = 0;
  std::int64_t total_units = 0;
  std::int64_t stock_value = 0;    // known, buy price
  std::int64_t buyback_value = 0;  // known, sell price
  std::string currency;
  std::int64_t markup_permille = 0;
  std::int64_t buyback_permille = 0;
  std::int64_t refresh_interval_seconds = 0;
  std::int64_t stock_cap = 0;
  std::string status;  // ok / named withheld reason
};

inline ShopEvaluation158 evaluate_shop158(
    const State158& state, const std::string& shop_id) {
  ShopEvaluation158 evaluation;
  evaluation.shop_id = shop_id;
  const Shop158* shop = state.find_shop(shop_id);
  if (shop == nullptr) {
    evaluation.status = detail::err158(
        "EvaluationWithheld",
        "shop=" + shop_id + ":reason=UnknownShop");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.entry_count = shop->entries.size();
  evaluation.total_units = detail::shop_unit_count158(*shop);
  evaluation.stock_value =
      detail::known_stock_value158(state, *shop);
  evaluation.buyback_value =
      detail::known_buyback_value158(state, *shop);
  evaluation.currency = currency_name158(shop->currency);
  evaluation.markup_permille = shop->markup_permille;
  evaluation.buyback_permille = shop->buyback_permille;
  evaluation.refresh_interval_seconds =
      shop->refresh_interval_seconds;
  evaluation.stock_cap = shop->stock_cap;
  std::string withheld_reason;
  std::size_t shop_rows = 0;
  for (const Shop158& row : state.shops)
    if (row.id == shop_id) ++shop_rows;
  if (shop_rows > 1) withheld_reason = "DuplicateShopId";
  if (withheld_reason.empty()) {
    for (const Diagnostic158& diagnostic :
         diagnostics158(state)) {
      if (diagnostic.subject == shop_id) {
        switch (diagnostic.kind) {
          case DiagnosticKind158::EmptyShop:
          case DiagnosticKind158::InvalidMarkup:
          case DiagnosticKind158::InvalidBuyback:
          case DiagnosticKind158::SpreadInverted:
          case DiagnosticKind158::InvalidShopLimits:
          case DiagnosticKind158::UnknownItem:
          case DiagnosticKind158::DuplicateStockEntry:
          case DiagnosticKind158::InvalidStock:
          case DiagnosticKind158::InvalidPrice:
          case DiagnosticKind158::InvalidPurchaseLimit:
          case DiagnosticKind158::PurchaseLimitExceedsStock:
          case DiagnosticKind158::StockOverCap:
          case DiagnosticKind158::CapacityExceeded:
            withheld_reason =
                diagnostic_kind_name158(diagnostic.kind);
            break;
          default:
            break;
        }
      } else {
        // A referenced item definition that is
        // duplicated or negatively valued withholds
        // every shop stocking it.
        bool referenced = false;
        for (const StockEntry158& entry : shop->entries)
          if (entry.item_id == diagnostic.subject)
            referenced = true;
        if (!referenced) continue;
        switch (diagnostic.kind) {
          case DiagnosticKind158::DuplicateItemId:
          case DiagnosticKind158::InvalidItemValue:
            withheld_reason =
                diagnostic_kind_name158(diagnostic.kind);
            break;
          default:
            break;
        }
      }
      if (!withheld_reason.empty()) break;
    }
  }
  if (!withheld_reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err158(
        "EvaluationWithheld",
        "shop=" + shop_id + ":reason=" + withheld_reason);
    return evaluation;
  }
  evaluation.withheld = false;
  evaluation.status = "ok";
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct ItemRow158 {
  std::string item_id;
  std::string name;
  std::string category;
  std::string rarity;
  std::int64_t value_coins = 0;
  std::uint64_t stocked_shops = 0;  // distinct shop rows
  std::int64_t stocked_units = 0;   // positive stock
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<ItemRow158> item_rows158(
    const State158& state) {
  const std::vector<Diagnostic158> diagnostics =
      diagnostics158(state);
  std::vector<ItemRow158> rows;
  std::set<std::string> seen_shops;
  std::map<std::string, std::uint64_t> stocked;
  std::map<std::string, std::int64_t> units;
  for (const Shop158& shop : state.shops) {
    if (!seen_shops.insert(shop.id).second) continue;
    std::set<std::string> seen_entries;
    for (const StockEntry158& entry : shop.entries) {
      if (!seen_entries.insert(entry.item_id).second)
        continue;
      ++stocked[entry.item_id];
      if (entry.stock > 0) units[entry.item_id] += entry.stock;
    }
  }
  std::set<std::string> seen_items;
  for (std::size_t i = 0; i < state.items.size(); ++i) {
    const ItemDef158& item = state.items[i];
    ItemRow158 row;
    row.item_id = item.id;
    row.name = item.name;
    row.category = inventory155::category_name155(item.category);
    row.rarity = inventory155::rarity_name155(item.rarity);
    row.value_coins = item.value_coins;
    const auto found = stocked.find(item.id);
    row.stocked_shops =
        found == stocked.end() ? 0 : found->second;
    const auto counted = units.find(item.id);
    row.stocked_units =
        counted == units.end() ? 0 : counted->second;
    row.status = "ok";
    for (const Diagnostic158& diagnostic : diagnostics) {
      if (diagnostic.subject == item.id &&
          diagnostic.index == i &&
          (diagnostic.kind ==
               DiagnosticKind158::DuplicateItemId ||
           diagnostic.kind ==
               DiagnosticKind158::EmptyItemName ||
           diagnostic.kind ==
               DiagnosticKind158::InvalidItemValue)) {
        row.status =
            diagnostic_kind_name158(diagnostic.kind);
        break;
      }
    }
    if (!seen_items.insert(item.id).second &&
        row.status == "ok")
      row.status = "DuplicateItemId";
    rows.push_back(row);
  }
  return rows;
}

struct EntryRow158 {
  std::string shop_id;
  std::size_t entry_index = 0;
  std::string item_id;
  std::string item_name;  // empty when unknown
  std::int64_t stock = 0;
  std::int64_t base_price = 0;
  std::int64_t buy_price = 0;
  std::int64_t sell_price = 0;
  std::int64_t purchase_limit = 0;
  std::string currency;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<EntryRow158> entry_rows158(
    const State158& state) {
  const std::vector<Diagnostic158> diagnostics =
      diagnostics158(state);
  std::vector<EntryRow158> rows;
  std::set<std::string> seen_shops;
  for (std::size_t i = 0; i < state.shops.size(); ++i) {
    const Shop158& shop = state.shops[i];
    const bool duplicate_shop =
        !seen_shops.insert(shop.id).second;
    for (std::size_t e = 0; e < shop.entries.size(); ++e) {
      const StockEntry158& entry = shop.entries[e];
      const ItemDef158* item = state.find_item(entry.item_id);
      EntryRow158 row;
      row.shop_id = shop.id;
      row.entry_index = e;
      row.item_id = entry.item_id;
      if (item != nullptr) row.item_name = item->name;
      row.stock = entry.stock;
      row.base_price = entry.base_price;
      row.buy_price = buy_price158(shop, entry);
      row.sell_price = sell_price158(shop, entry);
      row.purchase_limit = entry.purchase_limit;
      row.currency = currency_name158(shop.currency);
      row.status = "ok";
      for (const Diagnostic158& diagnostic : diagnostics) {
        if (diagnostic.index != i ||
            diagnostic.subject != shop.id ||
            diagnostic.entry_index != e)
          continue;
        if (diagnostic.kind ==
                DiagnosticKind158::UnknownItem ||
            diagnostic.kind ==
                DiagnosticKind158::DuplicateStockEntry ||
            diagnostic.kind ==
                DiagnosticKind158::InvalidStock ||
            diagnostic.kind ==
                DiagnosticKind158::InvalidPrice ||
            diagnostic.kind ==
                DiagnosticKind158::InvalidPurchaseLimit ||
            diagnostic.kind ==
                DiagnosticKind158::PurchaseLimitExceedsStock ||
            diagnostic.kind ==
                DiagnosticKind158::StockOverCap) {
          row.status =
              diagnostic_kind_name158(diagnostic.kind);
          break;
        }
      }
      if (duplicate_shop && row.status == "ok")
        row.status = "DuplicateShopId";
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary158 {
  std::size_t item_count = 0;
  std::size_t distinct_item_count = 0;
  std::size_t shop_count = 0;
  std::size_t distinct_shop_count = 0;
  std::size_t entry_count = 0;  // distinct shops
  std::int64_t total_units = 0;
  std::int64_t total_stock_value = 0;    // known, buy
  std::int64_t total_buyback_value = 0;  // known, sell
  std::size_t withheld_shop_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t definition_count = 0;
  std::size_t pricing_count = 0;
  std::size_t reference_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary158 summary158(const State158& state) {
  Summary158 summary;
  summary.item_count = state.items.size();
  summary.shop_count = state.shops.size();
  std::set<std::string> seen_items;
  for (const ItemDef158& item : state.items)
    if (seen_items.insert(item.id).second)
      ++summary.distinct_item_count;
  std::set<std::string> seen_shops;
  for (const Shop158& shop : state.shops) {
    if (!seen_shops.insert(shop.id).second) continue;
    ++summary.distinct_shop_count;
    summary.entry_count += shop.entries.size();
    summary.total_units += detail::shop_unit_count158(shop);
    summary.total_stock_value +=
        detail::known_stock_value158(state, shop);
    summary.total_buyback_value +=
        detail::known_buyback_value158(state, shop);
    if (evaluate_shop158(state, shop.id).withheld)
      ++summary.withheld_shop_count;
  }
  const std::vector<Diagnostic158> diagnostics =
      diagnostics158(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic158& diagnostic : diagnostics) {
    switch (diagnostic.kind) {
      case DiagnosticKind158::EmptyItemName:
      case DiagnosticKind158::EmptyShopName:
      case DiagnosticKind158::InvalidItemValue:
      case DiagnosticKind158::InvalidMarkup:
      case DiagnosticKind158::InvalidBuyback:
      case DiagnosticKind158::InvalidRefresh:
      case DiagnosticKind158::InvalidShopLimits:
        ++summary.definition_count;
        break;
      case DiagnosticKind158::SpreadInverted:
      case DiagnosticKind158::InvalidPrice:
        ++summary.pricing_count;
        break;
      case DiagnosticKind158::EmptyShop:
      case DiagnosticKind158::UnknownItem:
      case DiagnosticKind158::DuplicateStockEntry:
      case DiagnosticKind158::InvalidStock:
      case DiagnosticKind158::InvalidPurchaseLimit:
      case DiagnosticKind158::PurchaseLimitExceedsStock:
        ++summary.reference_count;
        break;
      case DiagnosticKind158::StockOverCap:
      case DiagnosticKind158::CapacityExceeded:
        ++summary.capacity_count;
        break;
      default:
        break;
    }
  }
  summary.status =
      diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Four item definitions, three shop rows / two
// distinct, exactly five diagnostics:
// harbor_general stocks 150 potions over its
// authored stock cap 99; night_market buys back
// at 1200 permille (spread inverted), stocks an
// unknown mystery_gem and prices its herbs at
// -5; a duplicate harbor_general row stands
// last. Both distinct shop totals are withheld
// by name while the diagnostics stand. Healing
// raises the authored stock cap to 150, authors
// placeholder buyback 500 permille, removes the
// unknown entry, authors the herb price from its
// item value 12 and drops the duplicate: summary
// ok, two shops, five entries, 205 units, total
// stock value 11520, total buyback value 5740
// (harbor_general 193 units, 10680 / 5320 coins;
// night_market 12 units, 840 / 420 gems).
inline State158 make_demo_state158() {
  State158 state;
  state.capacity = 64;
  state.max_shops = 32;
  state.max_entries_per_shop = 64;
  state.items.push_back(make_item158(
      "potion", "Potion", Category158::Consumable,
      Rarity158::Common, 20, 300, 50,
      "Restores health when used."));
  state.items.push_back(make_item158(
      "herb", "Herb", Category158::Material,
      Rarity158::Common, 50, 40, 12,
      "A bitter field herb."));
  state.items.push_back(make_item158(
      "sword", "Sword", Category158::Equipment,
      Rarity158::Uncommon, 1, 2400, 300,
      "A plain steel sword."));
  state.items.push_back(make_item158(
      "shield", "Shield", Category158::Equipment,
      Rarity158::Uncommon, 1, 4200, 220,
      "An oak shield with an iron rim."));

  Shop158 harbor = make_shop158(
      "harbor_general", "Harbor general",
      Currency158::Coins, 1200, 500, 3600, 99);
  harbor.entries.push_back(
      make_entry158("potion", 150, 50, 5));
  harbor.entries.push_back(
      make_entry158("sword", 3, 300, 1));
  harbor.entries.push_back(
      make_entry158("herb", 40, 12, 0));

  Shop158 night = make_shop158(
      "night_market", "Night market", Currency158::Gems,
      1500, 1200, 0, 50);
  night.entries.push_back(
      make_entry158("mystery_gem", 2, 999, 1));
  night.entries.push_back(make_entry158("herb", 10, -5, 0));
  night.entries.push_back(
      make_entry158("shield", 2, 220, 1));

  state.shops.push_back(harbor);
  state.shops.push_back(night);
  state.shops.push_back(harbor);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte158(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text158(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (safe_byte158(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text158(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte158(static_cast<unsigned char>(c)))
        return false;
      decoded += c;
      ++i;
      continue;
    }
    if (i + 2 >= encoded.size()) return false;
    const auto hex_value = [](char h) -> int {
      if (h >= '0' && h <= '9') return h - '0';
      if (h >= 'A' && h <= 'F') return h - 'A' + 10;
      return -1;  // lowercase escape: non-canonical
    };
    const int hi = hex_value(encoded[i + 1]);
    const int lo = hex_value(encoded[i + 2]);
    if (hi < 0 || lo < 0) return false;
    const unsigned char byte =
        static_cast<unsigned char>(hi * 16 + lo);
    if (safe_byte158(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines158(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t nl = text.find('\n', begin);
    if (nl == std::string::npos) {
      lines.push_back(text.substr(begin));
      break;
    }
    lines.push_back(text.substr(begin, nl - begin));
    begin = nl + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields158(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin <= line.size()) {
    const std::size_t space = line.find(' ', begin);
    if (space == std::string::npos) {
      fields.push_back(line.substr(begin));
      break;
    }
    fields.push_back(line.substr(begin, space - begin));
    begin = space + 1;
  }
  return fields;
}
inline bool field_value158(
    const std::vector<std::string>& fields, std::size_t at,
    const char* key, std::string* value) {
  if (at >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[at].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[at].substr(prefix.size());
  return true;
}
// Canonical unsigned decimal: no sign, no leading
// zeros, bounded digits.
inline bool parse_u64_158(const std::string& text,
                          std::uint64_t* out) {
  if (text.empty() || text.size() > 19) return false;
  std::uint64_t value = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    value = value * 10 + static_cast<std::uint64_t>(c - '0');
  }
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_i64_158(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_158(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag158(const std::string& text,
                          bool* out) {
  if (text == "0") {
    *out = false;
    return true;
  }
  if (text == "1") {
    *out = true;
    return true;
  }
  return false;
}
inline std::string malformed158(const std::string& where) {
  return err158("Malformed", where);
}
inline bool currency_from158(const std::string& name,
                             Currency158* out) {
  if (name == "coins") {
    *out = Currency158::Coins;
    return true;
  }
  if (name == "gems") {
    *out = Currency158::Gems;
    return true;
  }
  if (name == "tokens") {
    *out = Currency158::Tokens;
    return true;
  }
  if (name == "reputation") {
    *out = Currency158::Reputation;
    return true;
  }
  return false;
}
inline bool category_from158(const std::string& name,
                             Category158* out) {
  if (name == "consumable") {
    *out = Category158::Consumable;
    return true;
  }
  if (name == "equipment") {
    *out = Category158::Equipment;
    return true;
  }
  if (name == "material") {
    *out = Category158::Material;
    return true;
  }
  if (name == "quest") {
    *out = Category158::Quest;
    return true;
  }
  if (name == "misc") {
    *out = Category158::Misc;
    return true;
  }
  return false;
}
inline bool rarity_from158(const std::string& name,
                           Rarity158* out) {
  if (name == "common") {
    *out = Rarity158::Common;
    return true;
  }
  if (name == "uncommon") {
    *out = Rarity158::Uncommon;
    return true;
  }
  if (name == "rare") {
    *out = Rarity158::Rare;
    return true;
  }
  if (name == "epic") {
    *out = Rarity158::Epic;
    return true;
  }
  if (name == "legendary") {
    *out = Rarity158::Legendary;
    return true;
  }
  return false;
}
}  // namespace detail

inline std::string serialize158(const State158& state) {
  std::string out = "weftforge-shop158 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_shops=" + std::to_string(state.max_shops);
  out += " max_entries_per_shop=" +
         std::to_string(state.max_entries_per_shop);
  out += "\n";
  out += "items count=" + std::to_string(state.items.size()) +
         "\n";
  for (const ItemDef158& item : state.items) {
    out += "item id=" + item.id;
    out += " name=" + detail::encode_text158(item.name);
    out += " category=";
    out += inventory155::category_name155(item.category);
    out += " rarity=";
    out += inventory155::rarity_name155(item.rarity);
    out += " stack_limit=" + std::to_string(item.stack_limit);
    out += " unit_weight_grams=" +
           std::to_string(item.unit_weight_grams);
    out += " value_coins=" + std::to_string(item.value_coins);
    out += " description=" +
           detail::encode_text158(item.description);
    out += "\n";
  }
  out += "shops count=" + std::to_string(state.shops.size()) +
         "\n";
  for (const Shop158& shop : state.shops) {
    out += "shop id=" + shop.id;
    out += " name=" + detail::encode_text158(shop.name);
    out += " currency=";
    out += currency_name158(shop.currency);
    out += " markup_permille=" +
           std::to_string(shop.markup_permille);
    out += " buyback_permille=" +
           std::to_string(shop.buyback_permille);
    out += " refresh_interval_seconds=" +
           std::to_string(shop.refresh_interval_seconds);
    out += " stock_cap=" + std::to_string(shop.stock_cap);
    out += " entries=" + std::to_string(shop.entries.size());
    out += "\n";
    for (const StockEntry158& entry : shop.entries) {
      out += "entry item=" + entry.item_id;
      out += " stock=" + std::to_string(entry.stock);
      out += " base_price=" + std::to_string(entry.base_price);
      out += " purchase_limit=" +
             std::to_string(entry.purchase_limit);
      out += "\n";
    }
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, unknown items, inverted
// spreads, over-cap stock) round-trip as
// diagnostics.
inline std::string deserialize158(const std::string& text,
                                  State158* target) {
  if (target == nullptr)
    return detail::err158("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines158(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-shop158 1")
    return detail::malformed158("header");
  State158 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields158(next());
    std::string authored;
    std::string capacity;
    std::string max_shops;
    std::string max_entries;
    if (fields.size() != 5 || fields[0] != "settings" ||
        !detail::field_value158(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value158(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value158(fields, 3, "max_shops",
                                &max_shops) ||
        !detail::field_value158(fields, 4,
                                "max_entries_per_shop",
                                &max_entries))
      return detail::malformed158("settings");
    bool authored_only = false;
    if (!detail::parse_flag158(authored, &authored_only))
      return detail::malformed158("settings_authored_only");
    if (!authored_only)
      return detail::err158("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_158(capacity, &parsed) ||
        parsed > kMaxItems158)
      return detail::malformed158("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_158(max_shops, &parsed) ||
        parsed > kMaxShops158)
      return detail::malformed158("settings_max_shops");
    candidate.max_shops = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_158(max_entries, &parsed) ||
        parsed > kMaxEntriesPerShop158)
      return detail::malformed158("settings_max_entries");
    candidate.max_entries_per_shop =
        static_cast<std::size_t>(parsed);
  }
  const auto count_line = [&next](const char* prefix,
                                  std::size_t cap,
                                  const char* where,
                                  std::size_t* count)
      -> std::string {
    const std::string line = next();
    const std::string head = prefix;
    if (line.compare(0, head.size(), head) != 0)
      return detail::malformed158(
          std::string(where) + "_count_line");
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_158(line.substr(head.size()),
                               &parsed))
      return detail::malformed158(
          std::string(where) + "_count_number");
    if (parsed > cap)
      return detail::malformed158(
          std::string(where) + "_count_range");
    *count = static_cast<std::size_t>(parsed);
    return "";
  };
  std::size_t item_count = 0;
  {
    const std::string error = count_line(
        "items count=", kMaxItems158, "items", &item_count);
    if (!error.empty()) return error;
  }
  for (std::size_t i = 0; i < item_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields158(next());
    if (fields.size() != 9 || fields[0] != "item")
      return detail::malformed158("item_shape");
    ItemDef158 item;
    std::string value;
    if (!detail::field_value158(fields, 1, "id", &item.id))
      return detail::malformed158("item_id_field");
    if (!detail::field_value158(fields, 2, "name", &value) ||
        !detail::decode_text158(value, &item.name))
      return detail::malformed158("item_name_escape");
    if (!detail::field_value158(fields, 3, "category",
                                &value) ||
        !detail::category_from158(value, &item.category))
      return detail::malformed158("item_category");
    if (!detail::field_value158(fields, 4, "rarity",
                                &value) ||
        !detail::rarity_from158(value, &item.rarity))
      return detail::malformed158("item_rarity");
    std::uint64_t parsed = 0;
    if (!detail::field_value158(fields, 5, "stack_limit",
                                &value) ||
        !detail::parse_u64_158(value, &parsed) ||
        parsed > kMaxStackLimit158)
      return detail::malformed158("item_stack_limit");
    item.stack_limit = static_cast<std::uint32_t>(parsed);
    if (!detail::field_value158(fields, 6,
                                "unit_weight_grams",
                                &value) ||
        !detail::parse_i64_158(value,
                               &item.unit_weight_grams))
      return detail::malformed158("item_unit_weight_grams");
    if (!detail::field_value158(fields, 7, "value_coins",
                                &value) ||
        !detail::parse_i64_158(value, &item.value_coins))
      return detail::malformed158("item_value_coins");
    if (!detail::field_value158(fields, 8, "description",
                                &value) ||
        !detail::decode_text158(value, &item.description))
      return detail::malformed158("item_description_escape");
    candidate.items.push_back(item);
  }
  std::size_t shop_count = 0;
  {
    const std::string error = count_line(
        "shops count=", kMaxShops158, "shops", &shop_count);
    if (!error.empty()) return error;
  }
  for (std::size_t i = 0; i < shop_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields158(next());
    if (fields.size() != 9 || fields[0] != "shop")
      return detail::malformed158("shop_shape");
    Shop158 shop;
    std::string value;
    if (!detail::field_value158(fields, 1, "id", &shop.id))
      return detail::malformed158("shop_id_field");
    if (!detail::field_value158(fields, 2, "name", &value) ||
        !detail::decode_text158(value, &shop.name))
      return detail::malformed158("shop_name_escape");
    if (!detail::field_value158(fields, 3, "currency",
                                &value) ||
        !detail::currency_from158(value, &shop.currency))
      return detail::malformed158("shop_currency");
    if (!detail::field_value158(fields, 4, "markup_permille",
                                &value) ||
        !detail::parse_i64_158(value, &shop.markup_permille))
      return detail::malformed158("shop_markup_permille");
    if (!detail::field_value158(fields, 5,
                                "buyback_permille", &value) ||
        !detail::parse_i64_158(value, &shop.buyback_permille))
      return detail::malformed158("shop_buyback_permille");
    if (!detail::field_value158(
            fields, 6, "refresh_interval_seconds", &value) ||
        !detail::parse_i64_158(
            value, &shop.refresh_interval_seconds))
      return detail::malformed158(
          "shop_refresh_interval_seconds");
    if (!detail::field_value158(fields, 7, "stock_cap",
                                &value) ||
        !detail::parse_i64_158(value, &shop.stock_cap))
      return detail::malformed158("shop_stock_cap");
    std::uint64_t entry_count = 0;
    if (!detail::field_value158(fields, 8, "entries",
                                &value) ||
        !detail::parse_u64_158(value, &entry_count) ||
        entry_count > kMaxEntriesPerShop158)
      return detail::malformed158("shop_entries_count");
    for (std::uint64_t e = 0; e < entry_count; ++e) {
      const std::vector<std::string> entry_fields =
          detail::split_fields158(next());
      if (entry_fields.size() != 5 ||
          entry_fields[0] != "entry")
        return detail::malformed158("entry_shape");
      StockEntry158 entry;
      if (!detail::field_value158(entry_fields, 1, "item",
                                  &entry.item_id))
        return detail::malformed158("entry_item_field");
      if (!detail::field_value158(entry_fields, 2, "stock",
                                  &value) ||
          !detail::parse_i64_158(value, &entry.stock))
        return detail::malformed158("entry_stock");
      if (!detail::field_value158(entry_fields, 3,
                                  "base_price", &value) ||
          !detail::parse_i64_158(value, &entry.base_price))
        return detail::malformed158("entry_base_price");
      if (!detail::field_value158(entry_fields, 4,
                                  "purchase_limit", &value) ||
          !detail::parse_i64_158(value,
                                 &entry.purchase_limit))
        return detail::malformed158("entry_purchase_limit");
      shop.entries.push_back(entry);
    }
    candidate.shops.push_back(shop);
  }
  if (next() != "end")
    return detail::malformed158("missing_end");
  if (at != lines.size())
    return detail::malformed158("trailing");
  const std::string error = validate_state158(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity158(
    const Diagnostic158& diagnostic) {
  return std::string(
             diagnostic_kind_name158(diagnostic.kind)) +
         "|" + diagnostic.subject + "|" +
         diagnostic.reference;
}
inline std::string commit158(State158* state,
                             State158 candidate) {
  const std::string error = validate_state158(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic158& diagnostic :
       diagnostics158(*state))
    ++before[diagnostic_identity158(diagnostic)];
  for (const Diagnostic158& diagnostic :
       diagnostics158(candidate)) {
    const std::string identity =
        diagnostic_identity158(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err158("EditCreatesDiagnostic",
                    diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline ItemDef158* mutable_item158(State158* state,
                                   const std::string& id) {
  for (ItemDef158& item : state->items)
    if (item.id == id) return &item;
  return nullptr;
}
inline Shop158* mutable_shop158(State158* state,
                                const std::string& id) {
  for (Shop158& shop : state->shops)
    if (shop.id == id) return &shop;
  return nullptr;
}
inline std::string item_unknown158(const std::string& id) {
  return err158("ItemUnknown", "item=" + id);
}
inline std::string shop_unknown158(const std::string& id) {
  return err158("ShopUnknown", "shop=" + id);
}
inline std::string entry_unknown158(
    const std::string& shop_id, std::size_t entry) {
  return err158("EntryUnknown",
                "shop=" + shop_id + ":entry=" +
                    std::to_string(entry));
}
// First authored item id, or a disclosed
// placeholder definition authored on the spot
// (authored limits raised to fit, also disclosed
// through the returned note).
inline std::string ensure_item158(State158* candidate,
                                  std::string* note) {
  if (!candidate->items.empty())
    return candidate->items.front().id;
  std::string id = "placeholder_item";
  candidate->items.push_back(make_item158(
      id, "Placeholder item", Category158::Misc,
      Rarity158::Common, 1, 0, 0,
      "Placeholder item authored by a heal."));
  if (candidate->items.size() > candidate->capacity)
    candidate->capacity = candidate->items.size();
  *note += " (authored placeholder item " + id +
           " value 0, disclosed placeholder)";
  return id;
}
}  // namespace detail

inline std::string add_item158(State158* state,
                               const ItemDef158& item) {
  if (state == nullptr)
    return detail::err158("NullTarget", "add_item");
  State158 candidate = *state;
  candidate.items.push_back(item);
  return detail::commit158(state, std::move(candidate));
}

inline std::string remove_item158(State158* state,
                                  const std::string& id) {
  if (state == nullptr)
    return detail::err158("NullTarget", "remove_item");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown158(id);
  State158 candidate = *state;
  candidate.items.erase(
      std::remove_if(candidate.items.begin(),
                     candidate.items.end(),
                     [&id](const ItemDef158& item) {
                       return item.id == id;
                     }),
      candidate.items.end());
  return detail::commit158(state, std::move(candidate));
}

inline std::string rename_item_id158(
    State158* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err158("NullTarget", "rename_item_id");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown158(id);
  State158 candidate = *state;
  for (ItemDef158& item : candidate.items)
    if (item.id == id) item.id = new_id;
  for (Shop158& shop : candidate.shops)
    for (StockEntry158& entry : shop.entries)
      if (entry.item_id == id) entry.item_id = new_id;
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_item_name158(State158* state,
                                    const std::string& id,
                                    const std::string& name) {
  if (state == nullptr)
    return detail::err158("NullTarget", "set_item_name");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown158(id);
  State158 candidate = *state;
  detail::mutable_item158(&candidate, id)->name = name;
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_item_category158(
    State158* state, const std::string& id,
    Category158 category) {
  if (state == nullptr)
    return detail::err158("NullTarget", "set_item_category");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown158(id);
  State158 candidate = *state;
  detail::mutable_item158(&candidate, id)->category =
      category;
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_item_rarity158(State158* state,
                                      const std::string& id,
                                      Rarity158 rarity) {
  if (state == nullptr)
    return detail::err158("NullTarget", "set_item_rarity");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown158(id);
  State158 candidate = *state;
  detail::mutable_item158(&candidate, id)->rarity = rarity;
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_item_stack_limit158(
    State158* state, const std::string& id,
    std::uint32_t stack_limit) {
  if (state == nullptr)
    return detail::err158("NullTarget",
                          "set_item_stack_limit");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown158(id);
  State158 candidate = *state;
  detail::mutable_item158(&candidate, id)->stack_limit =
      stack_limit;
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_item_unit_weight158(
    State158* state, const std::string& id,
    std::int64_t unit_weight_grams) {
  if (state == nullptr)
    return detail::err158("NullTarget",
                          "set_item_unit_weight");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown158(id);
  State158 candidate = *state;
  detail::mutable_item158(&candidate, id)
      ->unit_weight_grams = unit_weight_grams;
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_item_value158(
    State158* state, const std::string& id,
    std::int64_t value_coins) {
  if (state == nullptr)
    return detail::err158("NullTarget", "set_item_value");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown158(id);
  State158 candidate = *state;
  detail::mutable_item158(&candidate, id)->value_coins =
      value_coins;
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_item_description158(
    State158* state, const std::string& id,
    const std::string& description) {
  if (state == nullptr)
    return detail::err158("NullTarget",
                          "set_item_description");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown158(id);
  State158 candidate = *state;
  detail::mutable_item158(&candidate, id)->description =
      description;
  return detail::commit158(state, std::move(candidate));
}

inline std::string add_shop158(State158* state,
                               const Shop158& shop) {
  if (state == nullptr)
    return detail::err158("NullTarget", "add_shop");
  State158 candidate = *state;
  candidate.shops.push_back(shop);
  return detail::commit158(state, std::move(candidate));
}

inline std::string remove_shop158(State158* state,
                                  const std::string& id) {
  if (state == nullptr)
    return detail::err158("NullTarget", "remove_shop");
  if (state->find_shop(id) == nullptr)
    return detail::shop_unknown158(id);
  State158 candidate = *state;
  candidate.shops.erase(
      std::remove_if(candidate.shops.begin(),
                     candidate.shops.end(),
                     [&id](const Shop158& shop) {
                       return shop.id == id;
                     }),
      candidate.shops.end());
  return detail::commit158(state, std::move(candidate));
}

inline std::string rename_shop_id158(
    State158* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err158("NullTarget", "rename_shop_id");
  if (state->find_shop(id) == nullptr)
    return detail::shop_unknown158(id);
  State158 candidate = *state;
  for (Shop158& shop : candidate.shops)
    if (shop.id == id) shop.id = new_id;
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_shop_name158(State158* state,
                                    const std::string& id,
                                    const std::string& name) {
  if (state == nullptr)
    return detail::err158("NullTarget", "set_shop_name");
  if (state->find_shop(id) == nullptr)
    return detail::shop_unknown158(id);
  State158 candidate = *state;
  detail::mutable_shop158(&candidate, id)->name = name;
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_shop_currency158(
    State158* state, const std::string& id,
    Currency158 currency) {
  if (state == nullptr)
    return detail::err158("NullTarget", "set_shop_currency");
  if (state->find_shop(id) == nullptr)
    return detail::shop_unknown158(id);
  State158 candidate = *state;
  detail::mutable_shop158(&candidate, id)->currency =
      currency;
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_shop_markup158(
    State158* state, const std::string& id,
    std::int64_t markup_permille) {
  if (state == nullptr)
    return detail::err158("NullTarget", "set_shop_markup");
  if (state->find_shop(id) == nullptr)
    return detail::shop_unknown158(id);
  State158 candidate = *state;
  detail::mutable_shop158(&candidate, id)->markup_permille =
      markup_permille;
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_shop_buyback158(
    State158* state, const std::string& id,
    std::int64_t buyback_permille) {
  if (state == nullptr)
    return detail::err158("NullTarget", "set_shop_buyback");
  if (state->find_shop(id) == nullptr)
    return detail::shop_unknown158(id);
  State158 candidate = *state;
  detail::mutable_shop158(&candidate, id)->buyback_permille =
      buyback_permille;
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_shop_refresh158(
    State158* state, const std::string& id,
    std::int64_t refresh_interval_seconds) {
  if (state == nullptr)
    return detail::err158("NullTarget", "set_shop_refresh");
  if (state->find_shop(id) == nullptr)
    return detail::shop_unknown158(id);
  State158 candidate = *state;
  detail::mutable_shop158(&candidate, id)
      ->refresh_interval_seconds = refresh_interval_seconds;
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_shop_stock_cap158(
    State158* state, const std::string& id,
    std::int64_t stock_cap) {
  if (state == nullptr)
    return detail::err158("NullTarget",
                          "set_shop_stock_cap");
  if (state->find_shop(id) == nullptr)
    return detail::shop_unknown158(id);
  State158 candidate = *state;
  detail::mutable_shop158(&candidate, id)->stock_cap =
      stock_cap;
  return detail::commit158(state, std::move(candidate));
}

inline std::string add_entry158(State158* state,
                                const std::string& id,
                                const StockEntry158& entry) {
  if (state == nullptr)
    return detail::err158("NullTarget", "add_entry");
  if (state->find_shop(id) == nullptr)
    return detail::shop_unknown158(id);
  State158 candidate = *state;
  detail::mutable_shop158(&candidate, id)
      ->entries.push_back(entry);
  return detail::commit158(state, std::move(candidate));
}

inline std::string remove_entry158(State158* state,
                                   const std::string& id,
                                   std::size_t entry_index) {
  if (state == nullptr)
    return detail::err158("NullTarget", "remove_entry");
  const Shop158* shop = state->find_shop(id);
  if (shop == nullptr) return detail::shop_unknown158(id);
  if (entry_index >= shop->entries.size())
    return detail::entry_unknown158(id, entry_index);
  State158 candidate = *state;
  Shop158* edited = detail::mutable_shop158(&candidate, id);
  edited->entries.erase(
      edited->entries.begin() +
      static_cast<std::ptrdiff_t>(entry_index));
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_entry_item158(
    State158* state, const std::string& id,
    std::size_t entry_index, const std::string& item_id) {
  if (state == nullptr)
    return detail::err158("NullTarget", "set_entry_item");
  const Shop158* shop = state->find_shop(id);
  if (shop == nullptr) return detail::shop_unknown158(id);
  if (entry_index >= shop->entries.size())
    return detail::entry_unknown158(id, entry_index);
  State158 candidate = *state;
  detail::mutable_shop158(&candidate, id)
      ->entries[entry_index]
      .item_id = item_id;
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_entry_stock158(
    State158* state, const std::string& id,
    std::size_t entry_index, std::int64_t stock) {
  if (state == nullptr)
    return detail::err158("NullTarget", "set_entry_stock");
  const Shop158* shop = state->find_shop(id);
  if (shop == nullptr) return detail::shop_unknown158(id);
  if (entry_index >= shop->entries.size())
    return detail::entry_unknown158(id, entry_index);
  State158 candidate = *state;
  detail::mutable_shop158(&candidate, id)
      ->entries[entry_index]
      .stock = stock;
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_entry_price158(
    State158* state, const std::string& id,
    std::size_t entry_index, std::int64_t base_price) {
  if (state == nullptr)
    return detail::err158("NullTarget", "set_entry_price");
  const Shop158* shop = state->find_shop(id);
  if (shop == nullptr) return detail::shop_unknown158(id);
  if (entry_index >= shop->entries.size())
    return detail::entry_unknown158(id, entry_index);
  State158 candidate = *state;
  detail::mutable_shop158(&candidate, id)
      ->entries[entry_index]
      .base_price = base_price;
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_entry_purchase_limit158(
    State158* state, const std::string& id,
    std::size_t entry_index, std::int64_t purchase_limit) {
  if (state == nullptr)
    return detail::err158("NullTarget",
                          "set_entry_purchase_limit");
  const Shop158* shop = state->find_shop(id);
  if (shop == nullptr) return detail::shop_unknown158(id);
  if (entry_index >= shop->entries.size())
    return detail::entry_unknown158(id, entry_index);
  State158 candidate = *state;
  detail::mutable_shop158(&candidate, id)
      ->entries[entry_index]
      .purchase_limit = purchase_limit;
  return detail::commit158(state, std::move(candidate));
}

inline std::string swap_entries158(State158* state,
                                   const std::string& id,
                                   std::size_t first,
                                   std::size_t second) {
  if (state == nullptr)
    return detail::err158("NullTarget", "swap_entries");
  const Shop158* shop = state->find_shop(id);
  if (shop == nullptr) return detail::shop_unknown158(id);
  if (first >= shop->entries.size())
    return detail::entry_unknown158(id, first);
  if (second >= shop->entries.size())
    return detail::entry_unknown158(id, second);
  State158 candidate = *state;
  Shop158* edited = detail::mutable_shop158(&candidate, id);
  std::swap(edited->entries[first], edited->entries[second]);
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_capacity158(State158* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err158("NullTarget", "set_capacity");
  State158 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit158(state, std::move(candidate));
}

inline std::string set_limits158(
    State158* state, std::size_t capacity,
    std::size_t max_shops,
    std::size_t max_entries_per_shop) {
  if (state == nullptr)
    return detail::err158("NullTarget", "set_limits");
  State158 candidate = *state;
  candidate.capacity = capacity;
  candidate.max_shops = max_shops;
  candidate.max_entries_per_shop = max_entries_per_shop;
  return detail::commit158(state, std::move(candidate));
}

inline std::string load_demo158(State158* state) {
  if (state == nullptr)
    return detail::err158("NullTarget", "load_demo");
  State158 candidate = make_demo_state158();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear158(State158* state) {
  if (state == nullptr)
    return detail::err158("NullTarget", "clear");
  State158 candidate;
  candidate.capacity = state->capacity;
  candidate.max_shops = state->max_shops;
  candidate.max_entries_per_shop =
      state->max_entries_per_shop;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

// Heal the first diagnostic, one at a time. The
// heal must strictly reduce the diagnostic count
// or it is refused byte-identical. Placeholder
// names, prices, permilles, entries and raised
// caps are authored and disclosed through the
// healed line: an unknown-item entry is removed
// when its shop keeps another entry, otherwise
// reassigned to a known item; an empty shop gains
// a disclosed placeholder entry; stock over the
// authored cap raises the authored cap so no
// authored stock is silently trimmed.
inline std::string heal_first158(State158* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err158("NullTarget", "heal_first");
  const std::vector<Diagnostic158> diagnostics =
      diagnostics158(*state);
  if (diagnostics.empty())
    return detail::err158("NoDiagnostic", "heal_first");
  const Diagnostic158 first = diagnostics.front();
  State158 candidate = *state;
  std::string action;
  const auto item_at = [&candidate,
                        &first]() -> ItemDef158* {
    if (first.index >= candidate.items.size()) return nullptr;
    return &candidate.items[first.index];
  };
  const auto shop_at = [&candidate, &first]() -> Shop158* {
    if (first.index >= candidate.shops.size()) return nullptr;
    return &candidate.shops[first.index];
  };
  // A placeholder entry that cannot create a
  // stock, price, limit or over-cap diagnostic:
  // the cheapest known item (or a disclosed
  // placeholder item at value zero), stock one,
  // base price from the item value, unlimited
  // purchase limit; the authored stock cap is
  // raised to one when it cannot hold the entry.
  const auto placeholder_entry =
      [&candidate](Shop158* shop,
                   std::string* note) -> StockEntry158 {
    const ItemDef158* cheapest = nullptr;
    std::set<std::string> seen;
    for (const ItemDef158& item : candidate.items) {
      if (!seen.insert(item.id).second) continue;
      if (item.value_coins < 0) continue;
      if (cheapest == nullptr ||
          item.value_coins < cheapest->value_coins)
        cheapest = &item;
    }
    std::string item_id;
    std::int64_t price = 0;
    if (cheapest != nullptr) {
      item_id = cheapest->id;
      price = cheapest->value_coins;
    } else {
      item_id = detail::ensure_item158(&candidate, note);
      const ItemDef158* item = candidate.find_item(item_id);
      if (item != nullptr && item->value_coins > 0)
        price = item->value_coins;
    }
    if (shop->stock_cap < 1) {
      shop->stock_cap = 1;
      *note += " (raised authored stock cap to 1, "
               "disclosed)";
    }
    return make_entry158(item_id, 1, price, 0);
  };
  switch (first.kind) {
    case DiagnosticKind158::CapacityExceeded: {
      if (first.subject == "table") {
        candidate.capacity = candidate.items.size();
        action = "raised authored item capacity to " +
                 std::to_string(candidate.capacity);
      } else if (first.subject == "shops") {
        candidate.max_shops = candidate.shops.size();
        action = "raised authored max shops to " +
                 std::to_string(candidate.max_shops);
      } else {
        Shop158* shop = shop_at();
        if (shop == nullptr) break;
        candidate.max_entries_per_shop = shop->entries.size();
        action =
            "raised authored max entries per shop to " +
            std::to_string(candidate.max_entries_per_shop);
      }
      action += " (disclosed)";
      break;
    }
    case DiagnosticKind158::DuplicateItemId: {
      if (item_at() == nullptr) break;
      candidate.items.erase(
          candidate.items.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate item row " +
               first.subject +
               " (first row kept, disclosed removal)";
      break;
    }
    case DiagnosticKind158::DuplicateShopId: {
      if (shop_at() == nullptr) break;
      candidate.shops.erase(
          candidate.shops.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate shop row " +
               first.subject +
               " (first row kept, disclosed removal)";
      break;
    }
    case DiagnosticKind158::EmptyItemName: {
      ItemDef158* item = item_at();
      if (item == nullptr) break;
      item->name = item->id;
      action = "authored placeholder item name " + item->id +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind158::EmptyShopName: {
      Shop158* shop = shop_at();
      if (shop == nullptr) break;
      shop->name = shop->id;
      action = "authored placeholder shop name " + shop->id +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind158::InvalidItemValue: {
      ItemDef158* item = item_at();
      if (item == nullptr) break;
      item->value_coins = 0;
      action = "authored placeholder value 0 for " +
               item->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind158::EmptyShop: {
      Shop158* shop = shop_at();
      if (shop == nullptr) break;
      std::string note;
      StockEntry158 entry = placeholder_entry(shop, &note);
      action = "added placeholder entry " + entry.item_id +
               " x1 at base price " +
               std::to_string(entry.base_price) + " to " +
               shop->id + " (disclosed placeholder)" + note;
      shop->entries.push_back(entry);
      break;
    }
    case DiagnosticKind158::InvalidMarkup: {
      Shop158* shop = shop_at();
      if (shop == nullptr) break;
      shop->markup_permille = kFullPermille158;
      action =
          "authored placeholder markup 1000 permille "
          "(1.0x) for " +
          shop->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind158::InvalidBuyback: {
      Shop158* shop = shop_at();
      if (shop == nullptr) break;
      shop->buyback_permille = 500;
      action =
          "authored placeholder buyback 500 permille "
          "for " +
          shop->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind158::SpreadInverted: {
      Shop158* shop = shop_at();
      if (shop == nullptr) break;
      action = "authored placeholder buyback 500 permille "
               "for " +
               shop->id + " (was " +
               std::to_string(shop->buyback_permille) +
               ", sell price above buy price, disclosed "
               "placeholder)";
      shop->buyback_permille = 500;
      break;
    }
    case DiagnosticKind158::InvalidRefresh: {
      Shop158* shop = shop_at();
      if (shop == nullptr) break;
      shop->refresh_interval_seconds = 0;
      action =
          "authored placeholder refresh 0 seconds "
          "(never) for " +
          shop->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind158::InvalidShopLimits: {
      Shop158* shop = shop_at();
      if (shop == nullptr) break;
      std::int64_t widest = 1;
      for (const StockEntry158& entry : shop->entries)
        widest = std::max(widest, entry.stock);
      shop->stock_cap = widest;
      action = "authored placeholder stock cap " +
               std::to_string(shop->stock_cap) + " for " +
               shop->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind158::UnknownItem: {
      Shop158* shop = shop_at();
      if (shop == nullptr ||
          first.entry_index >= shop->entries.size())
        break;
      const StockEntry158 entry =
          shop->entries[first.entry_index];
      if (shop->entries.size() > 1) {
        shop->entries.erase(
            shop->entries.begin() +
            static_cast<std::ptrdiff_t>(first.entry_index));
        action = "removed unknown-item entry " +
                 entry.item_id + " x" +
                 std::to_string(entry.stock) + " from " +
                 shop->id + " (disclosed removal)";
      } else {
        std::string note;
        const StockEntry158 placeholder =
            placeholder_entry(shop, &note);
        shop->entries[first.entry_index].item_id =
            placeholder.item_id;
        action = "reassigned unknown item " + entry.item_id +
                 " to " + placeholder.item_id + " in " +
                 shop->id +
                 " (disclosed placeholder; removing it "
                 "would empty the shop)" +
                 note;
      }
      break;
    }
    case DiagnosticKind158::DuplicateStockEntry: {
      Shop158* shop = shop_at();
      if (shop == nullptr ||
          first.entry_index >= shop->entries.size())
        break;
      const StockEntry158 entry =
          shop->entries[first.entry_index];
      shop->entries.erase(
          shop->entries.begin() +
          static_cast<std::ptrdiff_t>(first.entry_index));
      action = "removed duplicate stock entry " +
               entry.item_id + " x" +
               std::to_string(entry.stock) + " from " +
               shop->id +
               " (first entry kept, disclosed removal)";
      break;
    }
    case DiagnosticKind158::InvalidStock: {
      Shop158* shop = shop_at();
      if (shop == nullptr ||
          first.entry_index >= shop->entries.size())
        break;
      StockEntry158& entry = shop->entries[first.entry_index];
      action = "authored placeholder stock 0 (sold out) "
               "for " +
               entry.item_id + " in " + shop->id +
               " (disclosed placeholder)";
      entry.stock = 0;
      break;
    }
    case DiagnosticKind158::InvalidPrice: {
      Shop158* shop = shop_at();
      if (shop == nullptr ||
          first.entry_index >= shop->entries.size())
        break;
      StockEntry158& entry = shop->entries[first.entry_index];
      const ItemDef158* item =
          candidate.find_item(entry.item_id);
      const std::int64_t price =
          item != nullptr && item->value_coins > 0
              ? item->value_coins
              : 0;
      action = "authored placeholder base price " +
               std::to_string(price) + " for " +
               entry.item_id + " in " + shop->id +
               (price > 0
                    ? " (from the item value, disclosed "
                      "placeholder)"
                    : " (free entry, disclosed placeholder)");
      entry.base_price = price;
      break;
    }
    case DiagnosticKind158::InvalidPurchaseLimit: {
      Shop158* shop = shop_at();
      if (shop == nullptr ||
          first.entry_index >= shop->entries.size())
        break;
      StockEntry158& entry = shop->entries[first.entry_index];
      action =
          "authored placeholder purchase limit 0 "
          "(unlimited) for " +
          entry.item_id + " in " + shop->id +
          " (disclosed placeholder)";
      entry.purchase_limit = 0;
      break;
    }
    case DiagnosticKind158::PurchaseLimitExceedsStock: {
      Shop158* shop = shop_at();
      if (shop == nullptr ||
          first.entry_index >= shop->entries.size())
        break;
      StockEntry158& entry = shop->entries[first.entry_index];
      action = "clamped purchase limit of " + entry.item_id +
               " in " + shop->id + " from " +
               std::to_string(entry.purchase_limit) +
               " to its stock " +
               std::to_string(entry.stock) +
               " (disclosed clamp)";
      entry.purchase_limit = entry.stock;
      break;
    }
    case DiagnosticKind158::StockOverCap: {
      Shop158* shop = shop_at();
      if (shop == nullptr ||
          first.entry_index >= shop->entries.size())
        break;
      const StockEntry158& entry =
          shop->entries[first.entry_index];
      action = "raised authored stock cap of " + shop->id +
               " from " + std::to_string(shop->stock_cap) +
               " to " + std::to_string(entry.stock) +
               " so the authored " + entry.item_id +
               " stock stands (disclosed)";
      shop->stock_cap = entry.stock;
      break;
    }
  }
  if (action.empty())
    return detail::err158("HealRefused", first.detail);
  const std::string error = validate_state158(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count158(candidate) >= diagnostics.size())
    return detail::err158(
        "HealNotReducing",
        first.detail + ":before=" +
            std::to_string(diagnostics.size()) + ":after=" +
            std::to_string(diagnostic_count158(candidate)));
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(
                  diagnostic_kind_name158(first.kind)) +
              ": " + action;
  return "";
}

// ---- Honest-gap claims -----------------------------
inline std::string claim_runtime_trading158() {
  return detail::err158(
      "RuntimeTradingNotDone",
      "authored_data_only:nothing_bought:nothing_sold:"
      "no_restock:no_refresh:no_world_touched");
}
inline std::string claim_persistence158() {
  return detail::err158(
      "PersistenceNotDone",
      "serialize158=canonical_in_memory_text:not_a_saved_"
      "format");
}
inline std::string claim_real_window158() {
  return detail::err158(
      "RealWindowNotVerified",
      "headless_imgui_only:real_click=NOT_VERIFIED:gpu="
      "NOT_VERIFIED");
}

inline std::string describe158(const State158& state) {
  const Summary158 summary = summary158(state);
  std::string out = "shop158";
  out += " items=" + std::to_string(summary.item_count);
  out += " distinct_items=" +
         std::to_string(summary.distinct_item_count);
  out += " shops=" + std::to_string(summary.shop_count);
  out += " distinct_shops=" +
         std::to_string(summary.distinct_shop_count);
  out += " entries=" + std::to_string(summary.entry_count);
  out += " total_units=" +
         std::to_string(summary.total_units);
  out += " total_stock_value=" +
         std::to_string(summary.total_stock_value);
  out += " total_buyback_value=" +
         std::to_string(summary.total_buyback_value);
  out += " withheld_shops=" +
         std::to_string(summary.withheld_shop_count);
  out += " diagnostics=" +
         std::to_string(summary.diagnostic_count);
  out += " summary=" + summary.status;
  out += " capacity=" + std::to_string(state.capacity);
  out += " authored_only=";
  out += state.authored_only ? "true" : "false";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " runtime_trading=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
struct Probe158 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t item_count = 0;
  std::size_t shop_count = 0;
  std::size_t entry_count = 0;
  std::int64_t total_units = 0;
  std::int64_t total_stock_value = 0;
  std::int64_t total_buyback_value = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  Summary158 summary;
  std::vector<ItemRow158> item_rows;
  std::vector<EntryRow158> entry_rows;
  std::vector<Diagnostic158> diagnostics;
};

struct SectionResult158 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t item_rows_shown = 0;
  std::size_t entry_rows_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t price_bars_shown = 0;
};

namespace detail {
inline void apply_edit158(State158* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline void status_text158(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "%s", status.c_str());
  } else {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", status.c_str());
    ImGui::PopStyleColor();
  }
}
inline std::string unique_item_id158(const State158& state,
                                     const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_item(buf) == nullptr) return buf;
  }
}
inline std::string unique_shop_id158(const State158& state,
                                     const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_shop(buf) == nullptr) return buf;
  }
}
}  // namespace detail

inline SectionResult158 render_section158(
    State158* state, Probe158* probe = nullptr) {
  SectionResult158 result;
  Probe158 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe158();
  if (state == nullptr) {
    result.error =
        detail::err158("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Shops / economy (158)";

  ImGui::Separator();
  ImGui::TextUnformatted("Shops / economy (158)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Quest / Dialogue below backpacks; "
      "authored_only, runtime trading NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##158"))
    detail::apply_edit158(
        state, load_demo158(state),
        "loaded authored demo (4 item definitions, 3 "
        "shop rows, 2 distinct, 5 named diagnostics; "
        "authored data only, nothing is bought or "
        "sold)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##158"))
    detail::apply_edit158(state, clear158(state),
                          "cleared to no items or shops");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##158")) {
    std::string healed;
    const std::string error = heal_first158(state, &healed);
    detail::apply_edit158(
        state, error,
        "healed " + healed +
            " (placeholders are disclosed)");
  }
  if (ImGui::SmallButton("Add Item##158")) {
    const std::string id =
        detail::unique_item_id158(*state, "item");
    detail::apply_edit158(
        state,
        add_item158(state,
                    make_item158(id, id, Category158::Misc,
                                 Rarity158::Common, 1, 0, 1,
                                 "Authored item.")),
        "added item definition " + id);
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Shop##158")) {
    const std::string id =
        detail::unique_shop_id158(*state, "shop");
    Shop158 shop = make_shop158(id, id, Currency158::Coins,
                                1200, 500, 3600, 99);
    if (!state->items.empty()) {
      const ItemDef158& item = state->items.front();
      shop.entries.push_back(make_entry158(
          item.id, 1,
          item.value_coins > 0 ? item.value_coins : 0, 0));
    }
    detail::apply_edit158(
        state, add_shop158(state, shop),
        "added shop " + id +
            " (coins, markup 1200, buyback 500, first "
            "item stocked)");
  }

  const std::vector<ItemRow158> item_rows =
      item_rows158(*state);
  const std::vector<EntryRow158> entry_rows =
      entry_rows158(*state);
  const std::vector<Diagnostic158> diagnostics =
      diagnostics158(*state);
  const Summary158 summary = summary158(*state);
  probe->item_rows = item_rows;
  probe->entry_rows = entry_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->item_count = summary.item_count;
  probe->shop_count = summary.shop_count;
  probe->entry_count = summary.entry_count;
  probe->total_units = summary.total_units;
  probe->total_stock_value = summary.total_stock_value;
  probe->total_buyback_value = summary.total_buyback_value;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu item definitions (%zu distinct), %zu shops "
      "(%zu distinct, %zu entries, %lld units, known "
      "stock value %lld, known buyback value %lld, %zu "
      "withheld), capacity %zu, %zu diagnostics (%zu "
      "definition, %zu pricing, %zu reference, %zu "
      "capacity), summary %s",
      summary.item_count, summary.distinct_item_count,
      summary.shop_count, summary.distinct_shop_count,
      summary.entry_count,
      static_cast<long long>(summary.total_units),
      static_cast<long long>(summary.total_stock_value),
      static_cast<long long>(summary.total_buyback_value),
      summary.withheld_shop_count, state->capacity,
      summary.diagnostic_count, summary.definition_count,
      summary.pricing_count, summary.reference_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Price bars: one per shop row; the fill is the
  // known stock value at buy price against the
  // widest shop stock value, with the buyback
  // share marked inside it. Withheld rows are
  // grey and named, never shown as a share.
  if (!state->shops.empty()) {
    std::int64_t widest = 1;
    for (const Shop158& shop : state->shops) {
      const ShopEvaluation158 evaluation =
          evaluate_shop158(*state, shop.id);
      if (!evaluation.withheld)
        widest = std::max(widest, evaluation.stock_value);
    }
    const float label_w = 360.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->shops.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##shop158_prices", ImVec2(0.0f, canvas_h), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float bar_x = origin.x + label_w;
      const float bar_w = std::max(
          80.0f, ImGui::GetContentRegionAvail().x - label_w -
                     410.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "shop (currency, entries, units)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "stock value at buy price (buyback "
                    "share marked)");
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->shops.size(); ++i) {
        const Shop158& shop = state->shops[i];
        const bool duplicate =
            !seen.insert(shop.id).second;
        const ShopEvaluation158 evaluation =
            evaluate_shop158(*state, shop.id);
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        char label[320];
        std::snprintf(label, sizeof(label),
                      "%s (%s, %zu entries, %lld units)",
                      shop.id.c_str(),
                      currency_name158(shop.currency),
                      shop.entries.size(),
                      static_cast<long long>(
                          evaluation.total_units));
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w,
                             y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.stock_value > 0) {
          const float fraction = std::min(
              1.0f,
              static_cast<float>(evaluation.stock_value) /
                  static_cast<float>(widest));
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * fraction, bar_max.y),
              IM_COL32(90, 200, 110, 255));
          const float buyback_fraction = std::min(
              fraction,
              static_cast<float>(evaluation.buyback_value) /
                  static_cast<float>(widest));
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * buyback_fraction,
                     bar_max.y),
              IM_COL32(240, 200, 90, 255));
        }
        draw->AddRect(bar_min, bar_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        std::string note_text;
        if (duplicate) {
          note_text = "withheld: DuplicateShopId";
        } else if (evaluation.withheld) {
          const std::size_t reason_at =
              evaluation.status.rfind(":reason=");
          note_text =
              "withheld: " +
              (reason_at == std::string::npos
                   ? evaluation.status
                   : evaluation.status.substr(reason_at + 8));
        } else {
          note_text =
              std::to_string(evaluation.stock_value) +
              " stock value, " +
              std::to_string(evaluation.buyback_value) +
              " buyback, markup " +
              std::to_string(evaluation.markup_permille) +
              ", buyback " +
              std::to_string(evaluation.buyback_permille) +
              " permille";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s",
                      note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.price_bars_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Price bars: authored rows only; withheld shops "
        "are grey and named, nothing is bought or sold.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic158& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!item_rows.empty() &&
      ImGui::BeginTable("##shop158_items", 6,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Item", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Category", ImGuiTableColumnFlags_WidthFixed,
        110.0f);
    ImGui::TableSetupColumn(
        "Value", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Shops", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Stocked", ImGuiTableColumnFlags_WidthFixed,
        100.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const ItemRow158& row : item_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.item_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.category.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld",
                  static_cast<long long>(row.value_coins));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%llu",
                  static_cast<unsigned long long>(
                      row.stocked_shops));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld",
                  static_cast<long long>(row.stocked_units));
      ImGui::TableSetColumnIndex(5);
      detail::status_text158(row.status);
      ++result.item_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!entry_rows.empty() &&
      ImGui::BeginTable("##shop158_entries", 8,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Shop", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Item", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Stock", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Base", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Buy", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Sell", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Limit", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const EntryRow158& row : entry_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.shop_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.item_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld", static_cast<long long>(row.stock));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%lld",
                  static_cast<long long>(row.base_price));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld",
                  static_cast<long long>(row.buy_price));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%lld",
                  static_cast<long long>(row.sell_price));
      ImGui::TableSetColumnIndex(6);
      ImGui::Text(
          "%lld",
          static_cast<long long>(row.purchase_limit));
      ImGui::TableSetColumnIndex(7);
      detail::status_text158(row.status);
      ++result.entry_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!state->last_error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", state->last_error.c_str());
    ImGui::PopStyleColor();
  } else if (!state->last_status.empty()) {
    ImGui::TextDisabled("%s", state->last_status.c_str());
  }
  probe->footer = describe158(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::shop158
