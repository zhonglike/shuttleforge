#pragma once

// WEFTFORGE framework: arpg runtime carrier (B11-01,
// WF-M7-BATCH10-DECISION-001). Real-time action session
// on the P4 RpgWorld logic layer: player movement,
// melee combat with cooldown/range, enemy chase/attack
// AI, xp/gold/level growth, kill quest with turn-in,
// editable tuning, versioned save/load, evidence
// summary for the five-loop gate.
// Boundary: single-player session carrier; rendering,
// audio, networking, and per-class shipping package are
// separate evidence items, not claimed here.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/framework/rpg.h"

namespace wf::framework {

struct ArpgConfig {
  double move_speed = 4.0;          // m/s, > 0
  std::int64_t player_damage = 25;  // per hit, > 0
  double attack_range = 1.6;        // m, > 0
  double attack_cooldown_s = 0.35;  // > 0
  double enemy_speed = 2.2;         // m/s, > 0
  std::int64_t enemy_damage = 6;    // per hit, > 0
  double enemy_attack_range = 1.1;  // m, > 0
  double enemy_cooldown_s = 0.8;    // > 0
  std::int64_t xp_per_kill = 40;    // >= 0
  std::int64_t gold_per_kill = 7;   // >= 0
  Status validate() const;
};

struct ArpgEnemyDesc {
  double x = 0.0, y = 0.0;
  std::int64_t hp = 50;  // > 0
  Status validate() const;
};

struct ArpgLevelDesc {
  ArpgConfig config;
  std::vector<ArpgEnemyDesc> enemies;
  double spawn_x = 0.0, spawn_y = 0.0;
  double arena_half = 20.0;  // square arena clamp, > 0
  Status validate() const;
};

// Default carrier level: three enemies east of spawn.
ArpgLevelDesc arpg_default_level();

enum class ArpgPhase : std::uint32_t {
  Playing = 0,
  Won = 1,
  Lost = 2,
};
const char* to_string(ArpgPhase phase);

struct ArpgEnemyState {
  double x = 0.0, y = 0.0;
  std::int64_t hp = 0;
  bool alive = true;
};

class ArpgSession {
 public:
  static Result<ArpgSession> create(const ArpgLevelDesc& desc);
  // One input frame at fixed dt=1/60. move vector
  // magnitude must be <= 1 (out of range is a named
  // rejection, state untouched). Terminal phases are
  // sticky: further frames are no-ops.
  Status frame(double move_x, double move_y, bool attack);
  Status restart();
  // Editable loop: validated config edit; illegal edit
  // is a named rejection, running config retained.
  Status apply_config_edit(const ArpgConfig& config);
  const ArpgConfig& config() const { return desc_.config; }
  const ArpgLevelDesc& level() const { return desc_; }
  ArpgPhase phase() const { return phase_; }
  std::uint64_t steps() const { return steps_; }
  std::int64_t kills() const { return kills_; }
  double player_x() const { return px_; }
  double player_y() const { return py_; }
  Result<PlayerState> player_state() const {
    return world_.player_state();
  }
  const std::vector<ArpgEnemyState>& enemies() const {
    return enemies_;
  }
  Result<QuestState> quest_state() const {
    return world_.quest_state("arpg_clear");
  }
  std::uint64_t state_hash() const;

  // Save loop: versioned text + FNV-1a checksum,
  // embedding the RpgWorld save. Corrupt input is a
  // named rejection; live session untouched.
  std::string serialize_save() const;
  Status load_save(const std::string& text);

  // Cross-session binary persistence, isomorphic with the
  // skin/full_3d sessions: magic+version+CRC32 via core
  // serialization, supported version exactly 1, full level
  // description + session/enemy state + embedded RpgWorld
  // save so a fresh process reconstructs without the
  // original desc. Unknown versions, corruption, and
  // invalid/inconsistent fields are named rejections
  // retaining live state. save_state uses the core atomic
  // write helper; the text save above remains for
  // compatibility. READY NONE unchanged.
  static constexpr std::uint32_t kStateMagic = 0x57464152u;  // "WFAR"
  static constexpr std::uint32_t kStateVersion = 1;
  std::vector<std::uint8_t> serialize_state() const;
  Status restore_state(const std::vector<std::uint8_t>& bytes);
  Status save_state(const std::string& path) const;
  Status load_state(const std::string& path);
  std::string evidence_summary() const;

 private:
  ArpgSession() = default;
  Status reset_world();
  ArpgLevelDesc desc_;
  RpgWorld world_;
  std::vector<ArpgEnemyState> enemies_;
  std::vector<double> enemy_cooldowns_;
  double px_ = 0.0, py_ = 0.0;
  double attack_cooldown_ = 0.0;
  ArpgPhase phase_ = ArpgPhase::Playing;
  std::uint64_t steps_ = 0;
  std::int64_t kills_ = 0;
};

}  // namespace wf::framework
