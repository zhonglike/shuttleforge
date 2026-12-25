#pragma once

// WEFTFORGE physics: configurable solver settings (WF-M5-001 ADR
// revision, ADR-0012 section 10 as amended by the GPT ADR review).
//
// Solver tuning values are configuration, never hardcoded constants
// scattered through solver code. A PhysicsWorld owns an active
// SolverSettings; changes are validated and applied at a step
// boundary, and the step at which they took effect is recorded so
// benchmarks and replays can state the exact values used. The
// defaults below are starting values: they become "stable defaults"
// only after the WF-M5-004 acceptance scenes pass (static ground,
// slopes, multi-body stacks, 10-box tower, 5x5 pyramid, mass ratios,
// high-speed impacts, long sleep/wake cycles).
//
// SKELETON SCOPE: settings storage, validation, and step-boundary
// application land now; the solver that consumes them lands in
// WF-M5-004/005.

#include <cstdint>

#include "weftforge/core/result.h"

namespace wf::physics {

struct SolverSettings {
  float contact_slop_m = 0.005f;            // tolerated penetration before correction
  float position_correction_beta = 0.3f;    // split-impulse correction fraction/step
  std::uint32_t velocity_iterations = 64;
  std::uint32_t position_iterations = 7;
  float sleep_linear_speed_mps = 0.05f;
  float sleep_angular_speed_radps = 0.05f;
  double sleep_delay_seconds = 0.5;         // sustained below-threshold time to sleep
  float restitution_threshold_mps = 1.0f;   // below this impact speed, restitution = 0
  float max_linear_speed_mps = 200.0f;      // explosion guard (counted, never silent)
  float max_angular_speed_radps = 100.0f;
  std::uint32_t max_ccd_substeps = 4;       // TOI substep cap for fast bodies
  // WF-M5-005 solver fields (design section 9).
  float linear_damping = 0.0f;              // 1/s, [0, 10]
  float angular_damping = 0.0f;             // 1/s, [0, 10]
  float max_position_correction_m = 0.2f;   // per-point correction cap, (0, 1]
  float wake_impulse_threshold_ns = 0.0f;   // 0 = derive from sleep speed/mass
  bool enable_warm_starting = true;
  bool enable_sleeping = true;

  bool operator==(const SolverSettings& other) const {
    return contact_slop_m == other.contact_slop_m &&
           position_correction_beta == other.position_correction_beta &&
           velocity_iterations == other.velocity_iterations &&
           position_iterations == other.position_iterations &&
           sleep_linear_speed_mps == other.sleep_linear_speed_mps &&
           sleep_angular_speed_radps == other.sleep_angular_speed_radps &&
           sleep_delay_seconds == other.sleep_delay_seconds &&
           restitution_threshold_mps == other.restitution_threshold_mps &&
           max_linear_speed_mps == other.max_linear_speed_mps &&
           max_angular_speed_radps == other.max_angular_speed_radps &&
           max_ccd_substeps == other.max_ccd_substeps &&
           linear_damping == other.linear_damping &&
           angular_damping == other.angular_damping &&
           max_position_correction_m == other.max_position_correction_m &&
           wake_impulse_threshold_ns == other.wake_impulse_threshold_ns &&
           enable_warm_starting == other.enable_warm_starting &&
           enable_sleeping == other.enable_sleeping;
  }
  bool operator!=(const SolverSettings& other) const { return !(*this == other); }
};

// Named validation: every out-of-range field is an InvalidArgument
// naming the field. Ranges are sanity bounds, not tuning advice.
Status validate_solver_settings(const SolverSettings& settings);

// Named profiles. Profiles are starting points for scene setup; the
// active values in a world are always queryable and recorded.
SolverSettings solver_settings_default();
SolverSettings solver_settings_high_precision();  // more iterations, tighter slop
SolverSettings solver_settings_performance();     // fewer iterations, looser slop

}  // namespace wf::physics
