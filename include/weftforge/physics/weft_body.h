#pragma once

// WEFTFORGE physics: WEFT BODY character controller (WF-M5-006,
// ADR-0012 section 9; design: docs/design/M5_006_BODY_DESIGN.md).
//
// The character is a kinematic body (BodyDesc.character == true)
// whose motion is owned by the controller and resolved by swept
// collide-and-slide against real collision shapes through the
// WF-M5-004 exact queries. Ground truth comes from physics
// queries only, never from visual position. Dynamic bodies are
// affected exclusively through the formal impulse channel and the
// solver's kinematic-contact response; ordinary dynamics never
// displace the character — the explicit channels that do are
// ground carry and apply_character_impulse (ADR ruling 6).
//
// This header defines the controller's configuration, input,
// state readout, and event contracts. The controller itself runs
// inside PhysicsWorld's step query phase (after the step's
// broadphase generation is published, ADR-0012 section 7 rule 4).

#include <cstdint>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/physics/physics_types.h"
#include "weftforge/physics/surface_material.h"

namespace wf::physics {

// Locomotion tuning. Every value is configuration, validated with
// named per-field errors (validate_character_config). Defaults
// are the ADR-0012 section 9 starting values.
struct CharacterConfig {
  double max_speed_mps = 6.0;             // (0, 100]
  double max_acceleration_mps2 = 30.0;    // (0, 1000]
  double air_acceleration_mps2 = 8.0;     // (0, 1000]
  double jump_speed_mps = 5.5;            // [0, 50]
  double gravity_scale = 1.0;             // [0, 10]
  double max_fall_speed_mps = 50.0;       // (0, 500]
  double max_slope_degrees = 50.0;        // [0, 89]
  double step_height_m = 0.35;            // [0, 2]
  double snap_distance_m = 0.3;           // [0, 2]
  double skin_width_m = 0.01;             // (0, 0.1]
  double mass_kg = 80.0;                  // (0, 1e5]
  std::uint32_t max_slide_iterations = 4;  // [1, 8]
  double stick_speed_mps = 2.0;           // [0, 20]

  bool operator==(const CharacterConfig& other) const {
    return max_speed_mps == other.max_speed_mps &&
           max_acceleration_mps2 == other.max_acceleration_mps2 &&
           air_acceleration_mps2 == other.air_acceleration_mps2 &&
           jump_speed_mps == other.jump_speed_mps &&
           gravity_scale == other.gravity_scale &&
           max_fall_speed_mps == other.max_fall_speed_mps &&
           max_slope_degrees == other.max_slope_degrees &&
           step_height_m == other.step_height_m &&
           snap_distance_m == other.snap_distance_m &&
           skin_width_m == other.skin_width_m && mass_kg == other.mass_kg &&
           max_slide_iterations == other.max_slide_iterations &&
           stick_speed_mps == other.stick_speed_mps;
  }
  bool operator!=(const CharacterConfig& other) const { return !(*this == other); }
};

// Named validation: every out-of-range field is an
// InvalidArgument naming the field.
Status validate_character_config(const CharacterConfig& config);

// Per-step locomotion input. wish_velocity is world m/s; only
// its horizontal components drive locomotion (vertical motion is
// owned by jump/gravity/ground logic) and it is clamped to the
// effective max speed. jump_requested is edge-triggered: the
// first character phase that sees it consumes it.
struct CharacterInput {
  Vec3 wish_velocity{};
  bool jump_requested = false;
};

Status validate_character_input(const CharacterInput& input);

// Readout of one character's controller state (design section 8).
struct CharacterState {
  BodyId body = kInvalidBodyId;
  bool attached = false;
  bool grounded = false;
  bool slope_contact = false;    // steep-slope contact (sliding)
  bool ceiling_contact = false;  // ceiling hit in the last phase
  bool stuck = false;            // depenetration budget exhausted
  BodyId ground_body = kInvalidBodyId;
  Vec3 ground_normal{0.0f, 1.0f, 0.0f};
  double ground_slope_degrees = 0.0;
  SurfaceType ground_surface_type = SurfaceType::Generic;
  Vec3 velocity{};         // own velocity (relative to ground carry)
  // Own velocity with the grounded stick component removed
  // (the -normal stick_speed the grounded motor holds is a
  // contact-maintenance artifact, not locomotion momentum).
  // This is the velocity teleport policies act on (E-006
  // design section 20.2); equals `velocity` while airborne or
  // slope-sliding.
  Vec3 teleport_momentum_velocity{};
  Vec3 actual_velocity{};  // last step displacement / dt
  Vec3 carry_velocity{};   // ground carry applied last step
  std::uint64_t config_applied_step = 0;
  std::uint64_t steps_moved = 0;
  std::uint64_t contacts_total = 0;
  std::uint64_t pushes_total = 0;
  double last_push_impulse_ns = 0.0;
  std::uint64_t depenetration_failures = 0;
  std::uint64_t query_failures = 0;
  std::uint64_t jump_requests_ignored = 0;
  std::uint64_t landings = 0;
  double last_landing_impact_mps = 0.0;
  // Teleport integration (WF-WORLD-001 E-006): commits applied
  // to this character through the step-boundary queue. The
  // applied velocity is the own velocity right after policy
  // application at the boundary (the audit counterpart of the
  // world-layer applied_velocity for character actors).
  std::uint64_t teleports_total = 0;
  std::uint64_t last_teleport_step = 0;
  int last_teleport_policy = -1;  // TeleportVelocityPolicy, -1 = none
  Vec3 last_teleport_applied_velocity{};
  world::WorldPosition last_teleport_position{};
  // Probe geometry currently in force (refreshed on orientation
  // change; shape-local attach values until then).
  double probe_footprint_radius_m = 0.0;
  double probe_bottom_offset_m = 0.0;
};

enum class CharacterEventKind {
  Contact,               // sweep/overlap contact (policy-gated)
  Pushed,                // bounded push impulse applied
  Landed,                // airborne -> grounded (impact recorded)
  LeftGround,            // grounded -> airborne (jump or walk-off)
  DepenetrationFailed,   // push-out budget exhausted; character held
  QueryFailed,           // exact query hard failure; character held
  Detached,              // controller removed (body destroyed/detach)
  Teleported,            // step-boundary teleport commit applied (E-006)
};

const char* to_string(CharacterEventKind kind);

struct CharacterContactEvent {
  CharacterEventKind kind = CharacterEventKind::Contact;
  std::uint64_t step_index = 0;
  BodyId character = kInvalidBodyId;
  BodyId other = kInvalidBodyId;  // kInvalidBodyId for lifecycle kinds
  world::WorldPosition point{};
  Vec3 normal{};  // target surface normal toward the character
  double impulse_ns = 0.0;        // Pushed: applied impulse magnitude
  double closing_speed_mps = 0.0;  // approach speed along -normal
  double impact_speed_mps = 0.0;   // Landed: |vertical velocity|
  ErrorCode error_code = ErrorCode::Ok;  // QueryFailed: named failure
  int teleport_policy = -1;  // Teleported: TeleportVelocityPolicy
};

}  // namespace wf::physics
