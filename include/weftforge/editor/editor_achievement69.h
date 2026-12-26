#pragma once

// Shuttleforge editor step 19 (sixty-ninth cut,
// 2026-12-26): achievement / profile panel, data
// layer. Achievement definitions (id, condition
// kind, target count, hidden flag, points, reward
// reference, prerequisite reference) are validated
// with duplicate ids, self / unknown / cyclic
// prerequisites and points without a reward
// reference refused by name. Profile slots carry
// per-achievement progress (current count, unlock
// state, unlock timestamp) with a strict state
// machine -- locked -> in_progress -> unlocked,
// unlocked is terminal, progress past the target
// and progress behind an un-unlocked prerequisite
// are refused by name, and the authored progress
// percent must match the computed unlocked share.
// Each slot carries an FNV-1a checksum over its
// canonical fields; a tampered slot (edited count,
// state or percent without re-sealing) is refused
// by name. The checksum detects corruption and
// casual tampering in authored data; it is not
// authentication and no anti-cheat is claimed.
// Edits are transactional: a refused edit leaves
// the panel untouched, and successful progress
// edits re-seal the slot checksum. Serialisation
// is deterministic (fixed field order, exact float
// round-trip) and deserialise is strict and
// transactional, checksum included.
//
// Caliber, in plain fields: persisted=false
// everywhere. Nothing here writes a profile to
// disk, talks to a platform achievement service or
// grants a reward; persist is refused by name.
// Header-only; real-window panel rendering, real
// profile persistence and platform achievements
// NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::achievement69 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealPersistenceVerified = false;
inline constexpr bool kRealPlatformVerified = false;
inline constexpr std::size_t kMaxAchievements = 512;
inline constexpr std::size_t kMaxSlots = 16;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::uint64_t kMaxTargetCount = 1000000000ull;
inline constexpr int kMaxPoints = 1000;

enum class ConditionKind {
  Counter,     // do X target_count times
  Threshold,   // reach a value of target_count
  Completion   // finish target_count stages
};
enum class UnlockState { Locked, InProgress, Unlocked };

inline const char* condition_kind_name(ConditionKind kind) {
  switch (kind) {
    case ConditionKind::Counter: return "counter";
    case ConditionKind::Threshold: return "threshold";
    case ConditionKind::Completion: return "completion";
  }
  return "unknown";
}
inline const char* unlock_state_name(UnlockState state) {
  switch (state) {
    case UnlockState::Locked: return "locked";
    case UnlockState::InProgress: return "in_progress";
    case UnlockState::Unlocked: return "unlocked";
  }
  return "unknown";
}

// Legal state-machine edges. Unlocked is terminal;
// going backwards is never a legal authored edit.
inline bool transition_legal(UnlockState from, UnlockState to) {
  if (from == to) return true;
  if (from == UnlockState::Locked)
    return to == UnlockState::InProgress ||
           to == UnlockState::Unlocked;
  if (from == UnlockState::InProgress)
    return to == UnlockState::Unlocked;
  return false;
}

struct AchievementDef {
  std::string id;
  ConditionKind condition = ConditionKind::Counter;
  std::uint64_t target_count = 1;
  bool hidden = false;
  int points = 0;
  // Empty means no reward; points above zero require
  // a reward reference to grant them through.
  std::string reward_ref;
  // Empty means no prerequisite; otherwise the id of
  // another definition in the same panel.
  std::string prerequisite_id;
  bool operator==(const AchievementDef& o) const {
    return id == o.id && condition == o.condition &&
           target_count == o.target_count &&
           hidden == o.hidden && points == o.points &&
           reward_ref == o.reward_ref &&
           prerequisite_id == o.prerequisite_id;
  }
};

struct AchievementProgress {
  std::string achievement_id;
  std::uint64_t current_count = 0;
  UnlockState state = UnlockState::Locked;
  // Unix seconds; 0 unless state is unlocked.
  std::int64_t unlocked_at_unix = 0;
  bool operator==(const AchievementProgress& o) const {
    return achievement_id == o.achievement_id &&
           current_count == o.current_count &&
           state == o.state &&
           unlocked_at_unix == o.unlocked_at_unix;
  }
};

struct ProfileSlot {
  std::string id;
  std::string display_name;
  std::vector<AchievementProgress> progress;
  // Authored percent of achievements unlocked;
  // -1 means unset. When set it must match the
  // computed share (see progress_percent).
  float authored_progress_percent = -1.0f;
  // FNV-1a over the canonical slot fields below;
  // 0 means unsealed and never validates.
  std::uint32_t checksum = 0;
  const AchievementProgress* find_progress(
      const std::string& achievement_id) const {
    for (const AchievementProgress& entry : progress)
      if (entry.achievement_id == achievement_id) return &entry;
    return nullptr;
  }
  bool operator==(const ProfileSlot& o) const {
    return id == o.id && display_name == o.display_name &&
           progress == o.progress &&
           authored_progress_percent ==
               o.authored_progress_percent &&
           checksum == o.checksum;
  }
};

struct AchievementPanel {
  std::vector<AchievementDef> definitions;
  std::vector<ProfileSlot> slots;
  // Plain caliber: authoring data only, never
  // written to disk by this layer.
  bool persisted = false;
  const AchievementDef* find_definition(
      const std::string& id) const {
    for (const AchievementDef& entry : definitions)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  const ProfileSlot* find_slot(const std::string& id) const {
    for (const ProfileSlot& entry : slots)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  bool operator==(const AchievementPanel& o) const {
    return definitions == o.definitions && slots == o.slots &&
           persisted == o.persisted;
  }
};

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline std::string fmt(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%g",
                static_cast<double>(value));
  return buf;
}
inline void fnv_mix(std::uint32_t* hash,
                    const std::string& text) {
  for (unsigned char c : text) {
    *hash ^= c;
    *hash *= 16777619u;
  }
  *hash ^= 0xFFu;
  *hash *= 16777619u;
}
}  // namespace detail

// Canonical checksum over every slot field except
// the checksum itself. Deterministic across runs.
inline std::uint32_t slot_checksum(const ProfileSlot& slot) {
  std::uint32_t hash = 2166136261u;
  detail::fnv_mix(&hash, "achievement69-slot");
  detail::fnv_mix(&hash, slot.id);
  detail::fnv_mix(&hash, slot.display_name);
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%.9g",
                static_cast<double>(
                    slot.authored_progress_percent == 0.0f
                        ? 0.0f
                        : slot.authored_progress_percent));
  detail::fnv_mix(&hash, buf);
  for (const AchievementProgress& entry : slot.progress) {
    detail::fnv_mix(&hash, entry.achievement_id);
    detail::fnv_mix(&hash, std::to_string(entry.current_count));
    detail::fnv_mix(&hash, unlock_state_name(entry.state));
    detail::fnv_mix(&hash,
                    std::to_string(entry.unlocked_at_unix));
  }
  return hash == 0 ? 1 : hash;
}

// Re-seal after a legitimate authored edit.
inline void seal_slot(ProfileSlot* slot) {
  slot->checksum = slot_checksum(*slot);
}

// Share of defined achievements unlocked in a slot,
// 0..100. 100 when nothing is defined.
inline float progress_percent(const AchievementPanel& panel,
                              const ProfileSlot& slot) {
  if (panel.definitions.empty()) return 100.0f;
  std::size_t unlocked = 0;
  for (const AchievementProgress& entry : slot.progress)
    if (entry.state == UnlockState::Unlocked) ++unlocked;
  return 100.0f * static_cast<float>(unlocked) /
         static_cast<float>(panel.definitions.size());
}

inline std::string validate_definition(
    const AchievementDef& def) {
  if (!detail::valid_id(def.id))
    return "AchievementIdInvalid:id=" + def.id;
  if (def.target_count == 0 ||
      def.target_count > kMaxTargetCount)
    return "AchievementTargetCountInvalid:id=" + def.id +
           ":target_count=" +
           std::to_string(def.target_count) + ":range=1.." +
           std::to_string(kMaxTargetCount);
  if (def.points < 0 || def.points > kMaxPoints)
    return "AchievementPointsInvalid:id=" + def.id +
           ":points=" + std::to_string(def.points) +
           ":range=0.." + std::to_string(kMaxPoints);
  if (!def.reward_ref.empty() &&
      !detail::valid_id(def.reward_ref))
    return "AchievementRewardRefInvalid:id=" + def.id +
           ":reward_ref=" + def.reward_ref;
  if (def.points > 0 && def.reward_ref.empty())
    return "AchievementPointsWithoutReward:id=" + def.id +
           ":points=" + std::to_string(def.points) +
           ":reward_ref=~";
  if (!def.prerequisite_id.empty() &&
      !detail::valid_id(def.prerequisite_id))
    return "AchievementPrerequisiteIdInvalid:id=" + def.id +
           ":prerequisite_id=" + def.prerequisite_id;
  if (def.prerequisite_id == def.id)
    return "AchievementPrerequisiteSelf:id=" + def.id;
  return "";
}

inline std::string validate_slot(const AchievementPanel& panel,
                                 const ProfileSlot& slot) {
  if (!detail::valid_id(slot.id))
    return "AchievementSlotIdInvalid:id=" + slot.id;
  if (slot.display_name.empty() ||
      slot.display_name.size() > kMaxIdLength)
    return "AchievementSlotNameInvalid:id=" + slot.id +
           ":display_name=" + slot.display_name;
  for (unsigned char c : slot.display_name)
    if (c < 0x20 || c == 0x7F)
      return "AchievementSlotNameInvalid:id=" + slot.id +
             ":display_name=" + slot.display_name;
  if (slot.progress.size() > panel.definitions.size())
    return "AchievementProgressCountInvalid:slot=" + slot.id +
           ":count=" + std::to_string(slot.progress.size()) +
           ":definitions=" +
           std::to_string(panel.definitions.size());
  for (std::size_t i = 0; i < slot.progress.size(); ++i) {
    const AchievementProgress& entry = slot.progress[i];
    const AchievementDef* def =
        panel.find_definition(entry.achievement_id);
    if (def == nullptr)
      return "AchievementProgressUnknown:slot=" + slot.id +
             ":achievement_id=" + entry.achievement_id;
    for (std::size_t j = i + 1; j < slot.progress.size(); ++j)
      if (slot.progress[j].achievement_id ==
          entry.achievement_id)
        return "AchievementProgressDuplicate:slot=" + slot.id +
               ":achievement_id=" + entry.achievement_id;
    if (entry.current_count > def->target_count)
      return "AchievementProgressOverTarget:slot=" + slot.id +
             ":achievement_id=" + entry.achievement_id +
             ":current_count=" +
             std::to_string(entry.current_count) +
             ":target_count=" +
             std::to_string(def->target_count);
    const bool reached =
        entry.current_count >= def->target_count;
    if (entry.state == UnlockState::Unlocked && !reached)
      return "AchievementUnlockedBelowTarget:slot=" + slot.id +
             ":achievement_id=" + entry.achievement_id +
             ":current_count=" +
             std::to_string(entry.current_count) +
             ":target_count=" +
             std::to_string(def->target_count);
    if (entry.state != UnlockState::Unlocked && reached)
      return "AchievementReachedButNotUnlocked:slot=" +
             slot.id +
             ":achievement_id=" + entry.achievement_id +
             ":state=" + unlock_state_name(entry.state);
    if (entry.state == UnlockState::Locked &&
        entry.current_count > 0)
      return "AchievementLockedWithProgress:slot=" + slot.id +
             ":achievement_id=" + entry.achievement_id +
             ":current_count=" +
             std::to_string(entry.current_count);
    if (entry.state == UnlockState::InProgress &&
        entry.current_count == 0)
      return "AchievementInProgressZeroCount:slot=" + slot.id +
             ":achievement_id=" + entry.achievement_id;
    if (entry.state == UnlockState::Unlocked &&
        entry.unlocked_at_unix <= 0)
      return "AchievementUnlockedWithoutTimestamp:slot=" +
             slot.id +
             ":achievement_id=" + entry.achievement_id;
    if (entry.state != UnlockState::Unlocked &&
        entry.unlocked_at_unix != 0)
      return "AchievementTimestampBeforeUnlock:slot=" + slot.id +
             ":achievement_id=" + entry.achievement_id +
             ":state=" + unlock_state_name(entry.state) +
             ":unlocked_at_unix=" +
             std::to_string(entry.unlocked_at_unix);
    if (!def->prerequisite_id.empty() &&
        entry.current_count > 0) {
      const AchievementProgress* pre =
          slot.find_progress(def->prerequisite_id);
      if (pre == nullptr ||
          pre->state != UnlockState::Unlocked)
        return "AchievementProgressBehindPrerequisite:slot=" +
               slot.id +
               ":achievement_id=" + entry.achievement_id +
               ":prerequisite_id=" + def->prerequisite_id;
    }
  }
  if (slot.authored_progress_percent != -1.0f) {
    if (!std::isfinite(slot.authored_progress_percent) ||
        slot.authored_progress_percent < 0.0f ||
        slot.authored_progress_percent > 100.0f)
      return "AchievementProgressPercentInvalid:slot=" +
             slot.id + ":authored_progress_percent=" +
             detail::fmt(slot.authored_progress_percent) +
             ":range=-1_or_0..100";
    const float computed = progress_percent(panel, slot);
    if (std::fabs(slot.authored_progress_percent - computed) >
        0.01f)
      return "AchievementProgressPercentMismatch:slot=" +
             slot.id + ":authored_progress_percent=" +
             detail::fmt(slot.authored_progress_percent) +
             ":computed=" + detail::fmt(computed);
  }
  const std::uint32_t expected = slot_checksum(slot);
  if (slot.checksum != expected)
    return "AchievementChecksumMismatch:slot=" + slot.id +
           ":checksum=" + std::to_string(slot.checksum) +
           ":expected=" + std::to_string(expected) +
           ":tampered_or_unsealed=true";
  return "";
}

inline std::string validate_panel(
    const AchievementPanel& panel) {
  if (panel.persisted)
    return "AchievementPersistedInDataLayer:persisted=true"
           ":expected=false";
  if (panel.definitions.size() > kMaxAchievements)
    return "AchievementCountInvalid:count=" +
           std::to_string(panel.definitions.size()) + ":max=" +
           std::to_string(kMaxAchievements);
  if (panel.slots.size() > kMaxSlots)
    return "AchievementSlotCountInvalid:count=" +
           std::to_string(panel.slots.size()) + ":max=" +
           std::to_string(kMaxSlots);
  for (std::size_t i = 0; i < panel.definitions.size(); ++i) {
    const AchievementDef& def = panel.definitions[i];
    const std::string err = validate_definition(def);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.definitions.size();
         ++j)
      if (panel.definitions[j].id == def.id)
        return "AchievementIdDuplicate:id=" + def.id;
    if (!def.prerequisite_id.empty() &&
        panel.find_definition(def.prerequisite_id) == nullptr)
      return "AchievementPrerequisiteUnknown:id=" + def.id +
             ":prerequisite_id=" + def.prerequisite_id;
    // Prerequisite chains must terminate: walk the
    // chain and refuse a cycle by name.
    const AchievementDef* cursor = &def;
    for (std::size_t steps = 0;
         !cursor->prerequisite_id.empty(); ++steps) {
      if (steps > panel.definitions.size())
        return "AchievementPrerequisiteCycle:id=" + def.id +
               ":prerequisite_id=" + def.prerequisite_id;
      cursor = panel.find_definition(cursor->prerequisite_id);
      if (cursor == nullptr) break;
      if (cursor->id == def.id)
        return "AchievementPrerequisiteCycle:id=" + def.id +
               ":prerequisite_id=" + def.prerequisite_id;
    }
  }
  for (std::size_t i = 0; i < panel.slots.size(); ++i) {
    const std::string err = validate_slot(panel, panel.slots[i]);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.slots.size(); ++j)
      if (panel.slots[j].id == panel.slots[i].id)
        return "AchievementSlotIdDuplicate:id=" +
               panel.slots[i].id;
  }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string add_definition(AchievementPanel* panel,
                                  const AchievementDef& def) {
  AchievementPanel next = *panel;
  next.definitions.push_back(def);
  // Percent shares move with the definition count;
  // authored percents are refreshed and re-sealed.
  for (ProfileSlot& slot : next.slots) {
    if (slot.authored_progress_percent != -1.0f)
      slot.authored_progress_percent =
          progress_percent(next, slot);
    seal_slot(&slot);
  }
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_definition(AchievementPanel* panel,
                                     const std::string& id) {
  if (panel->find_definition(id) == nullptr)
    return "AchievementUnknown:id=" + id;
  for (const AchievementDef& def : panel->definitions)
    if (def.prerequisite_id == id)
      return "AchievementRemovePrerequisite:id=" + id +
             ":dependent_id=" + def.id;
  for (const ProfileSlot& slot : panel->slots)
    if (slot.find_progress(id) != nullptr)
      return "AchievementRemoveWithProgress:id=" + id +
             ":slot=" + slot.id;
  AchievementPanel next = *panel;
  std::vector<AchievementDef> kept;
  for (const AchievementDef& entry : next.definitions)
    if (entry.id != id) kept.push_back(entry);
  next.definitions = kept;
  // Percent shares move with the definition count;
  // authored percents are refreshed and re-sealed.
  for (ProfileSlot& slot : next.slots) {
    if (slot.authored_progress_percent != -1.0f)
      slot.authored_progress_percent =
          progress_percent(next, slot);
    seal_slot(&slot);
  }
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_slot(AchievementPanel* panel,
                            const ProfileSlot& slot) {
  AchievementPanel next = *panel;
  ProfileSlot sealed = slot;
  seal_slot(&sealed);
  next.slots.push_back(sealed);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_slot(AchievementPanel* panel,
                               const std::string& id) {
  if (panel->find_slot(id) == nullptr)
    return "AchievementSlotUnknown:id=" + id;
  AchievementPanel next = *panel;
  std::vector<ProfileSlot> kept;
  for (const ProfileSlot& entry : next.slots)
    if (entry.id != id) kept.push_back(entry);
  next.slots = kept;
  *panel = next;
  return "";
}

// Advance one achievement in one slot by delta.
// Locked -> in_progress -> unlocked only; reaching
// the target requires the unlock timestamp, an
// already-unlocked achievement refuses further
// progress, and the slot is re-sealed on success.
inline std::string advance_progress(
    AchievementPanel* panel, const std::string& slot_id,
    const std::string& achievement_id, std::uint64_t delta,
    std::int64_t now_unix) {
  const AchievementDef* def =
      panel->find_definition(achievement_id);
  if (def == nullptr)
    return "AchievementUnknown:id=" + achievement_id;
  if (panel->find_slot(slot_id) == nullptr)
    return "AchievementSlotUnknown:id=" + slot_id;
  if (delta == 0)
    return "AchievementAdvanceZeroDelta:slot=" + slot_id +
           ":achievement_id=" + achievement_id;
  AchievementPanel next = *panel;
  ProfileSlot* slot = nullptr;
  for (ProfileSlot& entry : next.slots)
    if (entry.id == slot_id) slot = &entry;
  AchievementProgress* progress = nullptr;
  for (AchievementProgress& entry : slot->progress)
    if (entry.achievement_id == achievement_id)
      progress = &entry;
  if (progress == nullptr) {
    AchievementProgress fresh;
    fresh.achievement_id = achievement_id;
    slot->progress.push_back(fresh);
    progress = &slot->progress.back();
  }
  if (progress->state == UnlockState::Unlocked)
    return "AchievementAdvanceAfterUnlock:slot=" + slot_id +
           ":achievement_id=" + achievement_id +
           ":state=unlocked:terminal=true";
  if (!def->prerequisite_id.empty()) {
    const AchievementProgress* pre =
        slot->find_progress(def->prerequisite_id);
    if (pre == nullptr || pre->state != UnlockState::Unlocked)
      return "AchievementProgressBehindPrerequisite:slot=" +
             slot_id + ":achievement_id=" + achievement_id +
             ":prerequisite_id=" + def->prerequisite_id;
  }
  const std::uint64_t new_count = progress->current_count + delta;
  if (new_count < progress->current_count ||
      new_count > def->target_count)
    return "AchievementProgressOverTarget:slot=" + slot_id +
           ":achievement_id=" + achievement_id +
           ":current_count=" +
           std::to_string(progress->current_count) +
           ":delta=" + std::to_string(delta) +
           ":target_count=" + std::to_string(def->target_count);
  const UnlockState from = progress->state;
  progress->current_count = new_count;
  if (new_count >= def->target_count) {
    if (now_unix <= 0)
      return "AchievementUnlockedWithoutTimestamp:slot=" +
             slot_id + ":achievement_id=" + achievement_id;
    progress->state = UnlockState::Unlocked;
    progress->unlocked_at_unix = now_unix;
  } else {
    progress->state = UnlockState::InProgress;
  }
  if (!transition_legal(from, progress->state))
    return "AchievementTransitionIllegal:slot=" + slot_id +
           ":achievement_id=" + achievement_id +
           ":from=" + unlock_state_name(from) +
           ":to=" + unlock_state_name(progress->state);
  if (slot->authored_progress_percent != -1.0f)
    slot->authored_progress_percent =
        progress_percent(next, *slot);
  seal_slot(slot);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

struct AchievementReport {
  std::string error;
  std::size_t definition_count = 0;
  std::size_t hidden_count = 0;
  std::size_t slot_count = 0;
  int total_points = 0;
  // Per-slot computed percent, in slot order.
  std::vector<float> slot_percents;
  // Report only: nothing is persisted.
  bool persisted = false;
  bool ok() const { return error.empty(); }
};

inline AchievementReport report_achievements(
    const AchievementPanel& panel) {
  AchievementReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.definition_count = panel.definitions.size();
  report.slot_count = panel.slots.size();
  for (const AchievementDef& def : panel.definitions) {
    if (def.hidden) ++report.hidden_count;
    report.total_points += def.points;
  }
  for (const ProfileSlot& slot : panel.slots)
    report.slot_percents.push_back(
        progress_percent(panel, slot));
  return report;
}

// Writing profiles to disk or a platform service is
// outside the data layer and is refused by name.
inline std::string persist(const AchievementPanel& panel) {
  return "AchievementPersistRefused:persisted=" +
         std::string(panel.persisted ? "true" : "false") +
         ":definitions=" +
         std::to_string(panel.definitions.size()) +
         ":slots=" + std::to_string(panel.slots.size()) +
         ":real_persistence=NOT_VERIFIED";
}

inline std::string describe_panel(
    const AchievementPanel& panel) {
  const AchievementReport report = report_achievements(panel);
  return "AchievementPanel definitions=" +
         std::to_string(panel.definitions.size()) +
         " hidden=" + std::to_string(report.hidden_count) +
         " slots=" + std::to_string(panel.slots.size()) +
         " total_points=" + std::to_string(report.total_points) +
         " persisted=false"
         " real_window=NOT_VERIFIED"
         " real_persistence=NOT_VERIFIED"
         " real_platform=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, fields in fixed order, strings
// percent-escaped (empty string is "~", a literal
// '~' escapes to %7E), floats with %.9g so a float
// round-trips exactly. Same panel always serializes
// to the same bytes; deserialize is strict about
// structure and transactional on the target panel,
// and the slot checksum is verified, never trusted.

namespace detail {
inline std::string escape(const std::string& value) {
  if (value.empty()) return "~";
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : value) {
    const bool plain = (c >= 'a' && c <= 'z') ||
                       (c >= 'A' && c <= 'Z') ||
                       (c >= '0' && c <= '9') || c == '_' ||
                       c == '-' || c == '.';
    if (plain) {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 0x0f];
    }
  }
  return out;
}
inline bool unescape(const std::string& value,
                     std::string* out) {
  if (value == "~") {
    *out = "";
    return true;
  }
  std::string result;
  for (std::size_t i = 0; i < value.size(); ++i) {
    if (value[i] != '%') {
      result += value[i];
      continue;
    }
    if (i + 2 >= value.size()) return false;
    const auto digit = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    const int hi = digit(value[i + 1]);
    const int lo = digit(value[i + 2]);
    if (hi < 0 || lo < 0) return false;
    result += static_cast<char>(hi * 16 + lo);
    i += 2;
  }
  *out = result;
  return true;
}
inline std::vector<std::string> split_lines(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t end = text.find('\n', start);
    if (end == std::string::npos) {
      lines.push_back(text.substr(start));
      break;
    }
    lines.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  while (start <= line.size()) {
    const std::size_t end = line.find(' ', start);
    if (end == std::string::npos) {
      fields.push_back(line.substr(start));
      break;
    }
    fields.push_back(line.substr(start, end - start));
    start = end + 1;
  }
  return fields;
}
inline bool field_value(const std::vector<std::string>& fields,
                        std::size_t index, const char* key,
                        std::string* value) {
  if (index >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[index].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[index].substr(prefix.size());
  return true;
}
inline bool parse_u64(const std::string& text,
                      std::uint64_t* value) {
  if (text.empty() || text.size() > 18) return false;
  std::uint64_t result = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    result = result * 10 + static_cast<std::uint64_t>(c - '0');
  }
  *value = result;
  return true;
}
inline bool parse_i64(const std::string& text,
                      std::int64_t* value) {
  if (text.empty()) return false;
  const bool negative = text[0] == '-';
  std::uint64_t magnitude = 0;
  if (!parse_u64(text.substr(negative ? 1 : 0), &magnitude) ||
      magnitude > 0x7fffffffffffffffull)
    return false;
  *value = negative ? -static_cast<std::int64_t>(magnitude)
                    : static_cast<std::int64_t>(magnitude);
  return true;
}
inline bool parse_f32(const std::string& text, float* value) {
  if (text.empty()) return false;
  errno = 0;
  char* end = nullptr;
  const float parsed = std::strtof(text.c_str(), &end);
  if (errno != 0 || end == text.c_str() || *end != '\0' ||
      !std::isfinite(parsed))
    return false;
  *value = parsed;
  return true;
}
inline std::string fmt_f32(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%.9g",
                static_cast<double>(value == 0.0f ? 0.0f
                                                   : value));
  return buf;
}
inline bool parse_bool(const std::string& text, bool* value) {
  if (text == "0") { *value = false; return true; }
  if (text == "1") { *value = true; return true; }
  return false;
}
inline const char* bool_text(bool value) {
  return value ? "1" : "0";
}
inline bool condition_from(const std::string& name,
                           ConditionKind* out) {
  if (name == "counter") *out = ConditionKind::Counter;
  else if (name == "threshold") *out = ConditionKind::Threshold;
  else if (name == "completion")
    *out = ConditionKind::Completion;
  else return false;
  return true;
}
inline bool state_from(const std::string& name,
                       UnlockState* out) {
  if (name == "locked") *out = UnlockState::Locked;
  else if (name == "in_progress")
    *out = UnlockState::InProgress;
  else if (name == "unlocked") *out = UnlockState::Unlocked;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool persisted = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(
    const AchievementPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  out += "achievement69-panel v1\n";
  out += "persisted=false\n";
  out += "definitions=" +
         std::to_string(panel.definitions.size()) + "\n";
  for (const AchievementDef& def : panel.definitions)
    out += "definition id=" + detail::escape(def.id) +
           " condition=" + condition_kind_name(def.condition) +
           " target_count=" + std::to_string(def.target_count) +
           " hidden=" + std::string(detail::bool_text(def.hidden)) +
           " points=" + std::to_string(def.points) +
           " reward_ref=" + detail::escape(def.reward_ref) +
           " prerequisite_id=" +
           detail::escape(def.prerequisite_id) + "\n";
  out += "slots=" + std::to_string(panel.slots.size()) + "\n";
  for (const ProfileSlot& slot : panel.slots) {
    out += "slot id=" + detail::escape(slot.id) +
           " display_name=" + detail::escape(slot.display_name) +
           " authored_progress_percent=" +
           detail::fmt_f32(slot.authored_progress_percent) +
           " checksum=" + std::to_string(slot.checksum) +
           " progress=" + std::to_string(slot.progress.size()) +
           "\n";
    for (const AchievementProgress& entry : slot.progress)
      out += "progress achievement_id=" +
             detail::escape(entry.achievement_id) +
             " current_count=" +
             std::to_string(entry.current_count) +
             " state=" + unlock_state_name(entry.state) +
             " unlocked_at_unix=" +
             std::to_string(entry.unlocked_at_unix) + "\n";
  }
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(
    const std::string& text, AchievementPanel* panel) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("AchievementDeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
  const auto next_fields =
      [&lines, &cursor](const char* tag,
                        std::size_t field_count,
                        std::vector<std::string>* fields) {
        if (cursor >= lines.size()) return false;
        *fields = detail::split_fields(lines[cursor]);
        if (fields->size() != field_count + 1 ||
            (*fields)[0] != tag)
          return false;
        ++cursor;
        return true;
      };
  const auto count_line =
      [&lines, &cursor](const char* key, std::size_t cap,
                        std::uint64_t* count) {
        const std::string prefix = std::string(key) + "=";
        if (cursor >= lines.size() ||
            lines[cursor].compare(0, prefix.size(), prefix) !=
                0 ||
            !detail::parse_u64(
                lines[cursor].substr(prefix.size()), count) ||
            *count > cap)
          return false;
        ++cursor;
        return true;
      };
  if (lines.size() < 2 ||
      lines[0] != "achievement69-panel v1")
    return "AchievementDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "persisted=false")
    return "AchievementDeserializeInvalid:line=2:reason="
           "persisted_not_false";
  cursor = 2;
  AchievementPanel next;
  std::vector<std::string> fields;
  std::string value;
  std::uint64_t count = 0;
  const auto str_field = [&fields, &value](std::size_t index,
                                           const char* key,
                                           std::string* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::unescape(value, out);
  };
  if (!count_line("definitions", kMaxAchievements, &count))
    return fail("definitions_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    AchievementDef def;
    std::uint64_t target = 0;
    std::int64_t points = 0;
    if (!next_fields("definition", 7, &fields) ||
        !str_field(1, "id", &def.id) ||
        !detail::field_value(fields, 2, "condition", &value) ||
        !detail::condition_from(value, &def.condition) ||
        !detail::field_value(fields, 3, "target_count",
                             &value) ||
        !detail::parse_u64(value, &target) ||
        !detail::field_value(fields, 4, "hidden", &value) ||
        !detail::parse_bool(value, &def.hidden) ||
        !detail::field_value(fields, 5, "points", &value) ||
        !detail::parse_i64(value, &points) ||
        points < -2147483648ll || points > 2147483647ll ||
        !str_field(6, "reward_ref", &def.reward_ref) ||
        !str_field(7, "prerequisite_id", &def.prerequisite_id))
      return fail("definition_line");
    def.target_count = target;
    def.points = static_cast<int>(points);
    next.definitions.push_back(def);
  }
  if (!count_line("slots", kMaxSlots, &count))
    return fail("slots_count");
  const std::uint64_t slot_count = count;
  for (std::uint64_t i = 0; i < slot_count; ++i) {
    ProfileSlot slot;
    std::uint64_t checksum = 0;
    std::uint64_t progress_count = 0;
    if (!next_fields("slot", 5, &fields) ||
        !str_field(1, "id", &slot.id) ||
        !str_field(2, "display_name", &slot.display_name) ||
        !detail::field_value(fields, 3,
                             "authored_progress_percent",
                             &value) ||
        !detail::parse_f32(
            value, &slot.authored_progress_percent) ||
        !detail::field_value(fields, 4, "checksum", &value) ||
        !detail::parse_u64(value, &checksum) ||
        checksum > 0xFFFFFFFFull ||
        !detail::field_value(fields, 5, "progress", &value) ||
        !detail::parse_u64(value, &progress_count) ||
        progress_count > kMaxAchievements)
      return fail("slot_line");
    slot.checksum = static_cast<std::uint32_t>(checksum);
    for (std::uint64_t j = 0; j < progress_count; ++j) {
      AchievementProgress entry;
      std::uint64_t current = 0;
      if (!next_fields("progress", 4, &fields) ||
          !str_field(1, "achievement_id",
                     &entry.achievement_id) ||
          !detail::field_value(fields, 2, "current_count",
                               &value) ||
          !detail::parse_u64(value, &current) ||
          !detail::field_value(fields, 3, "state", &value) ||
          !detail::state_from(value, &entry.state) ||
          !detail::field_value(fields, 4, "unlocked_at_unix",
                               &value) ||
          !detail::parse_i64(value, &entry.unlocked_at_unix))
        return fail("progress_line");
      entry.current_count = current;
      slot.progress.push_back(entry);
    }
    next.slots.push_back(slot);
  }
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::achievement69
