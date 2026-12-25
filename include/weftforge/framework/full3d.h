#pragma once

// WEFTFORGE framework: full_3d runtime carrier
// (B12-01, WF-M7-BATCH11-DECISION-001). Real 3D scene
// session: yaw/pitch look, ground movement relative to
// facing, gravity + jump, AABB obstacle collision with
// standable platform tops, interactable beacons (3D
// distance), hazard volumes, exit objective, win/lose
// terminal states, editable tuning, versioned save,
// evidence summary for the five-loop gate.
// Boundary: single-player session carrier on CPU logic;
// rendering, audio, networking, and per-class shipping
// package are separate evidence items, not claimed here.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"

namespace wf::framework {

struct Full3dConfig {
  double move_speed = 5.0;        // m/s, > 0
  double gravity = 12.0;          // m/s^2 magnitude, > 0
  double jump_velocity = 5.5;     // m/s, > 0
  double interact_radius = 1.6;   // m (3D), > 0
  double exit_radius = 1.8;       // m (3D), > 0
  double time_limit_s = 120.0;    // > 0
  double hazard_dps = 20.0;       // hp/s inside hazard, >= 0
  double max_hp = 100.0;          // > 0
  Status validate() const;
};

struct Full3dAabb {
  double min_x = 0.0, min_y = 0.0, min_z = 0.0;
  double max_x = 0.0, max_y = 0.0, max_z = 0.0;
  Status validate() const;
};

struct Full3dBeaconDesc {
  double x = 0.0, y = 1.0, z = 0.0;
  Status validate() const;
};

struct Full3dLevelDesc {
  Full3dConfig config;
  std::vector<Full3dAabb> obstacles;  // solid, standable tops
  std::vector<Full3dAabb> hazards;    // damage volumes
  std::vector<Full3dBeaconDesc> beacons;
  double spawn_x = 0.0, spawn_y = 0.0, spawn_z = 0.0;
  double spawn_yaw = 0.0;  // radians; forward=(sin,0,cos)
  double exit_x = 26.0, exit_y = 1.0, exit_z = 0.0;
  double arena_half = 40.0;  // square XZ clamp, > 0
  Status validate() const;
};

// Default carrier level: ground beacon, platform-top
// beacon (jump required), hazard crossing, third
// beacon, exit gate east of spawn.
Full3dLevelDesc full3d_default_level();

enum class Full3dPhase : std::uint32_t {
  Playing = 0,
  Won = 1,
  Lost = 2,
};
const char* to_string(Full3dPhase phase);

struct Full3dInput {
  double move_x = 0.0;  // strafe right, local space
  double move_z = 0.0;  // forward, local space
  double look_yaw_delta = 0.0;    // radians this frame
  double look_pitch_delta = 0.0;  // radians this frame
  bool jump = false;
  bool interact = false;
};

class Full3dSession {
 public:
  static Result<Full3dSession> create(const Full3dLevelDesc& desc);
  // One input frame at fixed dt=1/60. Move magnitude
  // must be <= 1 and look deltas finite/bounded;
  // illegal input is a named rejection, state
  // untouched. Terminal phases are sticky.
  Status frame(const Full3dInput& input);
  Status restart();
  // Editable loop: validated config edit; illegal edit
  // is a named rejection, running config retained.
  Status apply_config_edit(const Full3dConfig& config);
  const Full3dConfig& config() const { return desc_.config; }
  Full3dPhase phase() const { return phase_; }
  std::uint64_t steps() const { return steps_; }
  double player_x() const { return px_; }
  double player_y() const { return py_; }
  double player_z() const { return pz_; }
  double yaw() const { return yaw_; }
  double pitch() const { return pitch_; }
  double hp() const { return hp_; }
  double elapsed_s() const { return elapsed_; }
  bool grounded() const { return grounded_; }
  std::int64_t collected() const { return collected_; }
  std::int64_t beacon_total() const {
    return static_cast<std::int64_t>(desc_.beacons.size());
  }
  bool exit_open() const { return collected_ == beacon_total(); }
  const std::vector<bool>& beacon_states() const {
    return beacon_collected_;
  }
  const Full3dLevelDesc& level() const { return desc_; }
  std::uint64_t state_hash() const;

  // Save loop: versioned text + FNV-1a checksum.
  // Corrupt input is a named rejection; live session
  // untouched (parse into candidate, commit on success).
  std::string serialize_save() const;
  Status load_save(const std::string& text);

  // Cross-session binary persistence (owner-approved
  // 2026-12-17, accelerated; next slice after skin
  // session B203/B204). Versioned binary state
  // (magic+version+CRC32 via core serialization);
  // supported version is exactly 1. Carries the full
  // level description plus session state, so a fresh
  // process/session reconstructs without the original
  // desc. Unknown/future/legacy versions, corruption,
  // and invalid fields are named rejections and retain
  // current state. save_state writes a temp file,
  // fsyncs where available, then renames over the
  // target (never a torn target). The text save above
  // remains for compatibility; this does not replace
  // carrier delivery evidence (READY NONE unchanged).
  static constexpr std::uint32_t kStateMagic = 0x57463344u;  // "WF3D"
  static constexpr std::uint32_t kStateVersion = 1;
  std::vector<std::uint8_t> serialize_state() const;
  Status restore_state(const std::vector<std::uint8_t>& bytes);
  Status save_state(const std::string& path) const;
  Status load_state(const std::string& path);
  std::string evidence_summary() const;

 private:
  Full3dSession() = default;
  void reset_state();
  double support_height(double x, double z) const;
  double overlap_depth(double x, double z) const;
  Full3dLevelDesc desc_;
  std::vector<bool> beacon_collected_;
  double px_ = 0.0, py_ = 0.0, pz_ = 0.0;
  double vy_ = 0.0;
  double yaw_ = 0.0, pitch_ = 0.0;
  double hp_ = 100.0;
  double elapsed_ = 0.0;
  bool grounded_ = true;
  Full3dPhase phase_ = Full3dPhase::Playing;
  std::uint64_t steps_ = 0;
  std::int64_t collected_ = 0;
};

}  // namespace wf::framework
