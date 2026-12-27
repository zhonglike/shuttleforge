#pragma once

// Shuttleforge editor, 159th cut B group
// (2026-12-27): crafting / recipe definition
// upgrade (recipe definitions, material and
// output entries, station and duration data
// layer), mounted as a section of the existing
// Quest / Dialogue panel (panels79 draw_quest
// over quest64, directly below the shop158
// section and above the skill156 section), not a
// new panel: no crafting panel exists in the
// registry, and Quest / Dialogue is the panel
// that already authors the item table (155) and
// the shops stocking it (158), so recipes live
// beside the item definitions they reference.
// Registry stays 68, the editor i18n table stays
// 114 entries and the CJK atlas merge stays 359
// (English section copy, ripple zero asserted in
// tests). editor_app.cpp unchanged.
//
// What this adds (no prior crafting data layer;
// the item definitions are the inventory155 rows,
// reused verbatim so a recipe entry references
// the same item shape the backpack authors):
//   - item definitions: the inventory155
//     ItemDef155 rows (id / name / category /
//     rarity / stack limit / unit weight grams /
//     value coins / description). Only the fields
//     crafting reads are diagnosed here (duplicate
//     id, empty name, negative value); stack and
//     weight stay inventory155's diagnostics;
//   - recipe definitions: id / name / crafting
//     station kind (workbench, forge, alchemy,
//     kitchen, campfire, loom) / authored craft
//     duration milliseconds (zero is an instant
//     craft, legitimate; negative is a diagnostic)
//     / material entries and output entries of
//     (item reference, quantity). A quantity must
//     be positive: zero or negative is a
//     diagnostic, never silently treated as one.
//     An item that is both a material and an
//     output of the same recipe is a self-loop
//     diagnostic, named, never guessed away;
//   - value data layer: material units, output
//     units, material value, output value and net
//     value (output minus material, from the item
//     definition values) are pure functions of the
//     authored rows, withheld by name when a
//     diagnostic makes them untrustworthy, never
//     guessed. A negative net value (crafting at a
//     value loss) is authored and legitimate,
//     never diagnosed;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / shop158 paradigm),
//     16 kinds: duplicate item / recipe id, empty
//     item / recipe name, invalid item value,
//     empty materials, empty outputs, invalid
//     duration, unknown material / output item,
//     duplicate material / output entry, invalid
//     material / output quantity, material-output
//     self-loop and authored capacity exceeded.
//     Each is named and can be healed one at a
//     time, strictly reducing the count, until
//     summary ok; placeholder heals are disclosed
//     in the healed line;
//   - every edit transactional: the candidate is
//     validated whole and refused by name if it
//     would create a diagnostic that was not there
//     before; a refusal leaves the state
//     byte-identical (serialize159). Pre-existing
//     diagnostics never block unrelated edits or
//     heals; renaming an item id rewrites material
//     and output references in the same
//     transaction;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings /
//     count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: runtime crafting NOT_DONE
// (nothing here consumes materials, produces
// outputs, runs a duration or touches a game
// world; recipes are authored data and pure
// functions only), persistence NOT_DONE
// (serialize159 is canonical in-memory text, not
// a saved format), real window / real click /
// GPU NOT_VERIFIED. A3 unauthorized, no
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

namespace wf::editor::craft159 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInQuestPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeCraftingDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredRecipeOnly = true;
inline constexpr std::size_t kAppPanelCount159 = 68;
inline constexpr std::size_t kI18nEntryCount159 = 114;
inline constexpr std::size_t kCjkMergeCount159 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxItems159 = 256;
inline constexpr std::size_t kMaxRecipes159 = 128;
inline constexpr std::size_t kMaxEntriesPerRecipe159 = 512;
inline constexpr std::size_t kMaxIdLength159 = 64;
inline constexpr std::size_t kMaxNameLength159 = 128;
inline constexpr std::size_t kMaxDescriptionLength159 = 512;
inline constexpr std::uint32_t kMaxStackLimit159 = 100000;
inline constexpr std::int64_t kMaxUnitWeightGrams159 =
    10000000LL;
inline constexpr std::int64_t kMaxValueCoins159 =
    1000000000LL;
inline constexpr std::int64_t kMaxQuantity159 = 100000LL;
inline constexpr std::int64_t kMaxDurationMs159 =
    31622400000LL;

enum class Station159 {
  Workbench,
  Forge,
  Alchemy,
  Kitchen,
  Campfire,
  Loom,
};

inline const char* station_name159(Station159 station) {
  switch (station) {
    case Station159::Workbench: return "workbench";
    case Station159::Forge: return "forge";
    case Station159::Alchemy: return "alchemy";
    case Station159::Kitchen: return "kitchen";
    case Station159::Campfire: return "campfire";
    case Station159::Loom: return "loom";
  }
  return "workbench";
}

enum class DiagnosticKind159 {
  DuplicateItemId,
  DuplicateRecipeId,
  EmptyItemName,
  EmptyRecipeName,
  InvalidItemValue,
  EmptyMaterials,
  EmptyOutputs,
  InvalidDuration,
  UnknownMaterial,
  UnknownOutput,
  DuplicateMaterial,
  DuplicateOutput,
  InvalidMaterialQuantity,
  InvalidOutputQuantity,
  SelfLoop,
  CapacityExceeded,
};

inline const char* diagnostic_kind_name159(
    DiagnosticKind159 kind) {
  switch (kind) {
    case DiagnosticKind159::DuplicateItemId:
      return "DuplicateItemId";
    case DiagnosticKind159::DuplicateRecipeId:
      return "DuplicateRecipeId";
    case DiagnosticKind159::EmptyItemName:
      return "EmptyItemName";
    case DiagnosticKind159::EmptyRecipeName:
      return "EmptyRecipeName";
    case DiagnosticKind159::InvalidItemValue:
      return "InvalidItemValue";
    case DiagnosticKind159::EmptyMaterials:
      return "EmptyMaterials";
    case DiagnosticKind159::EmptyOutputs:
      return "EmptyOutputs";
    case DiagnosticKind159::InvalidDuration:
      return "InvalidDuration";
    case DiagnosticKind159::UnknownMaterial:
      return "UnknownMaterial";
    case DiagnosticKind159::UnknownOutput:
      return "UnknownOutput";
    case DiagnosticKind159::DuplicateMaterial:
      return "DuplicateMaterial";
    case DiagnosticKind159::DuplicateOutput:
      return "DuplicateOutput";
    case DiagnosticKind159::InvalidMaterialQuantity:
      return "InvalidMaterialQuantity";
    case DiagnosticKind159::InvalidOutputQuantity:
      return "InvalidOutputQuantity";
    case DiagnosticKind159::SelfLoop:
      return "SelfLoop";
    case DiagnosticKind159::CapacityExceeded:
      return "CapacityExceeded";
  }
  return "UnknownDiagnostic";
}

namespace detail {
inline std::string err159(const char* name,
                          const std::string& ctx) {
  return std::string("Craft159") + name + ":" + ctx;
}
// Item / recipe / reference id: [a-z][a-z0-9_]*
// within the length cap.
inline bool valid_id159(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength159)
    return false;
  if (id.front() < 'a' || id.front() > 'z') return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
  }
  return true;
}
inline bool blank159(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free159(const std::string& text) {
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
using ItemDef159 = inventory155::ItemDef155;
using Category159 = inventory155::Category155;
using Rarity159 = inventory155::Rarity155;

struct Entry159 {
  std::string item_id;
  // Authored quantity. Must be positive; zero or
  // negative is an invalid-quantity diagnostic,
  // never silently treated as one. An unknown
  // item id is an unknown material / output
  // diagnostic.
  std::int64_t quantity = 1;
  bool operator==(const Entry159& o) const {
    return item_id == o.item_id && quantity == o.quantity;
  }
};

struct Recipe159 {
  std::string id;
  std::string name;
  Station159 station = Station159::Workbench;
  // Authored craft duration in milliseconds. Zero
  // is an instant craft, legitimate; negative is
  // InvalidDuration. Nothing here runs it.
  std::int64_t duration_ms = 1000;
  std::vector<Entry159> materials;
  std::vector<Entry159> outputs;
  bool operator==(const Recipe159& o) const {
    return id == o.id && name == o.name &&
           station == o.station &&
           duration_ms == o.duration_ms &&
           materials == o.materials && outputs == o.outputs;
  }
};

struct State159 {
  std::size_t capacity = 64;  // authored item rows
  std::size_t max_recipes = 32;
  // Authored entries bound per recipe, materials
  // and outputs combined.
  std::size_t max_entries_per_recipe = 32;
  std::vector<ItemDef159> items;
  std::vector<Recipe159> recipes;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateItemId / DuplicateRecipeId
  // diagnostic, never silently used.
  const ItemDef159* find_item(const std::string& id) const {
    for (const ItemDef159& item : items)
      if (item.id == id) return &item;
    return nullptr;
  }
  const Recipe159* find_recipe(const std::string& id) const {
    for (const Recipe159& recipe : recipes)
      if (recipe.id == id) return &recipe;
    return nullptr;
  }
  bool operator==(const State159& o) const {
    return capacity == o.capacity &&
           max_recipes == o.max_recipes &&
           max_entries_per_recipe ==
               o.max_entries_per_recipe &&
           items == o.items && recipes == o.recipes &&
           authored_only == o.authored_only;
  }
};

inline State159 make_default_state159() {
  return State159();
}

inline ItemDef159 make_item159(
    const std::string& id, const std::string& name,
    Category159 category, Rarity159 rarity,
    std::uint32_t stack_limit,
    std::int64_t unit_weight_grams,
    std::int64_t value_coins,
    const std::string& description) {
  return inventory155::make_item155(
      id, name, category, rarity, stack_limit,
      unit_weight_grams, value_coins, description);
}

inline Entry159 make_entry159(const std::string& item_id,
                              std::int64_t quantity) {
  Entry159 entry;
  entry.item_id = item_id;
  entry.quantity = quantity;
  return entry;
}

inline Recipe159 make_recipe159(const std::string& id,
                                const std::string& name,
                                Station159 station,
                                std::int64_t duration_ms) {
  Recipe159 recipe;
  recipe.id = id;
  recipe.name = name;
  recipe.station = station;
  recipe.duration_ms = duration_ms;
  return recipe;
}

// ---- Value data layer ------------------------------
// Pure integer functions of the authored rows.
// Known side value sums quantity times the item
// definition value over first-occurrence entries
// whose item is defined with a non-negative value
// and a positive quantity; unknown, duplicate or
// invalid entries contribute nothing and are
// diagnosed / withheld by name, never guessed.
namespace detail {
inline std::int64_t side_unit_count159(
    const std::vector<Entry159>& entries) {
  std::int64_t total = 0;
  for (const Entry159& entry : entries)
    if (entry.quantity > 0) total += entry.quantity;
  return total;
}
inline std::int64_t known_side_value159(
    const State159& state,
    const std::vector<Entry159>& entries) {
  std::int64_t total = 0;
  std::set<std::string> seen;
  for (const Entry159& entry : entries) {
    if (!seen.insert(entry.item_id).second) continue;
    const ItemDef159* item = state.find_item(entry.item_id);
    if (item == nullptr || entry.quantity <= 0 ||
        item->value_coins < 0)
      continue;
    total += entry.quantity * item->value_coins;
  }
  return total;
}
}  // namespace detail

inline std::int64_t material_units159(
    const Recipe159& recipe) {
  return detail::side_unit_count159(recipe.materials);
}
inline std::int64_t output_units159(
    const Recipe159& recipe) {
  return detail::side_unit_count159(recipe.outputs);
}
inline std::int64_t material_value159(
    const State159& state, const Recipe159& recipe) {
  return detail::known_side_value159(state,
                                     recipe.materials);
}
inline std::int64_t output_value159(
    const State159& state, const Recipe159& recipe) {
  return detail::known_side_value159(state, recipe.outputs);
}
// Net value may be negative: crafting at a value
// loss is authored and legitimate.
inline std::int64_t net_value159(const State159& state,
                                 const Recipe159& recipe) {
  return output_value159(state, recipe) -
         material_value159(state, recipe);
}

// Structural validation only. Duplicate ids,
// unknown items, self-loops, empty sides and
// friends are diagnostics (below), not structural
// invalidity, so a diagnostic state still
// validates and round-trips.
inline std::string validate_state159(const State159& state) {
  if (!state.authored_only)
    return detail::err159("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxItems159)
    return detail::err159(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_recipes < 1 ||
      state.max_recipes > kMaxRecipes159)
    return detail::err159(
        "MaxRecipesInvalid",
        "max_recipes=" + std::to_string(state.max_recipes));
  if (state.max_entries_per_recipe < 1 ||
      state.max_entries_per_recipe >
          kMaxEntriesPerRecipe159)
    return detail::err159(
        "MaxEntriesInvalid",
        "max_entries_per_recipe=" +
            std::to_string(state.max_entries_per_recipe));
  if (state.items.size() > kMaxItems159)
    return detail::err159(
        "ItemCountOverCap",
        "count=" + std::to_string(state.items.size()));
  if (state.recipes.size() > kMaxRecipes159)
    return detail::err159(
        "RecipeCountOverCap",
        "count=" + std::to_string(state.recipes.size()));
  for (const ItemDef159& item : state.items) {
    if (!detail::valid_id159(item.id))
      return detail::err159("ItemIdInvalid",
                            "id=" + item.id);
    if (item.name.size() > kMaxNameLength159 ||
        !detail::control_free159(item.name))
      return detail::err159("ItemNameInvalid",
                            "id=" + item.id);
    if (item.stack_limit > kMaxStackLimit159)
      return detail::err159("StackLimitInvalid",
                            "id=" + item.id);
    if (item.unit_weight_grams < -kMaxUnitWeightGrams159 ||
        item.unit_weight_grams > kMaxUnitWeightGrams159)
      return detail::err159("UnitWeightInvalid",
                            "id=" + item.id);
    if (item.value_coins < -kMaxValueCoins159 ||
        item.value_coins > kMaxValueCoins159)
      return detail::err159("ValueInvalid",
                            "id=" + item.id);
    if (item.description.size() >
            kMaxDescriptionLength159 ||
        !detail::control_free159(item.description))
      return detail::err159("DescriptionInvalid",
                            "id=" + item.id);
  }
  for (const Recipe159& recipe : state.recipes) {
    if (!detail::valid_id159(recipe.id))
      return detail::err159("RecipeIdInvalid",
                            "id=" + recipe.id);
    if (recipe.name.size() > kMaxNameLength159 ||
        !detail::control_free159(recipe.name))
      return detail::err159("RecipeNameInvalid",
                            "id=" + recipe.id);
    if (recipe.duration_ms < -kMaxDurationMs159 ||
        recipe.duration_ms > kMaxDurationMs159)
      return detail::err159("DurationInvalid",
                            "id=" + recipe.id);
    if (recipe.materials.size() + recipe.outputs.size() >
        kMaxEntriesPerRecipe159)
      return detail::err159(
          "EntryCountOverCap",
          "id=" + recipe.id + ":count=" +
              std::to_string(recipe.materials.size() +
                             recipe.outputs.size()));
    const auto check_entries =
        [&recipe](const std::vector<Entry159>& entries,
                  const char* side) -> std::string {
      for (const Entry159& entry : entries) {
        if (!detail::valid_id159(entry.item_id))
          return detail::err159(
              "EntryItemIdInvalid",
              "id=" + recipe.id + ":side=" + side +
                  ":item=" + entry.item_id);
        if (entry.quantity < -kMaxQuantity159 ||
            entry.quantity > kMaxQuantity159)
          return detail::err159(
              "QuantityInvalid",
              "id=" + recipe.id + ":side=" + side +
                  ":item=" + entry.item_id);
      }
      return "";
    };
    const std::string material_error =
        check_entries(recipe.materials, "materials");
    if (!material_error.empty()) return material_error;
    const std::string output_error =
        check_entries(recipe.outputs, "outputs");
    if (!output_error.empty()) return output_error;
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic159 {
  DiagnosticKind159 kind =
      DiagnosticKind159::InvalidMaterialQuantity;
  std::string subject;    // item/recipe id
  std::string reference;  // defect field / id named
  std::size_t index = 0;       // row in its table
  std::size_t entry_index = 0; // entry row in its side
  std::string detail;          // full named line
};

namespace detail {
inline Diagnostic159 make_diagnostic159(
    DiagnosticKind159 kind, const std::string& subject,
    const std::string& reference, std::size_t index,
    std::size_t entry_index, const std::string& extra) {
  Diagnostic159 diagnostic;
  diagnostic.kind = kind;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.entry_index = entry_index;
  diagnostic.detail =
      err159(diagnostic_kind_name159(kind),
             "subject=" + subject + ":field=" + reference +
                 ":" + extra);
  return diagnostic;
}
inline void diagnose_side159(
    const State159& state, const Recipe159& recipe,
    std::size_t index, bool materials_side,
    std::vector<Diagnostic159>* out) {
  const std::vector<Entry159>& entries =
      materials_side ? recipe.materials : recipe.outputs;
  const char* side = materials_side ? "material" : "output";
  std::set<std::string> seen_entries;
  for (std::size_t e = 0; e < entries.size(); ++e) {
    const Entry159& entry = entries[e];
    if (!seen_entries.insert(entry.item_id).second) {
      out->push_back(make_diagnostic159(
          materials_side ? DiagnosticKind159::DuplicateMaterial
                         : DiagnosticKind159::DuplicateOutput,
          recipe.id,
          std::string(side) + ":" + entry.item_id, index, e,
          "entry=" + std::to_string(e) + ":quantity=" +
              std::to_string(entry.quantity)));
      continue;  // duplicate entries not re-diagnosed
    }
    if (state.find_item(entry.item_id) == nullptr) {
      out->push_back(make_diagnostic159(
          materials_side ? DiagnosticKind159::UnknownMaterial
                         : DiagnosticKind159::UnknownOutput,
          recipe.id,
          std::string(side) + ":" + entry.item_id, index, e,
          "entry=" + std::to_string(e) + ":item=unknown" +
              ":quantity=" + std::to_string(entry.quantity)));
    }
    if (entry.quantity <= 0) {
      out->push_back(make_diagnostic159(
          materials_side
              ? DiagnosticKind159::InvalidMaterialQuantity
              : DiagnosticKind159::InvalidOutputQuantity,
          recipe.id,
          std::string(side) + "_quantity:" + entry.item_id,
          index, e,
          "entry=" + std::to_string(e) + ":quantity=" +
              std::to_string(entry.quantity)));
    }
  }
}
}  // namespace detail

inline std::vector<Diagnostic159> diagnostics159(
    const State159& state) {
  std::vector<Diagnostic159> out;
  if (state.items.size() > state.capacity) {
    out.push_back(detail::make_diagnostic159(
        DiagnosticKind159::CapacityExceeded, "table",
        "capacity", state.items.size(), 0,
        "items=" + std::to_string(state.items.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  if (state.recipes.size() > state.max_recipes) {
    out.push_back(detail::make_diagnostic159(
        DiagnosticKind159::CapacityExceeded, "recipes",
        "max_recipes", state.recipes.size(), 0,
        "recipes=" + std::to_string(state.recipes.size()) +
            ":max_recipes=" +
            std::to_string(state.max_recipes)));
  }
  std::set<std::string> seen_items;
  for (std::size_t i = 0; i < state.items.size(); ++i) {
    const ItemDef159& item = state.items[i];
    if (!seen_items.insert(item.id).second) {
      out.push_back(detail::make_diagnostic159(
          DiagnosticKind159::DuplicateItemId, item.id, "id",
          i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank159(item.name)) {
      out.push_back(detail::make_diagnostic159(
          DiagnosticKind159::EmptyItemName, item.id, "name",
          i, 0, "name=empty"));
    }
    if (item.value_coins < 0) {
      out.push_back(detail::make_diagnostic159(
          DiagnosticKind159::InvalidItemValue, item.id,
          "value_coins", i, 0,
          "value_coins=" + std::to_string(item.value_coins)));
    }
  }
  std::set<std::string> seen_recipes;
  for (std::size_t i = 0; i < state.recipes.size(); ++i) {
    const Recipe159& recipe = state.recipes[i];
    if (!seen_recipes.insert(recipe.id).second) {
      out.push_back(detail::make_diagnostic159(
          DiagnosticKind159::DuplicateRecipeId, recipe.id,
          "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    const std::size_t entry_total =
        recipe.materials.size() + recipe.outputs.size();
    if (entry_total > state.max_entries_per_recipe) {
      out.push_back(detail::make_diagnostic159(
          DiagnosticKind159::CapacityExceeded, recipe.id,
          "entries", i, entry_total,
          "entries=" + std::to_string(entry_total) +
              ":max_entries_per_recipe=" +
              std::to_string(state.max_entries_per_recipe)));
    }
    if (detail::blank159(recipe.name)) {
      out.push_back(detail::make_diagnostic159(
          DiagnosticKind159::EmptyRecipeName, recipe.id,
          "name", i, entry_total, "name=empty"));
    }
    if (recipe.materials.empty()) {
      out.push_back(detail::make_diagnostic159(
          DiagnosticKind159::EmptyMaterials, recipe.id,
          "materials", i, 0, "materials=0"));
    }
    if (recipe.outputs.empty()) {
      out.push_back(detail::make_diagnostic159(
          DiagnosticKind159::EmptyOutputs, recipe.id,
          "outputs", i, 0, "outputs=0"));
    }
    if (recipe.duration_ms < 0) {
      out.push_back(detail::make_diagnostic159(
          DiagnosticKind159::InvalidDuration, recipe.id,
          "duration_ms", i, entry_total,
          "duration_ms=" +
              std::to_string(recipe.duration_ms)));
    }
    detail::diagnose_side159(state, recipe, i, true, &out);
    detail::diagnose_side159(state, recipe, i, false, &out);
    // Self-loop: an item authored as both a
    // material and an output of the same recipe,
    // one diagnostic per looped item, in output
    // order.
    std::set<std::string> material_ids;
    for (const Entry159& entry : recipe.materials)
      material_ids.insert(entry.item_id);
    std::set<std::string> looped;
    for (std::size_t e = 0; e < recipe.outputs.size(); ++e) {
      const Entry159& entry = recipe.outputs[e];
      if (material_ids.count(entry.item_id) == 0) continue;
      if (!looped.insert(entry.item_id).second) continue;
      out.push_back(detail::make_diagnostic159(
          DiagnosticKind159::SelfLoop, recipe.id,
          "self_loop:" + entry.item_id, i, e,
          "item=" + entry.item_id +
              ":material_and_output"));
    }
  }
  return out;
}

inline std::size_t diagnostic_count159(
    const State159& state) {
  return diagnostics159(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A recipe
// total is withheld by name when a diagnostic
// makes it untrustworthy (duplicate row, empty
// materials / outputs, unknown or duplicate
// entry, invalid quantity, self-loop, entries
// over the authored bound, or a referenced item
// definition that is duplicated or negatively
// valued); it is never guessed. Empty names and
// an invalid duration do not withhold a total.
struct RecipeEvaluation159 {
  std::string recipe_id;
  bool known = false;
  bool withheld = true;
  std::size_t material_entry_count = 0;
  std::size_t output_entry_count = 0;
  std::int64_t material_units = 0;
  std::int64_t output_units = 0;
  std::int64_t material_value = 0;  // known
  std::int64_t output_value = 0;    // known
  std::int64_t net_value = 0;       // output - material
  std::string station;
  std::int64_t duration_ms = 0;
  std::string status;  // ok / named withheld reason
};

inline RecipeEvaluation159 evaluate_recipe159(
    const State159& state, const std::string& recipe_id) {
  RecipeEvaluation159 evaluation;
  evaluation.recipe_id = recipe_id;
  const Recipe159* recipe = state.find_recipe(recipe_id);
  if (recipe == nullptr) {
    evaluation.status = detail::err159(
        "EvaluationWithheld",
        "recipe=" + recipe_id + ":reason=UnknownRecipe");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.material_entry_count = recipe->materials.size();
  evaluation.output_entry_count = recipe->outputs.size();
  evaluation.material_units = material_units159(*recipe);
  evaluation.output_units = output_units159(*recipe);
  evaluation.material_value =
      material_value159(state, *recipe);
  evaluation.output_value = output_value159(state, *recipe);
  evaluation.net_value = evaluation.output_value -
                         evaluation.material_value;
  evaluation.station = station_name159(recipe->station);
  evaluation.duration_ms = recipe->duration_ms;
  std::string withheld_reason;
  std::size_t recipe_rows = 0;
  for (const Recipe159& row : state.recipes)
    if (row.id == recipe_id) ++recipe_rows;
  if (recipe_rows > 1) withheld_reason = "DuplicateRecipeId";
  if (withheld_reason.empty()) {
    for (const Diagnostic159& diagnostic :
         diagnostics159(state)) {
      if (diagnostic.subject == recipe_id) {
        switch (diagnostic.kind) {
          case DiagnosticKind159::EmptyMaterials:
          case DiagnosticKind159::EmptyOutputs:
          case DiagnosticKind159::UnknownMaterial:
          case DiagnosticKind159::UnknownOutput:
          case DiagnosticKind159::DuplicateMaterial:
          case DiagnosticKind159::DuplicateOutput:
          case DiagnosticKind159::InvalidMaterialQuantity:
          case DiagnosticKind159::InvalidOutputQuantity:
          case DiagnosticKind159::SelfLoop:
          case DiagnosticKind159::CapacityExceeded:
            withheld_reason =
                diagnostic_kind_name159(diagnostic.kind);
            break;
          default:
            break;
        }
      } else {
        // A referenced item definition that is
        // duplicated or negatively valued withholds
        // every recipe referencing it.
        bool referenced = false;
        for (const Entry159& entry : recipe->materials)
          if (entry.item_id == diagnostic.subject)
            referenced = true;
        for (const Entry159& entry : recipe->outputs)
          if (entry.item_id == diagnostic.subject)
            referenced = true;
        if (!referenced) continue;
        switch (diagnostic.kind) {
          case DiagnosticKind159::DuplicateItemId:
          case DiagnosticKind159::InvalidItemValue:
            withheld_reason =
                diagnostic_kind_name159(diagnostic.kind);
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
    evaluation.status = detail::err159(
        "EvaluationWithheld",
        "recipe=" + recipe_id + ":reason=" + withheld_reason);
    return evaluation;
  }
  evaluation.withheld = false;
  evaluation.status = "ok";
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct ItemRow159 {
  std::string item_id;
  std::string name;
  std::string category;
  std::string rarity;
  std::int64_t value_coins = 0;
  std::uint64_t material_recipes = 0;  // distinct recipes
  std::uint64_t output_recipes = 0;    // distinct recipes
  std::int64_t material_units = 0;     // positive quantity
  std::int64_t output_units = 0;       // positive quantity
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<ItemRow159> item_rows159(
    const State159& state) {
  const std::vector<Diagnostic159> diagnostics =
      diagnostics159(state);
  std::vector<ItemRow159> rows;
  std::set<std::string> seen_recipes;
  std::map<std::string, std::uint64_t> material_recipes;
  std::map<std::string, std::uint64_t> output_recipes;
  std::map<std::string, std::int64_t> material_units;
  std::map<std::string, std::int64_t> output_units;
  for (const Recipe159& recipe : state.recipes) {
    if (!seen_recipes.insert(recipe.id).second) continue;
    std::set<std::string> seen_materials;
    for (const Entry159& entry : recipe.materials) {
      if (!seen_materials.insert(entry.item_id).second)
        continue;
      ++material_recipes[entry.item_id];
      if (entry.quantity > 0)
        material_units[entry.item_id] += entry.quantity;
    }
    std::set<std::string> seen_outputs;
    for (const Entry159& entry : recipe.outputs) {
      if (!seen_outputs.insert(entry.item_id).second)
        continue;
      ++output_recipes[entry.item_id];
      if (entry.quantity > 0)
        output_units[entry.item_id] += entry.quantity;
    }
  }
  std::set<std::string> seen_items;
  for (std::size_t i = 0; i < state.items.size(); ++i) {
    const ItemDef159& item = state.items[i];
    ItemRow159 row;
    row.item_id = item.id;
    row.name = item.name;
    row.category = inventory155::category_name155(item.category);
    row.rarity = inventory155::rarity_name155(item.rarity);
    row.value_coins = item.value_coins;
    const auto found_material = material_recipes.find(item.id);
    row.material_recipes = found_material == material_recipes.end()
                               ? 0
                               : found_material->second;
    const auto found_output = output_recipes.find(item.id);
    row.output_recipes = found_output == output_recipes.end()
                             ? 0
                             : found_output->second;
    const auto counted_material = material_units.find(item.id);
    row.material_units = counted_material == material_units.end()
                             ? 0
                             : counted_material->second;
    const auto counted_output = output_units.find(item.id);
    row.output_units = counted_output == output_units.end()
                           ? 0
                           : counted_output->second;
    row.status = "ok";
    for (const Diagnostic159& diagnostic : diagnostics) {
      if (diagnostic.subject == item.id &&
          diagnostic.index == i &&
          (diagnostic.kind ==
               DiagnosticKind159::DuplicateItemId ||
           diagnostic.kind ==
               DiagnosticKind159::EmptyItemName ||
           diagnostic.kind ==
               DiagnosticKind159::InvalidItemValue)) {
        row.status =
            diagnostic_kind_name159(diagnostic.kind);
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

struct EntryRow159 {
  std::string recipe_id;
  std::string side;  // material / output
  std::size_t entry_index = 0;
  std::string item_id;
  std::string item_name;  // empty when unknown
  std::int64_t quantity = 0;
  std::int64_t unit_value = 0;  // item value, 0 unknown
  std::int64_t line_value = 0;  // quantity * unit value
  std::string station;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<EntryRow159> entry_rows159(
    const State159& state) {
  const std::vector<Diagnostic159> diagnostics =
      diagnostics159(state);
  std::vector<EntryRow159> rows;
  std::set<std::string> seen_recipes;
  for (std::size_t i = 0; i < state.recipes.size(); ++i) {
    const Recipe159& recipe = state.recipes[i];
    const bool duplicate_recipe =
        !seen_recipes.insert(recipe.id).second;
    for (int side_index = 0; side_index < 2; ++side_index) {
      const bool materials_side = side_index == 0;
      const std::vector<Entry159>& entries =
          materials_side ? recipe.materials : recipe.outputs;
      for (std::size_t e = 0; e < entries.size(); ++e) {
        const Entry159& entry = entries[e];
        const ItemDef159* item =
            state.find_item(entry.item_id);
        EntryRow159 row;
        row.recipe_id = recipe.id;
        row.side = materials_side ? "material" : "output";
        row.entry_index = e;
        row.item_id = entry.item_id;
        if (item != nullptr) {
          row.item_name = item->name;
          row.unit_value = item->value_coins;
        }
        row.quantity = entry.quantity;
        row.line_value =
            entry.quantity > 0 && row.unit_value > 0
                ? entry.quantity * row.unit_value
                : 0;
        row.station = station_name159(recipe.station);
        row.status = "ok";
        for (const Diagnostic159& diagnostic : diagnostics) {
          if (diagnostic.index != i ||
              diagnostic.subject != recipe.id)
            continue;
          const bool side_match =
              materials_side
                  ? (diagnostic.kind ==
                         DiagnosticKind159::UnknownMaterial ||
                     diagnostic.kind ==
                         DiagnosticKind159::DuplicateMaterial ||
                     diagnostic.kind ==
                         DiagnosticKind159::
                             InvalidMaterialQuantity)
                  : (diagnostic.kind ==
                         DiagnosticKind159::UnknownOutput ||
                     diagnostic.kind ==
                         DiagnosticKind159::DuplicateOutput ||
                     diagnostic.kind ==
                         DiagnosticKind159::
                             InvalidOutputQuantity ||
                     diagnostic.kind ==
                         DiagnosticKind159::SelfLoop);
          if (!side_match || diagnostic.entry_index != e)
            continue;
          // A self-loop names the output row of the
          // looped item; the material row stays ok.
          row.status =
              diagnostic_kind_name159(diagnostic.kind);
          break;
        }
        if (duplicate_recipe && row.status == "ok")
          row.status = "DuplicateRecipeId";
        rows.push_back(row);
      }
    }
  }
  return rows;
}

struct Summary159 {
  std::size_t item_count = 0;
  std::size_t distinct_item_count = 0;
  std::size_t recipe_count = 0;
  std::size_t distinct_recipe_count = 0;
  std::size_t material_entry_count = 0;  // distinct recipes
  std::size_t output_entry_count = 0;    // distinct recipes
  std::int64_t total_material_units = 0;
  std::int64_t total_output_units = 0;
  std::int64_t total_material_value = 0;  // known
  std::int64_t total_output_value = 0;    // known
  std::int64_t total_net_value = 0;
  std::size_t withheld_recipe_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t definition_count = 0;
  std::size_t reference_count = 0;
  std::size_t loop_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary159 summary159(const State159& state) {
  Summary159 summary;
  summary.item_count = state.items.size();
  summary.recipe_count = state.recipes.size();
  std::set<std::string> seen_items;
  for (const ItemDef159& item : state.items)
    if (seen_items.insert(item.id).second)
      ++summary.distinct_item_count;
  std::set<std::string> seen_recipes;
  for (const Recipe159& recipe : state.recipes) {
    if (!seen_recipes.insert(recipe.id).second) continue;
    ++summary.distinct_recipe_count;
    summary.material_entry_count += recipe.materials.size();
    summary.output_entry_count += recipe.outputs.size();
    summary.total_material_units += material_units159(recipe);
    summary.total_output_units += output_units159(recipe);
    summary.total_material_value +=
        material_value159(state, recipe);
    summary.total_output_value +=
        output_value159(state, recipe);
    if (evaluate_recipe159(state, recipe.id).withheld)
      ++summary.withheld_recipe_count;
  }
  summary.total_net_value = summary.total_output_value -
                            summary.total_material_value;
  const std::vector<Diagnostic159> diagnostics =
      diagnostics159(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic159& diagnostic : diagnostics) {
    switch (diagnostic.kind) {
      case DiagnosticKind159::EmptyItemName:
      case DiagnosticKind159::EmptyRecipeName:
      case DiagnosticKind159::InvalidItemValue:
      case DiagnosticKind159::InvalidDuration:
        ++summary.definition_count;
        break;
      case DiagnosticKind159::EmptyMaterials:
      case DiagnosticKind159::EmptyOutputs:
      case DiagnosticKind159::UnknownMaterial:
      case DiagnosticKind159::UnknownOutput:
      case DiagnosticKind159::DuplicateMaterial:
      case DiagnosticKind159::DuplicateOutput:
      case DiagnosticKind159::InvalidMaterialQuantity:
      case DiagnosticKind159::InvalidOutputQuantity:
        ++summary.reference_count;
        break;
      case DiagnosticKind159::SelfLoop:
        ++summary.loop_count;
        break;
      case DiagnosticKind159::CapacityExceeded:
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
// Five item definitions, five recipe rows / four
// distinct, exactly five diagnostics: brew_potion
// authors its herb material quantity as zero and
// references an unknown mystery_root material;
// dilute_potion (instant, zero duration
// legitimate) authors potion as both material and
// output (self-loop); burn_wood authors no
// outputs; a duplicate smelt_iron row stands
// last. Every distinct recipe total is withheld
// by name while the diagnostics stand. Healing
// authors placeholder herb quantity one, removes
// the unknown material, removes the looped potion
// output (the herb output stands), adds a
// disclosed placeholder iron_ore output to
// burn_wood (cheapest known item that is not its
// material) and drops the duplicate: summary ok,
// four recipes, four material entries, four
// output entries, 6 material units, 4 output
// units, material value 86, output value 100,
// net value +14 (smelt_iron 16 to 30 at the
// forge, brew_potion 12 to 50 at alchemy,
// dilute_potion 50 to 12 instant in the kitchen,
// a value loss, legitimate, burn_wood 8 to 8 at
// the campfire).
inline State159 make_demo_state159() {
  State159 state;
  state.capacity = 64;
  state.max_recipes = 32;
  state.max_entries_per_recipe = 32;
  state.items.push_back(make_item159(
      "wood", "Wood", Category159::Material,
      Rarity159::Common, 50, 800, 4,
      "A split log, dry enough to burn."));
  state.items.push_back(make_item159(
      "iron_ore", "Iron ore", Category159::Material,
      Rarity159::Common, 20, 1500, 8,
      "Rust-red ore from a shallow seam."));
  state.items.push_back(make_item159(
      "herb", "Herb", Category159::Material,
      Rarity159::Common, 50, 40, 12,
      "A bitter field herb."));
  state.items.push_back(make_item159(
      "iron_ingot", "Iron ingot", Category159::Material,
      Rarity159::Uncommon, 10, 2000, 30,
      "A plain smelted ingot."));
  state.items.push_back(make_item159(
      "potion", "Potion", Category159::Consumable,
      Rarity159::Common, 20, 300, 50,
      "Restores health when used."));

  Recipe159 smelt = make_recipe159(
      "smelt_iron", "Smelt iron", Station159::Forge, 3000);
  smelt.materials.push_back(make_entry159("iron_ore", 2));
  smelt.outputs.push_back(make_entry159("iron_ingot", 1));

  Recipe159 brew = make_recipe159(
      "brew_potion", "Brew potion", Station159::Alchemy,
      5000);
  brew.materials.push_back(make_entry159("herb", 0));
  brew.materials.push_back(make_entry159("mystery_root", 1));
  brew.outputs.push_back(make_entry159("potion", 1));

  Recipe159 dilute = make_recipe159(
      "dilute_potion", "Dilute potion", Station159::Kitchen,
      0);
  dilute.materials.push_back(make_entry159("potion", 1));
  dilute.outputs.push_back(make_entry159("potion", 2));
  dilute.outputs.push_back(make_entry159("herb", 1));

  Recipe159 burn = make_recipe159(
      "burn_wood", "Burn wood", Station159::Campfire, 1000);
  burn.materials.push_back(make_entry159("wood", 2));

  state.recipes.push_back(smelt);
  state.recipes.push_back(brew);
  state.recipes.push_back(dilute);
  state.recipes.push_back(burn);
  state.recipes.push_back(smelt);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte159(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text159(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (safe_byte159(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text159(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte159(static_cast<unsigned char>(c)))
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
    if (safe_byte159(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines159(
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
inline std::vector<std::string> split_fields159(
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
inline bool field_value159(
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
inline bool parse_u64_159(const std::string& text,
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
inline bool parse_i64_159(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_159(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag159(const std::string& text,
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
inline std::string malformed159(const std::string& where) {
  return err159("Malformed", where);
}
inline bool station_from159(const std::string& name,
                            Station159* out) {
  if (name == "workbench") {
    *out = Station159::Workbench;
    return true;
  }
  if (name == "forge") {
    *out = Station159::Forge;
    return true;
  }
  if (name == "alchemy") {
    *out = Station159::Alchemy;
    return true;
  }
  if (name == "kitchen") {
    *out = Station159::Kitchen;
    return true;
  }
  if (name == "campfire") {
    *out = Station159::Campfire;
    return true;
  }
  if (name == "loom") {
    *out = Station159::Loom;
    return true;
  }
  return false;
}
inline bool category_from159(const std::string& name,
                             Category159* out) {
  if (name == "consumable") {
    *out = Category159::Consumable;
    return true;
  }
  if (name == "equipment") {
    *out = Category159::Equipment;
    return true;
  }
  if (name == "material") {
    *out = Category159::Material;
    return true;
  }
  if (name == "quest") {
    *out = Category159::Quest;
    return true;
  }
  if (name == "misc") {
    *out = Category159::Misc;
    return true;
  }
  return false;
}
inline bool rarity_from159(const std::string& name,
                           Rarity159* out) {
  if (name == "common") {
    *out = Rarity159::Common;
    return true;
  }
  if (name == "uncommon") {
    *out = Rarity159::Uncommon;
    return true;
  }
  if (name == "rare") {
    *out = Rarity159::Rare;
    return true;
  }
  if (name == "epic") {
    *out = Rarity159::Epic;
    return true;
  }
  if (name == "legendary") {
    *out = Rarity159::Legendary;
    return true;
  }
  return false;
}
}  // namespace detail

inline std::string serialize159(const State159& state) {
  std::string out = "weftforge-craft159 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_recipes=" + std::to_string(state.max_recipes);
  out += " max_entries_per_recipe=" +
         std::to_string(state.max_entries_per_recipe);
  out += "\n";
  out += "items count=" + std::to_string(state.items.size()) +
         "\n";
  for (const ItemDef159& item : state.items) {
    out += "item id=" + item.id;
    out += " name=" + detail::encode_text159(item.name);
    out += " category=";
    out += inventory155::category_name155(item.category);
    out += " rarity=";
    out += inventory155::rarity_name155(item.rarity);
    out += " stack_limit=" + std::to_string(item.stack_limit);
    out += " unit_weight_grams=" +
           std::to_string(item.unit_weight_grams);
    out += " value_coins=" + std::to_string(item.value_coins);
    out += " description=" +
           detail::encode_text159(item.description);
    out += "\n";
  }
  out += "recipes count=" +
         std::to_string(state.recipes.size()) + "\n";
  for (const Recipe159& recipe : state.recipes) {
    out += "recipe id=" + recipe.id;
    out += " name=" + detail::encode_text159(recipe.name);
    out += " station=";
    out += station_name159(recipe.station);
    out += " duration_ms=" + std::to_string(recipe.duration_ms);
    out += " materials=" +
           std::to_string(recipe.materials.size());
    out += " outputs=" + std::to_string(recipe.outputs.size());
    out += "\n";
    for (const Entry159& entry : recipe.materials) {
      out += "material item=" + entry.item_id;
      out += " quantity=" + std::to_string(entry.quantity);
      out += "\n";
    }
    for (const Entry159& entry : recipe.outputs) {
      out += "output item=" + entry.item_id;
      out += " quantity=" + std::to_string(entry.quantity);
      out += "\n";
    }
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, unknown items, empty
// sides, self-loops) round-trip as diagnostics.
inline std::string deserialize159(const std::string& text,
                                  State159* target) {
  if (target == nullptr)
    return detail::err159("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines159(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-craft159 1")
    return detail::malformed159("header");
  State159 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields159(next());
    std::string authored;
    std::string capacity;
    std::string max_recipes;
    std::string max_entries;
    if (fields.size() != 5 || fields[0] != "settings" ||
        !detail::field_value159(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value159(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value159(fields, 3, "max_recipes",
                                &max_recipes) ||
        !detail::field_value159(fields, 4,
                                "max_entries_per_recipe",
                                &max_entries))
      return detail::malformed159("settings");
    bool authored_only = false;
    if (!detail::parse_flag159(authored, &authored_only))
      return detail::malformed159("settings_authored_only");
    if (!authored_only)
      return detail::err159("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_159(capacity, &parsed) ||
        parsed > kMaxItems159)
      return detail::malformed159("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_159(max_recipes, &parsed) ||
        parsed > kMaxRecipes159)
      return detail::malformed159("settings_max_recipes");
    candidate.max_recipes = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_159(max_entries, &parsed) ||
        parsed > kMaxEntriesPerRecipe159)
      return detail::malformed159("settings_max_entries");
    candidate.max_entries_per_recipe =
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
      return detail::malformed159(
          std::string(where) + "_count_line");
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_159(line.substr(head.size()),
                               &parsed))
      return detail::malformed159(
          std::string(where) + "_count_number");
    if (parsed > cap)
      return detail::malformed159(
          std::string(where) + "_count_range");
    *count = static_cast<std::size_t>(parsed);
    return "";
  };
  std::size_t item_count = 0;
  {
    const std::string error = count_line(
        "items count=", kMaxItems159, "items", &item_count);
    if (!error.empty()) return error;
  }
  for (std::size_t i = 0; i < item_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields159(next());
    if (fields.size() != 9 || fields[0] != "item")
      return detail::malformed159("item_shape");
    ItemDef159 item;
    std::string value;
    if (!detail::field_value159(fields, 1, "id", &item.id))
      return detail::malformed159("item_id_field");
    if (!detail::field_value159(fields, 2, "name", &value) ||
        !detail::decode_text159(value, &item.name))
      return detail::malformed159("item_name_escape");
    if (!detail::field_value159(fields, 3, "category",
                                &value) ||
        !detail::category_from159(value, &item.category))
      return detail::malformed159("item_category");
    if (!detail::field_value159(fields, 4, "rarity",
                                &value) ||
        !detail::rarity_from159(value, &item.rarity))
      return detail::malformed159("item_rarity");
    std::uint64_t parsed = 0;
    if (!detail::field_value159(fields, 5, "stack_limit",
                                &value) ||
        !detail::parse_u64_159(value, &parsed) ||
        parsed > kMaxStackLimit159)
      return detail::malformed159("item_stack_limit");
    item.stack_limit = static_cast<std::uint32_t>(parsed);
    if (!detail::field_value159(fields, 6,
                                "unit_weight_grams",
                                &value) ||
        !detail::parse_i64_159(value,
                               &item.unit_weight_grams))
      return detail::malformed159("item_unit_weight_grams");
    if (!detail::field_value159(fields, 7, "value_coins",
                                &value) ||
        !detail::parse_i64_159(value, &item.value_coins))
      return detail::malformed159("item_value_coins");
    if (!detail::field_value159(fields, 8, "description",
                                &value) ||
        !detail::decode_text159(value, &item.description))
      return detail::malformed159("item_description_escape");
    candidate.items.push_back(item);
  }
  std::size_t recipe_count = 0;
  {
    const std::string error = count_line(
        "recipes count=", kMaxRecipes159, "recipes",
        &recipe_count);
    if (!error.empty()) return error;
  }
  for (std::size_t i = 0; i < recipe_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields159(next());
    if (fields.size() != 7 || fields[0] != "recipe")
      return detail::malformed159("recipe_shape");
    Recipe159 recipe;
    std::string value;
    if (!detail::field_value159(fields, 1, "id", &recipe.id))
      return detail::malformed159("recipe_id_field");
    if (!detail::field_value159(fields, 2, "name", &value) ||
        !detail::decode_text159(value, &recipe.name))
      return detail::malformed159("recipe_name_escape");
    if (!detail::field_value159(fields, 3, "station",
                                &value) ||
        !detail::station_from159(value, &recipe.station))
      return detail::malformed159("recipe_station");
    if (!detail::field_value159(fields, 4, "duration_ms",
                                &value) ||
        !detail::parse_i64_159(value, &recipe.duration_ms))
      return detail::malformed159("recipe_duration_ms");
    std::uint64_t material_count = 0;
    if (!detail::field_value159(fields, 5, "materials",
                                &value) ||
        !detail::parse_u64_159(value, &material_count) ||
        material_count > kMaxEntriesPerRecipe159)
      return detail::malformed159("recipe_materials_count");
    std::uint64_t output_count = 0;
    if (!detail::field_value159(fields, 6, "outputs",
                                &value) ||
        !detail::parse_u64_159(value, &output_count) ||
        output_count > kMaxEntriesPerRecipe159)
      return detail::malformed159("recipe_outputs_count");
    const auto read_entries =
        [&next, &value](const char* head, std::uint64_t count,
                        const char* where,
                        std::vector<Entry159>* entries)
        -> std::string {
      for (std::uint64_t e = 0; e < count; ++e) {
        const std::vector<std::string> entry_fields =
            detail::split_fields159(next());
        if (entry_fields.size() != 3 ||
            entry_fields[0] != head)
          return detail::malformed159(
              std::string(where) + "_shape");
        Entry159 entry;
        if (!detail::field_value159(entry_fields, 1, "item",
                                    &entry.item_id))
          return detail::malformed159(
              std::string(where) + "_item_field");
        if (!detail::field_value159(entry_fields, 2,
                                    "quantity", &value) ||
            !detail::parse_i64_159(value, &entry.quantity))
          return detail::malformed159(
              std::string(where) + "_quantity");
        entries->push_back(entry);
      }
      return "";
    };
    const std::string material_error = read_entries(
        "material", material_count, "material",
        &recipe.materials);
    if (!material_error.empty()) return material_error;
    const std::string output_error = read_entries(
        "output", output_count, "output", &recipe.outputs);
    if (!output_error.empty()) return output_error;
    candidate.recipes.push_back(recipe);
  }
  if (next() != "end")
    return detail::malformed159("missing_end");
  if (at != lines.size())
    return detail::malformed159("trailing");
  const std::string error = validate_state159(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity159(
    const Diagnostic159& diagnostic) {
  return std::string(
             diagnostic_kind_name159(diagnostic.kind)) +
         "|" + diagnostic.subject + "|" +
         diagnostic.reference;
}
inline std::string commit159(State159* state,
                             State159 candidate) {
  const std::string error = validate_state159(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic159& diagnostic :
       diagnostics159(*state))
    ++before[diagnostic_identity159(diagnostic)];
  for (const Diagnostic159& diagnostic :
       diagnostics159(candidate)) {
    const std::string identity =
        diagnostic_identity159(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err159("EditCreatesDiagnostic",
                    diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline ItemDef159* mutable_item159(State159* state,
                                   const std::string& id) {
  for (ItemDef159& item : state->items)
    if (item.id == id) return &item;
  return nullptr;
}
inline Recipe159* mutable_recipe159(State159* state,
                                    const std::string& id) {
  for (Recipe159& recipe : state->recipes)
    if (recipe.id == id) return &recipe;
  return nullptr;
}
inline std::string item_unknown159(const std::string& id) {
  return err159("ItemUnknown", "item=" + id);
}
inline std::string recipe_unknown159(const std::string& id) {
  return err159("RecipeUnknown", "recipe=" + id);
}
inline std::string entry_unknown159(
    const std::string& recipe_id, const char* side,
    std::size_t entry) {
  return err159("EntryUnknown",
                "recipe=" + recipe_id + ":side=" + side +
                    ":entry=" + std::to_string(entry));
}
inline std::vector<Entry159>* side_entries159(
    Recipe159* recipe, bool materials_side) {
  return materials_side ? &recipe->materials
                        : &recipe->outputs;
}
inline const std::vector<Entry159>& side_entries_const159(
    const Recipe159& recipe, bool materials_side) {
  return materials_side ? recipe.materials : recipe.outputs;
}
}  // namespace detail

inline std::string add_item159(State159* state,
                               const ItemDef159& item) {
  if (state == nullptr)
    return detail::err159("NullTarget", "add_item");
  State159 candidate = *state;
  candidate.items.push_back(item);
  return detail::commit159(state, std::move(candidate));
}

inline std::string remove_item159(State159* state,
                                  const std::string& id) {
  if (state == nullptr)
    return detail::err159("NullTarget", "remove_item");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown159(id);
  State159 candidate = *state;
  candidate.items.erase(
      std::remove_if(candidate.items.begin(),
                     candidate.items.end(),
                     [&id](const ItemDef159& item) {
                       return item.id == id;
                     }),
      candidate.items.end());
  return detail::commit159(state, std::move(candidate));
}

inline std::string rename_item_id159(
    State159* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err159("NullTarget", "rename_item_id");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown159(id);
  State159 candidate = *state;
  for (ItemDef159& item : candidate.items)
    if (item.id == id) item.id = new_id;
  for (Recipe159& recipe : candidate.recipes) {
    for (Entry159& entry : recipe.materials)
      if (entry.item_id == id) entry.item_id = new_id;
    for (Entry159& entry : recipe.outputs)
      if (entry.item_id == id) entry.item_id = new_id;
  }
  return detail::commit159(state, std::move(candidate));
}

inline std::string set_item_name159(State159* state,
                                    const std::string& id,
                                    const std::string& name) {
  if (state == nullptr)
    return detail::err159("NullTarget", "set_item_name");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown159(id);
  State159 candidate = *state;
  detail::mutable_item159(&candidate, id)->name = name;
  return detail::commit159(state, std::move(candidate));
}

inline std::string set_item_category159(
    State159* state, const std::string& id,
    Category159 category) {
  if (state == nullptr)
    return detail::err159("NullTarget", "set_item_category");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown159(id);
  State159 candidate = *state;
  detail::mutable_item159(&candidate, id)->category =
      category;
  return detail::commit159(state, std::move(candidate));
}

inline std::string set_item_rarity159(State159* state,
                                      const std::string& id,
                                      Rarity159 rarity) {
  if (state == nullptr)
    return detail::err159("NullTarget", "set_item_rarity");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown159(id);
  State159 candidate = *state;
  detail::mutable_item159(&candidate, id)->rarity = rarity;
  return detail::commit159(state, std::move(candidate));
}

inline std::string set_item_stack_limit159(
    State159* state, const std::string& id,
    std::uint32_t stack_limit) {
  if (state == nullptr)
    return detail::err159("NullTarget",
                          "set_item_stack_limit");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown159(id);
  State159 candidate = *state;
  detail::mutable_item159(&candidate, id)->stack_limit =
      stack_limit;
  return detail::commit159(state, std::move(candidate));
}

inline std::string set_item_unit_weight159(
    State159* state, const std::string& id,
    std::int64_t unit_weight_grams) {
  if (state == nullptr)
    return detail::err159("NullTarget",
                          "set_item_unit_weight");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown159(id);
  State159 candidate = *state;
  detail::mutable_item159(&candidate, id)
      ->unit_weight_grams = unit_weight_grams;
  return detail::commit159(state, std::move(candidate));
}

inline std::string set_item_value159(
    State159* state, const std::string& id,
    std::int64_t value_coins) {
  if (state == nullptr)
    return detail::err159("NullTarget", "set_item_value");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown159(id);
  State159 candidate = *state;
  detail::mutable_item159(&candidate, id)->value_coins =
      value_coins;
  return detail::commit159(state, std::move(candidate));
}

inline std::string set_item_description159(
    State159* state, const std::string& id,
    const std::string& description) {
  if (state == nullptr)
    return detail::err159("NullTarget",
                          "set_item_description");
  if (state->find_item(id) == nullptr)
    return detail::item_unknown159(id);
  State159 candidate = *state;
  detail::mutable_item159(&candidate, id)->description =
      description;
  return detail::commit159(state, std::move(candidate));
}

inline std::string add_recipe159(State159* state,
                                 const Recipe159& recipe) {
  if (state == nullptr)
    return detail::err159("NullTarget", "add_recipe");
  State159 candidate = *state;
  candidate.recipes.push_back(recipe);
  return detail::commit159(state, std::move(candidate));
}

inline std::string remove_recipe159(State159* state,
                                    const std::string& id) {
  if (state == nullptr)
    return detail::err159("NullTarget", "remove_recipe");
  if (state->find_recipe(id) == nullptr)
    return detail::recipe_unknown159(id);
  State159 candidate = *state;
  candidate.recipes.erase(
      std::remove_if(candidate.recipes.begin(),
                     candidate.recipes.end(),
                     [&id](const Recipe159& recipe) {
                       return recipe.id == id;
                     }),
      candidate.recipes.end());
  return detail::commit159(state, std::move(candidate));
}

inline std::string rename_recipe_id159(
    State159* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err159("NullTarget", "rename_recipe_id");
  if (state->find_recipe(id) == nullptr)
    return detail::recipe_unknown159(id);
  State159 candidate = *state;
  for (Recipe159& recipe : candidate.recipes)
    if (recipe.id == id) recipe.id = new_id;
  return detail::commit159(state, std::move(candidate));
}

inline std::string set_recipe_name159(
    State159* state, const std::string& id,
    const std::string& name) {
  if (state == nullptr)
    return detail::err159("NullTarget", "set_recipe_name");
  if (state->find_recipe(id) == nullptr)
    return detail::recipe_unknown159(id);
  State159 candidate = *state;
  detail::mutable_recipe159(&candidate, id)->name = name;
  return detail::commit159(state, std::move(candidate));
}

inline std::string set_recipe_station159(
    State159* state, const std::string& id,
    Station159 station) {
  if (state == nullptr)
    return detail::err159("NullTarget",
                          "set_recipe_station");
  if (state->find_recipe(id) == nullptr)
    return detail::recipe_unknown159(id);
  State159 candidate = *state;
  detail::mutable_recipe159(&candidate, id)->station =
      station;
  return detail::commit159(state, std::move(candidate));
}

inline std::string set_recipe_duration159(
    State159* state, const std::string& id,
    std::int64_t duration_ms) {
  if (state == nullptr)
    return detail::err159("NullTarget",
                          "set_recipe_duration");
  if (state->find_recipe(id) == nullptr)
    return detail::recipe_unknown159(id);
  State159 candidate = *state;
  detail::mutable_recipe159(&candidate, id)->duration_ms =
      duration_ms;
  return detail::commit159(state, std::move(candidate));
}

namespace detail {
inline std::string add_entry_side159(State159* state,
                                     const std::string& id,
                                     bool materials_side,
                                     const Entry159& entry,
                                     const char* op) {
  if (state == nullptr) return err159("NullTarget", op);
  if (state->find_recipe(id) == nullptr)
    return recipe_unknown159(id);
  State159 candidate = *state;
  side_entries159(mutable_recipe159(&candidate, id),
                  materials_side)
      ->push_back(entry);
  return commit159(state, std::move(candidate));
}
inline std::string remove_entry_side159(
    State159* state, const std::string& id,
    bool materials_side, std::size_t entry_index,
    const char* op) {
  if (state == nullptr) return err159("NullTarget", op);
  const Recipe159* recipe = state->find_recipe(id);
  if (recipe == nullptr) return recipe_unknown159(id);
  if (entry_index >=
      side_entries_const159(*recipe, materials_side).size())
    return entry_unknown159(
        id, materials_side ? "materials" : "outputs",
        entry_index);
  State159 candidate = *state;
  std::vector<Entry159>* entries = side_entries159(
      mutable_recipe159(&candidate, id), materials_side);
  entries->erase(entries->begin() +
                 static_cast<std::ptrdiff_t>(entry_index));
  return commit159(state, std::move(candidate));
}
inline std::string set_entry_item_side159(
    State159* state, const std::string& id,
    bool materials_side, std::size_t entry_index,
    const std::string& item_id, const char* op) {
  if (state == nullptr) return err159("NullTarget", op);
  const Recipe159* recipe = state->find_recipe(id);
  if (recipe == nullptr) return recipe_unknown159(id);
  if (entry_index >=
      side_entries_const159(*recipe, materials_side).size())
    return entry_unknown159(
        id, materials_side ? "materials" : "outputs",
        entry_index);
  State159 candidate = *state;
  (*side_entries159(mutable_recipe159(&candidate, id),
                    materials_side))[entry_index]
      .item_id = item_id;
  return commit159(state, std::move(candidate));
}
inline std::string set_entry_quantity_side159(
    State159* state, const std::string& id,
    bool materials_side, std::size_t entry_index,
    std::int64_t quantity, const char* op) {
  if (state == nullptr) return err159("NullTarget", op);
  const Recipe159* recipe = state->find_recipe(id);
  if (recipe == nullptr) return recipe_unknown159(id);
  if (entry_index >=
      side_entries_const159(*recipe, materials_side).size())
    return entry_unknown159(
        id, materials_side ? "materials" : "outputs",
        entry_index);
  State159 candidate = *state;
  (*side_entries159(mutable_recipe159(&candidate, id),
                    materials_side))[entry_index]
      .quantity = quantity;
  return commit159(state, std::move(candidate));
}
inline std::string swap_entries_side159(
    State159* state, const std::string& id,
    bool materials_side, std::size_t first,
    std::size_t second, const char* op) {
  if (state == nullptr) return err159("NullTarget", op);
  const Recipe159* recipe = state->find_recipe(id);
  if (recipe == nullptr) return recipe_unknown159(id);
  const std::size_t count =
      side_entries_const159(*recipe, materials_side).size();
  if (first >= count)
    return entry_unknown159(
        id, materials_side ? "materials" : "outputs", first);
  if (second >= count)
    return entry_unknown159(
        id, materials_side ? "materials" : "outputs", second);
  State159 candidate = *state;
  std::vector<Entry159>* entries = side_entries159(
      mutable_recipe159(&candidate, id), materials_side);
  std::swap((*entries)[first], (*entries)[second]);
  return commit159(state, std::move(candidate));
}
}  // namespace detail

inline std::string add_material159(State159* state,
                                   const std::string& id,
                                   const Entry159& entry) {
  return detail::add_entry_side159(state, id, true, entry,
                                   "add_material");
}
inline std::string add_output159(State159* state,
                                 const std::string& id,
                                 const Entry159& entry) {
  return detail::add_entry_side159(state, id, false, entry,
                                   "add_output");
}
inline std::string remove_material159(
    State159* state, const std::string& id,
    std::size_t entry_index) {
  return detail::remove_entry_side159(
      state, id, true, entry_index, "remove_material");
}
inline std::string remove_output159(State159* state,
                                    const std::string& id,
                                    std::size_t entry_index) {
  return detail::remove_entry_side159(
      state, id, false, entry_index, "remove_output");
}
inline std::string set_material_item159(
    State159* state, const std::string& id,
    std::size_t entry_index, const std::string& item_id) {
  return detail::set_entry_item_side159(
      state, id, true, entry_index, item_id,
      "set_material_item");
}
inline std::string set_output_item159(
    State159* state, const std::string& id,
    std::size_t entry_index, const std::string& item_id) {
  return detail::set_entry_item_side159(
      state, id, false, entry_index, item_id,
      "set_output_item");
}
inline std::string set_material_quantity159(
    State159* state, const std::string& id,
    std::size_t entry_index, std::int64_t quantity) {
  return detail::set_entry_quantity_side159(
      state, id, true, entry_index, quantity,
      "set_material_quantity");
}
inline std::string set_output_quantity159(
    State159* state, const std::string& id,
    std::size_t entry_index, std::int64_t quantity) {
  return detail::set_entry_quantity_side159(
      state, id, false, entry_index, quantity,
      "set_output_quantity");
}
inline std::string swap_materials159(State159* state,
                                     const std::string& id,
                                     std::size_t first,
                                     std::size_t second) {
  return detail::swap_entries_side159(
      state, id, true, first, second, "swap_materials");
}
inline std::string swap_outputs159(State159* state,
                                   const std::string& id,
                                   std::size_t first,
                                   std::size_t second) {
  return detail::swap_entries_side159(
      state, id, false, first, second, "swap_outputs");
}

inline std::string set_capacity159(State159* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err159("NullTarget", "set_capacity");
  State159 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit159(state, std::move(candidate));
}

inline std::string set_limits159(
    State159* state, std::size_t capacity,
    std::size_t max_recipes,
    std::size_t max_entries_per_recipe) {
  if (state == nullptr)
    return detail::err159("NullTarget", "set_limits");
  State159 candidate = *state;
  candidate.capacity = capacity;
  candidate.max_recipes = max_recipes;
  candidate.max_entries_per_recipe = max_entries_per_recipe;
  return detail::commit159(state, std::move(candidate));
}

inline std::string load_demo159(State159* state) {
  if (state == nullptr)
    return detail::err159("NullTarget", "load_demo");
  State159 candidate = make_demo_state159();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear159(State159* state) {
  if (state == nullptr)
    return detail::err159("NullTarget", "clear");
  State159 candidate;
  candidate.capacity = state->capacity;
  candidate.max_recipes = state->max_recipes;
  candidate.max_entries_per_recipe =
      state->max_entries_per_recipe;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

// Heal the first diagnostic, one at a time. The
// heal must strictly reduce the diagnostic count
// or it is refused byte-identical. Placeholder
// names, quantities, durations, entries and
// raised limits are authored and disclosed
// through the healed line: an unknown entry is
// removed when its side keeps another entry,
// otherwise reassigned to a known item that
// creates neither a duplicate nor a self-loop; an
// empty side gains a disclosed placeholder entry
// under the same rule; a self-loop drops the
// looped output when outputs keep another entry,
// else the looped material when materials keep
// another, else reassigns the output.
inline std::string heal_first159(State159* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err159("NullTarget", "heal_first");
  const std::vector<Diagnostic159> diagnostics =
      diagnostics159(*state);
  if (diagnostics.empty())
    return detail::err159("NoDiagnostic", "heal_first");
  const Diagnostic159 first = diagnostics.front();
  State159 candidate = *state;
  std::string action;
  const auto item_at = [&candidate,
                        &first]() -> ItemDef159* {
    if (first.index >= candidate.items.size()) return nullptr;
    return &candidate.items[first.index];
  };
  const auto recipe_at = [&candidate, &first]() -> Recipe159* {
    if (first.index >= candidate.recipes.size())
      return nullptr;
    return &candidate.recipes[first.index];
  };
  // A placeholder entry that cannot create an
  // unknown, duplicate, quantity or self-loop
  // diagnostic on its side: the cheapest known
  // item authored on neither side of the recipe
  // (or a disclosed placeholder item at value
  // zero), quantity one.
  const auto placeholder_entry =
      [&candidate](const Recipe159& recipe,
                   std::string* note) -> Entry159 {
    std::set<std::string> forbidden;
    for (const Entry159& entry : recipe.materials)
      forbidden.insert(entry.item_id);
    for (const Entry159& entry : recipe.outputs)
      forbidden.insert(entry.item_id);
    const ItemDef159* cheapest = nullptr;
    std::set<std::string> seen;
    for (const ItemDef159& item : candidate.items) {
      if (!seen.insert(item.id).second) continue;
      if (item.value_coins < 0) continue;
      if (forbidden.count(item.id) != 0) continue;
      if (cheapest == nullptr ||
          item.value_coins < cheapest->value_coins)
        cheapest = &item;
    }
    if (cheapest != nullptr)
      return make_entry159(cheapest->id, 1);
    std::string id = "placeholder_item";
    for (int n = 2;
         candidate.find_item(id) != nullptr ||
         forbidden.count(id) != 0;
         ++n)
      id = "placeholder_item_" + std::to_string(n);
    candidate.items.push_back(make_item159(
        id, "Placeholder item", Category159::Misc,
        Rarity159::Common, 1, 0, 0,
        "Placeholder item authored by a heal."));
    if (candidate.items.size() > candidate.capacity)
      candidate.capacity = candidate.items.size();
    *note += " (authored placeholder item " + id +
             " value 0, disclosed placeholder)";
    return make_entry159(id, 1);
  };
  const auto heal_unknown_side =
      [&placeholder_entry](Recipe159* recipe,
                           bool materials_side,
                           std::size_t entry_index,
                           std::string* action_out) {
        std::vector<Entry159>& entries =
            materials_side ? recipe->materials
                           : recipe->outputs;
        const char* side =
            materials_side ? "material" : "output";
        const Entry159 entry = entries[entry_index];
        if (entries.size() > 1) {
          entries.erase(
              entries.begin() +
              static_cast<std::ptrdiff_t>(entry_index));
          *action_out = "removed unknown-" +
                        std::string(side) + " entry " +
                        entry.item_id + " x" +
                        std::to_string(entry.quantity) +
                        " from " + recipe->id +
                        " (disclosed removal)";
        } else {
          std::string note;
          const Entry159 placeholder =
              placeholder_entry(*recipe, &note);
          entries[entry_index].item_id = placeholder.item_id;
          *action_out =
              "reassigned unknown " + std::string(side) +
              " " + entry.item_id + " to " +
              placeholder.item_id + " in " + recipe->id +
              " (disclosed placeholder; removing it "
              "would empty the side)" +
              note;
        }
      };
  switch (first.kind) {
    case DiagnosticKind159::CapacityExceeded: {
      if (first.subject == "table") {
        candidate.capacity = candidate.items.size();
        action = "raised authored item capacity to " +
                 std::to_string(candidate.capacity);
      } else if (first.subject == "recipes") {
        candidate.max_recipes = candidate.recipes.size();
        action = "raised authored max recipes to " +
                 std::to_string(candidate.max_recipes);
      } else {
        Recipe159* recipe = recipe_at();
        if (recipe == nullptr) break;
        candidate.max_entries_per_recipe =
            recipe->materials.size() + recipe->outputs.size();
        action =
            "raised authored max entries per recipe to " +
            std::to_string(candidate.max_entries_per_recipe);
      }
      action += " (disclosed)";
      break;
    }
    case DiagnosticKind159::DuplicateItemId: {
      if (item_at() == nullptr) break;
      candidate.items.erase(
          candidate.items.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate item row " +
               first.subject +
               " (first row kept, disclosed removal)";
      break;
    }
    case DiagnosticKind159::DuplicateRecipeId: {
      if (recipe_at() == nullptr) break;
      candidate.recipes.erase(
          candidate.recipes.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate recipe row " +
               first.subject +
               " (first row kept, disclosed removal)";
      break;
    }
    case DiagnosticKind159::EmptyItemName: {
      ItemDef159* item = item_at();
      if (item == nullptr) break;
      item->name = item->id;
      action = "authored placeholder item name " + item->id +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind159::EmptyRecipeName: {
      Recipe159* recipe = recipe_at();
      if (recipe == nullptr) break;
      recipe->name = recipe->id;
      action = "authored placeholder recipe name " +
               recipe->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind159::InvalidItemValue: {
      ItemDef159* item = item_at();
      if (item == nullptr) break;
      item->value_coins = 0;
      action = "authored placeholder value 0 for " +
               item->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind159::EmptyMaterials:
    case DiagnosticKind159::EmptyOutputs: {
      Recipe159* recipe = recipe_at();
      if (recipe == nullptr) break;
      const bool materials_side =
          first.kind == DiagnosticKind159::EmptyMaterials;
      std::string note;
      const Entry159 entry = placeholder_entry(*recipe, &note);
      action = "added placeholder " +
               std::string(materials_side ? "material"
                                          : "output") +
               " entry " + entry.item_id + " x1 to " +
               recipe->id + " (disclosed placeholder)" + note;
      (materials_side ? recipe->materials : recipe->outputs)
          .push_back(entry);
      break;
    }
    case DiagnosticKind159::InvalidDuration: {
      Recipe159* recipe = recipe_at();
      if (recipe == nullptr) break;
      action = "authored placeholder duration 0 ms "
               "(instant) for " +
               recipe->id + " (disclosed placeholder)";
      recipe->duration_ms = 0;
      break;
    }
    case DiagnosticKind159::UnknownMaterial:
    case DiagnosticKind159::UnknownOutput: {
      Recipe159* recipe = recipe_at();
      const bool materials_side =
          first.kind == DiagnosticKind159::UnknownMaterial;
      if (recipe == nullptr ||
          first.entry_index >=
              (materials_side ? recipe->materials
                              : recipe->outputs)
                  .size())
        break;
      heal_unknown_side(recipe, materials_side,
                        first.entry_index, &action);
      break;
    }
    case DiagnosticKind159::DuplicateMaterial:
    case DiagnosticKind159::DuplicateOutput: {
      Recipe159* recipe = recipe_at();
      const bool materials_side =
          first.kind == DiagnosticKind159::DuplicateMaterial;
      if (recipe == nullptr) break;
      std::vector<Entry159>& entries =
          materials_side ? recipe->materials
                         : recipe->outputs;
      if (first.entry_index >= entries.size()) break;
      const Entry159 entry = entries[first.entry_index];
      entries.erase(
          entries.begin() +
          static_cast<std::ptrdiff_t>(first.entry_index));
      action = "removed duplicate " +
               std::string(materials_side ? "material"
                                          : "output") +
               " entry " + entry.item_id + " x" +
               std::to_string(entry.quantity) + " from " +
               recipe->id +
               " (first entry kept, disclosed removal)";
      break;
    }
    case DiagnosticKind159::InvalidMaterialQuantity:
    case DiagnosticKind159::InvalidOutputQuantity: {
      Recipe159* recipe = recipe_at();
      const bool materials_side =
          first.kind ==
          DiagnosticKind159::InvalidMaterialQuantity;
      if (recipe == nullptr) break;
      std::vector<Entry159>& entries =
          materials_side ? recipe->materials
                         : recipe->outputs;
      if (first.entry_index >= entries.size()) break;
      Entry159& entry = entries[first.entry_index];
      action = "authored placeholder quantity 1 for " +
               entry.item_id + " in " + recipe->id +
               " (disclosed placeholder)";
      entry.quantity = 1;
      break;
    }
    case DiagnosticKind159::SelfLoop: {
      Recipe159* recipe = recipe_at();
      if (recipe == nullptr ||
          first.entry_index >= recipe->outputs.size())
        break;
      const Entry159 looped = recipe->outputs[first.entry_index];
      if (recipe->outputs.size() > 1) {
        recipe->outputs.erase(
            recipe->outputs.begin() +
            static_cast<std::ptrdiff_t>(first.entry_index));
        action = "removed looped output entry " +
                 looped.item_id + " x" +
                 std::to_string(looped.quantity) + " from " +
                 recipe->id +
                 " (material stands, disclosed removal)";
      } else if (recipe->materials.size() > 1) {
        std::size_t material_index = recipe->materials.size();
        for (std::size_t e = 0; e < recipe->materials.size();
             ++e)
          if (recipe->materials[e].item_id == looped.item_id)
            material_index = e;
        if (material_index >= recipe->materials.size())
          break;
        const Entry159 material =
            recipe->materials[material_index];
        recipe->materials.erase(
            recipe->materials.begin() +
            static_cast<std::ptrdiff_t>(material_index));
        action = "removed looped material entry " +
                 material.item_id + " x" +
                 std::to_string(material.quantity) +
                 " from " + recipe->id +
                 " (output stands, disclosed removal)";
      } else {
        std::string note;
        const Entry159 placeholder =
            placeholder_entry(*recipe, &note);
        recipe->outputs[first.entry_index].item_id =
            placeholder.item_id;
        action = "reassigned looped output " +
                 looped.item_id + " to " +
                 placeholder.item_id + " in " + recipe->id +
                 " (disclosed placeholder; removing it "
                 "would empty a side)" +
                 note;
      }
      break;
    }
  }
  if (action.empty())
    return detail::err159("HealRefused", first.detail);
  const std::string error = validate_state159(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count159(candidate) >= diagnostics.size())
    return detail::err159(
        "HealNotReducing",
        first.detail + ":before=" +
            std::to_string(diagnostics.size()) + ":after=" +
            std::to_string(diagnostic_count159(candidate)));
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(
                  diagnostic_kind_name159(first.kind)) +
              ": " + action;
  return "";
}

// ---- Honest-gap claims -----------------------------
inline std::string claim_runtime_crafting159() {
  return detail::err159(
      "RuntimeCraftingNotDone",
      "authored_data_only:no_materials_consumed:"
      "no_outputs_produced:no_duration_run:"
      "no_world_touched");
}
inline std::string claim_persistence159() {
  return detail::err159(
      "PersistenceNotDone",
      "serialize159=canonical_in_memory_text:not_a_saved_"
      "format");
}
inline std::string claim_real_window159() {
  return detail::err159(
      "RealWindowNotVerified",
      "headless_imgui_only:real_click=NOT_VERIFIED:gpu="
      "NOT_VERIFIED");
}

inline std::string describe159(const State159& state) {
  const Summary159 summary = summary159(state);
  std::string out = "craft159";
  out += " items=" + std::to_string(summary.item_count);
  out += " distinct_items=" +
         std::to_string(summary.distinct_item_count);
  out += " recipes=" + std::to_string(summary.recipe_count);
  out += " distinct_recipes=" +
         std::to_string(summary.distinct_recipe_count);
  out += " material_entries=" +
         std::to_string(summary.material_entry_count);
  out += " output_entries=" +
         std::to_string(summary.output_entry_count);
  out += " total_material_units=" +
         std::to_string(summary.total_material_units);
  out += " total_output_units=" +
         std::to_string(summary.total_output_units);
  out += " total_material_value=" +
         std::to_string(summary.total_material_value);
  out += " total_output_value=" +
         std::to_string(summary.total_output_value);
  out += " total_net_value=" +
         std::to_string(summary.total_net_value);
  out += " withheld_recipes=" +
         std::to_string(summary.withheld_recipe_count);
  out += " diagnostics=" +
         std::to_string(summary.diagnostic_count);
  out += " summary=" + summary.status;
  out += " capacity=" + std::to_string(state.capacity);
  out += " authored_only=";
  out += state.authored_only ? "true" : "false";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " runtime_crafting=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
struct Probe159 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t item_count = 0;
  std::size_t recipe_count = 0;
  std::size_t material_entry_count = 0;
  std::size_t output_entry_count = 0;
  std::int64_t total_material_units = 0;
  std::int64_t total_output_units = 0;
  std::int64_t total_material_value = 0;
  std::int64_t total_output_value = 0;
  std::int64_t total_net_value = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  Summary159 summary;
  std::vector<ItemRow159> item_rows;
  std::vector<EntryRow159> entry_rows;
  std::vector<Diagnostic159> diagnostics;
};

struct SectionResult159 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t item_rows_shown = 0;
  std::size_t entry_rows_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t value_bars_shown = 0;
};

namespace detail {
inline void apply_edit159(State159* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline void status_text159(const std::string& status) {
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
inline std::string unique_item_id159(const State159& state,
                                     const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_item(buf) == nullptr) return buf;
  }
}
inline std::string unique_recipe_id159(
    const State159& state, const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_recipe(buf) == nullptr) return buf;
  }
}
}  // namespace detail

inline SectionResult159 render_section159(
    State159* state, Probe159* probe = nullptr) {
  SectionResult159 result;
  Probe159 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe159();
  if (state == nullptr) {
    result.error =
        detail::err159("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Crafting / recipes (159)";

  ImGui::Separator();
  ImGui::TextUnformatted("Crafting / recipes (159)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Quest / Dialogue below shops; "
      "authored_only, runtime crafting NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##159"))
    detail::apply_edit159(
        state, load_demo159(state),
        "loaded authored demo (5 item definitions, 5 "
        "recipe rows, 4 distinct, 5 named diagnostics; "
        "authored data only, nothing is crafted)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##159"))
    detail::apply_edit159(state, clear159(state),
                          "cleared to no items or recipes");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##159")) {
    std::string healed;
    const std::string error = heal_first159(state, &healed);
    detail::apply_edit159(
        state, error,
        "healed " + healed +
            " (placeholders are disclosed)");
  }
  if (ImGui::SmallButton("Add Item##159")) {
    const std::string id =
        detail::unique_item_id159(*state, "item");
    detail::apply_edit159(
        state,
        add_item159(state,
                    make_item159(id, id, Category159::Misc,
                                 Rarity159::Common, 1, 0, 1,
                                 "Authored item.")),
        "added item definition " + id);
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Recipe##159")) {
    // A clean recipe needs two distinct items so
    // the material is never its own output; author
    // disclosed placeholder items first when the
    // table cannot supply them.
    std::string note;
    std::string error;
    std::vector<std::string> distinct;
    for (const ItemDef159& item : state->items) {
      if (std::find(distinct.begin(), distinct.end(),
                    item.id) == distinct.end())
        distinct.push_back(item.id);
    }
    while (error.empty() && distinct.size() < 2) {
      const std::string item_id =
          detail::unique_item_id159(*state, "item");
      error = add_item159(
          state, make_item159(item_id, item_id,
                              Category159::Misc,
                              Rarity159::Common, 1, 0, 1,
                              "Authored item."));
      if (error.empty()) {
        distinct.push_back(item_id);
        note += " (authored placeholder item " + item_id +
                ", disclosed)";
      }
    }
    if (!error.empty()) {
      detail::apply_edit159(state, error, "");
    } else {
      const std::string id =
          detail::unique_recipe_id159(*state, "recipe");
      Recipe159 recipe = make_recipe159(
          id, id, Station159::Workbench, 1000);
      recipe.materials.push_back(
          make_entry159(distinct[0], 1));
      recipe.outputs.push_back(make_entry159(distinct[1], 1));
      detail::apply_edit159(
          state, add_recipe159(state, recipe),
          "added recipe " + id +
              " (workbench, 1000 ms, first item to "
              "second item)" +
              note);
    }
  }

  const std::vector<ItemRow159> item_rows =
      item_rows159(*state);
  const std::vector<EntryRow159> entry_rows =
      entry_rows159(*state);
  const std::vector<Diagnostic159> diagnostics =
      diagnostics159(*state);
  const Summary159 summary = summary159(*state);
  probe->item_rows = item_rows;
  probe->entry_rows = entry_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->item_count = summary.item_count;
  probe->recipe_count = summary.recipe_count;
  probe->material_entry_count = summary.material_entry_count;
  probe->output_entry_count = summary.output_entry_count;
  probe->total_material_units = summary.total_material_units;
  probe->total_output_units = summary.total_output_units;
  probe->total_material_value = summary.total_material_value;
  probe->total_output_value = summary.total_output_value;
  probe->total_net_value = summary.total_net_value;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu item definitions (%zu distinct), %zu recipes "
      "(%zu distinct, %zu material entries, %zu output "
      "entries, %lld material units, %lld output units, "
      "known material value %lld, known output value "
      "%lld, known net value %lld, %zu withheld), "
      "capacity %zu, %zu diagnostics (%zu definition, "
      "%zu reference, %zu loop, %zu capacity), summary %s",
      summary.item_count, summary.distinct_item_count,
      summary.recipe_count, summary.distinct_recipe_count,
      summary.material_entry_count,
      summary.output_entry_count,
      static_cast<long long>(summary.total_material_units),
      static_cast<long long>(summary.total_output_units),
      static_cast<long long>(summary.total_material_value),
      static_cast<long long>(summary.total_output_value),
      static_cast<long long>(summary.total_net_value),
      summary.withheld_recipe_count, state->capacity,
      summary.diagnostic_count, summary.definition_count,
      summary.reference_count, summary.loop_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Value bars: one per recipe row; the fill is
  // the known output value against the widest
  // recipe side value, with the material value
  // marked inside it. Withheld rows are grey and
  // named, never shown as a share.
  if (!state->recipes.empty()) {
    std::int64_t widest = 1;
    for (const Recipe159& recipe : state->recipes) {
      const RecipeEvaluation159 evaluation =
          evaluate_recipe159(*state, recipe.id);
      if (!evaluation.withheld) {
        widest = std::max(widest, evaluation.material_value);
        widest = std::max(widest, evaluation.output_value);
      }
    }
    const float label_w = 400.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->recipes.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##craft159_values", ImVec2(0.0f, canvas_h), true,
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
                    "recipe (station, duration ms, entries)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "output value (material value marked)");
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->recipes.size();
           ++i) {
        const Recipe159& recipe = state->recipes[i];
        const bool duplicate =
            !seen.insert(recipe.id).second;
        const RecipeEvaluation159 evaluation =
            evaluate_recipe159(*state, recipe.id);
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        char label[320];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, %lld ms, %zu materials, %zu outputs)",
            recipe.id.c_str(),
            station_name159(recipe.station),
            static_cast<long long>(recipe.duration_ms),
            recipe.materials.size(), recipe.outputs.size());
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w,
                             y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.output_value > 0) {
          const float fraction = std::min(
              1.0f,
              static_cast<float>(evaluation.output_value) /
                  static_cast<float>(widest));
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * fraction, bar_max.y),
              IM_COL32(90, 200, 110, 255));
          const float material_fraction = std::min(
              fraction,
              static_cast<float>(
                  std::max<std::int64_t>(
                      evaluation.material_value, 0)) /
                  static_cast<float>(widest));
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * material_fraction,
                     bar_max.y),
              IM_COL32(240, 200, 90, 255));
        }
        draw->AddRect(bar_min, bar_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        std::string note_text;
        if (duplicate) {
          note_text = "withheld: DuplicateRecipeId";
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
              std::to_string(evaluation.material_value) +
              " -> " +
              std::to_string(evaluation.output_value) +
              " value, net " +
              std::to_string(evaluation.net_value) + ", " +
              evaluation.station + " " +
              std::to_string(evaluation.duration_ms) + " ms";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s",
                      note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.value_bars_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Value bars: authored rows only; withheld recipes "
        "are grey and named, nothing is crafted.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic159& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!item_rows.empty() &&
      ImGui::BeginTable("##craft159_items", 7,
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
        "Material in", ImGuiTableColumnFlags_WidthFixed,
        110.0f);
    ImGui::TableSetupColumn(
        "Output of", ImGuiTableColumnFlags_WidthFixed,
        110.0f);
    ImGui::TableSetupColumn(
        "Units", ImGuiTableColumnFlags_WidthFixed, 110.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const ItemRow159& row : item_rows) {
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
                      row.material_recipes));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%llu",
                  static_cast<unsigned long long>(
                      row.output_recipes));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%lld / %lld",
                  static_cast<long long>(row.material_units),
                  static_cast<long long>(row.output_units));
      ImGui::TableSetColumnIndex(6);
      detail::status_text159(row.status);
      ++result.item_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!entry_rows.empty() &&
      ImGui::BeginTable("##craft159_entries", 8,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Recipe", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Side", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Item", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Quantity", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Unit value", ImGuiTableColumnFlags_WidthFixed,
        100.0f);
    ImGui::TableSetupColumn(
        "Line value", ImGuiTableColumnFlags_WidthFixed,
        100.0f);
    ImGui::TableSetupColumn(
        "Station", ImGuiTableColumnFlags_WidthFixed, 100.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const EntryRow159& row : entry_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.recipe_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.side.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::TextUnformatted(row.item_id.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%lld",
                  static_cast<long long>(row.quantity));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld",
                  static_cast<long long>(row.unit_value));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%lld",
                  static_cast<long long>(row.line_value));
      ImGui::TableSetColumnIndex(6);
      ImGui::TextUnformatted(row.station.c_str());
      ImGui::TableSetColumnIndex(7);
      detail::status_text159(row.status);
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
  probe->footer = describe159(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::craft159
