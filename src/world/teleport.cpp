// WEFTFORGE world: teleport pure logic (WF-WORLD-001).
// State machine, request validation, velocity/footprint resolution
// and the destination chunk set. The TeleportService runtime is in
// teleport_service.cpp; nothing here moves an Actor.

#include "weftforge/world/teleport.h"

#include <algorithm>
#include <cmath>

namespace wf::world {

bool is_terminal(TeleportState state) {
  return state == TeleportState::Completed || state == TeleportState::Failed ||
         state == TeleportState::Cancelled;
}

bool is_valid_transition(TeleportState from, TeleportState to) {
  if (is_terminal(from)) return false;
  if (to == TeleportState::Failed || to == TeleportState::Cancelled) return true;
  switch (from) {
    case TeleportState::Requested:
      return to == TeleportState::PreparingDestination;
    case TeleportState::PreparingDestination:
      // QueuedForCommit is reachable directly when the destination is
      // already fully resident.
      return to == TeleportState::WaitingForStreaming ||
             to == TeleportState::QueuedForCommit;
    case TeleportState::WaitingForStreaming:
      return to == TeleportState::QueuedForCommit;
    case TeleportState::QueuedForCommit:
      // WaitingForStreaming is reachable again when the commit-time
      // readiness recheck finds a required chunk was unloaded while
      // queued (design §5 step 1: re-wait, do not fail).
      return to == TeleportState::Completed ||
             to == TeleportState::WaitingForStreaming;
    default:
      return false;
  }
}

Status apply_transition(TeleportState& state, TeleportState next) {
  if (!is_valid_transition(state, next)) {
    return make_error(ErrorCode::InvalidArgument,
                      "illegal teleport state transition");
  }
  state = next;
  return ok_status();
}

namespace {

bool finite(double v) { return std::isfinite(v); }
bool finite(float v) { return std::isfinite(v); }

}  // namespace

Status validate_teleport_request(const TeleportRequest& request,
                                 const TeleportValidationContext& context) {
  if (!request.actor.valid()) {
    return make_error(ErrorCode::InvalidArgument, "teleport actor id is invalid");
  }
  if (!context.actor_exists) {
    return make_error(ErrorCode::NotFound, "teleport actor does not exist");
  }
  if (!finite(request.destination.x) || !finite(request.destination.y) ||
      !finite(request.destination.z)) {
    return make_error(ErrorCode::InvalidArgument,
                      "teleport destination is not finite");
  }
  if (request.footprint.radius_m.has_value() &&
      (!finite(*request.footprint.radius_m) || *request.footprint.radius_m < 0.0)) {
    return make_error(ErrorCode::InvalidArgument,
                      "teleport footprint.radius_m must be finite and >= 0");
  }
  if (!finite(request.timeout_seconds) || request.timeout_seconds <= 0.0) {
    return make_error(ErrorCode::InvalidArgument,
                      "teleport timeout_seconds must be finite and > 0");
  }
  switch (request.velocity_policy) {
    case VelocityPolicyKind::PreserveWorldVelocity:
    case VelocityPolicyKind::ClearVelocity:
    case VelocityPolicyKind::SetVelocity:
    case VelocityPolicyKind::TransformVelocity:
      break;
    default:
      return make_error(ErrorCode::InvalidArgument,
                        "teleport velocity_policy is not a known policy");
  }
  if (request.velocity_policy == VelocityPolicyKind::SetVelocity &&
      (!finite(request.set_velocity.x) || !finite(request.set_velocity.y) ||
       !finite(request.set_velocity.z) ||
       !finite(request.set_angular_velocity.x) ||
       !finite(request.set_angular_velocity.y) ||
       !finite(request.set_angular_velocity.z))) {
    return make_error(ErrorCode::InvalidArgument,
                      "teleport set_velocity/set_angular_velocity is not finite");
  }
  const Quat& q = request.target_orientation;
  if (!finite(q.x) || !finite(q.y) || !finite(q.z) || !finite(q.w)) {
    return make_error(ErrorCode::InvalidArgument,
                      "teleport target_orientation is not finite");
  }
  const double norm = std::sqrt(static_cast<double>(q.x) * q.x +
                                static_cast<double>(q.y) * q.y +
                                static_cast<double>(q.z) * q.z +
                                static_cast<double>(q.w) * q.w);
  if (std::abs(norm - 1.0) > 1e-3) {
    return make_error(ErrorCode::InvalidArgument,
                      "teleport target_orientation is not unit length");
  }
  if (!finite(request.landing_search_radius_m) ||
      request.landing_search_radius_m < 0.0) {
    return make_error(ErrorCode::InvalidArgument,
                      "teleport landing_search_radius_m must be finite and >= 0");
  }
  return ok_status();
}

const char* to_string(LandingGrade grade) {
  switch (grade) {
    case LandingGrade::Unknown:
      return "unknown";
    case LandingGrade::GroundOnly:
      return "ground_only";
    case LandingGrade::PhysicsValidated:
      return "physics_validated";
    case LandingGrade::CallerAcceptedRisk:
      return "caller_accepted_risk";
  }
  return "unknown";
}

const char* to_string(FootprintSource source) {
  switch (source) {
    case FootprintSource::Explicit:
      return "explicit";
    case FootprintSource::AdapterDefault:
      return "adapter_default";
    case FootprintSource::PhaseBCDefault:
      return "phase_bc_default";
  }
  return "phase_bc_default";
}

double resolve_footprint(const TeleportFootprint& footprint,
                         std::optional<double> adapter_default,
                         FootprintSource& source_out) {
  if (footprint.radius_m.has_value()) {
    source_out = FootprintSource::Explicit;
    return *footprint.radius_m;
  }
  if (adapter_default.has_value() && std::isfinite(*adapter_default) &&
      *adapter_default >= 0.0) {
    source_out = FootprintSource::AdapterDefault;
    return *adapter_default;
  }
  source_out = FootprintSource::PhaseBCDefault;
  return 0.0;
}

const char* to_string(VelocityPolicyKind policy) {
  switch (policy) {
    case VelocityPolicyKind::PreserveWorldVelocity:
      return "preserve_world_velocity";
    case VelocityPolicyKind::ClearVelocity:
      return "clear_velocity";
    case VelocityPolicyKind::SetVelocity:
      return "set_velocity";
    case VelocityPolicyKind::TransformVelocity:
      return "transform_velocity";
  }
  return "unknown_velocity_policy";
}

Vec3 resolve_velocity(VelocityPolicyKind policy, const Vec3& current,
                      const Vec3& set_value, const Quat& from_orientation,
                      const Quat& to_orientation) {
  switch (policy) {
    case VelocityPolicyKind::PreserveWorldVelocity:
      return current;
    case VelocityPolicyKind::ClearVelocity:
      return Vec3{};
    case VelocityPolicyKind::SetVelocity:
      return set_value;
    case VelocityPolicyKind::TransformVelocity: {
      // delta = to * inverse(from); rotate the world-frame
      // velocity by the orientation change (WF-M5-005 physics
      // commit applies the identical rotation at the step
      // boundary; this resolution is the world-layer record of
      // the same value, cross-checked by E-005 tests).
      const Quat from = from_orientation.normalized();
      const Quat to = to_orientation.normalized();
      const Quat delta = to * Quat{-from.x, -from.y, -from.z, from.w};
      return delta.rotate(current);
    }
  }
  return Vec3{};
}

Vec3 resolve_velocity(VelocityPolicyKind policy, const Vec3& current,
                      const Vec3& set_value) {
  // No orientation context: Transform cannot rotate and degrades
  // to Preserve by contract (the service always calls the full
  // overload with the adapter-reported current orientation).
  if (policy == VelocityPolicyKind::TransformVelocity) return current;
  return resolve_velocity(policy, current, set_value, Quat{}, Quat{});
}

std::vector<ChunkCoord> required_chunks(const WorldPosition& destination,
                                        double footprint_radius_m) {
  const ChunkCoord home = chunk_of(destination);
  if (!std::isfinite(footprint_radius_m) || footprint_radius_m <= 0.0) {
    return {home};
  }
  // Candidate window: chunks whose rectangle can be within the
  // footprint radius (same candidate-unit rule as streaming).
  const std::int64_t units = candidate_units(footprint_radius_m);
  std::vector<ChunkCoord> out;
  for (std::int64_t dz = -units; dz <= units; ++dz) {
    for (std::int64_t dx = -units; dx <= units; ++dx) {
      const ChunkCoord coord{home.cx + static_cast<std::int32_t>(dx),
                             home.cz + static_cast<std::int32_t>(dz)};
      if (chunk_rect_distance(coord, destination) <= footprint_radius_m) {
        out.push_back(coord);
      }
    }
  }
  std::sort(out.begin(), out.end());
  return out;
}

}  // namespace wf::world
