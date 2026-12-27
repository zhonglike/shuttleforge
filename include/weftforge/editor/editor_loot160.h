#pragma once

// Shuttleforge editor, 160th cut B group
// (2026-12-27): loot table definition upgrade
// (loot table definitions, weighted entries with
// quantity ranges and rarity tiers, rolls and
// pity guarantee data layer), mounted as a
// section of the existing Quest / Dialogue panel
// (panels79 draw_quest over quest64, directly
// below the craft159 section and above the
// skill156 section), not a new panel: no loot
// panel exists in the registry, and Quest /
// Dialogue is the panel that already authors the
// item table (155), the shops stocking it (158)
// and the recipes producing it (159), so loot
// tables live beside the item definitions they
// reference. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds (no prior loot data layer; the
// item definitions are the inventory155 rows,
// reused verbatim so a loot entry references the
// same item shape the backpack authors):
//   - item definitions: the inventory155
//     ItemDef155 rows (id / name / category /
//     rarity / stack limit / unit weight grams /
//     value coins / description). Only the fields
//     loot reads are diagnosed here (duplicate
//     id, empty name, negative value); stack and
//     weight stay inventory155's diagnostics;
//   - loot table definitions: id / name / rolls
//     per open (must be positive) / pity
//     threshold in consecutive dry opens (zero
//     authors no pity, legitimate) / pity entry
//     item reference (the entry guaranteed after
//     the threshold of dry opens) / weighted
//     entries of (item reference, weight,
//     quantity range min-max, rarity tier). A
//     weight must be positive and a quantity
//     range must satisfy 1 <= min <= max; either
//     defect is a diagnostic, never silently
//     repaired by the probability layer;
//   - probability data layer: known total
//     weight, per-entry weight share, tier share,
//     expected quantity and expected value per
//     open, and the pity figures (pity entry
//     share, probability of at least one pity
//     drop in an open, expected opens to the
//     pity acquisition counting the guarantee,
//     expected pity quantity per open) are pure
//     functions of the authored rows, withheld
//     by name when a diagnostic makes them
//     untrustworthy, never guessed. The pity
//     expectation counts one acquisition per
//     pity cycle at the entry average quantity;
//     extra natural copies beyond the first in
//     the acquiring open are not counted, and
//     that scope is stated wherever it is shown;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / shop158 /
//     craft159 paradigm), 16 kinds: duplicate
//     item / table id, empty item / table name,
//     invalid item value, empty entries, invalid
//     rolls, unknown entry item, duplicate
//     entry, invalid weight, invalid quantity
//     range, invalid pity threshold, pity entry
//     missing / dangling / without threshold and
//     authored capacity exceeded. Each is named
//     and can be healed one at a time, strictly
//     reducing the count, until summary ok;
//     placeholder heals are disclosed in the
//     healed line;
//   - every edit transactional: the candidate is
//     validated whole and refused by name if it
//     would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize160). Pre-existing
//     diagnostics never block unrelated edits or
//     heals; renaming an item id rewrites entry
//     and pity references in the same
//     transaction; pity threshold and pity entry
//     can be authored atomically (set_pity160)
//     so no intermediate diagnostic is created;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings /
//     count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: runtime loot NOT_DONE (nothing
// here rolls a table, drops an item, advances a
// pity counter or touches a game world; tables
// are authored data and pure functions only),
// persistence NOT_DONE (serialize160 is
// canonical in-memory text, not a saved
// format), real window / real click / GPU
// NOT_VERIFIED. A3 unauthorized, no AiPolicy
// widened, no claim of surpassing UE.

#include <algorithm>
#include <cmath>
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

namespace wf::editor::loot160 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInQuestPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeLootDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredLootOnly = true;
inline constexpr std::size_t kAppPanelCount160 = 68;
inline constexpr std::size_t kI18nEntryCount160 = 114;
inline constexpr std::size_t kCjkMergeCount160 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxItems160 = 256;
inline constexpr std::size_t kMaxTables160 = 128;
inline constexpr std::size_t kMaxEntriesPerTable160 = 512;
inline constexpr std::size_t kMaxIdLength160 = 64;
inline constexpr std::size_t kMaxNameLength160 = 128;
inline constexpr std::size_t kMaxDescriptionLength160 = 512;
inline constexpr std::uint32_t kMaxStackLimit160 = 100000;
inline constexpr std::int64_t kMaxUnitWeightGrams160 =
    10000000LL;
inline constexpr std::int64_t kMaxValueCoins160 =
    1000000000LL;
inline constexpr std::int64_t kMaxWeight160 = 1000000LL;
inline constexpr std::int64_t kMaxQuantity160 = 100000LL;
inline constexpr std::int64_t kMaxRolls160 = 1000LL;
inline constexpr std::int64_t kMaxPityThreshold160 =
    100000LL;

// Rarity tier of a loot entry: the pool tier the
// entry is authored at. It is authored data of
// its own and may differ from the referenced
// item definition rarity; neither is guessed
// from the other.
enum class Tier160 {
  Common,
  Uncommon,
  Rare,
  Epic,
  Legendary,
};

inline const char* tier_name160(Tier160 tier) {
  switch (tier) {
    case Tier160::Common: return "common";
    case Tier160::Uncommon: return "uncommon";
    case Tier160::Rare: return "rare";
    case Tier160::Epic: return "epic";
    case Tier160::Legendary: return "legendary";
  }
  return "common";
}

inline int tier_rank160(Tier160 tier) {
  switch (tier) {
    case Tier160::Common: return 0;
    case Tier160::Uncommon: return 1;
    case Tier160::Rare: return 2;
    case Tier160::Epic: return 3;
    case Tier160::Legendary: return 4;
  }
  return 0;
}

enum class DiagnosticKind160 {
  DuplicateItemId,
  DuplicateTableId,
  EmptyItemName,
  EmptyTableName,
  InvalidItemValue,
  EmptyEntries,
  InvalidRolls,
  UnknownItem,
  DuplicateEntry,
  InvalidWeight,
  InvalidQuantityRange,
  PityThresholdInvalid,
  PityEntryMissing,
  PityEntryDangling,
  PityEntryWithoutThreshold,
  CapacityExceeded,
};

inline const char* diagnostic_kind_name160(
    DiagnosticKind160 kind) {
  switch (kind) {
    case DiagnosticKind160::DuplicateItemId:
      return "DuplicateItemId";
    case DiagnosticKind160::DuplicateTableId:
      return "DuplicateTableId";
    case DiagnosticKind160::EmptyItemName:
      return "EmptyItemName";
    case DiagnosticKind160::EmptyTableName:
      return "EmptyTableName";
    case DiagnosticKind160::InvalidItemValue:
      return "InvalidItemValue";
    case DiagnosticKind160::EmptyEntries:
      return "EmptyEntries";
    case DiagnosticKind160::InvalidRolls:
      return "InvalidRolls";
    case DiagnosticKind160::UnknownItem:
      return "UnknownItem";
    case DiagnosticKind160::DuplicateEntry:
      return "DuplicateEntry";
    case DiagnosticKind160::InvalidWeight:
      return "InvalidWeight";
    case DiagnosticKind160::InvalidQuantityRange:
      return "InvalidQuantityRange";
    case DiagnosticKind160::PityThresholdInvalid:
      return "PityThresholdInvalid";
    case DiagnosticKind160::PityEntryMissing:
      return "PityEntryMissing";
    case DiagnosticKind160::PityEntryDangling:
      return "PityEntryDangling";
    case DiagnosticKind160::PityEntryWithoutThreshold:
      return "PityEntryWithoutThreshold";
    case DiagnosticKind160::CapacityExceeded:
      return "CapacityExceeded";
  }
  return "UnknownDiagnostic";
}

namespace detail {
inline std::string err160(const char* name,
                          const std::string& ctx) {
  return std::string("Loot160") + name + ":" + ctx;
}
// Item / table / reference id: [a-z][a-z0-9_]*
// within the length cap.
inline bool valid_id160(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength160)
    return false;
  if (id.front() < 'a' || id.front() > 'z') return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
  }
  return true;
}
inline bool blank160(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free160(const std::string& text) {
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (byte < 0x20 || byte == 0x7f) return false;
  }
  return true;
}
inline std::string format_double160(double value) {
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%.4f", value);
  return buf;
}
}  // namespace detail

// ---- Model -----------------------------------------
// Item definitions are the inventory155 rows,
// reused verbatim.
using ItemDef160 = inventory155::ItemDef155;
using Category160 = inventory155::Category155;
using Rarity160 = inventory155::Rarity155;

struct Entry160 {
  std::string item_id;
  // Authored draw weight. Must be positive; zero
  // or negative is an InvalidWeight diagnostic,
  // never silently treated as one. An unknown
  // item id is an UnknownItem diagnostic.
  std::int64_t weight = 1;
  // Authored quantity range, inclusive. Must
  // satisfy 1 <= qty_min <= qty_max; anything
  // else is an InvalidQuantityRange diagnostic.
  std::int64_t qty_min = 1;
  std::int64_t qty_max = 1;
  Tier160 tier = Tier160::Common;
  bool operator==(const Entry160& o) const {
    return item_id == o.item_id && weight == o.weight &&
           qty_min == o.qty_min && qty_max == o.qty_max &&
           tier == o.tier;
  }
};

struct Table160 {
  std::string id;
  std::string name;
  // Authored rolls per open. Must be positive;
  // zero or negative is InvalidRolls. Nothing
  // here rolls it.
  std::int64_t rolls = 1;
  // Authored pity threshold: consecutive dry
  // opens (opens with no pity entry drop) after
  // which the next open guarantees the pity
  // entry. Zero authors no pity, legitimate, and
  // then pity_item_id must be empty; negative is
  // PityThresholdInvalid. Nothing here advances
  // a pity counter.
  std::int64_t pity_threshold = 0;
  // Item reference of the pity entry; must name
  // an entry of this table when a threshold is
  // authored, else PityEntryMissing (empty) or
  // PityEntryDangling (not an entry here).
  std::string pity_item_id;
  std::vector<Entry160> entries;
  bool operator==(const Table160& o) const {
    return id == o.id && name == o.name &&
           rolls == o.rolls &&
           pity_threshold == o.pity_threshold &&
           pity_item_id == o.pity_item_id &&
           entries == o.entries;
  }
};

struct State160 {
  std::size_t capacity = 64;  // authored item rows
  std::size_t max_tables = 32;
  // Authored entries bound per loot table.
  std::size_t max_entries_per_table = 32;
  std::vector<ItemDef160> items;
  std::vector<Table160> tables;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateItemId / DuplicateTableId
  // diagnostic, never silently used.
  const ItemDef160* find_item(const std::string& id) const {
    for (const ItemDef160& item : items)
      if (item.id == id) return &item;
    return nullptr;
  }
  const Table160* find_table(const std::string& id) const {
    for (const Table160& table : tables)
      if (table.id == id) return &table;
    return nullptr;
  }
  bool operator==(const State160& o) const {
    return capacity == o.capacity &&
           max_tables == o.max_tables &&
           max_entries_per_table ==
               o.max_entries_per_table &&
           items == o.items && tables == o.tables &&
           authored_only == o.authored_only;
  }
};

inline State160 make_default_state160() {
  return State160();
}

inline ItemDef160 make_item160(
    const std::string& id, const std::string& name,
    Category160 category, Rarity160 rarity,
    std::uint32_t stack_limit,
    std::int64_t unit_weight_grams,
    std::int64_t value_coins,
    const std::string& description) {
  return inventory155::make_item155(
      id, name, category, rarity, stack_limit,
      unit_weight_grams, value_coins, description);
}

inline Entry160 make_entry160(const std::string& item_id,
                              std::int64_t weight,
                              std::int64_t qty_min,
                              std::int64_t qty_max,
                              Tier160 tier) {
  Entry160 entry;
  entry.item_id = item_id;
  entry.weight = weight;
  entry.qty_min = qty_min;
  entry.qty_max = qty_max;
  entry.tier = tier;
  return entry;
}

inline Table160 make_table160(const std::string& id,
                              const std::string& name,
                              std::int64_t rolls,
                              std::int64_t pity_threshold,
                              const std::string& pity_item_id) {
  Table160 table;
  table.id = id;
  table.name = name;
  table.rolls = rolls;
  table.pity_threshold = pity_threshold;
  table.pity_item_id = pity_item_id;
  return table;
}

// ---- Probability data layer ------------------------
// Pure functions of the authored rows. Known
// weight sums first-occurrence entries whose
// item is defined and whose weight is positive;
// unknown, duplicate or invalid entries
// contribute nothing and are diagnosed /
// withheld by name, never guessed. Expected
// quantity per open is rolls times weight share
// times the quantity-range average; expected
// value multiplies by the item definition
// value. The pity figures model one acquisition
// per pity cycle: an open is dry with
// probability q = (1 - pity share) ^ rolls, the
// guarantee fires on the open after
// pity_threshold consecutive dry opens, so the
// expected opens to acquisition is
// sum_{k=0}^{threshold} q^k and the expected
// pity quantity per open is the pity entry
// average quantity over that expectation.
namespace detail {
inline bool entry_known160(const State160& state,
                           const Entry160& entry) {
  return entry.weight > 0 &&
         state.find_item(entry.item_id) != nullptr;
}
inline bool quantity_range_valid160(const Entry160& entry) {
  return entry.qty_min >= 1 &&
         entry.qty_max >= entry.qty_min;
}
}  // namespace detail

inline std::int64_t total_weight160(const State160& state,
                                    const Table160& table) {
  std::int64_t total = 0;
  std::set<std::string> seen;
  for (const Entry160& entry : table.entries) {
    if (!seen.insert(entry.item_id).second) continue;
    if (detail::entry_known160(state, entry))
      total += entry.weight;
  }
  return total;
}

inline double average_quantity160(const Entry160& entry) {
  if (!detail::quantity_range_valid160(entry)) return 0.0;
  return (static_cast<double>(entry.qty_min) +
          static_cast<double>(entry.qty_max)) /
         2.0;
}

inline double entry_share160(const State160& state,
                             const Table160& table,
                             std::size_t entry_index) {
  if (entry_index >= table.entries.size()) return 0.0;
  const Entry160& entry = table.entries[entry_index];
  for (std::size_t e = 0; e < entry_index; ++e)
    if (table.entries[e].item_id == entry.item_id)
      return 0.0;  // duplicate entry: first kept
  if (!detail::entry_known160(state, entry)) return 0.0;
  const std::int64_t total = total_weight160(state, table);
  if (total <= 0) return 0.0;
  return static_cast<double>(entry.weight) /
         static_cast<double>(total);
}

inline double tier_share160(const State160& state,
                            const Table160& table,
                            Tier160 tier) {
  double share = 0.0;
  for (std::size_t e = 0; e < table.entries.size(); ++e)
    if (table.entries[e].tier == tier)
      share += entry_share160(state, table, e);
  return share;
}

inline double expected_quantity_per_open160(
    const State160& state, const Table160& table,
    std::size_t entry_index) {
  if (table.rolls <= 0 ||
      entry_index >= table.entries.size())
    return 0.0;
  return static_cast<double>(table.rolls) *
         entry_share160(state, table, entry_index) *
         average_quantity160(table.entries[entry_index]);
}

inline double expected_units_per_open160(
    const State160& state, const Table160& table) {
  double total = 0.0;
  for (std::size_t e = 0; e < table.entries.size(); ++e)
    total += expected_quantity_per_open160(state, table, e);
  return total;
}

inline double expected_value_per_open160(
    const State160& state, const Table160& table) {
  double total = 0.0;
  for (std::size_t e = 0; e < table.entries.size(); ++e) {
    const ItemDef160* item =
        state.find_item(table.entries[e].item_id);
    if (item == nullptr || item->value_coins < 0) continue;
    total += expected_quantity_per_open160(state, table, e) *
             static_cast<double>(item->value_coins);
  }
  return total;
}

// The pity entry row, first occurrence, or
// nullptr when no pity item is authored or it
// names no entry of this table (dangling).
inline const Entry160* pity_entry160(const Table160& table) {
  if (table.pity_item_id.empty()) return nullptr;
  for (const Entry160& entry : table.entries)
    if (entry.item_id == table.pity_item_id) return &entry;
  return nullptr;
}

inline double pity_share160(const State160& state,
                            const Table160& table) {
  const Entry160* pity = pity_entry160(table);
  if (pity == nullptr) return 0.0;
  const std::size_t index = static_cast<std::size_t>(
      pity - table.entries.data());
  return entry_share160(state, table, index);
}

// Probability at least one pity entry drop in a
// single open of authored rolls.
inline double pity_open_probability160(
    const State160& state, const Table160& table) {
  if (table.rolls <= 0 || table.pity_threshold <= 0)
    return 0.0;
  const double share = pity_share160(state, table);
  if (share <= 0.0) return 0.0;
  if (share >= 1.0) return 1.0;
  return 1.0 - std::pow(1.0 - share,
                        static_cast<double>(table.rolls));
}

// Expected opens to one pity acquisition,
// guarantee inclusive (see layer note above).
inline double expected_opens_to_pity160(
    const State160& state, const Table160& table) {
  if (table.pity_threshold <= 0) return 0.0;
  const double open_probability =
      pity_open_probability160(state, table);
  const double dry = 1.0 - open_probability;
  if (open_probability <= 0.0)
    return static_cast<double>(table.pity_threshold) + 1.0;
  // sum_{k=0}^{threshold} dry^k, closed form.
  return (1.0 - std::pow(dry, static_cast<double>(
                                  table.pity_threshold) +
                                  1.0)) /
         open_probability;
}

// Expected pity quantity per open under the
// one-acquisition-per-cycle scope stated above.
inline double expected_pity_quantity_per_open160(
    const State160& state, const Table160& table) {
  const Entry160* pity = pity_entry160(table);
  if (pity == nullptr || table.pity_threshold <= 0)
    return 0.0;
  const double opens = expected_opens_to_pity160(state, table);
  if (opens <= 0.0) return 0.0;
  return average_quantity160(*pity) / opens;
}

// Structural validation only. Duplicate ids,
// unknown items, dangling pity references and
// friends are diagnostics (below), not
// structural invalidity, so a diagnostic state
// still validates and round-trips.
inline std::string validate_state160(const State160& state) {
  if (!state.authored_only)
    return detail::err160("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxItems160)
    return detail::err160(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_tables < 1 ||
      state.max_tables > kMaxTables160)
    return detail::err160(
        "MaxTablesInvalid",
        "max_tables=" + std::to_string(state.max_tables));
  if (state.max_entries_per_table < 1 ||
      state.max_entries_per_table >
          kMaxEntriesPerTable160)
    return detail::err160(
        "MaxEntriesInvalid",
        "max_entries_per_table=" +
            std::to_string(state.max_entries_per_table));
  if (state.items.size() > kMaxItems160)
    return detail::err160(
        "ItemCountOverCap",
        "count=" + std::to_string(state.items.size()));
  if (state.tables.size() > kMaxTables160)
    return detail::err160(
        "TableCountOverCap",
        "count=" + std::to_string(state.tables.size()));
  for (const ItemDef160& item : state.items) {
    if (!detail::valid_id160(item.id))
      return detail::err160("ItemIdInvalid",
                            "id=" + item.id);
    if (item.name.size() > kMaxNameLength160 ||
        !detail::control_free160(item.name))
      return detail::err160("ItemNameInvalid",
                            "id=" + item.id);
    if (item.stack_limit > kMaxStackLimit160)
      return detail::err160("StackLimitInvalid",
                            "id=" + item.id);
    if (item.unit_weight_grams < -kMaxUnitWeightGrams160 ||
        item.unit_weight_grams > kMaxUnitWeightGrams160)
      return detail::err160("UnitWeightInvalid",
                            "id=" + item.id);
    if (item.value_coins < -kMaxValueCoins160 ||
        item.value_coins > kMaxValueCoins160)
      return detail::err160("ValueInvalid",
                            "id=" + item.id);
    if (item.description.size() >
            kMaxDescriptionLength160 ||
        !detail::control_free160(item.description))
      return detail::err160("DescriptionInvalid",
                            "id=" + item.id);
  }
  for (const Table160& table : state.tables) {
    if (!detail::valid_id160(table.id))
      return detail::err160("TableIdInvalid",
                            "id=" + table.id);
    if (table.name.size() > kMaxNameLength160 ||
        !detail::control_free160(table.name))
      return detail::err160("TableNameInvalid",
                            "id=" + table.id);
    if (table.rolls < -kMaxRolls160 ||
        table.rolls > kMaxRolls160)
      return detail::err160("RollsInvalid",
                            "id=" + table.id);
    if (table.pity_threshold < -kMaxPityThreshold160 ||
        table.pity_threshold > kMaxPityThreshold160)
      return detail::err160("PityThresholdInvalid",
                            "id=" + table.id);
    if (!table.pity_item_id.empty() &&
        !detail::valid_id160(table.pity_item_id))
      return detail::err160("PityItemIdInvalid",
                            "id=" + table.id + ":pity_item=" +
                                table.pity_item_id);
    if (table.entries.size() > kMaxEntriesPerTable160)
      return detail::err160(
          "EntryCountOverCap",
          "id=" + table.id + ":count=" +
              std::to_string(table.entries.size()));
    for (const Entry160& entry : table.entries) {
      if (!detail::valid_id160(entry.item_id))
        return detail::err160(
            "EntryItemIdInvalid",
            "id=" + table.id + ":item=" + entry.item_id);
      if (entry.weight < -kMaxWeight160 ||
          entry.weight > kMaxWeight160)
        return detail::err160(
            "WeightInvalid",
            "id=" + table.id + ":item=" + entry.item_id);
      if (entry.qty_min < -kMaxQuantity160 ||
          entry.qty_min > kMaxQuantity160 ||
          entry.qty_max < -kMaxQuantity160 ||
          entry.qty_max > kMaxQuantity160)
        return detail::err160(
            "QuantityInvalid",
            "id=" + table.id + ":item=" + entry.item_id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic160 {
  DiagnosticKind160 kind =
      DiagnosticKind160::InvalidWeight;
  std::string subject;    // item/table id
  std::string reference;  // defect field / id named
  std::size_t index = 0;       // row in its table
  std::size_t entry_index = 0; // entry row in its table
  std::string detail;          // full named line
};

namespace detail {
inline Diagnostic160 make_diagnostic160(
    DiagnosticKind160 kind, const std::string& subject,
    const std::string& reference, std::size_t index,
    std::size_t entry_index, const std::string& extra) {
  Diagnostic160 diagnostic;
  diagnostic.kind = kind;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.entry_index = entry_index;
  diagnostic.detail =
      err160(diagnostic_kind_name160(kind),
             "subject=" + subject + ":field=" + reference +
                 ":" + extra);
  return diagnostic;
}
}  // namespace detail

inline std::vector<Diagnostic160> diagnostics160(
    const State160& state) {
  std::vector<Diagnostic160> out;
  if (state.items.size() > state.capacity) {
    out.push_back(detail::make_diagnostic160(
        DiagnosticKind160::CapacityExceeded, "table",
        "capacity", state.items.size(), 0,
        "items=" + std::to_string(state.items.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  if (state.tables.size() > state.max_tables) {
    out.push_back(detail::make_diagnostic160(
        DiagnosticKind160::CapacityExceeded, "tables",
        "max_tables", state.tables.size(), 0,
        "tables=" + std::to_string(state.tables.size()) +
            ":max_tables=" +
            std::to_string(state.max_tables)));
  }
  std::set<std::string> seen_items;
  for (std::size_t i = 0; i < state.items.size(); ++i) {
    const ItemDef160& item = state.items[i];
    if (!seen_items.insert(item.id).second) {
      out.push_back(detail::make_diagnostic160(
          DiagnosticKind160::DuplicateItemId, item.id, "id",
          i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank160(item.name)) {
      out.push_back(detail::make_diagnostic160(
          DiagnosticKind160::EmptyItemName, item.id, "name",
          i, 0, "name=empty"));
    }
    if (item.value_coins < 0) {
      out.push_back(detail::make_diagnostic160(
          DiagnosticKind160::InvalidItemValue, item.id,
          "value_coins", i, 0,
          "value_coins=" + std::to_string(item.value_coins)));
    }
  }
  std::set<std::string> seen_tables;
  for (std::size_t i = 0; i < state.tables.size(); ++i) {
    const Table160& table = state.tables[i];
    if (!seen_tables.insert(table.id).second) {
      out.push_back(detail::make_diagnostic160(
          DiagnosticKind160::DuplicateTableId, table.id,
          "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (table.entries.size() >
        state.max_entries_per_table) {
      out.push_back(detail::make_diagnostic160(
          DiagnosticKind160::CapacityExceeded, table.id,
          "entries", i, table.entries.size(),
          "entries=" +
              std::to_string(table.entries.size()) +
              ":max_entries_per_table=" +
              std::to_string(state.max_entries_per_table)));
    }
    if (detail::blank160(table.name)) {
      out.push_back(detail::make_diagnostic160(
          DiagnosticKind160::EmptyTableName, table.id,
          "name", i, table.entries.size(), "name=empty"));
    }
    if (table.entries.empty()) {
      out.push_back(detail::make_diagnostic160(
          DiagnosticKind160::EmptyEntries, table.id,
          "entries", i, 0, "entries=0"));
    }
    if (table.rolls <= 0) {
      out.push_back(detail::make_diagnostic160(
          DiagnosticKind160::InvalidRolls, table.id,
          "rolls", i, table.entries.size(),
          "rolls=" + std::to_string(table.rolls)));
    }
    std::set<std::string> seen_entries;
    for (std::size_t e = 0; e < table.entries.size(); ++e) {
      const Entry160& entry = table.entries[e];
      if (!seen_entries.insert(entry.item_id).second) {
        out.push_back(detail::make_diagnostic160(
            DiagnosticKind160::DuplicateEntry, table.id,
            "entry:" + entry.item_id, i, e,
            "entry=" + std::to_string(e) + ":weight=" +
                std::to_string(entry.weight)));
        continue;  // duplicate entries not re-diagnosed
      }
      if (state.find_item(entry.item_id) == nullptr) {
        out.push_back(detail::make_diagnostic160(
            DiagnosticKind160::UnknownItem, table.id,
            "entry:" + entry.item_id, i, e,
            "entry=" + std::to_string(e) +
                ":item=unknown:weight=" +
                std::to_string(entry.weight)));
      }
      if (entry.weight <= 0) {
        out.push_back(detail::make_diagnostic160(
            DiagnosticKind160::InvalidWeight, table.id,
            "weight:" + entry.item_id, i, e,
            "entry=" + std::to_string(e) + ":weight=" +
                std::to_string(entry.weight)));
      }
      if (!detail::quantity_range_valid160(entry)) {
        out.push_back(detail::make_diagnostic160(
            DiagnosticKind160::InvalidQuantityRange,
            table.id, "quantity_range:" + entry.item_id, i,
            e,
            "entry=" + std::to_string(e) + ":qty_min=" +
                std::to_string(entry.qty_min) +
                ":qty_max=" + std::to_string(entry.qty_max)));
      }
    }
    if (table.pity_threshold < 0) {
      out.push_back(detail::make_diagnostic160(
          DiagnosticKind160::PityThresholdInvalid, table.id,
          "pity_threshold", i, table.entries.size(),
          "pity_threshold=" +
              std::to_string(table.pity_threshold)));
    } else if (table.pity_threshold > 0 &&
               table.pity_item_id.empty()) {
      out.push_back(detail::make_diagnostic160(
          DiagnosticKind160::PityEntryMissing, table.id,
          "pity_item", i, table.entries.size(),
          "pity_threshold=" +
              std::to_string(table.pity_threshold) +
              ":pity_item=empty"));
    } else if (table.pity_threshold > 0 &&
               pity_entry160(table) == nullptr) {
      out.push_back(detail::make_diagnostic160(
          DiagnosticKind160::PityEntryDangling, table.id,
          "pity_item:" + table.pity_item_id, i,
          table.entries.size(),
          "pity_threshold=" +
              std::to_string(table.pity_threshold) +
              ":pity_item=" + table.pity_item_id +
              ":not_an_entry"));
    } else if (table.pity_threshold == 0 &&
               !table.pity_item_id.empty()) {
      out.push_back(detail::make_diagnostic160(
          DiagnosticKind160::PityEntryWithoutThreshold,
          table.id, "pity_item:" + table.pity_item_id, i,
          table.entries.size(),
          "pity_threshold=0:pity_item=" +
              table.pity_item_id));
    }
  }
  return out;
}

inline std::size_t diagnostic_count160(
    const State160& state) {
  return diagnostics160(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A table
// total is withheld by name when a diagnostic
// makes it untrustworthy (duplicate row, empty
// entries, invalid rolls, unknown or duplicate
// entry, invalid weight, invalid quantity
// range, entries over the authored bound, or a
// referenced item definition that is duplicated
// or negatively valued); it is never guessed.
// Empty names and the pity diagnostics do not
// withhold a total; they withhold the pity
// figures, which are also withheld by name when
// no pity is authored (NoPityAuthored, an
// authored state, not a diagnostic).
struct TableEvaluation160 {
  std::string table_id;
  bool known = false;
  bool withheld = true;
  std::size_t entry_count = 0;
  std::int64_t rolls = 0;
  std::int64_t total_weight = 0;  // known
  double expected_units = 0.0;    // per open, known
  double expected_value = 0.0;    // per open, known
  std::int64_t pity_threshold = 0;
  std::string pity_item_id;
  bool pity_withheld = true;
  double pity_share = 0.0;
  double pity_open_probability = 0.0;
  double expected_opens_to_pity = 0.0;
  double expected_pity_quantity = 0.0;  // per open
  std::string status;       // ok / named withheld reason
  std::string pity_status;  // ok / named withheld reason
};

inline TableEvaluation160 evaluate_table160(
    const State160& state, const std::string& table_id) {
  TableEvaluation160 evaluation;
  evaluation.table_id = table_id;
  const Table160* table = state.find_table(table_id);
  if (table == nullptr) {
    evaluation.status = detail::err160(
        "EvaluationWithheld",
        "table=" + table_id + ":reason=UnknownTable");
    evaluation.pity_status = evaluation.status;
    return evaluation;
  }
  evaluation.known = true;
  evaluation.entry_count = table->entries.size();
  evaluation.rolls = table->rolls;
  evaluation.total_weight = total_weight160(state, *table);
  evaluation.expected_units =
      expected_units_per_open160(state, *table);
  evaluation.expected_value =
      expected_value_per_open160(state, *table);
  evaluation.pity_threshold = table->pity_threshold;
  evaluation.pity_item_id = table->pity_item_id;
  evaluation.pity_share = pity_share160(state, *table);
  evaluation.pity_open_probability =
      pity_open_probability160(state, *table);
  evaluation.expected_opens_to_pity =
      expected_opens_to_pity160(state, *table);
  evaluation.expected_pity_quantity =
      expected_pity_quantity_per_open160(state, *table);
  std::string withheld_reason;
  std::string pity_reason;
  std::size_t table_rows = 0;
  for (const Table160& row : state.tables)
    if (row.id == table_id) ++table_rows;
  if (table_rows > 1) withheld_reason = "DuplicateTableId";
  if (withheld_reason.empty()) {
    for (const Diagnostic160& diagnostic :
         diagnostics160(state)) {
      if (diagnostic.subject == table_id) {
        switch (diagnostic.kind) {
          case DiagnosticKind160::EmptyEntries:
          case DiagnosticKind160::InvalidRolls:
          case DiagnosticKind160::UnknownItem:
          case DiagnosticKind160::DuplicateEntry:
          case DiagnosticKind160::InvalidWeight:
          case DiagnosticKind160::InvalidQuantityRange:
          case DiagnosticKind160::CapacityExceeded:
            if (withheld_reason.empty())
              withheld_reason =
                  diagnostic_kind_name160(diagnostic.kind);
            break;
          case DiagnosticKind160::PityThresholdInvalid:
          case DiagnosticKind160::PityEntryMissing:
          case DiagnosticKind160::PityEntryDangling:
          case DiagnosticKind160::PityEntryWithoutThreshold:
            if (pity_reason.empty())
              pity_reason =
                  diagnostic_kind_name160(diagnostic.kind);
            break;
          default:
            break;
        }
      } else {
        // A referenced item definition that is
        // duplicated or negatively valued
        // withholds every table referencing it.
        bool referenced = false;
        for (const Entry160& entry : table->entries)
          if (entry.item_id == diagnostic.subject)
            referenced = true;
        if (!referenced) continue;
        switch (diagnostic.kind) {
          case DiagnosticKind160::DuplicateItemId:
          case DiagnosticKind160::InvalidItemValue:
            if (withheld_reason.empty())
              withheld_reason =
                  diagnostic_kind_name160(diagnostic.kind);
            break;
          default:
            break;
        }
      }
    }
  }
  if (!withheld_reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err160(
        "EvaluationWithheld",
        "table=" + table_id + ":reason=" + withheld_reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  if (pity_reason.empty() && table->pity_threshold == 0)
    pity_reason = "NoPityAuthored";
  if (pity_reason.empty() && evaluation.withheld)
    pity_reason = withheld_reason;
  if (!pity_reason.empty()) {
    evaluation.pity_withheld = true;
    evaluation.pity_status = detail::err160(
        "PityWithheld",
        "table=" + table_id + ":reason=" + pity_reason);
  } else {
    evaluation.pity_withheld = false;
    evaluation.pity_status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct ItemRow160 {
  std::string item_id;
  std::string name;
  std::string category;
  std::string rarity;
  std::int64_t value_coins = 0;
  std::uint64_t tables = 0;  // distinct tables
  double expected_units = 0.0;  // per open, known
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<ItemRow160> item_rows160(
    const State160& state) {
  const std::vector<Diagnostic160> diagnostics =
      diagnostics160(state);
  std::map<std::string, std::uint64_t> tables;
  std::map<std::string, double> expected_units;
  std::set<std::string> seen_tables;
  for (const Table160& table : state.tables) {
    if (!seen_tables.insert(table.id).second) continue;
    std::set<std::string> seen_entries;
    for (std::size_t e = 0; e < table.entries.size(); ++e) {
      const Entry160& entry = table.entries[e];
      if (!seen_entries.insert(entry.item_id).second)
        continue;
      ++tables[entry.item_id];
      expected_units[entry.item_id] +=
          expected_quantity_per_open160(state, table, e);
    }
  }
  std::vector<ItemRow160> rows;
  std::set<std::string> seen_items;
  for (std::size_t i = 0; i < state.items.size(); ++i) {
    const ItemDef160& item = state.items[i];
    ItemRow160 row;
    row.item_id = item.id;
    row.name = item.name;
    row.category =
        inventory155::category_name155(item.category);
    row.rarity = inventory155::rarity_name155(item.rarity);
    row.value_coins = item.value_coins;
    const auto found_tables = tables.find(item.id);
    row.tables = found_tables == tables.end()
                     ? 0
                     : found_tables->second;
    const auto found_units = expected_units.find(item.id);
    row.expected_units = found_units == expected_units.end()
                             ? 0.0
                             : found_units->second;
    row.status = "ok";
    for (const Diagnostic160& diagnostic : diagnostics) {
      if (diagnostic.subject == item.id &&
          diagnostic.index == i &&
          (diagnostic.kind ==
               DiagnosticKind160::DuplicateItemId ||
           diagnostic.kind ==
               DiagnosticKind160::EmptyItemName ||
           diagnostic.kind ==
               DiagnosticKind160::InvalidItemValue)) {
        row.status =
            diagnostic_kind_name160(diagnostic.kind);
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

struct EntryRow160 {
  std::string table_id;
  std::size_t entry_index = 0;
  std::string item_id;
  std::string item_name;  // empty when unknown
  std::int64_t weight = 0;
  double share = 0.0;  // known weight share
  std::int64_t qty_min = 0;
  std::int64_t qty_max = 0;
  std::string tier;
  double expected_units = 0.0;  // per open, known
  double expected_value = 0.0;  // per open, known
  bool pity_entry = false;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<EntryRow160> entry_rows160(
    const State160& state) {
  const std::vector<Diagnostic160> diagnostics =
      diagnostics160(state);
  std::vector<EntryRow160> rows;
  std::set<std::string> seen_tables;
  for (std::size_t i = 0; i < state.tables.size(); ++i) {
    const Table160& table = state.tables[i];
    const bool duplicate_table =
        !seen_tables.insert(table.id).second;
    for (std::size_t e = 0; e < table.entries.size(); ++e) {
      const Entry160& entry = table.entries[e];
      const ItemDef160* item = state.find_item(entry.item_id);
      EntryRow160 row;
      row.table_id = table.id;
      row.entry_index = e;
      row.item_id = entry.item_id;
      if (item != nullptr) row.item_name = item->name;
      row.weight = entry.weight;
      row.share = entry_share160(state, table, e);
      row.qty_min = entry.qty_min;
      row.qty_max = entry.qty_max;
      row.tier = tier_name160(entry.tier);
      row.expected_units =
          expected_quantity_per_open160(state, table, e);
      row.expected_value =
          item != nullptr && item->value_coins > 0
              ? row.expected_units *
                    static_cast<double>(item->value_coins)
              : 0.0;
      row.pity_entry = !table.pity_item_id.empty() &&
                       table.pity_item_id == entry.item_id;
      row.status = "ok";
      for (const Diagnostic160& diagnostic : diagnostics) {
        if (diagnostic.index != i ||
            diagnostic.subject != table.id ||
            diagnostic.entry_index != e)
          continue;
        switch (diagnostic.kind) {
          case DiagnosticKind160::UnknownItem:
          case DiagnosticKind160::DuplicateEntry:
          case DiagnosticKind160::InvalidWeight:
          case DiagnosticKind160::InvalidQuantityRange:
            row.status =
                diagnostic_kind_name160(diagnostic.kind);
            break;
          default:
            break;
        }
        if (row.status != "ok") break;
      }
      if (duplicate_table && row.status == "ok")
        row.status = "DuplicateTableId";
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary160 {
  std::size_t item_count = 0;
  std::size_t distinct_item_count = 0;
  std::size_t table_count = 0;
  std::size_t distinct_table_count = 0;
  std::size_t entry_count = 0;  // distinct tables
  double total_expected_units = 0.0;  // per open, known
  double total_expected_value = 0.0;  // per open, known
  std::size_t withheld_table_count = 0;
  std::size_t pity_withheld_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t definition_count = 0;
  std::size_t reference_count = 0;
  std::size_t pity_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary160 summary160(const State160& state) {
  Summary160 summary;
  summary.item_count = state.items.size();
  summary.table_count = state.tables.size();
  std::set<std::string> seen_items;
  for (const ItemDef160& item : state.items)
    if (seen_items.insert(item.id).second)
      ++summary.distinct_item_count;
  std::set<std::string> seen_tables;
  for (const Table160& table : state.tables) {
    if (!seen_tables.insert(table.id).second) continue;
    ++summary.distinct_table_count;
    summary.entry_count += table.entries.size();
    summary.total_expected_units +=
        expected_units_per_open160(state, table);
    summary.total_expected_value +=
        expected_value_per_open160(state, table);
    const TableEvaluation160 evaluation =
        evaluate_table160(state, table.id);
    if (evaluation.withheld) ++summary.withheld_table_count;
    if (evaluation.pity_withheld)
      ++summary.pity_withheld_count;
  }
  const std::vector<Diagnostic160> diagnostics =
      diagnostics160(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic160& diagnostic : diagnostics) {
    switch (diagnostic.kind) {
      case DiagnosticKind160::EmptyItemName:
      case DiagnosticKind160::EmptyTableName:
      case DiagnosticKind160::InvalidItemValue:
      case DiagnosticKind160::InvalidRolls:
        ++summary.definition_count;
        break;
      case DiagnosticKind160::EmptyEntries:
      case DiagnosticKind160::UnknownItem:
      case DiagnosticKind160::DuplicateEntry:
      case DiagnosticKind160::InvalidWeight:
      case DiagnosticKind160::InvalidQuantityRange:
        ++summary.reference_count;
        break;
      case DiagnosticKind160::PityThresholdInvalid:
      case DiagnosticKind160::PityEntryMissing:
      case DiagnosticKind160::PityEntryDangling:
      case DiagnosticKind160::PityEntryWithoutThreshold:
        ++summary.pity_count;
        break;
      case DiagnosticKind160::CapacityExceeded:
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
// Six item definitions, five table rows / four
// distinct, exactly six diagnostics: goblin_cache
// references an unknown mystery_relic entry;
// boss_chest authors its potion quantity range
// as 0-1; herb_patch (no pity authored,
// legitimate) repeats its herb entry;
// shrine_offering authors zero rolls and a pity
// threshold naming gem, which is not an entry of
// that table (dangling); a duplicate goblin_cache
// row stands last. Every distinct table total is
// withheld by name while the diagnostics stand.
// Healing removes the unknown entry, authors
// placeholder potion range 1-1, removes the
// duplicate entry, authors placeholder one roll,
// reassigns the dangling pity entry to potion
// (the shrine table's only entry, disclosed) and
// drops the duplicate table: summary ok, four
// tables, nine entries, known expected units per
// open 22.7500 and expected value per open
// 228.4000 (goblin_cache 15.1500 units / 89.7000
// value at 3 rolls with gem pity at threshold
// 10, boss_chest 4.3000 / 71.0000 at 2 rolls
// with iron_ingot pity at threshold 5,
// herb_patch 2.3000 / 17.7000 at 1 roll with no
// pity authored, shrine_offering 1.0000 /
// 50.0000 at 1 roll with potion pity at
// threshold 3).
inline State160 make_demo_state160() {
  State160 state;
  state.capacity = 64;
  state.max_tables = 32;
  state.max_entries_per_table = 32;
  state.items.push_back(make_item160(
      "copper_coin", "Copper coin", Category160::Misc,
      Rarity160::Common, 999, 5, 1,
      "A worn copper coin."));
  state.items.push_back(make_item160(
      "iron_ore", "Iron ore", Category160::Material,
      Rarity160::Common, 20, 1500, 8,
      "Rust-red ore from a shallow seam."));
  state.items.push_back(make_item160(
      "herb", "Herb", Category160::Material,
      Rarity160::Common, 50, 40, 12,
      "A bitter field herb."));
  state.items.push_back(make_item160(
      "iron_ingot", "Iron ingot", Category160::Material,
      Rarity160::Uncommon, 10, 2000, 30,
      "A plain smelted ingot."));
  state.items.push_back(make_item160(
      "potion", "Potion", Category160::Consumable,
      Rarity160::Common, 20, 300, 50,
      "Restores health when used."));
  state.items.push_back(make_item160(
      "gem", "Gem", Category160::Misc, Rarity160::Rare, 5,
      60, 200, "A cut gem that catches the light."));

  Table160 goblin = make_table160(
      "goblin_cache", "Goblin cache", 3, 10, "gem");
  goblin.entries.push_back(make_entry160(
      "copper_coin", 60, 5, 10, Tier160::Common));
  goblin.entries.push_back(
      make_entry160("herb", 30, 1, 2, Tier160::Common));
  goblin.entries.push_back(
      make_entry160("gem", 10, 1, 1, Tier160::Rare));
  goblin.entries.push_back(make_entry160(
      "mystery_relic", 5, 1, 1, Tier160::Epic));

  Table160 boss = make_table160(
      "boss_chest", "Boss chest", 2, 5, "iron_ingot");
  boss.entries.push_back(make_entry160(
      "iron_ore", 50, 2, 4, Tier160::Common));
  boss.entries.push_back(make_entry160(
      "iron_ingot", 30, 1, 2, Tier160::Uncommon));
  boss.entries.push_back(
      make_entry160("potion", 20, 0, 1, Tier160::Common));

  Table160 herb_patch =
      make_table160("herb_patch", "Herb patch", 1, 0, "");
  herb_patch.entries.push_back(
      make_entry160("herb", 70, 1, 3, Tier160::Common));
  herb_patch.entries.push_back(make_entry160(
      "copper_coin", 30, 1, 5, Tier160::Common));
  herb_patch.entries.push_back(
      make_entry160("herb", 10, 1, 1, Tier160::Common));

  Table160 shrine = make_table160(
      "shrine_offering", "Shrine offering", 0, 3, "gem");
  shrine.entries.push_back(make_entry160(
      "potion", 10, 1, 1, Tier160::Uncommon));

  state.tables.push_back(goblin);
  state.tables.push_back(boss);
  state.tables.push_back(herb_patch);
  state.tables.push_back(shrine);
  state.tables.push_back(goblin);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte160(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text160(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (safe_byte160(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text160(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte160(static_cast<unsigned char>(c)))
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
    if (safe_byte160(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines160(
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
inline std::vector<std::string> split_fields160(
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
inline bool field_value160(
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
inline bool parse_u64_160(const std::string& text,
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
inline bool parse_i64_160(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_160(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag160(const std::string& text,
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
inline std::string malformed160(const std::string& where) {
  return err160("Malformed", where);
}
inline bool tier_from160(const std::string& name,
                         Tier160* out) {
  if (name == "common") {
    *out = Tier160::Common;
    return true;
  }
  if (name == "uncommon") {
    *out = Tier160::Uncommon;
    return true;
  }
  if (name == "rare") {
    *out = Tier160::Rare;
    return true;
  }
  if (name == "epic") {
    *out = Tier160::Epic;
    return true;
  }
  if (name == "legendary") {
    *out = Tier160::Legendary;
    return true;
  }
  return false;
}
inline bool category_from160(const std::string& name,
                             Category160* out) {
  if (name == "consumable") {
    *out = Category160::Consumable;
    return true;
  }
  if (name == "equipment") {
    *out = Category160::Equipment;
    return true;
  }
  if (name == "material") {
    *out = Category160::Material;
    return true;
  }
  if (name == "quest") {
    *out = Category160::Quest;
    return true;
  }
  if (name == "misc") {
    *out = Category160::Misc;
    return true;
  }
  return false;
}
inline bool rarity_from160(const std::string& name,
                           Rarity160* out) {
  if (name == "common") {
    *out = Rarity160::Common;
    return true;
  }
  if (name == "uncommon") {
    *out = Rarity160::Uncommon;
    return true;
  }
  if (name == "rare") {
    *out = Rarity160::Rare;
    return true;
  }
  if (name == "epic") {
    *out = Rarity160::Epic;
    return true;
  }
  if (name == "legendary") {
    *out = Rarity160::Legendary;
    return true;
  }
  return false;
}
}  // namespace detail

inline std::string serialize160(const State160& state) {
  std::string out = "weftforge-loot160 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_tables=" + std::to_string(state.max_tables);
  out += " max_entries_per_table=" +
         std::to_string(state.max_entries_per_table);
  out += "\n";
  out += "items count=" + std::to_string(state.items.size()) +
         "\n";
  for (const ItemDef160& item : state.items) {
    out += "item id=" + item.id;
    out += " name=" + detail::encode_text160(item.name);
    out += " category=";
    out += inventory155::category_name155(item.category);
    out += " rarity=";
    out += inventory155::rarity_name155(item.rarity);
    out += " stack_limit=" + std::to_string(item.stack_limit);
    out += " unit_weight_grams=" +
           std::to_string(item.unit_weight_grams);
    out += " value_coins=" + std::to_string(item.value_coins);
    out += " description=" +
           detail::encode_text160(item.description);
    out += "\n";
  }
  out += "tables count=" +
         std::to_string(state.tables.size()) + "\n";
  for (const Table160& table : state.tables) {
    out += "table id=" + table.id;
    out += " name=" + detail::encode_text160(table.name);
    out += " rolls=" + std::to_string(table.rolls);
    out += " pity_threshold=" +
           std::to_string(table.pity_threshold);
    out += " pity_item=" + table.pity_item_id;
    out += " entries=" + std::to_string(table.entries.size());
    out += "\n";
    for (const Entry160& entry : table.entries) {
      out += "entry item=" + entry.item_id;
      out += " weight=" + std::to_string(entry.weight);
      out += " qty_min=" + std::to_string(entry.qty_min);
      out += " qty_max=" + std::to_string(entry.qty_max);
      out += " tier=";
      out += tier_name160(entry.tier);
      out += "\n";
    }
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, unknown items, dangling
// pity references) round-trip as diagnostics.
inline std::string deserialize160(const std::string& text,
                                  State160* target) {
  if (target == nullptr)
    return detail::err160("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines160(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-loot160 1")
    return detail::malformed160("header");
  State160 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields160(next());
    std::string authored;
    std::string capacity;
    std::string max_tables;
    std::string max_entries;
    if (fields.size() != 5 || fields[0] != "settings" ||
        !detail::field_value160(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value160(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value160(fields, 3, "max_tables",
                                &max_tables) ||
        !detail::field_value160(fields, 4,
                                "max_entries_per_table",
                                &max_entries))
      return detail::malformed160("settings");
    bool authored_only = false;
    if (!detail::parse_flag160(authored, &authored_only))
      return detail::malformed160("settings_authored_only");
    if (!authored_only)
      return detail::err160("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_160(capacity, &parsed) ||
        parsed > kMaxItems160)
      return detail::malformed160("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_160(max_tables, &parsed) ||
        parsed > kMaxTables160)
      return detail::malformed160("settings_max_tables");
    candidate.max_tables = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_160(max_entries, &parsed) ||
        parsed > kMaxEntriesPerTable160)
      return detail::malformed160("settings_max_entries");
    candidate.max_entries_per_table =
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
      return detail::malformed160(
          std::string(where) + "_count_line");
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_160(line.substr(head.size()),
                               &parsed))
      return detail::malformed160(
          std::string(where) + "_count_number");
    if (parsed > cap)
      return detail::malformed160(
          std::string(where) + "_count_range");
    *count = static_cast<std::size_t>(parsed);
    return "";
  };
  std::size_t item_count = 0;
  {
    const std::string error = count_line(
        "items count=", kMaxItems160, "items", &item_count);
    if (!error.empty()) return error;
  }
  for (std::size_t i = 0; i < item_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields160(next());
    if (fields.size() != 9 || fields[0] != "item")
      return detail::malformed160("item_shape");
    ItemDef160 item;
    std::string value;
    if (!detail::field_value160(fields, 1, "id", &item.id))
      return detail::malformed160("item_id_field");
    if (!detail::field_value160(fields, 2, "name", &value) ||
        !detail::decode_text160(value, &item.name))
      return detail::malformed160("item_name_escape");
    if (!detail::field_value160(fields, 3, "category",
                                &value) ||
        !detail::category_from160(value, &item.category))
      return detail::malformed160("item_category");
    if (!detail::field_value160(fields, 4, "rarity",
                                &value) ||
        !detail::rarity_from160(value, &item.rarity))
      return detail::malformed160("item_rarity");
    std::uint64_t parsed = 0;
    if (!detail::field_value160(fields, 5, "stack_limit",
                                &value) ||
        !detail::parse_u64_160(value, &parsed) ||
        parsed > kMaxStackLimit160)
      return detail::malformed160("item_stack_limit");
    item.stack_limit = static_cast<std::uint32_t>(parsed);
    if (!detail::field_value160(fields, 6,
                                "unit_weight_grams",
                                &value) ||
        !detail::parse_i64_160(value,
                               &item.unit_weight_grams))
      return detail::malformed160("item_unit_weight_grams");
    if (!detail::field_value160(fields, 7, "value_coins",
                                &value) ||
        !detail::parse_i64_160(value, &item.value_coins))
      return detail::malformed160("item_value_coins");
    if (!detail::field_value160(fields, 8, "description",
                                &value) ||
        !detail::decode_text160(value, &item.description))
      return detail::malformed160("item_description_escape");
    candidate.items.push_back(item);
  }
  std::size_t table_count = 0;
  {
    const std::string error = count_line(
        "tables count=", kMaxTables160, "tables",
        &table_count);
    if (!error.empty()) return error;
  }
  for (std::size_t i = 0; i < table_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields160(next());
    if (fields.size() != 7 || fields[0] != "table")
      return detail::malformed160("table_shape");
    Table160 table;
    std::string value;
    if (!detail::field_value160(fields, 1, "id", &table.id))
      return detail::malformed160("table_id_field");
    if (!detail::field_value160(fields, 2, "name", &value) ||
        !detail::decode_text160(value, &table.name))
      return detail::malformed160("table_name_escape");
    if (!detail::field_value160(fields, 3, "rolls",
                                &value) ||
        !detail::parse_i64_160(value, &table.rolls))
      return detail::malformed160("table_rolls");
    if (!detail::field_value160(fields, 4, "pity_threshold",
                                &value) ||
        !detail::parse_i64_160(value, &table.pity_threshold))
      return detail::malformed160("table_pity_threshold");
    if (!detail::field_value160(fields, 5, "pity_item",
                                &table.pity_item_id))
      return detail::malformed160("table_pity_item_field");
    std::uint64_t entry_count = 0;
    if (!detail::field_value160(fields, 6, "entries",
                                &value) ||
        !detail::parse_u64_160(value, &entry_count) ||
        entry_count > kMaxEntriesPerTable160)
      return detail::malformed160("table_entries_count");
    for (std::uint64_t e = 0; e < entry_count; ++e) {
      const std::vector<std::string> entry_fields =
          detail::split_fields160(next());
      if (entry_fields.size() != 6 ||
          entry_fields[0] != "entry")
        return detail::malformed160("entry_shape");
      Entry160 entry;
      if (!detail::field_value160(entry_fields, 1, "item",
                                  &entry.item_id))
        return detail::malformed160("entry_item_field");
      if (!detail::field_value160(entry_fields, 2, "weight",
                                  &value) ||
          !detail::parse_i64_160(value, &entry.weight))
        return detail::malformed160("entry_weight");
      if (!detail::field_value160(entry_fields, 3, "qty_min",
                                  &value) ||
          !detail::parse_i64_160(value, &entry.qty_min))
        return detail::malformed160("entry_qty_min");
      if (!detail::field_value160(entry_fields, 4, "qty_max",
                                  &value) ||
          !detail::parse_i64_160(value, &entry.qty_max))
        return detail::malformed160("entry_qty_max");
      if (!detail::field_value160(entry_fields, 5, "tier",
                                  &value) ||
          !detail::tier_from160(value, &entry.tier))
        return detail::malformed160("entry_tier");
      table.entries.push_back(entry);
    }
    candidate.tables.push_back(table);
  }
  if (next() != "end")
    return detail::malformed160("missing_end");
  if (at != lines.size())
    return detail::malformed160("trailing");
  const std::string error = validate_state160(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity160(
    const Diagnostic160& diagnostic) {
  return std::string(
             diagnostic_kind_name160(diagnostic.kind)) +
         "|" + diagnostic.subject + "|" +
         diagnostic.reference;
}
inline std::string commit160(State160* state,
                             State160 candidate) {
  const std::string error = validate_state160(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic160& diagnostic :
       diagnostics160(*state))
    ++before[diagnostic_identity160(diagnostic)];
  for (const Diagnostic160& diagnostic :
       diagnostics160(candidate)) {
    const std::string identity =
        diagnostic_identity160(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err160("EditCreatesDiagnostic",
                    diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline ItemDef160* mutable_item160(State160* state,
                                   const std::string& id) {
  for (ItemDef160& item : state->items)
    if (item.id == id) return &item;
  return nullptr;
}
inline Table160* mutable_table160(State160* state,
                                  const std::string& id) {
  for (Table160& table : state->tables)
    if (table.id == id) return &table;
  return nullptr;
}
inline std::string item_unknown160(const std::string& id) {
  return err160("ItemUnknown", "item=" + id);
}
inline std::string table_unknown160(const std::string& id) {
  return err160("TableUnknown", "table=" + id);
}
inline std::string entry_unknown160(
    const std::string& table_id, std::size_t entry) {
  return err160("EntryUnknown",
                "table=" + table_id + ":entry=" +
                    std::to_string(entry));
}
}  // namespace detail

inline std::string add_item160(State160* state,
                               const ItemDef160& item) {
  if (state == nullptr)
    return detail::err160("NullTarget", "add_item");
  State160 candidate = *state;
  candidate.items.push_back(item);
  return detail::commit160(state, std::move(candidate));
}

inline std::string remove_item160(State160* state,
                                  const std::string& id) {
  if (state == nullptr)
    return detail::err160("NullTarget", "remove_item");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown160(id);
  State160 candidate = *state;
  candidate.items.erase(
      std::remove_if(candidate.items.begin(),
                     candidate.items.end(),
                     [&id](const ItemDef160& item) {
                       return item.id == id;
                     }),
      candidate.items.end());
  return detail::commit160(state, std::move(candidate));
}

inline std::string rename_item_id160(
    State160* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err160("NullTarget", "rename_item_id");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown160(id);
  State160 candidate = *state;
  for (ItemDef160& item : candidate.items)
    if (item.id == id) item.id = new_id;
  for (Table160& table : candidate.tables) {
    for (Entry160& entry : table.entries)
      if (entry.item_id == id) entry.item_id = new_id;
    if (table.pity_item_id == id)
      table.pity_item_id = new_id;
  }
  return detail::commit160(state, std::move(candidate));
}

inline std::string set_item_name160(State160* state,
                                    const std::string& id,
                                    const std::string& name) {
  if (state == nullptr)
    return detail::err160("NullTarget", "set_item_name");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown160(id);
  State160 candidate = *state;
  detail::mutable_item160(&candidate, id)->name = name;
  return detail::commit160(state, std::move(candidate));
}

inline std::string set_item_category160(
    State160* state, const std::string& id,
    Category160 category) {
  if (state == nullptr)
    return detail::err160("NullTarget", "set_item_category");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown160(id);
  State160 candidate = *state;
  detail::mutable_item160(&candidate, id)->category =
      category;
  return detail::commit160(state, std::move(candidate));
}

inline std::string set_item_rarity160(State160* state,
                                      const std::string& id,
                                      Rarity160 rarity) {
  if (state == nullptr)
    return detail::err160("NullTarget", "set_item_rarity");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown160(id);
  State160 candidate = *state;
  detail::mutable_item160(&candidate, id)->rarity = rarity;
  return detail::commit160(state, std::move(candidate));
}

inline std::string set_item_stack_limit160(
    State160* state, const std::string& id,
    std::uint32_t stack_limit) {
  if (state == nullptr)
    return detail::err160("NullTarget",
                          "set_item_stack_limit");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown160(id);
  State160 candidate = *state;
  detail::mutable_item160(&candidate, id)->stack_limit =
      stack_limit;
  return detail::commit160(state, std::move(candidate));
}

inline std::string set_item_unit_weight160(
    State160* state, const std::string& id,
    std::int64_t unit_weight_grams) {
  if (state == nullptr)
    return detail::err160("NullTarget",
                          "set_item_unit_weight");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown160(id);
  State160 candidate = *state;
  detail::mutable_item160(&candidate, id)
      ->unit_weight_grams = unit_weight_grams;
  return detail::commit160(state, std::move(candidate));
}

inline std::string set_item_value160(
    State160* state, const std::string& id,
    std::int64_t value_coins) {
  if (state == nullptr)
    return detail::err160("NullTarget", "set_item_value");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown160(id);
  State160 candidate = *state;
  detail::mutable_item160(&candidate, id)->value_coins =
      value_coins;
  return detail::commit160(state, std::move(candidate));
}

inline std::string set_item_description160(
    State160* state, const std::string& id,
    const std::string& description) {
  if (state == nullptr)
    return detail::err160("NullTarget",
                          "set_item_description");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown160(id);
  State160 candidate = *state;
  detail::mutable_item160(&candidate, id)->description =
      description;
  return detail::commit160(state, std::move(candidate));
}

inline std::string add_table160(State160* state,
                                const Table160& table) {
  if (state == nullptr)
    return detail::err160("NullTarget", "add_table");
  State160 candidate = *state;
  candidate.tables.push_back(table);
  return detail::commit160(state, std::move(candidate));
}

inline std::string remove_table160(State160* state,
                                   const std::string& id) {
  if (state == nullptr)
    return detail::err160("NullTarget", "remove_table");
  if (state->find_table(id) == nullptr)
    return detail::table_unknown160(id);
  State160 candidate = *state;
  candidate.tables.erase(
      std::remove_if(candidate.tables.begin(),
                     candidate.tables.end(),
                     [&id](const Table160& table) {
                       return table.id == id;
                     }),
      candidate.tables.end());
  return detail::commit160(state, std::move(candidate));
}

inline std::string rename_table_id160(
    State160* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err160("NullTarget", "rename_table_id");
  if (state->find_table(id) == nullptr)
    return detail::table_unknown160(id);
  State160 candidate = *state;
  for (Table160& table : candidate.tables)
    if (table.id == id) table.id = new_id;
  return detail::commit160(state, std::move(candidate));
}

inline std::string set_table_name160(State160* state,
                                     const std::string& id,
                                     const std::string& name) {
  if (state == nullptr)
    return detail::err160("NullTarget", "set_table_name");
  if (state->find_table(id) == nullptr)
    return detail::table_unknown160(id);
  State160 candidate = *state;
  detail::mutable_table160(&candidate, id)->name = name;
  return detail::commit160(state, std::move(candidate));
}

inline std::string set_table_rolls160(State160* state,
                                      const std::string& id,
                                      std::int64_t rolls) {
  if (state == nullptr)
    return detail::err160("NullTarget", "set_table_rolls");
  if (state->find_table(id) == nullptr)
    return detail::table_unknown160(id);
  State160 candidate = *state;
  detail::mutable_table160(&candidate, id)->rolls = rolls;
  return detail::commit160(state, std::move(candidate));
}

// Author pity threshold and pity entry in one
// transaction, so moving between no pity and an
// authored pity never creates an intermediate
// diagnostic.
inline std::string set_pity160(
    State160* state, const std::string& id,
    std::int64_t pity_threshold,
    const std::string& pity_item_id) {
  if (state == nullptr)
    return detail::err160("NullTarget", "set_pity");
  if (state->find_table(id) == nullptr)
    return detail::table_unknown160(id);
  State160 candidate = *state;
  Table160* table = detail::mutable_table160(&candidate, id);
  table->pity_threshold = pity_threshold;
  table->pity_item_id = pity_item_id;
  return detail::commit160(state, std::move(candidate));
}

inline std::string set_pity_threshold160(
    State160* state, const std::string& id,
    std::int64_t pity_threshold) {
  if (state == nullptr)
    return detail::err160("NullTarget",
                          "set_pity_threshold");
  if (state->find_table(id) == nullptr)
    return detail::table_unknown160(id);
  State160 candidate = *state;
  detail::mutable_table160(&candidate, id)->pity_threshold =
      pity_threshold;
  return detail::commit160(state, std::move(candidate));
}

inline std::string set_pity_item160(
    State160* state, const std::string& id,
    const std::string& pity_item_id) {
  if (state == nullptr)
    return detail::err160("NullTarget", "set_pity_item");
  if (state->find_table(id) == nullptr)
    return detail::table_unknown160(id);
  State160 candidate = *state;
  detail::mutable_table160(&candidate, id)->pity_item_id =
      pity_item_id;
  return detail::commit160(state, std::move(candidate));
}

inline std::string add_entry160(State160* state,
                                const std::string& id,
                                const Entry160& entry) {
  if (state == nullptr)
    return detail::err160("NullTarget", "add_entry");
  if (state->find_table(id) == nullptr)
    return detail::table_unknown160(id);
  State160 candidate = *state;
  detail::mutable_table160(&candidate, id)
      ->entries.push_back(entry);
  return detail::commit160(state, std::move(candidate));
}

inline std::string remove_entry160(State160* state,
                                   const std::string& id,
                                   std::size_t entry_index) {
  if (state == nullptr)
    return detail::err160("NullTarget", "remove_entry");
  const Table160* table = state->find_table(id);
  if (table == nullptr) return detail::table_unknown160(id);
  if (entry_index >= table->entries.size())
    return detail::entry_unknown160(id, entry_index);
  State160 candidate = *state;
  std::vector<Entry160>* entries =
      &detail::mutable_table160(&candidate, id)->entries;
  entries->erase(entries->begin() +
                 static_cast<std::ptrdiff_t>(entry_index));
  return detail::commit160(state, std::move(candidate));
}

inline std::string set_entry_item160(
    State160* state, const std::string& id,
    std::size_t entry_index, const std::string& item_id) {
  if (state == nullptr)
    return detail::err160("NullTarget", "set_entry_item");
  const Table160* table = state->find_table(id);
  if (table == nullptr) return detail::table_unknown160(id);
  if (entry_index >= table->entries.size())
    return detail::entry_unknown160(id, entry_index);
  State160 candidate = *state;
  detail::mutable_table160(&candidate, id)
      ->entries[entry_index]
      .item_id = item_id;
  return detail::commit160(state, std::move(candidate));
}

inline std::string set_entry_weight160(
    State160* state, const std::string& id,
    std::size_t entry_index, std::int64_t weight) {
  if (state == nullptr)
    return detail::err160("NullTarget", "set_entry_weight");
  const Table160* table = state->find_table(id);
  if (table == nullptr) return detail::table_unknown160(id);
  if (entry_index >= table->entries.size())
    return detail::entry_unknown160(id, entry_index);
  State160 candidate = *state;
  detail::mutable_table160(&candidate, id)
      ->entries[entry_index]
      .weight = weight;
  return detail::commit160(state, std::move(candidate));
}

inline std::string set_entry_quantity_range160(
    State160* state, const std::string& id,
    std::size_t entry_index, std::int64_t qty_min,
    std::int64_t qty_max) {
  if (state == nullptr)
    return detail::err160("NullTarget",
                          "set_entry_quantity_range");
  const Table160* table = state->find_table(id);
  if (table == nullptr) return detail::table_unknown160(id);
  if (entry_index >= table->entries.size())
    return detail::entry_unknown160(id, entry_index);
  State160 candidate = *state;
  Entry160& entry = detail::mutable_table160(&candidate, id)
                        ->entries[entry_index];
  entry.qty_min = qty_min;
  entry.qty_max = qty_max;
  return detail::commit160(state, std::move(candidate));
}

inline std::string set_entry_tier160(State160* state,
                                     const std::string& id,
                                     std::size_t entry_index,
                                     Tier160 tier) {
  if (state == nullptr)
    return detail::err160("NullTarget", "set_entry_tier");
  const Table160* table = state->find_table(id);
  if (table == nullptr) return detail::table_unknown160(id);
  if (entry_index >= table->entries.size())
    return detail::entry_unknown160(id, entry_index);
  State160 candidate = *state;
  detail::mutable_table160(&candidate, id)
      ->entries[entry_index]
      .tier = tier;
  return detail::commit160(state, std::move(candidate));
}

inline std::string swap_entries160(State160* state,
                                   const std::string& id,
                                   std::size_t first,
                                   std::size_t second) {
  if (state == nullptr)
    return detail::err160("NullTarget", "swap_entries");
  const Table160* table = state->find_table(id);
  if (table == nullptr) return detail::table_unknown160(id);
  if (first >= table->entries.size())
    return detail::entry_unknown160(id, first);
  if (second >= table->entries.size())
    return detail::entry_unknown160(id, second);
  State160 candidate = *state;
  std::vector<Entry160>* entries =
      &detail::mutable_table160(&candidate, id)->entries;
  std::swap((*entries)[first], (*entries)[second]);
  return detail::commit160(state, std::move(candidate));
}

inline std::string set_capacity160(State160* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err160("NullTarget", "set_capacity");
  State160 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit160(state, std::move(candidate));
}

inline std::string set_limits160(
    State160* state, std::size_t capacity,
    std::size_t max_tables,
    std::size_t max_entries_per_table) {
  if (state == nullptr)
    return detail::err160("NullTarget", "set_limits");
  State160 candidate = *state;
  candidate.capacity = capacity;
  candidate.max_tables = max_tables;
  candidate.max_entries_per_table = max_entries_per_table;
  return detail::commit160(state, std::move(candidate));
}

inline std::string load_demo160(State160* state) {
  if (state == nullptr)
    return detail::err160("NullTarget", "load_demo");
  State160 candidate = make_demo_state160();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear160(State160* state) {
  if (state == nullptr)
    return detail::err160("NullTarget", "clear");
  State160 candidate;
  candidate.capacity = state->capacity;
  candidate.max_tables = state->max_tables;
  candidate.max_entries_per_table =
      state->max_entries_per_table;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

// Heal the first diagnostic, one at a time. The
// heal must strictly reduce the diagnostic count
// or it is refused byte-identical. Placeholder
// names, values, rolls, weights, quantity
// ranges, entries, pity references and raised
// limits are authored and disclosed through the
// healed line: an unknown entry is removed when
// its table keeps another entry (a pity
// reference to it is reassigned to the
// highest-tier remaining entry, disclosed),
// otherwise reassigned to a known item that is
// not already an entry; an empty table gains a
// disclosed placeholder entry under the same
// rule; a missing or dangling pity entry is
// reassigned to the highest-tier entry (ties:
// smallest weight, then first), or the pity is
// cleared when the table has no entries.
inline std::string heal_first160(State160* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err160("NullTarget", "heal_first");
  const std::vector<Diagnostic160> diagnostics =
      diagnostics160(*state);
  if (diagnostics.empty())
    return detail::err160("NoDiagnostic", "heal_first");
  const Diagnostic160 first = diagnostics.front();
  State160 candidate = *state;
  std::string action;
  const auto item_at = [&candidate,
                        &first]() -> ItemDef160* {
    if (first.index >= candidate.items.size()) return nullptr;
    return &candidate.items[first.index];
  };
  const auto table_at = [&candidate, &first]() -> Table160* {
    if (first.index >= candidate.tables.size())
      return nullptr;
    return &candidate.tables[first.index];
  };
  // A placeholder entry that cannot create an
  // unknown, duplicate, weight or quantity-range
  // diagnostic: the cheapest known item not
  // already an entry of the table (or a disclosed
  // placeholder item at value zero), weight one,
  // quantity 1-1, tiered at the item rarity.
  const auto placeholder_entry =
      [&candidate](const Table160& table,
                   std::string* note) -> Entry160 {
    std::set<std::string> forbidden;
    for (const Entry160& entry : table.entries)
      forbidden.insert(entry.item_id);
    const ItemDef160* cheapest = nullptr;
    std::set<std::string> seen;
    for (const ItemDef160& item : candidate.items) {
      if (!seen.insert(item.id).second) continue;
      if (item.value_coins < 0) continue;
      if (forbidden.count(item.id) != 0) continue;
      if (cheapest == nullptr ||
          item.value_coins < cheapest->value_coins)
        cheapest = &item;
    }
    if (cheapest != nullptr) {
      Tier160 tier = Tier160::Common;
      detail::tier_from160(
          inventory155::rarity_name155(cheapest->rarity),
          &tier);
      return make_entry160(cheapest->id, 1, 1, 1, tier);
    }
    std::string id = "placeholder_item";
    for (int n = 2;
         candidate.find_item(id) != nullptr ||
         forbidden.count(id) != 0;
         ++n)
      id = "placeholder_item_" + std::to_string(n);
    candidate.items.push_back(make_item160(
        id, "Placeholder item", Category160::Misc,
        Rarity160::Common, 1, 0, 0,
        "Placeholder item authored by a heal."));
    if (candidate.items.size() > candidate.capacity)
      candidate.capacity = candidate.items.size();
    *note += " (authored placeholder item " + id +
             " value 0, disclosed placeholder)";
    return make_entry160(id, 1, 1, 1, Tier160::Common);
  };
  // Highest-tier entry item id (ties: smallest
  // weight, then first), empty when no entries.
  const auto pity_candidate =
      [](const Table160& table) -> std::string {
    const Entry160* best = nullptr;
    std::set<std::string> seen;
    for (const Entry160& entry : table.entries) {
      if (!seen.insert(entry.item_id).second) continue;
      if (best == nullptr ||
          tier_rank160(entry.tier) >
              tier_rank160(best->tier) ||
          (tier_rank160(entry.tier) ==
               tier_rank160(best->tier) &&
           entry.weight < best->weight))
        best = &entry;
    }
    return best == nullptr ? std::string() : best->item_id;
  };
  const auto raise_entry_bound =
      [&candidate](const Table160& table,
                    std::string* note) {
    if (table.entries.size() + 1 >
        candidate.max_entries_per_table) {
      candidate.max_entries_per_table =
          table.entries.size() + 1;
      *note += " (raised authored max entries per table "
               "to " +
               std::to_string(
                   candidate.max_entries_per_table) +
               ", disclosed)";
    }
  };
  switch (first.kind) {
    case DiagnosticKind160::CapacityExceeded: {
      if (first.subject == "table") {
        candidate.capacity = candidate.items.size();
        action = "raised authored item capacity to " +
                 std::to_string(candidate.capacity);
      } else if (first.subject == "tables") {
        candidate.max_tables = candidate.tables.size();
        action = "raised authored max tables to " +
                 std::to_string(candidate.max_tables);
      } else {
        Table160* table = table_at();
        if (table == nullptr) break;
        candidate.max_entries_per_table =
            table->entries.size();
        action =
            "raised authored max entries per table to " +
            std::to_string(candidate.max_entries_per_table);
      }
      action += " (disclosed)";
      break;
    }
    case DiagnosticKind160::DuplicateItemId: {
      if (item_at() == nullptr) break;
      candidate.items.erase(
          candidate.items.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate item row " +
               first.subject +
               " (first row kept, disclosed removal)";
      break;
    }
    case DiagnosticKind160::DuplicateTableId: {
      if (table_at() == nullptr) break;
      candidate.tables.erase(
          candidate.tables.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate table row " +
               first.subject +
               " (first row kept, disclosed removal)";
      break;
    }
    case DiagnosticKind160::EmptyItemName: {
      ItemDef160* item = item_at();
      if (item == nullptr) break;
      item->name = item->id;
      action = "authored placeholder item name " + item->id +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind160::EmptyTableName: {
      Table160* table = table_at();
      if (table == nullptr) break;
      table->name = table->id;
      action = "authored placeholder table name " +
               table->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind160::InvalidItemValue: {
      ItemDef160* item = item_at();
      if (item == nullptr) break;
      item->value_coins = 0;
      action = "authored placeholder value 0 for " +
               item->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind160::EmptyEntries: {
      Table160* table = table_at();
      if (table == nullptr) break;
      std::string note;
      const Entry160 entry = placeholder_entry(*table, &note);
      raise_entry_bound(*table, &note);
      action = "added placeholder entry " + entry.item_id +
               " weight 1 quantity 1-1 tier " +
               tier_name160(entry.tier) + " to " + table->id +
               " (disclosed placeholder)" + note;
      table->entries.push_back(entry);
      break;
    }
    case DiagnosticKind160::InvalidRolls: {
      Table160* table = table_at();
      if (table == nullptr) break;
      action = "authored placeholder rolls 1 for " +
               table->id + " (disclosed placeholder)";
      table->rolls = 1;
      break;
    }
    case DiagnosticKind160::UnknownItem: {
      Table160* table = table_at();
      if (table == nullptr ||
          first.entry_index >= table->entries.size())
        break;
      const Entry160 entry = table->entries[first.entry_index];
      if (table->entries.size() > 1) {
        table->entries.erase(
            table->entries.begin() +
            static_cast<std::ptrdiff_t>(first.entry_index));
        action = "removed unknown entry " + entry.item_id +
                 " weight " + std::to_string(entry.weight) +
                 " from " + table->id +
                 " (disclosed removal)";
        if (table->pity_item_id == entry.item_id &&
            table->pity_threshold > 0) {
          table->pity_item_id = pity_candidate(*table);
          action +=
              " (pity entry reassigned to " +
              table->pity_item_id + ", disclosed)";
        }
      } else {
        std::string note;
        const Entry160 placeholder =
            placeholder_entry(*table, &note);
        table->entries[first.entry_index].item_id =
            placeholder.item_id;
        if (table->pity_item_id == entry.item_id)
          table->pity_item_id = placeholder.item_id;
        action = "reassigned unknown entry " +
                 entry.item_id + " to " +
                 placeholder.item_id + " in " + table->id +
                 " (disclosed placeholder; removing it "
                 "would empty the table)" +
                 note;
      }
      break;
    }
    case DiagnosticKind160::DuplicateEntry: {
      Table160* table = table_at();
      if (table == nullptr ||
          first.entry_index >= table->entries.size())
        break;
      const Entry160 entry = table->entries[first.entry_index];
      table->entries.erase(
          table->entries.begin() +
          static_cast<std::ptrdiff_t>(first.entry_index));
      action = "removed duplicate entry " + entry.item_id +
               " weight " + std::to_string(entry.weight) +
               " from " + table->id +
               " (first entry kept, disclosed removal)";
      break;
    }
    case DiagnosticKind160::InvalidWeight: {
      Table160* table = table_at();
      if (table == nullptr ||
          first.entry_index >= table->entries.size())
        break;
      Entry160& entry = table->entries[first.entry_index];
      action = "authored placeholder weight 1 for " +
               entry.item_id + " in " + table->id +
               " (disclosed placeholder)";
      entry.weight = 1;
      break;
    }
    case DiagnosticKind160::InvalidQuantityRange: {
      Table160* table = table_at();
      if (table == nullptr ||
          first.entry_index >= table->entries.size())
        break;
      Entry160& entry = table->entries[first.entry_index];
      const std::int64_t qty_min =
          std::max<std::int64_t>(entry.qty_min, 1);
      const std::int64_t qty_max =
          std::max<std::int64_t>(entry.qty_max, qty_min);
      action = "authored placeholder quantity range " +
               std::to_string(qty_min) + "-" +
               std::to_string(qty_max) + " for " +
               entry.item_id + " in " + table->id +
               " (disclosed placeholder)";
      entry.qty_min = qty_min;
      entry.qty_max = qty_max;
      break;
    }
    case DiagnosticKind160::PityThresholdInvalid: {
      Table160* table = table_at();
      if (table == nullptr) break;
      action = "authored placeholder pity threshold 0 "
               "(no pity) for " +
               table->id + " (disclosed placeholder)";
      if (!table->pity_item_id.empty()) {
        action += " (pity entry " + table->pity_item_id +
                  " cleared, disclosed)";
        table->pity_item_id.clear();
      }
      table->pity_threshold = 0;
      break;
    }
    case DiagnosticKind160::PityEntryMissing:
    case DiagnosticKind160::PityEntryDangling: {
      Table160* table = table_at();
      if (table == nullptr) break;
      const std::string candidate_id = pity_candidate(*table);
      if (candidate_id.empty()) {
        action = "cleared pity threshold " +
                 std::to_string(table->pity_threshold) +
                 " and pity entry " + table->pity_item_id +
                 " on empty table " + table->id +
                 " (disclosed; no entry to guarantee)";
        table->pity_threshold = 0;
        table->pity_item_id.clear();
      } else {
        action = "reassigned pity entry " +
                 (table->pity_item_id.empty()
                      ? std::string("(missing)")
                      : table->pity_item_id) +
                 " to highest-tier entry " + candidate_id +
                 " in " + table->id +
                 " (disclosed placeholder)";
        table->pity_item_id = candidate_id;
      }
      break;
    }
    case DiagnosticKind160::PityEntryWithoutThreshold: {
      Table160* table = table_at();
      if (table == nullptr) break;
      action = "cleared pity entry " + table->pity_item_id +
               " on " + table->id +
               " (no pity threshold authored, disclosed)";
      table->pity_item_id.clear();
      break;
    }
  }
  if (action.empty())
    return detail::err160("HealRefused", first.detail);
  const std::string error = validate_state160(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count160(candidate) >= diagnostics.size())
    return detail::err160(
        "HealNotReducing",
        first.detail + ":before=" +
            std::to_string(diagnostics.size()) + ":after=" +
            std::to_string(diagnostic_count160(candidate)));
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(
                  diagnostic_kind_name160(first.kind)) +
              ": " + action;
  return "";
}

// ---- Honest-gap claims -----------------------------
inline std::string claim_runtime_loot160() {
  return detail::err160(
      "RuntimeLootNotDone",
      "authored_data_only:no_table_rolled:no_item_dropped:"
      "no_pity_counter_advanced:no_world_touched");
}
inline std::string claim_persistence160() {
  return detail::err160(
      "PersistenceNotDone",
      "serialize160=canonical_in_memory_text:not_a_saved_"
      "format");
}
inline std::string claim_real_window160() {
  return detail::err160(
      "RealWindowNotVerified",
      "headless_imgui_only:real_click=NOT_VERIFIED:gpu="
      "NOT_VERIFIED");
}

inline std::string describe160(const State160& state) {
  const Summary160 summary = summary160(state);
  std::string out = "loot160";
  out += " items=" + std::to_string(summary.item_count);
  out += " distinct_items=" +
         std::to_string(summary.distinct_item_count);
  out += " tables=" + std::to_string(summary.table_count);
  out += " distinct_tables=" +
         std::to_string(summary.distinct_table_count);
  out += " entries=" + std::to_string(summary.entry_count);
  out += " total_expected_units_per_open=" +
         detail::format_double160(
             summary.total_expected_units);
  out += " total_expected_value_per_open=" +
         detail::format_double160(
             summary.total_expected_value);
  out += " withheld_tables=" +
         std::to_string(summary.withheld_table_count);
  out += " pity_withheld=" +
         std::to_string(summary.pity_withheld_count);
  out += " diagnostics=" +
         std::to_string(summary.diagnostic_count);
  out += " summary=" + summary.status;
  out += " capacity=" + std::to_string(state.capacity);
  out += " authored_only=";
  out += state.authored_only ? "true" : "false";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " runtime_loot=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
struct Probe160 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t item_count = 0;
  std::size_t table_count = 0;
  std::size_t entry_count = 0;
  double total_expected_units = 0.0;
  double total_expected_value = 0.0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  Summary160 summary;
  std::vector<ItemRow160> item_rows;
  std::vector<EntryRow160> entry_rows;
  std::vector<Diagnostic160> diagnostics;
};

struct SectionResult160 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t item_rows_shown = 0;
  std::size_t entry_rows_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t share_bars_shown = 0;
};

namespace detail {
inline void apply_edit160(State160* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline void status_text160(const std::string& status) {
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
inline std::string unique_item_id160(const State160& state,
                                     const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_item(buf) == nullptr) return buf;
  }
}
inline std::string unique_table_id160(
    const State160& state, const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_table(buf) == nullptr) return buf;
  }
}
}  // namespace detail

inline SectionResult160 render_section160(
    State160* state, Probe160* probe = nullptr) {
  SectionResult160 result;
  Probe160 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe160();
  if (state == nullptr) {
    result.error =
        detail::err160("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Loot tables (160)";

  ImGui::Separator();
  ImGui::TextUnformatted("Loot tables (160)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Quest / Dialogue below crafting; "
      "authored_only, runtime loot NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##160"))
    detail::apply_edit160(
        state, load_demo160(state),
        "loaded authored demo (6 item definitions, 5 "
        "table rows, 4 distinct, 6 named diagnostics; "
        "authored data only, nothing is rolled)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##160"))
    detail::apply_edit160(state, clear160(state),
                          "cleared to no items or tables");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##160")) {
    std::string healed;
    const std::string error = heal_first160(state, &healed);
    detail::apply_edit160(
        state, error,
        "healed " + healed +
            " (placeholders are disclosed)");
  }
  if (ImGui::SmallButton("Add Item##160")) {
    const std::string id =
        detail::unique_item_id160(*state, "item");
    detail::apply_edit160(
        state,
        add_item160(state,
                    make_item160(id, id, Category160::Misc,
                                 Rarity160::Common, 1, 0, 1,
                                 "Authored item.")),
        "added item definition " + id);
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Table##160")) {
    // A clean table needs one known item entry;
    // author a disclosed placeholder item first
    // when the table of definitions is empty.
    std::string note;
    std::string error;
    std::string item_id;
    for (const ItemDef160& item : state->items) {
      item_id = item.id;
      break;
    }
    if (item_id.empty()) {
      item_id = detail::unique_item_id160(*state, "item");
      error = add_item160(
          state, make_item160(item_id, item_id,
                              Category160::Misc,
                              Rarity160::Common, 1, 0, 1,
                              "Authored item."));
      if (error.empty())
        note = " (authored placeholder item " + item_id +
               ", disclosed)";
    }
    if (!error.empty()) {
      detail::apply_edit160(state, error, "");
    } else {
      const std::string id =
          detail::unique_table_id160(*state, "table");
      Table160 table = make_table160(id, id, 1, 0, "");
      table.entries.push_back(
          make_entry160(item_id, 1, 1, 1, Tier160::Common));
      detail::apply_edit160(
          state, add_table160(state, table),
          "added loot table " + id +
              " (1 roll, no pity, first item entry)" + note);
    }
  }

  const std::vector<ItemRow160> item_rows =
      item_rows160(*state);
  const std::vector<EntryRow160> entry_rows =
      entry_rows160(*state);
  const std::vector<Diagnostic160> diagnostics =
      diagnostics160(*state);
  const Summary160 summary = summary160(*state);
  probe->item_rows = item_rows;
  probe->entry_rows = entry_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->item_count = summary.item_count;
  probe->table_count = summary.table_count;
  probe->entry_count = summary.entry_count;
  probe->total_expected_units = summary.total_expected_units;
  probe->total_expected_value = summary.total_expected_value;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu item definitions (%zu distinct), %zu loot "
      "tables (%zu distinct, %zu entries, known "
      "expected units per open %.4f, known expected "
      "value per open %.4f, %zu withheld, %zu pity "
      "withheld), capacity %zu, %zu diagnostics (%zu "
      "definition, %zu reference, %zu pity, %zu "
      "capacity), summary %s",
      summary.item_count, summary.distinct_item_count,
      summary.table_count, summary.distinct_table_count,
      summary.entry_count, summary.total_expected_units,
      summary.total_expected_value,
      summary.withheld_table_count,
      summary.pity_withheld_count, state->capacity,
      summary.diagnostic_count, summary.definition_count,
      summary.reference_count, summary.pity_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Share bars: one per table row, stacked entry
  // weight shares in tier colours. Withheld rows
  // are grey and named, never shown as a share.
  if (!state->tables.empty()) {
    const float label_w = 400.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->tables.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##loot160_shares", ImVec2(0.0f, canvas_h), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float bar_x = origin.x + label_w;
      const float bar_w = std::max(
          80.0f, ImGui::GetContentRegionAvail().x - label_w -
                     545.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "table (rolls, pity, entries)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "entry weight share by tier");
      const ImU32 tier_colors[5] = {
          IM_COL32(150, 155, 165, 255),
          IM_COL32(90, 200, 110, 255),
          IM_COL32(80, 140, 240, 255),
          IM_COL32(170, 100, 230, 255),
          IM_COL32(240, 190, 70, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->tables.size();
           ++i) {
        const Table160& table = state->tables[i];
        const bool duplicate = !seen.insert(table.id).second;
        const TableEvaluation160 evaluation =
            evaluate_table160(*state, table.id);
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        char label[320];
        std::snprintf(
            label, sizeof(label),
            "%s (%lld rolls, pity %lld %s, %zu entries)",
            table.id.c_str(),
            static_cast<long long>(table.rolls),
            static_cast<long long>(table.pity_threshold),
            table.pity_item_id.empty()
                ? "none"
                : table.pity_item_id.c_str(),
            table.entries.size());
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w,
                             y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld) {
          float cursor = bar_x;
          for (std::size_t e = 0; e < table.entries.size();
               ++e) {
            const double share =
                entry_share160(*state, table, e);
            if (share <= 0.0) continue;
            const float width =
                bar_w * static_cast<float>(share);
            draw->AddRectFilled(
                ImVec2(cursor, bar_min.y),
                ImVec2(cursor + width, bar_max.y),
                tier_colors[tier_rank160(
                    table.entries[e].tier)]);
            cursor += width;
          }
        }
        draw->AddRect(bar_min, bar_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        std::string note_text;
        if (duplicate) {
          note_text = "withheld: DuplicateTableId";
        } else if (evaluation.withheld) {
          const std::size_t reason_at =
              evaluation.status.rfind(":reason=");
          note_text =
              "withheld: " +
              (reason_at == std::string::npos
                   ? evaluation.status
                   : evaluation.status.substr(reason_at + 8));
        } else if (evaluation.pity_withheld) {
          const std::size_t reason_at =
              evaluation.pity_status.rfind(":reason=");
          note_text =
              detail::format_double160(
                  evaluation.expected_units) +
              " units, " +
              detail::format_double160(
                  evaluation.expected_value) +
              " value/open, pity withheld: " +
              (reason_at == std::string::npos
                   ? evaluation.pity_status
                   : evaluation.pity_status.substr(
                         reason_at + 8));
        } else {
          note_text =
              detail::format_double160(
                  evaluation.expected_units) +
              " units, " +
              detail::format_double160(
                  evaluation.expected_value) +
              " value/open, pity opens " +
              detail::format_double160(
                  evaluation.expected_opens_to_pity) +
              ", pity qty/open " +
              detail::format_double160(
                  evaluation.expected_pity_quantity);
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s",
                      note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.share_bars_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Share bars: authored rows only; withheld tables "
        "are grey and named, nothing is rolled. Pity "
        "expectation counts one acquisition per cycle.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic160& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!item_rows.empty() &&
      ImGui::BeginTable("##loot160_items", 6,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Item", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Rarity", ImGuiTableColumnFlags_WidthFixed, 110.0f);
    ImGui::TableSetupColumn(
        "Value", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Tables", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Expected/open", ImGuiTableColumnFlags_WidthFixed,
        130.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const ItemRow160& row : item_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.item_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.rarity.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld",
                  static_cast<long long>(row.value_coins));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%llu",
                  static_cast<unsigned long long>(row.tables));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%.4f", row.expected_units);
      ImGui::TableSetColumnIndex(5);
      detail::status_text160(row.status);
      ++result.item_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!entry_rows.empty() &&
      ImGui::BeginTable("##loot160_entries", 8,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Table", ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn(
        "Item", ImGuiTableColumnFlags_WidthFixed, 160.0f);
    ImGui::TableSetupColumn(
        "Weight", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Share", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Quantity", ImGuiTableColumnFlags_WidthFixed, 100.0f);
    ImGui::TableSetupColumn(
        "Tier", ImGuiTableColumnFlags_WidthFixed, 100.0f);
    ImGui::TableSetupColumn(
        "Expected/open", ImGuiTableColumnFlags_WidthFixed,
        190.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const EntryRow160& row : entry_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.table_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(
          (row.item_id + (row.pity_entry ? " (pity)" : ""))
              .c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld",
                  static_cast<long long>(row.weight));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%.4f", row.share);
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld-%lld",
                  static_cast<long long>(row.qty_min),
                  static_cast<long long>(row.qty_max));
      ImGui::TableSetColumnIndex(5);
      ImGui::TextUnformatted(row.tier.c_str());
      ImGui::TableSetColumnIndex(6);
      ImGui::Text("%.4f units, %.4f value",
                  row.expected_units, row.expected_value);
      ImGui::TableSetColumnIndex(7);
      detail::status_text160(row.status);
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
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImGui::GetStyleColorVec4(
                              ImGuiCol_TextDisabled));
    ImGui::TextWrapped("%s", state->last_status.c_str());
    ImGui::PopStyleColor();
  }
  probe->footer = describe160(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::loot160
