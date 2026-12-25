// WEFTFORGE physics: solver settings validation and profiles
// (WF-M5-001 ADR revision, ADR-0012 section 10).

#include "weftforge/physics/solver_settings.h"

#include <cmath>

namespace wf::physics {

Status validate_solver_settings(const SolverSettings& s) {
  auto invalid = [](const char* field, const char* rule) {
    return make_error(ErrorCode::InvalidArgument,
                      std::string("solver setting ") + field + " " + rule);
  };
  if (!std::isfinite(s.contact_slop_m) || s.contact_slop_m < 0.0f || s.contact_slop_m > 0.1f) {
    return invalid("contact_slop_m", "must be finite and within [0, 0.1] m");
  }
  if (!std::isfinite(s.position_correction_beta) || s.position_correction_beta <= 0.0f ||
      s.position_correction_beta > 1.0f) {
    return invalid("position_correction_beta", "must be finite and within (0, 1]");
  }
  if (s.velocity_iterations == 0 || s.velocity_iterations > 256) {
    return invalid("velocity_iterations", "must be within [1, 256]");
  }
  if (s.position_iterations == 0 || s.position_iterations > 256) {
    return invalid("position_iterations", "must be within [1, 256]");
  }
  if (!std::isfinite(s.sleep_linear_speed_mps) || s.sleep_linear_speed_mps < 0.0f) {
    return invalid("sleep_linear_speed_mps", "must be finite and >= 0");
  }
  if (!std::isfinite(s.sleep_angular_speed_radps) || s.sleep_angular_speed_radps < 0.0f) {
    return invalid("sleep_angular_speed_radps", "must be finite and >= 0");
  }
  if (!std::isfinite(s.sleep_delay_seconds) || s.sleep_delay_seconds < 0.0) {
    return invalid("sleep_delay_seconds", "must be finite and >= 0");
  }
  if (!std::isfinite(s.restitution_threshold_mps) || s.restitution_threshold_mps < 0.0f) {
    return invalid("restitution_threshold_mps", "must be finite and >= 0");
  }
  if (!std::isfinite(s.max_linear_speed_mps) || s.max_linear_speed_mps <= 0.0f) {
    return invalid("max_linear_speed_mps", "must be finite and > 0");
  }
  if (!std::isfinite(s.max_angular_speed_radps) || s.max_angular_speed_radps <= 0.0f) {
    return invalid("max_angular_speed_radps", "must be finite and > 0");
  }
  if (s.max_ccd_substeps == 0 || s.max_ccd_substeps > 64) {
    return invalid("max_ccd_substeps", "must be within [1, 64]");
  }
  if (!std::isfinite(s.linear_damping) || s.linear_damping < 0.0f || s.linear_damping > 10.0f) {
    return invalid("linear_damping", "must be finite and within [0, 10] 1/s");
  }
  if (!std::isfinite(s.angular_damping) || s.angular_damping < 0.0f ||
      s.angular_damping > 10.0f) {
    return invalid("angular_damping", "must be finite and within [0, 10] 1/s");
  }
  if (!std::isfinite(s.max_position_correction_m) || s.max_position_correction_m <= 0.0f ||
      s.max_position_correction_m > 1.0f) {
    return invalid("max_position_correction_m", "must be finite and within (0, 1] m");
  }
  if (!std::isfinite(s.wake_impulse_threshold_ns) || s.wake_impulse_threshold_ns < 0.0f ||
      s.wake_impulse_threshold_ns > 1.0e6f) {
    return invalid("wake_impulse_threshold_ns", "must be finite and within [0, 1e6] N*s");
  }
  return ok_status();
}

SolverSettings solver_settings_default() { return SolverSettings{}; }

SolverSettings solver_settings_high_precision() {
  SolverSettings s;
  s.contact_slop_m = 0.002f;
  s.position_correction_beta = 0.15f;
  s.velocity_iterations = 16;
  s.position_iterations = 6;
  s.max_ccd_substeps = 8;
  return s;
}

SolverSettings solver_settings_performance() {
  SolverSettings s;
  s.contact_slop_m = 0.01f;
  s.position_correction_beta = 0.25f;
  s.velocity_iterations = 4;
  s.position_iterations = 2;
  s.max_ccd_substeps = 2;
  return s;
}

}  // namespace wf::physics
