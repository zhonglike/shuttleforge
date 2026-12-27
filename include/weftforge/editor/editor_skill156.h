#pragma once

// Shuttleforge editor, 156th cut B group
// (2026-12-27): skill / ability definition upgrade,
// mounted as a section of the existing Quest /
// Dialogue panel (panels79 draw_quest over quest64,
// below the quest153, dialogue154 and inventory155
// sections), not a new panel: no skill / ability
// panel exists in the registry, and Quest /
// Dialogue is the progression panel that already
// authors unlock-style references (quest rewards,
// prerequisites), so the skill table lives beside
// its progression consumers. Registry stays 68,
// the editor i18n table stays 114 entries and the
// CJK atlas merge stays 359 (English section copy,
// ripple zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds (no prior skill data layer):
//   - skill definitions: id / name / category
//     (offense, defense, support, utility, passive)
//     / description / level cap (max level) /
//     cooldown and cast time in milliseconds /
//     cost resource (none, mana, stamina, health,
//     focus) with a base amount and a per-level
//     amount / required character level /
//     prerequisite skill id with a required
//     prerequisite level;
//   - loadouts (authored builds): id / name /
//     authored character level / authored entry
//     slot capacity / authored point budget,
//     holding entries of (skill id, authored
//     level). Point spend, cost at the authored
//     levels, longest cooldown and entry counts
//     are pure functions of the authored rows,
//     withheld by name when a diagnostic makes
//     them untrustworthy, never guessed;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155
//     paradigm), 24 kinds: duplicate skill /
//     loadout id, empty skill name / description /
//     loadout name, invalid level cap / cooldown /
//     cast time / cost / required level / loadout
//     limits, cost-resource mismatch, unknown /
//     self / cyclic prerequisite, invalid
//     prerequisite level, unknown / duplicate
//     loadout entry, entry level outside the
//     authored cap, prerequisite unmet in the
//     loadout, required character level unmet,
//     point budget exceeded, loadout slot capacity
//     exceeded and authored capacity exceeded.
//     Each is named and can be healed one at a
//     time, strictly reducing the count, until
//     summary ok; placeholder heals are disclosed.
//     A zero cooldown (no cooldown), a zero cast
//     time (instant) and a zero cost on a named
//     resource (free to cast) are authored and
//     legitimate, never diagnosed;
//   - every edit transactional: the candidate is
//     validated whole and refused by name if it
//     would create a diagnostic that was not there
//     before; a refusal leaves the state
//     byte-identical (serialize156). Pre-existing
//     diagnostics never block unrelated edits or
//     heals; renaming a skill id rewrites
//     prerequisite and loadout-entry references in
//     the same transaction;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings /
//     count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: runtime casting NOT_DONE
// (nothing here casts a skill, starts a cooldown,
// spends a resource or touches a game world),
// persistence NOT_DONE (serialize156 is canonical
// in-memory text, not a saved format), real
// window / real click / GPU NOT_VERIFIED. A3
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

namespace wf::editor::skill156 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInQuestPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeCastingDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredSkillOnly = true;
inline constexpr std::size_t kAppPanelCount156 = 68;
inline constexpr std::size_t kI18nEntryCount156 = 114;
inline constexpr std::size_t kCjkMergeCount156 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxSkills156 = 256;
inline constexpr std::size_t kMaxLoadouts156 = 128;
inline constexpr std::size_t kMaxEntriesPerLoadout156 = 512;
inline constexpr std::size_t kMaxIdLength156 = 64;
inline constexpr std::size_t kMaxNameLength156 = 128;
inline constexpr std::size_t kMaxDescriptionLength156 = 512;
inline constexpr std::uint32_t kMaxLevelCap156 = 1000;
inline constexpr std::uint32_t kMaxEntryLevel156 = 100000;
inline constexpr std::uint32_t kMaxRequiredLevel156 = 100000;
inline constexpr std::int64_t kMaxTimeMs156 = 86400000LL;
inline constexpr std::int64_t kMaxCostAmount156 =
    1000000000LL;
inline constexpr std::int64_t kMaxPointBudget156 =
    1000000000LL;

enum class Category156 {
  Offense,
  Defense,
  Support,
  Utility,
  Passive,
};

inline const char* category_name156(Category156 category) {
  switch (category) {
    case Category156::Offense: return "offense";
    case Category156::Defense: return "defense";
    case Category156::Support: return "support";
    case Category156::Utility: return "utility";
    case Category156::Passive: return "passive";
  }
  return "utility";
}

enum class CostResource156 {
  None,
  Mana,
  Stamina,
  Health,
  Focus,
};

inline const char* cost_resource_name156(
    CostResource156 resource) {
  switch (resource) {
    case CostResource156::None: return "none";
    case CostResource156::Mana: return "mana";
    case CostResource156::Stamina: return "stamina";
    case CostResource156::Health: return "health";
    case CostResource156::Focus: return "focus";
  }
  return "none";
}

enum class DiagnosticKind156 {
  DuplicateSkillId,
  DuplicateLoadoutId,
  EmptySkillName,
  EmptyDescription,
  EmptyLoadoutName,
  InvalidMaxLevel,
  InvalidCooldown,
  InvalidCastTime,
  InvalidCost,
  CostResourceMismatch,
  InvalidRequiredLevel,
  UnknownPrerequisite,
  SelfPrerequisite,
  PrerequisiteLevelInvalid,
  PrerequisiteCycle,
  InvalidLoadoutLimits,
  UnknownLoadoutSkill,
  DuplicateLoadoutSkill,
  EntryLevelInvalid,
  PrerequisiteUnmet,
  RequiredLevelUnmet,
  PointBudgetExceeded,
  LoadoutCapacityExceeded,
  CapacityExceeded,
};

inline const char* diagnostic_kind_name156(
    DiagnosticKind156 kind) {
  switch (kind) {
    case DiagnosticKind156::DuplicateSkillId:
      return "DuplicateSkillId";
    case DiagnosticKind156::DuplicateLoadoutId:
      return "DuplicateLoadoutId";
    case DiagnosticKind156::EmptySkillName:
      return "EmptySkillName";
    case DiagnosticKind156::EmptyDescription:
      return "EmptyDescription";
    case DiagnosticKind156::EmptyLoadoutName:
      return "EmptyLoadoutName";
    case DiagnosticKind156::InvalidMaxLevel:
      return "InvalidMaxLevel";
    case DiagnosticKind156::InvalidCooldown:
      return "InvalidCooldown";
    case DiagnosticKind156::InvalidCastTime:
      return "InvalidCastTime";
    case DiagnosticKind156::InvalidCost:
      return "InvalidCost";
    case DiagnosticKind156::CostResourceMismatch:
      return "CostResourceMismatch";
    case DiagnosticKind156::InvalidRequiredLevel:
      return "InvalidRequiredLevel";
    case DiagnosticKind156::UnknownPrerequisite:
      return "UnknownPrerequisite";
    case DiagnosticKind156::SelfPrerequisite:
      return "SelfPrerequisite";
    case DiagnosticKind156::PrerequisiteLevelInvalid:
      return "PrerequisiteLevelInvalid";
    case DiagnosticKind156::PrerequisiteCycle:
      return "PrerequisiteCycle";
    case DiagnosticKind156::InvalidLoadoutLimits:
      return "InvalidLoadoutLimits";
    case DiagnosticKind156::UnknownLoadoutSkill:
      return "UnknownLoadoutSkill";
    case DiagnosticKind156::DuplicateLoadoutSkill:
      return "DuplicateLoadoutSkill";
    case DiagnosticKind156::EntryLevelInvalid:
      return "EntryLevelInvalid";
    case DiagnosticKind156::PrerequisiteUnmet:
      return "PrerequisiteUnmet";
    case DiagnosticKind156::RequiredLevelUnmet:
      return "RequiredLevelUnmet";
    case DiagnosticKind156::PointBudgetExceeded:
      return "PointBudgetExceeded";
    case DiagnosticKind156::LoadoutCapacityExceeded:
      return "LoadoutCapacityExceeded";
    case DiagnosticKind156::CapacityExceeded:
      return "CapacityExceeded";
  }
  return "UnknownDiagnostic";
}

namespace detail {
inline std::string err156(const char* name,
                          const std::string& ctx) {
  return std::string("Skill156") + name + ":" + ctx;
}
// Skill / loadout / reference id:
// [a-z][a-z0-9_]* within the length cap.
inline bool valid_id156(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength156)
    return false;
  if (id.front() < 'a' || id.front() > 'z') return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
  }
  return true;
}
inline bool blank156(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free156(const std::string& text) {
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (byte < 0x20 || byte == 0x7f) return false;
  }
  return true;
}
}  // namespace detail

// ---- Model -----------------------------------------
struct SkillDef156 {
  std::string id;
  std::string name;
  Category156 category = Category156::Utility;
  std::string description;
  // Authored level cap. Zero is an InvalidMaxLevel
  // diagnostic, never silently treated as one.
  std::uint32_t max_level = 1;
  // Milliseconds. Zero (no cooldown / instant cast)
  // is authored and legitimate; negative is
  // InvalidCooldown / InvalidCastTime.
  std::int64_t cooldown_ms = 0;
  std::int64_t cast_time_ms = 0;
  // Cost at level one plus cost_per_level for each
  // further authored level. A positive amount on
  // resource none is CostResourceMismatch; zero on
  // a named resource is free to cast, legitimate.
  CostResource156 cost_resource = CostResource156::None;
  std::int64_t cost_amount = 0;
  std::int64_t cost_per_level = 0;
  // Required character level; zero is
  // InvalidRequiredLevel.
  std::uint32_t required_level = 1;
  // Empty prerequisite_id means no prerequisite
  // (prerequisite_level must then be zero).
  std::string prerequisite_id;
  std::uint32_t prerequisite_level = 0;
  bool operator==(const SkillDef156& o) const {
    return id == o.id && name == o.name &&
           category == o.category &&
           description == o.description &&
           max_level == o.max_level &&
           cooldown_ms == o.cooldown_ms &&
           cast_time_ms == o.cast_time_ms &&
           cost_resource == o.cost_resource &&
           cost_amount == o.cost_amount &&
           cost_per_level == o.cost_per_level &&
           required_level == o.required_level &&
           prerequisite_id == o.prerequisite_id &&
           prerequisite_level == o.prerequisite_level;
  }
};

struct Entry156 {
  std::string skill_id;
  // Zero, or above the skill level cap, is an
  // EntryLevelInvalid diagnostic; an unknown skill
  // id is UnknownLoadoutSkill.
  std::uint32_t level = 0;
  bool operator==(const Entry156& o) const {
    return skill_id == o.skill_id && level == o.level;
  }
};

struct Loadout156 {
  std::string id;
  std::string name;
  // Authored character level, entry slot capacity
  // and point budget (one point per entry level).
  // Zero / non-positive is InvalidLoadoutLimits.
  std::uint32_t character_level = 1;
  std::size_t slot_capacity = 8;
  std::int64_t point_budget = 20;
  std::vector<Entry156> entries;
  bool operator==(const Loadout156& o) const {
    return id == o.id && name == o.name &&
           character_level == o.character_level &&
           slot_capacity == o.slot_capacity &&
           point_budget == o.point_budget &&
           entries == o.entries;
  }
};

struct State156 {
  std::size_t capacity = 64;  // authored skill rows
  std::size_t max_loadouts = 16;
  std::size_t max_entries_per_loadout = 64;
  std::vector<SkillDef156> skills;
  std::vector<Loadout156> loadouts;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateSkillId / DuplicateLoadoutId
  // diagnostic, never silently used.
  const SkillDef156* find_skill(const std::string& id) const {
    for (const SkillDef156& skill : skills)
      if (skill.id == id) return &skill;
    return nullptr;
  }
  const Loadout156* find_loadout(
      const std::string& id) const {
    for (const Loadout156& loadout : loadouts)
      if (loadout.id == id) return &loadout;
    return nullptr;
  }
  bool operator==(const State156& o) const {
    return capacity == o.capacity &&
           max_loadouts == o.max_loadouts &&
           max_entries_per_loadout ==
               o.max_entries_per_loadout &&
           skills == o.skills && loadouts == o.loadouts &&
           authored_only == o.authored_only;
  }
};

inline State156 make_default_state156() { return State156(); }

inline SkillDef156 make_skill156(
    const std::string& id, const std::string& name,
    Category156 category, const std::string& description,
    std::uint32_t max_level, std::int64_t cooldown_ms,
    std::int64_t cast_time_ms, CostResource156 cost_resource,
    std::int64_t cost_amount, std::int64_t cost_per_level,
    std::uint32_t required_level,
    const std::string& prerequisite_id,
    std::uint32_t prerequisite_level) {
  SkillDef156 skill;
  skill.id = id;
  skill.name = name;
  skill.category = category;
  skill.description = description;
  skill.max_level = max_level;
  skill.cooldown_ms = cooldown_ms;
  skill.cast_time_ms = cast_time_ms;
  skill.cost_resource = cost_resource;
  skill.cost_amount = cost_amount;
  skill.cost_per_level = cost_per_level;
  skill.required_level = required_level;
  skill.prerequisite_id = prerequisite_id;
  skill.prerequisite_level = prerequisite_level;
  return skill;
}

inline Entry156 make_entry156(const std::string& skill_id,
                              std::uint32_t level) {
  Entry156 entry;
  entry.skill_id = skill_id;
  entry.level = level;
  return entry;
}

inline Loadout156 make_loadout156(
    const std::string& id, const std::string& name,
    std::uint32_t character_level, std::size_t slot_capacity,
    std::int64_t point_budget) {
  Loadout156 loadout;
  loadout.id = id;
  loadout.name = name;
  loadout.character_level = character_level;
  loadout.slot_capacity = slot_capacity;
  loadout.point_budget = point_budget;
  return loadout;
}

// Cost of one skill at one authored level: base
// plus per-level for each level past the first.
// Pure function of the authored row; a level of
// zero costs the base amount (the entry itself is
// diagnosed, the arithmetic is not guessed).
inline std::int64_t cost_at_level156(
    const SkillDef156& skill, std::uint32_t level) {
  const std::int64_t extra =
      level > 1 ? static_cast<std::int64_t>(level - 1) : 0;
  return skill.cost_amount + skill.cost_per_level * extra;
}

// Structural validation only. Duplicate ids,
// unknown prerequisites, unmet prerequisites,
// over-cap entry levels and friends are
// diagnostics (below), not structural invalidity,
// so a diagnostic state still validates and
// round-trips.
inline std::string validate_state156(const State156& state) {
  if (!state.authored_only)
    return detail::err156("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxSkills156)
    return detail::err156(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_loadouts < 1 ||
      state.max_loadouts > kMaxLoadouts156)
    return detail::err156(
        "MaxLoadoutsInvalid",
        "max_loadouts=" +
            std::to_string(state.max_loadouts));
  if (state.max_entries_per_loadout < 1 ||
      state.max_entries_per_loadout >
          kMaxEntriesPerLoadout156)
    return detail::err156(
        "MaxEntriesInvalid",
        "max_entries_per_loadout=" +
            std::to_string(state.max_entries_per_loadout));
  if (state.skills.size() > kMaxSkills156)
    return detail::err156(
        "SkillCountOverCap",
        "count=" + std::to_string(state.skills.size()));
  if (state.loadouts.size() > kMaxLoadouts156)
    return detail::err156(
        "LoadoutCountOverCap",
        "count=" + std::to_string(state.loadouts.size()));
  for (const SkillDef156& skill : state.skills) {
    if (!detail::valid_id156(skill.id))
      return detail::err156("SkillIdInvalid",
                            "id=" + skill.id);
    if (skill.name.size() > kMaxNameLength156 ||
        !detail::control_free156(skill.name))
      return detail::err156("SkillNameInvalid",
                            "id=" + skill.id);
    if (skill.description.size() >
            kMaxDescriptionLength156 ||
        !detail::control_free156(skill.description))
      return detail::err156("SkillDescriptionInvalid",
                            "id=" + skill.id);
    if (skill.max_level > kMaxLevelCap156)
      return detail::err156("MaxLevelInvalid",
                            "id=" + skill.id);
    if (skill.cooldown_ms < -kMaxTimeMs156 ||
        skill.cooldown_ms > kMaxTimeMs156)
      return detail::err156("CooldownInvalid",
                            "id=" + skill.id);
    if (skill.cast_time_ms < -kMaxTimeMs156 ||
        skill.cast_time_ms > kMaxTimeMs156)
      return detail::err156("CastTimeInvalid",
                            "id=" + skill.id);
    if (skill.cost_amount < -kMaxCostAmount156 ||
        skill.cost_amount > kMaxCostAmount156 ||
        skill.cost_per_level < -kMaxCostAmount156 ||
        skill.cost_per_level > kMaxCostAmount156)
      return detail::err156("CostInvalid",
                            "id=" + skill.id);
    if (skill.required_level > kMaxRequiredLevel156)
      return detail::err156("RequiredLevelInvalid",
                            "id=" + skill.id);
    if (!skill.prerequisite_id.empty() &&
        !detail::valid_id156(skill.prerequisite_id))
      return detail::err156(
          "PrerequisiteIdInvalid",
          "id=" + skill.id +
              ":prerequisite=" + skill.prerequisite_id);
    if (skill.prerequisite_level > kMaxEntryLevel156)
      return detail::err156("PrerequisiteLevelInvalid",
                            "id=" + skill.id);
  }
  for (const Loadout156& loadout : state.loadouts) {
    if (!detail::valid_id156(loadout.id))
      return detail::err156("LoadoutIdInvalid",
                            "id=" + loadout.id);
    if (loadout.name.size() > kMaxNameLength156 ||
        !detail::control_free156(loadout.name))
      return detail::err156("LoadoutNameInvalid",
                            "id=" + loadout.id);
    if (loadout.character_level > kMaxRequiredLevel156)
      return detail::err156("CharacterLevelInvalid",
                            "id=" + loadout.id);
    if (loadout.slot_capacity > kMaxEntriesPerLoadout156)
      return detail::err156("SlotCapacityInvalid",
                            "id=" + loadout.id);
    if (loadout.point_budget < -kMaxPointBudget156 ||
        loadout.point_budget > kMaxPointBudget156)
      return detail::err156("PointBudgetInvalid",
                            "id=" + loadout.id);
    if (loadout.entries.size() > kMaxEntriesPerLoadout156)
      return detail::err156(
          "EntryCountOverCap",
          "id=" + loadout.id + ":count=" +
              std::to_string(loadout.entries.size()));
    for (const Entry156& entry : loadout.entries) {
      if (!detail::valid_id156(entry.skill_id))
        return detail::err156(
            "EntrySkillIdInvalid",
            "id=" + loadout.id + ":skill=" + entry.skill_id);
      if (entry.level > kMaxEntryLevel156)
        return detail::err156(
            "EntryLevelInvalid",
            "id=" + loadout.id + ":skill=" + entry.skill_id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic156 {
  DiagnosticKind156 kind = DiagnosticKind156::EntryLevelInvalid;
  std::string subject;    // skill/loadout id, or table
  std::string reference;  // defect field / id named
  std::size_t index = 0;      // skill / loadout row
  std::size_t sub_index = 0;  // entry row
  std::string detail;         // full named line
};

namespace detail {
inline Diagnostic156 make_diagnostic156(
    DiagnosticKind156 kind, const std::string& subject,
    const std::string& reference, std::size_t index,
    std::size_t sub_index, const std::string& extra) {
  Diagnostic156 diagnostic;
  diagnostic.kind = kind;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err156(diagnostic_kind_name156(kind),
             "subject=" + subject + ":field=" + reference +
                 ":" + extra);
  return diagnostic;
}

// Authored level of one skill inside one loadout
// (first entry wins); zero when absent.
inline std::uint32_t entry_level156(
    const Loadout156& loadout, const std::string& skill_id) {
  for (const Entry156& entry : loadout.entries)
    if (entry.skill_id == skill_id) return entry.level;
  return 0;
}
// Points spent: one point per authored entry
// level, known and unknown entries alike (the
// spend is authored; an unknown skill is
// diagnosed and withholds the totals by name).
inline std::uint64_t points_spent156(
    const Loadout156& loadout) {
  std::uint64_t total = 0;
  for (const Entry156& entry : loadout.entries)
    total += entry.level;
  return total;
}
// Known cost total at the authored entry levels:
// entries whose skill is defined with a
// non-negative cost. Unknown or invalid-cost
// entries contribute nothing and are diagnosed /
// withheld by name, never guessed. Costs of
// different resources are summed as authored
// numbers only; nothing is spent.
inline std::int64_t known_cost156(
    const State156& state, const Loadout156& loadout) {
  std::int64_t total = 0;
  for (const Entry156& entry : loadout.entries) {
    const SkillDef156* skill = state.find_skill(entry.skill_id);
    if (skill == nullptr || skill->cost_amount < 0 ||
        skill->cost_per_level < 0)
      continue;
    total += cost_at_level156(*skill, entry.level);
  }
  return total;
}
inline std::int64_t longest_cooldown156(
    const State156& state, const Loadout156& loadout) {
  std::int64_t longest = 0;
  for (const Entry156& entry : loadout.entries) {
    const SkillDef156* skill = state.find_skill(entry.skill_id);
    if (skill == nullptr || skill->cooldown_ms < 0) continue;
    longest = std::max(longest, skill->cooldown_ms);
  }
  return longest;
}
}  // namespace detail

inline std::vector<Diagnostic156> diagnostics156(
    const State156& state) {
  std::vector<Diagnostic156> out;
  if (state.skills.size() > state.capacity) {
    out.push_back(detail::make_diagnostic156(
        DiagnosticKind156::CapacityExceeded, "table",
        "capacity", state.skills.size(), 0,
        "skills=" + std::to_string(state.skills.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  if (state.loadouts.size() > state.max_loadouts) {
    out.push_back(detail::make_diagnostic156(
        DiagnosticKind156::CapacityExceeded, "loadouts",
        "max_loadouts", state.loadouts.size(), 0,
        "loadouts=" +
            std::to_string(state.loadouts.size()) +
            ":max_loadouts=" +
            std::to_string(state.max_loadouts)));
  }
  std::set<std::string> seen_skills;
  for (std::size_t i = 0; i < state.skills.size(); ++i) {
    const SkillDef156& skill = state.skills[i];
    if (!seen_skills.insert(skill.id).second) {
      out.push_back(detail::make_diagnostic156(
          DiagnosticKind156::DuplicateSkillId, skill.id,
          "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank156(skill.name)) {
      out.push_back(detail::make_diagnostic156(
          DiagnosticKind156::EmptySkillName, skill.id,
          "name", i, 0, "name=empty"));
    }
    if (detail::blank156(skill.description)) {
      out.push_back(detail::make_diagnostic156(
          DiagnosticKind156::EmptyDescription, skill.id,
          "description", i, 0, "description=empty"));
    }
    if (skill.max_level == 0) {
      out.push_back(detail::make_diagnostic156(
          DiagnosticKind156::InvalidMaxLevel, skill.id,
          "max_level", i, 0, "max_level=0"));
    }
    if (skill.cooldown_ms < 0) {
      out.push_back(detail::make_diagnostic156(
          DiagnosticKind156::InvalidCooldown, skill.id,
          "cooldown_ms", i, 0,
          "cooldown_ms=" +
              std::to_string(skill.cooldown_ms)));
    }
    if (skill.cast_time_ms < 0) {
      out.push_back(detail::make_diagnostic156(
          DiagnosticKind156::InvalidCastTime, skill.id,
          "cast_time_ms", i, 0,
          "cast_time_ms=" +
              std::to_string(skill.cast_time_ms)));
    }
    if (skill.cost_amount < 0 || skill.cost_per_level < 0) {
      out.push_back(detail::make_diagnostic156(
          DiagnosticKind156::InvalidCost, skill.id, "cost",
          i, 0,
          "cost_amount=" +
              std::to_string(skill.cost_amount) +
              ":cost_per_level=" +
              std::to_string(skill.cost_per_level)));
    } else if (skill.cost_resource ==
                   CostResource156::None &&
               (skill.cost_amount > 0 ||
                skill.cost_per_level > 0)) {
      out.push_back(detail::make_diagnostic156(
          DiagnosticKind156::CostResourceMismatch, skill.id,
          "cost_resource", i, 0,
          "cost_resource=none:cost_amount=" +
              std::to_string(skill.cost_amount) +
              ":cost_per_level=" +
              std::to_string(skill.cost_per_level)));
    }
    if (skill.required_level == 0) {
      out.push_back(detail::make_diagnostic156(
          DiagnosticKind156::InvalidRequiredLevel, skill.id,
          "required_level", i, 0, "required_level=0"));
    }
    if (skill.prerequisite_id.empty()) {
      if (skill.prerequisite_level != 0) {
        out.push_back(detail::make_diagnostic156(
            DiagnosticKind156::PrerequisiteLevelInvalid,
            skill.id, "prerequisite_level", i, 0,
            "prerequisite=none:prerequisite_level=" +
                std::to_string(skill.prerequisite_level)));
      }
    } else if (skill.prerequisite_id == skill.id) {
      out.push_back(detail::make_diagnostic156(
          DiagnosticKind156::SelfPrerequisite, skill.id,
          "prerequisite", i, 0,
          "prerequisite=" + skill.prerequisite_id));
    } else {
      const SkillDef156* prerequisite =
          state.find_skill(skill.prerequisite_id);
      if (prerequisite == nullptr) {
        out.push_back(detail::make_diagnostic156(
            DiagnosticKind156::UnknownPrerequisite, skill.id,
            "prerequisite", i, 0,
            "prerequisite=" + skill.prerequisite_id));
      } else if (skill.prerequisite_level == 0 ||
                 (prerequisite->max_level > 0 &&
                  skill.prerequisite_level >
                      prerequisite->max_level)) {
        out.push_back(detail::make_diagnostic156(
            DiagnosticKind156::PrerequisiteLevelInvalid,
            skill.id, "prerequisite_level", i, 0,
            "prerequisite=" + skill.prerequisite_id +
                ":prerequisite_level=" +
                std::to_string(skill.prerequisite_level) +
                ":prerequisite_max_level=" +
                std::to_string(prerequisite->max_level)));
      }
    }
  }
  // Prerequisite cycles among distinct skill rows:
  // walk each chain; a skill whose chain returns
  // to itself is named once. Self prerequisites
  // are diagnosed above, not again as cycles.
  {
    std::set<std::string> reported;
    std::set<std::string> distinct;
    for (std::size_t i = 0; i < state.skills.size(); ++i) {
      const SkillDef156& start = state.skills[i];
      if (!distinct.insert(start.id).second) continue;
      std::set<std::string> chain;
      std::string at = start.id;
      bool cycle = false;
      for (std::size_t step = 0;
           step <= state.skills.size(); ++step) {
        const SkillDef156* row = state.find_skill(at);
        if (row == nullptr || row->prerequisite_id.empty() ||
            row->prerequisite_id == row->id)
          break;
        if (!chain.insert(at).second) {
          cycle = chain.count(start.id) > 0 &&
                  at == start.id;
          break;
        }
        at = row->prerequisite_id;
        if (at == start.id) {
          cycle = true;
          break;
        }
      }
      if (cycle && reported.insert(start.id).second) {
        out.push_back(detail::make_diagnostic156(
            DiagnosticKind156::PrerequisiteCycle, start.id,
            "prerequisite", i, 0,
            "prerequisite=" + start.prerequisite_id +
                ":cycle_returns_to=" + start.id));
      }
    }
  }
  std::set<std::string> seen_loadouts;
  for (std::size_t i = 0; i < state.loadouts.size(); ++i) {
    const Loadout156& loadout = state.loadouts[i];
    if (!seen_loadouts.insert(loadout.id).second) {
      out.push_back(detail::make_diagnostic156(
          DiagnosticKind156::DuplicateLoadoutId, loadout.id,
          "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (loadout.entries.size() >
        state.max_entries_per_loadout) {
      out.push_back(detail::make_diagnostic156(
          DiagnosticKind156::CapacityExceeded, loadout.id,
          "entries", i, loadout.entries.size(),
          "entries=" +
              std::to_string(loadout.entries.size()) +
              ":max_entries_per_loadout=" +
              std::to_string(state.max_entries_per_loadout)));
    }
    if (detail::blank156(loadout.name)) {
      out.push_back(detail::make_diagnostic156(
          DiagnosticKind156::EmptyLoadoutName, loadout.id,
          "name", i, loadout.entries.size(), "name=empty"));
    }
    const bool limits_invalid =
        loadout.character_level == 0 ||
        loadout.slot_capacity == 0 ||
        loadout.point_budget <= 0;
    if (limits_invalid) {
      out.push_back(detail::make_diagnostic156(
          DiagnosticKind156::InvalidLoadoutLimits,
          loadout.id, "limits", i, loadout.entries.size(),
          "character_level=" +
              std::to_string(loadout.character_level) +
              ":slot_capacity=" +
              std::to_string(loadout.slot_capacity) +
              ":point_budget=" +
              std::to_string(loadout.point_budget)));
    }
    if (loadout.slot_capacity > 0 &&
        loadout.entries.size() > loadout.slot_capacity) {
      out.push_back(detail::make_diagnostic156(
          DiagnosticKind156::LoadoutCapacityExceeded,
          loadout.id, "slot_capacity", i,
          loadout.entries.size(),
          "entries=" +
              std::to_string(loadout.entries.size()) +
              ":slot_capacity=" +
              std::to_string(loadout.slot_capacity)));
    }
    if (loadout.point_budget > 0) {
      const std::uint64_t spent =
          detail::points_spent156(loadout);
      if (spent >
          static_cast<std::uint64_t>(loadout.point_budget)) {
        out.push_back(detail::make_diagnostic156(
            DiagnosticKind156::PointBudgetExceeded,
            loadout.id, "points", i, loadout.entries.size(),
            "points_spent=" + std::to_string(spent) +
                ":point_budget=" +
                std::to_string(loadout.point_budget) +
                ":over_by=" +
                std::to_string(
                    spent -
                    static_cast<std::uint64_t>(
                        loadout.point_budget))));
      }
    }
    std::set<std::string> seen_entries;
    for (std::size_t j = 0; j < loadout.entries.size();
         ++j) {
      const Entry156& entry = loadout.entries[j];
      const SkillDef156* skill =
          state.find_skill(entry.skill_id);
      if (!seen_entries.insert(entry.skill_id).second) {
        out.push_back(detail::make_diagnostic156(
            DiagnosticKind156::DuplicateLoadoutSkill,
            loadout.id, "skill:" + entry.skill_id, i, j,
            "entry=" + std::to_string(j) +
                ":level=" + std::to_string(entry.level)));
        continue;  // duplicate entries not re-diagnosed
      }
      if (skill == nullptr) {
        out.push_back(detail::make_diagnostic156(
            DiagnosticKind156::UnknownLoadoutSkill,
            loadout.id, "skill:" + entry.skill_id, i, j,
            "skill=unknown:level=" +
                std::to_string(entry.level)));
        continue;
      }
      if (entry.level == 0 ||
          (skill->max_level > 0 &&
           entry.level > skill->max_level)) {
        out.push_back(detail::make_diagnostic156(
            DiagnosticKind156::EntryLevelInvalid,
            loadout.id, "skill:" + entry.skill_id, i, j,
            "level=" + std::to_string(entry.level) +
                ":max_level=" +
                std::to_string(skill->max_level)));
      }
      if (!skill->prerequisite_id.empty() &&
          skill->prerequisite_id != skill->id &&
          state.find_skill(skill->prerequisite_id) !=
              nullptr &&
          skill->prerequisite_level > 0) {
        const std::uint32_t held = detail::entry_level156(
            loadout, skill->prerequisite_id);
        if (held < skill->prerequisite_level) {
          out.push_back(detail::make_diagnostic156(
              DiagnosticKind156::PrerequisiteUnmet,
              loadout.id, "skill:" + entry.skill_id, i, j,
              "prerequisite=" + skill->prerequisite_id +
                  ":required_level=" +
                  std::to_string(skill->prerequisite_level) +
                  ":held_level=" + std::to_string(held)));
        }
      }
      if (loadout.character_level > 0 &&
          skill->required_level > 0 &&
          loadout.character_level < skill->required_level) {
        out.push_back(detail::make_diagnostic156(
            DiagnosticKind156::RequiredLevelUnmet,
            loadout.id, "skill:" + entry.skill_id, i, j,
            "required_level=" +
                std::to_string(skill->required_level) +
                ":character_level=" +
                std::to_string(loadout.character_level)));
      }
    }
  }
  return out;
}

inline std::size_t diagnostic_count156(
    const State156& state) {
  return diagnostics156(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A loadout
// total is withheld by name when a diagnostic
// makes it untrustworthy (duplicate row, unknown
// or duplicate entry, entry level outside the
// cap, unmet prerequisite or required level,
// point budget or slot capacity exceeded, invalid
// limits, or a referenced skill definition that
// is duplicated or numerically invalid); it is
// never guessed. Empty names / descriptions do
// not withhold a total.
struct LoadoutEvaluation156 {
  std::string loadout_id;
  bool known = false;
  bool withheld = true;
  std::size_t entry_count = 0;
  std::size_t slot_capacity = 0;
  std::uint64_t points_spent = 0;
  std::int64_t point_budget = 0;
  std::int64_t total_cost = 0;  // known entries
  std::int64_t longest_cooldown_ms = 0;
  std::uint32_t character_level = 0;
  std::string status;  // ok / named withheld reason
};

inline LoadoutEvaluation156 evaluate_loadout156(
    const State156& state, const std::string& loadout_id) {
  LoadoutEvaluation156 evaluation;
  evaluation.loadout_id = loadout_id;
  const Loadout156* loadout = state.find_loadout(loadout_id);
  if (loadout == nullptr) {
    evaluation.status = detail::err156(
        "EvaluationWithheld",
        "loadout=" + loadout_id + ":reason=UnknownLoadout");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.entry_count = loadout->entries.size();
  evaluation.slot_capacity = loadout->slot_capacity;
  evaluation.points_spent =
      detail::points_spent156(*loadout);
  evaluation.point_budget = loadout->point_budget;
  evaluation.total_cost = detail::known_cost156(state, *loadout);
  evaluation.longest_cooldown_ms =
      detail::longest_cooldown156(state, *loadout);
  evaluation.character_level = loadout->character_level;
  std::string withheld_reason;
  std::size_t loadout_rows = 0;
  for (const Loadout156& row : state.loadouts)
    if (row.id == loadout_id) ++loadout_rows;
  if (loadout_rows > 1) withheld_reason = "DuplicateLoadoutId";
  if (withheld_reason.empty()) {
    for (const Diagnostic156& diagnostic :
         diagnostics156(state)) {
      if (diagnostic.subject == loadout_id) {
        switch (diagnostic.kind) {
          case DiagnosticKind156::InvalidLoadoutLimits:
          case DiagnosticKind156::UnknownLoadoutSkill:
          case DiagnosticKind156::DuplicateLoadoutSkill:
          case DiagnosticKind156::EntryLevelInvalid:
          case DiagnosticKind156::PrerequisiteUnmet:
          case DiagnosticKind156::RequiredLevelUnmet:
          case DiagnosticKind156::PointBudgetExceeded:
          case DiagnosticKind156::LoadoutCapacityExceeded:
          case DiagnosticKind156::CapacityExceeded:
            withheld_reason =
                diagnostic_kind_name156(diagnostic.kind);
            break;
          default:
            break;
        }
      } else {
        // A referenced skill definition that is
        // duplicated or numerically invalid, or
        // whose prerequisite chain is broken,
        // withholds every loadout carrying it.
        bool referenced = false;
        for (const Entry156& entry : loadout->entries)
          if (entry.skill_id == diagnostic.subject)
            referenced = true;
        if (!referenced) continue;
        switch (diagnostic.kind) {
          case DiagnosticKind156::DuplicateSkillId:
          case DiagnosticKind156::InvalidMaxLevel:
          case DiagnosticKind156::InvalidCooldown:
          case DiagnosticKind156::InvalidCastTime:
          case DiagnosticKind156::InvalidCost:
          case DiagnosticKind156::CostResourceMismatch:
          case DiagnosticKind156::InvalidRequiredLevel:
          case DiagnosticKind156::UnknownPrerequisite:
          case DiagnosticKind156::SelfPrerequisite:
          case DiagnosticKind156::PrerequisiteLevelInvalid:
          case DiagnosticKind156::PrerequisiteCycle:
            withheld_reason =
                diagnostic_kind_name156(diagnostic.kind);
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
    evaluation.status = detail::err156(
        "EvaluationWithheld",
        "loadout=" + loadout_id +
            ":reason=" + withheld_reason);
    return evaluation;
  }
  evaluation.withheld = false;
  evaluation.status = "ok";
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct SkillRow156 {
  std::string skill_id;
  std::string name;
  std::string category;
  std::uint32_t max_level = 0;
  std::int64_t cooldown_ms = 0;
  std::int64_t cast_time_ms = 0;
  std::string cost_resource;
  std::int64_t cost_amount = 0;
  std::int64_t cost_per_level = 0;
  std::uint32_t required_level = 0;
  std::string prerequisite_id;  // empty = none
  std::uint32_t prerequisite_level = 0;
  std::uint64_t carried_entries = 0;  // distinct loadouts
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<SkillRow156> skill_rows156(
    const State156& state) {
  const std::vector<Diagnostic156> diagnostics =
      diagnostics156(state);
  std::vector<SkillRow156> rows;
  std::set<std::string> seen_loadouts;
  std::map<std::string, std::uint64_t> carried;
  for (const Loadout156& loadout : state.loadouts) {
    if (!seen_loadouts.insert(loadout.id).second) continue;
    for (const Entry156& entry : loadout.entries)
      ++carried[entry.skill_id];
  }
  std::set<std::string> seen_skills;
  for (std::size_t i = 0; i < state.skills.size(); ++i) {
    const SkillDef156& skill = state.skills[i];
    SkillRow156 row;
    row.skill_id = skill.id;
    row.name = skill.name;
    row.category = category_name156(skill.category);
    row.max_level = skill.max_level;
    row.cooldown_ms = skill.cooldown_ms;
    row.cast_time_ms = skill.cast_time_ms;
    row.cost_resource =
        cost_resource_name156(skill.cost_resource);
    row.cost_amount = skill.cost_amount;
    row.cost_per_level = skill.cost_per_level;
    row.required_level = skill.required_level;
    row.prerequisite_id = skill.prerequisite_id;
    row.prerequisite_level = skill.prerequisite_level;
    const auto found = carried.find(skill.id);
    row.carried_entries =
        found == carried.end() ? 0 : found->second;
    row.status = "ok";
    for (const Diagnostic156& diagnostic : diagnostics) {
      if (diagnostic.subject == skill.id &&
          diagnostic.index == i) {
        row.status =
            diagnostic_kind_name156(diagnostic.kind);
        break;
      }
    }
    if (!seen_skills.insert(skill.id).second &&
        row.status == "ok")
      row.status = "DuplicateSkillId";
    rows.push_back(row);
  }
  return rows;
}

struct EntryRow156 {
  std::string loadout_id;
  std::size_t entry_index = 0;
  std::string skill_id;
  std::string skill_name;  // empty when unknown
  std::uint32_t level = 0;
  std::uint32_t max_level = 0;
  std::int64_t cooldown_ms = 0;
  std::string cost_resource;
  std::int64_t cost_at_level = 0;  // known only
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<EntryRow156> entry_rows156(
    const State156& state) {
  const std::vector<Diagnostic156> diagnostics =
      diagnostics156(state);
  std::vector<EntryRow156> rows;
  std::set<std::string> seen_loadouts;
  for (std::size_t i = 0; i < state.loadouts.size(); ++i) {
    const Loadout156& loadout = state.loadouts[i];
    const bool duplicate_loadout =
        !seen_loadouts.insert(loadout.id).second;
    for (std::size_t j = 0; j < loadout.entries.size();
         ++j) {
      const Entry156& entry = loadout.entries[j];
      const SkillDef156* skill =
          state.find_skill(entry.skill_id);
      EntryRow156 row;
      row.loadout_id = loadout.id;
      row.entry_index = j;
      row.skill_id = entry.skill_id;
      row.level = entry.level;
      if (skill != nullptr) {
        row.skill_name = skill->name;
        row.max_level = skill->max_level;
        row.cooldown_ms = skill->cooldown_ms;
        row.cost_resource =
            cost_resource_name156(skill->cost_resource);
        if (skill->cost_amount >= 0 &&
            skill->cost_per_level >= 0)
          row.cost_at_level =
              cost_at_level156(*skill, entry.level);
      }
      row.status = "ok";
      for (const Diagnostic156& diagnostic : diagnostics) {
        if (diagnostic.index != i ||
            diagnostic.subject != loadout.id)
          continue;
        if (diagnostic.sub_index == j &&
            diagnostic.reference ==
                "skill:" + entry.skill_id) {
          row.status =
              diagnostic_kind_name156(diagnostic.kind);
          break;
        }
      }
      if (duplicate_loadout && row.status == "ok")
        row.status = "DuplicateLoadoutId";
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary156 {
  std::size_t skill_count = 0;
  std::size_t distinct_skill_count = 0;
  std::size_t loadout_count = 0;
  std::size_t distinct_loadout_count = 0;
  std::size_t entry_count = 0;  // distinct loadouts
  std::uint64_t points_spent = 0;
  std::int64_t total_cost = 0;  // known entries
  std::int64_t longest_cooldown_ms = 0;
  std::size_t withheld_loadout_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t definition_count = 0;
  std::size_t prerequisite_count = 0;
  std::size_t entry_diagnostic_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary156 summary156(const State156& state) {
  Summary156 summary;
  summary.skill_count = state.skills.size();
  summary.loadout_count = state.loadouts.size();
  std::set<std::string> seen_skills;
  for (const SkillDef156& skill : state.skills)
    if (seen_skills.insert(skill.id).second)
      ++summary.distinct_skill_count;
  std::set<std::string> seen_loadouts;
  for (const Loadout156& loadout : state.loadouts) {
    if (!seen_loadouts.insert(loadout.id).second) continue;
    ++summary.distinct_loadout_count;
    summary.entry_count += loadout.entries.size();
    summary.points_spent +=
        detail::points_spent156(loadout);
    summary.total_cost +=
        detail::known_cost156(state, loadout);
    summary.longest_cooldown_ms =
        std::max(summary.longest_cooldown_ms,
                 detail::longest_cooldown156(state, loadout));
    if (evaluate_loadout156(state, loadout.id).withheld)
      ++summary.withheld_loadout_count;
  }
  const std::vector<Diagnostic156> diagnostics =
      diagnostics156(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic156& diagnostic : diagnostics) {
    switch (diagnostic.kind) {
      case DiagnosticKind156::EmptySkillName:
      case DiagnosticKind156::EmptyDescription:
      case DiagnosticKind156::EmptyLoadoutName:
      case DiagnosticKind156::InvalidMaxLevel:
      case DiagnosticKind156::InvalidCooldown:
      case DiagnosticKind156::InvalidCastTime:
      case DiagnosticKind156::InvalidCost:
      case DiagnosticKind156::CostResourceMismatch:
      case DiagnosticKind156::InvalidRequiredLevel:
      case DiagnosticKind156::InvalidLoadoutLimits:
        ++summary.definition_count;
        break;
      case DiagnosticKind156::UnknownPrerequisite:
      case DiagnosticKind156::SelfPrerequisite:
      case DiagnosticKind156::PrerequisiteLevelInvalid:
      case DiagnosticKind156::PrerequisiteCycle:
      case DiagnosticKind156::PrerequisiteUnmet:
      case DiagnosticKind156::RequiredLevelUnmet:
        ++summary.prerequisite_count;
        break;
      case DiagnosticKind156::UnknownLoadoutSkill:
      case DiagnosticKind156::DuplicateLoadoutSkill:
      case DiagnosticKind156::EntryLevelInvalid:
        ++summary.entry_diagnostic_count;
        break;
      case DiagnosticKind156::PointBudgetExceeded:
      case DiagnosticKind156::LoadoutCapacityExceeded:
      case DiagnosticKind156::CapacityExceeded:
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
// Five skill definitions, three loadout rows / two
// distinct, exactly five diagnostics: tide_build
// (character level 4) carries flame_wave level 2
// without its ember_bolt prerequisite at level 2
// and below flame_wave's required character level
// 5, references an unknown mystery_skill, and
// carries swift_step level 9 over its level cap
// of 3; a duplicate harbor_build row stands last.
// harbor_build itself is clean (8 of 12 points,
// known cost 82, longest cooldown 20000 ms) but
// its total is withheld by name while the
// duplicate row stands. Healing adds the missing
// prerequisite, raises the character level,
// drops the unknown entry, clamps the over-cap
// entry and drops the duplicate: summary ok, two
// loadouts, seven entries, 15 points, known cost
// 151, longest cooldown 20000 ms.
inline State156 make_demo_state156() {
  State156 state;
  state.capacity = 64;
  state.max_loadouts = 16;
  state.max_entries_per_loadout = 64;
  state.skills.push_back(make_skill156(
      "ember_bolt", "Ember bolt", Category156::Offense,
      "A bolt of harbor ember, thrown straight.", 5, 6000,
      1200, CostResource156::Mana, 18, 2, 1, "", 0));
  state.skills.push_back(make_skill156(
      "flame_wave", "Flame wave", Category156::Offense,
      "A wave of flame across the deck boards.", 5, 12000,
      2000, CostResource156::Mana, 30, 4, 5, "ember_bolt",
      2));
  state.skills.push_back(make_skill156(
      "stone_skin", "Stone skin", Category156::Defense,
      "Skin like harbor stone for a short while.", 5, 20000,
      0, CostResource156::Focus, 10, 1, 3, "", 0));
  state.skills.push_back(make_skill156(
      "swift_step", "Swift step", Category156::Utility,
      "A quick step aside, no cast time.", 3, 8000, 0,
      CostResource156::Stamina, 15, 0, 2, "", 0));
  state.skills.push_back(make_skill156(
      "harbor_mend", "Harbor mend", Category156::Support,
      "Mend a companion with steady hands.", 5, 10000, 2500,
      CostResource156::Mana, 25, 3, 4, "", 0));

  Loadout156 harbor = make_loadout156(
      "harbor_build", "Harbor build", 10, 6, 12);
  harbor.entries.push_back(make_entry156("ember_bolt", 3));
  harbor.entries.push_back(make_entry156("flame_wave", 2));
  harbor.entries.push_back(make_entry156("stone_skin", 2));
  harbor.entries.push_back(make_entry156("swift_step", 1));

  Loadout156 tide = make_loadout156(
      "tide_build", "Tide build", 4, 6, 20);
  tide.entries.push_back(make_entry156("flame_wave", 2));
  tide.entries.push_back(make_entry156("mystery_skill", 1));
  tide.entries.push_back(make_entry156("swift_step", 9));

  state.loadouts.push_back(harbor);
  state.loadouts.push_back(tide);
  state.loadouts.push_back(harbor);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte156(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text156(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (safe_byte156(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text156(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte156(static_cast<unsigned char>(c)))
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
    if (safe_byte156(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines156(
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
inline std::vector<std::string> split_fields156(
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
inline bool field_value156(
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
inline bool parse_u64_156(const std::string& text,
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
inline bool parse_i64_156(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_156(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag156(const std::string& text,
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
inline std::string malformed156(const std::string& where) {
  return err156("Malformed", where);
}
inline bool category_from156(const std::string& name,
                             Category156* out) {
  if (name == "offense") {
    *out = Category156::Offense;
    return true;
  }
  if (name == "defense") {
    *out = Category156::Defense;
    return true;
  }
  if (name == "support") {
    *out = Category156::Support;
    return true;
  }
  if (name == "utility") {
    *out = Category156::Utility;
    return true;
  }
  if (name == "passive") {
    *out = Category156::Passive;
    return true;
  }
  return false;
}
inline bool cost_resource_from156(const std::string& name,
                                  CostResource156* out) {
  if (name == "none") {
    *out = CostResource156::None;
    return true;
  }
  if (name == "mana") {
    *out = CostResource156::Mana;
    return true;
  }
  if (name == "stamina") {
    *out = CostResource156::Stamina;
    return true;
  }
  if (name == "health") {
    *out = CostResource156::Health;
    return true;
  }
  if (name == "focus") {
    *out = CostResource156::Focus;
    return true;
  }
  return false;
}
}  // namespace detail

inline std::string serialize156(const State156& state) {
  std::string out = "weftforge-skill156 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_loadouts=" +
         std::to_string(state.max_loadouts);
  out += " max_entries_per_loadout=" +
         std::to_string(state.max_entries_per_loadout);
  out += "\n";
  out += "skills count=" + std::to_string(state.skills.size()) +
         "\n";
  for (const SkillDef156& skill : state.skills) {
    out += "skill id=" + skill.id;
    out += " name=" + detail::encode_text156(skill.name);
    out += " category=";
    out += category_name156(skill.category);
    out += " max_level=" + std::to_string(skill.max_level);
    out += " cooldown_ms=" +
           std::to_string(skill.cooldown_ms);
    out += " cast_time_ms=" +
           std::to_string(skill.cast_time_ms);
    out += " cost_resource=";
    out += cost_resource_name156(skill.cost_resource);
    out += " cost_amount=" +
           std::to_string(skill.cost_amount);
    out += " cost_per_level=" +
           std::to_string(skill.cost_per_level);
    out += " required_level=" +
           std::to_string(skill.required_level);
    out += " prerequisite=";
    out += skill.prerequisite_id.empty()
               ? "none"
               : skill.prerequisite_id;
    out += " prerequisite_level=" +
           std::to_string(skill.prerequisite_level);
    out += " description=" +
           detail::encode_text156(skill.description);
    out += "\n";
  }
  out += "loadouts count=" +
         std::to_string(state.loadouts.size()) + "\n";
  for (const Loadout156& loadout : state.loadouts) {
    out += "loadout id=" + loadout.id;
    out += " name=" + detail::encode_text156(loadout.name);
    out += " character_level=" +
           std::to_string(loadout.character_level);
    out += " slot_capacity=" +
           std::to_string(loadout.slot_capacity);
    out += " point_budget=" +
           std::to_string(loadout.point_budget);
    out += " entries=" +
           std::to_string(loadout.entries.size());
    out += "\n";
    for (const Entry156& entry : loadout.entries) {
      out += "entry skill=" + entry.skill_id;
      out += " level=" + std::to_string(entry.level);
      out += "\n";
    }
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, unknown prerequisites or
// entries, unmet prerequisites, over-cap entry
// levels) round-trip as diagnostics. The literal
// prerequisite=none means no prerequisite; a
// skill literally id'd "none" therefore cannot be
// named as a prerequisite in this text form.
inline std::string deserialize156(const std::string& text,
                                  State156* target) {
  if (target == nullptr)
    return detail::err156("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines156(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-skill156 1")
    return detail::malformed156("header");
  State156 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields156(next());
    std::string authored;
    std::string capacity;
    std::string max_loadouts;
    std::string max_entries;
    if (fields.size() != 5 || fields[0] != "settings" ||
        !detail::field_value156(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value156(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value156(fields, 3, "max_loadouts",
                                &max_loadouts) ||
        !detail::field_value156(
            fields, 4, "max_entries_per_loadout",
            &max_entries))
      return detail::malformed156("settings");
    bool authored_only = false;
    if (!detail::parse_flag156(authored, &authored_only))
      return detail::malformed156("settings_authored_only");
    if (!authored_only)
      return detail::err156("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_156(capacity, &parsed) ||
        parsed > kMaxSkills156)
      return detail::malformed156("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_156(max_loadouts, &parsed) ||
        parsed > kMaxLoadouts156)
      return detail::malformed156("settings_max_loadouts");
    candidate.max_loadouts =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_156(max_entries, &parsed) ||
        parsed > kMaxEntriesPerLoadout156)
      return detail::malformed156("settings_max_entries");
    candidate.max_entries_per_loadout =
        static_cast<std::size_t>(parsed);
  }
  std::size_t skill_count = 0;
  {
    const std::string line = next();
    const std::string prefix = "skills count=";
    if (line.compare(0, prefix.size(), prefix) != 0)
      return detail::malformed156("skills_count_line");
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_156(line.substr(prefix.size()),
                               &parsed))
      return detail::malformed156("skills_count_number");
    if (parsed > kMaxSkills156)
      return detail::malformed156("skills_count_range");
    skill_count = static_cast<std::size_t>(parsed);
  }
  for (std::size_t i = 0; i < skill_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields156(next());
    if (fields.size() != 14 || fields[0] != "skill")
      return detail::malformed156("skill_shape");
    SkillDef156 skill;
    std::string value;
    if (!detail::field_value156(fields, 1, "id", &skill.id))
      return detail::malformed156("skill_id_field");
    if (!detail::field_value156(fields, 2, "name", &value) ||
        !detail::decode_text156(value, &skill.name))
      return detail::malformed156("skill_name_escape");
    if (!detail::field_value156(fields, 3, "category",
                                &value) ||
        !detail::category_from156(value, &skill.category))
      return detail::malformed156("skill_category");
    std::uint64_t parsed = 0;
    if (!detail::field_value156(fields, 4, "max_level",
                                &value) ||
        !detail::parse_u64_156(value, &parsed) ||
        parsed > kMaxLevelCap156)
      return detail::malformed156("skill_max_level");
    skill.max_level = static_cast<std::uint32_t>(parsed);
    if (!detail::field_value156(fields, 5, "cooldown_ms",
                                &value) ||
        !detail::parse_i64_156(value, &skill.cooldown_ms))
      return detail::malformed156("skill_cooldown");
    if (!detail::field_value156(fields, 6, "cast_time_ms",
                                &value) ||
        !detail::parse_i64_156(value, &skill.cast_time_ms))
      return detail::malformed156("skill_cast_time");
    if (!detail::field_value156(fields, 7, "cost_resource",
                                &value) ||
        !detail::cost_resource_from156(value,
                                       &skill.cost_resource))
      return detail::malformed156("skill_cost_resource");
    if (!detail::field_value156(fields, 8, "cost_amount",
                                &value) ||
        !detail::parse_i64_156(value, &skill.cost_amount))
      return detail::malformed156("skill_cost_amount");
    if (!detail::field_value156(fields, 9, "cost_per_level",
                                &value) ||
        !detail::parse_i64_156(value, &skill.cost_per_level))
      return detail::malformed156("skill_cost_per_level");
    if (!detail::field_value156(fields, 10, "required_level",
                                &value) ||
        !detail::parse_u64_156(value, &parsed) ||
        parsed > kMaxRequiredLevel156)
      return detail::malformed156("skill_required_level");
    skill.required_level =
        static_cast<std::uint32_t>(parsed);
    if (!detail::field_value156(fields, 11, "prerequisite",
                                &value))
      return detail::malformed156("skill_prerequisite_field");
    skill.prerequisite_id = value == "none" ? "" : value;
    if (!detail::field_value156(
            fields, 12, "prerequisite_level", &value) ||
        !detail::parse_u64_156(value, &parsed) ||
        parsed > kMaxEntryLevel156)
      return detail::malformed156("skill_prerequisite_level");
    skill.prerequisite_level =
        static_cast<std::uint32_t>(parsed);
    if (!detail::field_value156(fields, 13, "description",
                                &value) ||
        !detail::decode_text156(value, &skill.description))
      return detail::malformed156("skill_description_escape");
    candidate.skills.push_back(skill);
  }
  std::size_t loadout_count = 0;
  {
    const std::string line = next();
    const std::string prefix = "loadouts count=";
    if (line.compare(0, prefix.size(), prefix) != 0)
      return detail::malformed156("loadouts_count_line");
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_156(line.substr(prefix.size()),
                               &parsed))
      return detail::malformed156("loadouts_count_number");
    if (parsed > kMaxLoadouts156)
      return detail::malformed156("loadouts_count_range");
    loadout_count = static_cast<std::size_t>(parsed);
  }
  for (std::size_t i = 0; i < loadout_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields156(next());
    if (fields.size() != 7 || fields[0] != "loadout")
      return detail::malformed156("loadout_shape");
    Loadout156 loadout;
    std::string value;
    if (!detail::field_value156(fields, 1, "id",
                                &loadout.id))
      return detail::malformed156("loadout_id_field");
    if (!detail::field_value156(fields, 2, "name", &value) ||
        !detail::decode_text156(value, &loadout.name))
      return detail::malformed156("loadout_name_escape");
    std::uint64_t parsed = 0;
    if (!detail::field_value156(fields, 3, "character_level",
                                &value) ||
        !detail::parse_u64_156(value, &parsed) ||
        parsed > kMaxRequiredLevel156)
      return detail::malformed156("loadout_character_level");
    loadout.character_level =
        static_cast<std::uint32_t>(parsed);
    if (!detail::field_value156(fields, 4, "slot_capacity",
                                &value) ||
        !detail::parse_u64_156(value, &parsed) ||
        parsed > kMaxEntriesPerLoadout156)
      return detail::malformed156("loadout_slot_capacity");
    loadout.slot_capacity =
        static_cast<std::size_t>(parsed);
    if (!detail::field_value156(fields, 5, "point_budget",
                                &value) ||
        !detail::parse_i64_156(value, &loadout.point_budget))
      return detail::malformed156("loadout_point_budget");
    std::uint64_t entry_count = 0;
    if (!detail::field_value156(fields, 6, "entries",
                                &value) ||
        !detail::parse_u64_156(value, &entry_count) ||
        entry_count > kMaxEntriesPerLoadout156)
      return detail::malformed156("loadout_entries_count");
    for (std::uint64_t j = 0; j < entry_count; ++j) {
      const std::vector<std::string> entry_fields =
          detail::split_fields156(next());
      if (entry_fields.size() != 3 ||
          entry_fields[0] != "entry")
        return detail::malformed156("entry_shape");
      Entry156 entry;
      if (!detail::field_value156(entry_fields, 1, "skill",
                                  &entry.skill_id))
        return detail::malformed156("entry_skill_field");
      std::uint64_t level = 0;
      if (!detail::field_value156(entry_fields, 2, "level",
                                  &value) ||
          !detail::parse_u64_156(value, &level) ||
          level > kMaxEntryLevel156)
        return detail::malformed156("entry_level");
      entry.level = static_cast<std::uint32_t>(level);
      loadout.entries.push_back(entry);
    }
    candidate.loadouts.push_back(loadout);
  }
  if (next() != "end")
    return detail::malformed156("missing_end");
  if (at != lines.size())
    return detail::malformed156("trailing");
  const std::string error = validate_state156(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity156(
    const Diagnostic156& diagnostic) {
  return std::string(
             diagnostic_kind_name156(diagnostic.kind)) +
         "|" + diagnostic.subject + "|" +
         diagnostic.reference;
}
inline std::string commit156(State156* state,
                             State156 candidate) {
  const std::string error = validate_state156(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic156& diagnostic :
       diagnostics156(*state))
    ++before[diagnostic_identity156(diagnostic)];
  for (const Diagnostic156& diagnostic :
       diagnostics156(candidate)) {
    const std::string identity =
        diagnostic_identity156(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err156("EditCreatesDiagnostic",
                    diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline SkillDef156* mutable_skill156(State156* state,
                                     const std::string& id) {
  for (SkillDef156& skill : state->skills)
    if (skill.id == id) return &skill;
  return nullptr;
}
inline Loadout156* mutable_loadout156(
    State156* state, const std::string& id) {
  for (Loadout156& loadout : state->loadouts)
    if (loadout.id == id) return &loadout;
  return nullptr;
}
inline std::string skill_unknown156(const std::string& id) {
  return err156("SkillUnknown", "skill=" + id);
}
inline std::string loadout_unknown156(
    const std::string& id) {
  return err156("LoadoutUnknown", "loadout=" + id);
}
inline std::string entry_unknown156(
    const std::string& loadout_id, std::size_t entry) {
  return err156("EntryUnknown",
                "loadout=" + loadout_id + ":entry=" +
                    std::to_string(entry));
}
}  // namespace detail

inline std::string add_skill156(State156* state,
                                const SkillDef156& skill) {
  if (state == nullptr)
    return detail::err156("NullTarget", "add_skill");
  State156 candidate = *state;
  candidate.skills.push_back(skill);
  return detail::commit156(state, std::move(candidate));
}

inline std::string remove_skill156(State156* state,
                                   const std::string& id) {
  if (state == nullptr)
    return detail::err156("NullTarget", "remove_skill");
  if (state->find_skill(id) == nullptr)
    return detail::skill_unknown156(id);
  State156 candidate = *state;
  candidate.skills.erase(
      std::remove_if(candidate.skills.begin(),
                     candidate.skills.end(),
                     [&id](const SkillDef156& skill) {
                       return skill.id == id;
                     }),
      candidate.skills.end());
  return detail::commit156(state, std::move(candidate));
}

inline std::string rename_skill_id156(
    State156* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err156("NullTarget", "rename_skill_id");
  if (state->find_skill(id) == nullptr)
    return detail::skill_unknown156(id);
  State156 candidate = *state;
  for (SkillDef156& skill : candidate.skills) {
    if (skill.id == id) skill.id = new_id;
    if (skill.prerequisite_id == id)
      skill.prerequisite_id = new_id;
  }
  for (Loadout156& loadout : candidate.loadouts)
    for (Entry156& entry : loadout.entries)
      if (entry.skill_id == id) entry.skill_id = new_id;
  return detail::commit156(state, std::move(candidate));
}

inline std::string set_skill_name156(
    State156* state, const std::string& id,
    const std::string& name) {
  if (state == nullptr)
    return detail::err156("NullTarget", "set_skill_name");
  if (state->find_skill(id) == nullptr)
    return detail::skill_unknown156(id);
  State156 candidate = *state;
  detail::mutable_skill156(&candidate, id)->name = name;
  return detail::commit156(state, std::move(candidate));
}

inline std::string set_skill_category156(
    State156* state, const std::string& id,
    Category156 category) {
  if (state == nullptr)
    return detail::err156("NullTarget",
                          "set_skill_category");
  if (state->find_skill(id) == nullptr)
    return detail::skill_unknown156(id);
  State156 candidate = *state;
  detail::mutable_skill156(&candidate, id)->category =
      category;
  return detail::commit156(state, std::move(candidate));
}

inline std::string set_skill_description156(
    State156* state, const std::string& id,
    const std::string& description) {
  if (state == nullptr)
    return detail::err156("NullTarget",
                          "set_skill_description");
  if (state->find_skill(id) == nullptr)
    return detail::skill_unknown156(id);
  State156 candidate = *state;
  detail::mutable_skill156(&candidate, id)->description =
      description;
  return detail::commit156(state, std::move(candidate));
}

inline std::string set_skill_max_level156(
    State156* state, const std::string& id,
    std::uint32_t max_level) {
  if (state == nullptr)
    return detail::err156("NullTarget",
                          "set_skill_max_level");
  if (state->find_skill(id) == nullptr)
    return detail::skill_unknown156(id);
  State156 candidate = *state;
  detail::mutable_skill156(&candidate, id)->max_level =
      max_level;
  return detail::commit156(state, std::move(candidate));
}

inline std::string set_skill_cooldown156(
    State156* state, const std::string& id,
    std::int64_t cooldown_ms) {
  if (state == nullptr)
    return detail::err156("NullTarget",
                          "set_skill_cooldown");
  if (state->find_skill(id) == nullptr)
    return detail::skill_unknown156(id);
  State156 candidate = *state;
  detail::mutable_skill156(&candidate, id)->cooldown_ms =
      cooldown_ms;
  return detail::commit156(state, std::move(candidate));
}

inline std::string set_skill_cast_time156(
    State156* state, const std::string& id,
    std::int64_t cast_time_ms) {
  if (state == nullptr)
    return detail::err156("NullTarget",
                          "set_skill_cast_time");
  if (state->find_skill(id) == nullptr)
    return detail::skill_unknown156(id);
  State156 candidate = *state;
  detail::mutable_skill156(&candidate, id)->cast_time_ms =
      cast_time_ms;
  return detail::commit156(state, std::move(candidate));
}

inline std::string set_skill_cost156(
    State156* state, const std::string& id,
    CostResource156 cost_resource, std::int64_t cost_amount,
    std::int64_t cost_per_level) {
  if (state == nullptr)
    return detail::err156("NullTarget", "set_skill_cost");
  if (state->find_skill(id) == nullptr)
    return detail::skill_unknown156(id);
  State156 candidate = *state;
  SkillDef156* skill = detail::mutable_skill156(&candidate, id);
  skill->cost_resource = cost_resource;
  skill->cost_amount = cost_amount;
  skill->cost_per_level = cost_per_level;
  return detail::commit156(state, std::move(candidate));
}

inline std::string set_skill_required_level156(
    State156* state, const std::string& id,
    std::uint32_t required_level) {
  if (state == nullptr)
    return detail::err156("NullTarget",
                          "set_skill_required_level");
  if (state->find_skill(id) == nullptr)
    return detail::skill_unknown156(id);
  State156 candidate = *state;
  detail::mutable_skill156(&candidate, id)->required_level =
      required_level;
  return detail::commit156(state, std::move(candidate));
}

inline std::string set_skill_prerequisite156(
    State156* state, const std::string& id,
    const std::string& prerequisite_id,
    std::uint32_t prerequisite_level) {
  if (state == nullptr)
    return detail::err156("NullTarget",
                          "set_skill_prerequisite");
  if (state->find_skill(id) == nullptr)
    return detail::skill_unknown156(id);
  State156 candidate = *state;
  SkillDef156* skill = detail::mutable_skill156(&candidate, id);
  skill->prerequisite_id = prerequisite_id;
  skill->prerequisite_level = prerequisite_level;
  return detail::commit156(state, std::move(candidate));
}

inline std::string add_loadout156(State156* state,
                                  const Loadout156& loadout) {
  if (state == nullptr)
    return detail::err156("NullTarget", "add_loadout");
  State156 candidate = *state;
  candidate.loadouts.push_back(loadout);
  return detail::commit156(state, std::move(candidate));
}

inline std::string remove_loadout156(State156* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err156("NullTarget", "remove_loadout");
  if (state->find_loadout(id) == nullptr)
    return detail::loadout_unknown156(id);
  State156 candidate = *state;
  candidate.loadouts.erase(
      std::remove_if(candidate.loadouts.begin(),
                     candidate.loadouts.end(),
                     [&id](const Loadout156& loadout) {
                       return loadout.id == id;
                     }),
      candidate.loadouts.end());
  return detail::commit156(state, std::move(candidate));
}

inline std::string rename_loadout_id156(
    State156* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err156("NullTarget",
                          "rename_loadout_id");
  if (state->find_loadout(id) == nullptr)
    return detail::loadout_unknown156(id);
  State156 candidate = *state;
  for (Loadout156& loadout : candidate.loadouts)
    if (loadout.id == id) loadout.id = new_id;
  return detail::commit156(state, std::move(candidate));
}

inline std::string set_loadout_name156(
    State156* state, const std::string& id,
    const std::string& name) {
  if (state == nullptr)
    return detail::err156("NullTarget", "set_loadout_name");
  if (state->find_loadout(id) == nullptr)
    return detail::loadout_unknown156(id);
  State156 candidate = *state;
  detail::mutable_loadout156(&candidate, id)->name = name;
  return detail::commit156(state, std::move(candidate));
}

inline std::string set_loadout_limits156(
    State156* state, const std::string& id,
    std::uint32_t character_level, std::size_t slot_capacity,
    std::int64_t point_budget) {
  if (state == nullptr)
    return detail::err156("NullTarget",
                          "set_loadout_limits");
  if (state->find_loadout(id) == nullptr)
    return detail::loadout_unknown156(id);
  State156 candidate = *state;
  Loadout156* loadout =
      detail::mutable_loadout156(&candidate, id);
  loadout->character_level = character_level;
  loadout->slot_capacity = slot_capacity;
  loadout->point_budget = point_budget;
  return detail::commit156(state, std::move(candidate));
}

// Add one authored entry to a loadout. Refused by
// name when the result would create a diagnostic
// (duplicate entry, entry level outside the cap,
// unmet prerequisite or required level, point
// budget or slot capacity exceeded).
inline std::string add_entry156(State156* state,
                                const std::string& loadout_id,
                                const std::string& skill_id,
                                std::uint32_t level) {
  if (state == nullptr)
    return detail::err156("NullTarget", "add_entry");
  if (state->find_loadout(loadout_id) == nullptr)
    return detail::loadout_unknown156(loadout_id);
  if (state->find_skill(skill_id) == nullptr)
    return detail::skill_unknown156(skill_id);
  State156 candidate = *state;
  detail::mutable_loadout156(&candidate, loadout_id)
      ->entries.push_back(make_entry156(skill_id, level));
  return detail::commit156(state, std::move(candidate));
}

inline std::string remove_entry156(
    State156* state, const std::string& loadout_id,
    std::size_t entry_index) {
  if (state == nullptr)
    return detail::err156("NullTarget", "remove_entry");
  const Loadout156* loadout = state->find_loadout(loadout_id);
  if (loadout == nullptr)
    return detail::loadout_unknown156(loadout_id);
  if (entry_index >= loadout->entries.size())
    return detail::entry_unknown156(loadout_id, entry_index);
  State156 candidate = *state;
  Loadout156* edited =
      detail::mutable_loadout156(&candidate, loadout_id);
  edited->entries.erase(
      edited->entries.begin() +
      static_cast<std::ptrdiff_t>(entry_index));
  return detail::commit156(state, std::move(candidate));
}

inline std::string set_entry_level156(
    State156* state, const std::string& loadout_id,
    std::size_t entry_index, std::uint32_t level) {
  if (state == nullptr)
    return detail::err156("NullTarget", "set_entry_level");
  const Loadout156* loadout = state->find_loadout(loadout_id);
  if (loadout == nullptr)
    return detail::loadout_unknown156(loadout_id);
  if (entry_index >= loadout->entries.size())
    return detail::entry_unknown156(loadout_id, entry_index);
  State156 candidate = *state;
  detail::mutable_loadout156(&candidate, loadout_id)
      ->entries[entry_index]
      .level = level;
  return detail::commit156(state, std::move(candidate));
}

inline std::string swap_entries156(
    State156* state, const std::string& loadout_id,
    std::size_t first_entry, std::size_t second_entry) {
  if (state == nullptr)
    return detail::err156("NullTarget", "swap_entries");
  const Loadout156* loadout = state->find_loadout(loadout_id);
  if (loadout == nullptr)
    return detail::loadout_unknown156(loadout_id);
  if (first_entry >= loadout->entries.size())
    return detail::entry_unknown156(loadout_id, first_entry);
  if (second_entry >= loadout->entries.size())
    return detail::entry_unknown156(loadout_id, second_entry);
  State156 candidate = *state;
  Loadout156* edited =
      detail::mutable_loadout156(&candidate, loadout_id);
  std::swap(edited->entries[first_entry],
            edited->entries[second_entry]);
  return detail::commit156(state, std::move(candidate));
}

inline std::string set_capacity156(State156* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err156("NullTarget", "set_capacity");
  State156 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit156(state, std::move(candidate));
}

inline std::string set_limits156(
    State156* state, std::size_t max_loadouts,
    std::size_t max_entries_per_loadout) {
  if (state == nullptr)
    return detail::err156("NullTarget", "set_limits");
  State156 candidate = *state;
  candidate.max_loadouts = max_loadouts;
  candidate.max_entries_per_loadout =
      max_entries_per_loadout;
  return detail::commit156(state, std::move(candidate));
}

inline std::string load_demo156(State156* state) {
  if (state == nullptr)
    return detail::err156("NullTarget", "load_demo");
  State156 candidate = make_demo_state156();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear156(State156* state) {
  if (state == nullptr)
    return detail::err156("NullTarget", "clear");
  State156 candidate;
  candidate.capacity = state->capacity;
  candidate.max_loadouts = state->max_loadouts;
  candidate.max_entries_per_loadout =
      state->max_entries_per_loadout;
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
// an unmet prerequisite is added (or raised) in
// the loadout when capacity, budget and its own
// requirements allow, otherwise the dependent
// entry is removed with the removal disclosed; a
// point-budget overrun trims entry levels from
// the last entries backwards, entries other
// entries depend on last, disclosed.
inline std::string heal_first156(State156* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err156("NullTarget", "heal_first");
  const std::vector<Diagnostic156> diagnostics =
      diagnostics156(*state);
  if (diagnostics.empty())
    return detail::err156("NoDiagnostic", "heal_first");
  const Diagnostic156 first = diagnostics.front();
  State156 candidate = *state;
  std::string action;
  const auto skill_at = [&candidate,
                         &first]() -> SkillDef156* {
    if (first.index >= candidate.skills.size())
      return nullptr;
    return &candidate.skills[first.index];
  };
  const auto loadout_at = [&candidate,
                           &first]() -> Loadout156* {
    if (first.index >= candidate.loadouts.size())
      return nullptr;
    return &candidate.loadouts[first.index];
  };
  switch (first.kind) {
    case DiagnosticKind156::CapacityExceeded: {
      if (first.subject == "table") {
        candidate.capacity = candidate.skills.size();
        action = "raised authored skill capacity to " +
                 std::to_string(candidate.capacity);
      } else if (first.subject == "loadouts") {
        candidate.max_loadouts = candidate.loadouts.size();
        action = "raised authored max loadouts to " +
                 std::to_string(candidate.max_loadouts);
      } else {
        Loadout156* loadout = loadout_at();
        if (loadout == nullptr) break;
        candidate.max_entries_per_loadout =
            loadout->entries.size();
        action = "raised authored max entries per "
                 "loadout to " +
                 std::to_string(
                     candidate.max_entries_per_loadout);
      }
      break;
    }
    case DiagnosticKind156::DuplicateSkillId: {
      if (skill_at() == nullptr) break;
      candidate.skills.erase(
          candidate.skills.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate skill row " +
               first.subject + " (first row kept)";
      break;
    }
    case DiagnosticKind156::DuplicateLoadoutId: {
      if (loadout_at() == nullptr) break;
      candidate.loadouts.erase(
          candidate.loadouts.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate loadout row " +
               first.subject + " (first row kept)";
      break;
    }
    case DiagnosticKind156::EmptySkillName: {
      SkillDef156* skill = skill_at();
      if (skill == nullptr) break;
      skill->name = skill->id;
      action = "authored placeholder skill name " +
               skill->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind156::EmptyDescription: {
      SkillDef156* skill = skill_at();
      if (skill == nullptr) break;
      skill->description =
          "Authored placeholder description for " +
          skill->id + ".";
      action = "authored placeholder description for " +
               skill->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind156::EmptyLoadoutName: {
      Loadout156* loadout = loadout_at();
      if (loadout == nullptr) break;
      loadout->name = loadout->id;
      action = "authored placeholder loadout name " +
               loadout->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind156::InvalidMaxLevel: {
      SkillDef156* skill = skill_at();
      if (skill == nullptr) break;
      std::uint32_t widest = 1;
      for (const Loadout156& loadout : candidate.loadouts)
        for (const Entry156& entry : loadout.entries)
          if (entry.skill_id == skill->id)
            widest = std::max(widest, entry.level);
      for (const SkillDef156& other : candidate.skills)
        if (other.prerequisite_id == skill->id)
          widest =
              std::max(widest, other.prerequisite_level);
      widest = std::min(widest, kMaxLevelCap156);
      skill->max_level = widest;
      action = "authored level cap " +
               std::to_string(widest) + " for " + skill->id +
               " (widest carried or required level, "
               "disclosed)";
      break;
    }
    case DiagnosticKind156::InvalidCooldown: {
      SkillDef156* skill = skill_at();
      if (skill == nullptr) break;
      skill->cooldown_ms = 0;
      action = "authored placeholder cooldown 0 ms for " +
               skill->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind156::InvalidCastTime: {
      SkillDef156* skill = skill_at();
      if (skill == nullptr) break;
      skill->cast_time_ms = 0;
      action = "authored placeholder cast time 0 ms for " +
               skill->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind156::InvalidCost: {
      SkillDef156* skill = skill_at();
      if (skill == nullptr) break;
      if (skill->cost_amount < 0) skill->cost_amount = 0;
      if (skill->cost_per_level < 0)
        skill->cost_per_level = 0;
      action = "authored placeholder zero cost for " +
               skill->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind156::CostResourceMismatch: {
      SkillDef156* skill = skill_at();
      if (skill == nullptr) break;
      skill->cost_resource = CostResource156::Mana;
      action = "authored placeholder cost resource mana "
               "for " +
               skill->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind156::InvalidRequiredLevel: {
      SkillDef156* skill = skill_at();
      if (skill == nullptr) break;
      skill->required_level = 1;
      action = "authored placeholder required level 1 "
               "for " +
               skill->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind156::UnknownPrerequisite:
    case DiagnosticKind156::SelfPrerequisite:
    case DiagnosticKind156::PrerequisiteCycle: {
      SkillDef156* skill = skill_at();
      if (skill == nullptr) break;
      action = "cleared prerequisite " +
               skill->prerequisite_id + " of " + skill->id +
               " (disclosed removal)";
      skill->prerequisite_id.clear();
      skill->prerequisite_level = 0;
      break;
    }
    case DiagnosticKind156::PrerequisiteLevelInvalid: {
      SkillDef156* skill = skill_at();
      if (skill == nullptr) break;
      if (skill->prerequisite_id.empty()) {
        skill->prerequisite_level = 0;
        action = "cleared stray prerequisite level of " +
                 skill->id + " (disclosed)";
      } else if (skill->prerequisite_level == 0) {
        skill->prerequisite_level = 1;
        action = "authored prerequisite level 1 for " +
                 skill->id + " (disclosed placeholder)";
      } else {
        const SkillDef156* prerequisite =
            candidate.find_skill(skill->prerequisite_id);
        if (prerequisite == nullptr ||
            prerequisite->max_level == 0)
          break;
        skill->prerequisite_level = prerequisite->max_level;
        action = "clamped prerequisite level of " +
                 skill->id + " to the prerequisite level "
                 "cap " +
                 std::to_string(skill->prerequisite_level) +
                 " (disclosed clamp)";
      }
      break;
    }
    case DiagnosticKind156::InvalidLoadoutLimits: {
      Loadout156* loadout = loadout_at();
      if (loadout == nullptr) break;
      if (loadout->character_level == 0) {
        std::uint32_t needed = 1;
        for (const Entry156& entry : loadout->entries) {
          const SkillDef156* skill =
              candidate.find_skill(entry.skill_id);
          if (skill != nullptr)
            needed =
                std::max(needed, skill->required_level);
        }
        loadout->character_level = needed;
      }
      if (loadout->slot_capacity == 0)
        loadout->slot_capacity =
            std::max<std::size_t>(1, loadout->entries.size());
      if (loadout->point_budget <= 0)
        loadout->point_budget = std::max<std::int64_t>(
            1, static_cast<std::int64_t>(
                   detail::points_spent156(*loadout)));
      action = "authored placeholder limits for " +
               loadout->id + " (character level " +
               std::to_string(loadout->character_level) +
               ", slot capacity " +
               std::to_string(loadout->slot_capacity) +
               ", point budget " +
               std::to_string(loadout->point_budget) +
               ", disclosed placeholders)";
      break;
    }
    case DiagnosticKind156::LoadoutCapacityExceeded: {
      Loadout156* loadout = loadout_at();
      if (loadout == nullptr) break;
      loadout->slot_capacity = loadout->entries.size();
      action = "raised authored slot capacity of " +
               loadout->id + " to " +
               std::to_string(loadout->slot_capacity) +
               " (disclosed)";
      break;
    }
    case DiagnosticKind156::PointBudgetExceeded: {
      Loadout156* loadout = loadout_at();
      if (loadout == nullptr) break;
      const auto over_budget = [&loadout]() {
        return detail::points_spent156(*loadout) >
               static_cast<std::uint64_t>(
                   loadout->point_budget);
      };
      std::uint64_t trimmed = 0;
      // Entries no other entry depends on trim
      // first, from the last entry backwards; then
      // the rest. Levels trim to one before an
      // entry is dropped.
      for (int pass = 0; pass < 2 && over_budget(); ++pass) {
        for (std::size_t j = loadout->entries.size();
             j > 0 && over_budget(); --j) {
          Entry156& entry = loadout->entries[j - 1];
          bool depended_on = false;
          for (const Entry156& other : loadout->entries) {
            const SkillDef156* other_skill =
                candidate.find_skill(other.skill_id);
            if (other_skill != nullptr &&
                other_skill->prerequisite_id ==
                    entry.skill_id)
              depended_on = true;
          }
          if ((pass == 0) == depended_on) continue;
          while (entry.level > 1 && over_budget()) {
            --entry.level;
            ++trimmed;
          }
        }
      }
      while (over_budget() && !loadout->entries.empty()) {
        trimmed += loadout->entries.back().level;
        loadout->entries.pop_back();
      }
      action = "trimmed " + std::to_string(trimmed) +
               " point(s) from " + loadout->id +
               " to fit its authored point budget "
               "(disclosed trim)";
      break;
    }
    case DiagnosticKind156::UnknownLoadoutSkill:
    case DiagnosticKind156::DuplicateLoadoutSkill: {
      Loadout156* loadout = loadout_at();
      if (loadout == nullptr ||
          first.sub_index >= loadout->entries.size())
        break;
      const Entry156 entry = loadout->entries[first.sub_index];
      loadout->entries.erase(
          loadout->entries.begin() +
          static_cast<std::ptrdiff_t>(first.sub_index));
      action = std::string("removed ") +
               (first.kind ==
                        DiagnosticKind156::
                            UnknownLoadoutSkill
                    ? "unknown-skill"
                    : "duplicate") +
               " entry " + entry.skill_id + " level " +
               std::to_string(entry.level) + " from " +
               loadout->id + " (disclosed removal)";
      break;
    }
    case DiagnosticKind156::EntryLevelInvalid: {
      Loadout156* loadout = loadout_at();
      if (loadout == nullptr ||
          first.sub_index >= loadout->entries.size())
        break;
      Entry156& entry = loadout->entries[first.sub_index];
      const SkillDef156* skill =
          candidate.find_skill(entry.skill_id);
      if (skill == nullptr) break;
      if (entry.level == 0) {
        const bool budget_fits =
            loadout->point_budget <= 0 ||
            detail::points_spent156(*loadout) + 1 <=
                static_cast<std::uint64_t>(
                    loadout->point_budget);
        if (budget_fits) {
          entry.level = 1;
          action = "authored entry level 1 for " +
                   entry.skill_id + " in " + loadout->id +
                   " (disclosed placeholder)";
        } else {
          const std::string skill_id = entry.skill_id;
          loadout->entries.erase(
              loadout->entries.begin() +
              static_cast<std::ptrdiff_t>(first.sub_index));
          action = "removed zero-level entry " + skill_id +
                   " from " + loadout->id +
                   " (disclosed removal; no point budget "
                   "to raise it)";
        }
      } else {
        // Clamping could strand a dependent entry
        // whose prerequisite level sits above the
        // cap; then the authored cap rises to the
        // carried level instead, disclosed.
        bool dependent_above_cap = false;
        for (const Entry156& other : loadout->entries) {
          const SkillDef156* other_skill =
              candidate.find_skill(other.skill_id);
          if (other_skill != nullptr &&
              other_skill->prerequisite_id ==
                  entry.skill_id &&
              other_skill->prerequisite_level >
                  skill->max_level)
            dependent_above_cap = true;
        }
        if (dependent_above_cap &&
            entry.level <= kMaxLevelCap156) {
          SkillDef156* edited =
              detail::mutable_skill156(&candidate,
                                       entry.skill_id);
          edited->max_level = entry.level;
          action = "raised authored level cap of " +
                   entry.skill_id + " to " +
                   std::to_string(entry.level) +
                   " (disclosed; a dependent entry "
                   "requires above the old cap)";
        } else {
          action = "clamped entry " + entry.skill_id +
                   " in " + loadout->id + " from level " +
                   std::to_string(entry.level) +
                   " to its level cap " +
                   std::to_string(skill->max_level) +
                   " (disclosed clamp)";
          entry.level = skill->max_level;
        }
      }
      break;
    }
    case DiagnosticKind156::PrerequisiteUnmet: {
      Loadout156* loadout = loadout_at();
      if (loadout == nullptr ||
          first.sub_index >= loadout->entries.size())
        break;
      const Entry156 dependent =
          loadout->entries[first.sub_index];
      const SkillDef156* skill =
          candidate.find_skill(dependent.skill_id);
      if (skill == nullptr) break;
      const SkillDef156* prerequisite =
          candidate.find_skill(skill->prerequisite_id);
      if (prerequisite == nullptr) break;
      const std::uint32_t held = detail::entry_level156(
          *loadout, skill->prerequisite_id);
      const std::uint32_t needed =
          skill->prerequisite_level;
      const std::uint64_t extra_points =
          needed > held ? needed - held : 0;
      const bool budget_fits =
          loadout->point_budget <= 0 ||
          detail::points_spent156(*loadout) + extra_points <=
              static_cast<std::uint64_t>(
                  loadout->point_budget);
      const bool capacity_fits =
          held > 0 ||
          (loadout->entries.size() <
               loadout->slot_capacity &&
           loadout->entries.size() <
               candidate.max_entries_per_loadout);
      const bool level_fits =
          prerequisite->max_level == 0 ||
          needed <= prerequisite->max_level;
      const bool character_fits =
          loadout->character_level == 0 ||
          prerequisite->required_level == 0 ||
          loadout->character_level >=
              prerequisite->required_level;
      bool own_prerequisite_fits = true;
      if (!prerequisite->prerequisite_id.empty() &&
          prerequisite->prerequisite_id !=
              prerequisite->id &&
          candidate.find_skill(
              prerequisite->prerequisite_id) != nullptr &&
          prerequisite->prerequisite_level > 0 &&
          detail::entry_level156(
              *loadout, prerequisite->prerequisite_id) <
              prerequisite->prerequisite_level)
        own_prerequisite_fits = false;
      if (budget_fits && capacity_fits && level_fits &&
          character_fits && own_prerequisite_fits) {
        if (held > 0) {
          for (Entry156& entry : loadout->entries)
            if (entry.skill_id == skill->prerequisite_id) {
              entry.level = needed;
              break;
            }
          action = "raised prerequisite entry " +
                   skill->prerequisite_id + " in " +
                   loadout->id + " to level " +
                   std::to_string(needed) + " for " +
                   dependent.skill_id + " (disclosed)";
        } else {
          loadout->entries.push_back(make_entry156(
              skill->prerequisite_id, needed));
          action = "added prerequisite entry " +
                   skill->prerequisite_id + " level " +
                   std::to_string(needed) + " to " +
                   loadout->id + " for " +
                   dependent.skill_id + " (disclosed)";
        }
      } else {
        loadout->entries.erase(
            loadout->entries.begin() +
            static_cast<std::ptrdiff_t>(first.sub_index));
        action = "removed dependent entry " +
                 dependent.skill_id + " from " +
                 loadout->id +
                 " (disclosed removal; prerequisite " +
                 skill->prerequisite_id +
                 " does not fit the loadout)";
      }
      break;
    }
    case DiagnosticKind156::RequiredLevelUnmet: {
      Loadout156* loadout = loadout_at();
      if (loadout == nullptr ||
          first.sub_index >= loadout->entries.size())
        break;
      const Entry156 entry = loadout->entries[first.sub_index];
      const SkillDef156* skill =
          candidate.find_skill(entry.skill_id);
      if (skill == nullptr) break;
      loadout->character_level = skill->required_level;
      action = "raised authored character level of " +
               loadout->id + " to " +
               std::to_string(skill->required_level) +
               " for " + entry.skill_id + " (disclosed)";
      break;
    }
  }
  if (action.empty())
    return detail::err156("HealRefused", first.detail);
  const std::string error = validate_state156(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count156(candidate) >= diagnostics.size())
    return detail::err156(
        "HealNotReducing",
        first.detail + ":before=" +
            std::to_string(diagnostics.size()) + ":after=" +
            std::to_string(diagnostic_count156(candidate)));
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(
                  diagnostic_kind_name156(first.kind)) +
              ": " + action;
  return "";
}

// ---- Honest-gap claims -----------------------------
inline std::string claim_runtime_casting156() {
  return detail::err156(
      "RuntimeCastingNotDone",
      "authored_data_only:no_skill_cast:no_cooldown_"
      "started:no_resource_spent:no_world_touched");
}
inline std::string claim_persistence156() {
  return detail::err156(
      "PersistenceNotDone",
      "serialize156=canonical_in_memory_text:not_a_saved_"
      "format");
}
inline std::string claim_real_window156() {
  return detail::err156(
      "RealWindowNotVerified",
      "headless_imgui_only:real_click=NOT_VERIFIED:gpu="
      "NOT_VERIFIED");
}

inline std::string describe156(const State156& state) {
  const Summary156 summary = summary156(state);
  std::string out = "skill156";
  out += " skills=" + std::to_string(summary.skill_count);
  out += " distinct_skills=" +
         std::to_string(summary.distinct_skill_count);
  out += " loadouts=" +
         std::to_string(summary.loadout_count);
  out += " distinct_loadouts=" +
         std::to_string(summary.distinct_loadout_count);
  out += " entries=" + std::to_string(summary.entry_count);
  out += " points=" + std::to_string(summary.points_spent);
  out += " total_cost=" + std::to_string(summary.total_cost);
  out += " longest_cooldown_ms=" +
         std::to_string(summary.longest_cooldown_ms);
  out += " withheld_loadouts=" +
         std::to_string(summary.withheld_loadout_count);
  out += " diagnostics=" +
         std::to_string(summary.diagnostic_count);
  out += " summary=" + summary.status;
  out += " capacity=" + std::to_string(state.capacity);
  out += " authored_only=";
  out += state.authored_only ? "true" : "false";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " runtime_casting=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
struct Probe156 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t skill_count = 0;
  std::size_t loadout_count = 0;
  std::size_t entry_count = 0;
  std::uint64_t points_spent = 0;
  std::int64_t total_cost = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  Summary156 summary;
  std::vector<SkillRow156> skill_rows;
  std::vector<EntryRow156> entry_rows;
  std::vector<Diagnostic156> diagnostics;
};

struct SectionResult156 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t skill_rows_shown = 0;
  std::size_t entry_rows_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t point_bars_shown = 0;
};

namespace detail {
inline void apply_edit156(State156* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline void status_text156(const std::string& status) {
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
inline std::string unique_skill_id156(const State156& state,
                                      const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_skill(buf) == nullptr) return buf;
  }
}
inline std::string unique_loadout_id156(
    const State156& state, const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_loadout(buf) == nullptr) return buf;
  }
}
}  // namespace detail

inline SectionResult156 render_section156(
    State156* state, Probe156* probe = nullptr) {
  SectionResult156 result;
  Probe156 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe156();
  if (state == nullptr) {
    result.error =
        detail::err156("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Skills / abilities (156)";

  ImGui::Separator();
  ImGui::TextUnformatted("Skills / abilities (156)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Quest / Dialogue; authored_only, "
      "runtime casting NOT_DONE, real window "
      "NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##156"))
    detail::apply_edit156(
        state, load_demo156(state),
        "loaded authored demo (5 skill definitions, 3 "
        "loadout rows, 2 distinct, 5 named "
        "diagnostics; authored data only, nothing is "
        "cast)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##156"))
    detail::apply_edit156(state, clear156(state),
                          "cleared to no skills or "
                          "loadouts");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##156")) {
    std::string healed;
    const std::string error = heal_first156(state, &healed);
    detail::apply_edit156(
        state, error,
        "healed " + healed +
            " (placeholders are disclosed)");
  }
  if (ImGui::SmallButton("Add Skill##156")) {
    const std::string id =
        detail::unique_skill_id156(*state, "skill");
    detail::apply_edit156(
        state,
        add_skill156(state,
                     make_skill156(
                         id, id, Category156::Utility,
                         "Authored skill description.", 5,
                         5000, 0, CostResource156::Mana, 10,
                         1, 1, "", 0)),
        "added skill definition " + id);
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Loadout##156")) {
    const std::string id =
        detail::unique_loadout_id156(*state, "loadout");
    detail::apply_edit156(
        state,
        add_loadout156(state,
                       make_loadout156(id, id, 1, 8, 20)),
        "added loadout " + id);
  }

  const std::vector<SkillRow156> skill_rows =
      skill_rows156(*state);
  const std::vector<EntryRow156> entry_rows =
      entry_rows156(*state);
  const std::vector<Diagnostic156> diagnostics =
      diagnostics156(*state);
  const Summary156 summary = summary156(*state);
  probe->skill_rows = skill_rows;
  probe->entry_rows = entry_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->skill_count = summary.skill_count;
  probe->loadout_count = summary.loadout_count;
  probe->entry_count = summary.entry_count;
  probe->points_spent = summary.points_spent;
  probe->total_cost = summary.total_cost;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu skill definitions (%zu distinct), %zu "
      "loadouts (%zu distinct, %zu entries, %llu "
      "points, known cost %lld, longest cooldown "
      "%lld ms, %zu withheld), capacity %zu, %zu "
      "diagnostics (%zu definition, %zu prerequisite, "
      "%zu entry, %zu capacity), summary %s",
      summary.skill_count, summary.distinct_skill_count,
      summary.loadout_count,
      summary.distinct_loadout_count, summary.entry_count,
      static_cast<unsigned long long>(summary.points_spent),
      static_cast<long long>(summary.total_cost),
      static_cast<long long>(summary.longest_cooldown_ms),
      summary.withheld_loadout_count, state->capacity,
      summary.diagnostic_count, summary.definition_count,
      summary.prerequisite_count,
      summary.entry_diagnostic_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Point bars: one per loadout row; the fill is
  // the authored point spend against the authored
  // point budget. Withheld rows are grey and
  // named, never shown as a share.
  if (!state->loadouts.empty()) {
    const float label_w = 360.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h *
            static_cast<float>(state->loadouts.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##skill156_points", ImVec2(0.0f, canvas_h),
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
                    "loadout (entries, character level)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "points spent / authored point budget");
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->loadouts.size();
           ++i) {
        const Loadout156& loadout = state->loadouts[i];
        const bool duplicate =
            !seen.insert(loadout.id).second;
        const LoadoutEvaluation156 evaluation =
            evaluate_loadout156(*state, loadout.id);
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        char label[320];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu entries, character level %u)",
            loadout.id.c_str(), loadout.entries.size(),
            loadout.character_level);
        draw->AddText(
            ImVec2(origin.x + 4.0f, y + 7.0f),
            IM_COL32(215, 218, 226, 255), label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w,
                             y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.point_budget > 0) {
          const float fraction = std::min(
              1.0f,
              static_cast<float>(evaluation.points_spent) /
                  static_cast<float>(
                      evaluation.point_budget));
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
          note_text = "withheld: DuplicateLoadoutId";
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
              std::to_string(evaluation.points_spent) +
              " / " +
              std::to_string(evaluation.point_budget) +
              " points, cost " +
              std::to_string(evaluation.total_cost) +
              ", longest cooldown " +
              std::to_string(
                  evaluation.longest_cooldown_ms) +
              " ms";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s",
                      note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.point_bars_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Point bars: authored rows only; withheld "
        "loadouts are grey and named, no skill is "
        "cast and no resource is spent.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic156& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!skill_rows.empty() &&
      ImGui::BeginTable("##skill156_skills", 8,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Skill", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Category", ImGuiTableColumnFlags_WidthFixed,
        110.0f);
    ImGui::TableSetupColumn(
        "Cap", ImGuiTableColumnFlags_WidthFixed, 60.0f);
    ImGui::TableSetupColumn(
        "Cooldown", ImGuiTableColumnFlags_WidthFixed,
        110.0f);
    ImGui::TableSetupColumn(
        "Cost", ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn(
        "Requires", ImGuiTableColumnFlags_WidthFixed,
        190.0f);
    ImGui::TableSetupColumn(
        "Carried", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const SkillRow156& row : skill_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.skill_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.category.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%u", row.max_level);
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%lld/%lld ms",
                  static_cast<long long>(row.cooldown_ms),
                  static_cast<long long>(row.cast_time_ms));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%s %lld+%lld/level",
                  row.cost_resource.c_str(),
                  static_cast<long long>(row.cost_amount),
                  static_cast<long long>(
                      row.cost_per_level));
      ImGui::TableSetColumnIndex(5);
      if (row.prerequisite_id.empty()) {
        ImGui::Text("level %u", row.required_level);
      } else {
        ImGui::Text("level %u, %s %u", row.required_level,
                    row.prerequisite_id.c_str(),
                    row.prerequisite_level);
      }
      ImGui::TableSetColumnIndex(6);
      ImGui::Text("%llu",
                  static_cast<unsigned long long>(
                      row.carried_entries));
      ImGui::TableSetColumnIndex(7);
      detail::status_text156(row.status);
      ++result.skill_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!entry_rows.empty() &&
      ImGui::BeginTable("##skill156_entries", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Loadout", ImGuiTableColumnFlags_WidthFixed,
        170.0f);
    ImGui::TableSetupColumn(
        "Entry", ImGuiTableColumnFlags_WidthFixed, 60.0f);
    ImGui::TableSetupColumn(
        "Skill", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Level", ImGuiTableColumnFlags_WidthFixed, 110.0f);
    ImGui::TableSetupColumn(
        "Cooldown", ImGuiTableColumnFlags_WidthFixed,
        110.0f);
    ImGui::TableSetupColumn(
        "Cost", ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const EntryRow156& row : entry_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.loadout_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::Text("%zu", row.entry_index);
      ImGui::TableSetColumnIndex(2);
      ImGui::TextUnformatted(row.skill_id.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%u/%u", row.level, row.max_level);
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld ms",
                  static_cast<long long>(row.cooldown_ms));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%s %lld", row.cost_resource.c_str(),
                  static_cast<long long>(row.cost_at_level));
      ImGui::TableSetColumnIndex(6);
      detail::status_text156(row.status);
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
  probe->footer = describe156(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::skill156
