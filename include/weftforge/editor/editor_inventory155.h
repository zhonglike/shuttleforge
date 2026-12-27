#pragma once

// Shuttleforge editor, 155th cut B group
// (2026-12-27): backpack / item-definition upgrade,
// mounted as a section of the existing Quest /
// Dialogue panel (panels79 draw_quest over quest64,
// below the quest153 and dialogue154 sections), not
// a new panel: no inventory / item / backpack panel
// exists in the registry, and Quest / Dialogue is
// the panel that already authors item references
// (quest rewards, has-item conditions), so the
// item table lives beside its consumers. Registry
// stays 68, the editor i18n table stays 114 entries
// and the CJK atlas merge stays 359 (English
// section copy, ripple zero asserted in tests).
// editor_app.cpp unchanged.
//
// What this adds (no prior inventory data layer):
//   - item definitions: id / name / category
//     (consumable, equipment, material, quest,
//     misc) / rarity / stack limit / unit weight in
//     grams / value in coins / description;
//   - backpacks: id / name / authored slot
//     capacity / authored max weight, holding slots
//     of (item id, unit count). Stack merge and
//     split are authored edits; adding units fills
//     existing non-full stacks before opening new
//     slots, chunked by the stack limit. Total
//     weight, total value, unit and slot counts are
//     pure functions of the authored rows, withheld
//     by name when a diagnostic makes them
//     untrustworthy, never guessed;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 paradigm), 16 kinds:
//     duplicate item / backpack id, empty item name
//     / description / backpack name, invalid stack
//     limit / unit weight / value / backpack
//     limits, unknown slot item, empty stack, stack
//     over its limit, mergeable stacks (non-full
//     stacks of one item that could collapse into
//     fewer slots; a full stack beside a partial
//     one, or partials that cannot collapse, are
//     legitimate packing and never diagnosed),
//     overweight (known total over the
//     authored max weight), slot capacity exceeded
//     and authored capacity exceeded. Each is named
//     and can be healed one at a time, strictly
//     reducing the count, until summary ok;
//     placeholder heals are disclosed;
//   - every edit transactional: the candidate is
//     validated whole and refused by name if it
//     would create a diagnostic that was not there
//     before; a refusal leaves the state
//     byte-identical (serialize155). Pre-existing
//     diagnostics never block unrelated edits or
//     heals; renaming an item id rewrites slot
//     references in the same transaction;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings /
//     count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: runtime pickup NOT_DONE (nothing
// here picks an item up, drops it or touches a
// game world), economy NOT_DONE (value is an
// authored number; nothing is bought, sold or
// priced), persistence NOT_DONE (serialize155 is
// canonical in-memory text, not a saved format),
// real window / real click / GPU NOT_VERIFIED. A3
// unauthorized, no AiPolicy widened, no claim of
// surpassing UE.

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

namespace wf::editor::inventory155 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInQuestPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimePickupDone = false;
inline constexpr bool kEconomyDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredInventoryOnly = true;
inline constexpr std::size_t kAppPanelCount155 = 68;
inline constexpr std::size_t kI18nEntryCount155 = 114;
inline constexpr std::size_t kCjkMergeCount155 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxItems155 = 256;
inline constexpr std::size_t kMaxBackpacks155 = 128;
inline constexpr std::size_t kMaxSlotsPerBackpack155 = 512;
inline constexpr std::size_t kMaxIdLength155 = 64;
inline constexpr std::size_t kMaxNameLength155 = 128;
inline constexpr std::size_t kMaxDescriptionLength155 = 512;
inline constexpr std::uint32_t kMaxStackLimit155 = 100000;
inline constexpr std::uint32_t kMaxSlotCount155 = 1000000;
inline constexpr std::int64_t kMaxUnitWeightGrams155 =
    10000000LL;
inline constexpr std::int64_t kMaxValueCoins155 =
    1000000000000LL;
inline constexpr std::int64_t kMaxWeightGrams155 =
    1000000000000LL;

enum class Category155 {
  Consumable,
  Equipment,
  Material,
  Quest,
  Misc,
};

inline const char* category_name155(Category155 category) {
  switch (category) {
    case Category155::Consumable: return "consumable";
    case Category155::Equipment: return "equipment";
    case Category155::Material: return "material";
    case Category155::Quest: return "quest";
    case Category155::Misc: return "misc";
  }
  return "misc";
}

enum class Rarity155 {
  Common,
  Uncommon,
  Rare,
  Epic,
  Legendary,
};

inline const char* rarity_name155(Rarity155 rarity) {
  switch (rarity) {
    case Rarity155::Common: return "common";
    case Rarity155::Uncommon: return "uncommon";
    case Rarity155::Rare: return "rare";
    case Rarity155::Epic: return "epic";
    case Rarity155::Legendary: return "legendary";
  }
  return "common";
}

enum class DiagnosticKind155 {
  DuplicateItemId,
  DuplicateBackpackId,
  EmptyItemName,
  EmptyDescription,
  EmptyBackpackName,
  InvalidStackLimit,
  InvalidUnitWeight,
  InvalidValue,
  InvalidBackpackLimits,
  UnknownSlotItem,
  EmptyStack,
  StackOverLimit,
  MergeableStacks,
  Overweight,
  SlotCapacityExceeded,
  CapacityExceeded,
};

inline const char* diagnostic_kind_name155(
    DiagnosticKind155 kind) {
  switch (kind) {
    case DiagnosticKind155::DuplicateItemId:
      return "DuplicateItemId";
    case DiagnosticKind155::DuplicateBackpackId:
      return "DuplicateBackpackId";
    case DiagnosticKind155::EmptyItemName:
      return "EmptyItemName";
    case DiagnosticKind155::EmptyDescription:
      return "EmptyDescription";
    case DiagnosticKind155::EmptyBackpackName:
      return "EmptyBackpackName";
    case DiagnosticKind155::InvalidStackLimit:
      return "InvalidStackLimit";
    case DiagnosticKind155::InvalidUnitWeight:
      return "InvalidUnitWeight";
    case DiagnosticKind155::InvalidValue:
      return "InvalidValue";
    case DiagnosticKind155::InvalidBackpackLimits:
      return "InvalidBackpackLimits";
    case DiagnosticKind155::UnknownSlotItem:
      return "UnknownSlotItem";
    case DiagnosticKind155::EmptyStack:
      return "EmptyStack";
    case DiagnosticKind155::StackOverLimit:
      return "StackOverLimit";
    case DiagnosticKind155::MergeableStacks:
      return "MergeableStacks";
    case DiagnosticKind155::Overweight:
      return "Overweight";
    case DiagnosticKind155::SlotCapacityExceeded:
      return "SlotCapacityExceeded";
    case DiagnosticKind155::CapacityExceeded:
      return "CapacityExceeded";
  }
  return "UnknownDiagnostic";
}

namespace detail {
inline std::string err155(const char* name,
                          const std::string& ctx) {
  return std::string("Inventory155") + name + ":" + ctx;
}
// Item / backpack / slot-reference id:
// [a-z][a-z0-9_]* within the length cap.
inline bool valid_id155(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength155)
    return false;
  if (id.front() < 'a' || id.front() > 'z') return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
  }
  return true;
}
inline bool blank155(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free155(const std::string& text) {
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (byte < 0x20 || byte == 0x7f) return false;
  }
  return true;
}
}  // namespace detail

// ---- Model -----------------------------------------
struct ItemDef155 {
  std::string id;
  std::string name;
  Category155 category = Category155::Misc;
  Rarity155 rarity = Rarity155::Common;
  // Units per slot. Zero is an InvalidStackLimit
  // diagnostic, never silently treated as one.
  std::uint32_t stack_limit = 1;
  // Grams per unit. Zero (weightless) is authored
  // and legitimate; negative is InvalidUnitWeight.
  std::int64_t unit_weight_grams = 0;
  // Authored coin value per unit; negative is
  // InvalidValue. No economy reads it.
  std::int64_t value_coins = 0;
  std::string description;
  bool operator==(const ItemDef155& o) const {
    return id == o.id && name == o.name &&
           category == o.category && rarity == o.rarity &&
           stack_limit == o.stack_limit &&
           unit_weight_grams == o.unit_weight_grams &&
           value_coins == o.value_coins &&
           description == o.description;
  }
};

struct Slot155 {
  std::string item_id;
  // Zero units is an EmptyStack diagnostic; an
  // unknown item id is UnknownSlotItem.
  std::uint32_t count = 0;
  bool operator==(const Slot155& o) const {
    return item_id == o.item_id && count == o.count;
  }
};

struct Backpack155 {
  std::string id;
  std::string name;
  // Authored slot capacity and max total weight.
  // Zero / non-positive is InvalidBackpackLimits.
  std::size_t slot_capacity = 8;
  std::int64_t max_weight_grams = 20000;
  std::vector<Slot155> slots;
  bool operator==(const Backpack155& o) const {
    return id == o.id && name == o.name &&
           slot_capacity == o.slot_capacity &&
           max_weight_grams == o.max_weight_grams &&
           slots == o.slots;
  }
};

struct State155 {
  std::size_t capacity = 64;  // authored item rows
  std::size_t max_backpacks = 16;
  std::size_t max_slots_per_backpack = 64;
  std::vector<ItemDef155> items;
  std::vector<Backpack155> backpacks;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateItemId / DuplicateBackpackId
  // diagnostic, never silently used.
  const ItemDef155* find_item(const std::string& id) const {
    for (const ItemDef155& item : items)
      if (item.id == id) return &item;
    return nullptr;
  }
  const Backpack155* find_backpack(
      const std::string& id) const {
    for (const Backpack155& backpack : backpacks)
      if (backpack.id == id) return &backpack;
    return nullptr;
  }
  bool operator==(const State155& o) const {
    return capacity == o.capacity &&
           max_backpacks == o.max_backpacks &&
           max_slots_per_backpack ==
               o.max_slots_per_backpack &&
           items == o.items && backpacks == o.backpacks &&
           authored_only == o.authored_only;
  }
};

inline State155 make_default_state155() { return State155(); }

inline ItemDef155 make_item155(
    const std::string& id, const std::string& name,
    Category155 category, Rarity155 rarity,
    std::uint32_t stack_limit,
    std::int64_t unit_weight_grams, std::int64_t value_coins,
    const std::string& description) {
  ItemDef155 item;
  item.id = id;
  item.name = name;
  item.category = category;
  item.rarity = rarity;
  item.stack_limit = stack_limit;
  item.unit_weight_grams = unit_weight_grams;
  item.value_coins = value_coins;
  item.description = description;
  return item;
}

inline Slot155 make_slot155(const std::string& item_id,
                            std::uint32_t count) {
  Slot155 slot;
  slot.item_id = item_id;
  slot.count = count;
  return slot;
}

inline Backpack155 make_backpack155(
    const std::string& id, const std::string& name,
    std::size_t slot_capacity,
    std::int64_t max_weight_grams) {
  Backpack155 backpack;
  backpack.id = id;
  backpack.name = name;
  backpack.slot_capacity = slot_capacity;
  backpack.max_weight_grams = max_weight_grams;
  return backpack;
}

// Structural validation only. Duplicate ids,
// unknown slot items, over-limit stacks, mergeable
// stacks, overweight and friends are diagnostics
// (below), not structural invalidity, so a
// diagnostic state still validates and
// round-trips.
inline std::string validate_state155(const State155& state) {
  if (!state.authored_only)
    return detail::err155("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxItems155)
    return detail::err155(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_backpacks < 1 ||
      state.max_backpacks > kMaxBackpacks155)
    return detail::err155(
        "MaxBackpacksInvalid",
        "max_backpacks=" +
            std::to_string(state.max_backpacks));
  if (state.max_slots_per_backpack < 1 ||
      state.max_slots_per_backpack >
          kMaxSlotsPerBackpack155)
    return detail::err155(
        "MaxSlotsInvalid",
        "max_slots_per_backpack=" +
            std::to_string(state.max_slots_per_backpack));
  if (state.items.size() > kMaxItems155)
    return detail::err155(
        "ItemCountOverCap",
        "count=" + std::to_string(state.items.size()));
  if (state.backpacks.size() > kMaxBackpacks155)
    return detail::err155(
        "BackpackCountOverCap",
        "count=" + std::to_string(state.backpacks.size()));
  for (const ItemDef155& item : state.items) {
    if (!detail::valid_id155(item.id))
      return detail::err155("ItemIdInvalid",
                            "id=" + item.id);
    if (item.name.size() > kMaxNameLength155 ||
        !detail::control_free155(item.name))
      return detail::err155("ItemNameInvalid",
                            "id=" + item.id);
    if (item.description.size() >
            kMaxDescriptionLength155 ||
        !detail::control_free155(item.description))
      return detail::err155("ItemDescriptionInvalid",
                            "id=" + item.id);
    if (item.stack_limit > kMaxStackLimit155)
      return detail::err155("StackLimitInvalid",
                            "id=" + item.id);
    if (item.unit_weight_grams < -kMaxUnitWeightGrams155 ||
        item.unit_weight_grams > kMaxUnitWeightGrams155)
      return detail::err155("UnitWeightInvalid",
                            "id=" + item.id);
    if (item.value_coins < -kMaxValueCoins155 ||
        item.value_coins > kMaxValueCoins155)
      return detail::err155("ValueInvalid",
                            "id=" + item.id);
  }
  for (const Backpack155& backpack : state.backpacks) {
    if (!detail::valid_id155(backpack.id))
      return detail::err155("BackpackIdInvalid",
                            "id=" + backpack.id);
    if (backpack.name.size() > kMaxNameLength155 ||
        !detail::control_free155(backpack.name))
      return detail::err155("BackpackNameInvalid",
                            "id=" + backpack.id);
    if (backpack.slot_capacity > kMaxSlotsPerBackpack155)
      return detail::err155("SlotCapacityInvalid",
                            "id=" + backpack.id);
    if (backpack.max_weight_grams < -kMaxWeightGrams155 ||
        backpack.max_weight_grams > kMaxWeightGrams155)
      return detail::err155("MaxWeightInvalid",
                            "id=" + backpack.id);
    if (backpack.slots.size() > kMaxSlotsPerBackpack155)
      return detail::err155(
          "SlotCountOverCap",
          "id=" + backpack.id + ":count=" +
              std::to_string(backpack.slots.size()));
    for (const Slot155& slot : backpack.slots) {
      if (!detail::valid_id155(slot.item_id))
        return detail::err155(
            "SlotItemIdInvalid",
            "id=" + backpack.id + ":item=" + slot.item_id);
      if (slot.count > kMaxSlotCount155)
        return detail::err155(
            "SlotCountInvalid",
            "id=" + backpack.id + ":item=" + slot.item_id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic155 {
  DiagnosticKind155 kind = DiagnosticKind155::EmptyStack;
  std::string subject;    // item/backpack id, or table
  std::string reference;  // defect field / id named
  std::size_t index = 0;      // item / backpack row
  std::size_t sub_index = 0;  // slot row
  std::string detail;         // full named line
};

namespace detail {
inline Diagnostic155 make_diagnostic155(
    DiagnosticKind155 kind, const std::string& subject,
    const std::string& reference, std::size_t index,
    std::size_t sub_index, const std::string& extra) {
  Diagnostic155 diagnostic;
  diagnostic.kind = kind;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err155(diagnostic_kind_name155(kind),
             "subject=" + subject + ":field=" + reference +
                 ":" + extra);
  return diagnostic;
}

// Known total weight of one backpack: slots whose
// item is defined (first row) with a non-negative
// unit weight. Unknown or invalid-weight slots
// contribute nothing and are diagnosed / withheld
// by name, never guessed.
inline std::int64_t known_weight155(
    const State155& state, const Backpack155& backpack) {
  std::int64_t total = 0;
  for (const Slot155& slot : backpack.slots) {
    const ItemDef155* item = state.find_item(slot.item_id);
    if (item == nullptr || item->unit_weight_grams < 0)
      continue;
    total += item->unit_weight_grams *
             static_cast<std::int64_t>(slot.count);
  }
  return total;
}
inline std::int64_t known_value155(
    const State155& state, const Backpack155& backpack) {
  std::int64_t total = 0;
  for (const Slot155& slot : backpack.slots) {
    const ItemDef155* item = state.find_item(slot.item_id);
    if (item == nullptr || item->value_coins < 0) continue;
    total += item->value_coins *
             static_cast<std::int64_t>(slot.count);
  }
  return total;
}
inline std::uint64_t unit_count155(
    const Backpack155& backpack) {
  std::uint64_t total = 0;
  for (const Slot155& slot : backpack.slots)
    total += slot.count;
  return total;
}
}  // namespace detail

inline std::vector<Diagnostic155> diagnostics155(
    const State155& state) {
  std::vector<Diagnostic155> out;
  if (state.items.size() > state.capacity) {
    out.push_back(detail::make_diagnostic155(
        DiagnosticKind155::CapacityExceeded, "table",
        "capacity", state.items.size(), 0,
        "items=" + std::to_string(state.items.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  if (state.backpacks.size() > state.max_backpacks) {
    out.push_back(detail::make_diagnostic155(
        DiagnosticKind155::CapacityExceeded, "backpacks",
        "max_backpacks", state.backpacks.size(), 0,
        "backpacks=" +
            std::to_string(state.backpacks.size()) +
            ":max_backpacks=" +
            std::to_string(state.max_backpacks)));
  }
  std::set<std::string> seen_items;
  for (std::size_t i = 0; i < state.items.size(); ++i) {
    const ItemDef155& item = state.items[i];
    if (!seen_items.insert(item.id).second) {
      out.push_back(detail::make_diagnostic155(
          DiagnosticKind155::DuplicateItemId, item.id, "id",
          i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank155(item.name)) {
      out.push_back(detail::make_diagnostic155(
          DiagnosticKind155::EmptyItemName, item.id, "name",
          i, 0, "name=empty"));
    }
    if (detail::blank155(item.description)) {
      out.push_back(detail::make_diagnostic155(
          DiagnosticKind155::EmptyDescription, item.id,
          "description", i, 0, "description=empty"));
    }
    if (item.stack_limit == 0) {
      out.push_back(detail::make_diagnostic155(
          DiagnosticKind155::InvalidStackLimit, item.id,
          "stack_limit", i, 0, "stack_limit=0"));
    }
    if (item.unit_weight_grams < 0) {
      out.push_back(detail::make_diagnostic155(
          DiagnosticKind155::InvalidUnitWeight, item.id,
          "unit_weight_grams", i, 0,
          "unit_weight_grams=" +
              std::to_string(item.unit_weight_grams)));
    }
    if (item.value_coins < 0) {
      out.push_back(detail::make_diagnostic155(
          DiagnosticKind155::InvalidValue, item.id,
          "value_coins", i, 0,
          "value_coins=" +
              std::to_string(item.value_coins)));
    }
  }
  std::set<std::string> seen_backpacks;
  for (std::size_t i = 0; i < state.backpacks.size(); ++i) {
    const Backpack155& backpack = state.backpacks[i];
    if (!seen_backpacks.insert(backpack.id).second) {
      out.push_back(detail::make_diagnostic155(
          DiagnosticKind155::DuplicateBackpackId,
          backpack.id, "id", i, 0,
          "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (backpack.slots.size() >
        state.max_slots_per_backpack) {
      out.push_back(detail::make_diagnostic155(
          DiagnosticKind155::CapacityExceeded, backpack.id,
          "slots", i, backpack.slots.size(),
          "slots=" + std::to_string(backpack.slots.size()) +
              ":max_slots_per_backpack=" +
              std::to_string(state.max_slots_per_backpack)));
    }
    if (detail::blank155(backpack.name)) {
      out.push_back(detail::make_diagnostic155(
          DiagnosticKind155::EmptyBackpackName, backpack.id,
          "name", i, backpack.slots.size(), "name=empty"));
    }
    const bool limits_invalid =
        backpack.slot_capacity == 0 ||
        backpack.max_weight_grams <= 0;
    if (limits_invalid) {
      out.push_back(detail::make_diagnostic155(
          DiagnosticKind155::InvalidBackpackLimits,
          backpack.id, "limits", i, backpack.slots.size(),
          "slot_capacity=" +
              std::to_string(backpack.slot_capacity) +
              ":max_weight_grams=" +
              std::to_string(backpack.max_weight_grams)));
    }
    if (backpack.slot_capacity > 0 &&
        backpack.slots.size() > backpack.slot_capacity) {
      out.push_back(detail::make_diagnostic155(
          DiagnosticKind155::SlotCapacityExceeded,
          backpack.id, "slot_capacity", i, backpack.slots.size(),
          "slots=" + std::to_string(backpack.slots.size()) +
              ":slot_capacity=" +
              std::to_string(backpack.slot_capacity)));
    }
    if (backpack.max_weight_grams > 0) {
      const std::int64_t weight =
          detail::known_weight155(state, backpack);
      if (weight > backpack.max_weight_grams) {
        out.push_back(detail::make_diagnostic155(
            DiagnosticKind155::Overweight, backpack.id,
            "weight", i, backpack.slots.size(),
            "total_weight_grams=" + std::to_string(weight) +
                ":max_weight_grams=" +
                std::to_string(backpack.max_weight_grams) +
                ":over_by_grams=" +
                std::to_string(weight -
                               backpack.max_weight_grams)));
      }
    }
    for (std::size_t j = 0; j < backpack.slots.size();
         ++j) {
      const Slot155& slot = backpack.slots[j];
      const std::string where =
          "slot" + std::to_string(j) + ":" + slot.item_id;
      const ItemDef155* item = state.find_item(slot.item_id);
      if (item == nullptr) {
        out.push_back(detail::make_diagnostic155(
            DiagnosticKind155::UnknownSlotItem, backpack.id,
            where, i, j, "item=unknown"));
      }
      if (slot.count == 0) {
        out.push_back(detail::make_diagnostic155(
            DiagnosticKind155::EmptyStack, backpack.id,
            where + ":count", i, j, "count=0"));
      } else if (item != nullptr && item->stack_limit > 0 &&
                 slot.count > item->stack_limit) {
        out.push_back(detail::make_diagnostic155(
            DiagnosticKind155::StackOverLimit, backpack.id,
            where, i, j,
            "count=" + std::to_string(slot.count) +
                ":stack_limit=" +
                std::to_string(item->stack_limit)));
      }
    }
    // Mergeable: non-full stacks of one known item
    // whose units could collapse into fewer slots
    // than they occupy. A full stack beside a
    // partial one, or partials that cannot collapse
    // (8 + 8 at a limit of 10), are legitimate
    // packing, never diagnosed.
    std::map<std::string, std::size_t> partial_stacks;
    std::map<std::string, std::uint64_t> partial_units;
    std::map<std::string, std::size_t> first_partial;
    for (std::size_t j = 0; j < backpack.slots.size();
         ++j) {
      const Slot155& slot = backpack.slots[j];
      const ItemDef155* item = state.find_item(slot.item_id);
      if (item == nullptr || slot.count == 0) continue;
      if (item->stack_limit > 0 &&
          slot.count >= item->stack_limit)
        continue;
      if (partial_stacks[slot.item_id] == 0)
        first_partial[slot.item_id] = j;
      ++partial_stacks[slot.item_id];
      partial_units[slot.item_id] += slot.count;
    }
    for (const auto& entry : partial_stacks) {
      if (entry.second < 2) continue;
      const ItemDef155* item = state.find_item(entry.first);
      const std::uint64_t limit =
          item == nullptr ? 0 : item->stack_limit;
      const std::uint64_t collapsed =
          limit == 0
              ? 1
              : (partial_units[entry.first] + limit - 1) /
                    limit;
      if (collapsed >= entry.second) continue;
      out.push_back(detail::make_diagnostic155(
          DiagnosticKind155::MergeableStacks, backpack.id,
          "item:" + entry.first, i,
          first_partial[entry.first],
          "partial_stacks=" + std::to_string(entry.second) +
              ":partial_units=" +
              std::to_string(partial_units[entry.first]) +
              ":collapsed_slots=" +
              std::to_string(collapsed)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count155(
    const State155& state) {
  return diagnostics155(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A backpack
// total is withheld by name when a diagnostic
// makes it untrustworthy (duplicate row, unknown
// slot item, invalid referenced definition, empty
// or over-limit stack, mergeable stacks,
// overweight, slot capacity, invalid limits); it
// is never guessed. Empty names / descriptions do
// not withhold a total.
struct BackpackEvaluation155 {
  std::string backpack_id;
  bool known = false;
  bool withheld = true;
  std::size_t slot_count = 0;
  std::size_t slot_capacity = 0;
  std::uint64_t unit_count = 0;
  std::int64_t total_weight_grams = 0;  // known slots
  std::int64_t max_weight_grams = 0;
  std::int64_t total_value_coins = 0;  // known slots
  std::string status;  // ok / named withheld reason
};

inline BackpackEvaluation155 evaluate_backpack155(
    const State155& state, const std::string& backpack_id) {
  BackpackEvaluation155 evaluation;
  evaluation.backpack_id = backpack_id;
  const Backpack155* backpack =
      state.find_backpack(backpack_id);
  if (backpack == nullptr) {
    evaluation.status = detail::err155(
        "EvaluationWithheld",
        "backpack=" + backpack_id +
            ":reason=UnknownBackpack");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.slot_count = backpack->slots.size();
  evaluation.slot_capacity = backpack->slot_capacity;
  evaluation.unit_count = detail::unit_count155(*backpack);
  evaluation.total_weight_grams =
      detail::known_weight155(state, *backpack);
  evaluation.max_weight_grams = backpack->max_weight_grams;
  evaluation.total_value_coins =
      detail::known_value155(state, *backpack);
  std::string withheld_reason;
  std::size_t backpack_rows = 0;
  for (const Backpack155& row : state.backpacks)
    if (row.id == backpack_id) ++backpack_rows;
  if (backpack_rows > 1)
    withheld_reason = "DuplicateBackpackId";
  if (withheld_reason.empty()) {
    for (const Diagnostic155& diagnostic :
         diagnostics155(state)) {
      if (diagnostic.subject == backpack_id) {
        switch (diagnostic.kind) {
          case DiagnosticKind155::InvalidBackpackLimits:
          case DiagnosticKind155::UnknownSlotItem:
          case DiagnosticKind155::EmptyStack:
          case DiagnosticKind155::StackOverLimit:
          case DiagnosticKind155::MergeableStacks:
          case DiagnosticKind155::Overweight:
          case DiagnosticKind155::SlotCapacityExceeded:
          case DiagnosticKind155::CapacityExceeded:
            withheld_reason =
                diagnostic_kind_name155(diagnostic.kind);
            break;
          default:
            break;
        }
      } else {
        // A referenced item definition that is
        // duplicated or numerically invalid withholds
        // every backpack carrying it.
        bool referenced = false;
        for (const Slot155& slot : backpack->slots)
          if (slot.item_id == diagnostic.subject)
            referenced = true;
        if (!referenced) continue;
        switch (diagnostic.kind) {
          case DiagnosticKind155::DuplicateItemId:
          case DiagnosticKind155::InvalidStackLimit:
          case DiagnosticKind155::InvalidUnitWeight:
          case DiagnosticKind155::InvalidValue:
            withheld_reason =
                diagnostic_kind_name155(diagnostic.kind);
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
    evaluation.status = detail::err155(
        "EvaluationWithheld",
        "backpack=" + backpack_id +
            ":reason=" + withheld_reason);
    return evaluation;
  }
  evaluation.withheld = false;
  evaluation.status = "ok";
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct ItemRow155 {
  std::string item_id;
  std::string name;
  std::string category;
  std::string rarity;
  std::uint32_t stack_limit = 0;
  std::int64_t unit_weight_grams = 0;
  std::int64_t value_coins = 0;
  std::uint64_t carried_units = 0;  // distinct backpacks
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<ItemRow155> item_rows155(
    const State155& state) {
  const std::vector<Diagnostic155> diagnostics =
      diagnostics155(state);
  std::vector<ItemRow155> rows;
  std::set<std::string> seen_backpacks;
  std::map<std::string, std::uint64_t> carried;
  for (const Backpack155& backpack : state.backpacks) {
    if (!seen_backpacks.insert(backpack.id).second)
      continue;
    for (const Slot155& slot : backpack.slots)
      carried[slot.item_id] += slot.count;
  }
  std::set<std::string> seen_items;
  for (std::size_t i = 0; i < state.items.size(); ++i) {
    const ItemDef155& item = state.items[i];
    ItemRow155 row;
    row.item_id = item.id;
    row.name = item.name;
    row.category = category_name155(item.category);
    row.rarity = rarity_name155(item.rarity);
    row.stack_limit = item.stack_limit;
    row.unit_weight_grams = item.unit_weight_grams;
    row.value_coins = item.value_coins;
    const auto found = carried.find(item.id);
    row.carried_units =
        found == carried.end() ? 0 : found->second;
    row.status = "ok";
    for (const Diagnostic155& diagnostic : diagnostics) {
      if (diagnostic.subject == item.id &&
          diagnostic.index == i) {
        row.status =
            diagnostic_kind_name155(diagnostic.kind);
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

struct SlotRow155 {
  std::string backpack_id;
  std::size_t slot_index = 0;
  std::string item_id;
  std::string item_name;  // empty when unknown
  std::uint32_t count = 0;
  std::uint32_t stack_limit = 0;
  std::int64_t stack_weight_grams = 0;  // known only
  std::int64_t stack_value_coins = 0;   // known only
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<SlotRow155> slot_rows155(
    const State155& state) {
  const std::vector<Diagnostic155> diagnostics =
      diagnostics155(state);
  std::vector<SlotRow155> rows;
  std::set<std::string> seen_backpacks;
  for (std::size_t i = 0; i < state.backpacks.size(); ++i) {
    const Backpack155& backpack = state.backpacks[i];
    const bool duplicate_backpack =
        !seen_backpacks.insert(backpack.id).second;
    for (std::size_t j = 0; j < backpack.slots.size();
         ++j) {
      const Slot155& slot = backpack.slots[j];
      const ItemDef155* item = state.find_item(slot.item_id);
      SlotRow155 row;
      row.backpack_id = backpack.id;
      row.slot_index = j;
      row.item_id = slot.item_id;
      row.count = slot.count;
      if (item != nullptr) {
        row.item_name = item->name;
        row.stack_limit = item->stack_limit;
        if (item->unit_weight_grams >= 0)
          row.stack_weight_grams =
              item->unit_weight_grams *
              static_cast<std::int64_t>(slot.count);
        if (item->value_coins >= 0)
          row.stack_value_coins =
              item->value_coins *
              static_cast<std::int64_t>(slot.count);
      }
      row.status = "ok";
      for (const Diagnostic155& diagnostic : diagnostics) {
        if (diagnostic.index != i ||
            diagnostic.subject != backpack.id)
          continue;
        const bool mine =
            diagnostic.sub_index == j ||
            (diagnostic.kind ==
                 DiagnosticKind155::MergeableStacks &&
             diagnostic.reference == "item:" + slot.item_id);
        if (mine) {
          row.status =
              diagnostic_kind_name155(diagnostic.kind);
          break;
        }
      }
      if (duplicate_backpack && row.status == "ok")
        row.status = "DuplicateBackpackId";
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary155 {
  std::size_t item_count = 0;
  std::size_t distinct_item_count = 0;
  std::size_t backpack_count = 0;
  std::size_t distinct_backpack_count = 0;
  std::size_t slot_count = 0;  // distinct backpacks
  std::uint64_t unit_count = 0;
  std::int64_t total_weight_grams = 0;  // known slots
  std::int64_t total_value_coins = 0;   // known slots
  std::size_t overweight_count = 0;
  std::size_t withheld_backpack_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t definition_count = 0;
  std::size_t stack_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary155 summary155(const State155& state) {
  Summary155 summary;
  summary.item_count = state.items.size();
  summary.backpack_count = state.backpacks.size();
  std::set<std::string> seen_items;
  for (const ItemDef155& item : state.items)
    if (seen_items.insert(item.id).second)
      ++summary.distinct_item_count;
  std::set<std::string> seen_backpacks;
  for (const Backpack155& backpack : state.backpacks) {
    if (!seen_backpacks.insert(backpack.id).second)
      continue;
    ++summary.distinct_backpack_count;
    summary.slot_count += backpack.slots.size();
    summary.unit_count += detail::unit_count155(backpack);
    summary.total_weight_grams +=
        detail::known_weight155(state, backpack);
    summary.total_value_coins +=
        detail::known_value155(state, backpack);
    if (evaluate_backpack155(state, backpack.id).withheld)
      ++summary.withheld_backpack_count;
  }
  const std::vector<Diagnostic155> diagnostics =
      diagnostics155(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic155& diagnostic : diagnostics) {
    switch (diagnostic.kind) {
      case DiagnosticKind155::EmptyItemName:
      case DiagnosticKind155::EmptyDescription:
      case DiagnosticKind155::EmptyBackpackName:
      case DiagnosticKind155::InvalidStackLimit:
      case DiagnosticKind155::InvalidUnitWeight:
      case DiagnosticKind155::InvalidValue:
      case DiagnosticKind155::InvalidBackpackLimits:
        ++summary.definition_count;
        break;
      case DiagnosticKind155::UnknownSlotItem:
      case DiagnosticKind155::EmptyStack:
      case DiagnosticKind155::StackOverLimit:
      case DiagnosticKind155::MergeableStacks:
        ++summary.stack_count;
        break;
      case DiagnosticKind155::Overweight:
        ++summary.overweight_count;
        ++summary.capacity_count;
        break;
      case DiagnosticKind155::SlotCapacityExceeded:
      case DiagnosticKind155::CapacityExceeded:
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
// Five item definitions, three backpack rows / two
// distinct, exactly five diagnostics: broken_pack
// is overweight (known 6500 g over a 6400 g max),
// carries two iron_sword in one slot over its
// stack limit of one, references an unknown
// mystery_box, and holds two non-full lamp_oil
// stacks that could merge; a duplicate travel_pack
// row stands last. travel_pack itself is clean
// (5750 g of 10000 g, value 142) but its total is
// withheld by name while the duplicate row stands.
// Healing trims one lamp_oil unit for the
// overweight, splits the sword stack, drops the
// unknown slot, merges the lamp_oil stacks and
// drops the duplicate: summary ok, two backpacks,
// seven slots, 26 units, 11950 g known, value 414.
inline State155 make_demo_state155() {
  State155 state;
  state.capacity = 64;
  state.max_backpacks = 16;
  state.max_slots_per_backpack = 64;
  state.items.push_back(make_item155(
      "harbor_rope", "Harbor rope", Category155::Material,
      Rarity155::Common, 20, 500, 12,
      "Tarred rope, coiled for carrying."));
  state.items.push_back(make_item155(
      "lamp_oil", "Lamp oil", Category155::Consumable,
      Rarity155::Common, 10, 300, 8,
      "A stoppered flask of lamp oil."));
  state.items.push_back(make_item155(
      "brass_key", "Brass key", Category155::Quest,
      Rarity155::Uncommon, 1, 50, 0,
      "Opens the harbor storehouse side door."));
  state.items.push_back(make_item155(
      "iron_sword", "Iron sword", Category155::Equipment,
      Rarity155::Uncommon, 1, 2500, 120,
      "A plain iron sword, well kept."));
  state.items.push_back(make_item155(
      "dried_fish", "Dried fish", Category155::Consumable,
      Rarity155::Common, 20, 200, 5,
      "Salted and dried; keeps for weeks."));

  Backpack155 travel = make_backpack155(
      "travel_pack", "Travel pack", 8, 10000);
  travel.slots.push_back(make_slot155("harbor_rope", 5));
  travel.slots.push_back(make_slot155("lamp_oil", 4));
  travel.slots.push_back(make_slot155("brass_key", 1));
  travel.slots.push_back(make_slot155("dried_fish", 10));

  Backpack155 broken = make_backpack155(
      "broken_pack", "Broken pack", 6, 6400);
  broken.slots.push_back(make_slot155("iron_sword", 2));
  broken.slots.push_back(make_slot155("mystery_box", 1));
  broken.slots.push_back(make_slot155("lamp_oil", 3));
  broken.slots.push_back(make_slot155("lamp_oil", 2));

  state.backpacks.push_back(travel);
  state.backpacks.push_back(broken);
  state.backpacks.push_back(travel);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte155(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text155(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (safe_byte155(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text155(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte155(static_cast<unsigned char>(c)))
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
    if (safe_byte155(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines155(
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
inline std::vector<std::string> split_fields155(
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
inline bool field_value155(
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
inline bool parse_u64_155(const std::string& text,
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
inline bool parse_i64_155(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_155(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag155(const std::string& text,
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
inline std::string malformed155(const std::string& where) {
  return err155("Malformed", where);
}
inline bool category_from155(const std::string& name,
                             Category155* out) {
  if (name == "consumable") {
    *out = Category155::Consumable;
    return true;
  }
  if (name == "equipment") {
    *out = Category155::Equipment;
    return true;
  }
  if (name == "material") {
    *out = Category155::Material;
    return true;
  }
  if (name == "quest") {
    *out = Category155::Quest;
    return true;
  }
  if (name == "misc") {
    *out = Category155::Misc;
    return true;
  }
  return false;
}
inline bool rarity_from155(const std::string& name,
                           Rarity155* out) {
  if (name == "common") {
    *out = Rarity155::Common;
    return true;
  }
  if (name == "uncommon") {
    *out = Rarity155::Uncommon;
    return true;
  }
  if (name == "rare") {
    *out = Rarity155::Rare;
    return true;
  }
  if (name == "epic") {
    *out = Rarity155::Epic;
    return true;
  }
  if (name == "legendary") {
    *out = Rarity155::Legendary;
    return true;
  }
  return false;
}
}  // namespace detail

inline std::string serialize155(const State155& state) {
  std::string out = "weftforge-inventory155 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_backpacks=" +
         std::to_string(state.max_backpacks);
  out += " max_slots_per_backpack=" +
         std::to_string(state.max_slots_per_backpack);
  out += "\n";
  out += "items count=" + std::to_string(state.items.size()) +
         "\n";
  for (const ItemDef155& item : state.items) {
    out += "item id=" + item.id;
    out += " name=" + detail::encode_text155(item.name);
    out += " category=";
    out += category_name155(item.category);
    out += " rarity=";
    out += rarity_name155(item.rarity);
    out += " stack_limit=" +
           std::to_string(item.stack_limit);
    out += " unit_weight_grams=" +
           std::to_string(item.unit_weight_grams);
    out += " value_coins=" +
           std::to_string(item.value_coins);
    out += " description=" +
           detail::encode_text155(item.description);
    out += "\n";
  }
  out += "backpacks count=" +
         std::to_string(state.backpacks.size()) + "\n";
  for (const Backpack155& backpack : state.backpacks) {
    out += "backpack id=" + backpack.id;
    out += " name=" + detail::encode_text155(backpack.name);
    out += " slot_capacity=" +
           std::to_string(backpack.slot_capacity);
    out += " max_weight_grams=" +
           std::to_string(backpack.max_weight_grams);
    out += " slots=" + std::to_string(backpack.slots.size());
    out += "\n";
    for (const Slot155& slot : backpack.slots) {
      out += "slot item=" + slot.item_id;
      out += " count=" + std::to_string(slot.count);
      out += "\n";
    }
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, unknown slot items,
// over-limit or mergeable stacks, overweight)
// round-trip as diagnostics.
inline std::string deserialize155(const std::string& text,
                                  State155* target) {
  if (target == nullptr)
    return detail::err155("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines155(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-inventory155 1")
    return detail::malformed155("header");
  State155 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields155(next());
    std::string authored;
    std::string capacity;
    std::string max_backpacks;
    std::string max_slots;
    if (fields.size() != 5 || fields[0] != "settings" ||
        !detail::field_value155(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value155(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value155(fields, 3, "max_backpacks",
                                &max_backpacks) ||
        !detail::field_value155(
            fields, 4, "max_slots_per_backpack", &max_slots))
      return detail::malformed155("settings");
    bool authored_only = false;
    if (!detail::parse_flag155(authored, &authored_only))
      return detail::malformed155("settings_authored_only");
    if (!authored_only)
      return detail::err155("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_155(capacity, &parsed) ||
        parsed > kMaxItems155)
      return detail::malformed155("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_155(max_backpacks, &parsed) ||
        parsed > kMaxBackpacks155)
      return detail::malformed155("settings_max_backpacks");
    candidate.max_backpacks =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_155(max_slots, &parsed) ||
        parsed > kMaxSlotsPerBackpack155)
      return detail::malformed155("settings_max_slots");
    candidate.max_slots_per_backpack =
        static_cast<std::size_t>(parsed);
  }
  std::size_t item_count = 0;
  {
    const std::string line = next();
    const std::string prefix = "items count=";
    if (line.compare(0, prefix.size(), prefix) != 0)
      return detail::malformed155("items_count_line");
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_155(line.substr(prefix.size()),
                               &parsed))
      return detail::malformed155("items_count_number");
    if (parsed > kMaxItems155)
      return detail::malformed155("items_count_range");
    item_count = static_cast<std::size_t>(parsed);
  }
  for (std::size_t i = 0; i < item_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields155(next());
    if (fields.size() != 9 || fields[0] != "item")
      return detail::malformed155("item_shape");
    ItemDef155 item;
    std::string value;
    if (!detail::field_value155(fields, 1, "id", &item.id))
      return detail::malformed155("item_id_field");
    if (!detail::field_value155(fields, 2, "name", &value) ||
        !detail::decode_text155(value, &item.name))
      return detail::malformed155("item_name_escape");
    if (!detail::field_value155(fields, 3, "category",
                                &value) ||
        !detail::category_from155(value, &item.category))
      return detail::malformed155("item_category");
    if (!detail::field_value155(fields, 4, "rarity",
                                &value) ||
        !detail::rarity_from155(value, &item.rarity))
      return detail::malformed155("item_rarity");
    std::uint64_t parsed = 0;
    if (!detail::field_value155(fields, 5, "stack_limit",
                                &value) ||
        !detail::parse_u64_155(value, &parsed) ||
        parsed > kMaxStackLimit155)
      return detail::malformed155("item_stack_limit");
    item.stack_limit = static_cast<std::uint32_t>(parsed);
    if (!detail::field_value155(
            fields, 6, "unit_weight_grams", &value) ||
        !detail::parse_i64_155(value,
                               &item.unit_weight_grams))
      return detail::malformed155("item_unit_weight");
    if (!detail::field_value155(fields, 7, "value_coins",
                                &value) ||
        !detail::parse_i64_155(value, &item.value_coins))
      return detail::malformed155("item_value");
    if (!detail::field_value155(fields, 8, "description",
                                &value) ||
        !detail::decode_text155(value, &item.description))
      return detail::malformed155("item_description_escape");
    candidate.items.push_back(item);
  }
  std::size_t backpack_count = 0;
  {
    const std::string line = next();
    const std::string prefix = "backpacks count=";
    if (line.compare(0, prefix.size(), prefix) != 0)
      return detail::malformed155("backpacks_count_line");
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_155(line.substr(prefix.size()),
                               &parsed))
      return detail::malformed155("backpacks_count_number");
    if (parsed > kMaxBackpacks155)
      return detail::malformed155("backpacks_count_range");
    backpack_count = static_cast<std::size_t>(parsed);
  }
  for (std::size_t i = 0; i < backpack_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields155(next());
    if (fields.size() != 6 || fields[0] != "backpack")
      return detail::malformed155("backpack_shape");
    Backpack155 backpack;
    std::string value;
    if (!detail::field_value155(fields, 1, "id",
                                &backpack.id))
      return detail::malformed155("backpack_id_field");
    if (!detail::field_value155(fields, 2, "name", &value) ||
        !detail::decode_text155(value, &backpack.name))
      return detail::malformed155("backpack_name_escape");
    std::uint64_t parsed = 0;
    if (!detail::field_value155(fields, 3, "slot_capacity",
                                &value) ||
        !detail::parse_u64_155(value, &parsed) ||
        parsed > kMaxSlotsPerBackpack155)
      return detail::malformed155("backpack_slot_capacity");
    backpack.slot_capacity =
        static_cast<std::size_t>(parsed);
    if (!detail::field_value155(
            fields, 4, "max_weight_grams", &value) ||
        !detail::parse_i64_155(value,
                               &backpack.max_weight_grams))
      return detail::malformed155("backpack_max_weight");
    std::uint64_t slot_count = 0;
    if (!detail::field_value155(fields, 5, "slots", &value) ||
        !detail::parse_u64_155(value, &slot_count) ||
        slot_count > kMaxSlotsPerBackpack155)
      return detail::malformed155("backpack_slots_count");
    for (std::uint64_t j = 0; j < slot_count; ++j) {
      const std::vector<std::string> slot_fields =
          detail::split_fields155(next());
      if (slot_fields.size() != 3 ||
          slot_fields[0] != "slot")
        return detail::malformed155("slot_shape");
      Slot155 slot;
      if (!detail::field_value155(slot_fields, 1, "item",
                                  &slot.item_id))
        return detail::malformed155("slot_item_field");
      std::uint64_t count = 0;
      if (!detail::field_value155(slot_fields, 2, "count",
                                  &value) ||
          !detail::parse_u64_155(value, &count) ||
          count > kMaxSlotCount155)
        return detail::malformed155("slot_count");
      slot.count = static_cast<std::uint32_t>(count);
      backpack.slots.push_back(slot);
    }
    candidate.backpacks.push_back(backpack);
  }
  if (next() != "end")
    return detail::malformed155("missing_end");
  if (at != lines.size())
    return detail::malformed155("trailing");
  const std::string error = validate_state155(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity155(
    const Diagnostic155& diagnostic) {
  return std::string(
             diagnostic_kind_name155(diagnostic.kind)) +
         "|" + diagnostic.subject + "|" +
         diagnostic.reference;
}
inline std::string commit155(State155* state,
                             State155 candidate) {
  const std::string error = validate_state155(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic155& diagnostic :
       diagnostics155(*state))
    ++before[diagnostic_identity155(diagnostic)];
  for (const Diagnostic155& diagnostic :
       diagnostics155(candidate)) {
    const std::string identity =
        diagnostic_identity155(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err155("EditCreatesDiagnostic",
                    diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline ItemDef155* mutable_item155(State155* state,
                                   const std::string& id) {
  for (ItemDef155& item : state->items)
    if (item.id == id) return &item;
  return nullptr;
}
inline Backpack155* mutable_backpack155(
    State155* state, const std::string& id) {
  for (Backpack155& backpack : state->backpacks)
    if (backpack.id == id) return &backpack;
  return nullptr;
}
inline std::string item_unknown155(const std::string& id) {
  return err155("ItemUnknown", "item=" + id);
}
inline std::string backpack_unknown155(
    const std::string& id) {
  return err155("BackpackUnknown", "backpack=" + id);
}
inline std::string slot_unknown155(
    const std::string& backpack_id, std::size_t slot) {
  return err155("SlotUnknown",
                "backpack=" + backpack_id + ":slot=" +
                    std::to_string(slot));
}
}  // namespace detail

inline std::string add_item155(State155* state,
                               const ItemDef155& item) {
  if (state == nullptr)
    return detail::err155("NullTarget", "add_item");
  State155 candidate = *state;
  candidate.items.push_back(item);
  return detail::commit155(state, std::move(candidate));
}

inline std::string remove_item155(State155* state,
                                  const std::string& id) {
  if (state == nullptr)
    return detail::err155("NullTarget", "remove_item");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown155(id);
  State155 candidate = *state;
  candidate.items.erase(
      std::remove_if(candidate.items.begin(),
                     candidate.items.end(),
                     [&id](const ItemDef155& item) {
                       return item.id == id;
                     }),
      candidate.items.end());
  return detail::commit155(state, std::move(candidate));
}

inline std::string rename_item_id155(
    State155* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err155("NullTarget", "rename_item_id");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown155(id);
  State155 candidate = *state;
  for (ItemDef155& item : candidate.items)
    if (item.id == id) item.id = new_id;
  for (Backpack155& backpack : candidate.backpacks)
    for (Slot155& slot : backpack.slots)
      if (slot.item_id == id) slot.item_id = new_id;
  return detail::commit155(state, std::move(candidate));
}

inline std::string set_item_name155(
    State155* state, const std::string& id,
    const std::string& name) {
  if (state == nullptr)
    return detail::err155("NullTarget", "set_item_name");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown155(id);
  State155 candidate = *state;
  detail::mutable_item155(&candidate, id)->name = name;
  return detail::commit155(state, std::move(candidate));
}

inline std::string set_item_category155(
    State155* state, const std::string& id,
    Category155 category) {
  if (state == nullptr)
    return detail::err155("NullTarget",
                          "set_item_category");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown155(id);
  State155 candidate = *state;
  detail::mutable_item155(&candidate, id)->category =
      category;
  return detail::commit155(state, std::move(candidate));
}

inline std::string set_item_rarity155(
    State155* state, const std::string& id,
    Rarity155 rarity) {
  if (state == nullptr)
    return detail::err155("NullTarget", "set_item_rarity");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown155(id);
  State155 candidate = *state;
  detail::mutable_item155(&candidate, id)->rarity = rarity;
  return detail::commit155(state, std::move(candidate));
}

inline std::string set_item_stack_limit155(
    State155* state, const std::string& id,
    std::uint32_t stack_limit) {
  if (state == nullptr)
    return detail::err155("NullTarget",
                          "set_item_stack_limit");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown155(id);
  State155 candidate = *state;
  detail::mutable_item155(&candidate, id)->stack_limit =
      stack_limit;
  return detail::commit155(state, std::move(candidate));
}

inline std::string set_item_unit_weight155(
    State155* state, const std::string& id,
    std::int64_t unit_weight_grams) {
  if (state == nullptr)
    return detail::err155("NullTarget",
                          "set_item_unit_weight");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown155(id);
  State155 candidate = *state;
  detail::mutable_item155(&candidate, id)
      ->unit_weight_grams = unit_weight_grams;
  return detail::commit155(state, std::move(candidate));
}

inline std::string set_item_value155(
    State155* state, const std::string& id,
    std::int64_t value_coins) {
  if (state == nullptr)
    return detail::err155("NullTarget", "set_item_value");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown155(id);
  State155 candidate = *state;
  detail::mutable_item155(&candidate, id)->value_coins =
      value_coins;
  return detail::commit155(state, std::move(candidate));
}

inline std::string set_item_description155(
    State155* state, const std::string& id,
    const std::string& description) {
  if (state == nullptr)
    return detail::err155("NullTarget",
                          "set_item_description");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown155(id);
  State155 candidate = *state;
  detail::mutable_item155(&candidate, id)->description =
      description;
  return detail::commit155(state, std::move(candidate));
}

inline std::string add_backpack155(
    State155* state, const Backpack155& backpack) {
  if (state == nullptr)
    return detail::err155("NullTarget", "add_backpack");
  State155 candidate = *state;
  candidate.backpacks.push_back(backpack);
  return detail::commit155(state, std::move(candidate));
}

inline std::string remove_backpack155(
    State155* state, const std::string& id) {
  if (state == nullptr)
    return detail::err155("NullTarget", "remove_backpack");
  if (state->find_backpack(id) == nullptr)
    return detail::backpack_unknown155(id);
  State155 candidate = *state;
  candidate.backpacks.erase(
      std::remove_if(candidate.backpacks.begin(),
                     candidate.backpacks.end(),
                     [&id](const Backpack155& backpack) {
                       return backpack.id == id;
                     }),
      candidate.backpacks.end());
  return detail::commit155(state, std::move(candidate));
}

inline std::string rename_backpack_id155(
    State155* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err155("NullTarget",
                          "rename_backpack_id");
  if (state->find_backpack(id) == nullptr)
    return detail::backpack_unknown155(id);
  State155 candidate = *state;
  for (Backpack155& backpack : candidate.backpacks)
    if (backpack.id == id) backpack.id = new_id;
  return detail::commit155(state, std::move(candidate));
}

inline std::string set_backpack_name155(
    State155* state, const std::string& id,
    const std::string& name) {
  if (state == nullptr)
    return detail::err155("NullTarget",
                          "set_backpack_name");
  if (state->find_backpack(id) == nullptr)
    return detail::backpack_unknown155(id);
  State155 candidate = *state;
  detail::mutable_backpack155(&candidate, id)->name = name;
  return detail::commit155(state, std::move(candidate));
}

inline std::string set_backpack_limits155(
    State155* state, const std::string& id,
    std::size_t slot_capacity,
    std::int64_t max_weight_grams) {
  if (state == nullptr)
    return detail::err155("NullTarget",
                          "set_backpack_limits");
  if (state->find_backpack(id) == nullptr)
    return detail::backpack_unknown155(id);
  State155 candidate = *state;
  Backpack155* backpack =
      detail::mutable_backpack155(&candidate, id);
  backpack->slot_capacity = slot_capacity;
  backpack->max_weight_grams = max_weight_grams;
  return detail::commit155(state, std::move(candidate));
}

// Add units to a backpack: existing non-full stacks
// of the item fill first, then new slots open
// chunked by the stack limit. Refused by name when
// the result would create a diagnostic (slot
// capacity, overweight, mergeable stacks).
inline std::string add_to_backpack155(
    State155* state, const std::string& backpack_id,
    const std::string& item_id, std::uint32_t count) {
  if (state == nullptr)
    return detail::err155("NullTarget", "add_to_backpack");
  if (state->find_backpack(backpack_id) == nullptr)
    return detail::backpack_unknown155(backpack_id);
  const ItemDef155* item = state->find_item(item_id);
  if (item == nullptr) return detail::item_unknown155(item_id);
  if (count == 0)
    return detail::err155(
        "AddCountInvalid",
        "backpack=" + backpack_id + ":item=" + item_id +
            ":count=0");
  if (item->stack_limit == 0)
    return detail::err155(
        "EditCreatesDiagnostic",
        detail::err155("InvalidStackLimit",
                       "subject=" + item_id +
                           ":field=stack_limit:stack_limit=0"));
  State155 candidate = *state;
  Backpack155* backpack =
      detail::mutable_backpack155(&candidate, backpack_id);
  std::uint32_t remaining = count;
  for (Slot155& slot : backpack->slots) {
    if (remaining == 0) break;
    if (slot.item_id != item_id) continue;
    if (slot.count >= item->stack_limit) continue;
    const std::uint32_t room =
        item->stack_limit - slot.count;
    const std::uint32_t moved = std::min(room, remaining);
    slot.count += moved;
    remaining -= moved;
  }
  while (remaining > 0) {
    const std::uint32_t chunk =
        std::min(item->stack_limit, remaining);
    backpack->slots.push_back(make_slot155(item_id, chunk));
    remaining -= chunk;
  }
  return detail::commit155(state, std::move(candidate));
}

// Remove units of one item, taken from the last
// stacks first; emptied slots are removed.
inline std::string remove_from_backpack155(
    State155* state, const std::string& backpack_id,
    const std::string& item_id, std::uint32_t count) {
  if (state == nullptr)
    return detail::err155("NullTarget",
                          "remove_from_backpack");
  const Backpack155* backpack =
      state->find_backpack(backpack_id);
  if (backpack == nullptr)
    return detail::backpack_unknown155(backpack_id);
  if (count == 0)
    return detail::err155(
        "RemoveCountInvalid",
        "backpack=" + backpack_id + ":item=" + item_id +
            ":count=0");
  std::uint64_t available = 0;
  for (const Slot155& slot : backpack->slots)
    if (slot.item_id == item_id) available += slot.count;
  if (available < count)
    return detail::err155(
        "InsufficientUnits",
        "backpack=" + backpack_id + ":item=" + item_id +
            ":available=" + std::to_string(available) +
            ":requested=" + std::to_string(count));
  State155 candidate = *state;
  Backpack155* edited =
      detail::mutable_backpack155(&candidate, backpack_id);
  std::uint32_t remaining = count;
  for (std::size_t j = edited->slots.size();
       j > 0 && remaining > 0; --j) {
    Slot155& slot = edited->slots[j - 1];
    if (slot.item_id != item_id) continue;
    const std::uint32_t taken =
        std::min(slot.count, remaining);
    slot.count -= taken;
    remaining -= taken;
  }
  edited->slots.erase(
      std::remove_if(edited->slots.begin(),
                     edited->slots.end(),
                     [](const Slot155& slot) {
                       return slot.count == 0;
                     }),
      edited->slots.end());
  return detail::commit155(state, std::move(candidate));
}

inline std::string set_slot_count155(
    State155* state, const std::string& backpack_id,
    std::size_t slot_index, std::uint32_t count) {
  if (state == nullptr)
    return detail::err155("NullTarget", "set_slot_count");
  const Backpack155* backpack =
      state->find_backpack(backpack_id);
  if (backpack == nullptr)
    return detail::backpack_unknown155(backpack_id);
  if (slot_index >= backpack->slots.size())
    return detail::slot_unknown155(backpack_id, slot_index);
  State155 candidate = *state;
  detail::mutable_backpack155(&candidate, backpack_id)
      ->slots[slot_index]
      .count = count;
  return detail::commit155(state, std::move(candidate));
}

inline std::string remove_slot155(
    State155* state, const std::string& backpack_id,
    std::size_t slot_index) {
  if (state == nullptr)
    return detail::err155("NullTarget", "remove_slot");
  const Backpack155* backpack =
      state->find_backpack(backpack_id);
  if (backpack == nullptr)
    return detail::backpack_unknown155(backpack_id);
  if (slot_index >= backpack->slots.size())
    return detail::slot_unknown155(backpack_id, slot_index);
  State155 candidate = *state;
  Backpack155* edited =
      detail::mutable_backpack155(&candidate, backpack_id);
  edited->slots.erase(edited->slots.begin() +
                      static_cast<std::ptrdiff_t>(slot_index));
  return detail::commit155(state, std::move(candidate));
}

// Merge one stack into another of the same item:
// moves as many units as the target stack can
// hold; an emptied source slot is removed.
inline std::string merge_stacks155(
    State155* state, const std::string& backpack_id,
    std::size_t from_slot, std::size_t to_slot) {
  if (state == nullptr)
    return detail::err155("NullTarget", "merge_stacks");
  const Backpack155* backpack =
      state->find_backpack(backpack_id);
  if (backpack == nullptr)
    return detail::backpack_unknown155(backpack_id);
  if (from_slot >= backpack->slots.size())
    return detail::slot_unknown155(backpack_id, from_slot);
  if (to_slot >= backpack->slots.size())
    return detail::slot_unknown155(backpack_id, to_slot);
  if (from_slot == to_slot)
    return detail::err155(
        "MergeSameSlot",
        "backpack=" + backpack_id + ":slot=" +
            std::to_string(from_slot));
  const Slot155& from = backpack->slots[from_slot];
  const Slot155& to = backpack->slots[to_slot];
  if (from.item_id != to.item_id)
    return detail::err155(
        "MergeItemMismatch",
        "backpack=" + backpack_id + ":from=" + from.item_id +
            ":to=" + to.item_id);
  const ItemDef155* item = state->find_item(from.item_id);
  if (item == nullptr)
    return detail::item_unknown155(from.item_id);
  if (item->stack_limit == 0 ||
      to.count >= item->stack_limit)
    return detail::err155(
        "MergeTargetFull",
        "backpack=" + backpack_id + ":item=" + from.item_id +
            ":target_count=" + std::to_string(to.count) +
            ":stack_limit=" +
            std::to_string(item->stack_limit));
  State155 candidate = *state;
  Backpack155* edited =
      detail::mutable_backpack155(&candidate, backpack_id);
  Slot155& edited_from = edited->slots[from_slot];
  Slot155& edited_to = edited->slots[to_slot];
  const std::uint32_t room =
      item->stack_limit - edited_to.count;
  const std::uint32_t moved =
      std::min(room, edited_from.count);
  edited_to.count += moved;
  edited_from.count -= moved;
  if (edited_from.count == 0)
    edited->slots.erase(
        edited->slots.begin() +
        static_cast<std::ptrdiff_t>(from_slot));
  return detail::commit155(state, std::move(candidate));
}

// Split units off one stack into a new slot at the
// end of the backpack.
inline std::string split_stack155(
    State155* state, const std::string& backpack_id,
    std::size_t slot_index, std::uint32_t count) {
  if (state == nullptr)
    return detail::err155("NullTarget", "split_stack");
  const Backpack155* backpack =
      state->find_backpack(backpack_id);
  if (backpack == nullptr)
    return detail::backpack_unknown155(backpack_id);
  if (slot_index >= backpack->slots.size())
    return detail::slot_unknown155(backpack_id, slot_index);
  const Slot155& slot = backpack->slots[slot_index];
  if (count == 0 || count >= slot.count)
    return detail::err155(
        "SplitCountInvalid",
        "backpack=" + backpack_id + ":slot=" +
            std::to_string(slot_index) + ":item=" +
            slot.item_id + ":count=" +
            std::to_string(count) + ":stack_count=" +
            std::to_string(slot.count));
  State155 candidate = *state;
  Backpack155* edited =
      detail::mutable_backpack155(&candidate, backpack_id);
  edited->slots[slot_index].count -= count;
  edited->slots.push_back(
      make_slot155(slot.item_id, count));
  return detail::commit155(state, std::move(candidate));
}

inline std::string swap_slots155(
    State155* state, const std::string& backpack_id,
    std::size_t first_slot, std::size_t second_slot) {
  if (state == nullptr)
    return detail::err155("NullTarget", "swap_slots");
  const Backpack155* backpack =
      state->find_backpack(backpack_id);
  if (backpack == nullptr)
    return detail::backpack_unknown155(backpack_id);
  if (first_slot >= backpack->slots.size())
    return detail::slot_unknown155(backpack_id, first_slot);
  if (second_slot >= backpack->slots.size())
    return detail::slot_unknown155(backpack_id, second_slot);
  State155 candidate = *state;
  Backpack155* edited =
      detail::mutable_backpack155(&candidate, backpack_id);
  std::swap(edited->slots[first_slot],
            edited->slots[second_slot]);
  return detail::commit155(state, std::move(candidate));
}

inline std::string set_capacity155(State155* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err155("NullTarget", "set_capacity");
  State155 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit155(state, std::move(candidate));
}

inline std::string set_limits155(
    State155* state, std::size_t max_backpacks,
    std::size_t max_slots_per_backpack) {
  if (state == nullptr)
    return detail::err155("NullTarget", "set_limits");
  State155 candidate = *state;
  candidate.max_backpacks = max_backpacks;
  candidate.max_slots_per_backpack =
      max_slots_per_backpack;
  return detail::commit155(state, std::move(candidate));
}

inline std::string load_demo155(State155* state) {
  if (state == nullptr)
    return detail::err155("NullTarget", "load_demo");
  State155 candidate = make_demo_state155();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear155(State155* state) {
  if (state == nullptr)
    return detail::err155("NullTarget", "clear");
  State155 candidate;
  candidate.capacity = state->capacity;
  candidate.max_backpacks = state->max_backpacks;
  candidate.max_slots_per_backpack =
      state->max_slots_per_backpack;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

// Heal the first diagnostic, one at a time. The
// heal must strictly reduce the diagnostic count
// or it is refused byte-identical. Placeholder
// names, descriptions, limits and trims are
// authored and disclosed through the healed line:
// an over-limit stack splits its excess into new
// slots when capacity allows and is clamped
// (units dropped, disclosed) when it does not; an
// overweight backpack trims units from its last
// known slots backwards until it fits.
inline std::string heal_first155(State155* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err155("NullTarget", "heal_first");
  const std::vector<Diagnostic155> diagnostics =
      diagnostics155(*state);
  if (diagnostics.empty())
    return detail::err155("NoDiagnostic", "heal_first");
  const Diagnostic155 first = diagnostics.front();
  State155 candidate = *state;
  std::string action;
  const auto item_at = [&candidate,
                        &first]() -> ItemDef155* {
    if (first.index >= candidate.items.size())
      return nullptr;
    return &candidate.items[first.index];
  };
  const auto backpack_at = [&candidate,
                            &first]() -> Backpack155* {
    if (first.index >= candidate.backpacks.size())
      return nullptr;
    return &candidate.backpacks[first.index];
  };
  switch (first.kind) {
    case DiagnosticKind155::CapacityExceeded: {
      if (first.subject == "table") {
        candidate.capacity = candidate.items.size();
        action = "raised authored item capacity to " +
                 std::to_string(candidate.capacity);
      } else if (first.subject == "backpacks") {
        candidate.max_backpacks =
            candidate.backpacks.size();
        action = "raised authored max backpacks to " +
                 std::to_string(candidate.max_backpacks);
      } else {
        Backpack155* backpack = backpack_at();
        if (backpack == nullptr) break;
        candidate.max_slots_per_backpack =
            backpack->slots.size();
        action = "raised authored max slots per "
                 "backpack to " +
                 std::to_string(
                     candidate.max_slots_per_backpack);
      }
      break;
    }
    case DiagnosticKind155::DuplicateItemId: {
      if (item_at() == nullptr) break;
      candidate.items.erase(
          candidate.items.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate item row " +
               first.subject + " (first row kept)";
      break;
    }
    case DiagnosticKind155::DuplicateBackpackId: {
      if (backpack_at() == nullptr) break;
      candidate.backpacks.erase(
          candidate.backpacks.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate backpack row " +
               first.subject + " (first row kept)";
      break;
    }
    case DiagnosticKind155::EmptyItemName: {
      ItemDef155* item = item_at();
      if (item == nullptr) break;
      item->name = item->id;
      action = "authored placeholder item name " + item->id +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind155::EmptyDescription: {
      ItemDef155* item = item_at();
      if (item == nullptr) break;
      item->description =
          "Authored placeholder description for " +
          item->id + ".";
      action = "authored placeholder description for " +
               item->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind155::EmptyBackpackName: {
      Backpack155* backpack = backpack_at();
      if (backpack == nullptr) break;
      backpack->name = backpack->id;
      action = "authored placeholder backpack name " +
               backpack->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind155::InvalidStackLimit: {
      ItemDef155* item = item_at();
      if (item == nullptr) break;
      std::uint32_t widest = 1;
      for (const Backpack155& backpack : candidate.backpacks)
        for (const Slot155& slot : backpack.slots)
          if (slot.item_id == item->id)
            widest = std::max(widest, slot.count);
      item->stack_limit = widest;
      action = "authored stack limit " +
               std::to_string(widest) + " for " + item->id +
               " (widest carried stack, disclosed)";
      break;
    }
    case DiagnosticKind155::InvalidUnitWeight: {
      ItemDef155* item = item_at();
      if (item == nullptr) break;
      item->unit_weight_grams = 0;
      action = "authored weightless placeholder unit "
               "weight 0 g for " +
               item->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind155::InvalidValue: {
      ItemDef155* item = item_at();
      if (item == nullptr) break;
      item->value_coins = 0;
      action = "authored placeholder value 0 coins for " +
               item->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind155::InvalidBackpackLimits: {
      Backpack155* backpack = backpack_at();
      if (backpack == nullptr) break;
      if (backpack->slot_capacity == 0)
        backpack->slot_capacity =
            std::max<std::size_t>(1, backpack->slots.size());
      if (backpack->max_weight_grams <= 0)
        backpack->max_weight_grams = std::max<std::int64_t>(
            1, detail::known_weight155(candidate, *backpack));
      action = "authored placeholder limits for " +
               backpack->id + " (slot capacity " +
               std::to_string(backpack->slot_capacity) +
               ", max weight " +
               std::to_string(backpack->max_weight_grams) +
               " g, disclosed placeholders)";
      break;
    }
    case DiagnosticKind155::SlotCapacityExceeded: {
      Backpack155* backpack = backpack_at();
      if (backpack == nullptr) break;
      backpack->slot_capacity = backpack->slots.size();
      action = "raised authored slot capacity of " +
               backpack->id + " to " +
               std::to_string(backpack->slot_capacity) +
               " (disclosed)";
      break;
    }
    case DiagnosticKind155::Overweight: {
      Backpack155* backpack = backpack_at();
      if (backpack == nullptr) break;
      std::uint64_t trimmed = 0;
      std::string trimmed_item;
      while (detail::known_weight155(candidate, *backpack) >
             backpack->max_weight_grams) {
        bool progressed = false;
        for (std::size_t j = backpack->slots.size(); j > 0;
             --j) {
          Slot155& slot = backpack->slots[j - 1];
          const ItemDef155* item =
              candidate.find_item(slot.item_id);
          if (item == nullptr ||
              item->unit_weight_grams <= 0 ||
              slot.count == 0)
            continue;
          const std::int64_t over =
              detail::known_weight155(candidate, *backpack) -
              backpack->max_weight_grams;
          const std::uint64_t needed = static_cast<
              std::uint64_t>(
              (over + item->unit_weight_grams - 1) /
              item->unit_weight_grams);
          const std::uint32_t take = static_cast<
              std::uint32_t>(std::min<std::uint64_t>(
              needed, slot.count));
          slot.count -= take;
          trimmed += take;
          trimmed_item = slot.item_id;
          progressed = true;
          break;
        }
        if (!progressed) break;
      }
      backpack->slots.erase(
          std::remove_if(backpack->slots.begin(),
                         backpack->slots.end(),
                         [](const Slot155& slot) {
                           return slot.count == 0;
                         }),
          backpack->slots.end());
      action = "trimmed " + std::to_string(trimmed) +
               " unit(s) of " + trimmed_item + " from " +
               backpack->id +
               " to fit its authored max weight "
               "(disclosed trim)";
      break;
    }
    case DiagnosticKind155::UnknownSlotItem:
    case DiagnosticKind155::EmptyStack: {
      Backpack155* backpack = backpack_at();
      if (backpack == nullptr ||
          first.sub_index >= backpack->slots.size())
        break;
      const Slot155 slot = backpack->slots[first.sub_index];
      backpack->slots.erase(
          backpack->slots.begin() +
          static_cast<std::ptrdiff_t>(first.sub_index));
      action = std::string("removed ") +
               (first.kind ==
                        DiagnosticKind155::UnknownSlotItem
                    ? "unknown-item"
                    : "empty") +
               " slot " + slot.item_id + " x" +
               std::to_string(slot.count) + " from " +
               backpack->id + " (disclosed removal)";
      break;
    }
    case DiagnosticKind155::StackOverLimit: {
      Backpack155* backpack = backpack_at();
      if (backpack == nullptr ||
          first.sub_index >= backpack->slots.size())
        break;
      Slot155& slot = backpack->slots[first.sub_index];
      const ItemDef155* item =
          candidate.find_item(slot.item_id);
      if (item == nullptr || item->stack_limit == 0) break;
      const std::uint32_t excess =
          slot.count - item->stack_limit;
      const std::size_t chunks =
          (excess + item->stack_limit - 1) /
          item->stack_limit;
      const bool fits =
          backpack->slots.size() + chunks <=
              backpack->slot_capacity &&
          backpack->slots.size() + chunks <=
              candidate.max_slots_per_backpack;
      if (fits) {
        // Copy the id first: push_back may reallocate
        // the slot vector under the reference.
        const std::string item_id = slot.item_id;
        slot.count = item->stack_limit;
        std::uint32_t remaining = excess;
        while (remaining > 0) {
          const std::uint32_t chunk =
              std::min(item->stack_limit, remaining);
          backpack->slots.push_back(
              make_slot155(item_id, chunk));
          remaining -= chunk;
        }
        action = "split over-limit stack " + item_id +
                 " in " + backpack->id + " into " +
                 std::to_string(chunks + 1) +
                 " slot(s) (units preserved)";
      } else {
        slot.count = item->stack_limit;
        action = "clamped over-limit stack " +
                 slot.item_id + " in " + backpack->id +
                 " to its stack limit, dropping " +
                 std::to_string(excess) +
                 " unit(s) (disclosed drop; no slot "
                 "capacity to split into)";
      }
      break;
    }
    case DiagnosticKind155::MergeableStacks: {
      Backpack155* backpack = backpack_at();
      if (backpack == nullptr) break;
      const std::string item_id =
          first.reference.substr(5);  // "item:<id>"
      const ItemDef155* item =
          candidate.find_item(item_id);
      if (item == nullptr) break;
      std::uint64_t partial_units = 0;
      for (const Slot155& slot : backpack->slots) {
        if (slot.item_id != item_id || slot.count == 0)
          continue;
        if (item->stack_limit > 0 &&
            slot.count >= item->stack_limit)
          continue;
        partial_units += slot.count;
      }
      std::vector<Slot155> kept;
      for (const Slot155& slot : backpack->slots) {
        const bool partial =
            slot.item_id == item_id && slot.count > 0 &&
            (item->stack_limit == 0 ||
             slot.count < item->stack_limit);
        if (!partial) kept.push_back(slot);
      }
      std::uint64_t remaining = partial_units;
      while (remaining > 0) {
        const std::uint64_t chunk =
            item->stack_limit == 0
                ? remaining
                : std::min<std::uint64_t>(item->stack_limit,
                                          remaining);
        kept.push_back(make_slot155(
            item_id, static_cast<std::uint32_t>(chunk)));
        remaining -= chunk;
      }
      backpack->slots = kept;
      action = "merged partial " + item_id + " stacks in " +
               backpack->id + " into fewer slots (units "
               "preserved)";
      break;
    }
  }
  if (action.empty())
    return detail::err155("HealRefused", first.detail);
  const std::string error = validate_state155(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count155(candidate) >= diagnostics.size())
    return detail::err155(
        "HealNotReducing",
        first.detail + ":before=" +
            std::to_string(diagnostics.size()) + ":after=" +
            std::to_string(diagnostic_count155(candidate)));
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(
                  diagnostic_kind_name155(first.kind)) +
              ": " + action;
  return "";
}

// ---- Honest-gap claims -----------------------------
inline std::string claim_runtime_pickup155() {
  return detail::err155(
      "RuntimePickupNotDone",
      "authored_data_only:no_item_picked_up:no_item_"
      "dropped:no_world_touched");
}
inline std::string claim_economy155() {
  return detail::err155(
      "EconomyNotDone",
      "value_coins=authored_number:nothing_bought_or_"
      "sold:no_pricing");
}
inline std::string claim_persistence155() {
  return detail::err155(
      "PersistenceNotDone",
      "serialize155=canonical_in_memory_text:not_a_saved_"
      "format");
}
inline std::string claim_real_window155() {
  return detail::err155(
      "RealWindowNotVerified",
      "headless_imgui_only:real_click=NOT_VERIFIED:gpu="
      "NOT_VERIFIED");
}

inline std::string describe155(const State155& state) {
  const Summary155 summary = summary155(state);
  std::string out = "inventory155";
  out += " items=" + std::to_string(summary.item_count);
  out += " distinct_items=" +
         std::to_string(summary.distinct_item_count);
  out += " backpacks=" +
         std::to_string(summary.backpack_count);
  out += " distinct_backpacks=" +
         std::to_string(summary.distinct_backpack_count);
  out += " slots=" + std::to_string(summary.slot_count);
  out += " units=" + std::to_string(summary.unit_count);
  out += " total_weight_grams=" +
         std::to_string(summary.total_weight_grams);
  out += " total_value_coins=" +
         std::to_string(summary.total_value_coins);
  out += " overweight=" +
         std::to_string(summary.overweight_count);
  out += " withheld_backpacks=" +
         std::to_string(summary.withheld_backpack_count);
  out += " diagnostics=" +
         std::to_string(summary.diagnostic_count);
  out += " summary=" + summary.status;
  out += " capacity=" + std::to_string(state.capacity);
  out += " authored_only=";
  out += state.authored_only ? "true" : "false";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " runtime_pickup=NOT_DONE";
  out += " economy=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
struct Probe155 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t item_count = 0;
  std::size_t backpack_count = 0;
  std::size_t slot_count = 0;
  std::uint64_t unit_count = 0;
  std::int64_t total_weight_grams = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  Summary155 summary;
  std::vector<ItemRow155> item_rows;
  std::vector<SlotRow155> slot_rows;
  std::vector<Diagnostic155> diagnostics;
};

struct SectionResult155 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t item_rows_shown = 0;
  std::size_t slot_rows_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t weight_bars_shown = 0;
};

namespace detail {
inline void apply_edit155(State155* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline void status_text155(const std::string& status) {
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
inline std::string unique_item_id155(const State155& state,
                                     const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_item(buf) == nullptr) return buf;
  }
}
inline std::string unique_backpack_id155(
    const State155& state, const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_backpack(buf) == nullptr) return buf;
  }
}
}  // namespace detail

inline SectionResult155 render_section155(
    State155* state, Probe155* probe = nullptr) {
  SectionResult155 result;
  Probe155 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe155();
  if (state == nullptr) {
    result.error =
        detail::err155("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Backpack / items (155)";

  ImGui::Separator();
  ImGui::TextUnformatted("Backpack / items (155)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Quest / Dialogue; authored_only, "
      "runtime pickup NOT_DONE, economy NOT_DONE, "
      "real window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##155"))
    detail::apply_edit155(
        state, load_demo155(state),
        "loaded authored demo (5 item definitions, 3 "
        "backpack rows, 2 distinct, 5 named "
        "diagnostics; authored data only, nothing is "
        "picked up)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##155"))
    detail::apply_edit155(state, clear155(state),
                          "cleared to no items or "
                          "backpacks");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##155")) {
    std::string healed;
    const std::string error = heal_first155(state, &healed);
    detail::apply_edit155(
        state, error,
        "healed " + healed +
            " (placeholders are disclosed)");
  }
  if (ImGui::SmallButton("Add Item##155")) {
    const std::string id =
        detail::unique_item_id155(*state, "item");
    detail::apply_edit155(
        state,
        add_item155(state,
                    make_item155(id, id, Category155::Misc,
                                 Rarity155::Common, 10, 100,
                                 1,
                                 "Authored item "
                                 "description.")),
        "added item definition " + id);
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Backpack##155")) {
    const std::string id =
        detail::unique_backpack_id155(*state, "backpack");
    detail::apply_edit155(
        state,
        add_backpack155(state,
                        make_backpack155(id, id, 8, 20000)),
        "added backpack " + id);
  }

  const std::vector<ItemRow155> item_rows =
      item_rows155(*state);
  const std::vector<SlotRow155> slot_rows =
      slot_rows155(*state);
  const std::vector<Diagnostic155> diagnostics =
      diagnostics155(*state);
  const Summary155 summary = summary155(*state);
  probe->item_rows = item_rows;
  probe->slot_rows = slot_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->item_count = summary.item_count;
  probe->backpack_count = summary.backpack_count;
  probe->slot_count = summary.slot_count;
  probe->unit_count = summary.unit_count;
  probe->total_weight_grams = summary.total_weight_grams;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu item definitions (%zu distinct), %zu "
      "backpacks (%zu distinct, %zu slots, %llu units, "
      "known weight %lld g, known value %lld coins, "
      "%zu overweight, %zu withheld), capacity %zu, "
      "%zu diagnostics (%zu definition, %zu stack, %zu "
      "capacity), summary %s",
      summary.item_count, summary.distinct_item_count,
      summary.backpack_count,
      summary.distinct_backpack_count, summary.slot_count,
      static_cast<unsigned long long>(summary.unit_count),
      static_cast<long long>(summary.total_weight_grams),
      static_cast<long long>(summary.total_value_coins),
      summary.overweight_count,
      summary.withheld_backpack_count, state->capacity,
      summary.diagnostic_count, summary.definition_count,
      summary.stack_count, summary.capacity_count,
      summary.status.c_str());
  ImGui::PopStyleColor();

  // Weight bars: one per backpack row; the fill is
  // the known total weight against the authored max
  // weight. Withheld rows are grey and named, never
  // shown as a share.
  if (!state->backpacks.empty()) {
    const float label_w = 360.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h *
            static_cast<float>(state->backpacks.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##inventory155_weight", ImVec2(0.0f, canvas_h),
            true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float bar_x = origin.x + label_w;
      const float bar_w = std::max(
          80.0f, ImGui::GetContentRegionAvail().x - label_w -
                     330.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "backpack (slots, units)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "known weight / authored max weight");
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->backpacks.size();
           ++i) {
        const Backpack155& backpack = state->backpacks[i];
        const bool duplicate =
            !seen.insert(backpack.id).second;
        const BackpackEvaluation155 evaluation =
            evaluate_backpack155(*state, backpack.id);
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        char label[320];
        std::snprintf(
            label, sizeof(label), "%s (%zu slots, %llu units)",
            backpack.id.c_str(), backpack.slots.size(),
            static_cast<unsigned long long>(
                detail::unit_count155(backpack)));
        draw->AddText(
            ImVec2(origin.x + 4.0f, y + 7.0f),
            IM_COL32(215, 218, 226, 255), label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w,
                             y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.max_weight_grams > 0) {
          const float fraction = std::min(
              1.0f,
              static_cast<float>(
                  evaluation.total_weight_grams) /
                  static_cast<float>(
                      evaluation.max_weight_grams));
          const ImU32 colour =
              fraction >= 0.9f
                  ? IM_COL32(240, 200, 90, 255)
                  : IM_COL32(90, 200, 110, 255);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * fraction, bar_max.y),
              colour);
        }
        draw->AddRect(bar_min, bar_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        std::string note_text;
        if (duplicate) {
          note_text = "withheld: DuplicateBackpackId";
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
              std::to_string(evaluation.total_weight_grams) +
              " / " +
              std::to_string(evaluation.max_weight_grams) +
              " g, value " +
              std::to_string(evaluation.total_value_coins);
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s",
                      note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.weight_bars_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Weight bars: authored rows only; withheld "
        "backpacks are grey and named, no item is "
        "picked up and nothing is priced.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic155& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!item_rows.empty() &&
      ImGui::BeginTable("##inventory155_items", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Item", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Category", ImGuiTableColumnFlags_WidthFixed,
        120.0f);
    ImGui::TableSetupColumn(
        "Stack", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Unit g", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Value", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Carried", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const ItemRow155& row : item_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.item_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::Text("%s/%s", row.category.c_str(),
                  row.rarity.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%u", row.stack_limit);
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%lld",
                  static_cast<long long>(
                      row.unit_weight_grams));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld", static_cast<long long>(row.value_coins));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%llu",
                  static_cast<unsigned long long>(
                      row.carried_units));
      ImGui::TableSetColumnIndex(6);
      detail::status_text155(row.status);
      ++result.item_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!slot_rows.empty() &&
      ImGui::BeginTable("##inventory155_slots", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Backpack", ImGuiTableColumnFlags_WidthFixed,
        170.0f);
    ImGui::TableSetupColumn(
        "Slot", ImGuiTableColumnFlags_WidthFixed, 60.0f);
    ImGui::TableSetupColumn(
        "Item", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Count", ImGuiTableColumnFlags_WidthFixed, 110.0f);
    ImGui::TableSetupColumn(
        "Weight g", ImGuiTableColumnFlags_WidthFixed,
        110.0f);
    ImGui::TableSetupColumn(
        "Value", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const SlotRow155& row : slot_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.backpack_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::Text("%zu", row.slot_index);
      ImGui::TableSetColumnIndex(2);
      ImGui::TextUnformatted(row.item_id.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%u/%u", row.count, row.stack_limit);
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld",
                  static_cast<long long>(
                      row.stack_weight_grams));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%lld",
                  static_cast<long long>(
                      row.stack_value_coins));
      ImGui::TableSetColumnIndex(6);
      detail::status_text155(row.status);
      ++result.slot_rows_shown;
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
  probe->footer = describe155(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::inventory155
