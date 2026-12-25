#pragma once

// WEFTFORGE framework: fps_tps runtime carrier
// (B14-01/02/03, WF-M7-BATCH13-REVIEW-001). Real
// shooter session: first/third-person camera switch
// with camera collision (ray-AABB pull-in), look/move/
// jump with AABB collision, hitscan weapon with
// obstacle occlusion and target damage, interactable
// switches, ESC menu pause contract (paused frames are
// inert except resume), editable tuning, versioned
// save, evidence summary for the five-loop gate.
// Boundary: single-player session carrier on CPU logic;
// rendering, audio, networking, and per-class shipping
// package are separate evidence items, not claimed here.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"

namespace wf::framework {

struct FpsTpsConfig {
  double move_speed = 5.0;         // m/s, > 0
  double gravity = 12.0;           // m/s^2 magnitude, > 0
  double jump_velocity = 5.5;      // m/s, > 0
  double weapon_damage = 25.0;     // hp per hit, > 0
  double weapon_range = 60.0;      // m, > 0
  double fire_cooldown_s = 0.25;   // >= 0
  double camera_distance = 4.0;    // third-person, > 0
  double interact_radius = 1.8;    // m (3D), > 0
  double exit_radius = 1.8;        // m (3D), > 0
  double time_limit_s = 180.0;     // > 0
  double max_hp = 100.0;           // > 0
  Status validate() const;
};

struct FpsTpsAabb {
  double min_x = 0.0, min_y = 0.0, min_z = 0.0;
  double max_x = 0.0, max_y = 0.0, max_z = 0.0;
  Status validate() const;
};

struct FpsTpsTargetDesc {
  double x = 0.0, y = 1.6, z = 0.0;  // sphere center
  double radius = 0.6;               // > 0
  double hp = 50.0;                  // > 0
  Status validate() const;
};

struct FpsTpsSwitchDesc {
  double x = 0.0, y = 1.0, z = 0.0;
  Status validate() const;
};

struct FpsTpsLevelDesc {
  FpsTpsConfig config;
  std::vector<FpsTpsAabb> obstacles;  // solid, standable, occluding
  std::vector<FpsTpsTargetDesc> targets;
  std::vector<FpsTpsSwitchDesc> switches;
  double spawn_x = 0.0, spawn_y = 0.0, spawn_z = 0.0;
  double spawn_yaw = 0.0;  // radians; forward=(sin,0,cos)
  double exit_x = 24.0, exit_y = 1.0, exit_z = 0.0;
  double arena_half = 40.0;  // square XZ clamp, > 0
  Status validate() const;
};

// Default carrier level: wall behind spawn (camera
// collision), two targets downrange, one switch,
// exit gate east. Win = all targets down + switch
// activated + reach exit.
FpsTpsLevelDesc fpstps_default_level();

enum class FpsTpsPhase : std::uint32_t {
  Playing = 0,
  Won = 1,
  Lost = 2,
};
const char* to_string(FpsTpsPhase phase);

enum class FpsTpsCameraMode : std::uint32_t {
  FirstPerson = 0,
  ThirdPerson = 1,
};
const char* to_string(FpsTpsCameraMode mode);

struct FpsTpsInput {
  double move_x = 0.0;  // strafe right, local space
  double move_z = 0.0;  // forward, local space
  double look_yaw_delta = 0.0;
  double look_pitch_delta = 0.0;
  bool jump = false;
  bool fire = false;
  bool interact = false;
  bool toggle_camera = false;  // first <-> third person
  bool pause_toggle = false;   // ESC menu contract
};

class FpsTpsSession {
 public:
  static Result<FpsTpsSession> create(const FpsTpsLevelDesc& desc);
  // One input frame at fixed dt=1/60. Illegal input is
  // a named rejection, state untouched. Terminal phases
  // sticky. Pause contract: while paused, frames are
  // inert (no step, no state change) except
  // pause_toggle resumes; toggling pause itself does
  // not advance the simulation.
  Status frame(const FpsTpsInput& input);
  Status restart();
  Status apply_config_edit(const FpsTpsConfig& config);
  const FpsTpsConfig& config() const { return desc_.config; }
  FpsTpsPhase phase() const { return phase_; }
  bool paused() const { return paused_; }
  FpsTpsCameraMode camera_mode() const { return camera_mode_; }
  std::uint64_t steps() const { return steps_; }
  double player_x() const { return px_; }
  double player_y() const { return py_; }
  double player_z() const { return pz_; }
  double yaw() const { return yaw_; }
  double pitch() const { return pitch_; }
  double hp() const { return hp_; }
  double elapsed_s() const { return elapsed_; }
  bool grounded() const { return grounded_; }
  // Camera world position after collision pull-in.
  // First person: eye. Third: eye - look_dir * actual.
  double camera_x() const;
  double camera_y() const;
  double camera_z() const;
  double camera_distance_actual() const;
  std::int64_t targets_down() const { return targets_down_; }
  std::int64_t target_total() const {
    return static_cast<std::int64_t>(desc_.targets.size());
  }
  double target_hp(std::size_t i) const { return target_hp_[i]; }
  std::int64_t switches_on() const { return switches_on_; }
  bool exit_open() const {
    return targets_down_ == target_total() &&
           switches_on_ ==
               static_cast<std::int64_t>(desc_.switches.size());
  }
  std::uint64_t shots_fired() const { return shots_; }
  std::uint64_t shots_hit() const { return hits_; }
  const FpsTpsLevelDesc& level() const { return desc_; }
  std::uint64_t state_hash() const;

  std::string serialize_save() const;
  Status load_save(const std::string& text);

  // Cross-session binary persistence (A1, 2026-12-18),
  // isomorphic with the other six sessions: magic+
  // version+CRC32 via core serialization, supported
  // version exactly 1. Scope mirrors the text save
  // (config + session fields + target/switch arrays);
  // the level description (obstacles/target/switch
  // placement) comes from the live session, same as
  // load_save. Unknown versions, corruption, and
  // invalid/inconsistent fields are named rejections
  // retaining live state. save_state uses the core
  // atomic write helper (unique temp sibling).
  static constexpr std::uint32_t kStateMagic = 0x57464650u;  // "WFFP"
  static constexpr std::uint32_t kStateVersion = 1;
  std::vector<std::uint8_t> serialize_state() const;
  Status restore_state(const std::vector<std::uint8_t>& bytes);
  Status save_state(const std::string& path) const;
  Status load_state(const std::string& path);

  std::string evidence_summary() const;

 private:
  FpsTpsSession() = default;
  void reset_state();
  double support_height(double x, double z) const;
  double overlap_depth(double x, double z) const;
  void look_dir(double& dx, double& dy, double& dz) const;
  // Nearest ray-AABB hit distance along unit dir from
  // origin, or -1. Shared by camera collision + weapon
  // occlusion.
  double ray_obstacle_hit(double ox, double oy, double oz, double dx,
                          double dy, double dz) const;
  void fire_weapon();
  FpsTpsLevelDesc desc_;
  std::vector<double> target_hp_;
  std::vector<bool> switch_on_;
  double px_ = 0.0, py_ = 0.0, pz_ = 0.0;
  double vy_ = 0.0;
  double yaw_ = 0.0, pitch_ = 0.0;
  double hp_ = 100.0;
  double elapsed_ = 0.0;
  double cooldown_ = 0.0;
  bool grounded_ = true;
  bool paused_ = false;
  FpsTpsCameraMode camera_mode_ = FpsTpsCameraMode::FirstPerson;
  FpsTpsPhase phase_ = FpsTpsPhase::Playing;
  std::uint64_t steps_ = 0;
  std::uint64_t shots_ = 0, hits_ = 0;
  std::int64_t targets_down_ = 0, switches_on_ = 0;
};

}  // namespace wf::framework
