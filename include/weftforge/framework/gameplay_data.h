#pragma once

// Shuttleforge gameplay framework data layer (2026-12-25,
// clean-room). Complements framework/rpg.h (simple stack
// counts + basic quest loop, untouched) with the slot-based
// transactional layer natural-life style games need:
//   - item definitions + registry, slot/hotbar inventory
//     with drag move/split/merge/swap, unlimited-backpack
//     mode (owner game spec, engine-configurable), weight
//     limit mode, per-stack freshness/quality/durability
//     metadata decaying with game time;
//   - crafting recipes (inputs/tool/station/outputs/
//     byproducts, missing-material report, recipe-book
//     unlock) and a cooking state machine (raw/underdone/
//     done/burnt from a temperature-time integral, flip
//     evenness, quality scored by doneness window);
//   - quests with typed objectives (counter / reach-zone /
//     deliver-item) and a dialogue graph (choices gated by
//     ai::Blackboard conditions, effects written back,
//     cycles legal, dead ends named in validation);
//   - save round-trip through world::SaveValue documents
//     (pack_save envelope compatible), transactional load.
// Data layer only: no UI, no world placement, no eating/
// combat effects, cooking quality is a scoring model not a
// food-safety or taste claim. All mutating operations are
// transactional: on a named error nothing changes, and item
// totals are conserved except where add/remove/craft/turn-in
// explicitly create or consume.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/framework/ai_behavior.h"
#include "weftforge/world/save_versioning.h"

namespace wf::gameplay {

enum class GameplayError {
  None,
  InvalidDef,        // empty id / bad stack / bad weight ...
  DuplicateId,
  UnknownItem,
  UnknownRecipe,
  UnknownQuest,
  UnknownNode,
  InvalidCount,
  NoSpace,           // slots cannot hold the whole add
  OverWeight,
  InsufficientItems,
  SlotOutOfRange,
  EmptySlot,
  SameSlot,
  NotMergeable,      // different item or metadata
  RecipeLocked,
  WrongStation,
  MissingTool,
  MissingMaterials,
  OutputNoSpace,     // craft result would not fit
  PrerequisiteUnmet,
  BadQuestState,
  ObjectivesUnmet,
  BadChoice,
  BadSaveData,
  InvalidArgument,
};

inline const char* to_string(GameplayError e) {
  switch (e) {
    case GameplayError::None: return "None";
    case GameplayError::InvalidDef: return "InvalidDef";
    case GameplayError::DuplicateId: return "DuplicateId";
    case GameplayError::UnknownItem: return "UnknownItem";
    case GameplayError::UnknownRecipe: return "UnknownRecipe";
    case GameplayError::UnknownQuest: return "UnknownQuest";
    case GameplayError::UnknownNode: return "UnknownNode";
    case GameplayError::InvalidCount: return "InvalidCount";
    case GameplayError::NoSpace: return "NoSpace";
    case GameplayError::OverWeight: return "OverWeight";
    case GameplayError::InsufficientItems:
      return "InsufficientItems";
    case GameplayError::SlotOutOfRange: return "SlotOutOfRange";
    case GameplayError::EmptySlot: return "EmptySlot";
    case GameplayError::SameSlot: return "SameSlot";
    case GameplayError::NotMergeable: return "NotMergeable";
    case GameplayError::RecipeLocked: return "RecipeLocked";
    case GameplayError::WrongStation: return "WrongStation";
    case GameplayError::MissingTool: return "MissingTool";
    case GameplayError::MissingMaterials:
      return "MissingMaterials";
    case GameplayError::OutputNoSpace: return "OutputNoSpace";
    case GameplayError::PrerequisiteUnmet:
      return "PrerequisiteUnmet";
    case GameplayError::BadQuestState: return "BadQuestState";
    case GameplayError::ObjectivesUnmet:
      return "ObjectivesUnmet";
    case GameplayError::BadChoice: return "BadChoice";
    case GameplayError::BadSaveData: return "BadSaveData";
    case GameplayError::InvalidArgument:
      return "InvalidArgument";
  }
  return "?";
}

// ---- Items ------------------------------------------------------------

struct ItemDef {
  std::string id;
  std::string name_key;  // localization key, not display text
  std::int64_t max_stack = 1;      // >= 1
  double weight_kg = 0.0;          // per unit, >= 0
  std::set<std::string> tags;
  double max_durability = 0.0;     // 0 = indestructible/none
  // Freshness half-life in game hours; 0 = never spoils.
  double freshness_half_life_hours = 0.0;

  GameplayError validate() const {
    if (id.empty() || name_key.empty()) return GameplayError::InvalidDef;
    if (max_stack < 1) return GameplayError::InvalidDef;
    if (!(weight_kg >= 0.0) || !std::isfinite(weight_kg))
      return GameplayError::InvalidDef;
    if (!(max_durability >= 0.0) ||
        !(freshness_half_life_hours >= 0.0))
      return GameplayError::InvalidDef;
    return GameplayError::None;
  }
  bool has_tag(const std::string& tag) const {
    return tags.count(tag) != 0;
  }
};

class ItemRegistry {
 public:
  GameplayError define(ItemDef def) {
    if (GameplayError e = def.validate(); e != GameplayError::None)
      return e;
    if (defs_.count(def.id)) return GameplayError::DuplicateId;
    defs_.emplace(def.id, std::move(def));
    return GameplayError::None;
  }
  const ItemDef* find(const std::string& id) const {
    auto it = defs_.find(id);
    return it == defs_.end() ? nullptr : &it->second;
  }
  std::size_t size() const { return defs_.size(); }
  std::vector<std::string> ids() const {
    std::vector<std::string> out;
    for (const auto& [id, _] : defs_) out.push_back(id);
    return out;  // map order: deterministic
  }

 private:
  std::map<std::string, ItemDef> defs_;
};

// One slot's contents. Metadata is per-stack: stacks only
// merge when item and metadata match (within epsilon), so a
// fresh steak never silently averages with a spoiled one.
struct ItemStack {
  std::string item_id;
  std::int64_t count = 0;
  double durability = -1.0;  // -1 = def has none / full
  double freshness = 1.0;    // 0..1
  double quality = 1.0;      // 0..1
  double created_game_hours = 0.0;

  bool metadata_matches(const ItemStack& o) const {
    constexpr double kEps = 1e-9;
    return item_id == o.item_id &&
           std::fabs(durability - o.durability) <= kEps &&
           std::fabs(freshness - o.freshness) <= kEps &&
           std::fabs(quality - o.quality) <= kEps;
  }
  bool spoiled() const { return freshness < 0.05; }
};

// ---- Inventory ----------------------------------------------------------

struct InventoryConfig {
  std::size_t slot_count = 40;
  std::size_t hotbar_count = 9;  // first N slots are hotbar
  // Unlimited backpack (owner game spec): adds always fit,
  // slot vector grows; weight limit ignored. Engine games
  // that want limits turn this off.
  bool unlimited = false;
  double weight_limit_kg = 0.0;  // 0 = no weight limit
};

class Inventory {
 public:
  Inventory(const ItemRegistry& registry, InventoryConfig cfg)
      : registry_(&registry), cfg_(cfg) {
    if (cfg_.hotbar_count > cfg_.slot_count && !cfg_.unlimited)
      cfg_.hotbar_count = cfg_.slot_count;
    slots_.resize(cfg_.unlimited ? cfg_.hotbar_count
                                 : cfg_.slot_count);
  }

  const InventoryConfig& config() const { return cfg_; }
  std::size_t slot_count() const { return slots_.size(); }
  const std::optional<ItemStack>& slot(std::size_t i) const {
    static const std::optional<ItemStack> kEmpty;
    return i < slots_.size() ? slots_[i] : kEmpty;
  }
  std::int64_t count_of(const std::string& item_id) const {
    std::int64_t n = 0;
    for (const auto& s : slots_)
      if (s && s->item_id == item_id) n += s->count;
    return n;
  }
  std::int64_t total_items() const {
    std::int64_t n = 0;
    for (const auto& s : slots_)
      if (s) n += s->count;
    return n;
  }
  double total_weight_kg() const {
    double w = 0.0;
    for (const auto& s : slots_) {
      if (!s) continue;
      if (const ItemDef* d = registry_->find(s->item_id))
        w += d->weight_kg * static_cast<double>(s->count);
    }
    return w;
  }

  // Transactional add: merges into matching stacks first,
  // then empty slots (growing in unlimited mode). On error
  // the inventory is unchanged.
  GameplayError add(ItemStack stack) {
    const ItemDef* def = registry_->find(stack.item_id);
    if (!def) return GameplayError::UnknownItem;
    if (stack.count <= 0) return GameplayError::InvalidCount;
    if (stack.freshness < 0.0 || stack.freshness > 1.0 ||
        stack.quality < 0.0 || stack.quality > 1.0)
      return GameplayError::InvalidArgument;
    if (!cfg_.unlimited && cfg_.weight_limit_kg > 0.0 &&
        total_weight_kg() +
                def->weight_kg * static_cast<double>(stack.count) >
            cfg_.weight_limit_kg + 1e-9)
      return GameplayError::OverWeight;
    std::vector<std::optional<ItemStack>> next = slots_;
    std::int64_t remaining = stack.count;
    for (auto& s : next) {
      if (remaining == 0) break;
      if (s && s->metadata_matches(stack) &&
          s->count < def->max_stack) {
        const std::int64_t take =
            std::min(remaining, def->max_stack - s->count);
        s->count += take;
        remaining -= take;
      }
    }
    while (remaining > 0) {
      auto it = std::find_if(next.begin(), next.end(),
                             [](const std::optional<ItemStack>& s) {
                               return !s.has_value();
                             });
      if (it == next.end()) {
        if (!cfg_.unlimited) return GameplayError::NoSpace;
        next.emplace_back(std::nullopt);
        it = next.end() - 1;
      }
      ItemStack placed = stack;
      placed.count = std::min(remaining, def->max_stack);
      remaining -= placed.count;
      *it = placed;
    }
    slots_ = std::move(next);
    return GameplayError::None;
  }
  GameplayError add(const std::string& item_id, std::int64_t count) {
    ItemStack s;
    s.item_id = item_id;
    s.count = count;
    if (const ItemDef* d = registry_->find(item_id);
        d && d->max_durability > 0.0)
      s.durability = d->max_durability;
    return add(std::move(s));
  }

  // Transactional remove across stacks (oldest slot first).
  // Metadata-specific removal is remove_from_slot's job.
  GameplayError remove(const std::string& item_id,
                       std::int64_t count) {
    if (!registry_->find(item_id)) return GameplayError::UnknownItem;
    if (count <= 0) return GameplayError::InvalidCount;
    if (count_of(item_id) < count)
      return GameplayError::InsufficientItems;
    std::int64_t remaining = count;
    for (auto& s : slots_) {
      if (remaining == 0) break;
      if (s && s->item_id == item_id) {
        const std::int64_t take = std::min(remaining, s->count);
        s->count -= take;
        remaining -= take;
        if (s->count == 0) s.reset();
      }
    }
    return GameplayError::None;
  }

  // Drag operation: move `count` units from one slot to
  // another. Empty target = place/split; same item+metadata
  // = merge up to max_stack (remainder stays in source);
  // different contents with count == whole stack = swap;
  // partial move onto different contents is NotMergeable.
  // Transactional: errors leave both slots untouched.
  GameplayError move_slot(std::size_t from, std::size_t to,
                          std::int64_t count) {
    if (from >= slots_.size() || to >= slots_.size())
      return GameplayError::SlotOutOfRange;
    if (from == to) return GameplayError::SameSlot;
    if (!slots_[from]) return GameplayError::EmptySlot;
    if (count <= 0 || count > slots_[from]->count)
      return GameplayError::InvalidCount;
    const ItemDef* def = registry_->find(slots_[from]->item_id);
    if (!def) return GameplayError::UnknownItem;
    if (!slots_[to]) {
      ItemStack placed = *slots_[from];
      placed.count = count;
      slots_[from]->count -= count;
      if (slots_[from]->count == 0) slots_[from].reset();
      slots_[to] = placed;
      return GameplayError::None;
    }
    if (slots_[to]->metadata_matches(*slots_[from])) {
      const std::int64_t room = def->max_stack - slots_[to]->count;
      const std::int64_t moved = std::min(count, room);
      if (moved <= 0) return GameplayError::NoSpace;
      slots_[to]->count += moved;
      slots_[from]->count -= moved;
      if (slots_[from]->count == 0) slots_[from].reset();
      return GameplayError::None;
    }
    if (count != slots_[from]->count)
      return GameplayError::NotMergeable;
    std::swap(slots_[from], slots_[to]);
    return GameplayError::None;
  }

  // Hotbar selection (first hotbar_count slots).
  GameplayError select_hotbar(std::size_t index) {
    if (index >= cfg_.hotbar_count || index >= slots_.size())
      return GameplayError::SlotOutOfRange;
    selected_ = index;
    return GameplayError::None;
  }
  std::size_t selected_hotbar() const { return selected_; }
  const std::optional<ItemStack>& selected_stack() const {
    return slot(selected_);
  }

  // Freshness decays by def half-life; quality decays at
  // half that rate. Spoiled stacks stay until removed --
  // disposal is game policy, not data-layer policy.
  GameplayError advance_time(double game_hours) {
    if (!(game_hours >= 0.0) || !std::isfinite(game_hours))
      return GameplayError::InvalidArgument;
    for (auto& s : slots_) {
      if (!s) continue;
      const ItemDef* d = registry_->find(s->item_id);
      if (!d || d->freshness_half_life_hours <= 0.0) continue;
      const double f = std::pow(
          0.5, game_hours / d->freshness_half_life_hours);
      s->freshness *= f;
      s->quality *= std::sqrt(f);
    }
    return GameplayError::None;
  }

  // Wear one stack; returns true via `broke` when durability
  // reaches zero and the stack is removed.
  GameplayError damage_slot(std::size_t index, double amount,
                            bool* broke) {
    if (broke) *broke = false;
    if (index >= slots_.size()) return GameplayError::SlotOutOfRange;
    if (!slots_[index]) return GameplayError::EmptySlot;
    if (!(amount >= 0.0)) return GameplayError::InvalidArgument;
    const ItemDef* d = registry_->find(slots_[index]->item_id);
    if (!d || d->max_durability <= 0.0)
      return GameplayError::InvalidArgument;
    if (slots_[index]->durability < 0.0)
      slots_[index]->durability = d->max_durability;
    slots_[index]->durability -= amount;
    if (slots_[index]->durability <= 0.0) {
      slots_[index].reset();
      if (broke) *broke = true;
    }
    return GameplayError::None;
  }

  // Save support (used by gameplay save functions below).
  const std::vector<std::optional<ItemStack>>& slots() const {
    return slots_;
  }
  GameplayError restore_slots(
      std::vector<std::optional<ItemStack>> slots,
      std::size_t selected) {
    for (const auto& s : slots) {
      if (!s) continue;
      const ItemDef* d = registry_->find(s->item_id);
      if (!d) return GameplayError::UnknownItem;
      if (s->count <= 0 || s->count > d->max_stack)
        return GameplayError::BadSaveData;
    }
    if (!cfg_.unlimited && slots.size() > cfg_.slot_count)
      return GameplayError::BadSaveData;
    if (slots.size() < cfg_.hotbar_count)
      slots.resize(cfg_.hotbar_count);
    if (!cfg_.unlimited) slots.resize(cfg_.slot_count);
    slots_ = std::move(slots);
    selected_ = selected < cfg_.hotbar_count ? selected : 0;
    return GameplayError::None;
  }

 private:
  const ItemRegistry* registry_;
  InventoryConfig cfg_;
  std::vector<std::optional<ItemStack>> slots_;
  std::size_t selected_ = 0;
};

// ---- Crafting -----------------------------------------------------------

struct RecipeItem {
  std::string item_id;
  std::int64_t count = 1;
};

struct Recipe {
  std::string id;
  std::vector<RecipeItem> inputs;      // consumed
  std::string tool_item;               // required, not consumed
  std::string station_tag;             // empty = anywhere
  double duration_sec = 0.0;
  std::vector<RecipeItem> outputs;
  std::vector<RecipeItem> byproducts;
  bool starts_unlocked = true;  // recipe-book gate

  GameplayError validate(const ItemRegistry& registry) const {
    if (id.empty() || outputs.empty())
      return GameplayError::InvalidDef;
    if (!(duration_sec >= 0.0)) return GameplayError::InvalidDef;
    auto check = [&](const std::vector<RecipeItem>& v) {
      for (const RecipeItem& ri : v) {
        if (ri.count <= 0) return GameplayError::InvalidDef;
        if (!registry.find(ri.item_id))
          return GameplayError::UnknownItem;
      }
      return GameplayError::None;
    };
    if (GameplayError e = check(inputs); e != GameplayError::None)
      return e;
    if (GameplayError e = check(outputs); e != GameplayError::None)
      return e;
    if (GameplayError e = check(byproducts);
        e != GameplayError::None)
      return e;
    if (!tool_item.empty() && !registry.find(tool_item))
      return GameplayError::UnknownItem;
    return GameplayError::None;
  }
};

struct CraftReport {
  GameplayError error = GameplayError::None;
  // (item_id, shortfall) for every input not fully held.
  std::vector<std::pair<std::string, std::int64_t>> missing;
  bool ok() const { return error == GameplayError::None; }
};

class RecipeBook {
 public:
  explicit RecipeBook(const ItemRegistry& registry)
      : registry_(&registry) {}

  GameplayError define(Recipe recipe) {
    if (GameplayError e = recipe.validate(*registry_);
        e != GameplayError::None)
      return e;
    if (recipes_.count(recipe.id)) return GameplayError::DuplicateId;
    if (recipe.starts_unlocked) known_.insert(recipe.id);
    recipes_.emplace(recipe.id, std::move(recipe));
    return GameplayError::None;
  }
  const Recipe* find(const std::string& id) const {
    auto it = recipes_.find(id);
    return it == recipes_.end() ? nullptr : &it->second;
  }
  bool known(const std::string& id) const {
    return known_.count(id) != 0;
  }
  GameplayError unlock(const std::string& id) {
    if (!recipes_.count(id)) return GameplayError::UnknownRecipe;
    known_.insert(id);
    return GameplayError::None;
  }
  const std::set<std::string>& known_recipes() const {
    return known_;
  }
  void restore_known(std::set<std::string> known) {
    known_.clear();
    for (const std::string& id : known)
      if (recipes_.count(id)) known_.insert(id);
  }

  // Full pre-check without mutating: lock, station, tool,
  // and every missing input with its shortfall.
  CraftReport can_craft(const Inventory& inv,
                        const std::string& recipe_id,
                        const std::set<std::string>& stations) const {
    CraftReport r;
    const Recipe* recipe = find(recipe_id);
    if (!recipe) {
      r.error = GameplayError::UnknownRecipe;
      return r;
    }
    if (!known(recipe_id)) {
      r.error = GameplayError::RecipeLocked;
      return r;
    }
    if (!recipe->station_tag.empty() &&
        stations.count(recipe->station_tag) == 0) {
      r.error = GameplayError::WrongStation;
      return r;
    }
    if (!recipe->tool_item.empty() &&
        inv.count_of(recipe->tool_item) < 1) {
      r.error = GameplayError::MissingTool;
      return r;
    }
    std::map<std::string, std::int64_t> need;
    for (const RecipeItem& ri : recipe->inputs)
      need[ri.item_id] += ri.count;
    for (const auto& [item, n] : need) {
      const std::int64_t held = inv.count_of(item);
      if (held < n) r.missing.emplace_back(item, n - held);
    }
    if (!r.missing.empty()) r.error = GameplayError::MissingMaterials;
    return r;
  }

  // Transactional craft: simulated on a copy first, so a
  // result that would not fit consumes nothing.
  CraftReport craft(Inventory& inv, const std::string& recipe_id,
                    const std::set<std::string>& stations) const {
    CraftReport r = can_craft(inv, recipe_id, stations);
    if (!r.ok()) return r;
    const Recipe& recipe = *find(recipe_id);
    Inventory sim = inv;
    for (const RecipeItem& ri : recipe.inputs) {
      if (sim.remove(ri.item_id, ri.count) != GameplayError::None) {
        r.error = GameplayError::MissingMaterials;
        return r;
      }
    }
    for (const RecipeItem& ri : recipe.outputs) {
      if (sim.add(ri.item_id, ri.count) != GameplayError::None) {
        r.error = GameplayError::OutputNoSpace;
        return r;
      }
    }
    for (const RecipeItem& ri : recipe.byproducts) {
      if (sim.add(ri.item_id, ri.count) != GameplayError::None) {
        r.error = GameplayError::OutputNoSpace;
        return r;
      }
    }
    inv = sim;
    return r;
  }

 private:
  const ItemRegistry* registry_;
  std::map<std::string, Recipe> recipes_;
  std::set<std::string> known_;
};

// ---- Cooking ------------------------------------------------------------
// Temperature-time integral model. Doneness 1.0 = just done;
// the quality window is [1.0, 1.4]; >= 2.0 is burnt. Each
// side accumulates separately: the exposed side cooks at
// full rate, the far side at 35%, so flipping evens the
// result and uneven cooking costs quality. This scores a
// game item; it is not a food-safety model.

enum class CookState { Raw, Underdone, Done, Burnt };

inline const char* to_string(CookState s) {
  switch (s) {
    case CookState::Raw: return "Raw";
    case CookState::Underdone: return "Underdone";
    case CookState::Done: return "Done";
    case CookState::Burnt: return "Burnt";
  }
  return "?";
}

struct CookResult {
  CookState state = CookState::Raw;
  double doneness = 0.0;   // mean of both sides
  double evenness = 1.0;   // 1 = both sides equal
  double quality = 0.0;    // 0..1
  int flips = 0;
};

class CookSession {
 public:
  explicit CookSession(std::string item_id)
      : item_id_(std::move(item_id)) {}

  const std::string& item_id() const { return item_id_; }
  int flips() const { return flips_; }

  // Doneness rate per second at a surface temperature.
  // Below 60C nothing cooks; rate saturates at 260C.
  static double rate_per_sec(double temp_c) {
    if (!(temp_c > 60.0)) return 0.0;
    const double t = std::min(temp_c, 260.0);
    return (t - 60.0) / 200.0 * 0.02;  // 160C -> 0.01/s
  }

  GameplayError advance(double dt_sec, double temp_c) {
    if (!(dt_sec >= 0.0) || !std::isfinite(dt_sec) ||
        !std::isfinite(temp_c))
      return GameplayError::InvalidArgument;
    const double rate = rate_per_sec(temp_c) * dt_sec;
    side_[exposed_] += rate;
    side_[1 - exposed_] += rate * 0.35;
    return GameplayError::None;
  }
  void flip() {
    exposed_ = 1 - exposed_;
    ++flips_;
  }

  CookResult result() const {
    CookResult r;
    r.doneness = (side_[0] + side_[1]) * 0.5;
    const double sum = side_[0] + side_[1];
    r.evenness =
        sum > 0.0 ? 1.0 - std::fabs(side_[0] - side_[1]) / sum : 1.0;
    r.flips = flips_;
    if (r.doneness < 0.35) {
      r.state = CookState::Raw;
    } else if (r.doneness < 1.0) {
      r.state = CookState::Underdone;
    } else if (r.doneness < 2.0) {
      r.state = CookState::Done;
    } else {
      r.state = CookState::Burnt;
    }
    // Quality: rises to 1 at doneness 1.0, flat through the
    // [1.0, 1.4] window, then falls to 0.1 at burnt 2.0+.
    double q;
    if (r.doneness < 1.0) {
      q = 0.15 + 0.85 * (r.doneness / 1.0);
      if (r.state == CookState::Raw) q *= 0.4;
    } else if (r.doneness <= 1.4) {
      q = 1.0;
    } else if (r.doneness < 2.0) {
      q = 1.0 - 0.9 * ((r.doneness - 1.4) / 0.6);
    } else {
      q = 0.1;
    }
    // Uneven sides cost up to half the quality.
    q *= 0.5 + 0.5 * r.evenness;
    r.quality = std::clamp(q, 0.0, 1.0);
    return r;
  }

 private:
  std::string item_id_;
  double side_[2] = {0.0, 0.0};
  int exposed_ = 0;
  int flips_ = 0;
};

// ---- Quests (typed objectives) -------------------------------------------

enum class ObjectiveKind { Counter, ReachZone, DeliverItem };
enum class QuestPhase {
  NotAccepted,
  Active,
  ReadyToTurnIn,
  Completed,
  Failed,
};

inline const char* to_string(QuestPhase p) {
  switch (p) {
    case QuestPhase::NotAccepted: return "NotAccepted";
    case QuestPhase::Active: return "Active";
    case QuestPhase::ReadyToTurnIn: return "ReadyToTurnIn";
    case QuestPhase::Completed: return "Completed";
    case QuestPhase::Failed: return "Failed";
  }
  return "?";
}

struct QuestObjective {
  ObjectiveKind kind = ObjectiveKind::Counter;
  // Counter name / zone id / item id, by kind.
  std::string key;
  std::int64_t target = 1;
};

struct QuestDef2 {
  std::string id;
  std::string title_key;
  std::string prerequisite_quest;  // empty = none
  std::vector<QuestObjective> objectives;
};

struct QuestEvent {
  std::string name;  // accepted/ready/completed/failed
  std::string quest_id;
};

class QuestBook {
 public:
  GameplayError define(QuestDef2 def) {
    if (def.id.empty() || def.title_key.empty() ||
        def.objectives.empty())
      return GameplayError::InvalidDef;
    for (const QuestObjective& o : def.objectives)
      if (o.key.empty() || o.target <= 0)
        return GameplayError::InvalidDef;
    if (quests_.count(def.id)) return GameplayError::DuplicateId;
    QuestRuntime rt;
    rt.def = std::move(def);
    rt.progress.assign(rt.def.objectives.size(), 0);
    quests_.emplace(rt.def.id, std::move(rt));
    return GameplayError::None;
  }

  std::optional<QuestPhase> phase(const std::string& id) const {
    auto it = quests_.find(id);
    if (it == quests_.end()) return std::nullopt;
    return it->second.phase;
  }
  std::vector<std::int64_t> progress(const std::string& id) const {
    auto it = quests_.find(id);
    return it == quests_.end() ? std::vector<std::int64_t>{}
                                : it->second.progress;
  }

  GameplayError accept(const std::string& id) {
    auto it = quests_.find(id);
    if (it == quests_.end()) return GameplayError::UnknownQuest;
    if (it->second.phase != QuestPhase::NotAccepted)
      return GameplayError::BadQuestState;
    const std::string& pre = it->second.def.prerequisite_quest;
    if (!pre.empty()) {
      auto pit = quests_.find(pre);
      if (pit == quests_.end() ||
          pit->second.phase != QuestPhase::Completed)
        return GameplayError::PrerequisiteUnmet;
    }
    it->second.phase = QuestPhase::Active;
    events_.push_back({"accepted", id});
    refresh(it->second);
    return GameplayError::None;
  }

  // Counter objectives advance by name across active quests.
  GameplayError report_counter(const std::string& counter,
                               std::int64_t delta) {
    if (counter.empty() || delta <= 0)
      return GameplayError::InvalidArgument;
    for (auto& [id, rt] : quests_) {
      if (rt.phase != QuestPhase::Active) continue;
      bool touched = false;
      for (std::size_t i = 0; i < rt.def.objectives.size(); ++i) {
        const QuestObjective& o = rt.def.objectives[i];
        if (o.kind == ObjectiveKind::Counter && o.key == counter) {
          rt.progress[i] = std::min(o.target, rt.progress[i] + delta);
          touched = true;
        }
      }
      if (touched) refresh(rt);
    }
    return GameplayError::None;
  }

  GameplayError enter_zone(const std::string& zone_id) {
    if (zone_id.empty()) return GameplayError::InvalidArgument;
    for (auto& [id, rt] : quests_) {
      if (rt.phase != QuestPhase::Active) continue;
      bool touched = false;
      for (std::size_t i = 0; i < rt.def.objectives.size(); ++i) {
        const QuestObjective& o = rt.def.objectives[i];
        if (o.kind == ObjectiveKind::ReachZone && o.key == zone_id) {
          rt.progress[i] = o.target;
          touched = true;
        }
      }
      if (touched) refresh(rt);
    }
    return GameplayError::None;
  }

  // Deliver objectives are checked against the live
  // inventory: call after inventory changes. Items are only
  // consumed at turn-in, never here.
  void refresh_deliveries(const Inventory& inv) {
    for (auto& [id, rt] : quests_) {
      if (rt.phase != QuestPhase::Active &&
          rt.phase != QuestPhase::ReadyToTurnIn)
        continue;
      for (std::size_t i = 0; i < rt.def.objectives.size(); ++i) {
        const QuestObjective& o = rt.def.objectives[i];
        if (o.kind == ObjectiveKind::DeliverItem)
          rt.progress[i] =
              std::min(o.target, inv.count_of(o.key));
      }
      refresh(rt);
    }
  }

  // Consumes deliver items transactionally and completes.
  GameplayError turn_in(const std::string& id, Inventory& inv) {
    auto it = quests_.find(id);
    if (it == quests_.end()) return GameplayError::UnknownQuest;
    refresh_deliveries(inv);
    if (it->second.phase != QuestPhase::ReadyToTurnIn)
      return GameplayError::ObjectivesUnmet;
    Inventory sim = inv;
    for (const QuestObjective& o : it->second.def.objectives) {
      if (o.kind != ObjectiveKind::DeliverItem) continue;
      if (sim.remove(o.key, o.target) != GameplayError::None)
        return GameplayError::InsufficientItems;  // inv untouched
    }
    inv = sim;
    it->second.phase = QuestPhase::Completed;
    events_.push_back({"completed", id});
    return GameplayError::None;
  }

  GameplayError fail(const std::string& id) {
    auto it = quests_.find(id);
    if (it == quests_.end()) return GameplayError::UnknownQuest;
    if (it->second.phase != QuestPhase::Active &&
        it->second.phase != QuestPhase::ReadyToTurnIn)
      return GameplayError::BadQuestState;
    it->second.phase = QuestPhase::Failed;
    events_.push_back({"failed", id});
    return GameplayError::None;
  }

  std::vector<QuestEvent> drain_events() {
    std::vector<QuestEvent> out = std::move(events_);
    events_.clear();
    return out;
  }

  // Save support.
  struct QuestState {
    QuestPhase phase = QuestPhase::NotAccepted;
    std::vector<std::int64_t> progress;
  };
  std::map<std::string, QuestState> states() const {
    std::map<std::string, QuestState> out;
    for (const auto& [id, rt] : quests_)
      out[id] = {rt.phase, rt.progress};
    return out;
  }
  GameplayError restore_states(
      const std::map<std::string, QuestState>& states) {
    for (const auto& [id, st] : states) {
      auto it = quests_.find(id);
      if (it == quests_.end()) return GameplayError::UnknownQuest;
      if (st.progress.size() != it->second.def.objectives.size())
        return GameplayError::BadSaveData;
    }
    for (const auto& [id, st] : states) {
      quests_[id].phase = st.phase;
      quests_[id].progress = st.progress;
    }
    return GameplayError::None;
  }

 private:
  struct QuestRuntime {
    QuestDef2 def;
    QuestPhase phase = QuestPhase::NotAccepted;
    std::vector<std::int64_t> progress;
  };
  void refresh(QuestRuntime& rt) {
    if (rt.phase != QuestPhase::Active &&
        rt.phase != QuestPhase::ReadyToTurnIn)
      return;
    bool all = true;
    for (std::size_t i = 0; i < rt.def.objectives.size(); ++i)
      if (rt.progress[i] < rt.def.objectives[i].target) all = false;
    const QuestPhase next =
        all ? QuestPhase::ReadyToTurnIn : QuestPhase::Active;
    if (next == QuestPhase::ReadyToTurnIn &&
        rt.phase != QuestPhase::ReadyToTurnIn)
      events_.push_back({"ready", rt.def.id});
    rt.phase = next;
  }
  std::map<std::string, QuestRuntime> quests_;
  std::vector<QuestEvent> events_;
};

// ---- Dialogue -------------------------------------------------------------

struct DialogueCondition {
  std::string blackboard_key;  // empty = always true
  enum class Op { Has, Equals, GreaterThan } op = Op::Has;
  ai::BbValue expected = true;
};

struct DialogueEffect {
  std::string blackboard_key;
  ai::BbValue value = true;
};

struct DialogueChoice {
  std::string text_key;
  std::string target_node;
  DialogueCondition condition;
  std::vector<DialogueEffect> effects;
};

struct DialogueNode {
  std::string id;
  std::string speaker_key;
  std::string line_key;
  std::vector<DialogueChoice> choices;
  std::string next_node;  // used when choices empty
  bool terminal = false;  // explicit conversation end
};

struct DialogueValidation {
  std::vector<std::string> errors;    // unknown targets, dup ids
  std::vector<std::string> warnings;  // dead ends, unreachable
  std::vector<std::string> missing_l10n_keys;
  bool ok() const { return errors.empty(); }
};

class DialogueGraph {
 public:
  GameplayError add_node(DialogueNode node) {
    if (node.id.empty() || node.line_key.empty())
      return GameplayError::InvalidDef;
    if (nodes_.count(node.id)) return GameplayError::DuplicateId;
    nodes_.emplace(node.id, std::move(node));
    return GameplayError::None;
  }
  const DialogueNode* find(const std::string& id) const {
    auto it = nodes_.find(id);
    return it == nodes_.end() ? nullptr : &it->second;
  }
  std::size_t size() const { return nodes_.size(); }

  // Cycles are legal (hub conversations). Dead end = node
  // with no choices, no next, and not marked terminal.
  // known_l10n_keys empty = skip localization key check.
  DialogueValidation validate(
      const std::string& start_node,
      const std::set<std::string>& known_l10n_keys = {}) const {
    DialogueValidation v;
    if (!nodes_.count(start_node)) {
      v.errors.push_back("unknown_start:" + start_node);
      return v;
    }
    std::set<std::string> reachable;
    std::vector<std::string> stack{start_node};
    while (!stack.empty()) {
      const std::string id = stack.back();
      stack.pop_back();
      if (!reachable.insert(id).second) continue;
      const DialogueNode& n = nodes_.at(id);
      auto visit = [&](const std::string& target) {
        if (target.empty()) return;
        if (!nodes_.count(target)) {
          v.errors.push_back("unknown_target:" + id + "->" + target);
        } else {
          stack.push_back(target);
        }
      };
      for (const DialogueChoice& c : n.choices) visit(c.target_node);
      visit(n.next_node);
    }
    for (const auto& [id, n] : nodes_) {
      if (!reachable.count(id))
        v.warnings.push_back("unreachable:" + id);
      if (n.choices.empty() && n.next_node.empty() && !n.terminal)
        v.warnings.push_back("dead_end:" + id);
      if (!known_l10n_keys.empty()) {
        auto check_key = [&](const std::string& key) {
          if (!key.empty() && !known_l10n_keys.count(key))
            v.missing_l10n_keys.push_back(key);
        };
        check_key(n.speaker_key);
        check_key(n.line_key);
        for (const DialogueChoice& c : n.choices)
          check_key(c.text_key);
      }
    }
    std::sort(v.missing_l10n_keys.begin(),
              v.missing_l10n_keys.end());
    v.missing_l10n_keys.erase(
        std::unique(v.missing_l10n_keys.begin(),
                    v.missing_l10n_keys.end()),
        v.missing_l10n_keys.end());
    return v;
  }

 private:
  std::map<std::string, DialogueNode> nodes_;
};

inline bool condition_met(const DialogueCondition& c,
                          const ai::Blackboard& bb) {
  if (c.blackboard_key.empty()) return true;
  const ai::BbValue* v = bb.get(c.blackboard_key);
  if (!v) return false;
  switch (c.op) {
    case DialogueCondition::Op::Has:
      return true;
    case DialogueCondition::Op::Equals:
      return ai::bb_equal(*v, c.expected);
    case DialogueCondition::Op::GreaterThan: {
      auto num = [](const ai::BbValue& x) -> std::optional<double> {
        if (const auto* i = std::get_if<std::int64_t>(&x))
          return static_cast<double>(*i);
        if (const auto* d = std::get_if<double>(&x)) return *d;
        return std::nullopt;
      };
      const auto a = num(*v);
      const auto b = num(c.expected);
      return a && b && *a > *b;
    }
  }
  return false;
}

class DialogueSession {
 public:
  DialogueSession(const DialogueGraph& graph, std::string start_node)
      : graph_(&graph), current_(std::move(start_node)) {}

  bool valid() const { return graph_->find(current_) != nullptr; }
  bool ended() const {
    const DialogueNode* n = graph_->find(current_);
    return !n || (n->terminal && n->choices.empty() &&
                  n->next_node.empty());
  }
  const DialogueNode* current() const { return graph_->find(current_); }
  const std::string& current_id() const { return current_; }

  // Indices into current()->choices whose condition holds.
  std::vector<std::size_t> available_choices(
      const ai::Blackboard& bb) const {
    std::vector<std::size_t> out;
    const DialogueNode* n = current();
    if (!n) return out;
    for (std::size_t i = 0; i < n->choices.size(); ++i)
      if (condition_met(n->choices[i].condition, bb))
        out.push_back(i);
    return out;
  }

  // Choose by index into choices (must be available);
  // applies effects to the blackboard, then moves.
  GameplayError choose(std::size_t choice_index,
                       ai::Blackboard& bb) {
    const DialogueNode* n = current();
    if (!n) return GameplayError::UnknownNode;
    if (choice_index >= n->choices.size())
      return GameplayError::BadChoice;
    const DialogueChoice& c = n->choices[choice_index];
    if (!condition_met(c.condition, bb))
      return GameplayError::BadChoice;
    if (!graph_->find(c.target_node))
      return GameplayError::UnknownNode;
    for (const DialogueEffect& e : c.effects)
      bb.set(e.blackboard_key, e.value);
    current_ = c.target_node;
    return GameplayError::None;
  }

  // Follow next_node when the node has no choices.
  GameplayError advance() {
    const DialogueNode* n = current();
    if (!n) return GameplayError::UnknownNode;
    if (!n->choices.empty() || n->next_node.empty())
      return GameplayError::BadChoice;
    if (!graph_->find(n->next_node))
      return GameplayError::UnknownNode;
    current_ = n->next_node;
    return GameplayError::None;
  }

 private:
  const DialogueGraph* graph_;
  std::string current_;
};

// ---- Save round-trip ------------------------------------------------------
// Document layout (world::SaveValue, envelope via
// world::pack_save/unpack_save):
//   { version:1, inventory:{selected, slots:[null|stack]},
//     quests:{id:{phase, progress:[..]}},
//     known_recipes:[id..] }
// Load is transactional: everything parses into temporaries
// and commits only when the whole document is valid.
// NOTE: gameplay_to_save deliberately uses copy semantics
// for SaveValue containers. With GCC 13.3 at -O1, moving
// recursive-variant SaveValue containers here produced a
// runtime "string construction from null" failure while
// -O0 and ASan/UBSan builds passed clean (2026-12-25);
// copies are small (one document) and avoid the path.

inline world::SaveValue gameplay_to_save(const Inventory& inv,
                                         const QuestBook& quests,
                                         const RecipeBook& recipes) {
  using world::SaveArray;
  using world::SaveObject;
  using world::SaveValue;
  SaveArray slots;
  for (const auto& s : inv.slots()) {
    if (!s) {
      slots.emplace_back(SaveValue{});  // null slot
      continue;
    }
    SaveObject o;
    o["item"] = SaveValue(s->item_id);
    o["count"] = SaveValue(s->count);
    o["durability"] = SaveValue(s->durability);
    o["freshness"] = SaveValue(s->freshness);
    o["quality"] = SaveValue(s->quality);
    o["created"] = SaveValue(s->created_game_hours);
    slots.push_back(SaveValue(o));
  }
  SaveObject inv_obj;
  inv_obj["selected"] =
      SaveValue(static_cast<std::int64_t>(inv.selected_hotbar()));
  inv_obj["slots"] = SaveValue(slots);

  SaveObject quest_obj;
  for (const auto& [id, st] : quests.states()) {
    SaveArray prog;
    for (std::int64_t p : st.progress) prog.emplace_back(p);
    SaveObject o;
    o["phase"] = SaveValue(static_cast<std::int64_t>(st.phase));
    o["progress"] = SaveValue(prog);
    quest_obj[id] = SaveValue(o);
  }
  SaveArray known;
  for (const std::string& id : recipes.known_recipes())
    known.emplace_back(id);

  SaveObject root;
  root["version"] = SaveValue(std::int64_t{1});
  root["inventory"] = SaveValue(inv_obj);
  root["quests"] = SaveValue(quest_obj);
  root["known_recipes"] = SaveValue(known);
  return SaveValue(root);
}

namespace detail {
inline const std::string* as_string(const world::SaveValue* v) {
  return v ? std::get_if<std::string>(&v->v) : nullptr;
}
inline std::optional<std::int64_t> as_int(
    const world::SaveValue* v) {
  if (!v) return std::nullopt;
  if (const auto* i = std::get_if<std::int64_t>(&v->v)) return *i;
  return std::nullopt;
}
inline std::optional<double> as_double(const world::SaveValue* v) {
  if (!v) return std::nullopt;
  if (const auto* d = std::get_if<double>(&v->v)) return *d;
  if (const auto* i = std::get_if<std::int64_t>(&v->v))
    return static_cast<double>(*i);
  return std::nullopt;
}
}  // namespace detail

inline GameplayError gameplay_from_save(
    const world::SaveValue& doc, Inventory& inv, QuestBook& quests,
    RecipeBook& recipes) {
  using world::SaveArray;
  using world::SaveObject;
  using world::SaveValue;
  const SaveObject* root = doc.as_object();
  if (!root) return GameplayError::BadSaveData;
  const auto version = detail::as_int(doc.find("version"));
  if (!version || *version != 1) return GameplayError::BadSaveData;

  const SaveValue* inv_v = doc.find("inventory");
  const SaveObject* inv_obj = inv_v ? inv_v->as_object() : nullptr;
  if (!inv_obj) return GameplayError::BadSaveData;
  const SaveValue* slots_v = inv_v->find("slots");
  const SaveArray* slots_arr =
      slots_v ? std::get_if<SaveArray>(&slots_v->v) : nullptr;
  if (!slots_arr) return GameplayError::BadSaveData;
  std::vector<std::optional<ItemStack>> slots;
  for (const SaveValue& sv : *slots_arr) {
    if (std::holds_alternative<std::nullptr_t>(sv.v)) {
      slots.emplace_back(std::nullopt);
      continue;
    }
    if (!sv.as_object()) return GameplayError::BadSaveData;
    const std::string* item = detail::as_string(sv.find("item"));
    const auto count = detail::as_int(sv.find("count"));
    const auto durability = detail::as_double(sv.find("durability"));
    const auto freshness = detail::as_double(sv.find("freshness"));
    const auto quality = detail::as_double(sv.find("quality"));
    const auto created = detail::as_double(sv.find("created"));
    if (!item || !count || !durability || !freshness || !quality ||
        !created)
      return GameplayError::BadSaveData;
    if (*freshness < 0.0 || *freshness > 1.0 || *quality < 0.0 ||
        *quality > 1.0)
      return GameplayError::BadSaveData;
    ItemStack s;
    s.item_id = *item;
    s.count = *count;
    s.durability = *durability;
    s.freshness = *freshness;
    s.quality = *quality;
    s.created_game_hours = *created;
    slots.emplace_back(std::move(s));
  }
  const auto selected = detail::as_int(inv_v->find("selected"));
  if (!selected || *selected < 0) return GameplayError::BadSaveData;

  const SaveValue* quests_v = doc.find("quests");
  const SaveObject* quests_obj =
      quests_v ? quests_v->as_object() : nullptr;
  if (!quests_obj) return GameplayError::BadSaveData;
  std::map<std::string, QuestBook::QuestState> quest_states;
  for (const auto& [id, qv] : *quests_obj) {
    if (!qv.as_object()) return GameplayError::BadSaveData;
    const auto phase = detail::as_int(qv.find("phase"));
    const SaveValue* prog_v = qv.find("progress");
    const SaveArray* prog =
        prog_v ? std::get_if<SaveArray>(&prog_v->v) : nullptr;
    if (!phase || !prog || *phase < 0 || *phase > 4)
      return GameplayError::BadSaveData;
    QuestBook::QuestState st;
    st.phase = static_cast<QuestPhase>(*phase);
    for (const SaveValue& pv : *prog) {
      const auto p = detail::as_int(&pv);
      if (!p || *p < 0) return GameplayError::BadSaveData;
      st.progress.push_back(*p);
    }
    quest_states[id] = std::move(st);
  }

  const SaveValue* known_v = doc.find("known_recipes");
  const SaveArray* known_arr =
      known_v ? std::get_if<SaveArray>(&known_v->v) : nullptr;
  if (!known_arr) return GameplayError::BadSaveData;
  std::set<std::string> known;
  for (const SaveValue& kv : *known_arr) {
    const std::string* s = detail::as_string(&kv);
    if (!s) return GameplayError::BadSaveData;
    known.insert(*s);
  }

  // Validate against live objects before committing any.
  Inventory inv_copy = inv;
  if (GameplayError e = inv_copy.restore_slots(
          slots, static_cast<std::size_t>(*selected));
      e != GameplayError::None)
    return e;
  QuestBook quests_copy = quests;
  if (GameplayError e = quests_copy.restore_states(quest_states);
      e != GameplayError::None)
    return e;
  inv = inv_copy;
  quests = quests_copy;
  recipes.restore_known(std::move(known));
  return GameplayError::None;
}

}  // namespace wf::gameplay
