#pragma once

// Shuttleforge editor, 157th cut B group
// (2026-12-27): enemy / encounter definition
// upgrade (encounter waves and spawn points),
// mounted as a section of the existing Ecology /
// Foliage panel (panels79 draw_ecology over
// ecology65), not a new panel: no encounter panel
// exists in the registry, and Ecology / Foliage is
// the panel that already authors species rows and
// distribution zones, so enemy kinds, spawn points
// and encounter waves live beside their placement
// consumers. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas merge
// stays 359 (English section copy, ripple zero
// asserted in tests). editor_app.cpp unchanged.
//
// What this adds (no prior encounter data layer):
//   - enemy definitions: id / name / role (melee,
//     ranged, caster, brute, flyer, support) /
//     authored threat points (zero threat is a
//     legitimate decorative enemy, never
//     diagnosed);
//   - spawn point definitions: id / name /
//     position in millimetres (x, y, z) / radius
//     in millimetres (zero radius is a legitimate
//     point spawn) / facing yaw in millidegrees,
//     authored in [0, 360000);
//   - encounter definitions: id / name / authored
//     threat budget / authored alive cap, holding
//     a wave table. Each wave carries a delay in
//     milliseconds (zero is immediate, legitimate),
//     a trigger condition (immediate,
//     previous_cleared, timer, trigger_volume,
//     boss_health with a threshold percent) and
//     groups of (enemy kind, count, spawn point
//     reference). Wave counts, enemy totals,
//     threat totals and delay totals are pure
//     functions of the authored rows, withheld by
//     name when a diagnostic makes them
//     untrustworthy, never guessed;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 paradigm), 21 kinds: duplicate
//     enemy / spawn point / encounter id, empty
//     enemy / spawn point / encounter name,
//     invalid threat / radius / facing, empty
//     encounter (no waves), empty wave (no
//     groups), unknown enemy, unknown spawn
//     point, duplicate wave group, invalid count,
//     invalid delay, invalid trigger, invalid
//     encounter limits, threat budget exceeded,
//     wave size exceeded and authored capacity
//     exceeded. Each is named and can be healed
//     one at a time, strictly reducing the count,
//     until summary ok; placeholder heals are
//     disclosed in the healed line;
//   - every edit transactional: the candidate is
//     validated whole and refused by name if it
//     would create a diagnostic that was not there
//     before; a refusal leaves the state
//     byte-identical (serialize157). Pre-existing
//     diagnostics never block unrelated edits or
//     heals; renaming an enemy or spawn point id
//     rewrites wave-group references in the same
//     transaction;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings /
//     count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: runtime spawning NOT_DONE
// (nothing here spawns an enemy, runs a wave,
// starts a delay timer or touches a game world),
// persistence NOT_DONE (serialize157 is canonical
// in-memory text, not a saved format), real
// window / real click / GPU NOT_VERIFIED. A3
// unauthorized, no AiPolicy widened, no claim of
// surpassing UE.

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

namespace wf::editor::encounter157 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeSpawningDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredEncounterOnly = true;
inline constexpr std::size_t kAppPanelCount157 = 68;
inline constexpr std::size_t kI18nEntryCount157 = 114;
inline constexpr std::size_t kCjkMergeCount157 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxEnemies157 = 256;
inline constexpr std::size_t kMaxSpawnPoints157 = 256;
inline constexpr std::size_t kMaxEncounters157 = 128;
inline constexpr std::size_t kMaxWavesPerEncounter157 = 128;
inline constexpr std::size_t kMaxGroupsPerWave157 = 512;
inline constexpr std::size_t kMaxIdLength157 = 64;
inline constexpr std::size_t kMaxNameLength157 = 128;
inline constexpr std::int64_t kMaxThreat157 = 1000000LL;
inline constexpr std::int64_t kMaxThreatBudget157 =
    1000000000000LL;
inline constexpr std::int64_t kMaxCount157 = 10000LL;
inline constexpr std::int64_t kMaxDelayMs157 = 86400000LL;
inline constexpr std::int64_t kMaxPositionMm157 =
    100000000LL;
inline constexpr std::int64_t kMaxRadiusMm157 = 10000000LL;
inline constexpr std::int64_t kMaxYawMillideg157 = 3600000LL;
inline constexpr std::int64_t kFullTurnMillideg157 =
    360000LL;
inline constexpr std::uint32_t kMaxTriggerThreshold157 =
    100000;
inline constexpr std::uint64_t kMaxAliveCap157 = 1000000ULL;

enum class Role157 {
  Melee,
  Ranged,
  Caster,
  Brute,
  Flyer,
  Support,
};

inline const char* role_name157(Role157 role) {
  switch (role) {
    case Role157::Melee: return "melee";
    case Role157::Ranged: return "ranged";
    case Role157::Caster: return "caster";
    case Role157::Brute: return "brute";
    case Role157::Flyer: return "flyer";
    case Role157::Support: return "support";
  }
  return "melee";
}

enum class Trigger157 {
  Immediate,
  PreviousCleared,
  Timer,
  TriggerVolume,
  BossHealth,
};

inline const char* trigger_name157(Trigger157 trigger) {
  switch (trigger) {
    case Trigger157::Immediate: return "immediate";
    case Trigger157::PreviousCleared:
      return "previous_cleared";
    case Trigger157::Timer: return "timer";
    case Trigger157::TriggerVolume:
      return "trigger_volume";
    case Trigger157::BossHealth: return "boss_health";
  }
  return "immediate";
}

enum class DiagnosticKind157 {
  DuplicateEnemyId,
  DuplicateSpawnPointId,
  DuplicateEncounterId,
  EmptyEnemyName,
  EmptySpawnPointName,
  EmptyEncounterName,
  InvalidThreat,
  InvalidRadius,
  InvalidFacing,
  EmptyEncounter,
  EmptyWave,
  UnknownEnemy,
  UnknownSpawnPoint,
  DuplicateWaveGroup,
  InvalidCount,
  InvalidDelay,
  InvalidTrigger,
  InvalidEncounterLimits,
  ThreatBudgetExceeded,
  WaveSizeExceeded,
  CapacityExceeded,
};

inline const char* diagnostic_kind_name157(
    DiagnosticKind157 kind) {
  switch (kind) {
    case DiagnosticKind157::DuplicateEnemyId:
      return "DuplicateEnemyId";
    case DiagnosticKind157::DuplicateSpawnPointId:
      return "DuplicateSpawnPointId";
    case DiagnosticKind157::DuplicateEncounterId:
      return "DuplicateEncounterId";
    case DiagnosticKind157::EmptyEnemyName:
      return "EmptyEnemyName";
    case DiagnosticKind157::EmptySpawnPointName:
      return "EmptySpawnPointName";
    case DiagnosticKind157::EmptyEncounterName:
      return "EmptyEncounterName";
    case DiagnosticKind157::InvalidThreat:
      return "InvalidThreat";
    case DiagnosticKind157::InvalidRadius:
      return "InvalidRadius";
    case DiagnosticKind157::InvalidFacing:
      return "InvalidFacing";
    case DiagnosticKind157::EmptyEncounter:
      return "EmptyEncounter";
    case DiagnosticKind157::EmptyWave:
      return "EmptyWave";
    case DiagnosticKind157::UnknownEnemy:
      return "UnknownEnemy";
    case DiagnosticKind157::UnknownSpawnPoint:
      return "UnknownSpawnPoint";
    case DiagnosticKind157::DuplicateWaveGroup:
      return "DuplicateWaveGroup";
    case DiagnosticKind157::InvalidCount:
      return "InvalidCount";
    case DiagnosticKind157::InvalidDelay:
      return "InvalidDelay";
    case DiagnosticKind157::InvalidTrigger:
      return "InvalidTrigger";
    case DiagnosticKind157::InvalidEncounterLimits:
      return "InvalidEncounterLimits";
    case DiagnosticKind157::ThreatBudgetExceeded:
      return "ThreatBudgetExceeded";
    case DiagnosticKind157::WaveSizeExceeded:
      return "WaveSizeExceeded";
    case DiagnosticKind157::CapacityExceeded:
      return "CapacityExceeded";
  }
  return "UnknownDiagnostic";
}

namespace detail {
inline std::string err157(const char* name,
                          const std::string& ctx) {
  return std::string("Encounter157") + name + ":" + ctx;
}
// Enemy / spawn point / encounter / reference id:
// [a-z][a-z0-9_]* within the length cap.
inline bool valid_id157(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength157)
    return false;
  if (id.front() < 'a' || id.front() > 'z') return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
  }
  return true;
}
inline bool blank157(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free157(const std::string& text) {
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (byte < 0x20 || byte == 0x7f) return false;
  }
  return true;
}
}  // namespace detail

// ---- Model -----------------------------------------
struct EnemyDef157 {
  std::string id;
  std::string name;
  Role157 role = Role157::Melee;
  // Authored threat points per enemy. Zero is a
  // legitimate decorative enemy; negative is an
  // InvalidThreat diagnostic.
  std::int64_t threat = 0;
  bool operator==(const EnemyDef157& o) const {
    return id == o.id && name == o.name &&
           role == o.role && threat == o.threat;
  }
};

struct SpawnPoint157 {
  std::string id;
  std::string name;
  // Authored position in millimetres.
  std::int64_t x_mm = 0;
  std::int64_t y_mm = 0;
  std::int64_t z_mm = 0;
  // Scatter radius in millimetres. Zero is a
  // legitimate point spawn; negative is an
  // InvalidRadius diagnostic.
  std::int64_t radius_mm = 0;
  // Facing yaw in millidegrees, authored in
  // [0, 360000); outside is InvalidFacing.
  std::int64_t yaw_millideg = 0;
  bool operator==(const SpawnPoint157& o) const {
    return id == o.id && name == o.name &&
           x_mm == o.x_mm && y_mm == o.y_mm &&
           z_mm == o.z_mm && radius_mm == o.radius_mm &&
           yaw_millideg == o.yaw_millideg;
  }
};

struct WaveGroup157 {
  std::string enemy_id;
  // Authored enemy count. Zero or negative is an
  // InvalidCount diagnostic; an unknown enemy id
  // is UnknownEnemy, an unknown spawn point id
  // is UnknownSpawnPoint.
  std::int64_t count = 0;
  std::string spawn_point_id;
  bool operator==(const WaveGroup157& o) const {
    return enemy_id == o.enemy_id && count == o.count &&
           spawn_point_id == o.spawn_point_id;
  }
};

struct Wave157 {
  // Delay before this wave, milliseconds. Zero
  // (immediate) is authored and legitimate;
  // negative is InvalidDelay.
  std::int64_t delay_ms = 0;
  Trigger157 trigger = Trigger157::Immediate;
  // Threshold percent, authored only for the
  // boss_health trigger (1..99); a stray or
  // out-of-range threshold is InvalidTrigger.
  std::uint32_t trigger_threshold = 0;
  std::vector<WaveGroup157> groups;
  bool operator==(const Wave157& o) const {
    return delay_ms == o.delay_ms &&
           trigger == o.trigger &&
           trigger_threshold == o.trigger_threshold &&
           groups == o.groups;
  }
};

struct Encounter157 {
  std::string id;
  std::string name;
  // Authored threat budget (total threat points
  // across every wave) and authored alive cap
  // (enemies in any single wave). Non-positive
  // budget or zero cap is InvalidEncounterLimits.
  std::int64_t threat_budget = 40;
  std::size_t alive_cap = 8;
  std::vector<Wave157> waves;
  bool operator==(const Encounter157& o) const {
    return id == o.id && name == o.name &&
           threat_budget == o.threat_budget &&
           alive_cap == o.alive_cap && waves == o.waves;
  }
};

struct State157 {
  std::size_t capacity = 64;  // authored enemy rows
  std::size_t max_spawn_points = 64;
  std::size_t max_encounters = 32;
  std::size_t max_waves_per_encounter = 32;
  std::size_t max_groups_per_wave = 64;
  std::vector<EnemyDef157> enemies;
  std::vector<SpawnPoint157> spawn_points;
  std::vector<Encounter157> encounters;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateEnemyId / DuplicateSpawnPointId /
  // DuplicateEncounterId diagnostic, never
  // silently used.
  const EnemyDef157* find_enemy(
      const std::string& id) const {
    for (const EnemyDef157& enemy : enemies)
      if (enemy.id == id) return &enemy;
    return nullptr;
  }
  const SpawnPoint157* find_spawn_point(
      const std::string& id) const {
    for (const SpawnPoint157& point : spawn_points)
      if (point.id == id) return &point;
    return nullptr;
  }
  const Encounter157* find_encounter(
      const std::string& id) const {
    for (const Encounter157& encounter : encounters)
      if (encounter.id == id) return &encounter;
    return nullptr;
  }
  bool operator==(const State157& o) const {
    return capacity == o.capacity &&
           max_spawn_points == o.max_spawn_points &&
           max_encounters == o.max_encounters &&
           max_waves_per_encounter ==
               o.max_waves_per_encounter &&
           max_groups_per_wave == o.max_groups_per_wave &&
           enemies == o.enemies &&
           spawn_points == o.spawn_points &&
           encounters == o.encounters &&
           authored_only == o.authored_only;
  }
};

inline State157 make_default_state157() {
  return State157();
}

inline EnemyDef157 make_enemy157(const std::string& id,
                                 const std::string& name,
                                 Role157 role,
                                 std::int64_t threat) {
  EnemyDef157 enemy;
  enemy.id = id;
  enemy.name = name;
  enemy.role = role;
  enemy.threat = threat;
  return enemy;
}

inline SpawnPoint157 make_spawn_point157(
    const std::string& id, const std::string& name,
    std::int64_t x_mm, std::int64_t y_mm,
    std::int64_t z_mm, std::int64_t radius_mm,
    std::int64_t yaw_millideg) {
  SpawnPoint157 point;
  point.id = id;
  point.name = name;
  point.x_mm = x_mm;
  point.y_mm = y_mm;
  point.z_mm = z_mm;
  point.radius_mm = radius_mm;
  point.yaw_millideg = yaw_millideg;
  return point;
}

inline WaveGroup157 make_group157(
    const std::string& enemy_id, std::int64_t count,
    const std::string& spawn_point_id) {
  WaveGroup157 group;
  group.enemy_id = enemy_id;
  group.count = count;
  group.spawn_point_id = spawn_point_id;
  return group;
}

inline Wave157 make_wave157(std::int64_t delay_ms,
                            Trigger157 trigger,
                            std::uint32_t trigger_threshold) {
  Wave157 wave;
  wave.delay_ms = delay_ms;
  wave.trigger = trigger;
  wave.trigger_threshold = trigger_threshold;
  return wave;
}

inline Encounter157 make_encounter157(
    const std::string& id, const std::string& name,
    std::int64_t threat_budget, std::size_t alive_cap) {
  Encounter157 encounter;
  encounter.id = id;
  encounter.name = name;
  encounter.threat_budget = threat_budget;
  encounter.alive_cap = alive_cap;
  return encounter;
}

// Structural validation only. Duplicate ids,
// unknown enemies or spawn points, empty waves,
// invalid counts and friends are diagnostics
// (below), not structural invalidity, so a
// diagnostic state still validates and
// round-trips.
inline std::string validate_state157(
    const State157& state) {
  if (!state.authored_only)
    return detail::err157("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 ||
      state.capacity > kMaxEnemies157)
    return detail::err157(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_spawn_points < 1 ||
      state.max_spawn_points > kMaxSpawnPoints157)
    return detail::err157(
        "MaxSpawnPointsInvalid",
        "max_spawn_points=" +
            std::to_string(state.max_spawn_points));
  if (state.max_encounters < 1 ||
      state.max_encounters > kMaxEncounters157)
    return detail::err157(
        "MaxEncountersInvalid",
        "max_encounters=" +
            std::to_string(state.max_encounters));
  if (state.max_waves_per_encounter < 1 ||
      state.max_waves_per_encounter >
          kMaxWavesPerEncounter157)
    return detail::err157(
        "MaxWavesInvalid",
        "max_waves_per_encounter=" +
            std::to_string(
                state.max_waves_per_encounter));
  if (state.max_groups_per_wave < 1 ||
      state.max_groups_per_wave > kMaxGroupsPerWave157)
    return detail::err157(
        "MaxGroupsInvalid",
        "max_groups_per_wave=" +
            std::to_string(state.max_groups_per_wave));
  if (state.enemies.size() > kMaxEnemies157)
    return detail::err157(
        "EnemyCountOverCap",
        "count=" + std::to_string(state.enemies.size()));
  if (state.spawn_points.size() > kMaxSpawnPoints157)
    return detail::err157(
        "SpawnPointCountOverCap",
        "count=" +
            std::to_string(state.spawn_points.size()));
  if (state.encounters.size() > kMaxEncounters157)
    return detail::err157(
        "EncounterCountOverCap",
        "count=" +
            std::to_string(state.encounters.size()));
  for (const EnemyDef157& enemy : state.enemies) {
    if (!detail::valid_id157(enemy.id))
      return detail::err157("EnemyIdInvalid",
                            "id=" + enemy.id);
    if (enemy.name.size() > kMaxNameLength157 ||
        !detail::control_free157(enemy.name))
      return detail::err157("EnemyNameInvalid",
                            "id=" + enemy.id);
    if (enemy.threat < -kMaxThreat157 ||
        enemy.threat > kMaxThreat157)
      return detail::err157("ThreatInvalid",
                            "id=" + enemy.id);
  }
  for (const SpawnPoint157& point : state.spawn_points) {
    if (!detail::valid_id157(point.id))
      return detail::err157("SpawnPointIdInvalid",
                            "id=" + point.id);
    if (point.name.size() > kMaxNameLength157 ||
        !detail::control_free157(point.name))
      return detail::err157("SpawnPointNameInvalid",
                            "id=" + point.id);
    if (point.x_mm < -kMaxPositionMm157 ||
        point.x_mm > kMaxPositionMm157 ||
        point.y_mm < -kMaxPositionMm157 ||
        point.y_mm > kMaxPositionMm157 ||
        point.z_mm < -kMaxPositionMm157 ||
        point.z_mm > kMaxPositionMm157)
      return detail::err157("PositionInvalid",
                            "id=" + point.id);
    if (point.radius_mm < -kMaxRadiusMm157 ||
        point.radius_mm > kMaxRadiusMm157)
      return detail::err157("RadiusInvalid",
                            "id=" + point.id);
    if (point.yaw_millideg < -kMaxYawMillideg157 ||
        point.yaw_millideg > kMaxYawMillideg157)
      return detail::err157("FacingInvalid",
                            "id=" + point.id);
  }
  for (const Encounter157& encounter : state.encounters) {
    if (!detail::valid_id157(encounter.id))
      return detail::err157("EncounterIdInvalid",
                            "id=" + encounter.id);
    if (encounter.name.size() > kMaxNameLength157 ||
        !detail::control_free157(encounter.name))
      return detail::err157("EncounterNameInvalid",
                            "id=" + encounter.id);
    if (encounter.threat_budget < -kMaxThreatBudget157 ||
        encounter.threat_budget > kMaxThreatBudget157)
      return detail::err157("ThreatBudgetInvalid",
                            "id=" + encounter.id);
    if (encounter.alive_cap > kMaxAliveCap157)
      return detail::err157("AliveCapInvalid",
                            "id=" + encounter.id);
    if (encounter.waves.size() >
        kMaxWavesPerEncounter157)
      return detail::err157(
          "WaveCountOverCap",
          "id=" + encounter.id + ":count=" +
              std::to_string(encounter.waves.size()));
    for (const Wave157& wave : encounter.waves) {
      if (wave.delay_ms < -kMaxDelayMs157 ||
          wave.delay_ms > kMaxDelayMs157)
        return detail::err157("DelayInvalid",
                              "id=" + encounter.id);
      if (wave.trigger_threshold >
          kMaxTriggerThreshold157)
        return detail::err157("TriggerThresholdInvalid",
                              "id=" + encounter.id);
      if (wave.groups.size() > kMaxGroupsPerWave157)
        return detail::err157(
            "GroupCountOverCap",
            "id=" + encounter.id + ":count=" +
                std::to_string(wave.groups.size()));
      for (const WaveGroup157& group : wave.groups) {
        if (!detail::valid_id157(group.enemy_id))
          return detail::err157(
              "GroupEnemyIdInvalid",
              "id=" + encounter.id +
                  ":enemy=" + group.enemy_id);
        if (!detail::valid_id157(group.spawn_point_id))
          return detail::err157(
              "GroupSpawnPointIdInvalid",
              "id=" + encounter.id +
                  ":spawn_point=" + group.spawn_point_id);
        if (group.count < -kMaxCount157 ||
            group.count > kMaxCount157)
          return detail::err157(
              "GroupCountInvalid",
              "id=" + encounter.id +
                  ":enemy=" + group.enemy_id);
      }
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic157 {
  DiagnosticKind157 kind =
      DiagnosticKind157::InvalidCount;
  std::string subject;    // enemy/spawn/encounter id
  std::string reference;  // defect field / id named
  std::size_t index = 0;       // row in its table
  std::size_t sub_index = 0;   // wave row
  std::size_t group_index = 0; // group row in wave
  std::string detail;          // full named line
};

namespace detail {
inline Diagnostic157 make_diagnostic157(
    DiagnosticKind157 kind, const std::string& subject,
    const std::string& reference, std::size_t index,
    std::size_t sub_index, std::size_t group_index,
    const std::string& extra) {
  Diagnostic157 diagnostic;
  diagnostic.kind = kind;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.group_index = group_index;
  diagnostic.detail =
      err157(diagnostic_kind_name157(kind),
             "subject=" + subject + ":field=" + reference +
                 ":" + extra);
  return diagnostic;
}

// Authored enemies in one wave: positive counts
// only (a non-positive count is diagnosed and
// contributes nothing, never guessed).
inline std::int64_t wave_enemy_count157(
    const Wave157& wave) {
  std::int64_t total = 0;
  for (const WaveGroup157& group : wave.groups)
    if (group.count > 0) total += group.count;
  return total;
}
// Authored enemies across every wave, known and
// unknown alike (the count is authored; an
// unknown enemy is diagnosed and withholds the
// totals by name).
inline std::int64_t encounter_enemy_count157(
    const Encounter157& encounter) {
  std::int64_t total = 0;
  for (const Wave157& wave : encounter.waves)
    total += wave_enemy_count157(wave);
  return total;
}
// Known threat total: groups whose enemy is
// defined with a non-negative threat and a
// positive count. Unknown or invalid groups
// contribute nothing and are diagnosed /
// withheld by name, never guessed.
inline std::int64_t known_threat157(
    const State157& state,
    const Encounter157& encounter) {
  std::int64_t total = 0;
  for (const Wave157& wave : encounter.waves) {
    for (const WaveGroup157& group : wave.groups) {
      const EnemyDef157* enemy =
          state.find_enemy(group.enemy_id);
      if (enemy == nullptr || enemy->threat < 0 ||
          group.count <= 0)
        continue;
      total += enemy->threat * group.count;
    }
  }
  return total;
}
inline std::int64_t longest_delay157(
    const Encounter157& encounter) {
  std::int64_t longest = 0;
  for (const Wave157& wave : encounter.waves)
    if (wave.delay_ms > 0)
      longest = std::max(longest, wave.delay_ms);
  return longest;
}
inline std::int64_t total_delay157(
    const Encounter157& encounter) {
  std::int64_t total = 0;
  for (const Wave157& wave : encounter.waves)
    if (wave.delay_ms > 0) total += wave.delay_ms;
  return total;
}
inline bool trigger_invalid157(const Wave157& wave) {
  if (wave.trigger == Trigger157::BossHealth)
    return wave.trigger_threshold < 1 ||
           wave.trigger_threshold > 99;
  return wave.trigger_threshold != 0;
}
}  // namespace detail

inline std::vector<Diagnostic157> diagnostics157(
    const State157& state) {
  std::vector<Diagnostic157> out;
  if (state.enemies.size() > state.capacity) {
    out.push_back(detail::make_diagnostic157(
        DiagnosticKind157::CapacityExceeded, "table",
        "capacity", state.enemies.size(), 0, 0,
        "enemies=" + std::to_string(state.enemies.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  if (state.spawn_points.size() >
      state.max_spawn_points) {
    out.push_back(detail::make_diagnostic157(
        DiagnosticKind157::CapacityExceeded,
        "spawn_points", "max_spawn_points",
        state.spawn_points.size(), 0, 0,
        "spawn_points=" +
            std::to_string(state.spawn_points.size()) +
            ":max_spawn_points=" +
            std::to_string(state.max_spawn_points)));
  }
  if (state.encounters.size() > state.max_encounters) {
    out.push_back(detail::make_diagnostic157(
        DiagnosticKind157::CapacityExceeded, "encounters",
        "max_encounters", state.encounters.size(), 0, 0,
        "encounters=" +
            std::to_string(state.encounters.size()) +
            ":max_encounters=" +
            std::to_string(state.max_encounters)));
  }
  std::set<std::string> seen_enemies;
  for (std::size_t i = 0; i < state.enemies.size(); ++i) {
    const EnemyDef157& enemy = state.enemies[i];
    if (!seen_enemies.insert(enemy.id).second) {
      out.push_back(detail::make_diagnostic157(
          DiagnosticKind157::DuplicateEnemyId, enemy.id,
          "id", i, 0, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank157(enemy.name)) {
      out.push_back(detail::make_diagnostic157(
          DiagnosticKind157::EmptyEnemyName, enemy.id,
          "name", i, 0, 0, "name=empty"));
    }
    if (enemy.threat < 0) {
      out.push_back(detail::make_diagnostic157(
          DiagnosticKind157::InvalidThreat, enemy.id,
          "threat", i, 0, 0,
          "threat=" + std::to_string(enemy.threat)));
    }
  }
  std::set<std::string> seen_spawns;
  for (std::size_t i = 0; i < state.spawn_points.size();
       ++i) {
    const SpawnPoint157& point = state.spawn_points[i];
    if (!seen_spawns.insert(point.id).second) {
      out.push_back(detail::make_diagnostic157(
          DiagnosticKind157::DuplicateSpawnPointId,
          point.id, "id", i, 0, 0,
          "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank157(point.name)) {
      out.push_back(detail::make_diagnostic157(
          DiagnosticKind157::EmptySpawnPointName, point.id,
          "name", i, 0, 0, "name=empty"));
    }
    if (point.radius_mm < 0) {
      out.push_back(detail::make_diagnostic157(
          DiagnosticKind157::InvalidRadius, point.id,
          "radius_mm", i, 0, 0,
          "radius_mm=" + std::to_string(point.radius_mm)));
    }
    if (point.yaw_millideg < 0 ||
        point.yaw_millideg >= kFullTurnMillideg157) {
      out.push_back(detail::make_diagnostic157(
          DiagnosticKind157::InvalidFacing, point.id,
          "yaw_millideg", i, 0, 0,
          "yaw_millideg=" +
              std::to_string(point.yaw_millideg) +
              ":authored_range=[0,360000)"));
    }
  }
  std::set<std::string> seen_encounters;
  for (std::size_t i = 0; i < state.encounters.size();
       ++i) {
    const Encounter157& encounter = state.encounters[i];
    if (!seen_encounters.insert(encounter.id).second) {
      out.push_back(detail::make_diagnostic157(
          DiagnosticKind157::DuplicateEncounterId,
          encounter.id, "id", i, 0, 0,
          "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (encounter.waves.size() >
        state.max_waves_per_encounter) {
      out.push_back(detail::make_diagnostic157(
          DiagnosticKind157::CapacityExceeded,
          encounter.id, "waves", i, encounter.waves.size(),
          0,
          "waves=" +
              std::to_string(encounter.waves.size()) +
              ":max_waves_per_encounter=" +
              std::to_string(
                  state.max_waves_per_encounter)));
    }
    if (detail::blank157(encounter.name)) {
      out.push_back(detail::make_diagnostic157(
          DiagnosticKind157::EmptyEncounterName,
          encounter.id, "name", i, encounter.waves.size(),
          0, "name=empty"));
    }
    const bool limits_invalid =
        encounter.threat_budget <= 0 ||
        encounter.alive_cap == 0;
    if (limits_invalid) {
      out.push_back(detail::make_diagnostic157(
          DiagnosticKind157::InvalidEncounterLimits,
          encounter.id, "limits", i,
          encounter.waves.size(), 0,
          "threat_budget=" +
              std::to_string(encounter.threat_budget) +
              ":alive_cap=" +
              std::to_string(encounter.alive_cap)));
    }
    if (encounter.waves.empty()) {
      out.push_back(detail::make_diagnostic157(
          DiagnosticKind157::EmptyEncounter, encounter.id,
          "waves", i, 0, 0, "waves=0"));
    }
    if (encounter.threat_budget > 0) {
      const std::int64_t threat =
          detail::known_threat157(state, encounter);
      if (threat > encounter.threat_budget) {
        out.push_back(detail::make_diagnostic157(
            DiagnosticKind157::ThreatBudgetExceeded,
            encounter.id, "threat", i,
            encounter.waves.size(), 0,
            "known_threat=" + std::to_string(threat) +
                ":threat_budget=" +
                std::to_string(encounter.threat_budget) +
                ":over_by=" +
                std::to_string(
                    threat - encounter.threat_budget)));
      }
    }
    for (std::size_t w = 0; w < encounter.waves.size();
         ++w) {
      const Wave157& wave = encounter.waves[w];
      if (wave.groups.size() >
          state.max_groups_per_wave) {
        out.push_back(detail::make_diagnostic157(
            DiagnosticKind157::CapacityExceeded,
            encounter.id, "groups", i, w,
            wave.groups.size(),
            "wave=" + std::to_string(w) + ":groups=" +
                std::to_string(wave.groups.size()) +
                ":max_groups_per_wave=" +
                std::to_string(state.max_groups_per_wave)));
      }
      if (wave.groups.empty()) {
        out.push_back(detail::make_diagnostic157(
            DiagnosticKind157::EmptyWave, encounter.id,
            "wave", i, w, 0,
            "wave=" + std::to_string(w) + ":groups=0"));
      }
      if (wave.delay_ms < 0) {
        out.push_back(detail::make_diagnostic157(
            DiagnosticKind157::InvalidDelay, encounter.id,
            "delay_ms", i, w, 0,
            "wave=" + std::to_string(w) + ":delay_ms=" +
                std::to_string(wave.delay_ms)));
      }
      if (detail::trigger_invalid157(wave)) {
        out.push_back(detail::make_diagnostic157(
            DiagnosticKind157::InvalidTrigger,
            encounter.id, "trigger", i, w, 0,
            "wave=" + std::to_string(w) + ":trigger=" +
                trigger_name157(wave.trigger) +
                ":trigger_threshold=" +
                std::to_string(wave.trigger_threshold)));
      }
      if (encounter.alive_cap > 0) {
        const std::int64_t size =
            detail::wave_enemy_count157(wave);
        if (size >
            static_cast<std::int64_t>(encounter.alive_cap)) {
          out.push_back(detail::make_diagnostic157(
              DiagnosticKind157::WaveSizeExceeded,
              encounter.id, "alive_cap", i, w,
              wave.groups.size(),
              "wave=" + std::to_string(w) +
                  ":wave_enemies=" + std::to_string(size) +
                  ":alive_cap=" +
                  std::to_string(encounter.alive_cap) +
                  ":over_by=" +
                  std::to_string(
                      size - static_cast<std::int64_t>(
                                 encounter.alive_cap))));
        }
      }
      std::set<std::string> seen_groups;
      for (std::size_t g = 0; g < wave.groups.size();
           ++g) {
        const WaveGroup157& group = wave.groups[g];
        const std::string pair =
            group.enemy_id + "@" + group.spawn_point_id;
        if (!seen_groups.insert(pair).second) {
          out.push_back(detail::make_diagnostic157(
              DiagnosticKind157::DuplicateWaveGroup,
              encounter.id, "group:" + pair, i, w, g,
              "wave=" + std::to_string(w) + ":group=" +
                  std::to_string(g) + ":count=" +
                  std::to_string(group.count)));
          continue;  // duplicate groups not re-diagnosed
        }
        if (state.find_enemy(group.enemy_id) == nullptr) {
          out.push_back(detail::make_diagnostic157(
              DiagnosticKind157::UnknownEnemy,
              encounter.id, "enemy:" + group.enemy_id, i, w,
              g,
              "wave=" + std::to_string(w) + ":group=" +
                  std::to_string(g) +
                  ":enemy=unknown:count=" +
                  std::to_string(group.count)));
        }
        if (state.find_spawn_point(group.spawn_point_id) ==
            nullptr) {
          out.push_back(detail::make_diagnostic157(
              DiagnosticKind157::UnknownSpawnPoint,
              encounter.id,
              "spawn_point:" + group.spawn_point_id, i, w,
              g,
              "wave=" + std::to_string(w) + ":group=" +
                  std::to_string(g) +
                  ":spawn_point=unknown:count=" +
                  std::to_string(group.count)));
        }
        if (group.count <= 0) {
          out.push_back(detail::make_diagnostic157(
              DiagnosticKind157::InvalidCount, encounter.id,
              "count:" + pair, i, w, g,
              "wave=" + std::to_string(w) + ":group=" +
                  std::to_string(g) + ":count=" +
                  std::to_string(group.count)));
        }
      }
    }
  }
  return out;
}

inline std::size_t diagnostic_count157(
    const State157& state) {
  return diagnostics157(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. An encounter
// total is withheld by name when a diagnostic
// makes it untrustworthy (duplicate row, empty
// encounter or wave, unknown or duplicate group,
// invalid count / delay / trigger / limits,
// threat budget or wave size exceeded, or a
// referenced enemy or spawn point definition
// that is duplicated or numerically invalid); it
// is never guessed. Empty names do not withhold
// a total.
struct EncounterEvaluation157 {
  std::string encounter_id;
  bool known = false;
  bool withheld = true;
  std::size_t wave_count = 0;
  std::size_t group_count = 0;
  std::int64_t total_enemies = 0;
  std::int64_t total_threat = 0;  // known groups
  std::int64_t threat_budget = 0;
  std::size_t alive_cap = 0;
  std::int64_t longest_delay_ms = 0;
  std::int64_t total_delay_ms = 0;
  std::string status;  // ok / named withheld reason
};

inline EncounterEvaluation157 evaluate_encounter157(
    const State157& state,
    const std::string& encounter_id) {
  EncounterEvaluation157 evaluation;
  evaluation.encounter_id = encounter_id;
  const Encounter157* encounter =
      state.find_encounter(encounter_id);
  if (encounter == nullptr) {
    evaluation.status = detail::err157(
        "EvaluationWithheld",
        "encounter=" + encounter_id +
            ":reason=UnknownEncounter");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.wave_count = encounter->waves.size();
  for (const Wave157& wave : encounter->waves)
    evaluation.group_count += wave.groups.size();
  evaluation.total_enemies =
      detail::encounter_enemy_count157(*encounter);
  evaluation.total_threat =
      detail::known_threat157(state, *encounter);
  evaluation.threat_budget = encounter->threat_budget;
  evaluation.alive_cap = encounter->alive_cap;
  evaluation.longest_delay_ms =
      detail::longest_delay157(*encounter);
  evaluation.total_delay_ms =
      detail::total_delay157(*encounter);
  std::string withheld_reason;
  std::size_t encounter_rows = 0;
  for (const Encounter157& row : state.encounters)
    if (row.id == encounter_id) ++encounter_rows;
  if (encounter_rows > 1)
    withheld_reason = "DuplicateEncounterId";
  if (withheld_reason.empty()) {
    for (const Diagnostic157& diagnostic :
         diagnostics157(state)) {
      if (diagnostic.subject == encounter_id) {
        switch (diagnostic.kind) {
          case DiagnosticKind157::EmptyEncounter:
          case DiagnosticKind157::EmptyWave:
          case DiagnosticKind157::UnknownEnemy:
          case DiagnosticKind157::UnknownSpawnPoint:
          case DiagnosticKind157::DuplicateWaveGroup:
          case DiagnosticKind157::InvalidCount:
          case DiagnosticKind157::InvalidDelay:
          case DiagnosticKind157::InvalidTrigger:
          case DiagnosticKind157::InvalidEncounterLimits:
          case DiagnosticKind157::ThreatBudgetExceeded:
          case DiagnosticKind157::WaveSizeExceeded:
          case DiagnosticKind157::CapacityExceeded:
            withheld_reason =
                diagnostic_kind_name157(diagnostic.kind);
            break;
          default:
            break;
        }
      } else {
        // A referenced enemy or spawn point
        // definition that is duplicated or
        // numerically invalid withholds every
        // encounter carrying it.
        bool referenced = false;
        for (const Wave157& wave : encounter->waves)
          for (const WaveGroup157& group : wave.groups)
            if (group.enemy_id == diagnostic.subject ||
                group.spawn_point_id == diagnostic.subject)
              referenced = true;
        if (!referenced) continue;
        switch (diagnostic.kind) {
          case DiagnosticKind157::DuplicateEnemyId:
          case DiagnosticKind157::DuplicateSpawnPointId:
          case DiagnosticKind157::InvalidThreat:
          case DiagnosticKind157::InvalidRadius:
          case DiagnosticKind157::InvalidFacing:
            withheld_reason =
                diagnostic_kind_name157(diagnostic.kind);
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
    evaluation.status = detail::err157(
        "EvaluationWithheld",
        "encounter=" + encounter_id +
            ":reason=" + withheld_reason);
    return evaluation;
  }
  evaluation.withheld = false;
  evaluation.status = "ok";
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct EnemyRow157 {
  std::string enemy_id;
  std::string name;
  std::string role;
  std::int64_t threat = 0;
  std::uint64_t carried_groups = 0;  // distinct rows
  std::int64_t authored_count = 0;   // positive counts
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<EnemyRow157> enemy_rows157(
    const State157& state) {
  const std::vector<Diagnostic157> diagnostics =
      diagnostics157(state);
  std::vector<EnemyRow157> rows;
  std::set<std::string> seen_encounters;
  std::map<std::string, std::uint64_t> carried;
  std::map<std::string, std::int64_t> authored;
  for (const Encounter157& encounter : state.encounters) {
    if (!seen_encounters.insert(encounter.id).second)
      continue;
    for (const Wave157& wave : encounter.waves)
      for (const WaveGroup157& group : wave.groups) {
        ++carried[group.enemy_id];
        if (group.count > 0)
          authored[group.enemy_id] += group.count;
      }
  }
  std::set<std::string> seen_enemies;
  for (std::size_t i = 0; i < state.enemies.size(); ++i) {
    const EnemyDef157& enemy = state.enemies[i];
    EnemyRow157 row;
    row.enemy_id = enemy.id;
    row.name = enemy.name;
    row.role = role_name157(enemy.role);
    row.threat = enemy.threat;
    const auto found = carried.find(enemy.id);
    row.carried_groups =
        found == carried.end() ? 0 : found->second;
    const auto counted = authored.find(enemy.id);
    row.authored_count =
        counted == authored.end() ? 0 : counted->second;
    row.status = "ok";
    for (const Diagnostic157& diagnostic : diagnostics) {
      if (diagnostic.subject == enemy.id &&
          diagnostic.index == i &&
          (diagnostic.kind ==
               DiagnosticKind157::DuplicateEnemyId ||
           diagnostic.kind ==
               DiagnosticKind157::EmptyEnemyName ||
           diagnostic.kind ==
               DiagnosticKind157::InvalidThreat)) {
        row.status =
            diagnostic_kind_name157(diagnostic.kind);
        break;
      }
    }
    if (!seen_enemies.insert(enemy.id).second &&
        row.status == "ok")
      row.status = "DuplicateEnemyId";
    rows.push_back(row);
  }
  return rows;
}

struct SpawnPointRow157 {
  std::string spawn_point_id;
  std::string name;
  std::int64_t x_mm = 0;
  std::int64_t y_mm = 0;
  std::int64_t z_mm = 0;
  std::int64_t radius_mm = 0;
  std::int64_t yaw_millideg = 0;
  std::uint64_t referenced_groups = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<SpawnPointRow157> spawn_point_rows157(
    const State157& state) {
  const std::vector<Diagnostic157> diagnostics =
      diagnostics157(state);
  std::vector<SpawnPointRow157> rows;
  std::set<std::string> seen_encounters;
  std::map<std::string, std::uint64_t> referenced;
  for (const Encounter157& encounter : state.encounters) {
    if (!seen_encounters.insert(encounter.id).second)
      continue;
    for (const Wave157& wave : encounter.waves)
      for (const WaveGroup157& group : wave.groups)
        ++referenced[group.spawn_point_id];
  }
  std::set<std::string> seen_spawns;
  for (std::size_t i = 0; i < state.spawn_points.size();
       ++i) {
    const SpawnPoint157& point = state.spawn_points[i];
    SpawnPointRow157 row;
    row.spawn_point_id = point.id;
    row.name = point.name;
    row.x_mm = point.x_mm;
    row.y_mm = point.y_mm;
    row.z_mm = point.z_mm;
    row.radius_mm = point.radius_mm;
    row.yaw_millideg = point.yaw_millideg;
    const auto found = referenced.find(point.id);
    row.referenced_groups =
        found == referenced.end() ? 0 : found->second;
    row.status = "ok";
    for (const Diagnostic157& diagnostic : diagnostics) {
      if (diagnostic.subject == point.id &&
          diagnostic.index == i &&
          (diagnostic.kind ==
               DiagnosticKind157::DuplicateSpawnPointId ||
           diagnostic.kind ==
               DiagnosticKind157::EmptySpawnPointName ||
           diagnostic.kind ==
               DiagnosticKind157::InvalidRadius ||
           diagnostic.kind ==
               DiagnosticKind157::InvalidFacing)) {
        row.status =
            diagnostic_kind_name157(diagnostic.kind);
        break;
      }
    }
    if (!seen_spawns.insert(point.id).second &&
        row.status == "ok")
      row.status = "DuplicateSpawnPointId";
    rows.push_back(row);
  }
  return rows;
}

struct GroupRow157 {
  std::string encounter_id;
  std::size_t wave_index = 0;
  std::size_t group_index = 0;
  std::string enemy_id;
  std::string enemy_name;  // empty when unknown
  std::int64_t count = 0;
  std::string spawn_point_id;
  std::int64_t delay_ms = 0;
  std::string trigger;
  std::uint32_t trigger_threshold = 0;
  std::int64_t group_threat = 0;  // known only
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<GroupRow157> group_rows157(
    const State157& state) {
  const std::vector<Diagnostic157> diagnostics =
      diagnostics157(state);
  std::vector<GroupRow157> rows;
  std::set<std::string> seen_encounters;
  for (std::size_t i = 0; i < state.encounters.size();
       ++i) {
    const Encounter157& encounter = state.encounters[i];
    const bool duplicate_encounter =
        !seen_encounters.insert(encounter.id).second;
    for (std::size_t w = 0; w < encounter.waves.size();
         ++w) {
      const Wave157& wave = encounter.waves[w];
      for (std::size_t g = 0; g < wave.groups.size();
           ++g) {
        const WaveGroup157& group = wave.groups[g];
        const EnemyDef157* enemy =
            state.find_enemy(group.enemy_id);
        GroupRow157 row;
        row.encounter_id = encounter.id;
        row.wave_index = w;
        row.group_index = g;
        row.enemy_id = group.enemy_id;
        row.count = group.count;
        row.spawn_point_id = group.spawn_point_id;
        row.delay_ms = wave.delay_ms;
        row.trigger = trigger_name157(wave.trigger);
        row.trigger_threshold = wave.trigger_threshold;
        if (enemy != nullptr) {
          row.enemy_name = enemy->name;
          if (enemy->threat >= 0 && group.count > 0)
            row.group_threat = enemy->threat * group.count;
        }
        row.status = "ok";
        for (const Diagnostic157& diagnostic :
             diagnostics) {
          if (diagnostic.index != i ||
              diagnostic.subject != encounter.id ||
              diagnostic.sub_index != w ||
              diagnostic.group_index != g)
            continue;
          if (diagnostic.kind ==
                  DiagnosticKind157::UnknownEnemy ||
              diagnostic.kind ==
                  DiagnosticKind157::UnknownSpawnPoint ||
              diagnostic.kind ==
                  DiagnosticKind157::DuplicateWaveGroup ||
              diagnostic.kind ==
                  DiagnosticKind157::InvalidCount) {
            row.status =
                diagnostic_kind_name157(diagnostic.kind);
            break;
          }
        }
        if (duplicate_encounter && row.status == "ok")
          row.status = "DuplicateEncounterId";
        rows.push_back(row);
      }
    }
  }
  return rows;
}

struct Summary157 {
  std::size_t enemy_count = 0;
  std::size_t distinct_enemy_count = 0;
  std::size_t spawn_point_count = 0;
  std::size_t distinct_spawn_point_count = 0;
  std::size_t encounter_count = 0;
  std::size_t distinct_encounter_count = 0;
  std::size_t wave_count = 0;   // distinct encounters
  std::size_t group_count = 0;  // distinct encounters
  std::int64_t total_enemies = 0;
  std::int64_t total_threat = 0;  // known groups
  std::int64_t longest_delay_ms = 0;
  std::size_t withheld_encounter_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t definition_count = 0;
  std::size_t wave_diagnostic_count = 0;
  std::size_t reference_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary157 summary157(const State157& state) {
  Summary157 summary;
  summary.enemy_count = state.enemies.size();
  summary.spawn_point_count = state.spawn_points.size();
  summary.encounter_count = state.encounters.size();
  std::set<std::string> seen_enemies;
  for (const EnemyDef157& enemy : state.enemies)
    if (seen_enemies.insert(enemy.id).second)
      ++summary.distinct_enemy_count;
  std::set<std::string> seen_spawns;
  for (const SpawnPoint157& point : state.spawn_points)
    if (seen_spawns.insert(point.id).second)
      ++summary.distinct_spawn_point_count;
  std::set<std::string> seen_encounters;
  for (const Encounter157& encounter : state.encounters) {
    if (!seen_encounters.insert(encounter.id).second)
      continue;
    ++summary.distinct_encounter_count;
    summary.wave_count += encounter.waves.size();
    for (const Wave157& wave : encounter.waves)
      summary.group_count += wave.groups.size();
    summary.total_enemies +=
        detail::encounter_enemy_count157(encounter);
    summary.total_threat +=
        detail::known_threat157(state, encounter);
    summary.longest_delay_ms =
        std::max(summary.longest_delay_ms,
                 detail::longest_delay157(encounter));
    if (evaluate_encounter157(state, encounter.id)
            .withheld)
      ++summary.withheld_encounter_count;
  }
  const std::vector<Diagnostic157> diagnostics =
      diagnostics157(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic157& diagnostic : diagnostics) {
    switch (diagnostic.kind) {
      case DiagnosticKind157::EmptyEnemyName:
      case DiagnosticKind157::EmptySpawnPointName:
      case DiagnosticKind157::EmptyEncounterName:
      case DiagnosticKind157::InvalidThreat:
      case DiagnosticKind157::InvalidRadius:
      case DiagnosticKind157::InvalidFacing:
      case DiagnosticKind157::InvalidEncounterLimits:
        ++summary.definition_count;
        break;
      case DiagnosticKind157::EmptyEncounter:
      case DiagnosticKind157::EmptyWave:
      case DiagnosticKind157::InvalidDelay:
      case DiagnosticKind157::InvalidTrigger:
        ++summary.wave_diagnostic_count;
        break;
      case DiagnosticKind157::UnknownEnemy:
      case DiagnosticKind157::UnknownSpawnPoint:
      case DiagnosticKind157::DuplicateWaveGroup:
      case DiagnosticKind157::InvalidCount:
        ++summary.reference_count;
        break;
      case DiagnosticKind157::ThreatBudgetExceeded:
      case DiagnosticKind157::WaveSizeExceeded:
      case DiagnosticKind157::CapacityExceeded:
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
// Four enemy definitions, three spawn points,
// three encounter rows / two distinct, exactly
// five diagnostics: tide_surge references an
// unknown mystery_beast, carries a dock_rat
// group with count zero, holds an empty second
// wave, and sends its third wave to an unknown
// missing_point spawn point; a duplicate
// harbor_ambush row stands last. harbor_ambush
// itself is clean (9 enemies, known threat 36 of
// 40, longest delay 6000 ms) but its total is
// withheld by name while the duplicate row
// stands. Healing removes the unknown group,
// authors count one, fills the empty wave with a
// disclosed placeholder group, reassigns the
// unknown spawn point to gate_a and drops the
// duplicate: summary ok, two encounters, five
// waves, seven groups, 14 enemies, known threat
// 55.
inline State157 make_demo_state157() {
  State157 state;
  state.capacity = 64;
  state.max_spawn_points = 64;
  state.max_encounters = 32;
  state.max_waves_per_encounter = 32;
  state.max_groups_per_wave = 64;
  state.enemies.push_back(make_enemy157(
      "dock_rat", "Dock rat", Role157::Melee, 2));
  state.enemies.push_back(make_enemy157(
      "net_caster", "Net caster", Role157::Caster, 5));
  state.enemies.push_back(make_enemy157(
      "crate_brute", "Crate brute", Role157::Brute, 12));
  state.enemies.push_back(make_enemy157(
      "gull_scout", "Gull scout", Role157::Flyer, 3));

  state.spawn_points.push_back(make_spawn_point157(
      "gate_a", "Gate A", 0, 0, 0, 3000, 90000));
  state.spawn_points.push_back(make_spawn_point157(
      "dock_edge", "Dock edge", 12000, 500, -4000, 2500,
      180000));
  state.spawn_points.push_back(make_spawn_point157(
      "roof_perch", "Roof perch", -6000, 4500, 2000,
      1500, 270000));

  Encounter157 harbor = make_encounter157(
      "harbor_ambush", "Harbor ambush", 40, 8);
  Wave157 harbor_first =
      make_wave157(0, Trigger157::Immediate, 0);
  harbor_first.groups.push_back(
      make_group157("dock_rat", 4, "gate_a"));
  harbor_first.groups.push_back(
      make_group157("gull_scout", 2, "roof_perch"));
  Wave157 harbor_second =
      make_wave157(6000, Trigger157::PreviousCleared, 0);
  harbor_second.groups.push_back(
      make_group157("net_caster", 2, "dock_edge"));
  harbor_second.groups.push_back(
      make_group157("crate_brute", 1, "gate_a"));
  harbor.waves.push_back(harbor_first);
  harbor.waves.push_back(harbor_second);

  Encounter157 tide =
      make_encounter157("tide_surge", "Tide surge", 30, 6);
  Wave157 tide_first =
      make_wave157(0, Trigger157::Immediate, 0);
  tide_first.groups.push_back(
      make_group157("mystery_beast", 2, "gate_a"));
  tide_first.groups.push_back(
      make_group157("dock_rat", 0, "dock_edge"));
  Wave157 tide_second =
      make_wave157(3000, Trigger157::Timer, 0);
  Wave157 tide_third =
      make_wave157(4000, Trigger157::BossHealth, 50);
  tide_third.groups.push_back(
      make_group157("net_caster", 3, "missing_point"));
  tide.waves.push_back(tide_first);
  tide.waves.push_back(tide_second);
  tide.waves.push_back(tide_third);

  state.encounters.push_back(harbor);
  state.encounters.push_back(tide);
  state.encounters.push_back(harbor);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte157(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text157(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (safe_byte157(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text157(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte157(static_cast<unsigned char>(c)))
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
    if (safe_byte157(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines157(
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
inline std::vector<std::string> split_fields157(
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
inline bool field_value157(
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
inline bool parse_u64_157(const std::string& text,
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
inline bool parse_i64_157(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_157(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag157(const std::string& text,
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
inline std::string malformed157(const std::string& where) {
  return err157("Malformed", where);
}
inline bool role_from157(const std::string& name,
                         Role157* out) {
  if (name == "melee") {
    *out = Role157::Melee;
    return true;
  }
  if (name == "ranged") {
    *out = Role157::Ranged;
    return true;
  }
  if (name == "caster") {
    *out = Role157::Caster;
    return true;
  }
  if (name == "brute") {
    *out = Role157::Brute;
    return true;
  }
  if (name == "flyer") {
    *out = Role157::Flyer;
    return true;
  }
  if (name == "support") {
    *out = Role157::Support;
    return true;
  }
  return false;
}
inline bool trigger_from157(const std::string& name,
                            Trigger157* out) {
  if (name == "immediate") {
    *out = Trigger157::Immediate;
    return true;
  }
  if (name == "previous_cleared") {
    *out = Trigger157::PreviousCleared;
    return true;
  }
  if (name == "timer") {
    *out = Trigger157::Timer;
    return true;
  }
  if (name == "trigger_volume") {
    *out = Trigger157::TriggerVolume;
    return true;
  }
  if (name == "boss_health") {
    *out = Trigger157::BossHealth;
    return true;
  }
  return false;
}
}  // namespace detail

inline std::string serialize157(const State157& state) {
  std::string out = "weftforge-encounter157 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_spawn_points=" +
         std::to_string(state.max_spawn_points);
  out += " max_encounters=" +
         std::to_string(state.max_encounters);
  out += " max_waves_per_encounter=" +
         std::to_string(state.max_waves_per_encounter);
  out += " max_groups_per_wave=" +
         std::to_string(state.max_groups_per_wave);
  out += "\n";
  out += "enemies count=" +
         std::to_string(state.enemies.size()) + "\n";
  for (const EnemyDef157& enemy : state.enemies) {
    out += "enemy id=" + enemy.id;
    out += " name=" + detail::encode_text157(enemy.name);
    out += " role=";
    out += role_name157(enemy.role);
    out += " threat=" + std::to_string(enemy.threat);
    out += "\n";
  }
  out += "spawn_points count=" +
         std::to_string(state.spawn_points.size()) + "\n";
  for (const SpawnPoint157& point : state.spawn_points) {
    out += "spawn_point id=" + point.id;
    out += " name=" + detail::encode_text157(point.name);
    out += " x_mm=" + std::to_string(point.x_mm);
    out += " y_mm=" + std::to_string(point.y_mm);
    out += " z_mm=" + std::to_string(point.z_mm);
    out += " radius_mm=" + std::to_string(point.radius_mm);
    out += " yaw_millideg=" +
           std::to_string(point.yaw_millideg);
    out += "\n";
  }
  out += "encounters count=" +
         std::to_string(state.encounters.size()) + "\n";
  for (const Encounter157& encounter : state.encounters) {
    out += "encounter id=" + encounter.id;
    out += " name=" +
           detail::encode_text157(encounter.name);
    out += " threat_budget=" +
           std::to_string(encounter.threat_budget);
    out += " alive_cap=" +
           std::to_string(encounter.alive_cap);
    out += " waves=" +
           std::to_string(encounter.waves.size());
    out += "\n";
    for (const Wave157& wave : encounter.waves) {
      out += "wave delay_ms=" +
             std::to_string(wave.delay_ms);
      out += " trigger=";
      out += trigger_name157(wave.trigger);
      out += " trigger_threshold=" +
             std::to_string(wave.trigger_threshold);
      out += " groups=" +
             std::to_string(wave.groups.size());
      out += "\n";
      for (const WaveGroup157& group : wave.groups) {
        out += "group enemy=" + group.enemy_id;
        out += " count=" + std::to_string(group.count);
        out += " spawn_point=" + group.spawn_point_id;
        out += "\n";
      }
    }
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, unknown enemies or
// spawn points, empty waves, invalid counts)
// round-trip as diagnostics.
inline std::string deserialize157(const std::string& text,
                                  State157* target) {
  if (target == nullptr)
    return detail::err157("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines157(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-encounter157 1")
    return detail::malformed157("header");
  State157 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields157(next());
    std::string authored;
    std::string capacity;
    std::string max_spawns;
    std::string max_encounters;
    std::string max_waves;
    std::string max_groups;
    if (fields.size() != 7 || fields[0] != "settings" ||
        !detail::field_value157(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value157(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value157(fields, 3,
                                "max_spawn_points",
                                &max_spawns) ||
        !detail::field_value157(fields, 4, "max_encounters",
                                &max_encounters) ||
        !detail::field_value157(
            fields, 5, "max_waves_per_encounter",
            &max_waves) ||
        !detail::field_value157(fields, 6,
                                "max_groups_per_wave",
                                &max_groups))
      return detail::malformed157("settings");
    bool authored_only = false;
    if (!detail::parse_flag157(authored, &authored_only))
      return detail::malformed157("settings_authored_only");
    if (!authored_only)
      return detail::err157("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_157(capacity, &parsed) ||
        parsed > kMaxEnemies157)
      return detail::malformed157("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_157(max_spawns, &parsed) ||
        parsed > kMaxSpawnPoints157)
      return detail::malformed157(
          "settings_max_spawn_points");
    candidate.max_spawn_points =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_157(max_encounters, &parsed) ||
        parsed > kMaxEncounters157)
      return detail::malformed157(
          "settings_max_encounters");
    candidate.max_encounters =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_157(max_waves, &parsed) ||
        parsed > kMaxWavesPerEncounter157)
      return detail::malformed157("settings_max_waves");
    candidate.max_waves_per_encounter =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_157(max_groups, &parsed) ||
        parsed > kMaxGroupsPerWave157)
      return detail::malformed157("settings_max_groups");
    candidate.max_groups_per_wave =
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
      return detail::malformed157(
          std::string(where) + "_count_line");
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_157(line.substr(head.size()),
                               &parsed))
      return detail::malformed157(
          std::string(where) + "_count_number");
    if (parsed > cap)
      return detail::malformed157(
          std::string(where) + "_count_range");
    *count = static_cast<std::size_t>(parsed);
    return "";
  };
  std::size_t enemy_count = 0;
  {
    const std::string error = count_line(
        "enemies count=", kMaxEnemies157, "enemies",
        &enemy_count);
    if (!error.empty()) return error;
  }
  for (std::size_t i = 0; i < enemy_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields157(next());
    if (fields.size() != 5 || fields[0] != "enemy")
      return detail::malformed157("enemy_shape");
    EnemyDef157 enemy;
    std::string value;
    if (!detail::field_value157(fields, 1, "id", &enemy.id))
      return detail::malformed157("enemy_id_field");
    if (!detail::field_value157(fields, 2, "name", &value) ||
        !detail::decode_text157(value, &enemy.name))
      return detail::malformed157("enemy_name_escape");
    if (!detail::field_value157(fields, 3, "role",
                                &value) ||
        !detail::role_from157(value, &enemy.role))
      return detail::malformed157("enemy_role");
    if (!detail::field_value157(fields, 4, "threat",
                                &value) ||
        !detail::parse_i64_157(value, &enemy.threat))
      return detail::malformed157("enemy_threat");
    candidate.enemies.push_back(enemy);
  }
  std::size_t spawn_count = 0;
  {
    const std::string error = count_line(
        "spawn_points count=", kMaxSpawnPoints157,
        "spawn_points", &spawn_count);
    if (!error.empty()) return error;
  }
  for (std::size_t i = 0; i < spawn_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields157(next());
    if (fields.size() != 8 || fields[0] != "spawn_point")
      return detail::malformed157("spawn_point_shape");
    SpawnPoint157 point;
    std::string value;
    if (!detail::field_value157(fields, 1, "id", &point.id))
      return detail::malformed157("spawn_point_id_field");
    if (!detail::field_value157(fields, 2, "name", &value) ||
        !detail::decode_text157(value, &point.name))
      return detail::malformed157(
          "spawn_point_name_escape");
    if (!detail::field_value157(fields, 3, "x_mm", &value) ||
        !detail::parse_i64_157(value, &point.x_mm))
      return detail::malformed157("spawn_point_x_mm");
    if (!detail::field_value157(fields, 4, "y_mm", &value) ||
        !detail::parse_i64_157(value, &point.y_mm))
      return detail::malformed157("spawn_point_y_mm");
    if (!detail::field_value157(fields, 5, "z_mm", &value) ||
        !detail::parse_i64_157(value, &point.z_mm))
      return detail::malformed157("spawn_point_z_mm");
    if (!detail::field_value157(fields, 6, "radius_mm",
                                &value) ||
        !detail::parse_i64_157(value, &point.radius_mm))
      return detail::malformed157("spawn_point_radius_mm");
    if (!detail::field_value157(fields, 7, "yaw_millideg",
                                &value) ||
        !detail::parse_i64_157(value, &point.yaw_millideg))
      return detail::malformed157(
          "spawn_point_yaw_millideg");
    candidate.spawn_points.push_back(point);
  }
  std::size_t encounter_count = 0;
  {
    const std::string error = count_line(
        "encounters count=", kMaxEncounters157,
        "encounters", &encounter_count);
    if (!error.empty()) return error;
  }
  for (std::size_t i = 0; i < encounter_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields157(next());
    if (fields.size() != 6 || fields[0] != "encounter")
      return detail::malformed157("encounter_shape");
    Encounter157 encounter;
    std::string value;
    if (!detail::field_value157(fields, 1, "id",
                                &encounter.id))
      return detail::malformed157("encounter_id_field");
    if (!detail::field_value157(fields, 2, "name", &value) ||
        !detail::decode_text157(value, &encounter.name))
      return detail::malformed157("encounter_name_escape");
    if (!detail::field_value157(fields, 3, "threat_budget",
                                &value) ||
        !detail::parse_i64_157(value,
                               &encounter.threat_budget))
      return detail::malformed157(
          "encounter_threat_budget");
    std::uint64_t parsed = 0;
    if (!detail::field_value157(fields, 4, "alive_cap",
                                &value) ||
        !detail::parse_u64_157(value, &parsed) ||
        parsed > kMaxAliveCap157)
      return detail::malformed157("encounter_alive_cap");
    encounter.alive_cap = static_cast<std::size_t>(parsed);
    std::uint64_t wave_count = 0;
    if (!detail::field_value157(fields, 5, "waves",
                                &value) ||
        !detail::parse_u64_157(value, &wave_count) ||
        wave_count > kMaxWavesPerEncounter157)
      return detail::malformed157("encounter_waves_count");
    for (std::uint64_t w = 0; w < wave_count; ++w) {
      const std::vector<std::string> wave_fields =
          detail::split_fields157(next());
      if (wave_fields.size() != 5 ||
          wave_fields[0] != "wave")
        return detail::malformed157("wave_shape");
      Wave157 wave;
      if (!detail::field_value157(wave_fields, 1,
                                  "delay_ms", &value) ||
          !detail::parse_i64_157(value, &wave.delay_ms))
        return detail::malformed157("wave_delay_ms");
      if (!detail::field_value157(wave_fields, 2, "trigger",
                                  &value) ||
          !detail::trigger_from157(value, &wave.trigger))
        return detail::malformed157("wave_trigger");
      if (!detail::field_value157(
              wave_fields, 3, "trigger_threshold", &value) ||
          !detail::parse_u64_157(value, &parsed) ||
          parsed > kMaxTriggerThreshold157)
        return detail::malformed157(
            "wave_trigger_threshold");
      wave.trigger_threshold =
          static_cast<std::uint32_t>(parsed);
      std::uint64_t group_count = 0;
      if (!detail::field_value157(wave_fields, 4, "groups",
                                  &value) ||
          !detail::parse_u64_157(value, &group_count) ||
          group_count > kMaxGroupsPerWave157)
        return detail::malformed157("wave_groups_count");
      for (std::uint64_t g = 0; g < group_count; ++g) {
        const std::vector<std::string> group_fields =
            detail::split_fields157(next());
        if (group_fields.size() != 4 ||
            group_fields[0] != "group")
          return detail::malformed157("group_shape");
        WaveGroup157 group;
        if (!detail::field_value157(group_fields, 1,
                                    "enemy",
                                    &group.enemy_id))
          return detail::malformed157("group_enemy_field");
        if (!detail::field_value157(group_fields, 2,
                                    "count", &value) ||
            !detail::parse_i64_157(value, &group.count))
          return detail::malformed157("group_count");
        if (!detail::field_value157(group_fields, 3,
                                    "spawn_point",
                                    &group.spawn_point_id))
          return detail::malformed157(
              "group_spawn_point_field");
        wave.groups.push_back(group);
      }
      encounter.waves.push_back(wave);
    }
    candidate.encounters.push_back(encounter);
  }
  if (next() != "end")
    return detail::malformed157("missing_end");
  if (at != lines.size())
    return detail::malformed157("trailing");
  const std::string error = validate_state157(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity157(
    const Diagnostic157& diagnostic) {
  return std::string(
             diagnostic_kind_name157(diagnostic.kind)) +
         "|" + diagnostic.subject + "|" +
         diagnostic.reference;
}
inline std::string commit157(State157* state,
                             State157 candidate) {
  const std::string error = validate_state157(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic157& diagnostic :
       diagnostics157(*state))
    ++before[diagnostic_identity157(diagnostic)];
  for (const Diagnostic157& diagnostic :
       diagnostics157(candidate)) {
    const std::string identity =
        diagnostic_identity157(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err157("EditCreatesDiagnostic",
                    diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline EnemyDef157* mutable_enemy157(State157* state,
                                     const std::string& id) {
  for (EnemyDef157& enemy : state->enemies)
    if (enemy.id == id) return &enemy;
  return nullptr;
}
inline SpawnPoint157* mutable_spawn_point157(
    State157* state, const std::string& id) {
  for (SpawnPoint157& point : state->spawn_points)
    if (point.id == id) return &point;
  return nullptr;
}
inline Encounter157* mutable_encounter157(
    State157* state, const std::string& id) {
  for (Encounter157& encounter : state->encounters)
    if (encounter.id == id) return &encounter;
  return nullptr;
}
inline std::string enemy_unknown157(const std::string& id) {
  return err157("EnemyUnknown", "enemy=" + id);
}
inline std::string spawn_point_unknown157(
    const std::string& id) {
  return err157("SpawnPointUnknown",
                "spawn_point=" + id);
}
inline std::string encounter_unknown157(
    const std::string& id) {
  return err157("EncounterUnknown", "encounter=" + id);
}
inline std::string wave_unknown157(
    const std::string& encounter_id, std::size_t wave) {
  return err157("WaveUnknown",
                "encounter=" + encounter_id + ":wave=" +
                    std::to_string(wave));
}
inline std::string group_unknown157(
    const std::string& encounter_id, std::size_t wave,
    std::size_t group) {
  return err157("GroupUnknown",
                "encounter=" + encounter_id + ":wave=" +
                    std::to_string(wave) + ":group=" +
                    std::to_string(group));
}
// First authored enemy / spawn point id, or a
// disclosed placeholder definition authored on
// the spot (authored limits raised to fit, also
// disclosed through the returned note).
inline std::string ensure_enemy157(State157* candidate,
                                   std::string* note) {
  if (!candidate->enemies.empty())
    return candidate->enemies.front().id;
  std::string id = "placeholder_enemy";
  candidate->enemies.push_back(make_enemy157(
      id, "Placeholder enemy", Role157::Melee, 0));
  if (candidate->enemies.size() > candidate->capacity)
    candidate->capacity = candidate->enemies.size();
  *note += " (authored placeholder enemy " + id +
           " threat 0, disclosed placeholder)";
  return id;
}
inline std::string ensure_spawn_point157(
    State157* candidate, std::string* note) {
  if (!candidate->spawn_points.empty())
    return candidate->spawn_points.front().id;
  std::string id = "placeholder_spawn";
  candidate->spawn_points.push_back(make_spawn_point157(
      id, "Placeholder spawn", 0, 0, 0, 0, 0));
  if (candidate->spawn_points.size() >
      candidate->max_spawn_points)
    candidate->max_spawn_points =
        candidate->spawn_points.size();
  *note += " (authored placeholder spawn point " + id +
           " at origin radius 0, disclosed placeholder)";
  return id;
}
}  // namespace detail

inline std::string add_enemy157(State157* state,
                                const EnemyDef157& enemy) {
  if (state == nullptr)
    return detail::err157("NullTarget", "add_enemy");
  State157 candidate = *state;
  candidate.enemies.push_back(enemy);
  return detail::commit157(state, std::move(candidate));
}

inline std::string remove_enemy157(State157* state,
                                   const std::string& id) {
  if (state == nullptr)
    return detail::err157("NullTarget", "remove_enemy");
  if (state->find_enemy(id) == nullptr)
    return detail::enemy_unknown157(id);
  State157 candidate = *state;
  candidate.enemies.erase(
      std::remove_if(candidate.enemies.begin(),
                     candidate.enemies.end(),
                     [&id](const EnemyDef157& enemy) {
                       return enemy.id == id;
                     }),
      candidate.enemies.end());
  return detail::commit157(state, std::move(candidate));
}

inline std::string rename_enemy_id157(
    State157* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err157("NullTarget", "rename_enemy_id");
  if (state->find_enemy(id) == nullptr)
    return detail::enemy_unknown157(id);
  State157 candidate = *state;
  for (EnemyDef157& enemy : candidate.enemies)
    if (enemy.id == id) enemy.id = new_id;
  for (Encounter157& encounter : candidate.encounters)
    for (Wave157& wave : encounter.waves)
      for (WaveGroup157& group : wave.groups)
        if (group.enemy_id == id) group.enemy_id = new_id;
  return detail::commit157(state, std::move(candidate));
}

inline std::string set_enemy_name157(
    State157* state, const std::string& id,
    const std::string& name) {
  if (state == nullptr)
    return detail::err157("NullTarget", "set_enemy_name");
  if (state->find_enemy(id) == nullptr)
    return detail::enemy_unknown157(id);
  State157 candidate = *state;
  detail::mutable_enemy157(&candidate, id)->name = name;
  return detail::commit157(state, std::move(candidate));
}

inline std::string set_enemy_role157(State157* state,
                                     const std::string& id,
                                     Role157 role) {
  if (state == nullptr)
    return detail::err157("NullTarget", "set_enemy_role");
  if (state->find_enemy(id) == nullptr)
    return detail::enemy_unknown157(id);
  State157 candidate = *state;
  detail::mutable_enemy157(&candidate, id)->role = role;
  return detail::commit157(state, std::move(candidate));
}

inline std::string set_enemy_threat157(
    State157* state, const std::string& id,
    std::int64_t threat) {
  if (state == nullptr)
    return detail::err157("NullTarget", "set_enemy_threat");
  if (state->find_enemy(id) == nullptr)
    return detail::enemy_unknown157(id);
  State157 candidate = *state;
  detail::mutable_enemy157(&candidate, id)->threat = threat;
  return detail::commit157(state, std::move(candidate));
}

inline std::string add_spawn_point157(
    State157* state, const SpawnPoint157& point) {
  if (state == nullptr)
    return detail::err157("NullTarget", "add_spawn_point");
  State157 candidate = *state;
  candidate.spawn_points.push_back(point);
  return detail::commit157(state, std::move(candidate));
}

inline std::string remove_spawn_point157(
    State157* state, const std::string& id) {
  if (state == nullptr)
    return detail::err157("NullTarget",
                          "remove_spawn_point");
  if (state->find_spawn_point(id) == nullptr)
    return detail::spawn_point_unknown157(id);
  State157 candidate = *state;
  candidate.spawn_points.erase(
      std::remove_if(candidate.spawn_points.begin(),
                     candidate.spawn_points.end(),
                     [&id](const SpawnPoint157& point) {
                       return point.id == id;
                     }),
      candidate.spawn_points.end());
  return detail::commit157(state, std::move(candidate));
}

inline std::string rename_spawn_point_id157(
    State157* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err157("NullTarget",
                          "rename_spawn_point_id");
  if (state->find_spawn_point(id) == nullptr)
    return detail::spawn_point_unknown157(id);
  State157 candidate = *state;
  for (SpawnPoint157& point : candidate.spawn_points)
    if (point.id == id) point.id = new_id;
  for (Encounter157& encounter : candidate.encounters)
    for (Wave157& wave : encounter.waves)
      for (WaveGroup157& group : wave.groups)
        if (group.spawn_point_id == id)
          group.spawn_point_id = new_id;
  return detail::commit157(state, std::move(candidate));
}

inline std::string set_spawn_point_name157(
    State157* state, const std::string& id,
    const std::string& name) {
  if (state == nullptr)
    return detail::err157("NullTarget",
                          "set_spawn_point_name");
  if (state->find_spawn_point(id) == nullptr)
    return detail::spawn_point_unknown157(id);
  State157 candidate = *state;
  detail::mutable_spawn_point157(&candidate, id)->name =
      name;
  return detail::commit157(state, std::move(candidate));
}

inline std::string set_spawn_point_position157(
    State157* state, const std::string& id,
    std::int64_t x_mm, std::int64_t y_mm,
    std::int64_t z_mm) {
  if (state == nullptr)
    return detail::err157("NullTarget",
                          "set_spawn_point_position");
  if (state->find_spawn_point(id) == nullptr)
    return detail::spawn_point_unknown157(id);
  State157 candidate = *state;
  SpawnPoint157* point =
      detail::mutable_spawn_point157(&candidate, id);
  point->x_mm = x_mm;
  point->y_mm = y_mm;
  point->z_mm = z_mm;
  return detail::commit157(state, std::move(candidate));
}

inline std::string set_spawn_point_radius157(
    State157* state, const std::string& id,
    std::int64_t radius_mm) {
  if (state == nullptr)
    return detail::err157("NullTarget",
                          "set_spawn_point_radius");
  if (state->find_spawn_point(id) == nullptr)
    return detail::spawn_point_unknown157(id);
  State157 candidate = *state;
  detail::mutable_spawn_point157(&candidate, id)
      ->radius_mm = radius_mm;
  return detail::commit157(state, std::move(candidate));
}

inline std::string set_spawn_point_facing157(
    State157* state, const std::string& id,
    std::int64_t yaw_millideg) {
  if (state == nullptr)
    return detail::err157("NullTarget",
                          "set_spawn_point_facing");
  if (state->find_spawn_point(id) == nullptr)
    return detail::spawn_point_unknown157(id);
  State157 candidate = *state;
  detail::mutable_spawn_point157(&candidate, id)
      ->yaw_millideg = yaw_millideg;
  return detail::commit157(state, std::move(candidate));
}

inline std::string add_encounter157(
    State157* state, const Encounter157& encounter) {
  if (state == nullptr)
    return detail::err157("NullTarget", "add_encounter");
  State157 candidate = *state;
  candidate.encounters.push_back(encounter);
  return detail::commit157(state, std::move(candidate));
}

inline std::string remove_encounter157(
    State157* state, const std::string& id) {
  if (state == nullptr)
    return detail::err157("NullTarget", "remove_encounter");
  if (state->find_encounter(id) == nullptr)
    return detail::encounter_unknown157(id);
  State157 candidate = *state;
  candidate.encounters.erase(
      std::remove_if(candidate.encounters.begin(),
                     candidate.encounters.end(),
                     [&id](const Encounter157& encounter) {
                       return encounter.id == id;
                     }),
      candidate.encounters.end());
  return detail::commit157(state, std::move(candidate));
}

inline std::string rename_encounter_id157(
    State157* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err157("NullTarget",
                          "rename_encounter_id");
  if (state->find_encounter(id) == nullptr)
    return detail::encounter_unknown157(id);
  State157 candidate = *state;
  for (Encounter157& encounter : candidate.encounters)
    if (encounter.id == id) encounter.id = new_id;
  return detail::commit157(state, std::move(candidate));
}

inline std::string set_encounter_name157(
    State157* state, const std::string& id,
    const std::string& name) {
  if (state == nullptr)
    return detail::err157("NullTarget",
                          "set_encounter_name");
  if (state->find_encounter(id) == nullptr)
    return detail::encounter_unknown157(id);
  State157 candidate = *state;
  detail::mutable_encounter157(&candidate, id)->name =
      name;
  return detail::commit157(state, std::move(candidate));
}

inline std::string set_encounter_limits157(
    State157* state, const std::string& id,
    std::int64_t threat_budget, std::size_t alive_cap) {
  if (state == nullptr)
    return detail::err157("NullTarget",
                          "set_encounter_limits");
  if (state->find_encounter(id) == nullptr)
    return detail::encounter_unknown157(id);
  State157 candidate = *state;
  Encounter157* encounter =
      detail::mutable_encounter157(&candidate, id);
  encounter->threat_budget = threat_budget;
  encounter->alive_cap = alive_cap;
  return detail::commit157(state, std::move(candidate));
}

inline std::string add_wave157(State157* state,
                               const std::string& id,
                               const Wave157& wave) {
  if (state == nullptr)
    return detail::err157("NullTarget", "add_wave");
  if (state->find_encounter(id) == nullptr)
    return detail::encounter_unknown157(id);
  State157 candidate = *state;
  detail::mutable_encounter157(&candidate, id)
      ->waves.push_back(wave);
  return detail::commit157(state, std::move(candidate));
}

inline std::string remove_wave157(State157* state,
                                  const std::string& id,
                                  std::size_t wave_index) {
  if (state == nullptr)
    return detail::err157("NullTarget", "remove_wave");
  const Encounter157* encounter = state->find_encounter(id);
  if (encounter == nullptr)
    return detail::encounter_unknown157(id);
  if (wave_index >= encounter->waves.size())
    return detail::wave_unknown157(id, wave_index);
  State157 candidate = *state;
  Encounter157* edited =
      detail::mutable_encounter157(&candidate, id);
  edited->waves.erase(
      edited->waves.begin() +
      static_cast<std::ptrdiff_t>(wave_index));
  return detail::commit157(state, std::move(candidate));
}

inline std::string set_wave_delay157(
    State157* state, const std::string& id,
    std::size_t wave_index, std::int64_t delay_ms) {
  if (state == nullptr)
    return detail::err157("NullTarget", "set_wave_delay");
  const Encounter157* encounter = state->find_encounter(id);
  if (encounter == nullptr)
    return detail::encounter_unknown157(id);
  if (wave_index >= encounter->waves.size())
    return detail::wave_unknown157(id, wave_index);
  State157 candidate = *state;
  detail::mutable_encounter157(&candidate, id)
      ->waves[wave_index]
      .delay_ms = delay_ms;
  return detail::commit157(state, std::move(candidate));
}

inline std::string set_wave_trigger157(
    State157* state, const std::string& id,
    std::size_t wave_index, Trigger157 trigger,
    std::uint32_t trigger_threshold) {
  if (state == nullptr)
    return detail::err157("NullTarget", "set_wave_trigger");
  const Encounter157* encounter = state->find_encounter(id);
  if (encounter == nullptr)
    return detail::encounter_unknown157(id);
  if (wave_index >= encounter->waves.size())
    return detail::wave_unknown157(id, wave_index);
  State157 candidate = *state;
  Wave157& wave = detail::mutable_encounter157(&candidate,
                                               id)
                      ->waves[wave_index];
  wave.trigger = trigger;
  wave.trigger_threshold = trigger_threshold;
  return detail::commit157(state, std::move(candidate));
}

inline std::string swap_waves157(State157* state,
                                 const std::string& id,
                                 std::size_t first,
                                 std::size_t second) {
  if (state == nullptr)
    return detail::err157("NullTarget", "swap_waves");
  const Encounter157* encounter = state->find_encounter(id);
  if (encounter == nullptr)
    return detail::encounter_unknown157(id);
  if (first >= encounter->waves.size())
    return detail::wave_unknown157(id, first);
  if (second >= encounter->waves.size())
    return detail::wave_unknown157(id, second);
  State157 candidate = *state;
  Encounter157* edited =
      detail::mutable_encounter157(&candidate, id);
  std::swap(edited->waves[first], edited->waves[second]);
  return detail::commit157(state, std::move(candidate));
}

inline std::string add_group157(State157* state,
                                const std::string& id,
                                std::size_t wave_index,
                                const WaveGroup157& group) {
  if (state == nullptr)
    return detail::err157("NullTarget", "add_group");
  const Encounter157* encounter = state->find_encounter(id);
  if (encounter == nullptr)
    return detail::encounter_unknown157(id);
  if (wave_index >= encounter->waves.size())
    return detail::wave_unknown157(id, wave_index);
  State157 candidate = *state;
  detail::mutable_encounter157(&candidate, id)
      ->waves[wave_index]
      .groups.push_back(group);
  return detail::commit157(state, std::move(candidate));
}

inline std::string remove_group157(State157* state,
                                   const std::string& id,
                                   std::size_t wave_index,
                                   std::size_t group_index) {
  if (state == nullptr)
    return detail::err157("NullTarget", "remove_group");
  const Encounter157* encounter = state->find_encounter(id);
  if (encounter == nullptr)
    return detail::encounter_unknown157(id);
  if (wave_index >= encounter->waves.size())
    return detail::wave_unknown157(id, wave_index);
  if (group_index >=
      encounter->waves[wave_index].groups.size())
    return detail::group_unknown157(id, wave_index,
                                    group_index);
  State157 candidate = *state;
  Wave157& wave = detail::mutable_encounter157(&candidate,
                                               id)
                      ->waves[wave_index];
  wave.groups.erase(
      wave.groups.begin() +
      static_cast<std::ptrdiff_t>(group_index));
  return detail::commit157(state, std::move(candidate));
}

inline std::string set_group_enemy157(
    State157* state, const std::string& id,
    std::size_t wave_index, std::size_t group_index,
    const std::string& enemy_id) {
  if (state == nullptr)
    return detail::err157("NullTarget", "set_group_enemy");
  const Encounter157* encounter = state->find_encounter(id);
  if (encounter == nullptr)
    return detail::encounter_unknown157(id);
  if (wave_index >= encounter->waves.size())
    return detail::wave_unknown157(id, wave_index);
  if (group_index >=
      encounter->waves[wave_index].groups.size())
    return detail::group_unknown157(id, wave_index,
                                    group_index);
  State157 candidate = *state;
  detail::mutable_encounter157(&candidate, id)
      ->waves[wave_index]
      .groups[group_index]
      .enemy_id = enemy_id;
  return detail::commit157(state, std::move(candidate));
}

inline std::string set_group_count157(
    State157* state, const std::string& id,
    std::size_t wave_index, std::size_t group_index,
    std::int64_t count) {
  if (state == nullptr)
    return detail::err157("NullTarget", "set_group_count");
  const Encounter157* encounter = state->find_encounter(id);
  if (encounter == nullptr)
    return detail::encounter_unknown157(id);
  if (wave_index >= encounter->waves.size())
    return detail::wave_unknown157(id, wave_index);
  if (group_index >=
      encounter->waves[wave_index].groups.size())
    return detail::group_unknown157(id, wave_index,
                                    group_index);
  State157 candidate = *state;
  detail::mutable_encounter157(&candidate, id)
      ->waves[wave_index]
      .groups[group_index]
      .count = count;
  return detail::commit157(state, std::move(candidate));
}

inline std::string set_group_spawn_point157(
    State157* state, const std::string& id,
    std::size_t wave_index, std::size_t group_index,
    const std::string& spawn_point_id) {
  if (state == nullptr)
    return detail::err157("NullTarget",
                          "set_group_spawn_point");
  const Encounter157* encounter = state->find_encounter(id);
  if (encounter == nullptr)
    return detail::encounter_unknown157(id);
  if (wave_index >= encounter->waves.size())
    return detail::wave_unknown157(id, wave_index);
  if (group_index >=
      encounter->waves[wave_index].groups.size())
    return detail::group_unknown157(id, wave_index,
                                    group_index);
  State157 candidate = *state;
  detail::mutable_encounter157(&candidate, id)
      ->waves[wave_index]
      .groups[group_index]
      .spawn_point_id = spawn_point_id;
  return detail::commit157(state, std::move(candidate));
}

inline std::string swap_groups157(State157* state,
                                  const std::string& id,
                                  std::size_t wave_index,
                                  std::size_t first,
                                  std::size_t second) {
  if (state == nullptr)
    return detail::err157("NullTarget", "swap_groups");
  const Encounter157* encounter = state->find_encounter(id);
  if (encounter == nullptr)
    return detail::encounter_unknown157(id);
  if (wave_index >= encounter->waves.size())
    return detail::wave_unknown157(id, wave_index);
  const std::size_t groups =
      encounter->waves[wave_index].groups.size();
  if (first >= groups)
    return detail::group_unknown157(id, wave_index, first);
  if (second >= groups)
    return detail::group_unknown157(id, wave_index, second);
  State157 candidate = *state;
  Wave157& wave = detail::mutable_encounter157(&candidate,
                                               id)
                      ->waves[wave_index];
  std::swap(wave.groups[first], wave.groups[second]);
  return detail::commit157(state, std::move(candidate));
}

inline std::string set_capacity157(State157* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err157("NullTarget", "set_capacity");
  State157 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit157(state, std::move(candidate));
}

inline std::string set_limits157(
    State157* state, std::size_t capacity,
    std::size_t max_spawn_points,
    std::size_t max_encounters,
    std::size_t max_waves_per_encounter,
    std::size_t max_groups_per_wave) {
  if (state == nullptr)
    return detail::err157("NullTarget", "set_limits");
  State157 candidate = *state;
  candidate.capacity = capacity;
  candidate.max_spawn_points = max_spawn_points;
  candidate.max_encounters = max_encounters;
  candidate.max_waves_per_encounter =
      max_waves_per_encounter;
  candidate.max_groups_per_wave = max_groups_per_wave;
  return detail::commit157(state, std::move(candidate));
}

inline std::string load_demo157(State157* state) {
  if (state == nullptr)
    return detail::err157("NullTarget", "load_demo");
  State157 candidate = make_demo_state157();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear157(State157* state) {
  if (state == nullptr)
    return detail::err157("NullTarget", "clear");
  State157 candidate;
  candidate.capacity = state->capacity;
  candidate.max_spawn_points = state->max_spawn_points;
  candidate.max_encounters = state->max_encounters;
  candidate.max_waves_per_encounter =
      state->max_waves_per_encounter;
  candidate.max_groups_per_wave =
      state->max_groups_per_wave;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

// Heal the first diagnostic, one at a time. The
// heal must strictly reduce the diagnostic count
// or it is refused byte-identical. Placeholder
// names, counts, groups, limits and trims are
// authored and disclosed through the healed
// line: an unknown enemy group is removed when
// its wave keeps another group, otherwise
// reassigned to a known enemy; an unknown spawn
// point is reassigned to a known spawn point
// that does not duplicate a group; an empty
// wave or encounter gains a disclosed
// placeholder group; a threat-budget overrun
// trims group counts from the last groups
// backwards, never emptying a wave, and raises
// the authored budget only when trimming cannot
// fit it, disclosed.
inline std::string heal_first157(State157* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err157("NullTarget", "heal_first");
  const std::vector<Diagnostic157> diagnostics =
      diagnostics157(*state);
  if (diagnostics.empty())
    return detail::err157("NoDiagnostic", "heal_first");
  const Diagnostic157 first = diagnostics.front();
  State157 candidate = *state;
  std::string action;
  const auto enemy_at = [&candidate,
                         &first]() -> EnemyDef157* {
    if (first.index >= candidate.enemies.size())
      return nullptr;
    return &candidate.enemies[first.index];
  };
  const auto spawn_at = [&candidate,
                         &first]() -> SpawnPoint157* {
    if (first.index >= candidate.spawn_points.size())
      return nullptr;
    return &candidate.spawn_points[first.index];
  };
  const auto encounter_at = [&candidate,
                             &first]() -> Encounter157* {
    if (first.index >= candidate.encounters.size())
      return nullptr;
    return &candidate.encounters[first.index];
  };
  // A placeholder group that cannot create a
  // threat-budget or wave-size diagnostic: the
  // cheapest known enemy (or a disclosed
  // placeholder enemy at threat zero when even
  // that does not fit), count one, at the first
  // spawn point.
  const auto placeholder_group =
      [&candidate](Encounter157* encounter,
                   std::string* note) -> WaveGroup157 {
    std::string spawn_id =
        detail::ensure_spawn_point157(&candidate, note);
    const EnemyDef157* cheapest = nullptr;
    std::set<std::string> seen;
    for (const EnemyDef157& enemy : candidate.enemies) {
      if (!seen.insert(enemy.id).second) continue;
      if (enemy.threat < 0) continue;
      if (cheapest == nullptr ||
          enemy.threat < cheapest->threat)
        cheapest = &enemy;
    }
    std::string enemy_id;
    const std::int64_t known =
        detail::known_threat157(candidate, *encounter);
    if (cheapest != nullptr &&
        (encounter->threat_budget <= 0 ||
         known + cheapest->threat <=
             encounter->threat_budget)) {
      enemy_id = cheapest->id;
    } else if (candidate.enemies.empty()) {
      enemy_id = detail::ensure_enemy157(&candidate, note);
    } else {
      std::string id = "placeholder_enemy";
      for (int n = 2;
           candidate.find_enemy(id) != nullptr; ++n)
        id = "placeholder_enemy_" + std::to_string(n);
      candidate.enemies.push_back(make_enemy157(
          id, "Placeholder enemy", Role157::Melee, 0));
      if (candidate.enemies.size() > candidate.capacity)
        candidate.capacity = candidate.enemies.size();
      *note += " (authored placeholder enemy " + id +
               " threat 0, disclosed placeholder)";
      enemy_id = id;
    }
    if (encounter->alive_cap == 0) {
      encounter->alive_cap = 1;
      *note += " (raised authored alive cap to 1, "
               "disclosed)";
    }
    return make_group157(enemy_id, 1, spawn_id);
  };
  switch (first.kind) {
    case DiagnosticKind157::CapacityExceeded: {
      if (first.subject == "table") {
        candidate.capacity = candidate.enemies.size();
        action = "raised authored enemy capacity to " +
                 std::to_string(candidate.capacity);
      } else if (first.subject == "spawn_points") {
        candidate.max_spawn_points =
            candidate.spawn_points.size();
        action = "raised authored max spawn points to " +
                 std::to_string(candidate.max_spawn_points);
      } else if (first.subject == "encounters") {
        candidate.max_encounters =
            candidate.encounters.size();
        action = "raised authored max encounters to " +
                 std::to_string(candidate.max_encounters);
      } else {
        Encounter157* encounter = encounter_at();
        if (encounter == nullptr) break;
        if (first.reference == "waves") {
          candidate.max_waves_per_encounter =
              encounter->waves.size();
          action =
              "raised authored max waves per encounter "
              "to " +
              std::to_string(
                  candidate.max_waves_per_encounter);
        } else {
          if (first.sub_index >= encounter->waves.size())
            break;
          candidate.max_groups_per_wave =
              encounter->waves[first.sub_index]
                  .groups.size();
          action = "raised authored max groups per "
                   "wave to " +
                   std::to_string(
                       candidate.max_groups_per_wave);
        }
      }
      action += " (disclosed)";
      break;
    }
    case DiagnosticKind157::DuplicateEnemyId: {
      if (enemy_at() == nullptr) break;
      candidate.enemies.erase(
          candidate.enemies.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate enemy row " +
               first.subject + " (first row kept)";
      break;
    }
    case DiagnosticKind157::DuplicateSpawnPointId: {
      if (spawn_at() == nullptr) break;
      candidate.spawn_points.erase(
          candidate.spawn_points.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate spawn point row " +
               first.subject + " (first row kept)";
      break;
    }
    case DiagnosticKind157::DuplicateEncounterId: {
      if (encounter_at() == nullptr) break;
      candidate.encounters.erase(
          candidate.encounters.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate encounter row " +
               first.subject + " (first row kept)";
      break;
    }
    case DiagnosticKind157::EmptyEnemyName: {
      EnemyDef157* enemy = enemy_at();
      if (enemy == nullptr) break;
      enemy->name = enemy->id;
      action = "authored placeholder enemy name " +
               enemy->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind157::EmptySpawnPointName: {
      SpawnPoint157* point = spawn_at();
      if (point == nullptr) break;
      point->name = point->id;
      action = "authored placeholder spawn point name " +
               point->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind157::EmptyEncounterName: {
      Encounter157* encounter = encounter_at();
      if (encounter == nullptr) break;
      encounter->name = encounter->id;
      action = "authored placeholder encounter name " +
               encounter->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind157::InvalidThreat: {
      EnemyDef157* enemy = enemy_at();
      if (enemy == nullptr) break;
      enemy->threat = 0;
      action = "authored placeholder threat 0 for " +
               enemy->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind157::InvalidRadius: {
      SpawnPoint157* point = spawn_at();
      if (point == nullptr) break;
      point->radius_mm = 0;
      action = "authored placeholder radius 0 mm for " +
               point->id +
               " (point spawn, disclosed placeholder)";
      break;
    }
    case DiagnosticKind157::InvalidFacing: {
      SpawnPoint157* point = spawn_at();
      if (point == nullptr) break;
      const std::int64_t wrapped =
          ((point->yaw_millideg % kFullTurnMillideg157) +
           kFullTurnMillideg157) %
          kFullTurnMillideg157;
      action = "wrapped facing of " + point->id +
               " from " +
               std::to_string(point->yaw_millideg) +
               " to " + std::to_string(wrapped) +
               " millidegrees (disclosed wrap)";
      point->yaw_millideg = wrapped;
      break;
    }
    case DiagnosticKind157::EmptyEncounter: {
      Encounter157* encounter = encounter_at();
      if (encounter == nullptr) break;
      std::string note;
      Wave157 wave =
          make_wave157(0, Trigger157::Immediate, 0);
      wave.groups.push_back(
          placeholder_group(encounter, &note));
      action = "added placeholder wave with group " +
               wave.groups.front().enemy_id + " x1 at " +
               wave.groups.front().spawn_point_id +
               " to " + encounter->id +
               " (disclosed placeholder)" + note;
      encounter->waves.push_back(wave);
      break;
    }
    case DiagnosticKind157::EmptyWave: {
      Encounter157* encounter = encounter_at();
      if (encounter == nullptr ||
          first.sub_index >= encounter->waves.size())
        break;
      std::string note;
      WaveGroup157 group =
          placeholder_group(encounter, &note);
      action = "added placeholder group " + group.enemy_id +
               " x1 at " + group.spawn_point_id +
               " to wave " +
               std::to_string(first.sub_index) + " of " +
               encounter->id + " (disclosed placeholder)" +
               note;
      encounter->waves[first.sub_index].groups.push_back(
          group);
      break;
    }
    case DiagnosticKind157::InvalidEncounterLimits: {
      Encounter157* encounter = encounter_at();
      if (encounter == nullptr) break;
      if (encounter->threat_budget <= 0)
        encounter->threat_budget = std::max<std::int64_t>(
            1, detail::known_threat157(candidate,
                                       *encounter));
      if (encounter->alive_cap == 0) {
        std::int64_t widest = 1;
        for (const Wave157& wave : encounter->waves)
          widest = std::max(
              widest, detail::wave_enemy_count157(wave));
        encounter->alive_cap =
            static_cast<std::size_t>(widest);
      }
      action = "authored placeholder limits for " +
               encounter->id + " (threat budget " +
               std::to_string(encounter->threat_budget) +
               ", alive cap " +
               std::to_string(encounter->alive_cap) +
               ", disclosed placeholders)";
      break;
    }
    case DiagnosticKind157::ThreatBudgetExceeded: {
      Encounter157* encounter = encounter_at();
      if (encounter == nullptr) break;
      const auto over_budget = [&candidate, encounter]() {
        return detail::known_threat157(candidate,
                                       *encounter) >
               encounter->threat_budget;
      };
      std::int64_t trimmed = 0;
      // Trim group counts from the last groups
      // backwards, down to one per group first.
      for (std::size_t w = encounter->waves.size();
           w > 0 && over_budget(); --w) {
        Wave157& wave = encounter->waves[w - 1];
        for (std::size_t g = wave.groups.size();
             g > 0 && over_budget(); --g) {
          WaveGroup157& group = wave.groups[g - 1];
          const EnemyDef157* enemy =
              candidate.find_enemy(group.enemy_id);
          if (enemy == nullptr || enemy->threat <= 0)
            continue;
          while (group.count > 1 && over_budget()) {
            --group.count;
            ++trimmed;
          }
        }
      }
      // Then drop whole groups, never emptying a
      // wave.
      for (std::size_t w = encounter->waves.size();
           w > 0 && over_budget(); --w) {
        Wave157& wave = encounter->waves[w - 1];
        while (wave.groups.size() > 1 && over_budget()) {
          const WaveGroup157& last = wave.groups.back();
          const EnemyDef157* enemy =
              candidate.find_enemy(last.enemy_id);
          if (enemy == nullptr || enemy->threat <= 0 ||
              last.count <= 0)
            break;
          trimmed += last.count;
          wave.groups.pop_back();
        }
      }
      action = "trimmed " + std::to_string(trimmed) +
               " authored enemies from " + encounter->id +
               " to fit its authored threat budget "
               "(disclosed trim)";
      if (over_budget()) {
        encounter->threat_budget =
            detail::known_threat157(candidate, *encounter);
        action += "; raised authored threat budget to " +
                  std::to_string(encounter->threat_budget) +
                  " (trimming could not fit it without "
                  "emptying a wave, disclosed)";
      }
      break;
    }
    case DiagnosticKind157::WaveSizeExceeded: {
      Encounter157* encounter = encounter_at();
      if (encounter == nullptr ||
          first.sub_index >= encounter->waves.size())
        break;
      Wave157& wave = encounter->waves[first.sub_index];
      const auto over_cap = [&wave, encounter]() {
        return detail::wave_enemy_count157(wave) >
               static_cast<std::int64_t>(
                   encounter->alive_cap);
      };
      std::int64_t trimmed = 0;
      for (std::size_t g = wave.groups.size();
           g > 0 && over_cap(); --g) {
        WaveGroup157& group = wave.groups[g - 1];
        while (group.count > 1 && over_cap()) {
          --group.count;
          ++trimmed;
        }
      }
      while (wave.groups.size() > 1 && over_cap()) {
        trimmed += std::max<std::int64_t>(
            0, wave.groups.back().count);
        wave.groups.pop_back();
      }
      action = "trimmed " + std::to_string(trimmed) +
               " authored enemies from wave " +
               std::to_string(first.sub_index) + " of " +
               encounter->id +
               " to fit its authored alive cap "
               "(disclosed trim)";
      break;
    }
    case DiagnosticKind157::InvalidDelay: {
      Encounter157* encounter = encounter_at();
      if (encounter == nullptr ||
          first.sub_index >= encounter->waves.size())
        break;
      encounter->waves[first.sub_index].delay_ms = 0;
      action = "authored placeholder delay 0 ms for "
               "wave " +
               std::to_string(first.sub_index) + " of " +
               encounter->id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind157::InvalidTrigger: {
      Encounter157* encounter = encounter_at();
      if (encounter == nullptr ||
          first.sub_index >= encounter->waves.size())
        break;
      Wave157& wave = encounter->waves[first.sub_index];
      if (wave.trigger == Trigger157::BossHealth) {
        wave.trigger_threshold = 50;
        action = "authored placeholder boss-health "
                 "threshold 50 percent for wave " +
                 std::to_string(first.sub_index) + " of " +
                 encounter->id +
                 " (disclosed placeholder)";
      } else {
        wave.trigger_threshold = 0;
        action = "cleared stray trigger threshold of "
                 "wave " +
                 std::to_string(first.sub_index) + " of " +
                 encounter->id + " (disclosed)";
      }
      break;
    }
    case DiagnosticKind157::UnknownEnemy: {
      Encounter157* encounter = encounter_at();
      if (encounter == nullptr ||
          first.sub_index >= encounter->waves.size())
        break;
      Wave157& wave = encounter->waves[first.sub_index];
      if (first.group_index >= wave.groups.size()) break;
      const WaveGroup157 group =
          wave.groups[first.group_index];
      if (wave.groups.size() > 1) {
        wave.groups.erase(
            wave.groups.begin() +
            static_cast<std::ptrdiff_t>(first.group_index));
        action = "removed unknown-enemy group " +
                 group.enemy_id + " x" +
                 std::to_string(group.count) + " at " +
                 group.spawn_point_id + " from wave " +
                 std::to_string(first.sub_index) + " of " +
                 encounter->id + " (disclosed removal)";
      } else {
        std::string note;
        const WaveGroup157 placeholder =
            placeholder_group(encounter, &note);
        wave.groups[first.group_index].enemy_id =
            placeholder.enemy_id;
        action = "reassigned unknown enemy " +
                 group.enemy_id + " to " +
                 placeholder.enemy_id + " in wave " +
                 std::to_string(first.sub_index) + " of " +
                 encounter->id +
                 " (disclosed placeholder; removing it "
                 "would empty the wave)" +
                 note;
        const std::int64_t known =
            detail::known_threat157(candidate, *encounter);
        if (encounter->threat_budget > 0 &&
            known > encounter->threat_budget) {
          encounter->threat_budget = known;
          action += "; raised authored threat budget to " +
                    std::to_string(
                        encounter->threat_budget) +
                    " (disclosed)";
        }
      }
      break;
    }
    case DiagnosticKind157::UnknownSpawnPoint: {
      Encounter157* encounter = encounter_at();
      if (encounter == nullptr ||
          first.sub_index >= encounter->waves.size())
        break;
      Wave157& wave = encounter->waves[first.sub_index];
      if (first.group_index >= wave.groups.size()) break;
      WaveGroup157& group = wave.groups[first.group_index];
      const std::string unknown = group.spawn_point_id;
      // First known spawn point that does not
      // duplicate another group in this wave.
      std::string chosen;
      std::set<std::string> seen;
      for (const SpawnPoint157& point :
           candidate.spawn_points) {
        if (!seen.insert(point.id).second) continue;
        bool collides = false;
        for (std::size_t g = 0; g < wave.groups.size();
             ++g) {
          if (g == first.group_index) continue;
          if (wave.groups[g].enemy_id == group.enemy_id &&
              wave.groups[g].spawn_point_id == point.id)
            collides = true;
        }
        if (!collides) {
          chosen = point.id;
          break;
        }
      }
      std::string note;
      if (chosen.empty()) {
        std::string id = "placeholder_spawn";
        for (int n = 2;
             candidate.find_spawn_point(id) != nullptr;
             ++n)
          id = "placeholder_spawn_" + std::to_string(n);
        candidate.spawn_points.push_back(
            make_spawn_point157(id, "Placeholder spawn", 0,
                                0, 0, 0, 0));
        if (candidate.spawn_points.size() >
            candidate.max_spawn_points)
          candidate.max_spawn_points =
              candidate.spawn_points.size();
        note = " (authored placeholder spawn point " + id +
               " at origin radius 0, disclosed "
               "placeholder)";
        chosen = id;
      }
      group.spawn_point_id = chosen;
      action = "reassigned unknown spawn point " + unknown +
               " to " + chosen + " in wave " +
               std::to_string(first.sub_index) + " of " +
               encounter->id + " (disclosed)" + note;
      break;
    }
    case DiagnosticKind157::DuplicateWaveGroup: {
      Encounter157* encounter = encounter_at();
      if (encounter == nullptr ||
          first.sub_index >= encounter->waves.size())
        break;
      Wave157& wave = encounter->waves[first.sub_index];
      if (first.group_index >= wave.groups.size()) break;
      const WaveGroup157 group =
          wave.groups[first.group_index];
      wave.groups.erase(
          wave.groups.begin() +
          static_cast<std::ptrdiff_t>(first.group_index));
      action = "removed duplicate group " + group.enemy_id +
               " x" + std::to_string(group.count) + " at " +
               group.spawn_point_id + " from wave " +
               std::to_string(first.sub_index) + " of " +
               encounter->id +
               " (first group kept, disclosed removal)";
      break;
    }
    case DiagnosticKind157::InvalidCount: {
      Encounter157* encounter = encounter_at();
      if (encounter == nullptr ||
          first.sub_index >= encounter->waves.size())
        break;
      Wave157& wave = encounter->waves[first.sub_index];
      if (first.group_index >= wave.groups.size()) break;
      WaveGroup157& group = wave.groups[first.group_index];
      action = "authored placeholder count 1 for " +
               group.enemy_id + " at " +
               group.spawn_point_id + " in wave " +
               std::to_string(first.sub_index) + " of " +
               encounter->id + " (disclosed placeholder)";
      group.count = 1;
      const std::int64_t known =
          detail::known_threat157(candidate, *encounter);
      if (encounter->threat_budget > 0 &&
          known > encounter->threat_budget) {
        encounter->threat_budget = known;
        action += "; raised authored threat budget to " +
                  std::to_string(encounter->threat_budget) +
                  " (disclosed)";
      }
      const std::int64_t size =
          detail::wave_enemy_count157(wave);
      if (encounter->alive_cap > 0 &&
          size > static_cast<std::int64_t>(
                     encounter->alive_cap)) {
        encounter->alive_cap =
            static_cast<std::size_t>(size);
        action += "; raised authored alive cap to " +
                  std::to_string(encounter->alive_cap) +
                  " (disclosed)";
      }
      break;
    }
  }
  if (action.empty())
    return detail::err157("HealRefused", first.detail);
  const std::string error = validate_state157(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count157(candidate) >= diagnostics.size())
    return detail::err157(
        "HealNotReducing",
        first.detail + ":before=" +
            std::to_string(diagnostics.size()) + ":after=" +
            std::to_string(diagnostic_count157(candidate)));
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(
                  diagnostic_kind_name157(first.kind)) +
              ": " + action;
  return "";
}

// ---- Honest-gap claims -----------------------------
inline std::string claim_runtime_spawning157() {
  return detail::err157(
      "RuntimeSpawningNotDone",
      "authored_data_only:no_enemy_spawned:no_wave_run:"
      "no_delay_started:no_world_touched");
}
inline std::string claim_persistence157() {
  return detail::err157(
      "PersistenceNotDone",
      "serialize157=canonical_in_memory_text:not_a_saved_"
      "format");
}
inline std::string claim_real_window157() {
  return detail::err157(
      "RealWindowNotVerified",
      "headless_imgui_only:real_click=NOT_VERIFIED:gpu="
      "NOT_VERIFIED");
}

inline std::string describe157(const State157& state) {
  const Summary157 summary = summary157(state);
  std::string out = "encounter157";
  out += " enemies=" + std::to_string(summary.enemy_count);
  out += " distinct_enemies=" +
         std::to_string(summary.distinct_enemy_count);
  out += " spawn_points=" +
         std::to_string(summary.spawn_point_count);
  out += " distinct_spawn_points=" +
         std::to_string(summary.distinct_spawn_point_count);
  out += " encounters=" +
         std::to_string(summary.encounter_count);
  out += " distinct_encounters=" +
         std::to_string(summary.distinct_encounter_count);
  out += " waves=" + std::to_string(summary.wave_count);
  out += " groups=" + std::to_string(summary.group_count);
  out += " total_enemies=" +
         std::to_string(summary.total_enemies);
  out += " total_threat=" +
         std::to_string(summary.total_threat);
  out += " longest_delay_ms=" +
         std::to_string(summary.longest_delay_ms);
  out += " withheld_encounters=" +
         std::to_string(summary.withheld_encounter_count);
  out += " diagnostics=" +
         std::to_string(summary.diagnostic_count);
  out += " summary=" + summary.status;
  out += " capacity=" + std::to_string(state.capacity);
  out += " authored_only=";
  out += state.authored_only ? "true" : "false";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " runtime_spawning=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
struct Probe157 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t enemy_count = 0;
  std::size_t spawn_point_count = 0;
  std::size_t encounter_count = 0;
  std::size_t wave_count = 0;
  std::size_t group_count = 0;
  std::int64_t total_enemies = 0;
  std::int64_t total_threat = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  Summary157 summary;
  std::vector<EnemyRow157> enemy_rows;
  std::vector<SpawnPointRow157> spawn_point_rows;
  std::vector<GroupRow157> group_rows;
  std::vector<Diagnostic157> diagnostics;
};

struct SectionResult157 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t enemy_rows_shown = 0;
  std::size_t spawn_point_rows_shown = 0;
  std::size_t group_rows_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t threat_bars_shown = 0;
  std::size_t spawn_markers_shown = 0;
};

namespace detail {
inline void apply_edit157(State157* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline void status_text157(const std::string& status) {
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
inline std::string unique_enemy_id157(
    const State157& state, const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_enemy(buf) == nullptr) return buf;
  }
}
inline std::string unique_spawn_id157(
    const State157& state, const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_spawn_point(buf) == nullptr) return buf;
  }
}
inline std::string unique_encounter_id157(
    const State157& state, const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_encounter(buf) == nullptr) return buf;
  }
}
}  // namespace detail

inline SectionResult157 render_section157(
    State157* state, Probe157* probe = nullptr) {
  SectionResult157 result;
  Probe157 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe157();
  if (state == nullptr) {
    result.error =
        detail::err157("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Encounters / spawn points (157)";

  ImGui::Separator();
  ImGui::TextUnformatted("Encounters / spawn points (157)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology / Foliage; authored_only, "
      "runtime spawning NOT_DONE, real window "
      "NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##157"))
    detail::apply_edit157(
        state, load_demo157(state),
        "loaded authored demo (4 enemy definitions, 3 "
        "spawn points, 3 encounter rows, 2 distinct, 5 "
        "named diagnostics; authored data only, nothing "
        "is spawned)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##157"))
    detail::apply_edit157(state, clear157(state),
                          "cleared to no enemies, spawn "
                          "points or encounters");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##157")) {
    std::string healed;
    const std::string error = heal_first157(state, &healed);
    detail::apply_edit157(
        state, error,
        "healed " + healed +
            " (placeholders are disclosed)");
  }
  if (ImGui::SmallButton("Add Enemy##157")) {
    const std::string id =
        detail::unique_enemy_id157(*state, "enemy");
    detail::apply_edit157(
        state,
        add_enemy157(state, make_enemy157(id, id,
                                          Role157::Melee,
                                          1)),
        "added enemy definition " + id);
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Spawn Point##157")) {
    const std::string id =
        detail::unique_spawn_id157(*state, "spawn");
    detail::apply_edit157(
        state,
        add_spawn_point157(
            state,
            make_spawn_point157(id, id, 0, 0, 0, 1000, 0)),
        "added spawn point " + id);
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Encounter##157")) {
    const std::string id =
        detail::unique_encounter_id157(*state, "encounter");
    Encounter157 encounter =
        make_encounter157(id, id, 40, 8);
    Wave157 wave = make_wave157(0, Trigger157::Immediate, 0);
    if (!state->enemies.empty() &&
        !state->spawn_points.empty())
      wave.groups.push_back(make_group157(
          state->enemies.front().id, 1,
          state->spawn_points.front().id));
    encounter.waves.push_back(wave);
    detail::apply_edit157(
        state, add_encounter157(state, encounter),
        "added encounter " + id +
            " (one wave, first enemy at first spawn "
            "point)");
  }

  const std::vector<EnemyRow157> enemy_rows =
      enemy_rows157(*state);
  const std::vector<SpawnPointRow157> spawn_rows =
      spawn_point_rows157(*state);
  const std::vector<GroupRow157> group_rows =
      group_rows157(*state);
  const std::vector<Diagnostic157> diagnostics =
      diagnostics157(*state);
  const Summary157 summary = summary157(*state);
  probe->enemy_rows = enemy_rows;
  probe->spawn_point_rows = spawn_rows;
  probe->group_rows = group_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->enemy_count = summary.enemy_count;
  probe->spawn_point_count = summary.spawn_point_count;
  probe->encounter_count = summary.encounter_count;
  probe->wave_count = summary.wave_count;
  probe->group_count = summary.group_count;
  probe->total_enemies = summary.total_enemies;
  probe->total_threat = summary.total_threat;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu enemy definitions (%zu distinct), %zu spawn "
      "points (%zu distinct), %zu encounters (%zu "
      "distinct, %zu waves, %zu groups, %lld enemies, "
      "known threat %lld, longest delay %lld ms, %zu "
      "withheld), capacity %zu, %zu diagnostics (%zu "
      "definition, %zu wave, %zu reference, %zu "
      "capacity), summary %s",
      summary.enemy_count, summary.distinct_enemy_count,
      summary.spawn_point_count,
      summary.distinct_spawn_point_count,
      summary.encounter_count,
      summary.distinct_encounter_count, summary.wave_count,
      summary.group_count,
      static_cast<long long>(summary.total_enemies),
      static_cast<long long>(summary.total_threat),
      static_cast<long long>(summary.longest_delay_ms),
      summary.withheld_encounter_count, state->capacity,
      summary.diagnostic_count, summary.definition_count,
      summary.wave_diagnostic_count,
      summary.reference_count, summary.capacity_count,
      summary.status.c_str());
  ImGui::PopStyleColor();

  // Spawn map: authored spawn points top-down
  // (x right, z down), circle = authored radius,
  // tick = authored facing yaw. Authored rows
  // only; nothing is spawned.
  if (!state->spawn_points.empty()) {
    float min_x = 0.0f;
    float max_x = 0.0f;
    float min_z = 0.0f;
    float max_z = 0.0f;
    bool first_point = true;
    for (const SpawnPoint157& point : state->spawn_points) {
      const float radius =
          static_cast<float>(
              std::max<std::int64_t>(0, point.radius_mm)) /
          1000.0f;
      const float x =
          static_cast<float>(point.x_mm) / 1000.0f;
      const float z =
          static_cast<float>(point.z_mm) / 1000.0f;
      if (first_point) {
        min_x = x - radius;
        max_x = x + radius;
        min_z = z - radius;
        max_z = z + radius;
        first_point = false;
      } else {
        min_x = std::min(min_x, x - radius);
        max_x = std::max(max_x, x + radius);
        min_z = std::min(min_z, z - radius);
        max_z = std::max(max_z, z + radius);
      }
    }
    const float span_x = std::max(1.0f, max_x - min_x);
    const float span_z = std::max(1.0f, max_z - min_z);
    const float map_w = std::min(
        ImGui::GetContentRegionAvail().x, 560.0f);
    const float map_h = 220.0f;
    if (ImGui::BeginChild(
            "##encounter157_spawn_map",
            ImVec2(0.0f, map_h + 30.0f), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 4.0f),
                    IM_COL32(215, 218, 226, 255),
                    "spawn points top-down (x right, z "
                    "down; circle = radius, tick = facing)");
      const ImVec2 plot(origin.x + 8.0f, origin.y + 26.0f);
      const float plot_w = map_w - 16.0f;
      const float plot_h = map_h - 34.0f;
      draw->AddRectFilled(
          plot, ImVec2(plot.x + plot_w, plot.y + plot_h),
          IM_COL32(26, 28, 34, 255));
      const float scale =
          std::min(plot_w / span_x, plot_h / span_z);
      const auto project = [&](float x, float z) {
        return ImVec2(plot.x + (x - min_x) * scale,
                      plot.y + (z - min_z) * scale);
      };
      const ImU32 shades[] = {IM_COL32(240, 200, 90, 200),
                              IM_COL32(90, 200, 110, 200),
                              IM_COL32(90, 170, 240, 200),
                              IM_COL32(240, 130, 160, 200)};
      std::set<std::string> seen;
      for (std::size_t i = 0;
           i < state->spawn_points.size(); ++i) {
        const SpawnPoint157& point = state->spawn_points[i];
        const bool duplicate =
            !seen.insert(point.id).second;
        const float x =
            static_cast<float>(point.x_mm) / 1000.0f;
        const float z =
            static_cast<float>(point.z_mm) / 1000.0f;
        const ImVec2 center = project(x, z);
        const float radius_px = std::max(
            2.0f,
            static_cast<float>(
                std::max<std::int64_t>(0, point.radius_mm)) /
                1000.0f * scale);
        const ImU32 colour =
            duplicate ? IM_COL32(150, 150, 150, 200)
                      : shades[i % 4];
        draw->AddCircle(center, radius_px, colour, 0, 1.5f);
        draw->AddCircleFilled(center, 3.0f, colour);
        const float yaw_rad =
            static_cast<float>(point.yaw_millideg) /
            1000.0f * 3.14159265f / 180.0f;
        draw->AddLine(
            center,
            ImVec2(center.x + std::sin(yaw_rad) * radius_px,
                   center.y - std::cos(yaw_rad) * radius_px),
            colour, 1.5f);
        draw->AddText(
            ImVec2(center.x + radius_px + 4.0f,
                   center.y - 6.0f),
            IM_COL32(215, 218, 226, 255), point.id.c_str());
        ++result.spawn_markers_shown;
      }
      draw->AddRect(plot,
                    ImVec2(plot.x + plot_w, plot.y + plot_h),
                    IM_COL32(90, 95, 110, 255));
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Spawn map: authored rows only (x %.3g..%.3g m, "
        "z %.3g..%.3g m); no enemy is spawned.",
        static_cast<double>(min_x),
        static_cast<double>(max_x),
        static_cast<double>(min_z),
        static_cast<double>(max_z));
  }

  // Threat bars: one per encounter row; the fill
  // is the known threat total against the authored
  // threat budget. Withheld rows are grey and
  // named, never shown as a share.
  if (!state->encounters.empty()) {
    const float label_w = 360.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h *
            static_cast<float>(state->encounters.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##encounter157_threat",
            ImVec2(0.0f, canvas_h), true,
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
                    "encounter (waves, enemies)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "known threat / authored threat budget");
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->encounters.size();
           ++i) {
        const Encounter157& encounter =
            state->encounters[i];
        const bool duplicate =
            !seen.insert(encounter.id).second;
        const EncounterEvaluation157 evaluation =
            evaluate_encounter157(*state, encounter.id);
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        char label[320];
        std::snprintf(label, sizeof(label),
                      "%s (%zu waves, %lld enemies)",
                      encounter.id.c_str(),
                      encounter.waves.size(),
                      static_cast<long long>(
                          evaluation.total_enemies));
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w,
                             y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.threat_budget > 0) {
          const float fraction = std::min(
              1.0f,
              static_cast<float>(evaluation.total_threat) /
                  static_cast<float>(
                      evaluation.threat_budget));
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
          note_text = "withheld: DuplicateEncounterId";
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
              std::to_string(evaluation.total_threat) +
              " / " +
              std::to_string(evaluation.threat_budget) +
              " threat, " +
              std::to_string(evaluation.total_enemies) +
              " enemies, longest delay " +
              std::to_string(evaluation.longest_delay_ms) +
              " ms";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s",
                      note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.threat_bars_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Threat bars: authored rows only; withheld "
        "encounters are grey and named, no wave is run "
        "and no enemy is spawned.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic157& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!enemy_rows.empty() &&
      ImGui::BeginTable("##encounter157_enemies", 6,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Enemy", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Role", ImGuiTableColumnFlags_WidthFixed, 110.0f);
    ImGui::TableSetupColumn(
        "Threat", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Groups", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Authored", ImGuiTableColumnFlags_WidthFixed,
        100.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const EnemyRow157& row : enemy_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.enemy_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.role.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld", static_cast<long long>(row.threat));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%llu",
                  static_cast<unsigned long long>(
                      row.carried_groups));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld",
                  static_cast<long long>(row.authored_count));
      ImGui::TableSetColumnIndex(5);
      detail::status_text157(row.status);
      ++result.enemy_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!spawn_rows.empty() &&
      ImGui::BeginTable("##encounter157_spawns", 6,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Spawn point", ImGuiTableColumnFlags_WidthFixed,
        170.0f);
    ImGui::TableSetupColumn(
        "Position mm", ImGuiTableColumnFlags_WidthFixed,
        260.0f);
    ImGui::TableSetupColumn(
        "Radius mm", ImGuiTableColumnFlags_WidthFixed,
        110.0f);
    ImGui::TableSetupColumn(
        "Yaw mdeg", ImGuiTableColumnFlags_WidthFixed,
        110.0f);
    ImGui::TableSetupColumn(
        "Groups", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const SpawnPointRow157& row : spawn_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.spawn_point_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::Text("%lld, %lld, %lld",
                  static_cast<long long>(row.x_mm),
                  static_cast<long long>(row.y_mm),
                  static_cast<long long>(row.z_mm));
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld",
                  static_cast<long long>(row.radius_mm));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%lld",
                  static_cast<long long>(row.yaw_millideg));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%llu",
                  static_cast<unsigned long long>(
                      row.referenced_groups));
      ImGui::TableSetColumnIndex(5);
      detail::status_text157(row.status);
      ++result.spawn_point_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!group_rows.empty() &&
      ImGui::BeginTable("##encounter157_groups", 8,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Encounter", ImGuiTableColumnFlags_WidthFixed,
        170.0f);
    ImGui::TableSetupColumn(
        "Wave", ImGuiTableColumnFlags_WidthFixed, 60.0f);
    ImGui::TableSetupColumn(
        "Enemy", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Count", ImGuiTableColumnFlags_WidthFixed, 70.0f);
    ImGui::TableSetupColumn(
        "Spawn point", ImGuiTableColumnFlags_WidthFixed,
        170.0f);
    ImGui::TableSetupColumn(
        "Delay/trigger", ImGuiTableColumnFlags_WidthFixed,
        220.0f);
    ImGui::TableSetupColumn(
        "Threat", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const GroupRow157& row : group_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.encounter_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::Text("%zu.%zu", row.wave_index,
                  row.group_index);
      ImGui::TableSetColumnIndex(2);
      ImGui::TextUnformatted(row.enemy_id.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%lld", static_cast<long long>(row.count));
      ImGui::TableSetColumnIndex(4);
      ImGui::TextUnformatted(row.spawn_point_id.c_str());
      ImGui::TableSetColumnIndex(5);
      if (row.trigger_threshold > 0) {
        ImGui::Text("%lld ms %s %u",
                    static_cast<long long>(row.delay_ms),
                    row.trigger.c_str(),
                    row.trigger_threshold);
      } else {
        ImGui::Text("%lld ms %s",
                    static_cast<long long>(row.delay_ms),
                    row.trigger.c_str());
      }
      ImGui::TableSetColumnIndex(6);
      ImGui::Text("%lld",
                  static_cast<long long>(row.group_threat));
      ImGui::TableSetColumnIndex(7);
      detail::status_text157(row.status);
      ++result.group_rows_shown;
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
  probe->footer = describe157(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::encounter157
