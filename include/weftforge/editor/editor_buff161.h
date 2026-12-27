#pragma once

// Shuttleforge editor, 161st cut B group
// (2026-12-27): status effect / buff definition
// upgrade (buff definitions, duration and stack
// policy, dispel and purge class, attribute
// modifiers and tick data layer), mounted as a
// section of the existing Quest / Dialogue panel
// (panels79 draw_quest over quest64, directly
// below the loot160 section and above the
// skill156 section), not a new panel: no buff
// panel exists in the registry, and Quest /
// Dialogue is the panel that already authors the
// skills (156) and loot (160) that would grant
// these effects, so effect definitions live
// beside them. Registry stays 68, the editor
// i18n table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds (no prior buff data layer):
//   - buff definitions: id / name / category
//     (buff, debuff or neutral) / description;
//   - duration, with the legitimate semantics
//     stated plainly: Timed authors a positive
//     duration_ms and expires after it; Instant
//     authors duration_ms exactly zero, applies
//     once and leaves nothing behind to stack,
//     tick or dispel over time; Permanent
//     authors duration_ms exactly zero as the
//     no-expiry sentinel and never expires on
//     its own. Any other pairing (timed zero or
//     negative, instant or permanent carrying a
//     nonzero duration) is an InvalidDuration
//     diagnostic, never silently reinterpreted;
//   - stack policy, a named strategy: Refresh
//     (reapplication restarts the duration, one
//     instance), Stack (reapplication adds a
//     stack up to max_stacks and refreshes),
//     Independent (each application is its own
//     instance with its own duration, up to
//     max_stacks instances), StrongestOnly (only
//     the strongest application counts, weaker
//     ones are ignored, one instance) and
//     Replace (a new application replaces the
//     old one outright, one instance). Stack and
//     Independent author max_stacks >= 1; the
//     single-instance policies author exactly
//     one, anything else is InvalidStackLimit.
//     An Instant effect cannot Stack or run
//     Independent instances (nothing persists),
//     which is a StackPolicyConflict;
//   - dispel: Dispellable (a dispel of the
//     authored purge class removes it),
//     PurgeOnly (only a purge of the authored
//     class removes it, an ordinary dispel does
//     not) or Undispellable (nothing removes it
//     early). The purge class is one of magic /
//     curse / poison / disease / enrage; a
//     dispellable or purge-only effect must name
//     a class (DispelClassMissing) and an
//     undispellable one must name none
//     (DispelClassConflict);
//   - attribute modifier entries: attribute
//     name from the known attribute table, a
//     flat addition in milliunits (1000 = 1.0)
//     and a percentage in basis points (10000 =
//     +100%). Both zero is an EmptyModifier, an
//     unknown attribute is UnknownAttribute, a
//     repeated attribute is DuplicateModifier,
//     and a percentage of -100% or below is
//     InvalidModifierValue. Every definition
//     carries at least one modifier entry
//     (EmptyModifiers otherwise); the tick below
//     is additional, not a substitute;
//   - tick: tick_interval_ms zero authors no
//     tick, legitimate, and then the per-tick
//     amount must be zero; a positive interval
//     authors a periodic effect of
//     tick_amount_milli per tick (negative for
//     damage over time). An amount without an
//     interval, an interval with a zero amount,
//     an interval longer than a Timed duration
//     (it could never tick) and any tick on an
//     Instant effect are InvalidTick. A tick on
//     a Permanent effect is legitimate (an aura
//     that ticks until removed);
//   - pure-function data layer: full-stack
//     modifier totals per attribute and per buff
//     (flat and percentage both add per stack,
//     stated wherever shown), total tick count
//     and total tick amount over a Timed
//     duration (floor of duration over interval,
//     one stack, plus the full-stack figure),
//     and the dispel verdict for a queried class
//     and purge flag. Figures are withheld by
//     name under a diagnostic that makes them
//     untrustworthy, and tick figures are
//     withheld by name when no tick is authored
//     (NoTickAuthored) or the duration is
//     Permanent (PermanentDuration, unbounded),
//     never guessed. Dispel defects withhold the
//     dispel verdict only, not the totals;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / shop158 /
//     craft159 / loot160 paradigm), 14 kinds:
//     duplicate buff id, empty buff name,
//     invalid duration, invalid stack limit,
//     stack policy conflict, dispel class
//     missing / conflict, empty modifiers,
//     unknown attribute, duplicate modifier,
//     empty modifier, invalid modifier value,
//     invalid tick and authored capacity
//     exceeded. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed line;
//   - every edit transactional: the candidate is
//     validated whole and refused by name if it
//     would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize161). Pre-existing
//     diagnostics never block unrelated edits or
//     heals; duration kind and milliseconds,
//     stack policy and limit, dispel kind and
//     class, and tick interval and amount are
//     authored atomically so no intermediate
//     diagnostic is created;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings /
//     count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: runtime buff application
// NOT_DONE (nothing here applies an effect to a
// character, advances a tick, stacks, refreshes
// or dispels anything, or touches a game world;
// definitions are authored data and pure
// functions only), persistence NOT_DONE
// (serialize161 is canonical in-memory text, not
// a saved format), real window / real click /
// GPU NOT_VERIFIED. A3 unauthorized, no
// AiPolicy widened, no claim of surpassing UE.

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

namespace wf::editor::buff161 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInQuestPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeBuffDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredBuffOnly = true;
inline constexpr std::size_t kAppPanelCount161 = 68;
inline constexpr std::size_t kI18nEntryCount161 = 114;
inline constexpr std::size_t kCjkMergeCount161 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxBuffs161 = 256;
inline constexpr std::size_t kMaxModifiersPerBuff161 = 64;
inline constexpr std::size_t kMaxIdLength161 = 64;
inline constexpr std::size_t kMaxNameLength161 = 128;
inline constexpr std::size_t kMaxDescriptionLength161 = 512;
inline constexpr std::int64_t kMaxDurationMs161 =
    604800000LL;  // seven days
inline constexpr std::int64_t kMaxTickIntervalMs161 =
    604800000LL;
inline constexpr std::int64_t kMaxStacks161 = 999;
inline constexpr std::int64_t kMaxFlatMilli161 =
    1000000000000LL;
inline constexpr std::int64_t kMaxPercentBp161 = 100000;
inline constexpr std::int64_t kMaxTickAmountMilli161 =
    1000000000000LL;

// Category of the effect as authored. The sign of
// the modifiers is not diagnosed against it: a
// buff may trade one attribute down for another.
enum class Category161 {
  Buff,
  Debuff,
  Neutral,
};

inline const char* category_name161(Category161 category) {
  switch (category) {
    case Category161::Buff: return "buff";
    case Category161::Debuff: return "debuff";
    case Category161::Neutral: return "neutral";
  }
  return "buff";
}

// Duration kind; see the header note for the
// legitimate duration_ms pairing of each kind.
enum class DurationKind161 {
  Timed,
  Instant,
  Permanent,
};

inline const char* duration_kind_name161(
    DurationKind161 kind) {
  switch (kind) {
    case DurationKind161::Timed: return "timed";
    case DurationKind161::Instant: return "instant";
    case DurationKind161::Permanent: return "permanent";
  }
  return "timed";
}

// Stack policy; see the header note for what each
// named strategy does on reapplication.
enum class StackPolicy161 {
  Refresh,
  Stack,
  Independent,
  StrongestOnly,
  Replace,
};

inline const char* stack_policy_name161(
    StackPolicy161 policy) {
  switch (policy) {
    case StackPolicy161::Refresh: return "refresh";
    case StackPolicy161::Stack: return "stack";
    case StackPolicy161::Independent: return "independent";
    case StackPolicy161::StrongestOnly:
      return "strongest_only";
    case StackPolicy161::Replace: return "replace";
  }
  return "refresh";
}

inline bool stack_policy_stacks161(StackPolicy161 policy) {
  return policy == StackPolicy161::Stack ||
         policy == StackPolicy161::Independent;
}

// Dispel behaviour; see the header note.
enum class Dispel161 {
  Dispellable,
  PurgeOnly,
  Undispellable,
};

inline const char* dispel_name161(Dispel161 dispel) {
  switch (dispel) {
    case Dispel161::Dispellable: return "dispellable";
    case Dispel161::PurgeOnly: return "purge_only";
    case Dispel161::Undispellable: return "undispellable";
  }
  return "dispellable";
}

// Purge class a dispel or purge must match.
enum class DispelClass161 {
  None,
  Magic,
  Curse,
  Poison,
  Disease,
  Enrage,
};

inline const char* dispel_class_name161(
    DispelClass161 dispel_class) {
  switch (dispel_class) {
    case DispelClass161::None: return "none";
    case DispelClass161::Magic: return "magic";
    case DispelClass161::Curse: return "curse";
    case DispelClass161::Poison: return "poison";
    case DispelClass161::Disease: return "disease";
    case DispelClass161::Enrage: return "enrage";
  }
  return "none";
}

// The known attribute table a modifier may name.
// Anything else is an UnknownAttribute
// diagnostic, never guessed into the table.
inline const std::vector<std::string>& known_attributes161() {
  static const std::vector<std::string> attributes = {
      "max_health",   "max_mana",      "attack_power",
      "spell_power",  "armor",         "magic_resist",
      "move_speed",   "attack_speed",  "crit_chance",
      "crit_damage",  "health_regen",  "mana_regen",
      "stamina",      "dodge_chance",  "block_chance",
      "lifesteal",    "cooldown_reduction",
      "damage_taken",
  };
  return attributes;
}

inline bool attribute_known161(const std::string& attribute) {
  for (const std::string& known : known_attributes161())
    if (known == attribute) return true;
  return false;
}

enum class DiagnosticKind161 {
  DuplicateBuffId,
  EmptyBuffName,
  InvalidDuration,
  InvalidStackLimit,
  StackPolicyConflict,
  DispelClassMissing,
  DispelClassConflict,
  EmptyModifiers,
  UnknownAttribute,
  DuplicateModifier,
  EmptyModifier,
  InvalidModifierValue,
  InvalidTick,
  CapacityExceeded,
};

inline const char* diagnostic_kind_name161(
    DiagnosticKind161 kind) {
  switch (kind) {
    case DiagnosticKind161::DuplicateBuffId:
      return "DuplicateBuffId";
    case DiagnosticKind161::EmptyBuffName:
      return "EmptyBuffName";
    case DiagnosticKind161::InvalidDuration:
      return "InvalidDuration";
    case DiagnosticKind161::InvalidStackLimit:
      return "InvalidStackLimit";
    case DiagnosticKind161::StackPolicyConflict:
      return "StackPolicyConflict";
    case DiagnosticKind161::DispelClassMissing:
      return "DispelClassMissing";
    case DiagnosticKind161::DispelClassConflict:
      return "DispelClassConflict";
    case DiagnosticKind161::EmptyModifiers:
      return "EmptyModifiers";
    case DiagnosticKind161::UnknownAttribute:
      return "UnknownAttribute";
    case DiagnosticKind161::DuplicateModifier:
      return "DuplicateModifier";
    case DiagnosticKind161::EmptyModifier:
      return "EmptyModifier";
    case DiagnosticKind161::InvalidModifierValue:
      return "InvalidModifierValue";
    case DiagnosticKind161::InvalidTick:
      return "InvalidTick";
    case DiagnosticKind161::CapacityExceeded:
      return "CapacityExceeded";
  }
  return "UnknownDiagnostic";
}

namespace detail {
inline std::string err161(const char* name,
                          const std::string& ctx) {
  return std::string("Buff161") + name + ":" + ctx;
}
// Buff / attribute id: [a-z][a-z0-9_]* within the
// length cap.
inline bool valid_id161(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength161)
    return false;
  if (id.front() < 'a' || id.front() > 'z') return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
  }
  return true;
}
inline bool blank161(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free161(const std::string& text) {
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (byte < 0x20 || byte == 0x7f) return false;
  }
  return true;
}
inline std::string format_milli161(std::int64_t milli) {
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%.3f",
                static_cast<double>(milli) / 1000.0);
  return buf;
}
inline std::string format_bp161(std::int64_t bp) {
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%+.2f%%",
                static_cast<double>(bp) / 100.0);
  return buf;
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Modifier161 {
  std::string attribute;
  // Flat addition in milliunits (1000 = 1.0) and
  // percentage in basis points (10000 = +100%).
  // Both zero is an EmptyModifier diagnostic; a
  // percentage of -10000 or below is
  // InvalidModifierValue.
  std::int64_t flat_milli = 0;
  std::int64_t percent_bp = 0;
  bool operator==(const Modifier161& o) const {
    return attribute == o.attribute &&
           flat_milli == o.flat_milli &&
           percent_bp == o.percent_bp;
  }
};

struct Buff161 {
  std::string id;
  std::string name;
  Category161 category = Category161::Buff;
  // Duration kind and milliseconds, authored as a
  // pair: Timed needs duration_ms > 0, Instant and
  // Permanent need exactly 0 (see header note).
  DurationKind161 duration_kind = DurationKind161::Timed;
  std::int64_t duration_ms = 10000;
  // Stack policy and its limit, authored as a
  // pair: Stack / Independent take max_stacks
  // >= 1, the single-instance policies take
  // exactly 1.
  StackPolicy161 stack_policy = StackPolicy161::Refresh;
  std::int64_t max_stacks = 1;
  // Dispel behaviour and purge class, authored as
  // a pair: Dispellable / PurgeOnly name a class,
  // Undispellable names none.
  Dispel161 dispel = Dispel161::Dispellable;
  DispelClass161 dispel_class = DispelClass161::Magic;
  // Tick interval and per-tick amount, authored
  // as a pair: interval 0 authors no tick and the
  // amount must then be 0.
  std::int64_t tick_interval_ms = 0;
  std::int64_t tick_amount_milli = 0;
  std::vector<Modifier161> modifiers;
  std::string description;
  bool operator==(const Buff161& o) const {
    return id == o.id && name == o.name &&
           category == o.category &&
           duration_kind == o.duration_kind &&
           duration_ms == o.duration_ms &&
           stack_policy == o.stack_policy &&
           max_stacks == o.max_stacks &&
           dispel == o.dispel &&
           dispel_class == o.dispel_class &&
           tick_interval_ms == o.tick_interval_ms &&
           tick_amount_milli == o.tick_amount_milli &&
           modifiers == o.modifiers &&
           description == o.description;
  }
};

struct State161 {
  std::size_t capacity = 64;  // authored buff rows
  // Authored modifier bound per buff definition.
  std::size_t max_modifiers_per_buff = 16;
  std::vector<Buff161> buffs;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateBuffId diagnostic, never silently
  // used.
  const Buff161* find_buff(const std::string& id) const {
    for (const Buff161& buff : buffs)
      if (buff.id == id) return &buff;
    return nullptr;
  }
  bool operator==(const State161& o) const {
    return capacity == o.capacity &&
           max_modifiers_per_buff ==
               o.max_modifiers_per_buff &&
           buffs == o.buffs &&
           authored_only == o.authored_only;
  }
};

inline State161 make_default_state161() {
  return State161();
}

inline Modifier161 make_modifier161(
    const std::string& attribute, std::int64_t flat_milli,
    std::int64_t percent_bp) {
  Modifier161 modifier;
  modifier.attribute = attribute;
  modifier.flat_milli = flat_milli;
  modifier.percent_bp = percent_bp;
  return modifier;
}

inline Buff161 make_buff161(
    const std::string& id, const std::string& name,
    Category161 category, DurationKind161 duration_kind,
    std::int64_t duration_ms, StackPolicy161 stack_policy,
    std::int64_t max_stacks, Dispel161 dispel,
    DispelClass161 dispel_class,
    std::int64_t tick_interval_ms,
    std::int64_t tick_amount_milli,
    const std::string& description) {
  Buff161 buff;
  buff.id = id;
  buff.name = name;
  buff.category = category;
  buff.duration_kind = duration_kind;
  buff.duration_ms = duration_ms;
  buff.stack_policy = stack_policy;
  buff.max_stacks = max_stacks;
  buff.dispel = dispel;
  buff.dispel_class = dispel_class;
  buff.tick_interval_ms = tick_interval_ms;
  buff.tick_amount_milli = tick_amount_milli;
  buff.description = description;
  return buff;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Full-stack
// totals multiply each modifier by max_stacks
// (flat and percentage both add per stack);
// single-instance policies author max_stacks 1,
// so their full-stack total is the one instance.
// Total ticks over a Timed duration is the floor
// of duration over interval; the total tick
// amount is that count times the per-tick amount
// at one stack, and the full-stack figure
// multiplies by max_stacks. Unknown, duplicate
// or empty modifiers contribute nothing and are
// diagnosed / withheld by name, never guessed.
namespace detail {
inline bool modifier_counted161(const Buff161& buff,
                                std::size_t index) {
  const Modifier161& modifier = buff.modifiers[index];
  if (!attribute_known161(modifier.attribute)) return false;
  if (modifier.flat_milli == 0 && modifier.percent_bp == 0)
    return false;
  if (modifier.percent_bp <= -10000) return false;
  for (std::size_t i = 0; i < index; ++i)
    if (buff.modifiers[i].attribute == modifier.attribute)
      return false;
  return true;
}
inline std::int64_t stacks161(const Buff161& buff) {
  return buff.max_stacks > 0 ? buff.max_stacks : 0;
}
}  // namespace detail

inline std::int64_t full_stack_flat_milli161(
    const Buff161& buff, const std::string& attribute) {
  std::int64_t total = 0;
  for (std::size_t i = 0; i < buff.modifiers.size(); ++i) {
    if (buff.modifiers[i].attribute != attribute) continue;
    if (!detail::modifier_counted161(buff, i)) continue;
    total += buff.modifiers[i].flat_milli *
             detail::stacks161(buff);
  }
  return total;
}

inline std::int64_t full_stack_percent_bp161(
    const Buff161& buff, const std::string& attribute) {
  std::int64_t total = 0;
  for (std::size_t i = 0; i < buff.modifiers.size(); ++i) {
    if (buff.modifiers[i].attribute != attribute) continue;
    if (!detail::modifier_counted161(buff, i)) continue;
    total += buff.modifiers[i].percent_bp *
             detail::stacks161(buff);
  }
  return total;
}

inline std::int64_t buff_full_stack_flat_milli161(
    const Buff161& buff) {
  std::int64_t total = 0;
  for (std::size_t i = 0; i < buff.modifiers.size(); ++i) {
    if (!detail::modifier_counted161(buff, i)) continue;
    total += buff.modifiers[i].flat_milli *
             detail::stacks161(buff);
  }
  return total;
}

inline std::int64_t buff_full_stack_percent_bp161(
    const Buff161& buff) {
  std::int64_t total = 0;
  for (std::size_t i = 0; i < buff.modifiers.size(); ++i) {
    if (!detail::modifier_counted161(buff, i)) continue;
    total += buff.modifiers[i].percent_bp *
             detail::stacks161(buff);
  }
  return total;
}

// Known total tick count over the authored
// duration; zero when no tick is authored, the
// effect is Instant or Permanent, or the tick is
// invalid (all withheld by name in evaluation).
inline std::int64_t total_ticks161(const Buff161& buff) {
  if (buff.duration_kind != DurationKind161::Timed)
    return 0;
  if (buff.duration_ms <= 0 || buff.tick_interval_ms <= 0)
    return 0;
  if (buff.tick_amount_milli == 0) return 0;
  if (buff.tick_interval_ms > buff.duration_ms) return 0;
  return buff.duration_ms / buff.tick_interval_ms;
}

inline std::int64_t total_tick_amount_milli161(
    const Buff161& buff) {
  return total_ticks161(buff) * buff.tick_amount_milli;
}

inline std::int64_t full_stack_tick_amount_milli161(
    const Buff161& buff) {
  return total_tick_amount_milli161(buff) *
         detail::stacks161(buff);
}

// Structural validation: shapes and ranges that
// are not diagnostics. A defect here refuses an
// edit or a deserialize by name.
inline std::string validate_state161(const State161& state) {
  if (!state.authored_only)
    return detail::err161("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxBuffs161)
    return detail::err161(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_modifiers_per_buff < 1 ||
      state.max_modifiers_per_buff >
          kMaxModifiersPerBuff161)
    return detail::err161(
        "MaxModifiersInvalid",
        "max_modifiers_per_buff=" +
            std::to_string(state.max_modifiers_per_buff));
  if (state.buffs.size() > kMaxBuffs161)
    return detail::err161(
        "BuffCountOverCap",
        "count=" + std::to_string(state.buffs.size()));
  for (const Buff161& buff : state.buffs) {
    if (!detail::valid_id161(buff.id))
      return detail::err161("BuffIdInvalid",
                            "id=" + buff.id);
    if (buff.name.size() > kMaxNameLength161 ||
        !detail::control_free161(buff.name))
      return detail::err161("BuffNameInvalid",
                            "id=" + buff.id);
    if (buff.duration_ms < -kMaxDurationMs161 ||
        buff.duration_ms > kMaxDurationMs161)
      return detail::err161("DurationInvalid",
                            "id=" + buff.id);
    if (buff.max_stacks < -kMaxStacks161 ||
        buff.max_stacks > kMaxStacks161)
      return detail::err161("MaxStacksInvalid",
                            "id=" + buff.id);
    if (buff.tick_interval_ms < -kMaxTickIntervalMs161 ||
        buff.tick_interval_ms > kMaxTickIntervalMs161)
      return detail::err161("TickIntervalInvalid",
                            "id=" + buff.id);
    if (buff.tick_amount_milli < -kMaxTickAmountMilli161 ||
        buff.tick_amount_milli > kMaxTickAmountMilli161)
      return detail::err161("TickAmountInvalid",
                            "id=" + buff.id);
    if (buff.description.size() >
            kMaxDescriptionLength161 ||
        !detail::control_free161(buff.description))
      return detail::err161("DescriptionInvalid",
                            "id=" + buff.id);
    if (buff.modifiers.size() > kMaxModifiersPerBuff161)
      return detail::err161(
          "ModifierCountOverCap",
          "id=" + buff.id + ":count=" +
              std::to_string(buff.modifiers.size()));
    for (const Modifier161& modifier : buff.modifiers) {
      if (!detail::valid_id161(modifier.attribute))
        return detail::err161(
            "AttributeIdInvalid",
            "id=" + buff.id +
                ":attribute=" + modifier.attribute);
      if (modifier.flat_milli < -kMaxFlatMilli161 ||
          modifier.flat_milli > kMaxFlatMilli161)
        return detail::err161(
            "FlatInvalid", "id=" + buff.id + ":attribute=" +
                               modifier.attribute);
      if (modifier.percent_bp < -kMaxPercentBp161 ||
          modifier.percent_bp > kMaxPercentBp161)
        return detail::err161(
            "PercentInvalid",
            "id=" + buff.id +
                ":attribute=" + modifier.attribute);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic161 {
  DiagnosticKind161 kind =
      DiagnosticKind161::InvalidDuration;
  std::string subject;    // buff id
  std::string reference;  // defect field / attribute
  std::size_t index = 0;       // row in the buff table
  std::size_t modifier_index = 0;  // modifier row
  std::string detail;          // full named line
};

namespace detail {
inline Diagnostic161 make_diagnostic161(
    DiagnosticKind161 kind, const std::string& subject,
    const std::string& reference, std::size_t index,
    std::size_t modifier_index, const std::string& extra) {
  Diagnostic161 diagnostic;
  diagnostic.kind = kind;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.modifier_index = modifier_index;
  diagnostic.detail =
      err161(diagnostic_kind_name161(kind),
             "subject=" + subject + ":field=" + reference +
                 ":" + extra);
  return diagnostic;
}
inline bool duration_valid161(const Buff161& buff) {
  switch (buff.duration_kind) {
    case DurationKind161::Timed:
      return buff.duration_ms > 0;
    case DurationKind161::Instant:
    case DurationKind161::Permanent:
      return buff.duration_ms == 0;
  }
  return false;
}
inline bool stack_limit_valid161(const Buff161& buff) {
  if (stack_policy_stacks161(buff.stack_policy))
    return buff.max_stacks >= 1;
  return buff.max_stacks == 1;
}
inline bool tick_valid161(const Buff161& buff) {
  if (buff.tick_interval_ms < 0) return false;
  if (buff.tick_interval_ms == 0)
    return buff.tick_amount_milli == 0;
  if (buff.tick_amount_milli == 0) return false;
  if (buff.duration_kind == DurationKind161::Instant)
    return false;
  if (buff.duration_kind == DurationKind161::Timed &&
      buff.duration_ms > 0 &&
      buff.tick_interval_ms > buff.duration_ms)
    return false;
  return true;
}
}  // namespace detail

inline std::vector<Diagnostic161> diagnostics161(
    const State161& state) {
  std::vector<Diagnostic161> out;
  if (state.buffs.size() > state.capacity) {
    out.push_back(detail::make_diagnostic161(
        DiagnosticKind161::CapacityExceeded, "buffs",
        "capacity", state.buffs.size(), 0,
        "buffs=" + std::to_string(state.buffs.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_buffs;
  for (std::size_t i = 0; i < state.buffs.size(); ++i) {
    const Buff161& buff = state.buffs[i];
    if (!seen_buffs.insert(buff.id).second) {
      out.push_back(detail::make_diagnostic161(
          DiagnosticKind161::DuplicateBuffId, buff.id, "id",
          i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (buff.modifiers.size() >
        state.max_modifiers_per_buff) {
      out.push_back(detail::make_diagnostic161(
          DiagnosticKind161::CapacityExceeded, buff.id,
          "modifiers", i, buff.modifiers.size(),
          "modifiers=" +
              std::to_string(buff.modifiers.size()) +
              ":max_modifiers_per_buff=" +
              std::to_string(state.max_modifiers_per_buff)));
    }
    if (detail::blank161(buff.name)) {
      out.push_back(detail::make_diagnostic161(
          DiagnosticKind161::EmptyBuffName, buff.id, "name",
          i, buff.modifiers.size(), "name=empty"));
    }
    if (!detail::duration_valid161(buff)) {
      out.push_back(detail::make_diagnostic161(
          DiagnosticKind161::InvalidDuration, buff.id,
          "duration", i, buff.modifiers.size(),
          std::string("duration_kind=") +
              duration_kind_name161(buff.duration_kind) +
              ":duration_ms=" +
              std::to_string(buff.duration_ms)));
    }
    if (!detail::stack_limit_valid161(buff)) {
      out.push_back(detail::make_diagnostic161(
          DiagnosticKind161::InvalidStackLimit, buff.id,
          "max_stacks", i, buff.modifiers.size(),
          std::string("stack_policy=") +
              stack_policy_name161(buff.stack_policy) +
              ":max_stacks=" +
              std::to_string(buff.max_stacks)));
    } else if (buff.duration_kind ==
                   DurationKind161::Instant &&
               stack_policy_stacks161(buff.stack_policy)) {
      out.push_back(detail::make_diagnostic161(
          DiagnosticKind161::StackPolicyConflict, buff.id,
          "stack_policy", i, buff.modifiers.size(),
          std::string("duration_kind=instant:stack_"
                      "policy=") +
              stack_policy_name161(buff.stack_policy) +
              ":max_stacks=" +
              std::to_string(buff.max_stacks)));
    }
    if (buff.dispel != Dispel161::Undispellable &&
        buff.dispel_class == DispelClass161::None) {
      out.push_back(detail::make_diagnostic161(
          DiagnosticKind161::DispelClassMissing, buff.id,
          "dispel_class", i, buff.modifiers.size(),
          std::string("dispel=") +
              dispel_name161(buff.dispel) +
              ":dispel_class=none"));
    } else if (buff.dispel == Dispel161::Undispellable &&
               buff.dispel_class != DispelClass161::None) {
      out.push_back(detail::make_diagnostic161(
          DiagnosticKind161::DispelClassConflict, buff.id,
          "dispel_class", i, buff.modifiers.size(),
          std::string("dispel=undispellable:dispel_"
                      "class=") +
              dispel_class_name161(buff.dispel_class)));
    }
    if (buff.modifiers.empty()) {
      out.push_back(detail::make_diagnostic161(
          DiagnosticKind161::EmptyModifiers, buff.id,
          "modifiers", i, 0, "modifiers=0"));
    }
    std::set<std::string> seen_attributes;
    for (std::size_t m = 0; m < buff.modifiers.size();
         ++m) {
      const Modifier161& modifier = buff.modifiers[m];
      if (!seen_attributes.insert(modifier.attribute)
               .second) {
        out.push_back(detail::make_diagnostic161(
            DiagnosticKind161::DuplicateModifier, buff.id,
            "modifier:" + modifier.attribute, i, m,
            "modifier=" + std::to_string(m) +
                ":flat_milli=" +
                std::to_string(modifier.flat_milli) +
                ":percent_bp=" +
                std::to_string(modifier.percent_bp)));
        continue;  // duplicates not re-diagnosed
      }
      if (!attribute_known161(modifier.attribute)) {
        out.push_back(detail::make_diagnostic161(
            DiagnosticKind161::UnknownAttribute, buff.id,
            "modifier:" + modifier.attribute, i, m,
            "modifier=" + std::to_string(m) +
                ":attribute=unknown:flat_milli=" +
                std::to_string(modifier.flat_milli) +
                ":percent_bp=" +
                std::to_string(modifier.percent_bp)));
      }
      if (modifier.flat_milli == 0 &&
          modifier.percent_bp == 0) {
        out.push_back(detail::make_diagnostic161(
            DiagnosticKind161::EmptyModifier, buff.id,
            "modifier:" + modifier.attribute, i, m,
            "modifier=" + std::to_string(m) +
                ":flat_milli=0:percent_bp=0"));
      } else if (modifier.percent_bp <= -10000) {
        out.push_back(detail::make_diagnostic161(
            DiagnosticKind161::InvalidModifierValue,
            buff.id, "percent_bp:" + modifier.attribute, i,
            m,
            "modifier=" + std::to_string(m) +
                ":percent_bp=" +
                std::to_string(modifier.percent_bp)));
      }
    }
    if (!detail::tick_valid161(buff)) {
      out.push_back(detail::make_diagnostic161(
          DiagnosticKind161::InvalidTick, buff.id, "tick",
          i, buff.modifiers.size(),
          std::string("duration_kind=") +
              duration_kind_name161(buff.duration_kind) +
              ":duration_ms=" +
              std::to_string(buff.duration_ms) +
              ":tick_interval_ms=" +
              std::to_string(buff.tick_interval_ms) +
              ":tick_amount_milli=" +
              std::to_string(buff.tick_amount_milli)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count161(
    const State161& state) {
  return diagnostics161(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A buff total
// is withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, invalid duration,
// invalid stack limit, stack policy conflict,
// empty modifiers, unknown or duplicate modifier,
// empty modifier, invalid modifier value, invalid
// tick, or modifiers over the authored bound); it
// is never guessed. An empty name and the dispel
// diagnostics do not withhold a total; the dispel
// diagnostics withhold the dispel verdict. Tick
// figures are also withheld by name when no tick
// is authored (NoTickAuthored, an authored state,
// not a diagnostic) or the duration is Permanent
// (PermanentDuration, unbounded total).
struct BuffEvaluation161 {
  std::string buff_id;
  bool known = false;
  bool withheld = true;
  std::size_t modifier_count = 0;
  std::int64_t full_stack_flat_milli = 0;    // known
  std::int64_t full_stack_percent_bp = 0;    // known
  bool tick_withheld = true;
  std::int64_t total_ticks = 0;              // known
  std::int64_t total_tick_amount_milli = 0;  // known
  std::int64_t full_stack_tick_amount_milli = 0;
  std::string status;       // ok / named withheld reason
  std::string tick_status;  // ok / named withheld reason
};

inline BuffEvaluation161 evaluate_buff161(
    const State161& state, const std::string& buff_id) {
  BuffEvaluation161 evaluation;
  evaluation.buff_id = buff_id;
  const Buff161* buff = state.find_buff(buff_id);
  if (buff == nullptr) {
    evaluation.status = detail::err161(
        "EvaluationWithheld",
        "buff=" + buff_id + ":reason=UnknownBuff");
    evaluation.tick_status = evaluation.status;
    return evaluation;
  }
  evaluation.known = true;
  evaluation.modifier_count = buff->modifiers.size();
  evaluation.full_stack_flat_milli =
      buff_full_stack_flat_milli161(*buff);
  evaluation.full_stack_percent_bp =
      buff_full_stack_percent_bp161(*buff);
  evaluation.total_ticks = total_ticks161(*buff);
  evaluation.total_tick_amount_milli =
      total_tick_amount_milli161(*buff);
  evaluation.full_stack_tick_amount_milli =
      full_stack_tick_amount_milli161(*buff);
  std::string withheld_reason;
  std::size_t buff_rows = 0;
  for (const Buff161& row : state.buffs)
    if (row.id == buff_id) ++buff_rows;
  if (buff_rows > 1) withheld_reason = "DuplicateBuffId";
  if (withheld_reason.empty()) {
    for (const Diagnostic161& diagnostic :
         diagnostics161(state)) {
      if (diagnostic.subject != buff_id) continue;
      switch (diagnostic.kind) {
        case DiagnosticKind161::InvalidDuration:
        case DiagnosticKind161::InvalidStackLimit:
        case DiagnosticKind161::StackPolicyConflict:
        case DiagnosticKind161::EmptyModifiers:
        case DiagnosticKind161::UnknownAttribute:
        case DiagnosticKind161::DuplicateModifier:
        case DiagnosticKind161::EmptyModifier:
        case DiagnosticKind161::InvalidModifierValue:
        case DiagnosticKind161::InvalidTick:
        case DiagnosticKind161::CapacityExceeded:
          if (withheld_reason.empty())
            withheld_reason =
                diagnostic_kind_name161(diagnostic.kind);
          break;
        default:
          break;
      }
    }
  }
  if (!withheld_reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err161(
        "EvaluationWithheld",
        "buff=" + buff_id + ":reason=" + withheld_reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  std::string tick_reason;
  if (buff->tick_interval_ms == 0 &&
      buff->tick_amount_milli == 0)
    tick_reason = "NoTickAuthored";
  if (tick_reason.empty() &&
      buff->duration_kind == DurationKind161::Permanent)
    tick_reason = "PermanentDuration";
  if (tick_reason.empty() && evaluation.withheld)
    tick_reason = withheld_reason;
  if (!tick_reason.empty()) {
    evaluation.tick_withheld = true;
    evaluation.tick_status = detail::err161(
        "TickWithheld",
        "buff=" + buff_id + ":reason=" + tick_reason);
  } else {
    evaluation.tick_withheld = false;
    evaluation.tick_status = "ok";
  }
  return evaluation;
}

// Dispel verdict for a queried purge class and
// purge flag, as a pure function of the authored
// definition: "dispellable", or a named
// not-dispellable reason, or withheld by name
// under a dispel diagnostic or a duplicate row.
inline std::string dispel_verdict161(
    const State161& state, const std::string& buff_id,
    DispelClass161 query_class, bool purge) {
  const Buff161* buff = state.find_buff(buff_id);
  if (buff == nullptr)
    return detail::err161(
        "DispelWithheld",
        "buff=" + buff_id + ":reason=UnknownBuff");
  std::size_t buff_rows = 0;
  for (const Buff161& row : state.buffs)
    if (row.id == buff_id) ++buff_rows;
  if (buff_rows > 1)
    return detail::err161(
        "DispelWithheld",
        "buff=" + buff_id + ":reason=DuplicateBuffId");
  for (const Diagnostic161& diagnostic :
       diagnostics161(state)) {
    if (diagnostic.subject != buff_id) continue;
    if (diagnostic.kind ==
            DiagnosticKind161::DispelClassMissing ||
        diagnostic.kind ==
            DiagnosticKind161::DispelClassConflict)
      return detail::err161(
          "DispelWithheld",
          "buff=" + buff_id + ":reason=" +
              diagnostic_kind_name161(diagnostic.kind));
  }
  if (buff->dispel == Dispel161::Undispellable)
    return "not_dispellable:Undispellable";
  if (buff->dispel == Dispel161::PurgeOnly && !purge)
    return "not_dispellable:PurgeOnly";
  if (query_class != buff->dispel_class)
    return "not_dispellable:ClassMismatch";
  return "dispellable";
}

// ---- Rows and summary ------------------------------
struct BuffRow161 {
  std::string buff_id;
  std::string name;
  std::string category;
  std::string duration;  // timed ms / instant / permanent
  std::string stack_policy;
  std::int64_t max_stacks = 0;
  std::string dispel;  // kind / class
  std::size_t modifier_count = 0;
  std::int64_t full_stack_flat_milli = 0;   // known
  std::int64_t full_stack_percent_bp = 0;   // known
  std::int64_t total_ticks = 0;             // known
  std::int64_t total_tick_amount_milli = 0;  // known
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<BuffRow161> buff_rows161(
    const State161& state) {
  const std::vector<Diagnostic161> diagnostics =
      diagnostics161(state);
  std::vector<BuffRow161> rows;
  std::set<std::string> seen_buffs;
  for (std::size_t i = 0; i < state.buffs.size(); ++i) {
    const Buff161& buff = state.buffs[i];
    BuffRow161 row;
    row.buff_id = buff.id;
    row.name = buff.name;
    row.category = category_name161(buff.category);
    row.duration =
        buff.duration_kind == DurationKind161::Timed
            ? std::to_string(buff.duration_ms) + "ms"
            : duration_kind_name161(buff.duration_kind);
    row.stack_policy = stack_policy_name161(buff.stack_policy);
    row.max_stacks = buff.max_stacks;
    row.dispel = std::string(dispel_name161(buff.dispel)) +
                 "/" +
                 dispel_class_name161(buff.dispel_class);
    row.modifier_count = buff.modifiers.size();
    row.full_stack_flat_milli =
        buff_full_stack_flat_milli161(buff);
    row.full_stack_percent_bp =
        buff_full_stack_percent_bp161(buff);
    row.total_ticks = total_ticks161(buff);
    row.total_tick_amount_milli =
        total_tick_amount_milli161(buff);
    row.status = "ok";
    for (const Diagnostic161& diagnostic : diagnostics) {
      if (diagnostic.subject == buff.id &&
          diagnostic.index == i) {
        row.status =
            diagnostic_kind_name161(diagnostic.kind);
        break;
      }
    }
    if (!seen_buffs.insert(buff.id).second &&
        row.status == "ok")
      row.status = "DuplicateBuffId";
    rows.push_back(row);
  }
  return rows;
}

struct ModifierRow161 {
  std::string buff_id;
  std::size_t modifier_index = 0;
  std::string attribute;
  std::int64_t flat_milli = 0;
  std::int64_t percent_bp = 0;
  std::int64_t full_stack_flat_milli = 0;   // known
  std::int64_t full_stack_percent_bp = 0;   // known
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<ModifierRow161> modifier_rows161(
    const State161& state) {
  const std::vector<Diagnostic161> diagnostics =
      diagnostics161(state);
  std::vector<ModifierRow161> rows;
  std::set<std::string> seen_buffs;
  for (std::size_t i = 0; i < state.buffs.size(); ++i) {
    const Buff161& buff = state.buffs[i];
    const bool duplicate_buff =
        !seen_buffs.insert(buff.id).second;
    for (std::size_t m = 0; m < buff.modifiers.size();
         ++m) {
      const Modifier161& modifier = buff.modifiers[m];
      ModifierRow161 row;
      row.buff_id = buff.id;
      row.modifier_index = m;
      row.attribute = modifier.attribute;
      row.flat_milli = modifier.flat_milli;
      row.percent_bp = modifier.percent_bp;
      if (detail::modifier_counted161(buff, m)) {
        row.full_stack_flat_milli =
            modifier.flat_milli * detail::stacks161(buff);
        row.full_stack_percent_bp =
            modifier.percent_bp * detail::stacks161(buff);
      }
      row.status = "ok";
      for (const Diagnostic161& diagnostic : diagnostics) {
        if (diagnostic.index != i ||
            diagnostic.subject != buff.id ||
            diagnostic.modifier_index != m)
          continue;
        switch (diagnostic.kind) {
          case DiagnosticKind161::UnknownAttribute:
          case DiagnosticKind161::DuplicateModifier:
          case DiagnosticKind161::EmptyModifier:
          case DiagnosticKind161::InvalidModifierValue:
            row.status =
                diagnostic_kind_name161(diagnostic.kind);
            break;
          default:
            break;
        }
        if (row.status != "ok") break;
      }
      if (duplicate_buff && row.status == "ok")
        row.status = "DuplicateBuffId";
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary161 {
  std::size_t buff_count = 0;
  std::size_t distinct_buff_count = 0;
  std::size_t modifier_count = 0;  // distinct buffs
  std::int64_t total_full_stack_flat_milli = 0;  // known
  std::int64_t total_full_stack_percent_bp = 0;  // known
  std::int64_t total_tick_amount_milli = 0;      // known
  std::size_t withheld_buff_count = 0;
  std::size_t tick_withheld_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t definition_count = 0;
  std::size_t modifier_diag_count = 0;
  std::size_t dispel_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary161 summary161(const State161& state) {
  Summary161 summary;
  summary.buff_count = state.buffs.size();
  std::set<std::string> seen_buffs;
  for (const Buff161& buff : state.buffs) {
    if (!seen_buffs.insert(buff.id).second) continue;
    ++summary.distinct_buff_count;
    summary.modifier_count += buff.modifiers.size();
    summary.total_full_stack_flat_milli +=
        buff_full_stack_flat_milli161(buff);
    summary.total_full_stack_percent_bp +=
        buff_full_stack_percent_bp161(buff);
    summary.total_tick_amount_milli +=
        total_tick_amount_milli161(buff);
    const BuffEvaluation161 evaluation =
        evaluate_buff161(state, buff.id);
    if (evaluation.withheld) ++summary.withheld_buff_count;
    if (evaluation.tick_withheld)
      ++summary.tick_withheld_count;
  }
  const std::vector<Diagnostic161> diagnostics =
      diagnostics161(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic161& diagnostic : diagnostics) {
    switch (diagnostic.kind) {
      case DiagnosticKind161::EmptyBuffName:
      case DiagnosticKind161::InvalidDuration:
      case DiagnosticKind161::InvalidStackLimit:
      case DiagnosticKind161::StackPolicyConflict:
      case DiagnosticKind161::InvalidTick:
        ++summary.definition_count;
        break;
      case DiagnosticKind161::EmptyModifiers:
      case DiagnosticKind161::UnknownAttribute:
      case DiagnosticKind161::DuplicateModifier:
      case DiagnosticKind161::EmptyModifier:
      case DiagnosticKind161::InvalidModifierValue:
        ++summary.modifier_diag_count;
        break;
      case DiagnosticKind161::DispelClassMissing:
      case DiagnosticKind161::DispelClassConflict:
        ++summary.dispel_count;
        break;
      case DiagnosticKind161::CapacityExceeded:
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
// Nine buff rows / eight distinct, exactly six
// diagnostics: venom modifies an unknown luck
// attribute; rally authors a timed duration of
// zero milliseconds; curse_of_frailty is
// strongest-only yet authors three stacks;
// second_wind is an instant effect with no
// modifier entries; frostbite is dispellable
// with no purge class named; a duplicate
// swift_wind row stands last. swift_wind (stack
// to five, dispellable magic), ember_burn (stack
// to three, a 1000ms tick over 6000ms) and
// stone_skin (permanent, undispellable) are
// clean; frostbite's dispel defect withholds its
// verdict only, so its totals still count. Known
// full-stack flat total 14000 milli, known
// full-stack percentage -5000bp, known total tick
// amount -140000 milli (known contributions of
// withheld rows still count, as in loot160); five
// buff totals and six tick figures are withheld
// by name. Healing
// reassigns luck to the placeholder known
// attribute max_health (disclosed), authors a
// placeholder 10000ms duration, authors one
// stack, adds a placeholder max_health modifier,
// assigns the magic purge class (disclosed) and
// drops the duplicate row: summary ok, eight
// buffs, eleven modifiers, full-stack flat 19000
// milli, full-stack percentage 0bp, total tick
// amount -140000 milli.
inline State161 make_demo_state161() {
  State161 state;
  state.capacity = 64;
  state.max_modifiers_per_buff = 16;

  Buff161 swift = make_buff161(
      "swift_wind", "Swift wind", Category161::Buff,
      DurationKind161::Timed, 12000, StackPolicy161::Stack,
      5, Dispel161::Dispellable, DispelClass161::Magic, 0,
      0, "A tailwind that quickens step and hand.");
  swift.modifiers.push_back(
      make_modifier161("move_speed", 0, 800));
  swift.modifiers.push_back(
      make_modifier161("attack_speed", 0, 500));

  Buff161 ember = make_buff161(
      "ember_burn", "Ember burn", Category161::Debuff,
      DurationKind161::Timed, 6000, StackPolicy161::Stack,
      3, Dispel161::Dispellable, DispelClass161::Magic,
      1000, -15000, "Smouldering embers eat at armour.");
  ember.modifiers.push_back(
      make_modifier161("armor", -2000, 0));

  Buff161 stone = make_buff161(
      "stone_skin", "Stone skin", Category161::Buff,
      DurationKind161::Permanent, 0,
      StackPolicy161::Refresh, 1, Dispel161::Undispellable,
      DispelClass161::None, 0, 0,
      "Skin like dressed stone, until removed.");
  stone.modifiers.push_back(
      make_modifier161("armor", 10000, 0));
  stone.modifiers.push_back(
      make_modifier161("magic_resist", 5000, 0));

  Buff161 venom = make_buff161(
      "venom", "Venom", Category161::Debuff,
      DurationKind161::Timed, 8000,
      StackPolicy161::Independent, 4,
      Dispel161::Dispellable, DispelClass161::Poison, 2000,
      -8000, "Each bite of venom runs its own course.");
  venom.modifiers.push_back(
      make_modifier161("luck", 1000, 0));

  Buff161 rally = make_buff161(
      "rally", "Rally", Category161::Buff,
      DurationKind161::Timed, 0, StackPolicy161::Refresh, 1,
      Dispel161::Dispellable, DispelClass161::Magic, 0, 0,
      "A shouted rally that steadies the line.");
  rally.modifiers.push_back(
      make_modifier161("attack_power", 5000, 0));

  Buff161 curse = make_buff161(
      "curse_of_frailty", "Curse of frailty",
      Category161::Debuff, DurationKind161::Timed, 15000,
      StackPolicy161::StrongestOnly, 3,
      Dispel161::PurgeOnly, DispelClass161::Curse, 0, 0,
      "Only the strongest frailty curse counts.");
  curse.modifiers.push_back(
      make_modifier161("max_health", 0, -1000));
  curse.modifiers.push_back(
      make_modifier161("move_speed", 0, -1500));

  Buff161 second = make_buff161(
      "second_wind", "Second wind", Category161::Buff,
      DurationKind161::Instant, 0, StackPolicy161::Refresh,
      1, Dispel161::Undispellable, DispelClass161::None, 0,
      0, "A single breath that restores at once.");

  Buff161 frost = make_buff161(
      "frostbite", "Frostbite", Category161::Debuff,
      DurationKind161::Timed, 9000, StackPolicy161::Stack,
      2, Dispel161::Dispellable, DispelClass161::None,
      3000, -6000, "Cold that slows and bites.");
  frost.modifiers.push_back(
      make_modifier161("move_speed", 0, -2000));

  state.buffs.push_back(swift);
  state.buffs.push_back(ember);
  state.buffs.push_back(stone);
  state.buffs.push_back(venom);
  state.buffs.push_back(rally);
  state.buffs.push_back(curse);
  state.buffs.push_back(second);
  state.buffs.push_back(frost);
  state.buffs.push_back(swift);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte161(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text161(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (safe_byte161(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text161(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte161(static_cast<unsigned char>(c)))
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
    if (safe_byte161(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines161(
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
inline std::vector<std::string> split_fields161(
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
inline bool field_value161(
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
inline bool parse_u64_161(const std::string& text,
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
inline bool parse_i64_161(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_161(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag161(const std::string& text,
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
inline std::string malformed161(const std::string& where) {
  return err161("Malformed", where);
}
inline bool category_from161(const std::string& name,
                             Category161* out) {
  if (name == "buff") {
    *out = Category161::Buff;
    return true;
  }
  if (name == "debuff") {
    *out = Category161::Debuff;
    return true;
  }
  if (name == "neutral") {
    *out = Category161::Neutral;
    return true;
  }
  return false;
}
inline bool duration_kind_from161(const std::string& name,
                                  DurationKind161* out) {
  if (name == "timed") {
    *out = DurationKind161::Timed;
    return true;
  }
  if (name == "instant") {
    *out = DurationKind161::Instant;
    return true;
  }
  if (name == "permanent") {
    *out = DurationKind161::Permanent;
    return true;
  }
  return false;
}
inline bool stack_policy_from161(const std::string& name,
                                 StackPolicy161* out) {
  if (name == "refresh") {
    *out = StackPolicy161::Refresh;
    return true;
  }
  if (name == "stack") {
    *out = StackPolicy161::Stack;
    return true;
  }
  if (name == "independent") {
    *out = StackPolicy161::Independent;
    return true;
  }
  if (name == "strongest_only") {
    *out = StackPolicy161::StrongestOnly;
    return true;
  }
  if (name == "replace") {
    *out = StackPolicy161::Replace;
    return true;
  }
  return false;
}
inline bool dispel_from161(const std::string& name,
                           Dispel161* out) {
  if (name == "dispellable") {
    *out = Dispel161::Dispellable;
    return true;
  }
  if (name == "purge_only") {
    *out = Dispel161::PurgeOnly;
    return true;
  }
  if (name == "undispellable") {
    *out = Dispel161::Undispellable;
    return true;
  }
  return false;
}
inline bool dispel_class_from161(const std::string& name,
                                 DispelClass161* out) {
  if (name == "none") {
    *out = DispelClass161::None;
    return true;
  }
  if (name == "magic") {
    *out = DispelClass161::Magic;
    return true;
  }
  if (name == "curse") {
    *out = DispelClass161::Curse;
    return true;
  }
  if (name == "poison") {
    *out = DispelClass161::Poison;
    return true;
  }
  if (name == "disease") {
    *out = DispelClass161::Disease;
    return true;
  }
  if (name == "enrage") {
    *out = DispelClass161::Enrage;
    return true;
  }
  return false;
}
}  // namespace detail

inline std::string serialize161(const State161& state) {
  std::string out = "weftforge-buff161 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_modifiers_per_buff=" +
         std::to_string(state.max_modifiers_per_buff);
  out += "\n";
  out += "buffs count=" + std::to_string(state.buffs.size()) +
         "\n";
  for (const Buff161& buff : state.buffs) {
    out += "buff id=" + buff.id;
    out += " name=" + detail::encode_text161(buff.name);
    out += " category=";
    out += category_name161(buff.category);
    out += " duration_kind=";
    out += duration_kind_name161(buff.duration_kind);
    out += " duration_ms=" + std::to_string(buff.duration_ms);
    out += " stack_policy=";
    out += stack_policy_name161(buff.stack_policy);
    out += " max_stacks=" + std::to_string(buff.max_stacks);
    out += " dispel=";
    out += dispel_name161(buff.dispel);
    out += " dispel_class=";
    out += dispel_class_name161(buff.dispel_class);
    out += " tick_interval_ms=" +
           std::to_string(buff.tick_interval_ms);
    out += " tick_amount_milli=" +
           std::to_string(buff.tick_amount_milli);
    out += " modifiers=" +
           std::to_string(buff.modifiers.size());
    out += " description=" +
           detail::encode_text161(buff.description);
    out += "\n";
    for (const Modifier161& modifier : buff.modifiers) {
      out += "modifier attribute=" + modifier.attribute;
      out += " flat_milli=" +
             std::to_string(modifier.flat_milli);
      out += " percent_bp=" +
             std::to_string(modifier.percent_bp);
      out += "\n";
    }
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, unknown attributes,
// invalid durations) round-trip as diagnostics.
inline std::string deserialize161(const std::string& text,
                                  State161* target) {
  if (target == nullptr)
    return detail::err161("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines161(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-buff161 1")
    return detail::malformed161("header");
  State161 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields161(next());
    std::string authored;
    std::string capacity;
    std::string max_modifiers;
    if (fields.size() != 4 || fields[0] != "settings" ||
        !detail::field_value161(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value161(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value161(fields, 3,
                                "max_modifiers_per_buff",
                                &max_modifiers))
      return detail::malformed161("settings");
    bool authored_only = false;
    if (!detail::parse_flag161(authored, &authored_only))
      return detail::malformed161("settings_authored_only");
    if (!authored_only)
      return detail::err161("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_161(capacity, &parsed) ||
        parsed > kMaxBuffs161)
      return detail::malformed161("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_161(max_modifiers, &parsed) ||
        parsed > kMaxModifiersPerBuff161)
      return detail::malformed161("settings_max_modifiers");
    candidate.max_modifiers_per_buff =
        static_cast<std::size_t>(parsed);
  }
  std::size_t buff_count = 0;
  {
    const std::string line = next();
    const std::string head = "buffs count=";
    if (line.compare(0, head.size(), head) != 0)
      return detail::malformed161("buffs_count_line");
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_161(line.substr(head.size()),
                               &parsed))
      return detail::malformed161("buffs_count_number");
    if (parsed > kMaxBuffs161)
      return detail::malformed161("buffs_count_range");
    buff_count = static_cast<std::size_t>(parsed);
  }
  for (std::size_t i = 0; i < buff_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields161(next());
    if (fields.size() != 14 || fields[0] != "buff")
      return detail::malformed161("buff_shape");
    Buff161 buff;
    std::string value;
    if (!detail::field_value161(fields, 1, "id", &buff.id))
      return detail::malformed161("buff_id_field");
    if (!detail::field_value161(fields, 2, "name", &value) ||
        !detail::decode_text161(value, &buff.name))
      return detail::malformed161("buff_name_escape");
    if (!detail::field_value161(fields, 3, "category",
                                &value) ||
        !detail::category_from161(value, &buff.category))
      return detail::malformed161("buff_category");
    if (!detail::field_value161(fields, 4, "duration_kind",
                                &value) ||
        !detail::duration_kind_from161(value,
                                       &buff.duration_kind))
      return detail::malformed161("buff_duration_kind");
    if (!detail::field_value161(fields, 5, "duration_ms",
                                &value) ||
        !detail::parse_i64_161(value, &buff.duration_ms))
      return detail::malformed161("buff_duration_ms");
    if (!detail::field_value161(fields, 6, "stack_policy",
                                &value) ||
        !detail::stack_policy_from161(value,
                                      &buff.stack_policy))
      return detail::malformed161("buff_stack_policy");
    if (!detail::field_value161(fields, 7, "max_stacks",
                                &value) ||
        !detail::parse_i64_161(value, &buff.max_stacks))
      return detail::malformed161("buff_max_stacks");
    if (!detail::field_value161(fields, 8, "dispel",
                                &value) ||
        !detail::dispel_from161(value, &buff.dispel))
      return detail::malformed161("buff_dispel");
    if (!detail::field_value161(fields, 9, "dispel_class",
                                &value) ||
        !detail::dispel_class_from161(value,
                                      &buff.dispel_class))
      return detail::malformed161("buff_dispel_class");
    if (!detail::field_value161(fields, 10,
                                "tick_interval_ms", &value) ||
        !detail::parse_i64_161(value, &buff.tick_interval_ms))
      return detail::malformed161("buff_tick_interval_ms");
    if (!detail::field_value161(fields, 11,
                                "tick_amount_milli", &value) ||
        !detail::parse_i64_161(value,
                               &buff.tick_amount_milli))
      return detail::malformed161("buff_tick_amount_milli");
    std::uint64_t modifier_count = 0;
    if (!detail::field_value161(fields, 12, "modifiers",
                                &value) ||
        !detail::parse_u64_161(value, &modifier_count) ||
        modifier_count > kMaxModifiersPerBuff161)
      return detail::malformed161("buff_modifiers_count");
    if (!detail::field_value161(fields, 13, "description",
                                &value) ||
        !detail::decode_text161(value, &buff.description))
      return detail::malformed161("buff_description_escape");
    for (std::uint64_t m = 0; m < modifier_count; ++m) {
      const std::vector<std::string> modifier_fields =
          detail::split_fields161(next());
      if (modifier_fields.size() != 4 ||
          modifier_fields[0] != "modifier")
        return detail::malformed161("modifier_shape");
      Modifier161 modifier;
      if (!detail::field_value161(modifier_fields, 1,
                                  "attribute",
                                  &modifier.attribute))
        return detail::malformed161("modifier_attribute_field");
      if (!detail::field_value161(modifier_fields, 2,
                                  "flat_milli", &value) ||
          !detail::parse_i64_161(value, &modifier.flat_milli))
        return detail::malformed161("modifier_flat_milli");
      if (!detail::field_value161(modifier_fields, 3,
                                  "percent_bp", &value) ||
          !detail::parse_i64_161(value, &modifier.percent_bp))
        return detail::malformed161("modifier_percent_bp");
      buff.modifiers.push_back(modifier);
    }
    candidate.buffs.push_back(buff);
  }
  if (next() != "end")
    return detail::malformed161("missing_end");
  if (at != lines.size())
    return detail::malformed161("trailing");
  const std::string error = validate_state161(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity161(
    const Diagnostic161& diagnostic) {
  return std::string(
             diagnostic_kind_name161(diagnostic.kind)) +
         "|" + diagnostic.subject + "|" +
         diagnostic.reference;
}
inline std::string commit161(State161* state,
                             State161 candidate) {
  const std::string error = validate_state161(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic161& diagnostic :
       diagnostics161(*state))
    ++before[diagnostic_identity161(diagnostic)];
  for (const Diagnostic161& diagnostic :
       diagnostics161(candidate)) {
    const std::string identity =
        diagnostic_identity161(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err161("EditCreatesDiagnostic",
                    diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Buff161* mutable_buff161(State161* state,
                                const std::string& id) {
  for (Buff161& buff : state->buffs)
    if (buff.id == id) return &buff;
  return nullptr;
}
inline std::string buff_unknown161(const std::string& id) {
  return err161("BuffUnknown", "buff=" + id);
}
inline std::string modifier_unknown161(
    const std::string& buff_id, std::size_t modifier) {
  return err161("ModifierUnknown",
                "buff=" + buff_id + ":modifier=" +
                    std::to_string(modifier));
}
}  // namespace detail

inline std::string add_buff161(State161* state,
                               const Buff161& buff) {
  if (state == nullptr)
    return detail::err161("NullTarget", "add_buff");
  State161 candidate = *state;
  candidate.buffs.push_back(buff);
  return detail::commit161(state, std::move(candidate));
}

inline std::string remove_buff161(State161* state,
                                  const std::string& id) {
  if (state == nullptr)
    return detail::err161("NullTarget", "remove_buff");
  if (state->find_buff(id) == nullptr)
    return detail::buff_unknown161(id);
  State161 candidate = *state;
  candidate.buffs.erase(
      std::remove_if(candidate.buffs.begin(),
                     candidate.buffs.end(),
                     [&id](const Buff161& buff) {
                       return buff.id == id;
                     }),
      candidate.buffs.end());
  return detail::commit161(state, std::move(candidate));
}

inline std::string rename_buff_id161(
    State161* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err161("NullTarget", "rename_buff_id");
  if (state->find_buff(id) == nullptr)
    return detail::buff_unknown161(id);
  State161 candidate = *state;
  for (Buff161& buff : candidate.buffs)
    if (buff.id == id) buff.id = new_id;
  return detail::commit161(state, std::move(candidate));
}

inline std::string set_buff_name161(State161* state,
                                    const std::string& id,
                                    const std::string& name) {
  if (state == nullptr)
    return detail::err161("NullTarget", "set_buff_name");
  if (state->find_buff(id) == nullptr)
    return detail::buff_unknown161(id);
  State161 candidate = *state;
  detail::mutable_buff161(&candidate, id)->name = name;
  return detail::commit161(state, std::move(candidate));
}

inline std::string set_buff_category161(
    State161* state, const std::string& id,
    Category161 category) {
  if (state == nullptr)
    return detail::err161("NullTarget", "set_buff_category");
  if (state->find_buff(id) == nullptr)
    return detail::buff_unknown161(id);
  State161 candidate = *state;
  detail::mutable_buff161(&candidate, id)->category =
      category;
  return detail::commit161(state, std::move(candidate));
}

// Author duration kind and milliseconds in one
// transaction, so moving between timed, instant
// and permanent never creates an intermediate
// diagnostic.
inline std::string set_duration161(
    State161* state, const std::string& id,
    DurationKind161 duration_kind,
    std::int64_t duration_ms) {
  if (state == nullptr)
    return detail::err161("NullTarget", "set_duration");
  if (state->find_buff(id) == nullptr)
    return detail::buff_unknown161(id);
  State161 candidate = *state;
  Buff161* buff = detail::mutable_buff161(&candidate, id);
  buff->duration_kind = duration_kind;
  buff->duration_ms = duration_ms;
  return detail::commit161(state, std::move(candidate));
}

// Author stack policy and its limit in one
// transaction.
inline std::string set_stack161(State161* state,
                                const std::string& id,
                                StackPolicy161 stack_policy,
                                std::int64_t max_stacks) {
  if (state == nullptr)
    return detail::err161("NullTarget", "set_stack");
  if (state->find_buff(id) == nullptr)
    return detail::buff_unknown161(id);
  State161 candidate = *state;
  Buff161* buff = detail::mutable_buff161(&candidate, id);
  buff->stack_policy = stack_policy;
  buff->max_stacks = max_stacks;
  return detail::commit161(state, std::move(candidate));
}

// Author dispel behaviour and purge class in one
// transaction.
inline std::string set_dispel161(
    State161* state, const std::string& id,
    Dispel161 dispel, DispelClass161 dispel_class) {
  if (state == nullptr)
    return detail::err161("NullTarget", "set_dispel");
  if (state->find_buff(id) == nullptr)
    return detail::buff_unknown161(id);
  State161 candidate = *state;
  Buff161* buff = detail::mutable_buff161(&candidate, id);
  buff->dispel = dispel;
  buff->dispel_class = dispel_class;
  return detail::commit161(state, std::move(candidate));
}

// Author tick interval and per-tick amount in one
// transaction.
inline std::string set_tick161(
    State161* state, const std::string& id,
    std::int64_t tick_interval_ms,
    std::int64_t tick_amount_milli) {
  if (state == nullptr)
    return detail::err161("NullTarget", "set_tick");
  if (state->find_buff(id) == nullptr)
    return detail::buff_unknown161(id);
  State161 candidate = *state;
  Buff161* buff = detail::mutable_buff161(&candidate, id);
  buff->tick_interval_ms = tick_interval_ms;
  buff->tick_amount_milli = tick_amount_milli;
  return detail::commit161(state, std::move(candidate));
}

inline std::string set_buff_description161(
    State161* state, const std::string& id,
    const std::string& description) {
  if (state == nullptr)
    return detail::err161("NullTarget",
                          "set_buff_description");
  if (state->find_buff(id) == nullptr)
    return detail::buff_unknown161(id);
  State161 candidate = *state;
  detail::mutable_buff161(&candidate, id)->description =
      description;
  return detail::commit161(state, std::move(candidate));
}

inline std::string add_modifier161(
    State161* state, const std::string& id,
    const Modifier161& modifier) {
  if (state == nullptr)
    return detail::err161("NullTarget", "add_modifier");
  if (state->find_buff(id) == nullptr)
    return detail::buff_unknown161(id);
  State161 candidate = *state;
  detail::mutable_buff161(&candidate, id)
      ->modifiers.push_back(modifier);
  return detail::commit161(state, std::move(candidate));
}

inline std::string remove_modifier161(
    State161* state, const std::string& id,
    std::size_t modifier_index) {
  if (state == nullptr)
    return detail::err161("NullTarget", "remove_modifier");
  const Buff161* buff = state->find_buff(id);
  if (buff == nullptr) return detail::buff_unknown161(id);
  if (modifier_index >= buff->modifiers.size())
    return detail::modifier_unknown161(id, modifier_index);
  State161 candidate = *state;
  std::vector<Modifier161>* modifiers =
      &detail::mutable_buff161(&candidate, id)->modifiers;
  modifiers->erase(
      modifiers->begin() +
      static_cast<std::ptrdiff_t>(modifier_index));
  return detail::commit161(state, std::move(candidate));
}

inline std::string set_modifier_attribute161(
    State161* state, const std::string& id,
    std::size_t modifier_index,
    const std::string& attribute) {
  if (state == nullptr)
    return detail::err161("NullTarget",
                          "set_modifier_attribute");
  const Buff161* buff = state->find_buff(id);
  if (buff == nullptr) return detail::buff_unknown161(id);
  if (modifier_index >= buff->modifiers.size())
    return detail::modifier_unknown161(id, modifier_index);
  State161 candidate = *state;
  detail::mutable_buff161(&candidate, id)
      ->modifiers[modifier_index]
      .attribute = attribute;
  return detail::commit161(state, std::move(candidate));
}

inline std::string set_modifier_flat161(
    State161* state, const std::string& id,
    std::size_t modifier_index, std::int64_t flat_milli) {
  if (state == nullptr)
    return detail::err161("NullTarget", "set_modifier_flat");
  const Buff161* buff = state->find_buff(id);
  if (buff == nullptr) return detail::buff_unknown161(id);
  if (modifier_index >= buff->modifiers.size())
    return detail::modifier_unknown161(id, modifier_index);
  State161 candidate = *state;
  detail::mutable_buff161(&candidate, id)
      ->modifiers[modifier_index]
      .flat_milli = flat_milli;
  return detail::commit161(state, std::move(candidate));
}

inline std::string set_modifier_percent161(
    State161* state, const std::string& id,
    std::size_t modifier_index, std::int64_t percent_bp) {
  if (state == nullptr)
    return detail::err161("NullTarget",
                          "set_modifier_percent");
  const Buff161* buff = state->find_buff(id);
  if (buff == nullptr) return detail::buff_unknown161(id);
  if (modifier_index >= buff->modifiers.size())
    return detail::modifier_unknown161(id, modifier_index);
  State161 candidate = *state;
  detail::mutable_buff161(&candidate, id)
      ->modifiers[modifier_index]
      .percent_bp = percent_bp;
  return detail::commit161(state, std::move(candidate));
}

inline std::string swap_modifiers161(State161* state,
                                     const std::string& id,
                                     std::size_t first,
                                     std::size_t second) {
  if (state == nullptr)
    return detail::err161("NullTarget", "swap_modifiers");
  const Buff161* buff = state->find_buff(id);
  if (buff == nullptr) return detail::buff_unknown161(id);
  if (first >= buff->modifiers.size())
    return detail::modifier_unknown161(id, first);
  if (second >= buff->modifiers.size())
    return detail::modifier_unknown161(id, second);
  State161 candidate = *state;
  std::vector<Modifier161>* modifiers =
      &detail::mutable_buff161(&candidate, id)->modifiers;
  std::swap((*modifiers)[first], (*modifiers)[second]);
  return detail::commit161(state, std::move(candidate));
}

inline std::string set_capacity161(State161* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err161("NullTarget", "set_capacity");
  State161 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit161(state, std::move(candidate));
}

inline std::string set_limits161(
    State161* state, std::size_t capacity,
    std::size_t max_modifiers_per_buff) {
  if (state == nullptr)
    return detail::err161("NullTarget", "set_limits");
  State161 candidate = *state;
  candidate.capacity = capacity;
  candidate.max_modifiers_per_buff = max_modifiers_per_buff;
  return detail::commit161(state, std::move(candidate));
}

inline std::string load_demo161(State161* state) {
  if (state == nullptr)
    return detail::err161("NullTarget", "load_demo");
  State161 candidate = make_demo_state161();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear161(State161* state) {
  if (state == nullptr)
    return detail::err161("NullTarget", "clear");
  State161 candidate;
  candidate.capacity = state->capacity;
  candidate.max_modifiers_per_buff =
      state->max_modifiers_per_buff;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

// Heal the first diagnostic, one at a time. The
// heal must strictly reduce the diagnostic count
// or it is refused byte-identical. Placeholder
// names, durations, stack limits, purge classes,
// modifiers, tick values and raised limits are
// authored and disclosed through the healed line:
// an unknown attribute is reassigned to the first
// known attribute the buff does not already
// modify (disclosed placeholder; removing it
// would empty the modifier list when it is the
// only entry, and reassigning keeps the authored
// values), an empty modifier list gains a
// disclosed placeholder modifier, and a duplicate
// modifier is removed keeping the first.
inline std::string heal_first161(State161* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err161("NullTarget", "heal_first");
  const std::vector<Diagnostic161> diagnostics =
      diagnostics161(*state);
  if (diagnostics.empty())
    return detail::err161("NoDiagnostic", "heal_first");
  const Diagnostic161 first = diagnostics.front();
  State161 candidate = *state;
  std::string action;
  const auto buff_at = [&candidate, &first]() -> Buff161* {
    if (first.index >= candidate.buffs.size()) return nullptr;
    return &candidate.buffs[first.index];
  };
  // First known attribute the buff does not
  // already modify, empty when it modifies all.
  const auto placeholder_attribute =
      [](const Buff161& buff) -> std::string {
    for (const std::string& known : known_attributes161()) {
      bool present = false;
      for (const Modifier161& modifier : buff.modifiers)
        if (modifier.attribute == known) present = true;
      if (!present) return known;
    }
    return "";
  };
  const auto raise_modifier_bound =
      [&candidate](const Buff161& buff, std::string* note) {
    if (buff.modifiers.size() + 1 >
        candidate.max_modifiers_per_buff) {
      candidate.max_modifiers_per_buff =
          buff.modifiers.size() + 1;
      *note += " (raised authored max modifiers per buff "
               "to " +
               std::to_string(
                   candidate.max_modifiers_per_buff) +
               ", disclosed)";
    }
  };
  switch (first.kind) {
    case DiagnosticKind161::CapacityExceeded: {
      if (first.subject == "buffs") {
        candidate.capacity = candidate.buffs.size();
        action = "raised authored buff capacity to " +
                 std::to_string(candidate.capacity);
      } else {
        Buff161* buff = buff_at();
        if (buff == nullptr) break;
        candidate.max_modifiers_per_buff =
            buff->modifiers.size();
        action =
            "raised authored max modifiers per buff to " +
            std::to_string(candidate.max_modifiers_per_buff);
      }
      action += " (disclosed)";
      break;
    }
    case DiagnosticKind161::DuplicateBuffId: {
      if (buff_at() == nullptr) break;
      candidate.buffs.erase(
          candidate.buffs.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate buff row " + first.subject +
               " (first row kept, disclosed removal)";
      break;
    }
    case DiagnosticKind161::EmptyBuffName: {
      Buff161* buff = buff_at();
      if (buff == nullptr) break;
      buff->name = buff->id;
      action = "authored placeholder buff name " + buff->id +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind161::InvalidDuration: {
      Buff161* buff = buff_at();
      if (buff == nullptr) break;
      if (buff->duration_kind == DurationKind161::Timed) {
        buff->duration_ms = 10000;
        action = "authored placeholder duration 10000ms "
                 "for " +
                 buff->id + " (disclosed placeholder)";
      } else {
        action = "authored placeholder duration 0ms for " +
                 buff->id + " " +
                 duration_kind_name161(buff->duration_kind) +
                 " (disclosed placeholder)";
        buff->duration_ms = 0;
      }
      break;
    }
    case DiagnosticKind161::InvalidStackLimit: {
      Buff161* buff = buff_at();
      if (buff == nullptr) break;
      buff->max_stacks = 1;
      action = "authored placeholder max stacks 1 for " +
               buff->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind161::StackPolicyConflict: {
      Buff161* buff = buff_at();
      if (buff == nullptr) break;
      action = std::string("authored placeholder stack "
                           "policy refresh max stacks 1 "
                           "for instant ") +
               buff->id + " (was " +
               stack_policy_name161(buff->stack_policy) +
               ", disclosed placeholder)";
      buff->stack_policy = StackPolicy161::Refresh;
      buff->max_stacks = 1;
      break;
    }
    case DiagnosticKind161::DispelClassMissing: {
      Buff161* buff = buff_at();
      if (buff == nullptr) break;
      buff->dispel_class = DispelClass161::Magic;
      action = "assigned placeholder purge class magic to " +
               buff->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind161::DispelClassConflict: {
      Buff161* buff = buff_at();
      if (buff == nullptr) break;
      action = std::string("cleared purge class ") +
               dispel_class_name161(buff->dispel_class) +
               " on undispellable " + buff->id +
               " (disclosed)";
      buff->dispel_class = DispelClass161::None;
      break;
    }
    case DiagnosticKind161::EmptyModifiers: {
      Buff161* buff = buff_at();
      if (buff == nullptr) break;
      std::string note;
      raise_modifier_bound(*buff, &note);
      buff->modifiers.push_back(
          make_modifier161("max_health", 1000, 0));
      action = "added placeholder modifier max_health "
               "flat 1000 milli to " +
               buff->id + " (disclosed placeholder)" + note;
      break;
    }
    case DiagnosticKind161::UnknownAttribute: {
      Buff161* buff = buff_at();
      if (buff == nullptr ||
          first.modifier_index >= buff->modifiers.size())
        break;
      Modifier161& modifier =
          buff->modifiers[first.modifier_index];
      const std::string placeholder =
          placeholder_attribute(*buff);
      if (placeholder.empty()) {
        action = "removed unknown modifier " +
                 modifier.attribute + " from " + buff->id +
                 " (every known attribute already "
                 "modified, disclosed removal)";
        buff->modifiers.erase(
            buff->modifiers.begin() +
            static_cast<std::ptrdiff_t>(first.modifier_index));
      } else {
        action = "reassigned unknown attribute " +
                 modifier.attribute + " to placeholder " +
                 placeholder + " in " + buff->id +
                 " (authored values kept, disclosed "
                 "placeholder)";
        modifier.attribute = placeholder;
      }
      break;
    }
    case DiagnosticKind161::DuplicateModifier: {
      Buff161* buff = buff_at();
      if (buff == nullptr ||
          first.modifier_index >= buff->modifiers.size())
        break;
      const Modifier161 modifier =
          buff->modifiers[first.modifier_index];
      buff->modifiers.erase(
          buff->modifiers.begin() +
          static_cast<std::ptrdiff_t>(first.modifier_index));
      action = "removed duplicate modifier " +
               modifier.attribute + " from " + buff->id +
               " (first modifier kept, disclosed removal)";
      break;
    }
    case DiagnosticKind161::EmptyModifier: {
      Buff161* buff = buff_at();
      if (buff == nullptr ||
          first.modifier_index >= buff->modifiers.size())
        break;
      Modifier161& modifier =
          buff->modifiers[first.modifier_index];
      modifier.flat_milli = 1000;
      action = "authored placeholder flat 1000 milli for " +
               modifier.attribute + " in " + buff->id +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind161::InvalidModifierValue: {
      Buff161* buff = buff_at();
      if (buff == nullptr ||
          first.modifier_index >= buff->modifiers.size())
        break;
      Modifier161& modifier =
          buff->modifiers[first.modifier_index];
      action = "authored placeholder percent -9900bp for " +
               modifier.attribute + " in " + buff->id +
               " (was " + std::to_string(modifier.percent_bp) +
               "bp, disclosed placeholder)";
      modifier.percent_bp = -9900;
      break;
    }
    case DiagnosticKind161::InvalidTick: {
      Buff161* buff = buff_at();
      if (buff == nullptr) break;
      if (buff->duration_kind == DurationKind161::Instant ||
          buff->tick_interval_ms < 0 ||
          (buff->tick_interval_ms == 0 &&
           buff->tick_amount_milli != 0)) {
        action = "cleared tick interval " +
                 std::to_string(buff->tick_interval_ms) +
                 "ms amount " +
                 std::to_string(buff->tick_amount_milli) +
                 " milli on " + buff->id +
                 " (no tick authored, disclosed)";
        buff->tick_interval_ms = 0;
        buff->tick_amount_milli = 0;
      } else if (buff->tick_amount_milli == 0) {
        buff->tick_amount_milli = 1000;
        action = "authored placeholder tick amount 1000 "
                 "milli for " +
                 buff->id + " (disclosed placeholder)";
      } else {
        // Interval longer than the timed duration:
        // author a placeholder interval that ticks
        // once per second or at expiry, whichever is
        // sooner, disclosed.
        const std::int64_t interval =
            std::min<std::int64_t>(1000, buff->duration_ms);
        action = "authored placeholder tick interval " +
                 std::to_string(interval) + "ms for " +
                 buff->id + " (was " +
                 std::to_string(buff->tick_interval_ms) +
                 "ms, disclosed placeholder)";
        buff->tick_interval_ms = interval;
      }
      break;
    }
  }
  if (action.empty())
    return detail::err161("HealRefused", first.detail);
  const std::string error = validate_state161(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count161(candidate) >= diagnostics.size())
    return detail::err161(
        "HealNotReducing",
        first.detail + ":before=" +
            std::to_string(diagnostics.size()) + ":after=" +
            std::to_string(diagnostic_count161(candidate)));
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(
                  diagnostic_kind_name161(first.kind)) +
              ": " + action;
  return "";
}

// ---- Honest-gap claims -----------------------------
inline std::string claim_runtime_buff161() {
  return detail::err161(
      "RuntimeBuffNotDone",
      "authored_data_only:no_effect_applied:no_tick_"
      "advanced:no_stack_or_dispel:no_world_touched");
}
inline std::string claim_persistence161() {
  return detail::err161(
      "PersistenceNotDone",
      "serialize161=canonical_in_memory_text:not_a_saved_"
      "format");
}
inline std::string claim_real_window161() {
  return detail::err161(
      "RealWindowNotVerified",
      "headless_imgui_only:real_click=NOT_VERIFIED:gpu="
      "NOT_VERIFIED");
}

inline std::string describe161(const State161& state) {
  const Summary161 summary = summary161(state);
  std::string out = "buff161";
  out += " buffs=" + std::to_string(summary.buff_count);
  out += " distinct_buffs=" +
         std::to_string(summary.distinct_buff_count);
  out += " modifiers=" + std::to_string(summary.modifier_count);
  out += " total_full_stack_flat_milli=" +
         std::to_string(summary.total_full_stack_flat_milli);
  out += " total_full_stack_percent_bp=" +
         std::to_string(summary.total_full_stack_percent_bp);
  out += " total_tick_amount_milli=" +
         std::to_string(summary.total_tick_amount_milli);
  out += " withheld_buffs=" +
         std::to_string(summary.withheld_buff_count);
  out += " tick_withheld=" +
         std::to_string(summary.tick_withheld_count);
  out += " diagnostics=" +
         std::to_string(summary.diagnostic_count);
  out += " summary=" + summary.status;
  out += " capacity=" + std::to_string(state.capacity);
  out += " authored_only=";
  out += state.authored_only ? "true" : "false";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " runtime_buff=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
struct Probe161 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t buff_count = 0;
  std::size_t modifier_count = 0;
  std::int64_t total_full_stack_flat_milli = 0;
  std::int64_t total_full_stack_percent_bp = 0;
  std::int64_t total_tick_amount_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  Summary161 summary;
  std::vector<BuffRow161> buff_rows;
  std::vector<ModifierRow161> modifier_rows;
  std::vector<Diagnostic161> diagnostics;
};

struct SectionResult161 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t buff_rows_shown = 0;
  std::size_t modifier_rows_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t duration_bars_shown = 0;
};

namespace detail {
inline void apply_edit161(State161* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline void status_text161(const std::string& status) {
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
inline std::string unique_buff_id161(const State161& state,
                                     const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_buff(buf) == nullptr) return buf;
  }
}
}  // namespace detail

inline SectionResult161 render_section161(
    State161* state, Probe161* probe = nullptr) {
  SectionResult161 result;
  Probe161 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe161();
  if (state == nullptr) {
    result.error =
        detail::err161("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Status effects / buffs (161)";

  ImGui::Separator();
  ImGui::TextUnformatted("Status effects / buffs (161)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Quest / Dialogue below loot; "
      "authored_only, runtime buff NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##161"))
    detail::apply_edit161(
        state, load_demo161(state),
        "loaded authored demo (9 buff rows, 8 distinct, "
        "6 named diagnostics; authored data only, "
        "nothing is applied)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##161"))
    detail::apply_edit161(state, clear161(state),
                          "cleared to no buff definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##161")) {
    std::string healed;
    const std::string error = heal_first161(state, &healed);
    detail::apply_edit161(
        state, error,
        "healed " + healed +
            " (placeholders are disclosed)");
  }
  if (ImGui::SmallButton("Add Buff##161")) {
    const std::string id =
        detail::unique_buff_id161(*state, "buff");
    Buff161 buff = make_buff161(
        id, id, Category161::Buff, DurationKind161::Timed,
        10000, StackPolicy161::Refresh, 1,
        Dispel161::Dispellable, DispelClass161::Magic, 0, 0,
        "Authored status effect.");
    buff.modifiers.push_back(
        make_modifier161("attack_power", 1000, 0));
    detail::apply_edit161(
        state, add_buff161(state, buff),
        "added buff definition " + id +
            " (timed 10000ms, refresh, dispellable magic)");
  }

  const std::vector<BuffRow161> buff_rows =
      buff_rows161(*state);
  const std::vector<ModifierRow161> modifier_rows =
      modifier_rows161(*state);
  const std::vector<Diagnostic161> diagnostics =
      diagnostics161(*state);
  const Summary161 summary = summary161(*state);
  probe->buff_rows = buff_rows;
  probe->modifier_rows = modifier_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->buff_count = summary.buff_count;
  probe->modifier_count = summary.modifier_count;
  probe->total_full_stack_flat_milli =
      summary.total_full_stack_flat_milli;
  probe->total_full_stack_percent_bp =
      summary.total_full_stack_percent_bp;
  probe->total_tick_amount_milli =
      summary.total_tick_amount_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu buff definitions (%zu distinct, %zu modifiers, "
      "known full-stack flat %lld milli, known full-stack "
      "percentage %lld bp, known total tick amount %lld "
      "milli, %zu withheld, %zu tick withheld), capacity "
      "%zu, %zu diagnostics (%zu definition, %zu modifier, "
      "%zu dispel, %zu capacity), summary %s",
      summary.buff_count, summary.distinct_buff_count,
      summary.modifier_count,
      static_cast<long long>(
          summary.total_full_stack_flat_milli),
      static_cast<long long>(
          summary.total_full_stack_percent_bp),
      static_cast<long long>(summary.total_tick_amount_milli),
      summary.withheld_buff_count, summary.tick_withheld_count,
      state->capacity, summary.diagnostic_count,
      summary.definition_count, summary.modifier_diag_count,
      summary.dispel_count, summary.capacity_count,
      summary.status.c_str());
  ImGui::PopStyleColor();

  // Duration bars: one per buff row, timed length
  // scaled to the longest timed duration, permanent
  // full width, instant a marker. Withheld rows are
  // grey and named, never shown as a duration.
  if (!state->buffs.empty()) {
    std::int64_t longest_timed = 1;
    for (const Buff161& buff : state->buffs)
      if (buff.duration_kind == DurationKind161::Timed &&
          buff.duration_ms > longest_timed)
        longest_timed = buff.duration_ms;
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->buffs.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##buff161_durations", ImVec2(0.0f, canvas_h),
            true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float bar_x = origin.x + label_w;
      const float bar_w = std::max(
          80.0f, ImGui::GetContentRegionAvail().x - label_w -
                     500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "buff (category, duration, stack, "
                    "dispel)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "duration (timed scaled, permanent "
                    "full, instant marker)");
      const ImU32 category_colors[3] = {
          IM_COL32(90, 200, 110, 255),
          IM_COL32(230, 90, 80, 255),
          IM_COL32(80, 140, 240, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->buffs.size(); ++i) {
        const Buff161& buff = state->buffs[i];
        const bool duplicate = !seen.insert(buff.id).second;
        const BuffEvaluation161 evaluation =
            evaluate_buff161(*state, buff.id);
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, %s, %s x%lld, %s/%s)",
            buff.id.c_str(), category_name161(buff.category),
            buff.duration_kind == DurationKind161::Timed
                ? (std::to_string(buff.duration_ms) + "ms")
                      .c_str()
                : duration_kind_name161(buff.duration_kind),
            stack_policy_name161(buff.stack_policy),
            static_cast<long long>(buff.max_stacks),
            dispel_name161(buff.dispel),
            dispel_class_name161(buff.dispel_class));
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w,
                             y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld) {
          float fraction = 0.0f;
          if (buff.duration_kind ==
              DurationKind161::Permanent) {
            fraction = 1.0f;
          } else if (buff.duration_kind ==
                     DurationKind161::Timed) {
            fraction = static_cast<float>(buff.duration_ms) /
                       static_cast<float>(longest_timed);
          }
          const float width =
              buff.duration_kind == DurationKind161::Instant
                  ? 6.0f
                  : bar_w * fraction;
          const int color_index =
              buff.category == Category161::Buff
                  ? 0
                  : (buff.category == Category161::Debuff
                         ? 1
                         : 2);
          draw->AddRectFilled(
              bar_min, ImVec2(bar_x + width, bar_max.y),
              category_colors[color_index]);
          // Tick marks along a timed bar.
          if (buff.tick_interval_ms > 0 &&
              buff.duration_kind == DurationKind161::Timed &&
              buff.duration_ms > 0) {
            const std::int64_t ticks = total_ticks161(buff);
            for (std::int64_t t = 1; t <= ticks; ++t) {
              const float tick_x =
                  bar_x + width *
                              static_cast<float>(
                                  t * buff.tick_interval_ms) /
                              static_cast<float>(
                                  buff.duration_ms);
              draw->AddLine(ImVec2(tick_x, bar_min.y),
                            ImVec2(tick_x, bar_max.y),
                            IM_COL32(20, 22, 28, 255), 1.0f);
            }
          }
        }
        draw->AddRect(bar_min, bar_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        std::string note_text;
        if (duplicate) {
          note_text = "withheld: DuplicateBuffId";
        } else if (evaluation.withheld) {
          const std::size_t reason_at =
              evaluation.status.rfind(":reason=");
          note_text =
              "withheld: " +
              (reason_at == std::string::npos
                   ? evaluation.status
                   : evaluation.status.substr(reason_at + 8));
        } else if (evaluation.tick_withheld) {
          const std::size_t reason_at =
              evaluation.tick_status.rfind(":reason=");
          note_text =
              "full-stack flat " +
              std::to_string(
                  evaluation.full_stack_flat_milli) +
              " milli, " +
              detail::format_bp161(
                  evaluation.full_stack_percent_bp) +
              ", tick withheld: " +
              (reason_at == std::string::npos
                   ? evaluation.tick_status
                   : evaluation.tick_status.substr(
                         reason_at + 8));
        } else {
          note_text =
              "full-stack flat " +
              std::to_string(
                  evaluation.full_stack_flat_milli) +
              " milli, " +
              detail::format_bp161(
                  evaluation.full_stack_percent_bp) +
              ", " + std::to_string(evaluation.total_ticks) +
              " ticks, total " +
              std::to_string(
                  evaluation.total_tick_amount_milli) +
              " milli";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s",
                      note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.duration_bars_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Duration bars: authored rows only; withheld "
        "buffs are grey and named, nothing is applied. "
        "Full-stack totals add flat and percentage per "
        "stack.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic161& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!buff_rows.empty() &&
      ImGui::BeginTable("##buff161_buffs", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Buff", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Category", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Duration", ImGuiTableColumnFlags_WidthFixed, 110.0f);
    ImGui::TableSetupColumn(
        "Stack", ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn(
        "Dispel", ImGuiTableColumnFlags_WidthFixed, 190.0f);
    ImGui::TableSetupColumn(
        "Full-stack", ImGuiTableColumnFlags_WidthFixed,
        210.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const BuffRow161& row : buff_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.buff_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.category.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::TextUnformatted(row.duration.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%s x%lld", row.stack_policy.c_str(),
                  static_cast<long long>(row.max_stacks));
      ImGui::TableSetColumnIndex(4);
      ImGui::TextUnformatted(row.dispel.c_str());
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%lld milli, %s",
                  static_cast<long long>(
                      row.full_stack_flat_milli),
                  detail::format_bp161(
                      row.full_stack_percent_bp)
                      .c_str());
      ImGui::TableSetColumnIndex(6);
      detail::status_text161(row.status);
      ++result.buff_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!modifier_rows.empty() &&
      ImGui::BeginTable("##buff161_modifiers", 6,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Buff", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Attribute", ImGuiTableColumnFlags_WidthFixed,
        190.0f);
    ImGui::TableSetupColumn(
        "Flat (milli)", ImGuiTableColumnFlags_WidthFixed,
        120.0f);
    ImGui::TableSetupColumn(
        "Percent", ImGuiTableColumnFlags_WidthFixed, 110.0f);
    ImGui::TableSetupColumn(
        "Full-stack", ImGuiTableColumnFlags_WidthFixed,
        230.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const ModifierRow161& row : modifier_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.buff_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.attribute.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld",
                  static_cast<long long>(row.flat_milli));
      ImGui::TableSetColumnIndex(3);
      ImGui::TextUnformatted(
          detail::format_bp161(row.percent_bp).c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld milli, %s",
                  static_cast<long long>(
                      row.full_stack_flat_milli),
                  detail::format_bp161(
                      row.full_stack_percent_bp)
                      .c_str());
      ImGui::TableSetColumnIndex(5);
      detail::status_text161(row.status);
      ++result.modifier_rows_shown;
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
  probe->footer = describe161(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::buff161
