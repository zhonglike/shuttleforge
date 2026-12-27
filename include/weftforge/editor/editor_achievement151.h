#pragma once

// Shuttleforge editor, 151st cut B group
// (2026-12-27): achievement / stat definition
// upgrade, mounted as a section of the existing
// Achievements / Profile panel (panels82
// draw_achievements_profile over achievement69),
// not a new panel: registry stays 68, the editor
// i18n table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over achievement69 (single
// counter/threshold/completion target per
// achievement, profile slots):
//   - stat definitions: id, display name, value
//     type (int / float), aggregation (counter /
//     maximum / incremental), default value and
//     authored bounds;
//   - achievement definitions: id, name,
//     description, icon placeholder name, hidden
//     flag, points, a condition list (stat
//     threshold comparisons >= > <= < == !=)
//     combined with AND or OR, and prerequisite
//     achievement references;
//   - progress evaluation as a pure function over
//     authored stat values: current value, target
//     value, percent (basis points), conditions
//     met / total, prerequisite blocking and the
//     unlock verdict. An achievement whose
//     references dangle or cycle withholds its
//     percent by name instead of inventing one;
//   - diagnostics, not structural invalidity
//     (mixer149 paradigm): duplicate stat /
//     achievement ids, dangling stat references,
//     dangling / self / cyclic prerequisites,
//     invalid thresholds (non-integral on an int
//     stat, outside the stat bounds, trivially
//     satisfied counter thresholds), empty
//     condition lists, duplicate conditions /
//     prerequisites, empty name / description /
//     icon text, invalid points, invalid stat
//     bounds and stat-value defects are listed by
//     name and can be healed one at a time until
//     summary ok;
//   - every edit transactional: the candidate is
//     validated whole and refused by name if it
//     would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize151). Pre-existing
//     diagnostics never block unrelated heals.
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings /
//     count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: platform achievement sync
// NOT_DONE (nothing here talks to Steam / Epic /
// console services), persistence NOT_DONE
// (serialize151 is canonical in-memory text, not
// a saved format; nothing reads or writes files;
// icon names are placeholders, no icon asset is
// loaded), real window / real click / GPU
// NOT_VERIFIED. A3 unauthorized, no AiPolicy
// widened, no claim of surpassing UE.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

namespace wf::editor::achievement151 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInAchievementPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kPlatformSyncDone = false;
inline constexpr bool kAuthoredDefinitionsOnly = true;
inline constexpr std::size_t kAppPanelCount151 = 68;
inline constexpr std::size_t kI18nEntryCount151 = 114;
inline constexpr std::size_t kCjkMergeCount151 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxStats151 = 256;
inline constexpr std::size_t kMaxAchievements151 = 512;
inline constexpr std::size_t kMaxConditions151 = 16;
inline constexpr std::size_t kMaxPrerequisites151 = 16;
inline constexpr std::size_t kMaxValues151 = 256;
inline constexpr std::size_t kMaxIdLength151 = 64;
inline constexpr std::size_t kMaxTextLength151 = 256;
inline constexpr int kMaxPoints151 = 1000;
inline constexpr double kMaxMagnitude151 = 1.0e15;

enum class StatValueType151 { Int, Float };
enum class StatAggregation151 {
  Counter,     // accumulates, never decreases
  Maximum,     // keeps the peak observed value
  Incremental  // sum of signed deltas
};
enum class Comparison151 {
  GreaterEqual,
  Greater,
  LessEqual,
  Less,
  Equal,
  NotEqual
};
enum class Combine151 { And, Or };

inline const char* stat_value_type_name151(
    StatValueType151 type) {
  switch (type) {
    case StatValueType151::Int: return "int";
    case StatValueType151::Float: return "float";
  }
  return "unknown";
}
inline const char* stat_aggregation_name151(
    StatAggregation151 aggregation) {
  switch (aggregation) {
    case StatAggregation151::Counter: return "counter";
    case StatAggregation151::Maximum: return "maximum";
    case StatAggregation151::Incremental:
      return "incremental";
  }
  return "unknown";
}
inline const char* comparison_name151(
    Comparison151 comparison) {
  switch (comparison) {
    case Comparison151::GreaterEqual: return "ge";
    case Comparison151::Greater: return "gt";
    case Comparison151::LessEqual: return "le";
    case Comparison151::Less: return "lt";
    case Comparison151::Equal: return "eq";
    case Comparison151::NotEqual: return "ne";
  }
  return "unknown";
}
inline const char* comparison_symbol151(
    Comparison151 comparison) {
  switch (comparison) {
    case Comparison151::GreaterEqual: return ">=";
    case Comparison151::Greater: return ">";
    case Comparison151::LessEqual: return "<=";
    case Comparison151::Less: return "<";
    case Comparison151::Equal: return "==";
    case Comparison151::NotEqual: return "!=";
  }
  return "?";
}
inline const char* combine_name151(Combine151 combine) {
  switch (combine) {
    case Combine151::And: return "and";
    case Combine151::Or: return "or";
  }
  return "unknown";
}

enum class DiagnosticKind151 {
  DuplicateStatId,
  DuplicateAchievementId,
  DanglingStatReference,
  DanglingPrerequisite,
  SelfPrerequisite,
  CyclicPrerequisite,
  InvalidThreshold,
  EmptyConditions,
  DuplicateCondition,
  DuplicatePrerequisite,
  EmptyAchievementText,
  InvalidPoints,
  StatBoundsInvalid,
  DuplicateStatValue,
  DanglingStatValue,
  StatValueOutOfBounds,
  StatValueTypeMismatch,
};

inline const char* diagnostic_kind_name151(
    DiagnosticKind151 kind) {
  switch (kind) {
    case DiagnosticKind151::DuplicateStatId:
      return "DuplicateStatId";
    case DiagnosticKind151::DuplicateAchievementId:
      return "DuplicateAchievementId";
    case DiagnosticKind151::DanglingStatReference:
      return "DanglingStatReference";
    case DiagnosticKind151::DanglingPrerequisite:
      return "DanglingPrerequisite";
    case DiagnosticKind151::SelfPrerequisite:
      return "SelfPrerequisite";
    case DiagnosticKind151::CyclicPrerequisite:
      return "CyclicPrerequisite";
    case DiagnosticKind151::InvalidThreshold:
      return "InvalidThreshold";
    case DiagnosticKind151::EmptyConditions:
      return "EmptyConditions";
    case DiagnosticKind151::DuplicateCondition:
      return "DuplicateCondition";
    case DiagnosticKind151::DuplicatePrerequisite:
      return "DuplicatePrerequisite";
    case DiagnosticKind151::EmptyAchievementText:
      return "EmptyAchievementText";
    case DiagnosticKind151::InvalidPoints:
      return "InvalidPoints";
    case DiagnosticKind151::StatBoundsInvalid:
      return "StatBoundsInvalid";
    case DiagnosticKind151::DuplicateStatValue:
      return "DuplicateStatValue";
    case DiagnosticKind151::DanglingStatValue:
      return "DanglingStatValue";
    case DiagnosticKind151::StatValueOutOfBounds:
      return "StatValueOutOfBounds";
    case DiagnosticKind151::StatValueTypeMismatch:
      return "StatValueTypeMismatch";
  }
  return "UnknownDiagnostic";
}

namespace detail {
inline std::string err151(const char* name,
                          const std::string& ctx) {
  return std::string("Achievement151") + name + ":" + ctx;
}
// Dotted id: segments of [a-z0-9_], no empty
// segment, must not start with a digit.
inline bool valid_id151(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength151)
    return false;
  if (id.front() >= '0' && id.front() <= '9') return false;
  std::size_t begin = 0;
  while (begin <= id.size()) {
    const std::size_t dot = id.find('.', begin);
    const std::size_t end =
        dot == std::string::npos ? id.size() : dot;
    if (end == begin) return false;
    for (std::size_t i = begin; i < end; ++i) {
      const char c = id[i];
      const bool ok = (c >= 'a' && c <= 'z') ||
                      (c >= '0' && c <= '9') || c == '_';
      if (!ok) return false;
    }
    if (dot == std::string::npos) break;
    begin = dot + 1;
  }
  return true;
}
// Icon placeholder name: path-like segments of
// [a-z0-9_-] joined by '/', no empty segment and
// no ".." (it names a placeholder, never a file
// that is loaded here).
inline bool valid_icon151(const std::string& icon) {
  if (icon.empty() || icon.size() > kMaxIdLength151)
    return false;
  std::size_t begin = 0;
  while (begin <= icon.size()) {
    const std::size_t slash = icon.find('/', begin);
    const std::size_t end =
        slash == std::string::npos ? icon.size() : slash;
    if (end == begin) return false;
    for (std::size_t i = begin; i < end; ++i) {
      const char c = icon[i];
      const bool ok = (c >= 'a' && c <= 'z') ||
                      (c >= '0' && c <= '9') || c == '_' ||
                      c == '-';
      if (!ok) return false;
    }
    if (slash == std::string::npos) break;
    begin = slash + 1;
  }
  return true;
}
inline bool blank151(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool finite_magnitude151(double value) {
  return std::isfinite(value) &&
         std::fabs(value) <= kMaxMagnitude151;
}
inline bool integral151(double value) {
  return std::isfinite(value) &&
         std::floor(value) == value;
}
inline std::string fmt_number151(double value) {
  char buf[40];
  std::snprintf(buf, sizeof(buf), "%.17g",
                value == 0.0 ? 0.0 : value);
  return buf;
}
inline std::string fmt_short151(double value) {
  char buf[40];
  std::snprintf(buf, sizeof(buf), "%g",
                value == 0.0 ? 0.0 : value);
  return buf;
}
inline std::string join151(
    const std::vector<std::string>& parts,
    const char* sep) {
  std::string out;
  for (std::size_t i = 0; i < parts.size(); ++i) {
    if (i != 0) out += sep;
    out += parts[i];
  }
  return out;
}
}  // namespace detail

// ---- Model -----------------------------------------
struct StatDef151 {
  std::string id;
  std::string name;
  StatValueType151 value_type = StatValueType151::Int;
  StatAggregation151 aggregation =
      StatAggregation151::Counter;
  double default_value = 0.0;
  double min_value = 0.0;
  double max_value = 1000000.0;
  bool operator==(const StatDef151& o) const {
    return id == o.id && name == o.name &&
           value_type == o.value_type &&
           aggregation == o.aggregation &&
           default_value == o.default_value &&
           min_value == o.min_value &&
           max_value == o.max_value;
  }
};

struct Condition151 {
  std::string stat_id;
  Comparison151 comparison = Comparison151::GreaterEqual;
  double threshold = 1.0;
  bool operator==(const Condition151& o) const {
    return stat_id == o.stat_id &&
           comparison == o.comparison &&
           threshold == o.threshold;
  }
};

struct AchievementDef151 {
  std::string id;
  std::string name;
  std::string description;
  // Placeholder icon name only; no asset is loaded.
  std::string icon;
  bool hidden = false;
  int points = 0;
  Combine151 combine = Combine151::And;
  std::vector<Condition151> conditions;
  std::vector<std::string> prerequisites;
  bool operator==(const AchievementDef151& o) const {
    return id == o.id && name == o.name &&
           description == o.description && icon == o.icon &&
           hidden == o.hidden && points == o.points &&
           combine == o.combine &&
           conditions == o.conditions &&
           prerequisites == o.prerequisites;
  }
};

// Authored current value for one stat, used by the
// pure progress evaluation. Not a saved profile.
struct StatValue151 {
  std::string stat_id;
  double value = 0.0;
  bool operator==(const StatValue151& o) const {
    return stat_id == o.stat_id && value == o.value;
  }
};

struct State151 {
  std::vector<StatDef151> stats;
  std::vector<AchievementDef151> achievements;
  std::vector<StatValue151> values;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First definition wins; later duplicates are a
  // DuplicateStatId / DuplicateAchievementId
  // diagnostic, never silently used.
  const StatDef151* find_stat(const std::string& id) const {
    for (const StatDef151& stat : stats)
      if (stat.id == id) return &stat;
    return nullptr;
  }
  const AchievementDef151* find_achievement(
      const std::string& id) const {
    for (const AchievementDef151& def : achievements)
      if (def.id == id) return &def;
    return nullptr;
  }
  const StatValue151* find_value(
      const std::string& stat_id) const {
    for (const StatValue151& value : values)
      if (value.stat_id == stat_id) return &value;
    return nullptr;
  }
  bool operator==(const State151& o) const {
    return stats == o.stats &&
           achievements == o.achievements &&
           values == o.values &&
           authored_only == o.authored_only;
  }
};

inline State151 make_default_state151() { return State151(); }

// Structural validation only. Duplicate ids,
// dangling references, cycles, invalid thresholds
// and friends are diagnostics (below), not
// structural invalidity, so a diagnostic state
// still validates and round-trips.
inline std::string validate_state151(const State151& state) {
  if (!state.authored_only)
    return detail::err151("AuthoredOnlyRequired",
                          "authored_only=0");
  if (state.stats.size() > kMaxStats151)
    return detail::err151(
        "StatCapacity",
        "stats=" + std::to_string(state.stats.size()) +
            ":max=" + std::to_string(kMaxStats151));
  if (state.achievements.size() > kMaxAchievements151)
    return detail::err151(
        "AchievementCapacity",
        "achievements=" +
            std::to_string(state.achievements.size()) +
            ":max=" + std::to_string(kMaxAchievements151));
  if (state.values.size() > kMaxValues151)
    return detail::err151(
        "ValueCapacity",
        "values=" + std::to_string(state.values.size()) +
            ":max=" + std::to_string(kMaxValues151));
  const auto text_ok = [](const std::string& text) {
    if (text.size() > kMaxTextLength151) return false;
    for (char c : text) {
      const unsigned char byte =
          static_cast<unsigned char>(c);
      if (byte < 0x20 || byte == 0x7f) return false;
    }
    return true;
  };
  for (const StatDef151& stat : state.stats) {
    if (!detail::valid_id151(stat.id))
      return detail::err151("StatIdShape", "stat=" + stat.id);
    if (!text_ok(stat.name))
      return detail::err151("StatNameShape",
                            "stat=" + stat.id);
    if (!detail::finite_magnitude151(stat.default_value) ||
        !detail::finite_magnitude151(stat.min_value) ||
        !detail::finite_magnitude151(stat.max_value))
      return detail::err151("StatNumberRange",
                            "stat=" + stat.id);
  }
  for (const AchievementDef151& def : state.achievements) {
    if (!detail::valid_id151(def.id))
      return detail::err151("AchievementIdShape",
                            "achievement=" + def.id);
    if (!text_ok(def.name) || !text_ok(def.description))
      return detail::err151("AchievementTextShape",
                            "achievement=" + def.id);
    if (!def.icon.empty() && !detail::valid_icon151(def.icon))
      return detail::err151(
          "AchievementIconShape",
          "achievement=" + def.id + ":icon=" + def.icon);
    if (def.points < -100000 || def.points > 100000)
      return detail::err151(
          "AchievementPointsRange",
          "achievement=" + def.id +
              ":points=" + std::to_string(def.points));
    if (def.conditions.size() > kMaxConditions151)
      return detail::err151(
          "ConditionCapacity",
          "achievement=" + def.id + ":conditions=" +
              std::to_string(def.conditions.size()) +
              ":max=" + std::to_string(kMaxConditions151));
    if (def.prerequisites.size() > kMaxPrerequisites151)
      return detail::err151(
          "PrerequisiteCapacity",
          "achievement=" + def.id + ":prerequisites=" +
              std::to_string(def.prerequisites.size()) +
              ":max=" +
              std::to_string(kMaxPrerequisites151));
    for (const Condition151& condition : def.conditions) {
      if (!detail::valid_id151(condition.stat_id))
        return detail::err151(
            "ConditionStatShape",
            "achievement=" + def.id +
                ":stat=" + condition.stat_id);
      if (!detail::finite_magnitude151(condition.threshold))
        return detail::err151(
            "ConditionThresholdRange",
            "achievement=" + def.id +
                ":stat=" + condition.stat_id);
    }
    for (const std::string& prerequisite : def.prerequisites)
      if (!detail::valid_id151(prerequisite))
        return detail::err151(
            "PrerequisiteShape",
            "achievement=" + def.id +
                ":prerequisite=" + prerequisite);
  }
  for (const StatValue151& value : state.values) {
    if (!detail::valid_id151(value.stat_id))
      return detail::err151("ValueStatShape",
                            "stat=" + value.stat_id);
    if (!detail::finite_magnitude151(value.value))
      return detail::err151("ValueNumberRange",
                            "stat=" + value.stat_id);
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic151 {
  DiagnosticKind151 kind =
      DiagnosticKind151::DuplicateStatId;
  std::string subject;    // stat or achievement id
  std::string reference;  // stat / prerequisite / field
  int index = -1;         // condition/prereq/value index
  std::string detail;     // full named line
};

namespace detail {
inline Diagnostic151 make_diagnostic151(
    DiagnosticKind151 kind, const std::string& subject,
    const std::string& reference, int index,
    const std::string& ctx) {
  Diagnostic151 out;
  out.kind = kind;
  out.subject = subject;
  out.reference = reference;
  out.index = index;
  out.detail =
      err151(diagnostic_kind_name151(kind), ctx);
  return out;
}
// Why a threshold is invalid against its stat, or
// "" when valid. Named reasons, never guessed.
inline std::string threshold_defect151(
    const StatDef151& stat, const Condition151& condition) {
  if (stat.value_type == StatValueType151::Int &&
      !integral151(condition.threshold))
    return "non_integral_threshold_on_int_stat";
  if (condition.threshold < stat.min_value ||
      condition.threshold > stat.max_value)
    return "threshold_outside_stat_bounds";
  // A counter/maximum >= or > threshold at or below
  // the stat minimum is satisfied before any play.
  if ((stat.aggregation == StatAggregation151::Counter ||
       stat.aggregation == StatAggregation151::Maximum) &&
      (condition.comparison ==
           Comparison151::GreaterEqual ||
       condition.comparison == Comparison151::Greater) &&
      condition.threshold <= stat.min_value)
    return "trivially_satisfied_threshold";
  return "";
}
// Why stat bounds/default are invalid, or "".
inline std::string stat_bounds_defect151(
    const StatDef151& stat) {
  if (stat.min_value > stat.max_value)
    return "min_above_max";
  if (stat.default_value < stat.min_value ||
      stat.default_value > stat.max_value)
    return "default_outside_bounds";
  if (stat.value_type == StatValueType151::Int &&
      (!integral151(stat.min_value) ||
       !integral151(stat.max_value) ||
       !integral151(stat.default_value)))
    return "non_integral_bound_on_int_stat";
  if (stat.aggregation == StatAggregation151::Counter &&
      stat.min_value < 0.0)
    return "counter_min_below_zero";
  return "";
}
// Achievements that sit on a prerequisite cycle
// (reachable from themselves through prerequisite
// edges to existing, non-self achievements).
inline std::set<std::string> cyclic_achievements151(
    const State151& state) {
  std::set<std::string> cyclic;
  std::set<std::string> seen_ids;
  for (const AchievementDef151& def : state.achievements) {
    if (!seen_ids.insert(def.id).second) continue;
    // DFS from def's prerequisites looking for def.
    std::vector<std::string> stack;
    std::set<std::string> visited;
    for (const std::string& pre : def.prerequisites)
      if (pre != def.id) stack.push_back(pre);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      if (at == def.id) {
        cyclic.insert(def.id);
        break;
      }
      if (!visited.insert(at).second) continue;
      const AchievementDef151* node =
          state.find_achievement(at);
      if (node == nullptr) continue;
      for (const std::string& pre : node->prerequisites)
        if (pre != at) stack.push_back(pre);
    }
  }
  return cyclic;
}
}  // namespace detail

inline std::vector<Diagnostic151> diagnostics151(
    const State151& state) {
  std::vector<Diagnostic151> out;
  // Duplicate stat ids (one per id, count named).
  {
    std::map<std::string, std::size_t> counts;
    for (const StatDef151& stat : state.stats)
      ++counts[stat.id];
    for (const auto& row : counts)
      if (row.second > 1)
        out.push_back(detail::make_diagnostic151(
            DiagnosticKind151::DuplicateStatId, row.first,
            "", -1,
            "stat=" + row.first + ":count=" +
                std::to_string(row.second)));
  }
  // Stat bounds, first occurrence per id.
  {
    std::set<std::string> seen;
    for (const StatDef151& stat : state.stats) {
      if (!seen.insert(stat.id).second) continue;
      const std::string defect =
          detail::stat_bounds_defect151(stat);
      if (!defect.empty())
        out.push_back(detail::make_diagnostic151(
            DiagnosticKind151::StatBoundsInvalid, stat.id,
            "", -1,
            "stat=" + stat.id + ":defect=" + defect +
                ":default=" +
                detail::fmt_short151(stat.default_value) +
                ":min=" +
                detail::fmt_short151(stat.min_value) +
                ":max=" +
                detail::fmt_short151(stat.max_value)));
      if (detail::blank151(stat.name))
        out.push_back(detail::make_diagnostic151(
            DiagnosticKind151::EmptyAchievementText,
            stat.id, "stat_name", -1,
            "stat=" + stat.id + ":field=stat_name"));
    }
  }
  // Duplicate achievement ids.
  {
    std::map<std::string, std::size_t> counts;
    for (const AchievementDef151& def : state.achievements)
      ++counts[def.id];
    for (const auto& row : counts)
      if (row.second > 1)
        out.push_back(detail::make_diagnostic151(
            DiagnosticKind151::DuplicateAchievementId,
            row.first, "", -1,
            "achievement=" + row.first + ":count=" +
                std::to_string(row.second)));
  }
  // Per-achievement defects, first occurrence per id
  // (duplicates already named above).
  {
    std::set<std::string> seen;
    for (const AchievementDef151& def : state.achievements) {
      if (!seen.insert(def.id).second) continue;
      if (detail::blank151(def.name))
        out.push_back(detail::make_diagnostic151(
            DiagnosticKind151::EmptyAchievementText, def.id,
            "name", -1,
            "achievement=" + def.id + ":field=name"));
      if (detail::blank151(def.description))
        out.push_back(detail::make_diagnostic151(
            DiagnosticKind151::EmptyAchievementText, def.id,
            "description", -1,
            "achievement=" + def.id +
                ":field=description"));
      if (detail::blank151(def.icon))
        out.push_back(detail::make_diagnostic151(
            DiagnosticKind151::EmptyAchievementText, def.id,
            "icon", -1,
            "achievement=" + def.id + ":field=icon"));
      if (def.points < 0 || def.points > kMaxPoints151)
        out.push_back(detail::make_diagnostic151(
            DiagnosticKind151::InvalidPoints, def.id, "",
            -1,
            "achievement=" + def.id + ":points=" +
                std::to_string(def.points) + ":range=0.." +
                std::to_string(kMaxPoints151)));
      if (def.conditions.empty())
        out.push_back(detail::make_diagnostic151(
            DiagnosticKind151::EmptyConditions, def.id, "",
            -1, "achievement=" + def.id));
      for (std::size_t i = 0; i < def.conditions.size();
           ++i) {
        const Condition151& condition = def.conditions[i];
        bool duplicate = false;
        for (std::size_t j = 0; j < i; ++j)
          if (def.conditions[j] == condition)
            duplicate = true;
        if (duplicate) {
          out.push_back(detail::make_diagnostic151(
              DiagnosticKind151::DuplicateCondition, def.id,
              condition.stat_id, static_cast<int>(i),
              "achievement=" + def.id +
                  ":stat=" + condition.stat_id +
                  ":condition=" + std::to_string(i)));
          continue;
        }
        const StatDef151* stat =
            state.find_stat(condition.stat_id);
        if (stat == nullptr) {
          out.push_back(detail::make_diagnostic151(
              DiagnosticKind151::DanglingStatReference,
              def.id, condition.stat_id,
              static_cast<int>(i),
              "achievement=" + def.id +
                  ":stat=" + condition.stat_id +
                  ":condition=" + std::to_string(i)));
          continue;
        }
        const std::string defect =
            detail::threshold_defect151(*stat, condition);
        if (!defect.empty())
          out.push_back(detail::make_diagnostic151(
              DiagnosticKind151::InvalidThreshold, def.id,
              condition.stat_id, static_cast<int>(i),
              "achievement=" + def.id +
                  ":stat=" + condition.stat_id +
                  ":condition=" + std::to_string(i) +
                  ":comparison=" +
                  comparison_symbol151(condition.comparison) +
                  ":threshold=" +
                  detail::fmt_short151(condition.threshold) +
                  ":defect=" + defect));
      }
      for (std::size_t i = 0; i < def.prerequisites.size();
           ++i) {
        const std::string& pre = def.prerequisites[i];
        bool duplicate = false;
        for (std::size_t j = 0; j < i; ++j)
          if (def.prerequisites[j] == pre) duplicate = true;
        if (duplicate) {
          out.push_back(detail::make_diagnostic151(
              DiagnosticKind151::DuplicatePrerequisite,
              def.id, pre, static_cast<int>(i),
              "achievement=" + def.id +
                  ":prerequisite=" + pre +
                  ":index=" + std::to_string(i)));
          continue;
        }
        if (pre == def.id) {
          out.push_back(detail::make_diagnostic151(
              DiagnosticKind151::SelfPrerequisite, def.id,
              pre, static_cast<int>(i),
              "achievement=" + def.id +
                  ":prerequisite=" + pre));
          continue;
        }
        if (state.find_achievement(pre) == nullptr)
          out.push_back(detail::make_diagnostic151(
              DiagnosticKind151::DanglingPrerequisite,
              def.id, pre, static_cast<int>(i),
              "achievement=" + def.id +
                  ":prerequisite=" + pre));
      }
    }
  }
  // Prerequisite cycles (one per achievement on a
  // cycle, in authored order).
  {
    const std::set<std::string> cyclic =
        detail::cyclic_achievements151(state);
    std::set<std::string> seen;
    for (const AchievementDef151& def : state.achievements) {
      if (!seen.insert(def.id).second) continue;
      if (cyclic.count(def.id) == 0) continue;
      std::vector<std::string> edges;
      for (const std::string& pre : def.prerequisites)
        if (pre != def.id &&
            state.find_achievement(pre) != nullptr)
          edges.push_back(pre);
      out.push_back(detail::make_diagnostic151(
          DiagnosticKind151::CyclicPrerequisite, def.id,
          edges.empty() ? std::string() : edges.front(),
          -1,
          "achievement=" + def.id + ":prerequisites=[" +
              detail::join151(edges, ",") + "]"));
    }
  }
  // Stat-value defects.
  {
    std::map<std::string, std::size_t> counts;
    for (const StatValue151& value : state.values)
      ++counts[value.stat_id];
    for (const auto& row : counts)
      if (row.second > 1)
        out.push_back(detail::make_diagnostic151(
            DiagnosticKind151::DuplicateStatValue,
            row.first, "", -1,
            "stat=" + row.first + ":count=" +
                std::to_string(row.second)));
    std::set<std::string> seen;
    for (std::size_t i = 0; i < state.values.size(); ++i) {
      const StatValue151& value = state.values[i];
      if (!seen.insert(value.stat_id).second) continue;
      const StatDef151* stat =
          state.find_stat(value.stat_id);
      if (stat == nullptr) {
        out.push_back(detail::make_diagnostic151(
            DiagnosticKind151::DanglingStatValue,
            value.stat_id, "", static_cast<int>(i),
            "stat=" + value.stat_id));
        continue;
      }
      if (stat->value_type == StatValueType151::Int &&
          !detail::integral151(value.value))
        out.push_back(detail::make_diagnostic151(
            DiagnosticKind151::StatValueTypeMismatch,
            value.stat_id, "", static_cast<int>(i),
            "stat=" + value.stat_id + ":value=" +
                detail::fmt_short151(value.value) +
                ":defect=non_integral_value_on_int_stat"));
      if (value.value < stat->min_value ||
          value.value > stat->max_value)
        out.push_back(detail::make_diagnostic151(
            DiagnosticKind151::StatValueOutOfBounds,
            value.stat_id, "", static_cast<int>(i),
            "stat=" + value.stat_id + ":value=" +
                detail::fmt_short151(value.value) +
                ":min=" +
                detail::fmt_short151(stat->min_value) +
                ":max=" +
                detail::fmt_short151(stat->max_value)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count151(
    const State151& state) {
  return diagnostics151(state).size();
}

// ---- Progress evaluation (pure) --------------------
inline bool comparison_holds151(Comparison151 comparison,
                                double value,
                                double threshold) {
  switch (comparison) {
    case Comparison151::GreaterEqual:
      return value >= threshold;
    case Comparison151::Greater: return value > threshold;
    case Comparison151::LessEqual:
      return value <= threshold;
    case Comparison151::Less: return value < threshold;
    case Comparison151::Equal: return value == threshold;
    case Comparison151::NotEqual:
      return value != threshold;
  }
  return false;
}

// Per-condition progress fraction in [0,1]. A held
// comparison is 1; otherwise the fraction is the
// authored value's approach to the threshold
// (clamped, never invented beyond the numbers).
inline double condition_fraction151(
    const Condition151& condition, double value) {
  if (comparison_holds151(condition.comparison, value,
                          condition.threshold))
    return 1.0;
  const double threshold = condition.threshold;
  double fraction = 0.0;
  switch (condition.comparison) {
    case Comparison151::GreaterEqual:
    case Comparison151::Greater:
      fraction = threshold > 0.0 ? value / threshold : 0.0;
      break;
    case Comparison151::LessEqual:
    case Comparison151::Less:
      fraction = value > 0.0 ? threshold / value : 0.0;
      break;
    case Comparison151::Equal: {
      const double scale =
          std::max(1.0, std::fabs(threshold));
      fraction =
          1.0 - std::fabs(value - threshold) / scale;
      break;
    }
    case Comparison151::NotEqual:
      fraction = 0.0;
      break;
  }
  return std::clamp(fraction, 0.0, 1.0);
}

struct Progress151 {
  std::string achievement_id;
  bool known = false;  // false: withheld, named below
  bool unlocked = false;
  bool conditions_met = false;
  bool blocked_by_prerequisite = false;
  std::string blocking_prerequisite;
  std::size_t conditions_satisfied = 0;
  std::size_t conditions_total = 0;
  // Bottleneck condition (AND: lowest fraction,
  // OR: highest) carries current / target.
  std::string bottleneck_stat;
  double current_value = 0.0;
  double target_value = 0.0;
  std::size_t basis_points = 0;  // 10000 = 100.00%
  double percent = 0.0;
  std::string status;  // "unlocked"/"in_progress"/named
};

namespace detail {
inline Progress151 evaluate151(
    const State151& state, const std::string& id,
    std::set<std::string>* visiting) {
  Progress151 out;
  out.achievement_id = id;
  const AchievementDef151* def =
      state.find_achievement(id);
  if (def == nullptr) {
    out.status = err151("ProgressWithheld",
                        "achievement=" + id +
                            ":reason=achievement_unknown");
    return out;
  }
  if (!visiting->insert(id).second) {
    out.status = err151("ProgressWithheld",
                        "achievement=" + id +
                            ":reason=cyclic_prerequisite");
    return out;
  }
  out.conditions_total = def->conditions.size();
  if (def->conditions.empty()) {
    out.status = err151("ProgressWithheld",
                        "achievement=" + id +
                            ":reason=empty_conditions");
    visiting->erase(id);
    return out;
  }
  double bottleneck_fraction =
      def->combine == Combine151::And ? 2.0 : -1.0;
  bool all_met = true;
  bool any_met = false;
  for (const Condition151& condition : def->conditions) {
    const StatDef151* stat =
        state.find_stat(condition.stat_id);
    if (stat == nullptr) {
      out.status = err151(
          "ProgressWithheld",
          "achievement=" + id +
              ":reason=dangling_stat_reference:stat=" +
              condition.stat_id);
      visiting->erase(id);
      return out;
    }
    const StatValue151* authored =
        state.find_value(condition.stat_id);
    const double value = authored != nullptr
                             ? authored->value
                             : stat->default_value;
    const bool holds = comparison_holds151(
        condition.comparison, value, condition.threshold);
    if (holds) {
      ++out.conditions_satisfied;
      any_met = true;
    } else {
      all_met = false;
    }
    const double fraction =
        condition_fraction151(condition, value);
    const bool is_bottleneck =
        def->combine == Combine151::And
            ? fraction < bottleneck_fraction
            : fraction > bottleneck_fraction;
    if (is_bottleneck) {
      bottleneck_fraction = fraction;
      out.bottleneck_stat = condition.stat_id;
      out.current_value = value;
      out.target_value = condition.threshold;
    }
  }
  out.conditions_met =
      def->combine == Combine151::And ? all_met : any_met;
  out.basis_points = static_cast<std::size_t>(
      std::llround(bottleneck_fraction * 10000.0));
  out.percent =
      static_cast<double>(out.basis_points) / 100.0;
  // Prerequisites gate the unlock verdict, never the
  // authored progress numbers above.
  for (const std::string& pre : def->prerequisites) {
    if (pre == id) {
      out.status = err151("ProgressWithheld",
                          "achievement=" + id +
                              ":reason=self_prerequisite");
      visiting->erase(id);
      return out;
    }
    if (state.find_achievement(pre) == nullptr) {
      out.status = err151(
          "ProgressWithheld",
          "achievement=" + id +
              ":reason=dangling_prerequisite:"
              "prerequisite=" +
              pre);
      visiting->erase(id);
      return out;
    }
    const Progress151 pre_progress =
        evaluate151(state, pre, visiting);
    if (!pre_progress.known) {
      out.status = err151(
          "ProgressWithheld",
          "achievement=" + id +
              ":reason=prerequisite_withheld:"
              "prerequisite=" +
              pre);
      visiting->erase(id);
      return out;
    }
    if (!pre_progress.unlocked &&
        !out.blocked_by_prerequisite) {
      out.blocked_by_prerequisite = true;
      out.blocking_prerequisite = pre;
    }
  }
  visiting->erase(id);
  out.known = true;
  out.unlocked =
      out.conditions_met && !out.blocked_by_prerequisite;
  out.status = out.unlocked
                   ? "unlocked"
                   : out.blocked_by_prerequisite
                         ? "blocked_by_prerequisite:" +
                               out.blocking_prerequisite
                         : "in_progress";
  return out;
}
}  // namespace detail

inline Progress151 evaluate_progress151(
    const State151& state, const std::string& id) {
  std::set<std::string> visiting;
  return detail::evaluate151(state, id, &visiting);
}

inline std::vector<Progress151> progress_rows151(
    const State151& state) {
  std::vector<Progress151> rows;
  std::set<std::string> seen;
  for (const AchievementDef151& def : state.achievements) {
    if (!seen.insert(def.id).second) continue;
    rows.push_back(evaluate_progress151(state, def.id));
  }
  return rows;
}

// ---- Rows / summary --------------------------------
struct StatRow151 {
  std::string id;
  std::string name;
  std::string value_type;
  std::string aggregation;
  double default_value = 0.0;
  double min_value = 0.0;
  double max_value = 0.0;
  bool has_value = false;
  double current_value = 0.0;
  std::string status;
};

struct AchievementRow151 {
  std::string id;
  std::string name;
  std::string icon;
  bool hidden = false;
  int points = 0;
  std::string combine;
  std::size_t condition_count = 0;
  std::size_t prerequisite_count = 0;
  Progress151 progress;
  std::string status;
};

struct Summary151 {
  std::size_t stat_count = 0;
  std::size_t achievement_count = 0;
  std::size_t value_count = 0;
  std::size_t hidden_count = 0;
  int total_points = 0;
  std::size_t unlocked_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t duplicate_count = 0;
  std::size_t dangling_count = 0;
  std::size_t cycle_count = 0;
  std::size_t threshold_count = 0;
  std::string status;  // "ok" or "N diagnostics"
};

inline std::vector<StatRow151> stat_rows151(
    const State151& state) {
  const std::vector<Diagnostic151> diagnostics =
      diagnostics151(state);
  std::vector<StatRow151> rows;
  for (const StatDef151& stat : state.stats) {
    StatRow151 row;
    row.id = stat.id;
    row.name = stat.name;
    row.value_type = stat_value_type_name151(stat.value_type);
    row.aggregation =
        stat_aggregation_name151(stat.aggregation);
    row.default_value = stat.default_value;
    row.min_value = stat.min_value;
    row.max_value = stat.max_value;
    const StatValue151* value = state.find_value(stat.id);
    row.has_value = value != nullptr;
    row.current_value =
        value != nullptr ? value->value : stat.default_value;
    std::vector<std::string> kinds;
    for (const Diagnostic151& diagnostic : diagnostics)
      if (diagnostic.subject == stat.id &&
          (diagnostic.kind ==
               DiagnosticKind151::DuplicateStatId ||
           diagnostic.kind ==
               DiagnosticKind151::StatBoundsInvalid ||
           diagnostic.kind ==
               DiagnosticKind151::DuplicateStatValue ||
           diagnostic.kind ==
               DiagnosticKind151::DanglingStatValue ||
           diagnostic.kind ==
               DiagnosticKind151::StatValueOutOfBounds ||
           diagnostic.kind ==
               DiagnosticKind151::StatValueTypeMismatch))
        kinds.push_back(
            diagnostic_kind_name151(diagnostic.kind));
    row.status =
        kinds.empty() ? "ok" : detail::join151(kinds, ",");
    rows.push_back(row);
  }
  return rows;
}

inline std::vector<AchievementRow151> achievement_rows151(
    const State151& state) {
  const std::vector<Diagnostic151> diagnostics =
      diagnostics151(state);
  std::vector<AchievementRow151> rows;
  for (const AchievementDef151& def : state.achievements) {
    AchievementRow151 row;
    row.id = def.id;
    row.name = def.name;
    row.icon = def.icon;
    row.hidden = def.hidden;
    row.points = def.points;
    row.combine = combine_name151(def.combine);
    row.condition_count = def.conditions.size();
    row.prerequisite_count = def.prerequisites.size();
    row.progress = evaluate_progress151(state, def.id);
    std::vector<std::string> kinds;
    for (const Diagnostic151& diagnostic : diagnostics)
      if (diagnostic.subject == def.id)
        kinds.push_back(
            diagnostic_kind_name151(diagnostic.kind));
    row.status =
        kinds.empty() ? "ok" : detail::join151(kinds, ",");
    rows.push_back(row);
  }
  return rows;
}

inline Summary151 summary151(const State151& state) {
  Summary151 summary;
  summary.stat_count = state.stats.size();
  summary.achievement_count = state.achievements.size();
  summary.value_count = state.values.size();
  std::set<std::string> seen;
  for (const AchievementDef151& def : state.achievements) {
    if (!seen.insert(def.id).second) continue;
    if (def.hidden) ++summary.hidden_count;
    summary.total_points += def.points;
    if (evaluate_progress151(state, def.id).unlocked)
      ++summary.unlocked_count;
  }
  for (const Diagnostic151& diagnostic :
       diagnostics151(state)) {
    ++summary.diagnostic_count;
    switch (diagnostic.kind) {
      case DiagnosticKind151::DuplicateStatId:
      case DiagnosticKind151::DuplicateAchievementId:
      case DiagnosticKind151::DuplicateCondition:
      case DiagnosticKind151::DuplicatePrerequisite:
      case DiagnosticKind151::DuplicateStatValue:
        ++summary.duplicate_count;
        break;
      case DiagnosticKind151::DanglingStatReference:
      case DiagnosticKind151::DanglingPrerequisite:
      case DiagnosticKind151::DanglingStatValue:
        ++summary.dangling_count;
        break;
      case DiagnosticKind151::CyclicPrerequisite:
      case DiagnosticKind151::SelfPrerequisite:
        ++summary.cycle_count;
        break;
      case DiagnosticKind151::InvalidThreshold:
        ++summary.threshold_count;
        break;
      default:
        break;
    }
  }
  summary.status =
      summary.diagnostic_count == 0
          ? "ok"
          : std::to_string(summary.diagnostic_count) +
                " diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Disclosed authored example: 4 stats, 9
// achievement rows (8 distinct ids) and exactly 5
// diagnostics -- 1 duplicate achievement id
// (marathon twice), 1 dangling stat reference
// (broken_ref -> ghost_stat), 1 invalid threshold
// (accuracy >= 150 over a 0..100 stat) and 2
// cyclic prerequisites (loop_a <-> loop_b).
// Authored values unlock first_steps and
// combo_master; sharpshooter sits at 91.67%
// (OR bottleneck accuracy 82.5/90), marathon at
// 45.00% (4.5/10 hours). Icon names are
// placeholders; no platform sync is claimed.
inline State151 make_demo_state151() {
  State151 state;
  const auto add_stat = [&state](
                            const char* id, const char* name,
                            StatValueType151 type,
                            StatAggregation151 aggregation,
                            double default_value,
                            double min_value,
                            double max_value) {
    StatDef151 stat;
    stat.id = id;
    stat.name = name;
    stat.value_type = type;
    stat.aggregation = aggregation;
    stat.default_value = default_value;
    stat.min_value = min_value;
    stat.max_value = max_value;
    state.stats.push_back(stat);
  };
  add_stat("enemies_defeated", "Enemies defeated",
           StatValueType151::Int,
           StatAggregation151::Counter, 0.0, 0.0, 100000.0);
  add_stat("best_combo", "Best combo",
           StatValueType151::Int,
           StatAggregation151::Maximum, 0.0, 0.0, 999.0);
  add_stat("playtime_hours", "Playtime (hours)",
           StatValueType151::Float,
           StatAggregation151::Incremental, 0.0, 0.0,
           10000.0);
  add_stat("accuracy", "Accuracy (percent)",
           StatValueType151::Float,
           StatAggregation151::Maximum, 0.0, 0.0, 100.0);
  const auto add_achievement =
      [&state](const char* id, const char* name,
               const char* description, const char* icon,
               bool hidden, int points, Combine151 combine) {
        AchievementDef151 def;
        def.id = id;
        def.name = name;
        def.description = description;
        def.icon = icon;
        def.hidden = hidden;
        def.points = points;
        def.combine = combine;
        state.achievements.push_back(def);
        return state.achievements.size() - 1;
      };
  const auto add_condition =
      [&state](std::size_t at, const char* stat_id,
               Comparison151 comparison, double threshold) {
        Condition151 condition;
        condition.stat_id = stat_id;
        condition.comparison = comparison;
        condition.threshold = threshold;
        state.achievements[at].conditions.push_back(
            condition);
      };
  std::size_t at = add_achievement(
      "first_steps", "First Steps",
      "Defeat your first enemy", "icon_first_steps", false,
      10, Combine151::And);
  add_condition(at, "enemies_defeated",
                Comparison151::GreaterEqual, 1.0);
  at = add_achievement(
      "combo_master", "Combo Master",
      "Defeat 100 enemies with a 25 combo",
      "icon_combo_master", false, 50, Combine151::And);
  add_condition(at, "enemies_defeated",
                Comparison151::GreaterEqual, 100.0);
  add_condition(at, "best_combo",
                Comparison151::GreaterEqual, 25.0);
  state.achievements[at].prerequisites.push_back(
      "first_steps");
  at = add_achievement(
      "sharpshooter", "Sharpshooter",
      "Reach 90 percent accuracy or a 50 combo",
      "icon_sharpshooter", true, 75, Combine151::Or);
  add_condition(at, "accuracy",
                Comparison151::GreaterEqual, 90.0);
  add_condition(at, "best_combo",
                Comparison151::GreaterEqual, 50.0);
  state.achievements[at].prerequisites.push_back(
      "combo_master");
  at = add_achievement("marathon", "Marathon",
                       "Play for 10 hours", "icon_marathon",
                       false, 25, Combine151::And);
  add_condition(at, "playtime_hours",
                Comparison151::GreaterEqual, 10.0);
  at = add_achievement("marathon", "Marathon (copy)",
                       "Play for 10 hours", "icon_marathon",
                       false, 25, Combine151::And);
  add_condition(at, "playtime_hours",
                Comparison151::GreaterEqual, 10.0);
  at = add_achievement(
      "broken_ref", "Broken Reference",
      "References a stat that does not exist",
      "icon_broken_ref", false, 5, Combine151::And);
  add_condition(at, "ghost_stat",
                Comparison151::GreaterEqual, 5.0);
  at = add_achievement(
      "impossible_accuracy", "Impossible Accuracy",
      "Threshold above the stat maximum",
      "icon_impossible", false, 100, Combine151::And);
  add_condition(at, "accuracy",
                Comparison151::GreaterEqual, 150.0);
  at = add_achievement("loop_a", "Loop A",
                       "Prerequisite cycle member",
                       "icon_loop_a", false, 5,
                       Combine151::And);
  add_condition(at, "enemies_defeated",
                Comparison151::GreaterEqual, 10.0);
  state.achievements[at].prerequisites.push_back("loop_b");
  at = add_achievement("loop_b", "Loop B",
                       "Prerequisite cycle member",
                       "icon_loop_b", false, 5,
                       Combine151::And);
  add_condition(at, "enemies_defeated",
                Comparison151::GreaterEqual, 20.0);
  state.achievements[at].prerequisites.push_back("loop_a");
  const auto add_value = [&state](const char* stat_id,
                                  double value) {
    StatValue151 entry;
    entry.stat_id = stat_id;
    entry.value = value;
    state.values.push_back(entry);
  };
  add_value("enemies_defeated", 120.0);
  add_value("best_combo", 30.0);
  add_value("playtime_hours", 4.5);
  add_value("accuracy", 82.5);
  return state;
}

// ---- Serialization ---------------------------------
// Canonical in-memory text, NOT a saved format
// (persistence NOT_DONE). Text is percent-encoded:
// [A-Za-z0-9._\-] stay literal, every other byte
// is %XX uppercase; encoding a safe byte or a
// lowercase escape is non-canonical and refused.
// Numbers are %.17g canonical: a number that does
// not re-format to itself is refused.
namespace detail {
inline bool safe_byte151(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text151(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (safe_byte151(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text151(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte151(static_cast<unsigned char>(c)))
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
    if (safe_byte151(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines151(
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
inline std::vector<std::string> split_fields151(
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
inline bool field_value151(
    const std::vector<std::string>& fields, std::size_t at,
    const char* key, std::string* value) {
  if (at >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[at].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[at].substr(prefix.size());
  return true;
}
inline bool parse_count151(const std::string& text,
                           std::size_t* out) {
  if (text.empty() || text.size() > 6) return false;
  std::size_t value = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    value = value * 10 + static_cast<std::size_t>(c - '0');
  }
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_int151(const std::string& text, int* out) {
  if (text.empty() || text.size() > 7) return false;
  const bool negative = text[0] == '-';
  std::size_t digits = 0;
  if (!parse_count151(text.substr(negative ? 1 : 0),
                      &digits))
    return false;
  const long value = negative
                         ? -static_cast<long>(digits)
                         : static_cast<long>(digits);
  if (std::to_string(value) != text) return false;
  *out = static_cast<int>(value);
  return true;
}
inline bool parse_number151(const std::string& text,
                            double* out) {
  if (text.empty()) return false;
  char* end = nullptr;
  const double value = std::strtod(text.c_str(), &end);
  if (end == text.c_str() || *end != '\0' ||
      !finite_magnitude151(value))
    return false;
  if (fmt_number151(value) != text) return false;
  *out = value;
  return true;
}
inline std::string malformed151(const std::string& where) {
  return err151("Malformed", where);
}
inline bool value_type_from151(const std::string& name,
                               StatValueType151* out) {
  if (name == "int") {
    *out = StatValueType151::Int;
    return true;
  }
  if (name == "float") {
    *out = StatValueType151::Float;
    return true;
  }
  return false;
}
inline bool aggregation_from151(
    const std::string& name, StatAggregation151* out) {
  if (name == "counter") {
    *out = StatAggregation151::Counter;
    return true;
  }
  if (name == "maximum") {
    *out = StatAggregation151::Maximum;
    return true;
  }
  if (name == "incremental") {
    *out = StatAggregation151::Incremental;
    return true;
  }
  return false;
}
inline bool comparison_from151(const std::string& name,
                               Comparison151* out) {
  if (name == "ge") {
    *out = Comparison151::GreaterEqual;
    return true;
  }
  if (name == "gt") {
    *out = Comparison151::Greater;
    return true;
  }
  if (name == "le") {
    *out = Comparison151::LessEqual;
    return true;
  }
  if (name == "lt") {
    *out = Comparison151::Less;
    return true;
  }
  if (name == "eq") {
    *out = Comparison151::Equal;
    return true;
  }
  if (name == "ne") {
    *out = Comparison151::NotEqual;
    return true;
  }
  return false;
}
inline bool combine_from151(const std::string& name,
                            Combine151* out) {
  if (name == "and") {
    *out = Combine151::And;
    return true;
  }
  if (name == "or") {
    *out = Combine151::Or;
    return true;
  }
  return false;
}
}  // namespace detail

inline std::string serialize151(const State151& state) {
  std::string out = "weftforge-achievement151 1\n";
  out += state.authored_only ? "settings authored_only=1\n"
                              : "settings authored_only=0\n";
  out += "stats count=" + std::to_string(state.stats.size()) +
         "\n";
  for (const StatDef151& stat : state.stats) {
    out += "stat id=" + stat.id;
    out += " name=" + detail::encode_text151(stat.name);
    out += " type=";
    out += stat_value_type_name151(stat.value_type);
    out += " aggregation=";
    out += stat_aggregation_name151(stat.aggregation);
    out += " default=" +
           detail::fmt_number151(stat.default_value);
    out += " min=" + detail::fmt_number151(stat.min_value);
    out += " max=" + detail::fmt_number151(stat.max_value);
    out += "\n";
  }
  out += "achievements count=" +
         std::to_string(state.achievements.size()) + "\n";
  for (const AchievementDef151& def : state.achievements) {
    out += "achievement id=" + def.id;
    out += " name=" + detail::encode_text151(def.name);
    out += " description=" +
           detail::encode_text151(def.description);
    out += " icon=" + detail::encode_text151(def.icon);
    out += def.hidden ? " hidden=1" : " hidden=0";
    out += " points=" + std::to_string(def.points);
    out += " combine=";
    out += combine_name151(def.combine);
    out += " conditions=" +
           std::to_string(def.conditions.size());
    out += " prerequisites=" +
           std::to_string(def.prerequisites.size());
    out += "\n";
    for (const Condition151& condition : def.conditions) {
      out += "condition stat=" + condition.stat_id;
      out += " comparison=";
      out += comparison_name151(condition.comparison);
      out += " threshold=" +
             detail::fmt_number151(condition.threshold);
      out += "\n";
    }
    for (const std::string& pre : def.prerequisites)
      out += "prerequisite id=" + pre + "\n";
  }
  out += "values count=" +
         std::to_string(state.values.size()) + "\n";
  for (const StatValue151& value : state.values) {
    out += "value stat=" + value.stat_id;
    out += " value=" + detail::fmt_number151(value.value);
    out += "\n";
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, dangling references,
// cycles, invalid thresholds) round-trip as
// diagnostics.
inline std::string deserialize151(const std::string& text,
                                  State151* target) {
  if (target == nullptr)
    return detail::err151("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines151(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-achievement151 1")
    return detail::malformed151("header");
  State151 candidate;
  {
    const std::string line = next();
    if (line == "settings authored_only=1") {
      candidate.authored_only = true;
    } else if (line == "settings authored_only=0") {
      return detail::err151("AuthoredOnlyRequired",
                            "authored_only=0");
    } else {
      return detail::malformed151("settings");
    }
  }
  const auto read_count =
      [&next](const char* label, std::size_t cap,
              std::size_t* count) -> std::string {
    const std::string line = next();
    const std::string prefix =
        std::string(label) + " count=";
    if (line.compare(0, prefix.size(), prefix) != 0)
      return detail::malformed151(
          std::string(label) + "_count_line");
    if (!detail::parse_count151(line.substr(prefix.size()),
                                count))
      return detail::malformed151(
          std::string(label) + "_count_number");
    if (*count > cap)
      return detail::malformed151(
          std::string(label) + "_count_range=" +
          std::to_string(*count));
    return "";
  };
  std::size_t stat_count = 0;
  std::string error =
      read_count("stats", kMaxStats151, &stat_count);
  if (!error.empty()) return error;
  for (std::size_t i = 0; i < stat_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields151(next());
    StatDef151 stat;
    std::string value;
    if (fields.size() != 8 || fields[0] != "stat" ||
        !detail::field_value151(fields, 1, "id", &stat.id) ||
        !detail::valid_id151(stat.id) ||
        !detail::field_value151(fields, 2, "name", &value) ||
        !detail::decode_text151(value, &stat.name) ||
        !detail::field_value151(fields, 3, "type", &value) ||
        !detail::value_type_from151(value,
                                    &stat.value_type) ||
        !detail::field_value151(fields, 4, "aggregation",
                                &value) ||
        !detail::aggregation_from151(value,
                                     &stat.aggregation) ||
        !detail::field_value151(fields, 5, "default",
                                &value) ||
        !detail::parse_number151(value,
                                 &stat.default_value) ||
        !detail::field_value151(fields, 6, "min", &value) ||
        !detail::parse_number151(value, &stat.min_value) ||
        !detail::field_value151(fields, 7, "max", &value) ||
        !detail::parse_number151(value, &stat.max_value))
      return detail::malformed151("stat_line");
    candidate.stats.push_back(stat);
  }
  std::size_t achievement_count = 0;
  error = read_count("achievements", kMaxAchievements151,
                     &achievement_count);
  if (!error.empty()) return error;
  for (std::size_t i = 0; i < achievement_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields151(next());
    AchievementDef151 def;
    std::string value;
    std::size_t condition_count = 0;
    std::size_t prerequisite_count = 0;
    if (fields.size() != 10 || fields[0] != "achievement" ||
        !detail::field_value151(fields, 1, "id", &def.id) ||
        !detail::valid_id151(def.id) ||
        !detail::field_value151(fields, 2, "name", &value) ||
        !detail::decode_text151(value, &def.name) ||
        !detail::field_value151(fields, 3, "description",
                                &value) ||
        !detail::decode_text151(value, &def.description) ||
        !detail::field_value151(fields, 4, "icon", &value) ||
        !detail::decode_text151(value, &def.icon) ||
        !detail::field_value151(fields, 5, "hidden",
                                &value) ||
        (value != "0" && value != "1") ||
        !detail::field_value151(fields, 6, "points",
                                &value) ||
        !detail::parse_int151(value, &def.points) ||
        !detail::field_value151(fields, 7, "combine",
                                &value) ||
        !detail::combine_from151(value, &def.combine) ||
        !detail::field_value151(fields, 8, "conditions",
                                &value) ||
        !detail::parse_count151(value, &condition_count) ||
        condition_count > kMaxConditions151 ||
        !detail::field_value151(fields, 9, "prerequisites",
                                &value) ||
        !detail::parse_count151(value,
                                &prerequisite_count) ||
        prerequisite_count > kMaxPrerequisites151)
      return detail::malformed151("achievement_line");
    def.hidden = fields[5] == "hidden=1";
    for (std::size_t j = 0; j < condition_count; ++j) {
      const std::vector<std::string> cfields =
          detail::split_fields151(next());
      Condition151 condition;
      if (cfields.size() != 4 || cfields[0] != "condition" ||
          !detail::field_value151(cfields, 1, "stat",
                                  &condition.stat_id) ||
          !detail::valid_id151(condition.stat_id) ||
          !detail::field_value151(cfields, 2, "comparison",
                                  &value) ||
          !detail::comparison_from151(
              value, &condition.comparison) ||
          !detail::field_value151(cfields, 3, "threshold",
                                  &value) ||
          !detail::parse_number151(value,
                                   &condition.threshold))
        return detail::malformed151("condition_line");
      def.conditions.push_back(condition);
    }
    for (std::size_t j = 0; j < prerequisite_count; ++j) {
      const std::vector<std::string> pfields =
          detail::split_fields151(next());
      std::string pre;
      if (pfields.size() != 2 ||
          pfields[0] != "prerequisite" ||
          !detail::field_value151(pfields, 1, "id", &pre) ||
          !detail::valid_id151(pre))
        return detail::malformed151("prerequisite_line");
      def.prerequisites.push_back(pre);
    }
    candidate.achievements.push_back(def);
  }
  std::size_t value_count = 0;
  error = read_count("values", kMaxValues151, &value_count);
  if (!error.empty()) return error;
  for (std::size_t i = 0; i < value_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields151(next());
    StatValue151 entry;
    std::string value;
    if (fields.size() != 3 || fields[0] != "value" ||
        !detail::field_value151(fields, 1, "stat",
                                &entry.stat_id) ||
        !detail::valid_id151(entry.stat_id) ||
        !detail::field_value151(fields, 2, "value", &value) ||
        !detail::parse_number151(value, &entry.value))
      return detail::malformed151("value_line");
    candidate.values.push_back(entry);
  }
  if (next() != "end")
    return detail::malformed151("missing_end");
  if (at != lines.size())
    return detail::malformed151(
        "trailing_lines=" +
        std::to_string(lines.size() - at));
  error = validate_state151(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
// Candidate validated whole; an edit that would
// create a diagnostic identity (kind+subject+
// reference+index) not present before, or raise
// its count, is refused by that diagnostic's name.
// Refusals leave the state byte-identical.
namespace detail {
inline std::string diagnostic_identity151(
    const Diagnostic151& diagnostic) {
  return std::string(
             diagnostic_kind_name151(diagnostic.kind)) +
         "|" + diagnostic.subject + "|" +
         diagnostic.reference + "|" +
         std::to_string(diagnostic.index);
}
inline std::string commit151(State151* state,
                             State151 candidate) {
  const std::string error = validate_state151(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic151& diagnostic :
       diagnostics151(*state))
    ++before[diagnostic_identity151(diagnostic)];
  for (const Diagnostic151& diagnostic :
       diagnostics151(candidate)) {
    const std::string identity =
        diagnostic_identity151(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err151("EditCreatesDiagnostic",
                    diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline AchievementDef151* mutable_achievement151(
    State151* state, const std::string& id) {
  for (AchievementDef151& def : state->achievements)
    if (def.id == id) return &def;
  return nullptr;
}
inline StatDef151* mutable_stat151(State151* state,
                                   const std::string& id) {
  for (StatDef151& stat : state->stats)
    if (stat.id == id) return &stat;
  return nullptr;
}
}  // namespace detail

inline std::string add_stat151(State151* state,
                               const StatDef151& stat) {
  if (state == nullptr)
    return detail::err151("NullTarget", "add_stat");
  State151 candidate = *state;
  candidate.stats.push_back(stat);
  return detail::commit151(state, std::move(candidate));
}

// Removing a stat that conditions or values still
// reference would dangle them and is refused by
// that diagnostic's name.
inline std::string remove_stat151(State151* state,
                                  const std::string& id) {
  if (state == nullptr)
    return detail::err151("NullTarget", "remove_stat");
  if (state->find_stat(id) == nullptr)
    return detail::err151("StatUnknown", "stat=" + id);
  State151 candidate = *state;
  candidate.stats.erase(
      std::remove_if(candidate.stats.begin(),
                     candidate.stats.end(),
                     [&id](const StatDef151& stat) {
                       return stat.id == id;
                     }),
      candidate.stats.end());
  return detail::commit151(state, std::move(candidate));
}

inline std::string add_achievement151(
    State151* state, const AchievementDef151& def) {
  if (state == nullptr)
    return detail::err151("NullTarget", "add_achievement");
  State151 candidate = *state;
  candidate.achievements.push_back(def);
  return detail::commit151(state, std::move(candidate));
}

// Removing an achievement another achievement
// lists as prerequisite would dangle it and is
// refused by that diagnostic's name.
inline std::string remove_achievement151(
    State151* state, const std::string& id) {
  if (state == nullptr)
    return detail::err151("NullTarget",
                          "remove_achievement");
  if (state->find_achievement(id) == nullptr)
    return detail::err151("AchievementUnknown",
                          "achievement=" + id);
  State151 candidate = *state;
  candidate.achievements.erase(
      std::remove_if(candidate.achievements.begin(),
                     candidate.achievements.end(),
                     [&id](const AchievementDef151& def) {
                       return def.id == id;
                     }),
      candidate.achievements.end());
  return detail::commit151(state, std::move(candidate));
}

// Rename rewrites prerequisite references in the
// same transaction; renaming onto an existing id
// would duplicate it and is refused by name.
inline std::string rename_achievement151(
    State151* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err151("NullTarget",
                          "rename_achievement");
  if (state->find_achievement(id) == nullptr)
    return detail::err151("AchievementUnknown",
                          "achievement=" + id);
  State151 candidate = *state;
  for (AchievementDef151& def : candidate.achievements) {
    if (def.id == id) def.id = new_id;
    for (std::string& pre : def.prerequisites)
      if (pre == id) pre = new_id;
  }
  return detail::commit151(state, std::move(candidate));
}

inline std::string set_points151(State151* state,
                                 const std::string& id,
                                 int points) {
  if (state == nullptr)
    return detail::err151("NullTarget", "set_points");
  State151 candidate = *state;
  AchievementDef151* def =
      detail::mutable_achievement151(&candidate, id);
  if (def == nullptr)
    return detail::err151("AchievementUnknown",
                          "achievement=" + id);
  def->points = points;
  return detail::commit151(state, std::move(candidate));
}

inline std::string set_hidden151(State151* state,
                                 const std::string& id,
                                 bool hidden) {
  if (state == nullptr)
    return detail::err151("NullTarget", "set_hidden");
  State151 candidate = *state;
  AchievementDef151* def =
      detail::mutable_achievement151(&candidate, id);
  if (def == nullptr)
    return detail::err151("AchievementUnknown",
                          "achievement=" + id);
  def->hidden = hidden;
  return detail::commit151(state, std::move(candidate));
}

inline std::string set_combine151(State151* state,
                                  const std::string& id,
                                  Combine151 combine) {
  if (state == nullptr)
    return detail::err151("NullTarget", "set_combine");
  State151 candidate = *state;
  AchievementDef151* def =
      detail::mutable_achievement151(&candidate, id);
  if (def == nullptr)
    return detail::err151("AchievementUnknown",
                          "achievement=" + id);
  def->combine = combine;
  return detail::commit151(state, std::move(candidate));
}

inline std::string add_condition151(
    State151* state, const std::string& id,
    const Condition151& condition) {
  if (state == nullptr)
    return detail::err151("NullTarget", "add_condition");
  State151 candidate = *state;
  AchievementDef151* def =
      detail::mutable_achievement151(&candidate, id);
  if (def == nullptr)
    return detail::err151("AchievementUnknown",
                          "achievement=" + id);
  def->conditions.push_back(condition);
  return detail::commit151(state, std::move(candidate));
}

// Removing the last condition would empty the
// list and is refused by that diagnostic's name.
inline std::string remove_condition151(
    State151* state, const std::string& id,
    std::size_t index) {
  if (state == nullptr)
    return detail::err151("NullTarget", "remove_condition");
  State151 candidate = *state;
  AchievementDef151* def =
      detail::mutable_achievement151(&candidate, id);
  if (def == nullptr)
    return detail::err151("AchievementUnknown",
                          "achievement=" + id);
  if (index >= def->conditions.size())
    return detail::err151(
        "ConditionUnknown",
        "achievement=" + id +
            ":condition=" + std::to_string(index));
  def->conditions.erase(def->conditions.begin() +
                        static_cast<std::ptrdiff_t>(index));
  return detail::commit151(state, std::move(candidate));
}

inline std::string set_threshold151(
    State151* state, const std::string& id,
    std::size_t index, double threshold) {
  if (state == nullptr)
    return detail::err151("NullTarget", "set_threshold");
  State151 candidate = *state;
  AchievementDef151* def =
      detail::mutable_achievement151(&candidate, id);
  if (def == nullptr)
    return detail::err151("AchievementUnknown",
                          "achievement=" + id);
  if (index >= def->conditions.size())
    return detail::err151(
        "ConditionUnknown",
        "achievement=" + id +
            ":condition=" + std::to_string(index));
  def->conditions[index].threshold = threshold;
  return detail::commit151(state, std::move(candidate));
}

inline std::string add_prerequisite151(
    State151* state, const std::string& id,
    const std::string& prerequisite) {
  if (state == nullptr)
    return detail::err151("NullTarget", "add_prerequisite");
  State151 candidate = *state;
  AchievementDef151* def =
      detail::mutable_achievement151(&candidate, id);
  if (def == nullptr)
    return detail::err151("AchievementUnknown",
                          "achievement=" + id);
  def->prerequisites.push_back(prerequisite);
  return detail::commit151(state, std::move(candidate));
}

inline std::string remove_prerequisite151(
    State151* state, const std::string& id,
    const std::string& prerequisite) {
  if (state == nullptr)
    return detail::err151("NullTarget",
                          "remove_prerequisite");
  State151 candidate = *state;
  AchievementDef151* def =
      detail::mutable_achievement151(&candidate, id);
  if (def == nullptr)
    return detail::err151("AchievementUnknown",
                          "achievement=" + id);
  bool removed = false;
  for (std::size_t i = 0; i < def->prerequisites.size();
       ++i)
    if (def->prerequisites[i] == prerequisite) {
      def->prerequisites.erase(
          def->prerequisites.begin() +
          static_cast<std::ptrdiff_t>(i));
      removed = true;
      break;
    }
  if (!removed)
    return detail::err151(
        "PrerequisiteUnknown",
        "achievement=" + id +
            ":prerequisite=" + prerequisite);
  return detail::commit151(state, std::move(candidate));
}

// Upsert the authored current value of a stat.
inline std::string set_stat_value151(
    State151* state, const std::string& stat_id,
    double value) {
  if (state == nullptr)
    return detail::err151("NullTarget", "set_stat_value");
  State151 candidate = *state;
  bool found = false;
  for (StatValue151& entry : candidate.values)
    if (entry.stat_id == stat_id) {
      entry.value = value;
      found = true;
      break;
    }
  if (!found) {
    StatValue151 entry;
    entry.stat_id = stat_id;
    entry.value = value;
    candidate.values.push_back(entry);
  }
  return detail::commit151(state, std::move(candidate));
}

inline std::string remove_stat_value151(
    State151* state, const std::string& stat_id) {
  if (state == nullptr)
    return detail::err151("NullTarget",
                          "remove_stat_value");
  State151 candidate = *state;
  bool removed = false;
  for (std::size_t i = 0; i < candidate.values.size(); ++i)
    if (candidate.values[i].stat_id == stat_id) {
      candidate.values.erase(candidate.values.begin() +
                             static_cast<std::ptrdiff_t>(i));
      removed = true;
      break;
    }
  if (!removed)
    return detail::err151("ValueUnknown",
                          "stat=" + stat_id);
  return detail::commit151(state, std::move(candidate));
}

// Authored demo load intentionally carries named
// diagnostics (mixer149 paradigm); it is the one
// edit exempt from the no-new-diagnostic guard.
inline std::string load_demo151(State151* state) {
  if (state == nullptr)
    return detail::err151("NullTarget", "load_demo");
  State151 candidate = make_demo_state151();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear151(State151* state) {
  if (state == nullptr)
    return detail::err151("NullTarget", "clear");
  State151 candidate = make_default_state151();
  return detail::commit151(state, std::move(candidate));
}

// Heal the first diagnostic, deterministically.
// Duplicates drop later copies; dangling stat /
// prerequisite references gain a disclosed
// placeholder definition (authored, not synced);
// cycles and self prerequisites drop the named
// edge; invalid thresholds / points / bounds /
// values are clamped or rounded into validity;
// empty text gains a placeholder. The heal must
// strictly reduce the diagnostic count or it is
// refused by name with the state byte-identical.
inline std::string heal_first151(State151* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err151("NullTarget", "heal_first");
  const std::vector<Diagnostic151> diagnostics =
      diagnostics151(*state);
  if (diagnostics.empty())
    return detail::err151("NoDiagnostic", "heal_first");
  const Diagnostic151 first = diagnostics.front();
  State151 candidate = *state;
  const auto ensure_placeholder_stat =
      [&candidate](const std::string& stat_id,
                   double threshold) {
        if (candidate.find_stat(stat_id) != nullptr)
          return;
        StatDef151 stat;
        stat.id = stat_id;
        stat.name = stat_id;
        stat.value_type =
            detail::integral151(threshold)
                ? StatValueType151::Int
                : StatValueType151::Float;
        stat.aggregation = StatAggregation151::Counter;
        stat.default_value = 0.0;
        stat.min_value = 0.0;
        stat.max_value =
            std::max(1000000.0, std::fabs(threshold) * 2.0);
        candidate.stats.push_back(stat);
      };
  const auto placeholder_condition =
      [&candidate, &ensure_placeholder_stat]() {
        Condition151 condition;
        if (candidate.stats.empty())
          ensure_placeholder_stat("healed_stat", 1.0);
        const StatDef151& stat = candidate.stats.front();
        condition.stat_id = stat.id;
        condition.comparison = Comparison151::Equal;
        condition.threshold = stat.default_value;
        return condition;
      };
  switch (first.kind) {
    case DiagnosticKind151::DuplicateStatId: {
      bool kept = false;
      std::vector<StatDef151> kept_stats;
      for (const StatDef151& stat : candidate.stats) {
        if (stat.id == first.subject) {
          if (kept) continue;
          kept = true;
        }
        kept_stats.push_back(stat);
      }
      candidate.stats = std::move(kept_stats);
      break;
    }
    case DiagnosticKind151::DuplicateAchievementId: {
      bool kept = false;
      std::vector<AchievementDef151> kept_defs;
      for (const AchievementDef151& def :
           candidate.achievements) {
        if (def.id == first.subject) {
          if (kept) continue;
          kept = true;
        }
        kept_defs.push_back(def);
      }
      candidate.achievements = std::move(kept_defs);
      break;
    }
    case DiagnosticKind151::DuplicateStatValue: {
      bool kept = false;
      std::vector<StatValue151> kept_values;
      for (const StatValue151& value : candidate.values) {
        if (value.stat_id == first.subject) {
          if (kept) continue;
          kept = true;
        }
        kept_values.push_back(value);
      }
      candidate.values = std::move(kept_values);
      break;
    }
    case DiagnosticKind151::StatBoundsInvalid: {
      StatDef151* stat =
          detail::mutable_stat151(&candidate, first.subject);
      if (stat != nullptr) {
        if (stat->min_value > stat->max_value)
          std::swap(stat->min_value, stat->max_value);
        if (stat->aggregation ==
                StatAggregation151::Counter &&
            stat->min_value < 0.0)
          stat->min_value = 0.0;
        if (stat->value_type == StatValueType151::Int) {
          stat->min_value = std::ceil(stat->min_value);
          stat->max_value = std::floor(stat->max_value);
          if (stat->max_value < stat->min_value)
            stat->max_value = stat->min_value;
          stat->default_value =
              std::round(stat->default_value);
        }
        stat->default_value =
            std::clamp(stat->default_value, stat->min_value,
                       stat->max_value);
      }
      break;
    }
    case DiagnosticKind151::EmptyAchievementText: {
      if (first.reference == "stat_name") {
        StatDef151* stat = detail::mutable_stat151(
            &candidate, first.subject);
        if (stat != nullptr) stat->name = stat->id;
      } else {
        AchievementDef151* def =
            detail::mutable_achievement151(&candidate,
                                           first.subject);
        if (def != nullptr) {
          if (first.reference == "name") def->name = def->id;
          if (first.reference == "description")
            def->description = "TODO description";
          if (first.reference == "icon")
            def->icon = "icon_placeholder";
        }
      }
      break;
    }
    case DiagnosticKind151::InvalidPoints: {
      AchievementDef151* def =
          detail::mutable_achievement151(&candidate,
                                         first.subject);
      if (def != nullptr)
        def->points = std::clamp(def->points, 0,
                                 kMaxPoints151);
      break;
    }
    case DiagnosticKind151::EmptyConditions: {
      AchievementDef151* def =
          detail::mutable_achievement151(&candidate,
                                         first.subject);
      if (def != nullptr)
        def->conditions.push_back(placeholder_condition());
      break;
    }
    case DiagnosticKind151::DuplicateCondition: {
      AchievementDef151* def =
          detail::mutable_achievement151(&candidate,
                                         first.subject);
      if (def != nullptr && first.index >= 0 &&
          static_cast<std::size_t>(first.index) <
              def->conditions.size())
        def->conditions.erase(
            def->conditions.begin() + first.index);
      break;
    }
    case DiagnosticKind151::DuplicatePrerequisite:
    case DiagnosticKind151::SelfPrerequisite: {
      AchievementDef151* def =
          detail::mutable_achievement151(&candidate,
                                         first.subject);
      if (def != nullptr && first.index >= 0 &&
          static_cast<std::size_t>(first.index) <
              def->prerequisites.size())
        def->prerequisites.erase(
            def->prerequisites.begin() + first.index);
      break;
    }
    case DiagnosticKind151::DanglingStatReference: {
      AchievementDef151* def =
          detail::mutable_achievement151(&candidate,
                                         first.subject);
      double threshold = 1.0;
      if (def != nullptr && first.index >= 0 &&
          static_cast<std::size_t>(first.index) <
              def->conditions.size())
        threshold =
            def->conditions[static_cast<std::size_t>(
                                first.index)]
                .threshold;
      ensure_placeholder_stat(first.reference, threshold);
      // A placeholder counter starting at 0 makes a
      // >= 0 threshold trivial; nudge it valid.
      if (def != nullptr && first.index >= 0 &&
          static_cast<std::size_t>(first.index) <
              def->conditions.size()) {
        Condition151& condition =
            def->conditions[static_cast<std::size_t>(
                first.index)];
        const StatDef151* stat =
            candidate.find_stat(condition.stat_id);
        if (stat != nullptr &&
            !detail::threshold_defect151(*stat, condition)
                 .empty())
          condition.threshold =
              std::clamp(std::round(condition.threshold),
                         stat->min_value + 1.0,
                         stat->max_value);
      }
      break;
    }
    case DiagnosticKind151::InvalidThreshold: {
      AchievementDef151* def =
          detail::mutable_achievement151(&candidate,
                                         first.subject);
      if (def != nullptr && first.index >= 0 &&
          static_cast<std::size_t>(first.index) <
              def->conditions.size()) {
        Condition151& condition =
            def->conditions[static_cast<std::size_t>(
                first.index)];
        const StatDef151* stat =
            candidate.find_stat(condition.stat_id);
        if (stat != nullptr) {
          double fixed = condition.threshold;
          if (stat->value_type == StatValueType151::Int)
            fixed = std::round(fixed);
          fixed = std::clamp(fixed, stat->min_value,
                             stat->max_value);
          if ((stat->aggregation ==
                   StatAggregation151::Counter ||
               stat->aggregation ==
                   StatAggregation151::Maximum) &&
              (condition.comparison ==
                   Comparison151::GreaterEqual ||
               condition.comparison ==
                   Comparison151::Greater) &&
              fixed <= stat->min_value)
            fixed = stat->min_value +
                    (stat->value_type ==
                             StatValueType151::Int
                         ? 1.0
                         : 0.5);
          condition.threshold =
              std::clamp(fixed, stat->min_value,
                         stat->max_value);
        }
      }
      break;
    }
    case DiagnosticKind151::DanglingPrerequisite: {
      AchievementDef151 placeholder;
      placeholder.id = first.reference;
      placeholder.name = first.reference;
      placeholder.description =
          "Placeholder prerequisite (authored heal)";
      placeholder.icon = "icon_placeholder";
      placeholder.points = 0;
      placeholder.conditions.push_back(
          placeholder_condition());
      candidate.achievements.push_back(placeholder);
      break;
    }
    case DiagnosticKind151::CyclicPrerequisite: {
      AchievementDef151* def =
          detail::mutable_achievement151(&candidate,
                                         first.subject);
      if (def != nullptr) {
        const std::set<std::string> cyclic =
            detail::cyclic_achievements151(candidate);
        for (std::size_t i = 0; i < def->prerequisites.size();
             ++i)
          if (cyclic.count(def->prerequisites[i]) != 0) {
            def->prerequisites.erase(
                def->prerequisites.begin() +
                static_cast<std::ptrdiff_t>(i));
            break;
          }
      }
      break;
    }
    case DiagnosticKind151::DanglingStatValue: {
      candidate.values.erase(
          std::remove_if(
              candidate.values.begin(),
              candidate.values.end(),
              [&first](const StatValue151& value) {
                return value.stat_id == first.subject;
              }),
          candidate.values.end());
      break;
    }
    case DiagnosticKind151::StatValueTypeMismatch:
    case DiagnosticKind151::StatValueOutOfBounds: {
      for (StatValue151& value : candidate.values)
        if (value.stat_id == first.subject) {
          const StatDef151* stat =
              candidate.find_stat(value.stat_id);
          if (stat != nullptr) {
            if (stat->value_type == StatValueType151::Int)
              value.value = std::round(value.value);
            value.value = std::clamp(value.value,
                                     stat->min_value,
                                     stat->max_value);
          }
          break;
        }
      break;
    }
  }
  const std::string error = validate_state151(candidate);
  if (!error.empty()) return error;
  if (diagnostics151(candidate).size() >= diagnostics.size())
    return detail::err151("HealDoesNotReduce",
                          first.detail);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr) *healed = first.detail;
  return "";
}

// ---- Honest-gap claims -----------------------------
inline std::string claim_platform_sync151() {
  return detail::err151(
      "PlatformSyncNotDone",
      "platform_sync=NOT_DONE:steam=false:epic=false"
      ":console=false:authored_definitions_only=true");
}
inline std::string claim_persistence151() {
  return detail::err151(
      "PersistenceNotDone",
      "serialize151=canonical_in_memory_text"
      ":saved_format=false:file_io=false");
}
inline std::string claim_real_window151() {
  return detail::err151(
      "RealWindowNotVerified",
      "real_window=NOT_VERIFIED:real_click=NOT_VERIFIED"
      ":gpu=NOT_VERIFIED");
}

inline std::string describe151(const State151& state) {
  const Summary151 summary = summary151(state);
  std::string out = "achievement151 stats=";
  out += std::to_string(summary.stat_count);
  out += " achievements=" +
         std::to_string(summary.achievement_count);
  out += " values=" + std::to_string(summary.value_count);
  out += " hidden=" + std::to_string(summary.hidden_count);
  out += " points=" + std::to_string(summary.total_points);
  out += " unlocked=" +
         std::to_string(summary.unlocked_count);
  out += " diagnostics=" +
         std::to_string(summary.diagnostic_count);
  out += " summary=" + summary.status;
  out += " authored_only=true";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " platform_sync=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
struct Probe151 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t stat_count = 0;
  std::size_t achievement_count = 0;
  std::size_t value_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t unlocked_count = 0;
  bool authored_only = true;
  Summary151 summary;
  std::vector<StatRow151> stat_rows;
  std::vector<AchievementRow151> achievement_rows;
  std::vector<Diagnostic151> diagnostics;
};

struct SectionResult151 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t stat_rows_shown = 0;
  std::size_t achievement_rows_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t progress_bars_shown = 0;
};

namespace detail {
inline void apply_edit151(State151* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline void status_text151(const std::string& status) {
  if (status == "ok" || status == "unlocked") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "%s", status.c_str());
  } else {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", status.c_str());
    ImGui::PopStyleColor();
  }
}
inline std::string unique_id151(const State151& state,
                                const std::string& stem,
                                bool stat) {
  for (int n = 1;; ++n) {
    const std::string id = stem + "_" + std::to_string(n);
    const bool used = stat
                          ? state.find_stat(id) != nullptr
                          : state.find_achievement(id) !=
                                nullptr;
    if (!used) return id;
  }
}
}  // namespace detail

inline SectionResult151 render_section151(
    State151* state, Probe151* probe = nullptr) {
  SectionResult151 result;
  Probe151 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe151();
  if (state == nullptr) {
    result.error =
        detail::err151("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title =
      "Achievement / stat definitions (151)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Achievement / stat definitions (151)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Achievements / Profile; "
      "authored_only, platform sync NOT_DONE, "
      "persistence NOT_DONE, real window "
      "NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##151"))
    detail::apply_edit151(
        state, load_demo151(state),
        "loaded authored demo (4 stats, 8 achievements, "
        "5 named diagnostics; icon names are "
        "placeholders, nothing syncs to a platform)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##151"))
    detail::apply_edit151(state, clear151(state),
                          "cleared to no definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##151")) {
    std::string healed;
    const std::string error = heal_first151(state, &healed);
    detail::apply_edit151(
        state, error,
        "healed " + healed +
            " (placeholder definitions are authored, "
            "not platform-synced)");
  }
  if (ImGui::SmallButton("Add Stat##151")) {
    StatDef151 stat;
    stat.id = detail::unique_id151(*state, "stat", true);
    stat.name = stat.id;
    detail::apply_edit151(state, add_stat151(state, stat),
                          "added stat " + stat.id);
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Achievement##151")) {
    AchievementDef151 def;
    def.id =
        detail::unique_id151(*state, "achievement", false);
    def.name = def.id;
    def.description = "TODO description";
    def.icon = "icon_placeholder";
    def.points = 10;
    if (!state->stats.empty()) {
      Condition151 condition;
      condition.stat_id = state->stats.front().id;
      condition.comparison = Comparison151::GreaterEqual;
      condition.threshold =
          state->stats.front().min_value + 1.0;
      def.conditions.push_back(condition);
    }
    detail::apply_edit151(
        state, add_achievement151(state, def),
        state->stats.empty()
            ? "add a stat first (an achievement needs a "
              "condition)"
            : "added achievement " + def.id);
  }

  const std::vector<StatRow151> stat_rows =
      stat_rows151(*state);
  const std::vector<AchievementRow151> achievement_rows =
      achievement_rows151(*state);
  const std::vector<Diagnostic151> diagnostics =
      diagnostics151(*state);
  const Summary151 summary = summary151(*state);
  probe->stat_rows = stat_rows;
  probe->achievement_rows = achievement_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->stat_count = summary.stat_count;
  probe->achievement_count = summary.achievement_count;
  probe->value_count = summary.value_count;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->unlocked_count = summary.unlocked_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu stats, %zu achievements (%zu hidden, %d "
      "points, %zu unlocked by authored values), %zu "
      "values, %zu diagnostics (%zu duplicate, %zu "
      "dangling, %zu cycle, %zu invalid threshold), "
      "summary %s",
      summary.stat_count, summary.achievement_count,
      summary.hidden_count, summary.total_points,
      summary.unlocked_count, summary.value_count,
      summary.diagnostic_count, summary.duplicate_count,
      summary.dangling_count, summary.cycle_count,
      summary.threshold_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Progress bars: one per distinct achievement;
  // withheld progress is grey and named, never
  // shown as 0% or 100%.
  const std::vector<Progress151> progress =
      progress_rows151(*state);
  if (!progress.empty()) {
    const float label_w = 300.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(progress.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##achievement151_progress",
            ImVec2(0.0f, canvas_h), true,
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
                    "achievement (progress)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "current / target (bottleneck)");
      for (std::size_t i = 0; i < progress.size(); ++i) {
        const Progress151& row = progress[i];
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        char label[256];
        if (row.known)
          std::snprintf(
              label, sizeof(label), "%s %s/%s %.2f%% %s",
              row.achievement_id.c_str(),
              detail::fmt_short151(row.current_value)
                  .c_str(),
              detail::fmt_short151(row.target_value)
                  .c_str(),
              row.percent, row.unlocked ? "unlocked" : "");
        else
          std::snprintf(label, sizeof(label),
                        "%s withheld",
                        row.achievement_id.c_str());
        draw->AddText(
            ImVec2(origin.x + 4.0f, y + 7.0f),
            IM_COL32(215, 218, 226, 255), label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w,
                             y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        if (row.known) {
          const float fraction =
              static_cast<float>(row.basis_points) /
              10000.0f;
          const ImU32 colour =
              row.unlocked
                  ? IM_COL32(90, 200, 110, 255)
                  : fraction >= 0.5f
                        ? IM_COL32(240, 200, 90, 255)
                        : IM_COL32(230, 90, 80, 255);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * fraction, bar_max.y),
              colour);
        }
        draw->AddRect(bar_min, bar_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        char note[320];
        std::string note_text;
        if (row.known) {
          note_text =
              row.status + " " +
              std::to_string(row.conditions_satisfied) +
              "/" + std::to_string(row.conditions_total) +
              " conditions";
        } else {
          // Short withheld reason; the full named
          // status stays in the probe / diagnostics.
          const std::size_t reason_at =
              row.status.find("reason=");
          if (reason_at == std::string::npos) {
            note_text = row.status;
          } else {
            std::string reason =
                row.status.substr(reason_at + 7);
            const std::size_t colon = reason.find(':');
            if (colon != std::string::npos)
              reason = reason.substr(0, colon);
            note_text = "withheld: " + reason;
          }
        }
        std::snprintf(note, sizeof(note), "%s",
                      note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.progress_bars_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Progress bars: AND shows the bottleneck "
        "condition, OR the best; prerequisites gate "
        "unlock, withheld progress is grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic151& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
    }
  }

  if (!stat_rows.empty() &&
      ImGui::BeginTable("##achievement151_stats", 6,
                        ImGuiTableFlags_Borders |
                            ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Stat", ImGuiTableColumnFlags_WidthFixed, 190.0f);
    ImGui::TableSetupColumn(
        "Type", ImGuiTableColumnFlags_WidthFixed, 70.0f);
    ImGui::TableSetupColumn(
        "Aggregation", ImGuiTableColumnFlags_WidthFixed,
        120.0f);
    ImGui::TableSetupColumn(
        "Bounds", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Current", ImGuiTableColumnFlags_WidthFixed, 110.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const StatRow151& row : stat_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.value_type.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::TextUnformatted(row.aggregation.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%s..%s (default %s)",
                  detail::fmt_short151(row.min_value)
                      .c_str(),
                  detail::fmt_short151(row.max_value)
                      .c_str(),
                  detail::fmt_short151(row.default_value)
                      .c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%s%s",
                  detail::fmt_short151(row.current_value)
                      .c_str(),
                  row.has_value ? "" : " (default)");
      ImGui::TableSetColumnIndex(5);
      detail::status_text151(row.status);
      ++result.stat_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (achievement_rows.empty()) {
    ImGui::TextDisabled(
        "No achievement definitions yet; load the "
        "authored demo above (none is invented)");
  } else if (ImGui::BeginTable(
                 "##achievement151_achievements", 7,
                 ImGuiTableFlags_Borders |
                     ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Achievement", ImGuiTableColumnFlags_WidthFixed,
        190.0f);
    ImGui::TableSetupColumn(
        "Name", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Icon", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Points", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Conditions", ImGuiTableColumnFlags_WidthFixed,
        130.0f);
    ImGui::TableSetupColumn(
        "Progress", ImGuiTableColumnFlags_WidthFixed,
        170.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const AchievementRow151& row : achievement_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::Text("%s%s", row.id.c_str(),
                  row.hidden ? " (hidden)" : "");
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.name.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::TextUnformatted(row.icon.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%d", row.points);
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%zu %s, %zu prereq",
                  row.condition_count, row.combine.c_str(),
                  row.prerequisite_count);
      ImGui::TableSetColumnIndex(5);
      if (row.progress.known)
        ImGui::Text("%.2f%% %s", row.progress.percent,
                    row.progress.status.c_str());
      else
        ImGui::TextDisabled("withheld");
      ImGui::TableSetColumnIndex(6);
      detail::status_text151(row.status);
      ++result.achievement_rows_shown;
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
  probe->footer = describe151(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::achievement151
