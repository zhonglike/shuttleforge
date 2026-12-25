#pragma once

// WEFTFORGE framework: platformer_2d runtime carrier
// (B10-01, WF-M7-BATCH9-DECISION-001). First deep-class
// carrier built after Racing: a real playable session on
// Physics2DWorld (P5 planar specialization, Q8 deviation
// recorded), with editable tuning, versioned save/load,
// and an evidence summary for the five-loop gate.
// Boundary: single-player session carrier; rendering,
// audio, and per-class shipping package are separate
// evidence items, not claimed here.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/framework/physics2d.h"

namespace wf::framework {

struct Platformer2dConfig {
  double gravity_y = -9.81;    // < 0
  double move_impulse = 0.10;  // per frame at |move|=1, > 0
  double jump_impulse = 3.2;   // > 0
  double goal_x = 18.0;        // win when x >= goal_x ...
  double goal_max_y = 1.0;     // ... and y < goal_max_y
  double kill_y = -3.0;        // lose when y < kill_y
  Status validate() const;
};

struct Platformer2dSolid {
  double x = 0.0, y = 0.0;        // center, m
  double half_x = 0.5, half_y = 0.5;
  double friction = 0.9;
  Status validate() const;
};

struct Platformer2dLevelDesc {
  Platformer2dConfig config;
  std::vector<Platformer2dSolid> solids;
  double spawn_x = 1.0, spawn_y = 0.4;
  double player_radius = 0.4;
  Status validate() const;
};

// Default carrier level: ground, one platform, goal zone
// on the ground, pit beyond the ground edge.
Platformer2dLevelDesc platformer2d_default_level();

enum class Platformer2dPhase : std::uint32_t {
  Playing = 0,
  Won = 1,
  Lost = 2,
};
const char* to_string(Platformer2dPhase phase);

class Platformer2dSession {
 public:
  static Result<Platformer2dSession> create(
      const Platformer2dLevelDesc& desc);
  // One input frame at fixed dt=1/60. move in [-1,1]
  // (clamped by validation: out of range is a named
  // rejection, state untouched). Terminal phases are
  // sticky: further frames are no-ops.
  Status frame(double move, bool jump);
  Status restart();
  // Editable loop: validated config edit; illegal edit is
  // a named rejection and the running config is retained
  // (no half-commit). Gravity edits rebuild the world
  // preserving player state.
  Status apply_config_edit(const Platformer2dConfig& config);
  const Platformer2dConfig& config() const { return desc_.config; }
  const Platformer2dLevelDesc& level() const { return desc_; }
  Platformer2dPhase phase() const { return phase_; }
  std::uint64_t steps() const { return steps_; }
  Body2DState player_state() const;
  std::uint64_t state_hash() const { return world_.state_hash(); }

  // Save loop: versioned text, FNV-1a checksum over the
  // payload. Corrupt/truncated/wrong-version input is a
  // named rejection; the live session is untouched
  // (parse fully, then commit).
  std::string serialize_save() const;
  Status load_save(const std::string& text);

  // Cross-session binary persistence, isomorphic with the
  // skin/full_3d sessions: magic+version+CRC32 via core
  // serialization, supported version exactly 1, full level
  // description + player/session state so a fresh process
  // reconstructs without the original desc. Unknown
  // versions, corruption, and invalid fields are named
  // rejections retaining live state. save_state uses the
  // core atomic write helper; the text save above remains
  // for compatibility. READY NONE unchanged.
  static constexpr std::uint32_t kStateMagic = 0x57465032u;  // "WFP2"
  static constexpr std::uint32_t kStateVersion = 1;
  std::vector<std::uint8_t> serialize_state() const;
  Status restore_state(const std::vector<std::uint8_t>& bytes);
  Status save_state(const std::string& path) const;
  Status load_state(const std::string& path);
  // Evidence loop: one-line auditable summary.
  std::string evidence_summary() const;

 private:
  Platformer2dSession() = default;
  Status build_world();
  Platformer2dLevelDesc desc_;
  Physics2DWorld world_;
  std::size_t player_ = 0;
  Platformer2dPhase phase_ = Platformer2dPhase::Playing;
  std::uint64_t steps_ = 0;
};

}  // namespace wf::framework
