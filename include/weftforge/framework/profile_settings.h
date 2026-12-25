// Shuttleforge achievements / stats / player profile +
// settings system, CPU data layer (2026-12-25, clean-room).
//
// Wiring (existing layers, untouched):
//  - persistence rides world/save_versioning.h SaveValue
//    documents + WFSV integrity envelope (CRC32 corruption
//    detection, not authentication);
//  - achievement/setting names are localization keys for
//    framework/localization_accessibility.h StringTable,
//    never baked display text;
//  - keybind entries reference framework/input_actions.h
//    SourceKind + control names (the ActionMap stays the
//    runtime binding owner; this layer stores the choice);
//  - graphics presets map render/csm_drs.h
//    RenderQualityPreset low/medium/high onto setting
//    entries (QualityTier L1/L2/L3 axis);
//  - accessibility entries apply into
//    l10n::AccessibilitySettings (not reimplemented here).
//
// Scope honesty: data layer only. No platform achievement
// SDK (Steam/Epic/console mapping is a plain id table), no
// cloud profile, no settings UI rendering, no anti-cheat
// enforcement -- implausible stat jumps are flagged by
// name and NOT applied, never silently rewritten, and a
// determined local editor can still forge a save (CRC is
// not a signature). Unlock timestamps are caller-supplied
// (no wall clock read here) so behaviour is deterministic.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "weftforge/framework/input_actions.h"
#include "weftforge/framework/localization_accessibility.h"
#include "weftforge/render/csm_drs.h"
#include "weftforge/world/save_versioning.h"

namespace wf::profile {

enum class ProfileError {
  None,
  DuplicateStat,
  UnknownStat,
  DuplicateAchievement,
  UnknownAchievement,
  InvalidDefinition,
  NegativeDelta,
  NonFiniteValue,
  JumpTooLarge,        // flagged, value not applied
  MonotonicDecrease,   // lifetime restore below current
  DuplicateSetting,
  UnknownSetting,
  TypeMismatch,
  OutOfRange,
  InvalidOption,
  InvalidKeybind,
  UnknownPreset,
  BadSaveData,
  UnsupportedVersion,
};

inline const char* profile_error_name(ProfileError e) {
  switch (e) {
    case ProfileError::None: return "None";
    case ProfileError::DuplicateStat: return "DuplicateStat";
    case ProfileError::UnknownStat: return "UnknownStat";
    case ProfileError::DuplicateAchievement:
      return "DuplicateAchievement";
    case ProfileError::UnknownAchievement:
      return "UnknownAchievement";
    case ProfileError::InvalidDefinition:
      return "InvalidDefinition";
    case ProfileError::NegativeDelta: return "NegativeDelta";
    case ProfileError::NonFiniteValue: return "NonFiniteValue";
    case ProfileError::JumpTooLarge: return "JumpTooLarge";
    case ProfileError::MonotonicDecrease:
      return "MonotonicDecrease";
    case ProfileError::DuplicateSetting: return "DuplicateSetting";
    case ProfileError::UnknownSetting: return "UnknownSetting";
    case ProfileError::TypeMismatch: return "TypeMismatch";
    case ProfileError::OutOfRange: return "OutOfRange";
    case ProfileError::InvalidOption: return "InvalidOption";
    case ProfileError::InvalidKeybind: return "InvalidKeybind";
    case ProfileError::UnknownPreset: return "UnknownPreset";
    case ProfileError::BadSaveData: return "BadSaveData";
    case ProfileError::UnsupportedVersion:
      return "UnsupportedVersion";
  }
  return "?";
}

namespace detail {
inline bool finite(double v) { return std::isfinite(v); }
inline std::optional<double> as_number(const world::SaveValue& v) {
  if (const auto* d = std::get_if<double>(&v.v)) return *d;
  if (const auto* i = std::get_if<std::int64_t>(&v.v))
    return static_cast<double>(*i);
  return std::nullopt;
}
inline std::optional<std::int64_t> as_int(
    const world::SaveValue& v) {
  if (const auto* i = std::get_if<std::int64_t>(&v.v)) return *i;
  if (const auto* d = std::get_if<double>(&v.v)) {
    if (std::isfinite(*d) && std::floor(*d) == *d &&
        *d >= -9.0e18 && *d <= 9.0e18)
      return static_cast<std::int64_t>(*d);
  }
  return std::nullopt;
}
inline std::optional<std::string> as_string(
    const world::SaveValue& v) {
  if (const auto* s = std::get_if<std::string>(&v.v)) return *s;
  return std::nullopt;
}
}  // namespace detail

// ---- Statistics -------------------------------------------------------
// Counter: monotonic increments (fish caught, blocks placed).
// Duration: monotonic seconds (play time, time in water).
// Maximum: best observed value (longest cast, highest combo);
// observing a lower value is normal and changes nothing.
// Session values reset per launch; lifetime values persist
// and are the only ones serialized.
enum class StatKind { Counter, Duration, Maximum };
enum class StatScope { Session, Lifetime };

struct StatDef {
  std::string id;
  StatKind kind = StatKind::Counter;
  std::string name_key;  // localization key, may be empty
  // Largest plausible single-event increase (counter/duration
  // delta, or maximum rise above the lifetime best). 0 = no
  // limit. An over-limit event is flagged JumpTooLarge and
  // NOT applied -- flagged, never silently clamped/rewritten.
  double max_jump = 0.0;
  // Lifetime thresholds; crossing one is reported in the
  // record result. Must be positive, strictly increasing.
  std::vector<double> milestones;
};

struct StatFlag {
  std::string stat_id;
  double attempted = 0.0;  // delta, or observed maximum value
  double limit = 0.0;
  std::int64_t timestamp = 0;
};

struct StatRecordResult {
  ProfileError error = ProfileError::None;
  std::vector<double> milestones_crossed;  // lifetime, ascending
  bool ok() const { return error == ProfileError::None; }
};

class StatTracker {
 public:
  ProfileError register_stat(StatDef def) {
    if (def.id.empty()) return ProfileError::InvalidDefinition;
    if (defs_.count(def.id)) return ProfileError::DuplicateStat;
    if (!detail::finite(def.max_jump) || def.max_jump < 0.0)
      return ProfileError::InvalidDefinition;
    double prev = 0.0;
    for (double m : def.milestones) {
      if (!detail::finite(m) || m <= prev)
        return ProfileError::InvalidDefinition;
      prev = m;
    }
    session_[def.id] = 0.0;
    lifetime_[def.id] = 0.0;
    defs_.emplace(def.id, std::move(def));
    return ProfileError::None;
  }

  bool has(const std::string& id) const { return defs_.count(id); }
  const StatDef* def(const std::string& id) const {
    auto it = defs_.find(id);
    return it == defs_.end() ? nullptr : &it->second;
  }
  std::optional<double> value(const std::string& id,
                              StatScope scope) const {
    const auto& m = scope == StatScope::Session ? session_
                                                : lifetime_;
    auto it = m.find(id);
    if (it == m.end()) return std::nullopt;
    return it->second;
  }
  const std::vector<StatFlag>& flags() const { return flags_; }
  void reset_session() {
    for (auto& [id, v] : session_) v = 0.0;
  }

  // Counter/Duration increment. Generic event names are the
  // stat ids themselves ("fish_caught", "blocks_placed",
  // "walk_distance_m", "play_seconds"); the game maps its
  // events onto registered stats.
  StatRecordResult add(const std::string& id, double delta,
                       std::int64_t timestamp = 0) {
    StatRecordResult r;
    auto it = defs_.find(id);
    if (it == defs_.end()) {
      r.error = ProfileError::UnknownStat;
      return r;
    }
    if (it->second.kind == StatKind::Maximum) {
      r.error = ProfileError::TypeMismatch;
      return r;
    }
    if (!detail::finite(delta)) {
      r.error = ProfileError::NonFiniteValue;
      return r;
    }
    if (delta < 0.0) {
      r.error = ProfileError::NegativeDelta;
      return r;
    }
    if (it->second.max_jump > 0.0 &&
        delta > it->second.max_jump) {
      flags_.push_back({id, delta, it->second.max_jump,
                        timestamp});
      r.error = ProfileError::JumpTooLarge;
      return r;
    }
    const double before = lifetime_[id];
    session_[id] += delta;
    lifetime_[id] += delta;
    for (double m : it->second.milestones)
      if (before < m && lifetime_[id] >= m)
        r.milestones_crossed.push_back(m);
    return r;
  }

  // Maximum observation.
  StatRecordResult observe_max(const std::string& id, double v,
                               std::int64_t timestamp = 0) {
    StatRecordResult r;
    auto it = defs_.find(id);
    if (it == defs_.end()) {
      r.error = ProfileError::UnknownStat;
      return r;
    }
    if (it->second.kind != StatKind::Maximum) {
      r.error = ProfileError::TypeMismatch;
      return r;
    }
    if (!detail::finite(v)) {
      r.error = ProfileError::NonFiniteValue;
      return r;
    }
    if (v < 0.0) {
      r.error = ProfileError::NegativeDelta;
      return r;
    }
    const double before = lifetime_[id];
    if (it->second.max_jump > 0.0 && v > before &&
        v - before > it->second.max_jump) {
      flags_.push_back({id, v, it->second.max_jump, timestamp});
      r.error = ProfileError::JumpTooLarge;
      return r;
    }
    session_[id] = std::max(session_[id], v);
    lifetime_[id] = std::max(lifetime_[id], v);
    for (double m : it->second.milestones)
      if (before < m && lifetime_[id] >= m)
        r.milestones_crossed.push_back(m);
    return r;
  }

  // Lifetime-only document. Unknown stat ids from a newer
  // build are preserved verbatim for round-trip.
  world::SaveValue to_save() const {
    world::SaveObject lifetime;
    for (const auto& [id, v] : lifetime_) lifetime[id] = v;
    world::SaveObject root;
    root["lifetime"] = world::SaveValue(std::move(lifetime));
    if (!unknown_.empty())
      root["unknown"] = world::SaveValue(unknown_);
    return world::SaveValue(std::move(root));
  }

  // Transactional: any bad entry leaves the tracker as-is.
  // A lifetime value below the in-memory one is a monotonic
  // decrease (stale/forged restore) and is rejected by name;
  // load into a fresh tracker for a legitimate older profile.
  ProfileError from_save(const world::SaveValue& doc) {
    const world::SaveValue* lt = doc.find("lifetime");
    if (!lt || !lt->as_object()) return ProfileError::BadSaveData;
    std::map<std::string, double> next = lifetime_;
    world::SaveObject unknown;
    for (const auto& [id, v] : *lt->as_object()) {
      auto num = detail::as_number(v);
      if (!num || !detail::finite(*num) || *num < 0.0)
        return ProfileError::BadSaveData;
      if (!defs_.count(id)) {
        unknown[id] = v;
        continue;
      }
      if (*num < lifetime_[id])
        return ProfileError::MonotonicDecrease;
      next[id] = *num;
    }
    if (const world::SaveValue* u = doc.find("unknown")) {
      if (!u->as_object()) return ProfileError::BadSaveData;
      for (const auto& [id, v] : *u->as_object())
        if (!unknown.count(id)) unknown[id] = v;
    }
    lifetime_ = std::move(next);
    unknown_ = std::move(unknown);
    return ProfileError::None;
  }

 private:
  std::map<std::string, StatDef> defs_;
  std::map<std::string, double> session_;
  std::map<std::string, double> lifetime_;
  world::SaveObject unknown_;
  std::vector<StatFlag> flags_;
};

// ---- Achievements -----------------------------------------------------
// Condition tree over lifetime stats and one-shot events.
// Progress: StatAtLeast = value/threshold clamped, EventOnce
// = fired ? 1 : 0, All = min of children (bottleneck),
// Any = max of children. Unlock fires exactly once; the
// unlock queue is drained by the UI layer.
struct AchievementCondition {
  enum class Type { StatAtLeast, EventOnce, All, Any };
  Type type = Type::StatAtLeast;
  std::string stat_id;    // StatAtLeast
  double threshold = 0.0; // StatAtLeast, must be > 0
  std::string event_id;   // EventOnce
  std::vector<AchievementCondition> children;  // All / Any

  static AchievementCondition stat_at_least(std::string stat,
                                            double threshold) {
    AchievementCondition c;
    c.type = Type::StatAtLeast;
    c.stat_id = std::move(stat);
    c.threshold = threshold;
    return c;
  }
  static AchievementCondition event_once(std::string event) {
    AchievementCondition c;
    c.type = Type::EventOnce;
    c.event_id = std::move(event);
    return c;
  }
  static AchievementCondition all(
      std::vector<AchievementCondition> kids) {
    AchievementCondition c;
    c.type = Type::All;
    c.children = std::move(kids);
    return c;
  }
  static AchievementCondition any(
      std::vector<AchievementCondition> kids) {
    AchievementCondition c;
    c.type = Type::Any;
    c.children = std::move(kids);
    return c;
  }
};

struct AchievementDef {
  std::string id;
  std::string name_key;  // localization key (required)
  std::string desc_key;  // localization key
  // Placeholder art description ("icon: golden fish on
  // teal"), never a fake asset path claim.
  std::string icon_placeholder;
  bool hidden = false;  // name/desc concealed until unlocked
  AchievementCondition condition;
  // Platform id mapping data only ("steam" -> "ACH_FIRST_FISH").
  // No platform SDK is linked or called by this layer.
  std::map<std::string, std::string> platform_ids;
};

struct UnlockEvent {
  std::string achievement_id;
  std::int64_t timestamp = 0;
};

class AchievementSystem {
 public:
  ProfileError register_achievement(AchievementDef def) {
    if (def.id.empty() || def.name_key.empty())
      return ProfileError::InvalidDefinition;
    if (defs_.count(def.id))
      return ProfileError::DuplicateAchievement;
    if (!condition_valid(def.condition))
      return ProfileError::InvalidDefinition;
    defs_.emplace(def.id, std::move(def));
    return ProfileError::None;
  }

  const AchievementDef* def(const std::string& id) const {
    auto it = defs_.find(id);
    return it == defs_.end() ? nullptr : &it->second;
  }
  bool is_unlocked(const std::string& id) const {
    return unlocked_.count(id) > 0;
  }
  std::optional<std::int64_t> unlocked_at(
      const std::string& id) const {
    auto it = unlocked_.find(id);
    if (it == unlocked_.end()) return std::nullopt;
    return it->second;
  }
  std::optional<std::string> platform_id(
      const std::string& id, const std::string& platform) const {
    const AchievementDef* d = def(id);
    if (!d) return std::nullopt;
    auto it = d->platform_ids.find(platform);
    if (it == d->platform_ids.end()) return std::nullopt;
    return it->second;
  }
  // Hidden achievements report their keys only after unlock;
  // before that the UI shows its own "???" placeholder.
  bool keys_visible(const std::string& id) const {
    const AchievementDef* d = def(id);
    return d && (!d->hidden || is_unlocked(id));
  }

  std::optional<double> progress(const std::string& id,
                                 const StatTracker& stats) const {
    const AchievementDef* d = def(id);
    if (!d) return std::nullopt;
    if (is_unlocked(id)) return 1.0;
    return condition_progress(d->condition, stats);
  }

  // Re-evaluate every locked achievement against lifetime
  // stats + fired events. Returns newly unlocked (also
  // queued for drain_unlock_events). Exactly-once: an
  // unlocked achievement never re-fires.
  std::vector<UnlockEvent> evaluate(const StatTracker& stats,
                                    std::int64_t timestamp) {
    std::vector<UnlockEvent> fresh;
    for (const auto& [id, d] : defs_) {  // sorted: stable order
      if (unlocked_.count(id)) continue;
      if (condition_progress(d.condition, stats) >= 1.0) {
        unlocked_[id] = timestamp;
        UnlockEvent ev{id, timestamp};
        queue_.push_back(ev);
        fresh.push_back(ev);
      }
    }
    return fresh;
  }

  // One-shot game event ("first_night_survived", ...).
  std::vector<UnlockEvent> notify_event(
      const std::string& event_id, const StatTracker& stats,
      std::int64_t timestamp) {
    fired_events_.insert(event_id);
    return evaluate(stats, timestamp);
  }
  bool event_fired(const std::string& event_id) const {
    return fired_events_.count(event_id) > 0;
  }

  std::vector<UnlockEvent> drain_unlock_events() {
    std::vector<UnlockEvent> out = std::move(queue_);
    queue_.clear();
    return out;
  }

  world::SaveValue to_save() const {
    world::SaveObject unlocked;
    for (const auto& [id, ts] : unlocked_) unlocked[id] = ts;
    world::SaveArray fired;
    for (const auto& e : fired_events_) fired.push_back(e);
    world::SaveObject root;
    root["unlocked"] = world::SaveValue(std::move(unlocked));
    root["fired_events"] = world::SaveValue(std::move(fired));
    if (!unknown_unlocked_.empty())
      root["unknown_unlocked"] =
          world::SaveValue(unknown_unlocked_);
    return world::SaveValue(std::move(root));
  }

  // Transactional. Unknown achievement ids (newer build)
  // are preserved, not dropped and not treated as unlocked
  // definitions here.
  ProfileError from_save(const world::SaveValue& doc) {
    const world::SaveValue* un = doc.find("unlocked");
    if (!un || !un->as_object()) return ProfileError::BadSaveData;
    std::map<std::string, std::int64_t> next = unlocked_;
    world::SaveObject unknown;
    for (const auto& [id, v] : *un->as_object()) {
      auto ts = detail::as_int(v);
      if (!ts) return ProfileError::BadSaveData;
      if (!defs_.count(id)) {
        unknown[id] = v;
        continue;
      }
      // Keep the earliest unlock time on merge.
      auto it = next.find(id);
      if (it == next.end() || *ts < it->second) next[id] = *ts;
    }
    std::set<std::string> fired = fired_events_;
    if (const world::SaveValue* fe = doc.find("fired_events")) {
      const auto* arr = std::get_if<world::SaveArray>(&fe->v);
      if (!arr) return ProfileError::BadSaveData;
      for (const auto& v : *arr) {
        auto s = detail::as_string(v);
        if (!s || s->empty()) return ProfileError::BadSaveData;
        fired.insert(*s);
      }
    }
    if (const world::SaveValue* u = doc.find("unknown_unlocked")) {
      if (!u->as_object()) return ProfileError::BadSaveData;
      for (const auto& [id, v] : *u->as_object())
        if (!unknown.count(id)) unknown[id] = v;
    }
    unlocked_ = std::move(next);
    fired_events_ = std::move(fired);
    unknown_unlocked_ = std::move(unknown);
    return ProfileError::None;
  }

 private:
  static bool condition_valid(const AchievementCondition& c) {
    using Type = AchievementCondition::Type;
    switch (c.type) {
      case Type::StatAtLeast:
        return !c.stat_id.empty() && detail::finite(c.threshold) &&
               c.threshold > 0.0;
      case Type::EventOnce:
        return !c.event_id.empty();
      case Type::All:
      case Type::Any:
        if (c.children.empty()) return false;
        for (const auto& k : c.children)
          if (!condition_valid(k)) return false;
        return true;
    }
    return false;
  }
  double condition_progress(const AchievementCondition& c,
                            const StatTracker& stats) const {
    using Type = AchievementCondition::Type;
    switch (c.type) {
      case Type::StatAtLeast: {
        auto v = stats.value(c.stat_id, StatScope::Lifetime);
        if (!v) return 0.0;  // unregistered stat: no progress
        return std::clamp(*v / c.threshold, 0.0, 1.0);
      }
      case Type::EventOnce:
        return fired_events_.count(c.event_id) ? 1.0 : 0.0;
      case Type::All: {
        double p = 1.0;
        for (const auto& k : c.children)
          p = std::min(p, condition_progress(k, stats));
        return p;
      }
      case Type::Any: {
        double p = 0.0;
        for (const auto& k : c.children)
          p = std::max(p, condition_progress(k, stats));
        return p;
      }
    }
    return 0.0;
  }

  std::map<std::string, AchievementDef> defs_;
  std::map<std::string, std::int64_t> unlocked_;
  std::set<std::string> fired_events_;
  std::vector<UnlockEvent> queue_;
  world::SaveObject unknown_unlocked_;
};

// ---- Player profile aggregate -----------------------------------------
struct PlayerProfile {
  std::string profile_id;
  std::string display_name;
  std::int64_t created_at = 0;
  std::int64_t last_played_at = 0;
  StatTracker stats;
  AchievementSystem achievements;

  world::SaveValue to_save() const {
    world::SaveObject root;
    root["profile_id"] = profile_id;
    root["display_name"] = display_name;
    root["created_at"] = created_at;
    root["last_played_at"] = last_played_at;
    root["stats"] = stats.to_save();
    root["achievements"] = achievements.to_save();
    return world::SaveValue(std::move(root));
  }
  // Transactional across the whole profile document.
  ProfileError from_save(const world::SaveValue& doc) {
    auto pid = doc.find("profile_id")
                   ? detail::as_string(*doc.find("profile_id"))
                   : std::nullopt;
    auto name = doc.find("display_name")
                    ? detail::as_string(*doc.find("display_name"))
                    : std::nullopt;
    auto created = doc.find("created_at")
                       ? detail::as_int(*doc.find("created_at"))
                       : std::nullopt;
    auto played = doc.find("last_played_at")
                      ? detail::as_int(*doc.find("last_played_at"))
                      : std::nullopt;
    const world::SaveValue* st = doc.find("stats");
    const world::SaveValue* ac = doc.find("achievements");
    if (!pid || pid->empty() || !name || !created || !played ||
        !st || !ac)
      return ProfileError::BadSaveData;
    StatTracker next_stats = stats;
    if (ProfileError e = next_stats.from_save(*st);
        e != ProfileError::None)
      return e;
    AchievementSystem next_ach = achievements;
    if (ProfileError e = next_ach.from_save(*ac);
        e != ProfileError::None)
      return e;
    profile_id = *pid;
    display_name = *name;
    created_at = *created;
    last_played_at = *played;
    stats = std::move(next_stats);
    achievements = std::move(next_ach);
    return ProfileError::None;
  }
  std::string pack() const {
    return world::pack_save(world::kSaveDocCurrentVersion,
                            to_save());
  }
  ProfileError unpack(const std::string& bytes) {
    world::UnpackedSave u = world::unpack_save(bytes);
    if (!u.ok()) {
      return u.error == world::SaveError::UnsupportedVersion
                 ? ProfileError::UnsupportedVersion
                 : ProfileError::BadSaveData;
    }
    return from_save(u.doc);
  }
};

// ---- Settings ---------------------------------------------------------
enum class SettingCategory {
  Graphics,
  Audio,
  Controls,
  Gameplay,
  Accessibility,
};
enum class SettingType { Slider, Toggle, Choice, Keybind };

inline const char* setting_category_name(SettingCategory c) {
  switch (c) {
    case SettingCategory::Graphics: return "graphics";
    case SettingCategory::Audio: return "audio";
    case SettingCategory::Controls: return "controls";
    case SettingCategory::Gameplay: return "gameplay";
    case SettingCategory::Accessibility: return "accessibility";
  }
  return "?";
}

// Slider -> double, Toggle -> bool, Choice/Keybind -> string.
// Keybind strings are "source:control" over input::SourceKind
// names ("keyboard:Space", "gamepad:pad_a", "touch:touch_btn_jump").
struct SettingValue {
  std::variant<double, bool, std::string> v;
  SettingValue() : v(0.0) {}
  SettingValue(double d) : v(d) {}
  SettingValue(bool b) : v(b) {}
  SettingValue(std::string s) : v(std::move(s)) {}
  SettingValue(const char* s) : v(std::string(s)) {}
  bool operator==(const SettingValue& o) const { return v == o.v; }
  bool operator!=(const SettingValue& o) const { return v != o.v; }
};

struct SettingDef {
  std::string id;
  SettingCategory category = SettingCategory::Gameplay;
  SettingType type = SettingType::Toggle;
  std::string label_key;  // localization key
  SettingValue default_value;
  double min_value = 0.0;  // Slider
  double max_value = 1.0;  // Slider
  double step = 0.0;       // Slider; >0 snaps to the grid
  std::vector<std::string> options;  // Choice
  std::string action_name;           // Keybind: input action
};

struct SettingsMigrationReport {
  std::vector<std::pair<std::string, std::string>> renamed;
  std::vector<std::string> dropped;  // known-removed old keys
  std::vector<std::string> preserved_unknown;
};

class SettingsSystem {
 public:
  using Observer = std::function<void(const std::string& id,
                                      const SettingValue& old_v,
                                      const SettingValue& new_v)>;
  static constexpr std::uint32_t kSettingsVersion = 2;

  ProfileError register_setting(SettingDef def) {
    if (def.id.empty()) return ProfileError::InvalidDefinition;
    if (defs_.count(def.id)) return ProfileError::DuplicateSetting;
    if (validate_value(def, def.default_value, nullptr) !=
        ProfileError::None)
      return ProfileError::InvalidDefinition;
    if (def.type == SettingType::Slider &&
        (!(def.min_value < def.max_value) ||
         !detail::finite(def.min_value) ||
         !detail::finite(def.max_value) ||
         !detail::finite(def.step) || def.step < 0.0))
      return ProfileError::InvalidDefinition;
    if (def.type == SettingType::Choice && def.options.empty())
      return ProfileError::InvalidDefinition;
    if (def.type == SettingType::Keybind &&
        def.action_name.empty())
      return ProfileError::InvalidDefinition;
    values_[def.id] = snapped(def, def.default_value);
    defs_.emplace(def.id, std::move(def));
    return ProfileError::None;
  }

  const SettingDef* def(const std::string& id) const {
    auto it = defs_.find(id);
    return it == defs_.end() ? nullptr : &it->second;
  }
  std::optional<SettingValue> get(const std::string& id) const {
    auto it = values_.find(id);
    if (it == values_.end()) return std::nullopt;
    return it->second;
  }
  std::optional<double> get_slider(const std::string& id) const {
    auto v = get(id);
    if (!v) return std::nullopt;
    if (const auto* d = std::get_if<double>(&v->v)) return *d;
    return std::nullopt;
  }
  std::optional<bool> get_toggle(const std::string& id) const {
    auto v = get(id);
    if (!v) return std::nullopt;
    if (const auto* b = std::get_if<bool>(&v->v)) return *b;
    return std::nullopt;
  }
  std::optional<std::string> get_choice(
      const std::string& id) const {
    auto v = get(id);
    if (!v) return std::nullopt;
    if (const auto* s = std::get_if<std::string>(&v->v)) return *s;
    return std::nullopt;
  }
  bool is_default(const std::string& id) const {
    const SettingDef* d = def(id);
    auto v = get(id);
    return d && v && *v == snapped(*d, d->default_value);
  }
  std::vector<std::string> ids_in_category(
      SettingCategory c) const {
    std::vector<std::string> out;
    for (const auto& [id, d] : defs_)
      if (d.category == c) out.push_back(id);
    return out;  // map order: sorted, stable for UI lists
  }

  // Illegal values are rejected by name and change nothing:
  // wrong variant TypeMismatch, slider outside [min,max]
  // OutOfRange (never silently clamped), choice not in
  // options InvalidOption, malformed keybind InvalidKeybind.
  // In-range slider values snap to the step grid.
  ProfileError set(const std::string& id, SettingValue value) {
    const SettingDef* d = def(id);
    if (!d) return ProfileError::UnknownSetting;
    SettingValue checked;
    if (ProfileError e = validate_value(*d, value, &checked);
        e != ProfileError::None)
      return e;
    apply_one(id, checked);
    return ProfileError::None;
  }

  // Keybind entry <-> input layer Binding.
  ProfileError set_keybind(const std::string& id,
                           const input::Binding& b) {
    if (b.control.empty() ||
        b.control.find(':') != std::string::npos)
      return ProfileError::InvalidKeybind;
    return set(id, SettingValue(std::string(input::to_string(
                                       b.source)) +
                                   ":" + b.control));
  }
  std::optional<input::Binding> keybind_binding(
      const std::string& id) const {
    auto s = get_choice(id);
    if (!s) return std::nullopt;
    auto parsed = parse_keybind(*s);
    if (!parsed) return std::nullopt;
    input::Binding b;
    b.source = parsed->first;
    b.control = parsed->second;
    return b;
  }

  std::uint64_t add_observer(Observer fn) {
    const std::uint64_t token = next_token_++;
    observers_.push_back({token, std::move(fn)});
    return token;
  }
  bool remove_observer(std::uint64_t token) {
    auto it = std::find_if(
        observers_.begin(), observers_.end(),
        [&](const auto& o) { return o.first == token; });
    if (it == observers_.end()) return false;
    observers_.erase(it);
    return true;
  }

  // Reset one category, or everything when nullopt. Changed
  // entries notify in sorted id order.
  void reset_defaults(
      std::optional<SettingCategory> category = std::nullopt) {
    for (const auto& [id, d] : defs_) {
      if (category && d.category != *category) continue;
      apply_one(id, snapped(d, d.default_value));
    }
  }

  // Named bundles of setting values. Registration validates
  // every entry up front; applying is transactional (all
  // validated before any change) and notifies in sorted id
  // order. A preset may cover a subset of entries.
  ProfileError register_preset(
      std::string name,
      std::map<std::string, SettingValue> values) {
    if (name.empty() || values.empty())
      return ProfileError::InvalidDefinition;
    for (const auto& [id, v] : values) {
      const SettingDef* d = def(id);
      if (!d) return ProfileError::UnknownSetting;
      if (ProfileError e = validate_value(*d, v, nullptr);
          e != ProfileError::None)
        return e;
    }
    presets_[std::move(name)] = std::move(values);
    return ProfileError::None;
  }
  ProfileError apply_preset(const std::string& name) {
    auto it = presets_.find(name);
    if (it == presets_.end()) return ProfileError::UnknownPreset;
    // Re-validate: definitions are immutable here, but keep
    // the transactional guarantee explicit.
    std::map<std::string, SettingValue> checked;
    for (const auto& [id, v] : it->second) {
      SettingValue c;
      if (ProfileError e = validate_value(*def(id), v, &c);
          e != ProfileError::None)
        return e;
      checked[id] = c;
    }
    for (const auto& [id, v] : checked) apply_one(id, v);
    return ProfileError::None;
  }
  bool has_preset(const std::string& name) const {
    return presets_.count(name) > 0;
  }

  // Graphics low/medium/high from render/csm_drs.h presets,
  // applied onto the default-catalog graphics entries.
  // Unknown name -> UnknownPreset, nothing changed.
  ProfileError apply_graphics_preset(const std::string& name) {
    const render::RenderQualityPreset* p = nullptr;
    if (name == "low") p = &render::quality_preset_low();
    if (name == "medium") p = &render::quality_preset_medium();
    if (name == "high") p = &render::quality_preset_high();
    if (!p) return ProfileError::UnknownPreset;
    std::map<std::string, SettingValue> values;
    values["graphics.quality_preset"] = SettingValue(name);
    values["graphics.shadow_cascades"] =
        SettingValue(static_cast<double>(p->shadow_cascades));
    values["graphics.shadow_resolution"] =
        SettingValue(std::to_string(p->shadow_resolution));
    values["graphics.drs_min_scale"] =
        SettingValue(static_cast<double>(p->drs_min_scale));
    values["graphics.target_fps"] =
        SettingValue(std::to_string(
            static_cast<int>(p->target_fps)));
    values["graphics.temporal_upscale"] =
        SettingValue(p->temporal_upscale);
    for (const auto& [id, v] : values) {
      const SettingDef* d = def(id);
      if (!d) return ProfileError::UnknownSetting;
      if (ProfileError e = validate_value(*d, v, nullptr);
          e != ProfileError::None)
        return e;
    }
    for (const auto& [id, v] : values) {
      SettingValue c;
      validate_value(*def(id), v, &c);
      apply_one(id, c);
    }
    return ProfileError::None;
  }

  // Accessibility entries <-> l10n::AccessibilitySettings.
  // The struct stays the runtime owner; entries registered
  // by register_default_settings() are the editable surface.
  // Returns "" on success, else the validate() field name
  // or the missing entry id.
  std::string apply_to_accessibility(
      l10n::AccessibilitySettings& out) const {
    if (auto v = get_toggle("accessibility.subtitles"))
      out.subtitles = *v;
    if (auto v = get_slider("accessibility.subtitle_scale"))
      out.subtitle_scale = static_cast<float>(*v);
    if (auto v = get_slider("accessibility.screen_shake_scale"))
      out.screen_shake_scale = static_cast<float>(*v);
    if (auto v = get_toggle("accessibility.reduce_flashing"))
      out.reduce_flashing = *v;
    return out.validate();
  }
  ProfileError load_from_accessibility(
      const l10n::AccessibilitySettings& in) {
    if (!in.validate().empty())
      return ProfileError::InvalidDefinition;
    struct Item {
      const char* id;
      SettingValue v;
    };
    const Item items[] = {
        {"accessibility.subtitles", SettingValue(in.subtitles)},
        {"accessibility.subtitle_scale",
         SettingValue(static_cast<double>(in.subtitle_scale))},
        {"accessibility.screen_shake_scale",
         SettingValue(
             static_cast<double>(in.screen_shake_scale))},
        {"accessibility.reduce_flashing",
         SettingValue(in.reduce_flashing)},
    };
    for (const auto& it : items)
      if (def(it.id))
        if (ProfileError e = set(it.id, it.v);
            e != ProfileError::None)
          return e;
    return ProfileError::None;
  }

  // Default catalog across the five categories. Registration
  // failures (already-registered ids) are skipped by design
  // so games can pre-register overrides first.
  void register_default_settings() {
    auto add = [&](SettingDef d) { register_setting(std::move(d)); };
    using C = SettingCategory;
    using T = SettingType;
    add({"graphics.quality_preset", C::Graphics, T::Choice,
         "settings.graphics.quality_preset",
         SettingValue("medium"), 0, 1, 0,
         {"low", "medium", "high", "custom"}, ""});
    add({"graphics.shadow_cascades", C::Graphics, T::Slider,
         "settings.graphics.shadow_cascades", SettingValue(3.0),
         1, 4, 1, {}, ""});
    add({"graphics.shadow_resolution", C::Graphics, T::Choice,
         "settings.graphics.shadow_resolution",
         SettingValue("2048"), 0, 1, 0,
         {"512", "1024", "2048", "4096"}, ""});
    add({"graphics.drs_min_scale", C::Graphics, T::Slider,
         "settings.graphics.drs_min_scale", SettingValue(0.6),
         0.5, 1.0, 0.05, {}, ""});
    add({"graphics.target_fps", C::Graphics, T::Choice,
         "settings.graphics.target_fps", SettingValue("30"), 0,
         1, 0, {"30", "60", "120"}, ""});
    add({"graphics.temporal_upscale", C::Graphics, T::Toggle,
         "settings.graphics.temporal_upscale", SettingValue(true),
         0, 1, 0, {}, ""});
    add({"audio.master_volume", C::Audio, T::Slider,
         "settings.audio.master_volume", SettingValue(0.8), 0, 1,
         0.01, {}, ""});
    add({"audio.music_volume", C::Audio, T::Slider,
         "settings.audio.music_volume", SettingValue(0.7), 0, 1,
         0.01, {}, ""});
    add({"audio.sfx_volume", C::Audio, T::Slider,
         "settings.audio.sfx_volume", SettingValue(0.9), 0, 1,
         0.01, {}, ""});
    add({"audio.muted", C::Audio, T::Toggle,
         "settings.audio.muted", SettingValue(false), 0, 1, 0,
         {}, ""});
    add({"controls.mouse_sensitivity", C::Controls, T::Slider,
         "settings.controls.mouse_sensitivity", SettingValue(1.0),
         0.2, 3.0, 0.05, {}, ""});
    add({"controls.bind_jump", C::Controls, T::Keybind,
         "settings.controls.bind_jump",
         SettingValue("keyboard:Space"), 0, 1, 0, {}, "jump"});
    add({"controls.bind_interact", C::Controls, T::Keybind,
         "settings.controls.bind_interact",
         SettingValue("keyboard:E"), 0, 1, 0, {}, "interact"});
    add({"controls.bind_crouch", C::Controls, T::Keybind,
         "settings.controls.bind_crouch",
         SettingValue("keyboard:C"), 0, 1, 0, {}, "crouch"});
    add({"gameplay.difficulty", C::Gameplay, T::Choice,
         "settings.gameplay.difficulty", SettingValue("normal"),
         0, 1, 0, {"story", "normal", "hard"}, ""});
    add({"gameplay.autosave_minutes", C::Gameplay, T::Slider,
         "settings.gameplay.autosave_minutes", SettingValue(5.0),
         1, 30, 1, {}, ""});
    add({"gameplay.show_hud", C::Gameplay, T::Toggle,
         "settings.gameplay.show_hud", SettingValue(true), 0, 1,
         0, {}, ""});
    add({"accessibility.subtitles", C::Accessibility, T::Toggle,
         "settings.accessibility.subtitles", SettingValue(true),
         0, 1, 0, {}, ""});
    add({"accessibility.subtitle_scale", C::Accessibility,
         T::Slider, "settings.accessibility.subtitle_scale",
         SettingValue(1.0), 0.7, 2.0, 0.05, {}, ""});
    add({"accessibility.screen_shake_scale",
         C::Accessibility, T::Slider,
         "settings.accessibility.screen_shake_scale",
         SettingValue(1.0), 0, 1, 0.05, {}, ""});
    add({"accessibility.reduce_flashing", C::Accessibility,
         T::Toggle, "settings.accessibility.reduce_flashing",
         SettingValue(false), 0, 1, 0, {}, ""});
  }

  // Canonical document: sorted keys via SaveObject, so
  // pack -> unpack -> pack is byte-stable.
  world::SaveValue to_save() const {
    world::SaveObject values;
    for (const auto& [id, v] : values_)
      values[id] = to_save_value(v);
    world::SaveObject root;
    root["version"] =
        world::SaveValue(static_cast<std::int64_t>(
            kSettingsVersion));
    root["values"] = world::SaveValue(std::move(values));
    if (!unknown_.empty())
      root["unknown"] = world::SaveValue(unknown_);
    return world::SaveValue(std::move(root));
  }
  std::string pack() const {
    return world::pack_save(world::kSaveDocCurrentVersion,
                            to_save());
  }

  // Transactional load with version migration:
  //  v1 -> v2 renames gfx_quality/volume/mouse_sens onto the
  //  dotted ids, drops the known-removed
  //  legacy_fullscreen_exclusive (reported, not silent),
  //  and preserves any other unknown key verbatim.
  // Known ids are type/range validated; one bad entry
  // rejects the whole document with nothing changed.
  ProfileError from_save(const world::SaveValue& doc,
                         SettingsMigrationReport* report = nullptr) {
    SettingsMigrationReport rep;
    const world::SaveValue* ver = doc.find("version");
    const world::SaveValue* vals = doc.find("values");
    if (!ver || !vals || !vals->as_object())
      return ProfileError::BadSaveData;
    auto version = detail::as_int(*ver);
    if (!version || *version < 1)
      return ProfileError::BadSaveData;
    if (*version > kSettingsVersion)
      return ProfileError::UnsupportedVersion;

    static const std::map<std::string, std::string> kRenames = {
        {"gfx_quality", "graphics.quality_preset"},
        {"volume", "audio.master_volume"},
        {"mouse_sens", "controls.mouse_sensitivity"},
    };
    static const std::set<std::string> kRemoved = {
        "legacy_fullscreen_exclusive",
    };

    std::map<std::string, SettingValue> next = values_;
    world::SaveObject unknown;
    for (const auto& [raw_id, raw_v] : *vals->as_object()) {
      std::string id = raw_id;
      if (*version == 1) {
        auto rn = kRenames.find(raw_id);
        if (rn != kRenames.end()) {
          id = rn->second;
          rep.renamed.push_back({raw_id, id});
        } else if (kRemoved.count(raw_id)) {
          rep.dropped.push_back(raw_id);
          continue;
        }
      }
      const SettingDef* d = def(id);
      if (!d) {
        unknown[raw_id] = raw_v;
        rep.preserved_unknown.push_back(raw_id);
        continue;
      }
      auto parsed = from_save_value(*d, raw_v);
      if (!parsed) return ProfileError::BadSaveData;
      SettingValue checked;
      if (ProfileError e = validate_value(*d, *parsed, &checked);
          e != ProfileError::None)
        return e;
      next[id] = checked;
    }
    if (const world::SaveValue* u = doc.find("unknown")) {
      if (!u->as_object()) return ProfileError::BadSaveData;
      for (const auto& [id, v] : *u->as_object()) {
        if (!unknown.count(id)) {
          unknown[id] = v;
          rep.preserved_unknown.push_back(id);
        }
      }
    }
    // Commit + notify changed entries in sorted id order.
    struct Change {
      std::string id;
      SettingValue old_v;
      SettingValue new_v;
    };
    std::vector<Change> changed;
    for (const auto& [id, v] : next)
      if (values_[id] != v)
        changed.push_back({id, values_[id], v});
    values_ = std::move(next);
    unknown_ = std::move(unknown);
    for (const auto& c : changed)
      notify(c.id, c.new_v, &c.old_v);
    if (report) *report = std::move(rep);
    return ProfileError::None;
  }
  ProfileError unpack(const std::string& bytes,
                      SettingsMigrationReport* report = nullptr) {
    world::UnpackedSave u = world::unpack_save(bytes);
    if (!u.ok()) {
      return u.error == world::SaveError::UnsupportedVersion
                 ? ProfileError::UnsupportedVersion
                 : ProfileError::BadSaveData;
    }
    return from_save(u.doc, report);
  }

 private:
  static std::optional<std::pair<input::SourceKind, std::string>>
  parse_keybind(const std::string& s) {
    const std::size_t colon = s.find(':');
    if (colon == std::string::npos || colon == 0 ||
        colon + 1 >= s.size())
      return std::nullopt;
    auto source = input::source_from_string(s.substr(0, colon));
    if (!source) return std::nullopt;
    std::string control = s.substr(colon + 1);
    if (control.find(':') != std::string::npos)
      return std::nullopt;
    return std::pair{*source, control};
  }
  static SettingValue snapped(const SettingDef& d,
                              const SettingValue& v) {
    if (d.type != SettingType::Slider || d.step <= 0.0) return v;
    const double x = std::get<double>(v.v);
    double s = d.min_value +
               std::round((x - d.min_value) / d.step) * d.step;
    s = std::clamp(s, d.min_value, d.max_value);
    // Kill binary dust so serialization stays byte-stable.
    s = std::round(s * 1e9) / 1e9;
    return SettingValue(s);
  }
  static ProfileError validate_value(const SettingDef& d,
                                     const SettingValue& v,
                                     SettingValue* checked_out) {
    switch (d.type) {
      case SettingType::Slider: {
        const auto* x = std::get_if<double>(&v.v);
        if (!x) return ProfileError::TypeMismatch;
        if (!detail::finite(*x))
          return ProfileError::NonFiniteValue;
        if (*x < d.min_value || *x > d.max_value)
          return ProfileError::OutOfRange;
        if (checked_out) *checked_out = snapped(d, v);
        return ProfileError::None;
      }
      case SettingType::Toggle:
        if (!std::get_if<bool>(&v.v))
          return ProfileError::TypeMismatch;
        if (checked_out) *checked_out = v;
        return ProfileError::None;
      case SettingType::Choice: {
        const auto* s = std::get_if<std::string>(&v.v);
        if (!s) return ProfileError::TypeMismatch;
        if (std::find(d.options.begin(), d.options.end(), *s) ==
            d.options.end())
          return ProfileError::InvalidOption;
        if (checked_out) *checked_out = v;
        return ProfileError::None;
      }
      case SettingType::Keybind: {
        const auto* s = std::get_if<std::string>(&v.v);
        if (!s) return ProfileError::TypeMismatch;
        if (!parse_keybind(*s))
          return ProfileError::InvalidKeybind;
        if (checked_out) *checked_out = v;
        return ProfileError::None;
      }
    }
    return ProfileError::InvalidDefinition;
  }
  static world::SaveValue to_save_value(const SettingValue& v) {
    if (const auto* d = std::get_if<double>(&v.v))
      return world::SaveValue(*d);
    if (const auto* b = std::get_if<bool>(&v.v))
      return world::SaveValue(*b);
    return world::SaveValue(std::get<std::string>(v.v));
  }
  static std::optional<SettingValue> from_save_value(
      const SettingDef& d, const world::SaveValue& v) {
    switch (d.type) {
      case SettingType::Slider: {
        auto n = detail::as_number(v);
        if (!n) return std::nullopt;
        return SettingValue(*n);
      }
      case SettingType::Toggle: {
        const auto* b = std::get_if<bool>(&v.v);
        if (!b) return std::nullopt;
        return SettingValue(*b);
      }
      case SettingType::Choice:
      case SettingType::Keybind: {
        auto s = detail::as_string(v);
        if (!s) return std::nullopt;
        return SettingValue(*s);
      }
    }
    return std::nullopt;
  }
  void notify(const std::string& id, const SettingValue& new_v,
              const SettingValue* old_override = nullptr) {
    // Copy the observer list: callbacks may unsubscribe.
    auto observers = observers_;
    for (const auto& [token, fn] : observers) {
      (void)token;
      fn(id, old_override ? *old_override : new_v, new_v);
    }
  }
  void apply_one(const std::string& id,
                 const SettingValue& checked) {
    SettingValue old = values_[id];
    if (old == checked) return;  // no change, no notification
    values_[id] = checked;
    notify(id, checked, &old);
  }

  std::map<std::string, SettingDef> defs_;
  std::map<std::string, SettingValue> values_;
  std::map<std::string, std::map<std::string, SettingValue>>
      presets_;
  world::SaveObject unknown_;
  std::vector<std::pair<std::uint64_t, Observer>> observers_;
  std::uint64_t next_token_ = 1;
};

}  // namespace wf::profile
