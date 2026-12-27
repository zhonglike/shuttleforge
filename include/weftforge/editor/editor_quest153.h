#pragma once

// Shuttleforge editor, 153rd cut B group
// (2026-12-27): quest / objective system upgrade,
// mounted as a section of the existing Quest /
// Dialogue panel (panels79 draw_quest over
// quest64), not a new panel: registry stays 68,
// the editor i18n table stays 114 entries and the
// CJK atlas merge stays 359 (English section copy,
// ripple zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over quest64 (quest rows with
// reach/collect/kill/dialogue/interact objectives,
// prerequisites and rewards, dialogue trees):
//   - quest definitions with id / name /
//     description, reward points and authored
//     accepted / failed flags; the quest state
//     itself (locked / available / active /
//     completed / failed) is never authored, it is
//     a pure function of the prerequisite chain,
//     the flags and objective progress;
//   - objective conditions of four kinds: count
//     (current >= target count), threshold (a
//     value at or above a threshold), boolean (a
//     flag) and reach (a place reached flag), each
//     required or optional; optional objectives
//     never gate completion or progress;
//   - a prerequisite quest chain: a quest is
//     locked while any prerequisite is not
//     completed, available once the chain behind
//     it is completed, active once accepted,
//     completed once accepted with every required
//     objective done, failed once accepted and
//     marked failed. Chain depth and the blocking
//     prerequisites are pure functions too;
//   - progress as a pure function: mean required
//     objective fraction in basis points, withheld
//     by name (never 0 or 100 percent) when the
//     quest carries a progress-affecting
//     diagnostic -- duplicate identity, dangling /
//     self / cyclic prerequisite, empty objectives,
//     invalid threshold or progress, missing
//     objective target, duplicate objective;
//   - diagnostics, not structural invalidity
//     (mixer149 paradigm): duplicate quest id,
//     dangling / self / cyclic / duplicate
//     prerequisite, empty objectives (or none
//     required), duplicate objective id or
//     condition, empty quest text, empty objective
//     label, missing objective target, invalid
//     threshold, invalid progress, invalid reward
//     points, authored state conflicts (failed
//     before accepted, failed but complete,
//     accepted before its prerequisites), chain
//     depth over the authored limit and capacity
//     exceeded. Each is named and can be healed
//     one at a time, strictly reducing the count,
//     until summary ok; placeholder heals are
//     disclosed as authored placeholders;
//   - every edit transactional: the candidate is
//     validated whole and refused by name if it
//     would create a diagnostic that was not there
//     before; a refusal leaves the state
//     byte-identical (serialize153). Pre-existing
//     diagnostics never block unrelated heals, and
//     renaming a quest id rewrites every
//     prerequisite reference in the same
//     transaction;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings /
//     count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: quest execution NOT_DONE (nothing
// here runs a quest, grants a reward or touches a
// game world; progress is authored data evaluated
// by pure functions), reward grant NOT_DONE (no
// inventory or economy is contacted), persistence
// NOT_DONE (serialize153 is canonical in-memory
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

namespace wf::editor::quest153 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInQuestPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kQuestExecutionDone = false;
inline constexpr bool kRewardGrantDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredQuestsOnly = true;
inline constexpr std::size_t kAppPanelCount153 = 68;
inline constexpr std::size_t kI18nEntryCount153 = 114;
inline constexpr std::size_t kCjkMergeCount153 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxQuests153 = 256;
inline constexpr std::size_t kMaxObjectives153 = 64;
inline constexpr std::size_t kMaxPrerequisites153 = 32;
inline constexpr std::size_t kMaxIdLength153 = 64;
inline constexpr std::size_t kMaxTextLength153 = 256;
inline constexpr std::size_t kMaxLabelLength153 = 128;
inline constexpr std::int64_t kMaxTargetValue153 =
    1000000000LL;
inline constexpr std::int64_t kMaxProgressValue153 =
    1000000000LL;
inline constexpr int kMaxRewardPoints153 = 100000;

enum class ObjectiveKind153 {
  Count,
  Threshold,
  Boolean,
  Reach,
};

inline const char* objective_kind_name153(
    ObjectiveKind153 kind) {
  switch (kind) {
    case ObjectiveKind153::Count: return "count";
    case ObjectiveKind153::Threshold: return "threshold";
    case ObjectiveKind153::Boolean: return "boolean";
    case ObjectiveKind153::Reach: return "reach";
  }
  return "count";
}

enum class QuestState153 {
  Locked,
  Available,
  Active,
  Completed,
  Failed,
};

inline const char* quest_state_name153(
    QuestState153 state) {
  switch (state) {
    case QuestState153::Locked: return "locked";
    case QuestState153::Available: return "available";
    case QuestState153::Active: return "active";
    case QuestState153::Completed: return "completed";
    case QuestState153::Failed: return "failed";
  }
  return "locked";
}

enum class DiagnosticKind153 {
  DuplicateQuestId,
  DanglingPrerequisite,
  SelfPrerequisite,
  CyclicPrerequisite,
  DuplicatePrerequisite,
  EmptyObjectives,
  DuplicateObjectiveId,
  DuplicateObjectiveCondition,
  EmptyQuestText,
  EmptyObjectiveLabel,
  MissingObjectiveTarget,
  InvalidThreshold,
  InvalidProgress,
  InvalidRewardPoints,
  StateConflict,
  ChainDepthExceeded,
  CapacityExceeded,
};

inline const char* diagnostic_kind_name153(
    DiagnosticKind153 kind) {
  switch (kind) {
    case DiagnosticKind153::DuplicateQuestId:
      return "DuplicateQuestId";
    case DiagnosticKind153::DanglingPrerequisite:
      return "DanglingPrerequisite";
    case DiagnosticKind153::SelfPrerequisite:
      return "SelfPrerequisite";
    case DiagnosticKind153::CyclicPrerequisite:
      return "CyclicPrerequisite";
    case DiagnosticKind153::DuplicatePrerequisite:
      return "DuplicatePrerequisite";
    case DiagnosticKind153::EmptyObjectives:
      return "EmptyObjectives";
    case DiagnosticKind153::DuplicateObjectiveId:
      return "DuplicateObjectiveId";
    case DiagnosticKind153::DuplicateObjectiveCondition:
      return "DuplicateObjectiveCondition";
    case DiagnosticKind153::EmptyQuestText:
      return "EmptyQuestText";
    case DiagnosticKind153::EmptyObjectiveLabel:
      return "EmptyObjectiveLabel";
    case DiagnosticKind153::MissingObjectiveTarget:
      return "MissingObjectiveTarget";
    case DiagnosticKind153::InvalidThreshold:
      return "InvalidThreshold";
    case DiagnosticKind153::InvalidProgress:
      return "InvalidProgress";
    case DiagnosticKind153::InvalidRewardPoints:
      return "InvalidRewardPoints";
    case DiagnosticKind153::StateConflict:
      return "StateConflict";
    case DiagnosticKind153::ChainDepthExceeded:
      return "ChainDepthExceeded";
    case DiagnosticKind153::CapacityExceeded:
      return "CapacityExceeded";
  }
  return "UnknownDiagnostic";
}

namespace detail {
inline std::string err153(const char* name,
                          const std::string& ctx) {
  return std::string("Quest153") + name + ":" + ctx;
}
// Quest / objective / target id: [a-z][a-z0-9_]*
// within the length cap.
inline bool valid_id153(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength153)
    return false;
  if (id.front() < 'a' || id.front() > 'z') return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
  }
  return true;
}
inline bool blank153(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free153(const std::string& text) {
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (byte < 0x20 || byte == 0x7f) return false;
  }
  return true;
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Objective153 {
  std::string id;
  ObjectiveKind153 kind = ObjectiveKind153::Count;
  // What the condition watches: an item / enemy /
  // stat / flag / place id. Empty is a named
  // MissingObjectiveTarget diagnostic, never
  // silently treated as satisfied.
  std::string target_id;
  std::string label;
  // Count: required count. Threshold: value to
  // reach. Boolean / reach: must stay 1.
  std::int64_t target_value = 1;
  // Count / threshold: authored current value.
  // Boolean / reach: must stay 0 (flag carries it).
  std::int64_t current_value = 0;
  bool flag = false;  // boolean / reach conditions
  bool optional = false;
  bool operator==(const Objective153& o) const {
    return id == o.id && kind == o.kind &&
           target_id == o.target_id && label == o.label &&
           target_value == o.target_value &&
           current_value == o.current_value &&
           flag == o.flag && optional == o.optional;
  }
};

inline bool objective_done153(const Objective153& objective) {
  switch (objective.kind) {
    case ObjectiveKind153::Count:
    case ObjectiveKind153::Threshold:
      return objective.target_value > 0 &&
             objective.current_value >=
                 objective.target_value;
    case ObjectiveKind153::Boolean:
    case ObjectiveKind153::Reach:
      return objective.flag;
  }
  return false;
}

// Objective fraction in basis points, clamped to
// 0..10000. Only meaningful for a valid objective;
// quest progress withholds instead of calling this
// on an invalid one.
inline int objective_fraction_bp153(
    const Objective153& objective) {
  switch (objective.kind) {
    case ObjectiveKind153::Count:
    case ObjectiveKind153::Threshold: {
      if (objective.target_value <= 0) return 0;
      const std::int64_t clamped = std::clamp<std::int64_t>(
          objective.current_value, 0,
          objective.target_value);
      return static_cast<int>(clamped * 10000 /
                              objective.target_value);
    }
    case ObjectiveKind153::Boolean:
    case ObjectiveKind153::Reach:
      return objective.flag ? 10000 : 0;
  }
  return 0;
}

struct Quest153 {
  std::string id;
  std::string name;
  std::string description;
  std::vector<Objective153> objectives;
  // Prerequisite quest ids: the chain behind this
  // quest. All must be completed before this quest
  // leaves locked.
  std::vector<std::string> prerequisites;
  // Authored flags only; the quest state itself is
  // derived (see evaluate_quest153).
  bool accepted = false;
  bool failed = false;
  int reward_points = 0;
  bool operator==(const Quest153& o) const {
    return id == o.id && name == o.name &&
           description == o.description &&
           objectives == o.objectives &&
           prerequisites == o.prerequisites &&
           accepted == o.accepted && failed == o.failed &&
           reward_points == o.reward_points;
  }
};

struct State153 {
  std::size_t capacity = 16;
  std::size_t max_objectives_per_quest = 16;
  std::size_t max_prerequisites_per_quest = 8;
  std::size_t max_chain_depth = 16;
  std::vector<Quest153> quests;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateQuestId diagnostic, never silently
  // used.
  const Quest153* find_quest(const std::string& id) const {
    for (const Quest153& quest : quests)
      if (quest.id == id) return &quest;
    return nullptr;
  }
  bool operator==(const State153& o) const {
    return capacity == o.capacity &&
           max_objectives_per_quest ==
               o.max_objectives_per_quest &&
           max_prerequisites_per_quest ==
               o.max_prerequisites_per_quest &&
           max_chain_depth == o.max_chain_depth &&
           quests == o.quests &&
           authored_only == o.authored_only;
  }
};

inline State153 make_default_state153() { return State153(); }

inline Objective153 make_objective153(
    const std::string& id, ObjectiveKind153 kind,
    const std::string& target_id, const std::string& label,
    std::int64_t target_value, std::int64_t current_value,
    bool flag, bool optional) {
  Objective153 objective;
  objective.id = id;
  objective.kind = kind;
  objective.target_id = target_id;
  objective.label = label;
  objective.target_value = target_value;
  objective.current_value = current_value;
  objective.flag = flag;
  objective.optional = optional;
  return objective;
}

inline Quest153 make_quest153(
    const std::string& id, const std::string& name,
    const std::string& description, int reward_points) {
  Quest153 quest;
  quest.id = id;
  quest.name = name;
  quest.description = description;
  quest.reward_points = reward_points;
  return quest;
}

// Structural validation only. Duplicate ids,
// dangling / cyclic prerequisites, empty
// objectives, invalid thresholds and friends are
// diagnostics (below), not structural invalidity,
// so a diagnostic state still validates and
// round-trips.
inline std::string validate_state153(const State153& state) {
  if (!state.authored_only)
    return detail::err153("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxQuests153)
    return detail::err153(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_objectives_per_quest < 1 ||
      state.max_objectives_per_quest > kMaxObjectives153)
    return detail::err153(
        "MaxObjectivesInvalid",
        "max_objectives_per_quest=" +
            std::to_string(state.max_objectives_per_quest));
  if (state.max_prerequisites_per_quest >
      kMaxPrerequisites153)
    return detail::err153(
        "MaxPrerequisitesInvalid",
        "max_prerequisites_per_quest=" +
            std::to_string(
                state.max_prerequisites_per_quest));
  if (state.max_chain_depth > kMaxQuests153)
    return detail::err153(
        "MaxChainDepthInvalid",
        "max_chain_depth=" +
            std::to_string(state.max_chain_depth));
  if (state.quests.size() > kMaxQuests153)
    return detail::err153(
        "QuestCountOverCap",
        "count=" + std::to_string(state.quests.size()));
  for (const Quest153& quest : state.quests) {
    if (!detail::valid_id153(quest.id))
      return detail::err153("QuestIdInvalid",
                            "id=" + quest.id);
    if (quest.name.size() > kMaxTextLength153 ||
        !detail::control_free153(quest.name))
      return detail::err153("QuestNameInvalid",
                            "id=" + quest.id);
    if (quest.description.size() > kMaxTextLength153 ||
        !detail::control_free153(quest.description))
      return detail::err153("QuestDescriptionInvalid",
                            "id=" + quest.id);
    if (quest.reward_points < -1000000 ||
        quest.reward_points > 1000000)
      return detail::err153(
          "RewardPointsInvalid",
          "id=" + quest.id + ":reward_points=" +
              std::to_string(quest.reward_points));
    if (quest.objectives.size() > kMaxObjectives153)
      return detail::err153(
          "ObjectiveCountOverCap",
          "id=" + quest.id + ":count=" +
              std::to_string(quest.objectives.size()));
    if (quest.prerequisites.size() > kMaxPrerequisites153)
      return detail::err153(
          "PrerequisiteCountOverCap",
          "id=" + quest.id + ":count=" +
              std::to_string(quest.prerequisites.size()));
    for (const std::string& prerequisite :
         quest.prerequisites) {
      if (!detail::valid_id153(prerequisite))
        return detail::err153(
            "PrerequisiteIdInvalid",
            "id=" + quest.id +
                ":prerequisite=" + prerequisite);
    }
    for (const Objective153& objective : quest.objectives) {
      if (!detail::valid_id153(objective.id))
        return detail::err153(
            "ObjectiveIdInvalid",
            "id=" + quest.id +
                ":objective=" + objective.id);
      if (!objective.target_id.empty() &&
          !detail::valid_id153(objective.target_id))
        return detail::err153(
            "ObjectiveTargetInvalid",
            "id=" + quest.id +
                ":objective=" + objective.id +
                ":target=" + objective.target_id);
      if (objective.label.size() > kMaxLabelLength153 ||
          !detail::control_free153(objective.label))
        return detail::err153(
            "ObjectiveLabelInvalid",
            "id=" + quest.id +
                ":objective=" + objective.id);
      if (objective.target_value < -1000000000000LL ||
          objective.target_value > 1000000000000LL)
        return detail::err153(
            "ObjectiveTargetValueInvalid",
            "id=" + quest.id +
                ":objective=" + objective.id);
      if (objective.current_value < -1000000000000LL ||
          objective.current_value > 1000000000000LL)
        return detail::err153(
            "ObjectiveCurrentValueInvalid",
            "id=" + quest.id +
                ":objective=" + objective.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic153 {
  DiagnosticKind153 kind =
      DiagnosticKind153::DuplicateQuestId;
  std::string subject;    // quest id (or "table")
  std::string reference;  // defect field / id named
  std::size_t index = 0;      // quest row index
  std::size_t sub_index = 0;  // objective / prereq row
  std::string detail;         // full named line
};

namespace detail {
inline Diagnostic153 make_diagnostic153(
    DiagnosticKind153 kind, const std::string& subject,
    const std::string& reference, std::size_t index,
    std::size_t sub_index, const std::string& extra) {
  Diagnostic153 diagnostic;
  diagnostic.kind = kind;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err153(diagnostic_kind_name153(kind),
             "quest=" + subject +
                 (reference.empty()
                      ? std::string()
                      : ":field=" + reference) +
                 (extra.empty() ? std::string()
                                : ":" + extra));
  return diagnostic;
}
inline std::size_t count_id153(const State153& state,
                               const std::string& id) {
  std::size_t count = 0;
  for (const Quest153& quest : state.quests)
    if (quest.id == id) ++count;
  return count;
}
inline bool required_objectives_done153(
    const Quest153& quest) {
  bool any_required = false;
  for (const Objective153& objective : quest.objectives) {
    if (objective.optional) continue;
    any_required = true;
    if (!objective_done153(objective)) return false;
  }
  return any_required;
}
// Derived quest state, pure over authored data.
// The visiting set makes prerequisite cycles read
// as locked instead of recursing forever.
inline QuestState153 derived_state153(
    const State153& state, const std::string& id,
    std::set<std::string>* visiting) {
  const Quest153* quest = state.find_quest(id);
  if (quest == nullptr) return QuestState153::Locked;
  if (quest->failed && quest->accepted)
    return QuestState153::Failed;
  visiting->insert(id);
  bool blocked = false;
  for (const std::string& prerequisite :
       quest->prerequisites) {
    if (prerequisite == id ||
        state.find_quest(prerequisite) == nullptr ||
        visiting->count(prerequisite) != 0 ||
        derived_state153(state, prerequisite, visiting) !=
            QuestState153::Completed) {
      blocked = true;
      break;
    }
  }
  visiting->erase(id);
  if (blocked) return QuestState153::Locked;
  if (!quest->accepted) return QuestState153::Available;
  if (required_objectives_done153(*quest))
    return QuestState153::Completed;
  return QuestState153::Active;
}
inline QuestState153 derived_state153(
    const State153& state, const std::string& id) {
  std::set<std::string> visiting;
  return derived_state153(state, id, &visiting);
}
// Chain depth: 0 with no prerequisites, else one
// plus the deepest prerequisite. False when the
// ancestry is not clean (dangling, self or cyclic
// prerequisite), so no depth is invented.
inline bool chain_depth153(const State153& state,
                           const std::string& id,
                           std::set<std::string>* visiting,
                           int* depth) {
  const Quest153* quest = state.find_quest(id);
  if (quest == nullptr) return false;
  visiting->insert(id);
  int deepest = -1;
  for (const std::string& prerequisite :
       quest->prerequisites) {
    int sub_depth = 0;
    if (prerequisite == id ||
        visiting->count(prerequisite) != 0 ||
        !chain_depth153(state, prerequisite, visiting,
                        &sub_depth)) {
      visiting->erase(id);
      return false;
    }
    deepest = std::max(deepest, sub_depth);
  }
  visiting->erase(id);
  *depth = deepest + 1;
  return true;
}
inline bool chain_depth153(const State153& state,
                           const std::string& id,
                           int* depth) {
  std::set<std::string> visiting;
  return chain_depth153(state, id, &visiting, depth);
}
// Reachability over prerequisite edges between
// distinct quest ids (self edges excluded; a
// self prerequisite is its own diagnostic).
inline bool reaches153(const State153& state,
                       const std::string& from,
                       const std::string& to) {
  std::set<std::string> seen;
  std::vector<std::string> stack;
  stack.push_back(from);
  while (!stack.empty()) {
    const std::string at = stack.back();
    stack.pop_back();
    if (!seen.insert(at).second) continue;
    const Quest153* quest = state.find_quest(at);
    if (quest == nullptr) continue;
    for (const std::string& prerequisite :
         quest->prerequisites) {
      if (prerequisite == at) continue;
      if (prerequisite == to) return true;
      if (state.find_quest(prerequisite) != nullptr)
        stack.push_back(prerequisite);
    }
  }
  return false;
}
// The strongly connected prerequisite group of a
// quest when it sits on a cycle of length above
// one; empty otherwise.
inline std::vector<std::string> cycle_group153(
    const State153& state, const std::string& id) {
  std::vector<std::string> group;
  const Quest153* quest = state.find_quest(id);
  if (quest == nullptr) return group;
  bool on_cycle = false;
  for (const std::string& prerequisite :
       quest->prerequisites) {
    if (prerequisite != id &&
        state.find_quest(prerequisite) != nullptr &&
        reaches153(state, prerequisite, id))
      on_cycle = true;
  }
  if (!on_cycle) return group;
  std::set<std::string> seen;
  for (const Quest153& row : state.quests) {
    if (!seen.insert(row.id).second) continue;
    if (row.id == id ||
        (reaches153(state, id, row.id) &&
         reaches153(state, row.id, id)))
      group.push_back(row.id);
  }
  return group;
}
inline bool threshold_invalid153(
    const Objective153& objective) {
  switch (objective.kind) {
    case ObjectiveKind153::Count:
    case ObjectiveKind153::Threshold:
      return objective.target_value <= 0 ||
             objective.target_value > kMaxTargetValue153;
    case ObjectiveKind153::Boolean:
    case ObjectiveKind153::Reach:
      return objective.target_value != 1;
  }
  return true;
}
inline bool progress_invalid153(
    const Objective153& objective) {
  switch (objective.kind) {
    case ObjectiveKind153::Count:
    case ObjectiveKind153::Threshold:
      return objective.current_value < 0 ||
             objective.current_value >
                 kMaxProgressValue153;
    case ObjectiveKind153::Boolean:
    case ObjectiveKind153::Reach:
      return objective.current_value != 0;
  }
  return true;
}
}  // namespace detail

inline std::vector<Diagnostic153> diagnostics153(
    const State153& state) {
  std::vector<Diagnostic153> out;
  if (state.quests.size() > state.capacity) {
    out.push_back(detail::make_diagnostic153(
        DiagnosticKind153::CapacityExceeded, "table",
        "capacity", state.quests.size(), 0,
        "quests=" + std::to_string(state.quests.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.quests.size(); ++i) {
    const Quest153& quest = state.quests[i];
    if (!seen.insert(quest.id).second) {
      out.push_back(detail::make_diagnostic153(
          DiagnosticKind153::DuplicateQuestId, quest.id,
          "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (quest.objectives.size() >
        state.max_objectives_per_quest) {
      out.push_back(detail::make_diagnostic153(
          DiagnosticKind153::CapacityExceeded, quest.id,
          "objectives", i, 0,
          "objectives=" +
              std::to_string(quest.objectives.size()) +
              ":max_objectives_per_quest=" +
              std::to_string(
                  state.max_objectives_per_quest)));
    }
    if (quest.prerequisites.size() >
        state.max_prerequisites_per_quest) {
      out.push_back(detail::make_diagnostic153(
          DiagnosticKind153::CapacityExceeded, quest.id,
          "prerequisites", i, 0,
          "prerequisites=" +
              std::to_string(quest.prerequisites.size()) +
              ":max_prerequisites_per_quest=" +
              std::to_string(
                  state.max_prerequisites_per_quest)));
    }
    if (detail::blank153(quest.name)) {
      out.push_back(detail::make_diagnostic153(
          DiagnosticKind153::EmptyQuestText, quest.id,
          "name", i, 0, "name=empty"));
    }
    if (detail::blank153(quest.description)) {
      out.push_back(detail::make_diagnostic153(
          DiagnosticKind153::EmptyQuestText, quest.id,
          "description", i, 0, "description=empty"));
    }
    if (quest.reward_points < 0 ||
        quest.reward_points > kMaxRewardPoints153) {
      out.push_back(detail::make_diagnostic153(
          DiagnosticKind153::InvalidRewardPoints, quest.id,
          "reward_points", i, 0,
          "reward_points=" +
              std::to_string(quest.reward_points)));
    }
    bool any_required = false;
    for (const Objective153& objective : quest.objectives)
      if (!objective.optional) any_required = true;
    if (quest.objectives.empty()) {
      out.push_back(detail::make_diagnostic153(
          DiagnosticKind153::EmptyObjectives, quest.id,
          "objectives", i, 0, "objectives=0"));
    } else if (!any_required) {
      out.push_back(detail::make_diagnostic153(
          DiagnosticKind153::EmptyObjectives, quest.id,
          "required_objectives", i, 0,
          "required_objectives=0"));
    }
    std::set<std::string> objective_ids;
    std::set<std::string> conditions;
    for (std::size_t j = 0; j < quest.objectives.size();
         ++j) {
      const Objective153& objective = quest.objectives[j];
      if (!objective_ids.insert(objective.id).second) {
        out.push_back(detail::make_diagnostic153(
            DiagnosticKind153::DuplicateObjectiveId,
            quest.id, objective.id, i, j,
            "objective_row=" + std::to_string(j)));
      }
      if (!objective.target_id.empty()) {
        const std::string condition =
            std::string(
                objective_kind_name153(objective.kind)) +
            "|" + objective.target_id;
        if (!conditions.insert(condition).second) {
          out.push_back(detail::make_diagnostic153(
              DiagnosticKind153::
                  DuplicateObjectiveCondition,
              quest.id, objective.target_id, i, j,
              "kind=" +
                  std::string(objective_kind_name153(
                      objective.kind))));
        }
      } else {
        out.push_back(detail::make_diagnostic153(
            DiagnosticKind153::MissingObjectiveTarget,
            quest.id, objective.id, i, j,
            "target=missing"));
      }
      if (detail::blank153(objective.label)) {
        out.push_back(detail::make_diagnostic153(
            DiagnosticKind153::EmptyObjectiveLabel,
            quest.id, objective.id, i, j, "label=empty"));
      }
      if (detail::threshold_invalid153(objective)) {
        out.push_back(detail::make_diagnostic153(
            DiagnosticKind153::InvalidThreshold, quest.id,
            objective.id, i, j,
            "kind=" +
                std::string(
                    objective_kind_name153(objective.kind)) +
                ":target_value=" +
                std::to_string(objective.target_value)));
      }
      if (detail::progress_invalid153(objective)) {
        out.push_back(detail::make_diagnostic153(
            DiagnosticKind153::InvalidProgress, quest.id,
            objective.id, i, j,
            "kind=" +
                std::string(
                    objective_kind_name153(objective.kind)) +
                ":current_value=" +
                std::to_string(objective.current_value)));
      }
    }
    std::set<std::string> prerequisite_ids;
    for (std::size_t j = 0; j < quest.prerequisites.size();
         ++j) {
      const std::string& prerequisite =
          quest.prerequisites[j];
      if (!prerequisite_ids.insert(prerequisite).second) {
        out.push_back(detail::make_diagnostic153(
            DiagnosticKind153::DuplicatePrerequisite,
            quest.id, prerequisite, i, j,
            "prerequisite_row=" + std::to_string(j)));
      } else if (prerequisite == quest.id) {
        out.push_back(detail::make_diagnostic153(
            DiagnosticKind153::SelfPrerequisite, quest.id,
            prerequisite, i, j, "prerequisite=self"));
      } else if (state.find_quest(prerequisite) ==
                 nullptr) {
        out.push_back(detail::make_diagnostic153(
            DiagnosticKind153::DanglingPrerequisite,
            quest.id, prerequisite, i, j,
            "prerequisite=unknown"));
      }
    }
    if (quest.failed && !quest.accepted) {
      out.push_back(detail::make_diagnostic153(
          DiagnosticKind153::StateConflict, quest.id,
          "failed_before_accepted", i, 0,
          "accepted=false:failed=true"));
    } else if (quest.failed && quest.accepted &&
               detail::required_objectives_done153(quest)) {
      out.push_back(detail::make_diagnostic153(
          DiagnosticKind153::StateConflict, quest.id,
          "failed_but_complete", i, 0,
          "accepted=true:failed=true:objectives=done"));
    } else if (quest.accepted && !quest.failed) {
      for (const std::string& prerequisite :
           quest.prerequisites) {
        if (prerequisite == quest.id ||
            state.find_quest(prerequisite) == nullptr)
          continue;
        if (detail::derived_state153(state,
                                     prerequisite) !=
            QuestState153::Completed) {
          out.push_back(detail::make_diagnostic153(
              DiagnosticKind153::StateConflict, quest.id,
              "accepted_before_prerequisite", i, 0,
              "prerequisite=" + prerequisite +
                  ":prerequisite_state=" +
                  quest_state_name153(
                      detail::derived_state153(
                          state, prerequisite))));
          break;
        }
      }
    }
    int depth = 0;
    if (detail::chain_depth153(state, quest.id, &depth) &&
        depth > static_cast<int>(state.max_chain_depth)) {
      out.push_back(detail::make_diagnostic153(
          DiagnosticKind153::ChainDepthExceeded, quest.id,
          "chain_depth", i, 0,
          "chain_depth=" + std::to_string(depth) +
              ":max_chain_depth=" +
              std::to_string(state.max_chain_depth)));
    }
  }
  // One cyclic diagnostic per prerequisite cycle
  // group, subject its first authored row.
  std::set<std::string> cycle_reported;
  std::set<std::string> distinct;
  for (std::size_t i = 0; i < state.quests.size(); ++i) {
    const Quest153& quest = state.quests[i];
    if (!distinct.insert(quest.id).second) continue;
    if (cycle_reported.count(quest.id) != 0) continue;
    const std::vector<std::string> group =
        detail::cycle_group153(state, quest.id);
    if (group.empty()) continue;
    for (const std::string& member : group)
      cycle_reported.insert(member);
    std::string reference;
    for (const std::string& prerequisite :
         quest.prerequisites) {
      if (std::find(group.begin(), group.end(),
                    prerequisite) != group.end() &&
          prerequisite != quest.id) {
        reference = prerequisite;
        break;
      }
    }
    std::string members;
    for (const std::string& member : group) {
      if (!members.empty()) members += ",";
      members += member;
    }
    out.push_back(detail::make_diagnostic153(
        DiagnosticKind153::CyclicPrerequisite, quest.id,
        reference, i, 0, "cycle=" + members));
  }
  return out;
}

inline std::size_t diagnostic_count153(
    const State153& state) {
  return diagnostics153(state).size();
}

// ---- Evaluation ------------------------------------
// Pure function over authored data. Progress is
// withheld by name when a progress-affecting
// diagnostic stands; it is never shown as 0 or
// 100 percent in that case.
struct Evaluation153 {
  std::string quest_id;
  bool known = false;
  QuestState153 state = QuestState153::Locked;
  bool progress_withheld = true;
  int progress_bp = -1;  // -1 = withheld, named
  std::size_t objectives_done = 0;
  std::size_t objectives_total = 0;  // required only
  std::size_t optional_done = 0;
  std::size_t optional_total = 0;
  int chain_depth = -1;  // -1 = ancestry not clean
  std::vector<std::string> blocking_prerequisites;
  std::string status;  // state name or named withheld
};

namespace detail {
inline bool progress_affecting153(DiagnosticKind153 kind) {
  switch (kind) {
    case DiagnosticKind153::DuplicateQuestId:
    case DiagnosticKind153::DanglingPrerequisite:
    case DiagnosticKind153::SelfPrerequisite:
    case DiagnosticKind153::CyclicPrerequisite:
    case DiagnosticKind153::EmptyObjectives:
    case DiagnosticKind153::DuplicateObjectiveId:
    case DiagnosticKind153::DuplicateObjectiveCondition:
    case DiagnosticKind153::MissingObjectiveTarget:
    case DiagnosticKind153::InvalidThreshold:
    case DiagnosticKind153::InvalidProgress:
      return true;
    default:
      return false;
  }
}
}  // namespace detail

inline Evaluation153 evaluate_quest153(
    const State153& state, const std::string& quest_id) {
  Evaluation153 evaluation;
  evaluation.quest_id = quest_id;
  const Quest153* quest = state.find_quest(quest_id);
  if (quest == nullptr) {
    evaluation.status = detail::err153(
        "EvaluationWithheld",
        "quest=" + quest_id + ":reason=UnknownQuest");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.state =
      detail::derived_state153(state, quest_id);
  int depth = 0;
  if (detail::chain_depth153(state, quest_id, &depth))
    evaluation.chain_depth = depth;
  std::set<std::string> blocking_seen;
  for (const std::string& prerequisite :
       quest->prerequisites) {
    const bool blocking =
        prerequisite == quest_id ||
        state.find_quest(prerequisite) == nullptr ||
        detail::derived_state153(state, prerequisite) !=
            QuestState153::Completed;
    if (blocking && blocking_seen.insert(prerequisite).second)
      evaluation.blocking_prerequisites.push_back(
          prerequisite);
  }
  std::int64_t fraction_sum = 0;
  for (const Objective153& objective : quest->objectives) {
    if (objective.optional) {
      ++evaluation.optional_total;
      if (objective_done153(objective))
        ++evaluation.optional_done;
      continue;
    }
    ++evaluation.objectives_total;
    if (objective_done153(objective))
      ++evaluation.objectives_done;
    fraction_sum += objective_fraction_bp153(objective);
  }
  std::string withheld_reason;
  if (detail::count_id153(state, quest_id) > 1)
    withheld_reason = "DuplicateQuestId";
  if (withheld_reason.empty()) {
    for (const Diagnostic153& diagnostic :
         diagnostics153(state)) {
      const bool mine =
          diagnostic.subject == quest_id ||
          (diagnostic.kind ==
               DiagnosticKind153::CyclicPrerequisite &&
           detail::reaches153(state, quest_id,
                              diagnostic.subject) &&
           detail::reaches153(state, diagnostic.subject,
                              quest_id));
      if (mine &&
          detail::progress_affecting153(diagnostic.kind)) {
        withheld_reason =
            diagnostic_kind_name153(diagnostic.kind);
        break;
      }
    }
  }
  if (!withheld_reason.empty()) {
    evaluation.progress_withheld = true;
    evaluation.progress_bp = -1;
    evaluation.status = detail::err153(
        "EvaluationWithheld",
        "quest=" + quest_id + ":reason=" + withheld_reason);
    return evaluation;
  }
  evaluation.progress_withheld = false;
  const std::int64_t total =
      static_cast<std::int64_t>(evaluation.objectives_total);
  evaluation.progress_bp =
      total > 0
          ? static_cast<int>((fraction_sum + total / 2) /
                             total)
          : 0;
  evaluation.status = quest_state_name153(evaluation.state);
  return evaluation;
}

inline std::vector<Evaluation153> evaluation_rows153(
    const State153& state) {
  std::vector<Evaluation153> rows;
  std::set<std::string> seen;
  for (const Quest153& quest : state.quests) {
    if (!seen.insert(quest.id).second) continue;
    rows.push_back(evaluate_quest153(state, quest.id));
  }
  return rows;
}

// ---- Rows and summary ------------------------------
struct QuestRow153 {
  std::string id;
  std::string name;
  std::string state;  // derived state name
  bool progress_withheld = true;
  int progress_bp = -1;
  std::size_t objectives_done = 0;
  std::size_t objectives_total = 0;
  std::size_t prerequisite_count = 0;
  int chain_depth = -1;
  int reward_points = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<QuestRow153> quest_rows153(
    const State153& state) {
  const std::vector<Diagnostic153> diagnostics =
      diagnostics153(state);
  std::vector<QuestRow153> rows;
  for (std::size_t i = 0; i < state.quests.size(); ++i) {
    const Quest153& quest = state.quests[i];
    const Evaluation153 evaluation =
        evaluate_quest153(state, quest.id);
    QuestRow153 row;
    row.id = quest.id;
    row.name = quest.name;
    row.state = quest_state_name153(evaluation.state);
    row.progress_withheld = evaluation.progress_withheld;
    row.progress_bp = evaluation.progress_bp;
    row.objectives_done = evaluation.objectives_done;
    row.objectives_total = evaluation.objectives_total;
    row.prerequisite_count = quest.prerequisites.size();
    row.chain_depth = evaluation.chain_depth;
    row.reward_points = quest.reward_points;
    row.status = "ok";
    for (const Diagnostic153& diagnostic : diagnostics) {
      if (diagnostic.index == i &&
          diagnostic.subject == quest.id) {
        row.status =
            diagnostic_kind_name153(diagnostic.kind);
        break;
      }
    }
    // A withheld row whose diagnostic stands on
    // another row (the duplicate's first row, a
    // cycle member) still names its reason.
    if (row.progress_withheld && row.status == "ok") {
      const std::size_t reason_at =
          evaluation.status.find("reason=");
      if (reason_at != std::string::npos)
        row.status = evaluation.status.substr(reason_at + 7);
    }
    rows.push_back(row);
  }
  return rows;
}

struct Summary153 {
  std::size_t quest_count = 0;
  std::size_t distinct_count = 0;
  std::size_t locked_count = 0;
  std::size_t available_count = 0;
  std::size_t active_count = 0;
  std::size_t completed_count = 0;
  std::size_t failed_count = 0;
  std::size_t withheld_count = 0;
  std::size_t objective_count = 0;
  int max_chain_depth = -1;
  std::int64_t completed_reward_points = 0;
  std::size_t diagnostic_count = 0;
  std::size_t chain_count = 0;
  std::size_t objective_diagnostic_count = 0;
  std::size_t text_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary153 summary153(const State153& state) {
  Summary153 summary;
  summary.quest_count = state.quests.size();
  std::set<std::string> seen;
  for (const Quest153& quest : state.quests) {
    if (!seen.insert(quest.id).second) continue;
    ++summary.distinct_count;
    summary.objective_count += quest.objectives.size();
    const Evaluation153 evaluation =
        evaluate_quest153(state, quest.id);
    switch (evaluation.state) {
      case QuestState153::Locked:
        ++summary.locked_count;
        break;
      case QuestState153::Available:
        ++summary.available_count;
        break;
      case QuestState153::Active:
        ++summary.active_count;
        break;
      case QuestState153::Completed:
        ++summary.completed_count;
        if (quest.reward_points > 0)
          summary.completed_reward_points +=
              quest.reward_points;
        break;
      case QuestState153::Failed:
        ++summary.failed_count;
        break;
    }
    if (evaluation.progress_withheld)
      ++summary.withheld_count;
    summary.max_chain_depth = std::max(
        summary.max_chain_depth, evaluation.chain_depth);
  }
  const std::vector<Diagnostic153> diagnostics =
      diagnostics153(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic153& diagnostic : diagnostics) {
    switch (diagnostic.kind) {
      case DiagnosticKind153::DanglingPrerequisite:
      case DiagnosticKind153::SelfPrerequisite:
      case DiagnosticKind153::CyclicPrerequisite:
      case DiagnosticKind153::DuplicatePrerequisite:
      case DiagnosticKind153::ChainDepthExceeded:
        ++summary.chain_count;
        break;
      case DiagnosticKind153::EmptyObjectives:
      case DiagnosticKind153::DuplicateObjectiveId:
      case DiagnosticKind153::DuplicateObjectiveCondition:
      case DiagnosticKind153::MissingObjectiveTarget:
      case DiagnosticKind153::InvalidThreshold:
      case DiagnosticKind153::InvalidProgress:
        ++summary.objective_diagnostic_count;
        break;
      case DiagnosticKind153::EmptyQuestText:
      case DiagnosticKind153::EmptyObjectiveLabel:
        ++summary.text_count;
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
// Eleven rows / ten distinct ids, exactly five
// diagnostics: broken_ref dangles on ghost_quest,
// loop_a / loop_b form one prerequisite cycle,
// empty_quest has no objectives, bad_threshold has
// a zero count target, and a duplicate
// harbor_intro row stands last. The clean chain
// reads harbor_intro completed (count + boolean
// done), harbor_supplies active at 65.00 percent
// (count 3/6, threshold 40/50, one optional
// boolean ignored), harbor_finale locked behind
// it; meadow_errand is available, storm_watch
// failed. Healing removes the dangling reference,
// breaks the cycle, authors a disclosed placeholder
// objective, clamps the threshold to one and drops
// the duplicate: summary ok, ten quests, one
// completed, two active, one locked, five
// available, one failed.
inline State153 make_demo_state153() {
  State153 state;
  state.capacity = 16;
  state.max_objectives_per_quest = 16;
  state.max_prerequisites_per_quest = 8;
  state.max_chain_depth = 16;
  Quest153 intro = make_quest153(
      "harbor_intro", "Harbor intro",
      "Meet the harbor keeper and stack the crates.",
      100);
  intro.accepted = true;
  intro.objectives.push_back(make_objective153(
      "stack_crates", ObjectiveKind153::Count,
      "harbor_crate", "Stack harbor crates", 5, 5, false,
      false));
  intro.objectives.push_back(make_objective153(
      "meet_keeper", ObjectiveKind153::Boolean,
      "keeper_met", "Meet the harbor keeper", 1, 0, true,
      false));
  Quest153 supplies = make_quest153(
      "harbor_supplies", "Harbor supplies",
      "Load barrels and earn the crew trust.", 250);
  supplies.prerequisites.push_back("harbor_intro");
  supplies.accepted = true;
  supplies.objectives.push_back(make_objective153(
      "load_barrels", ObjectiveKind153::Count,
      "supply_barrel", "Load supply barrels", 6, 3,
      false, false));
  supplies.objectives.push_back(make_objective153(
      "crew_trust", ObjectiveKind153::Threshold,
      "crew_reputation", "Crew reputation", 50, 40,
      false, false));
  supplies.objectives.push_back(make_objective153(
      "ring_bell", ObjectiveKind153::Boolean, "harbor_bell",
      "Ring the harbor bell (optional)", 1, 0, false,
      true));
  Quest153 finale = make_quest153(
      "harbor_finale", "Harbor finale",
      "Light the lanterns for the night ferry.", 500);
  finale.prerequisites.push_back("harbor_supplies");
  finale.objectives.push_back(make_objective153(
      "light_lanterns", ObjectiveKind153::Count,
      "dock_lantern", "Light dock lanterns", 4, 0, false,
      false));
  Quest153 errand = make_quest153(
      "meadow_errand", "Meadow errand",
      "Reach the meadow gate.", 40);
  errand.objectives.push_back(make_objective153(
      "reach_gate", ObjectiveKind153::Reach, "meadow_gate",
      "Reach the meadow gate", 1, 0, false, false));
  Quest153 storm = make_quest153(
      "storm_watch", "Storm watch",
      "Secure the moorings before the storm.", 150);
  storm.accepted = true;
  storm.failed = true;
  storm.objectives.push_back(make_objective153(
      "secure_moorings", ObjectiveKind153::Count,
      "mooring_line", "Secure mooring lines", 3, 1,
      false, false));
  Quest153 broken = make_quest153(
      "broken_ref", "Broken reference",
      "Its prerequisite quest was never authored.", 10);
  broken.prerequisites.push_back("ghost_quest");
  broken.objectives.push_back(make_objective153(
      "find_ghost", ObjectiveKind153::Boolean,
      "ghost_found", "Find the ghost quest", 1, 0, false,
      false));
  Quest153 loop_a = make_quest153(
      "loop_a", "Loop A", "Waits on Loop B.", 10);
  loop_a.prerequisites.push_back("loop_b");
  loop_a.objectives.push_back(make_objective153(
      "finish_a", ObjectiveKind153::Boolean, "loop_a_done",
      "Finish Loop A", 1, 0, false, false));
  Quest153 loop_b = make_quest153(
      "loop_b", "Loop B", "Waits on Loop A.", 10);
  loop_b.prerequisites.push_back("loop_a");
  loop_b.objectives.push_back(make_objective153(
      "finish_b", ObjectiveKind153::Boolean, "loop_b_done",
      "Finish Loop B", 1, 0, false, false));
  Quest153 empty = make_quest153(
      "empty_quest", "Empty quest",
      "No objective was authored yet.", 10);
  Quest153 bad = make_quest153(
      "bad_threshold", "Bad threshold",
      "Its count target was authored as zero.", 10);
  bad.accepted = true;
  bad.objectives.push_back(make_objective153(
      "collect_nothing", ObjectiveKind153::Count,
      "void_token", "Collect void tokens", 0, 0, false,
      false));
  state.quests.push_back(intro);
  state.quests.push_back(supplies);
  state.quests.push_back(finale);
  state.quests.push_back(errand);
  state.quests.push_back(storm);
  state.quests.push_back(broken);
  state.quests.push_back(loop_a);
  state.quests.push_back(loop_b);
  state.quests.push_back(empty);
  state.quests.push_back(bad);
  state.quests.push_back(intro);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte153(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text153(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (safe_byte153(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text153(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte153(static_cast<unsigned char>(c)))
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
    if (safe_byte153(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines153(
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
inline std::vector<std::string> split_fields153(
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
inline bool field_value153(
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
inline bool parse_u64_153(const std::string& text,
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
inline bool parse_i64_153(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_153(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag153(const std::string& text,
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
inline std::string malformed153(const std::string& where) {
  return err153("Malformed", where);
}
inline bool kind_from153(const std::string& name,
                         ObjectiveKind153* out) {
  if (name == "count") {
    *out = ObjectiveKind153::Count;
    return true;
  }
  if (name == "threshold") {
    *out = ObjectiveKind153::Threshold;
    return true;
  }
  if (name == "boolean") {
    *out = ObjectiveKind153::Boolean;
    return true;
  }
  if (name == "reach") {
    *out = ObjectiveKind153::Reach;
    return true;
  }
  return false;
}
}  // namespace detail

inline std::string serialize153(const State153& state) {
  std::string out = "weftforge-quest153 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_objectives_per_quest=" +
         std::to_string(state.max_objectives_per_quest);
  out += " max_prerequisites_per_quest=" +
         std::to_string(state.max_prerequisites_per_quest);
  out += " max_chain_depth=" +
         std::to_string(state.max_chain_depth);
  out += "\n";
  out += "quests count=" + std::to_string(state.quests.size()) +
         "\n";
  for (const Quest153& quest : state.quests) {
    out += "quest id=" + quest.id;
    out += " name=" + detail::encode_text153(quest.name);
    out += " description=" +
           detail::encode_text153(quest.description);
    out += quest.accepted ? " accepted=1" : " accepted=0";
    out += quest.failed ? " failed=1" : " failed=0";
    out += " reward_points=" +
           std::to_string(quest.reward_points);
    out += " objectives=" +
           std::to_string(quest.objectives.size());
    out += " prerequisites=" +
           std::to_string(quest.prerequisites.size());
    out += "\n";
    for (const Objective153& objective : quest.objectives) {
      out += "objective id=" + objective.id;
      out += " kind=";
      out += objective_kind_name153(objective.kind);
      out += " target=" +
             detail::encode_text153(objective.target_id);
      out += " label=" +
             detail::encode_text153(objective.label);
      out += " target_value=" +
             std::to_string(objective.target_value);
      out += " current_value=" +
             std::to_string(objective.current_value);
      out += objective.flag ? " flag=1" : " flag=0";
      out += objective.optional ? " optional=1"
                                : " optional=0";
      out += "\n";
    }
    for (const std::string& prerequisite :
         quest.prerequisites)
      out += "prerequisite id=" + prerequisite + "\n";
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, dangling / cyclic
// prerequisites, empty objectives, invalid
// thresholds) round-trip as diagnostics.
inline std::string deserialize153(const std::string& text,
                                  State153* target) {
  if (target == nullptr)
    return detail::err153("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines153(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-quest153 1")
    return detail::malformed153("header");
  State153 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields153(next());
    std::string authored;
    std::string capacity;
    std::string max_objectives;
    std::string max_prerequisites;
    std::string max_depth;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value153(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value153(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value153(
            fields, 3, "max_objectives_per_quest",
            &max_objectives) ||
        !detail::field_value153(
            fields, 4, "max_prerequisites_per_quest",
            &max_prerequisites) ||
        !detail::field_value153(fields, 5, "max_chain_depth",
                                &max_depth))
      return detail::malformed153("settings");
    bool authored_only = false;
    if (!detail::parse_flag153(authored, &authored_only))
      return detail::malformed153("settings_authored_only");
    if (!authored_only)
      return detail::err153("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_153(capacity, &parsed) ||
        parsed > kMaxQuests153)
      return detail::malformed153("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_153(max_objectives, &parsed) ||
        parsed > kMaxObjectives153)
      return detail::malformed153("settings_max_objectives");
    candidate.max_objectives_per_quest =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_153(max_prerequisites, &parsed) ||
        parsed > kMaxPrerequisites153)
      return detail::malformed153(
          "settings_max_prerequisites");
    candidate.max_prerequisites_per_quest =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_153(max_depth, &parsed) ||
        parsed > kMaxQuests153)
      return detail::malformed153("settings_max_chain_depth");
    candidate.max_chain_depth =
        static_cast<std::size_t>(parsed);
  }
  std::size_t count = 0;
  {
    const std::string line = next();
    const std::string prefix = "quests count=";
    if (line.compare(0, prefix.size(), prefix) != 0)
      return detail::malformed153("quests_count_line");
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_153(line.substr(prefix.size()),
                               &parsed))
      return detail::malformed153("quests_count_number");
    if (parsed > kMaxQuests153)
      return detail::malformed153("quests_count_range");
    count = static_cast<std::size_t>(parsed);
  }
  for (std::size_t i = 0; i < count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields153(next());
    if (fields.size() != 9 || fields[0] != "quest")
      return detail::malformed153("quest_shape");
    Quest153 quest;
    std::string value;
    if (!detail::field_value153(fields, 1, "id", &quest.id))
      return detail::malformed153("quest_id_field");
    if (!detail::field_value153(fields, 2, "name", &value) ||
        !detail::decode_text153(value, &quest.name))
      return detail::malformed153("quest_name_escape");
    if (!detail::field_value153(fields, 3, "description",
                                &value) ||
        !detail::decode_text153(value, &quest.description))
      return detail::malformed153("quest_description_escape");
    if (!detail::field_value153(fields, 4, "accepted",
                                &value) ||
        !detail::parse_flag153(value, &quest.accepted))
      return detail::malformed153("quest_accepted");
    if (!detail::field_value153(fields, 5, "failed",
                                &value) ||
        !detail::parse_flag153(value, &quest.failed))
      return detail::malformed153("quest_failed");
    std::int64_t signed_parsed = 0;
    if (!detail::field_value153(fields, 6, "reward_points",
                                &value) ||
        !detail::parse_i64_153(value, &signed_parsed) ||
        signed_parsed < -1000000 || signed_parsed > 1000000)
      return detail::malformed153("quest_reward_points");
    quest.reward_points = static_cast<int>(signed_parsed);
    std::uint64_t objective_count = 0;
    if (!detail::field_value153(fields, 7, "objectives",
                                &value) ||
        !detail::parse_u64_153(value, &objective_count) ||
        objective_count > kMaxObjectives153)
      return detail::malformed153("quest_objectives_count");
    std::uint64_t prerequisite_count = 0;
    if (!detail::field_value153(fields, 8, "prerequisites",
                                &value) ||
        !detail::parse_u64_153(value, &prerequisite_count) ||
        prerequisite_count > kMaxPrerequisites153)
      return detail::malformed153(
          "quest_prerequisites_count");
    for (std::uint64_t j = 0; j < objective_count; ++j) {
      const std::vector<std::string> objective_fields =
          detail::split_fields153(next());
      if (objective_fields.size() != 9 ||
          objective_fields[0] != "objective")
        return detail::malformed153("objective_shape");
      Objective153 objective;
      if (!detail::field_value153(objective_fields, 1, "id",
                                  &objective.id))
        return detail::malformed153("objective_id_field");
      if (!detail::field_value153(objective_fields, 2,
                                  "kind", &value) ||
          !detail::kind_from153(value, &objective.kind))
        return detail::malformed153("objective_kind");
      if (!detail::field_value153(objective_fields, 3,
                                  "target", &value) ||
          !detail::decode_text153(value,
                                  &objective.target_id))
        return detail::malformed153("objective_target_escape");
      if (!detail::field_value153(objective_fields, 4,
                                  "label", &value) ||
          !detail::decode_text153(value, &objective.label))
        return detail::malformed153("objective_label_escape");
      if (!detail::field_value153(objective_fields, 5,
                                  "target_value", &value) ||
          !detail::parse_i64_153(value,
                                 &objective.target_value))
        return detail::malformed153("objective_target_value");
      if (!detail::field_value153(objective_fields, 6,
                                  "current_value", &value) ||
          !detail::parse_i64_153(value,
                                 &objective.current_value))
        return detail::malformed153("objective_current_value");
      if (!detail::field_value153(objective_fields, 7,
                                  "flag", &value) ||
          !detail::parse_flag153(value, &objective.flag))
        return detail::malformed153("objective_flag");
      if (!detail::field_value153(objective_fields, 8,
                                  "optional", &value) ||
          !detail::parse_flag153(value, &objective.optional))
        return detail::malformed153("objective_optional");
      quest.objectives.push_back(objective);
    }
    for (std::uint64_t j = 0; j < prerequisite_count; ++j) {
      const std::vector<std::string> prerequisite_fields =
          detail::split_fields153(next());
      std::string prerequisite;
      if (prerequisite_fields.size() != 2 ||
          prerequisite_fields[0] != "prerequisite" ||
          !detail::field_value153(prerequisite_fields, 1,
                                  "id", &prerequisite))
        return detail::malformed153("prerequisite_shape");
      quest.prerequisites.push_back(prerequisite);
    }
    candidate.quests.push_back(quest);
  }
  if (next() != "end")
    return detail::malformed153("missing_end");
  if (at != lines.size())
    return detail::malformed153("trailing");
  const std::string error = validate_state153(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity153(
    const Diagnostic153& diagnostic) {
  return std::string(
             diagnostic_kind_name153(diagnostic.kind)) +
         "|" + diagnostic.subject + "|" +
         diagnostic.reference;
}
inline std::string commit153(State153* state,
                             State153 candidate) {
  const std::string error = validate_state153(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic153& diagnostic :
       diagnostics153(*state))
    ++before[diagnostic_identity153(diagnostic)];
  for (const Diagnostic153& diagnostic :
       diagnostics153(candidate)) {
    const std::string identity =
        diagnostic_identity153(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err153("EditCreatesDiagnostic",
                    diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Quest153* mutable_quest153(State153* state,
                                  const std::string& id) {
  for (Quest153& quest : state->quests)
    if (quest.id == id) return &quest;
  return nullptr;
}
inline Objective153* mutable_objective153(
    Quest153* quest, const std::string& objective_id) {
  for (Objective153& objective : quest->objectives)
    if (objective.id == objective_id) return &objective;
  return nullptr;
}
}  // namespace detail

inline std::string add_quest153(State153* state,
                                const Quest153& quest) {
  if (state == nullptr)
    return detail::err153("NullTarget", "add_quest");
  State153 candidate = *state;
  candidate.quests.push_back(quest);
  return detail::commit153(state, std::move(candidate));
}

// Removing a quest another quest waits on would
// dangle that prerequisite and is refused by that
// diagnostic's name.
inline std::string remove_quest153(State153* state,
                                   const std::string& id) {
  if (state == nullptr)
    return detail::err153("NullTarget", "remove_quest");
  if (state->find_quest(id) == nullptr)
    return detail::err153("QuestUnknown", "quest=" + id);
  State153 candidate = *state;
  candidate.quests.erase(
      std::remove_if(candidate.quests.begin(),
                     candidate.quests.end(),
                     [&id](const Quest153& quest) {
                       return quest.id == id;
                     }),
      candidate.quests.end());
  return detail::commit153(state, std::move(candidate));
}

// Renaming rewrites every prerequisite reference
// in the same transaction; renaming onto an
// existing id would duplicate it and is refused
// by name.
inline std::string rename_quest_id153(
    State153* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err153("NullTarget", "rename_quest_id");
  if (state->find_quest(id) == nullptr)
    return detail::err153("QuestUnknown", "quest=" + id);
  State153 candidate = *state;
  for (Quest153& quest : candidate.quests) {
    if (quest.id == id) quest.id = new_id;
    for (std::string& prerequisite : quest.prerequisites)
      if (prerequisite == id) prerequisite = new_id;
  }
  return detail::commit153(state, std::move(candidate));
}

inline std::string set_quest_name153(
    State153* state, const std::string& id,
    const std::string& name) {
  if (state == nullptr)
    return detail::err153("NullTarget", "set_quest_name");
  if (state->find_quest(id) == nullptr)
    return detail::err153("QuestUnknown", "quest=" + id);
  State153 candidate = *state;
  detail::mutable_quest153(&candidate, id)->name = name;
  return detail::commit153(state, std::move(candidate));
}

inline std::string set_quest_description153(
    State153* state, const std::string& id,
    const std::string& description) {
  if (state == nullptr)
    return detail::err153("NullTarget",
                          "set_quest_description");
  if (state->find_quest(id) == nullptr)
    return detail::err153("QuestUnknown", "quest=" + id);
  State153 candidate = *state;
  detail::mutable_quest153(&candidate, id)->description =
      description;
  return detail::commit153(state, std::move(candidate));
}

inline std::string set_reward_points153(State153* state,
                                        const std::string& id,
                                        int reward_points) {
  if (state == nullptr)
    return detail::err153("NullTarget", "set_reward_points");
  if (state->find_quest(id) == nullptr)
    return detail::err153("QuestUnknown", "quest=" + id);
  State153 candidate = *state;
  detail::mutable_quest153(&candidate, id)->reward_points =
      reward_points;
  return detail::commit153(state, std::move(candidate));
}

// Accepting a quest whose prerequisites are not
// completed creates a StateConflict diagnostic
// and is refused by name; the derived state can
// never read active ahead of its chain.
inline std::string set_accepted153(State153* state,
                                   const std::string& id,
                                   bool accepted) {
  if (state == nullptr)
    return detail::err153("NullTarget", "set_accepted");
  if (state->find_quest(id) == nullptr)
    return detail::err153("QuestUnknown", "quest=" + id);
  State153 candidate = *state;
  detail::mutable_quest153(&candidate, id)->accepted =
      accepted;
  return detail::commit153(state, std::move(candidate));
}

inline std::string set_failed153(State153* state,
                                 const std::string& id,
                                 bool failed) {
  if (state == nullptr)
    return detail::err153("NullTarget", "set_failed");
  if (state->find_quest(id) == nullptr)
    return detail::err153("QuestUnknown", "quest=" + id);
  State153 candidate = *state;
  detail::mutable_quest153(&candidate, id)->failed = failed;
  return detail::commit153(state, std::move(candidate));
}

inline std::string add_objective153(
    State153* state, const std::string& id,
    const Objective153& objective) {
  if (state == nullptr)
    return detail::err153("NullTarget", "add_objective");
  if (state->find_quest(id) == nullptr)
    return detail::err153("QuestUnknown", "quest=" + id);
  State153 candidate = *state;
  detail::mutable_quest153(&candidate, id)
      ->objectives.push_back(objective);
  return detail::commit153(state, std::move(candidate));
}

// Removing the last required objective would empty
// the quest and is refused by that diagnostic's
// name.
inline std::string remove_objective153(
    State153* state, const std::string& id,
    const std::string& objective_id) {
  if (state == nullptr)
    return detail::err153("NullTarget", "remove_objective");
  const Quest153* quest = state->find_quest(id);
  if (quest == nullptr)
    return detail::err153("QuestUnknown", "quest=" + id);
  bool known = false;
  for (const Objective153& objective : quest->objectives)
    if (objective.id == objective_id) known = true;
  if (!known)
    return detail::err153("ObjectiveUnknown",
                          "quest=" + id + ":objective=" +
                              objective_id);
  State153 candidate = *state;
  Quest153* edited = detail::mutable_quest153(&candidate, id);
  edited->objectives.erase(
      std::remove_if(edited->objectives.begin(),
                     edited->objectives.end(),
                     [&objective_id](
                         const Objective153& objective) {
                       return objective.id == objective_id;
                     }),
      edited->objectives.end());
  return detail::commit153(state, std::move(candidate));
}

inline std::string set_objective_progress153(
    State153* state, const std::string& id,
    const std::string& objective_id,
    std::int64_t current_value, bool flag) {
  if (state == nullptr)
    return detail::err153("NullTarget",
                          "set_objective_progress");
  if (state->find_quest(id) == nullptr)
    return detail::err153("QuestUnknown", "quest=" + id);
  State153 candidate = *state;
  Objective153* objective = detail::mutable_objective153(
      detail::mutable_quest153(&candidate, id), objective_id);
  if (objective == nullptr)
    return detail::err153("ObjectiveUnknown",
                          "quest=" + id + ":objective=" +
                              objective_id);
  objective->current_value = current_value;
  objective->flag = flag;
  return detail::commit153(state, std::move(candidate));
}

inline std::string set_objective_target153(
    State153* state, const std::string& id,
    const std::string& objective_id,
    const std::string& target_id,
    std::int64_t target_value) {
  if (state == nullptr)
    return detail::err153("NullTarget",
                          "set_objective_target");
  if (state->find_quest(id) == nullptr)
    return detail::err153("QuestUnknown", "quest=" + id);
  State153 candidate = *state;
  Objective153* objective = detail::mutable_objective153(
      detail::mutable_quest153(&candidate, id), objective_id);
  if (objective == nullptr)
    return detail::err153("ObjectiveUnknown",
                          "quest=" + id + ":objective=" +
                              objective_id);
  objective->target_id = target_id;
  objective->target_value = target_value;
  return detail::commit153(state, std::move(candidate));
}

inline std::string set_objective_label153(
    State153* state, const std::string& id,
    const std::string& objective_id,
    const std::string& label, bool optional) {
  if (state == nullptr)
    return detail::err153("NullTarget",
                          "set_objective_label");
  if (state->find_quest(id) == nullptr)
    return detail::err153("QuestUnknown", "quest=" + id);
  State153 candidate = *state;
  Objective153* objective = detail::mutable_objective153(
      detail::mutable_quest153(&candidate, id), objective_id);
  if (objective == nullptr)
    return detail::err153("ObjectiveUnknown",
                          "quest=" + id + ":objective=" +
                              objective_id);
  objective->label = label;
  objective->optional = optional;
  return detail::commit153(state, std::move(candidate));
}

// Adding a prerequisite that dangles, self-loops,
// duplicates or closes a cycle is refused by that
// diagnostic's name.
inline std::string add_prerequisite153(
    State153* state, const std::string& id,
    const std::string& prerequisite) {
  if (state == nullptr)
    return detail::err153("NullTarget", "add_prerequisite");
  if (state->find_quest(id) == nullptr)
    return detail::err153("QuestUnknown", "quest=" + id);
  State153 candidate = *state;
  detail::mutable_quest153(&candidate, id)
      ->prerequisites.push_back(prerequisite);
  return detail::commit153(state, std::move(candidate));
}

inline std::string remove_prerequisite153(
    State153* state, const std::string& id,
    const std::string& prerequisite) {
  if (state == nullptr)
    return detail::err153("NullTarget",
                          "remove_prerequisite");
  const Quest153* quest = state->find_quest(id);
  if (quest == nullptr)
    return detail::err153("QuestUnknown", "quest=" + id);
  if (std::find(quest->prerequisites.begin(),
                quest->prerequisites.end(),
                prerequisite) == quest->prerequisites.end())
    return detail::err153("PrerequisiteUnknown",
                          "quest=" + id + ":prerequisite=" +
                              prerequisite);
  State153 candidate = *state;
  Quest153* edited = detail::mutable_quest153(&candidate, id);
  edited->prerequisites.erase(
      std::remove(edited->prerequisites.begin(),
                  edited->prerequisites.end(), prerequisite),
      edited->prerequisites.end());
  return detail::commit153(state, std::move(candidate));
}

inline std::string set_capacity153(State153* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err153("NullTarget", "set_capacity");
  State153 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit153(state, std::move(candidate));
}

inline std::string set_limits153(
    State153* state, std::size_t max_objectives_per_quest,
    std::size_t max_prerequisites_per_quest,
    std::size_t max_chain_depth) {
  if (state == nullptr)
    return detail::err153("NullTarget", "set_limits");
  State153 candidate = *state;
  candidate.max_objectives_per_quest =
      max_objectives_per_quest;
  candidate.max_prerequisites_per_quest =
      max_prerequisites_per_quest;
  candidate.max_chain_depth = max_chain_depth;
  return detail::commit153(state, std::move(candidate));
}

inline std::string load_demo153(State153* state) {
  if (state == nullptr)
    return detail::err153("NullTarget", "load_demo");
  State153 candidate = make_demo_state153();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear153(State153* state) {
  if (state == nullptr)
    return detail::err153("NullTarget", "clear");
  State153 candidate;
  candidate.capacity = state->capacity;
  candidate.max_objectives_per_quest =
      state->max_objectives_per_quest;
  candidate.max_prerequisites_per_quest =
      state->max_prerequisites_per_quest;
  candidate.max_chain_depth = state->max_chain_depth;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

// Heal the first diagnostic, one at a time. The
// heal must strictly reduce the diagnostic count
// or it is refused byte-identical. Placeholder
// objectives, targets and text are authored and
// disclosed through the healed line; a cycle heal
// removes every prerequisite edge inside the
// cycle group so the cycle cannot survive it.
inline std::string heal_first153(State153* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err153("NullTarget", "heal_first");
  const std::vector<Diagnostic153> diagnostics =
      diagnostics153(*state);
  if (diagnostics.empty())
    return detail::err153("NoDiagnostic", "heal_first");
  const Diagnostic153 first = diagnostics.front();
  State153 candidate = *state;
  std::string action;
  const auto quest_at = [&candidate,
                         &first]() -> Quest153* {
    if (first.index >= candidate.quests.size())
      return nullptr;
    return &candidate.quests[first.index];
  };
  switch (first.kind) {
    case DiagnosticKind153::DuplicateQuestId: {
      bool kept = false;
      std::vector<Quest153> kept_quests;
      for (const Quest153& quest : candidate.quests) {
        if (quest.id == first.subject) {
          if (kept) continue;
          kept = true;
        }
        kept_quests.push_back(quest);
      }
      candidate.quests = std::move(kept_quests);
      action = "dropped duplicate row";
      break;
    }
    case DiagnosticKind153::DanglingPrerequisite:
    case DiagnosticKind153::SelfPrerequisite:
    case DiagnosticKind153::DuplicatePrerequisite: {
      Quest153* quest = quest_at();
      if (quest == nullptr ||
          first.sub_index >= quest->prerequisites.size())
        return detail::err153("HealTargetMissing",
                              first.detail);
      quest->prerequisites.erase(
          quest->prerequisites.begin() +
          static_cast<std::ptrdiff_t>(first.sub_index));
      action =
          "prerequisite reference removed (disclosed; "
          "no quest invented)";
      break;
    }
    case DiagnosticKind153::CyclicPrerequisite: {
      const std::vector<std::string> group =
          detail::cycle_group153(candidate, first.subject);
      if (group.empty())
        return detail::err153("HealTargetMissing",
                              first.detail);
      const std::set<std::string> members(group.begin(),
                                          group.end());
      for (Quest153& quest : candidate.quests) {
        if (members.count(quest.id) == 0) continue;
        quest.prerequisites.erase(
            std::remove_if(
                quest.prerequisites.begin(),
                quest.prerequisites.end(),
                [&members](const std::string& prerequisite) {
                  return members.count(prerequisite) != 0;
                }),
            quest.prerequisites.end());
      }
      action =
          "cycle edges removed inside the group "
          "(disclosed; quests kept)";
      break;
    }
    case DiagnosticKind153::EmptyObjectives: {
      Quest153* quest = quest_at();
      if (quest == nullptr)
        return detail::err153("HealTargetMissing",
                              first.detail);
      std::string objective_id = "placeholder_objective";
      for (int n = 2;; ++n) {
        bool taken = false;
        for (const Objective153& objective :
             quest->objectives)
          if (objective.id == objective_id) taken = true;
        if (!taken) break;
        objective_id =
            "placeholder_objective_" + std::to_string(n);
      }
      std::string target_id = "placeholder_target";
      for (int n = 2;; ++n) {
        bool taken = false;
        for (const Objective153& objective :
             quest->objectives)
          if (objective.target_id == target_id) taken = true;
        if (!taken) break;
        target_id =
            "placeholder_target_" + std::to_string(n);
      }
      quest->objectives.push_back(make_objective153(
          objective_id, ObjectiveKind153::Boolean, target_id,
          "Authored placeholder objective", 1, 0, false,
          false));
      action =
          "authored disclosed placeholder objective "
          "(required, not done)";
      break;
    }
    case DiagnosticKind153::DuplicateObjectiveId: {
      Quest153* quest = quest_at();
      if (quest == nullptr ||
          first.sub_index >= quest->objectives.size())
        return detail::err153("HealTargetMissing",
                              first.detail);
      Objective153& objective =
          quest->objectives[first.sub_index];
      const std::string base = objective.id;
      for (int n = 2;; ++n) {
        const std::string renamed =
            base + "_" + std::to_string(n);
        bool taken = false;
        for (const Objective153& other : quest->objectives)
          if (other.id == renamed) taken = true;
        if (!taken && detail::valid_id153(renamed)) {
          objective.id = renamed;
          break;
        }
      }
      action = "later objective renamed with a suffix";
      break;
    }
    case DiagnosticKind153::DuplicateObjectiveCondition: {
      Quest153* quest = quest_at();
      if (quest == nullptr ||
          first.sub_index >= quest->objectives.size())
        return detail::err153("HealTargetMissing",
                              first.detail);
      quest->objectives.erase(
          quest->objectives.begin() +
          static_cast<std::ptrdiff_t>(first.sub_index));
      action = "duplicate objective condition removed";
      break;
    }
    case DiagnosticKind153::EmptyQuestText: {
      Quest153* quest = quest_at();
      if (quest == nullptr)
        return detail::err153("HealTargetMissing",
                              first.detail);
      if (first.reference == "name") {
        quest->name = quest->id;
        action = "authored placeholder name from quest id";
      } else {
        quest->description =
            "Authored placeholder description.";
        action = "authored disclosed placeholder "
                 "description";
      }
      break;
    }
    case DiagnosticKind153::EmptyObjectiveLabel: {
      Quest153* quest = quest_at();
      if (quest == nullptr ||
          first.sub_index >= quest->objectives.size())
        return detail::err153("HealTargetMissing",
                              first.detail);
      Objective153& objective =
          quest->objectives[first.sub_index];
      objective.label = objective.id;
      action = "authored placeholder label from "
               "objective id";
      break;
    }
    case DiagnosticKind153::MissingObjectiveTarget: {
      Quest153* quest = quest_at();
      if (quest == nullptr ||
          first.sub_index >= quest->objectives.size())
        return detail::err153("HealTargetMissing",
                              first.detail);
      std::string target_id = "placeholder_target";
      for (int n = 2;; ++n) {
        bool taken = false;
        for (const Objective153& objective :
             quest->objectives)
          if (objective.target_id == target_id) taken = true;
        if (!taken) break;
        target_id =
            "placeholder_target_" + std::to_string(n);
      }
      quest->objectives[first.sub_index].target_id =
          target_id;
      action =
          "authored disclosed placeholder target "
          "(nothing watched yet)";
      break;
    }
    case DiagnosticKind153::InvalidThreshold: {
      Quest153* quest = quest_at();
      if (quest == nullptr ||
          first.sub_index >= quest->objectives.size())
        return detail::err153("HealTargetMissing",
                              first.detail);
      Objective153& objective =
          quest->objectives[first.sub_index];
      if (objective.kind == ObjectiveKind153::Boolean ||
          objective.kind == ObjectiveKind153::Reach)
        objective.target_value = 1;
      else
        objective.target_value =
            std::clamp<std::int64_t>(objective.target_value,
                                     1, kMaxTargetValue153);
      action = "threshold clamped into the valid range";
      break;
    }
    case DiagnosticKind153::InvalidProgress: {
      Quest153* quest = quest_at();
      if (quest == nullptr ||
          first.sub_index >= quest->objectives.size())
        return detail::err153("HealTargetMissing",
                              first.detail);
      Objective153& objective =
          quest->objectives[first.sub_index];
      if (objective.kind == ObjectiveKind153::Boolean ||
          objective.kind == ObjectiveKind153::Reach)
        objective.current_value = 0;
      else
        objective.current_value = std::clamp<std::int64_t>(
            objective.current_value, 0,
            kMaxProgressValue153);
      action = "progress clamped into the valid range";
      break;
    }
    case DiagnosticKind153::InvalidRewardPoints: {
      Quest153* quest = quest_at();
      if (quest == nullptr)
        return detail::err153("HealTargetMissing",
                              first.detail);
      quest->reward_points =
          std::clamp(quest->reward_points, 0,
                     kMaxRewardPoints153);
      action = "reward points clamped to the valid range";
      break;
    }
    case DiagnosticKind153::StateConflict: {
      Quest153* quest = quest_at();
      if (quest == nullptr)
        return detail::err153("HealTargetMissing",
                              first.detail);
      if (first.reference == "accepted_before_prerequisite") {
        quest->accepted = false;
        action =
            "acceptance withdrawn until prerequisites "
            "complete";
      } else {
        quest->failed = false;
        action = "failed flag cleared (disclosed)";
      }
      break;
    }
    case DiagnosticKind153::ChainDepthExceeded: {
      int depth = 0;
      if (!detail::chain_depth153(candidate, first.subject,
                                  &depth))
        return detail::err153("HealTargetMissing",
                              first.detail);
      candidate.max_chain_depth =
          static_cast<std::size_t>(depth);
      action = "chain depth limit raised to the "
               "authored depth";
      break;
    }
    case DiagnosticKind153::CapacityExceeded: {
      if (first.reference == "capacity") {
        candidate.capacity = candidate.quests.size();
        action = "capacity raised to the authored row "
                 "count";
      } else if (first.reference == "objectives") {
        Quest153* quest = quest_at();
        if (quest == nullptr)
          return detail::err153("HealTargetMissing",
                                first.detail);
        candidate.max_objectives_per_quest =
            quest->objectives.size();
        action = "objective limit raised to the authored "
                 "count";
      } else {
        Quest153* quest = quest_at();
        if (quest == nullptr)
          return detail::err153("HealTargetMissing",
                                first.detail);
        candidate.max_prerequisites_per_quest =
            quest->prerequisites.size();
        action = "prerequisite limit raised to the "
                 "authored count";
      }
      break;
    }
  }
  const std::string error = validate_state153(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count153(candidate) >= diagnostics.size())
    return detail::err153("HealDoesNotReduce",
                          first.detail);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name153(
                  first.kind)) +
              " quest=" + first.subject + ": " + action;
  return "";
}

// ---- Honest-gap claims -----------------------------
inline std::string claim_quest_execution153() {
  return detail::err153(
      "QuestExecutionNotDone",
      "authored_data_only:no_quest_run:no_world_touched");
}
inline std::string claim_reward_grant153() {
  return detail::err153(
      "RewardGrantNotDone",
      "reward_points=authored:no_inventory_or_economy_"
      "contacted");
}
inline std::string claim_persistence153() {
  return detail::err153(
      "PersistenceNotDone",
      "serialize153=canonical_in_memory_text:not_a_saved_"
      "format");
}
inline std::string claim_real_window153() {
  return detail::err153(
      "RealWindowNotVerified",
      "headless_imgui_only:real_click=NOT_VERIFIED:gpu="
      "NOT_VERIFIED");
}

inline std::string describe153(const State153& state) {
  const Summary153 summary = summary153(state);
  std::string out = "quest153";
  out += " quests=" + std::to_string(summary.quest_count);
  out += " distinct=" +
         std::to_string(summary.distinct_count);
  out += " locked=" + std::to_string(summary.locked_count);
  out += " available=" +
         std::to_string(summary.available_count);
  out += " active=" + std::to_string(summary.active_count);
  out += " completed=" +
         std::to_string(summary.completed_count);
  out += " failed=" + std::to_string(summary.failed_count);
  out += " withheld=" +
         std::to_string(summary.withheld_count);
  out += " diagnostics=" +
         std::to_string(summary.diagnostic_count);
  out += " summary=" + summary.status;
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_chain_depth=" +
         std::to_string(state.max_chain_depth);
  out += " authored_only=";
  out += state.authored_only ? "true" : "false";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " quest_execution=NOT_DONE";
  out += " reward_grant=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
struct Probe153 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t quest_count = 0;
  std::size_t completed_count = 0;
  std::size_t active_count = 0;
  std::size_t locked_count = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  Summary153 summary;
  std::vector<QuestRow153> quest_rows;
  std::vector<Diagnostic153> diagnostics;
};

struct SectionResult153 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t quest_rows_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t progress_bars_shown = 0;
};

namespace detail {
inline void apply_edit153(State153* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline void status_text153(const std::string& status) {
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
inline std::string unique_id153(const State153& state,
                                const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_quest(buf) == nullptr) return buf;
  }
}
}  // namespace detail

inline SectionResult153 render_section153(
    State153* state, Probe153* probe = nullptr) {
  SectionResult153 result;
  Probe153 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe153();
  if (state == nullptr) {
    result.error =
        detail::err153("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Quest chain / objectives (153)";

  ImGui::Separator();
  ImGui::TextUnformatted("Quest chain / objectives (153)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Quest / Dialogue; authored_only, "
      "derived state, quest execution NOT_DONE, "
      "reward grant NOT_DONE, real window "
      "NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##153"))
    detail::apply_edit153(
        state, load_demo153(state),
        "loaded authored demo (11 rows, 10 distinct, 5 "
        "named diagnostics; authored data only, no "
        "quest is run)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##153"))
    detail::apply_edit153(state, clear153(state),
                          "cleared to no quests");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##153")) {
    std::string healed;
    const std::string error = heal_first153(state, &healed);
    detail::apply_edit153(
        state, error,
        "healed " + healed +
            " (placeholders are disclosed)");
  }
  if (ImGui::SmallButton("Add Quest##153")) {
    const std::string id =
        detail::unique_id153(*state, "quest");
    Quest153 quest =
        make_quest153(id, id, "Authored quest.", 0);
    quest.objectives.push_back(make_objective153(
        "objective_1", ObjectiveKind153::Boolean,
        "objective_done", "Complete the objective", 1, 0,
        false, false));
    detail::apply_edit153(state, add_quest153(state, quest),
                          "added quest " + id);
  }

  const std::vector<QuestRow153> quest_rows =
      quest_rows153(*state);
  const std::vector<Diagnostic153> diagnostics =
      diagnostics153(*state);
  const Summary153 summary = summary153(*state);
  probe->quest_rows = quest_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->quest_count = summary.quest_count;
  probe->completed_count = summary.completed_count;
  probe->active_count = summary.active_count;
  probe->locked_count = summary.locked_count;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu quests (%zu distinct, %zu locked, %zu "
      "available, %zu active, %zu completed, %zu "
      "failed, %zu progress withheld), capacity %zu, "
      "max chain depth %zu, %zu diagnostics (%zu "
      "chain, %zu objective, %zu text), summary %s",
      summary.quest_count, summary.distinct_count,
      summary.locked_count, summary.available_count,
      summary.active_count, summary.completed_count,
      summary.failed_count, summary.withheld_count,
      state->capacity, state->max_chain_depth,
      summary.diagnostic_count, summary.chain_count,
      summary.objective_diagnostic_count,
      summary.text_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Progress bars: one per quest row; the fill is
  // the derived required-objective progress.
  // Withheld rows (duplicate, dangling, cyclic,
  // empty, invalid threshold) are grey and named,
  // never shown as a percent.
  if (!quest_rows.empty()) {
    const float label_w = 320.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(quest_rows.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##quest153_progress", ImVec2(0.0f, canvas_h),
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
                    "quest (derived state)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "required objective progress");
      for (std::size_t i = 0; i < quest_rows.size(); ++i) {
        const QuestRow153& row = quest_rows[i];
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        char label[256];
        if (!row.progress_withheld)
          std::snprintf(label, sizeof(label),
                        "%s [%s] %.2f%%", row.id.c_str(),
                        row.state.c_str(),
                        static_cast<double>(row.progress_bp) /
                            100.0);
        else
          std::snprintf(label, sizeof(label),
                        "%s [%s] withheld", row.id.c_str(),
                        row.state.c_str());
        draw->AddText(
            ImVec2(origin.x + 4.0f, y + 7.0f),
            IM_COL32(215, 218, 226, 255), label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w,
                             y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        if (!row.progress_withheld) {
          const float fraction =
              static_cast<float>(row.progress_bp) / 10000.0f;
          const ImU32 colour =
              row.state == "completed"
                  ? IM_COL32(90, 200, 110, 255)
                  : row.state == "failed"
                        ? IM_COL32(220, 90, 80, 255)
                        : fraction >= 0.5f
                              ? IM_COL32(110, 190, 240, 255)
                              : IM_COL32(240, 200, 90, 255);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * fraction, bar_max.y),
              colour);
        }
        draw->AddRect(bar_min, bar_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        std::string note_text;
        if (!row.progress_withheld) {
          note_text =
              std::to_string(row.objectives_done) + "/" +
              std::to_string(row.objectives_total) +
              " objectives, depth " +
              (row.chain_depth >= 0
                   ? std::to_string(row.chain_depth)
                   : std::string("unknown")) +
              ", reward " +
              std::to_string(row.reward_points);
        } else {
          note_text = "withheld: " + row.status;
        }
        char note[320];
        std::snprintf(note, sizeof(note), "%s",
                      note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.progress_bars_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Progress bars: derived state and required "
        "objective progress only; withheld quests are "
        "grey and named, optional objectives never "
        "gate progress.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic153& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
    }
  }

  if (quest_rows.empty()) {
    ImGui::TextDisabled(
        "No quests yet; load the authored demo above "
        "(none is invented)");
  } else if (ImGui::BeginTable(
                 "##quest153_quests", 8,
                 ImGuiTableFlags_Borders |
                     ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Quest", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Name", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "State", ImGuiTableColumnFlags_WidthFixed, 100.0f);
    ImGui::TableSetupColumn(
        "Progress", ImGuiTableColumnFlags_WidthFixed,
        110.0f);
    ImGui::TableSetupColumn(
        "Objectives", ImGuiTableColumnFlags_WidthFixed,
        110.0f);
    ImGui::TableSetupColumn(
        "Prereqs", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Reward", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const QuestRow153& row : quest_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(
          row.name.empty() ? "(empty)" : row.name.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::TextUnformatted(row.state.c_str());
      ImGui::TableSetColumnIndex(3);
      if (row.progress_withheld)
        ImGui::TextUnformatted("withheld");
      else
        ImGui::Text("%.2f%%",
                    static_cast<double>(row.progress_bp) /
                        100.0);
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%zu/%zu", row.objectives_done,
                  row.objectives_total);
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu (d%d)", row.prerequisite_count,
                  row.chain_depth);
      ImGui::TableSetColumnIndex(6);
      ImGui::Text("%d", row.reward_points);
      ImGui::TableSetColumnIndex(7);
      detail::status_text153(row.status);
      ++result.quest_rows_shown;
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
  probe->footer = describe153(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::quest153
