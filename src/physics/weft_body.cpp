// WEFTFORGE physics: WEFT BODY character controller (WF-M5-006;
// design: docs/design/M5_006_BODY_DESIGN.md).
//
// The controller runs in the step query phase (after the step's
// broadphase generation and contacts are published, ADR-0012
// section 7 rule 4). All collision judgement is WF-M5-004 exact
// geometry (shapecast_pair / overlap_pair) over WF-M5-003
// candidate screening; the controller owns no private index and
// writes no other body's state except through the formal impulse
// channel. Deterministic: characters process in BodyId order,
// candidates sort by BodyId, sweep ties break by (distance,
// BodyId), single-threaded phase (worker-count independent).

#include "weftforge/physics/weft_body.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <map>
#include <optional>
#include <utility>
#include <vector>

#include "rigid_solver_internal.h"
#include "weftforge/physics/physics_world.h"

namespace wf::physics {

namespace {

using detail::Quatd;
using detail::Vec3d;

constexpr double kPi = 3.14159265358979323846;
constexpr double kGroundToleranceM = 0.02;
constexpr double kMaxSinkageM = 0.6;
constexpr double kCeilingNormalY = -0.5;
constexpr double kPenetrationEpsilonM = 1e-6;
constexpr double kResidualPenetrationM = 1e-4;

bool finite_double(double v) { return std::isfinite(v); }

Vec3d to_vec3d(const std::array<double, 3>& a) { return {a[0], a[1], a[2]}; }
std::array<double, 3> from_vec3d(const Vec3d& v) { return {v.x, v.y, v.z}; }

Vec3d normalized_or_zero(const Vec3d& v) {
  const double len = v.length();
  if (len <= 0.0) return Vec3d{};
  return v * (1.0 / len);
}

// Moves `current` toward `target` by at most max_delta (vector
// approach; the locomotion acceleration primitive).
Vec3d approach(const Vec3d& current, const Vec3d& target, double max_delta) {
  const Vec3d delta = target - current;
  const double len = delta.length();
  if (len <= max_delta || len <= 0.0) return target;
  return current + delta * (max_delta / len);
}

double clampd(double v, double lo, double hi) {
  return std::max(lo, std::min(hi, v));
}

struct SurfaceFactors {
  double support_factor = 1.0;
  double sinkage_m = 0.0;
  double effective_max_speed = 0.0;
  double mu_static = 0.5;
  double mu_dynamic = 0.5;
};

SurfaceFactors surface_factors(const SurfaceMaterial& sample,
                               const CharacterConfig& config) {
  SurfaceFactors out;
  out.support_factor =
      clampd(sample.support_strength * (0.5 + 0.5 * sample.compaction), 0.05, 1.0);
  out.sinkage_m = clampd(sample.surface_depth_m * sample.deformation_response *
                             (1.0 - sample.support_strength),
                         0.0, kMaxSinkageM);
  out.effective_max_speed =
      config.max_speed_mps * (1.0 - 0.5 * clampd(out.sinkage_m / 0.3, 0.0, 1.0));
  out.mu_static = sample.friction_static;
  out.mu_dynamic = sample.friction_dynamic;
  return out;
}

bool castable_kind(ShapeKind kind) {
  return kind == ShapeKind::Sphere || kind == ShapeKind::Box ||
         kind == ShapeKind::Capsule || kind == ShapeKind::ConvexHull ||
         kind == ShapeKind::Compound;
}

}  // namespace

Status validate_character_config(const CharacterConfig& config) {
  auto bad = [](const char* field) {
    return make_error(ErrorCode::InvalidArgument,
                      std::string("character config field out of range: ") + field);
  };
  if (!finite_double(config.max_speed_mps) || config.max_speed_mps <= 0.0 ||
      config.max_speed_mps > 100.0)
    return bad("max_speed_mps");
  if (!finite_double(config.max_acceleration_mps2) ||
      config.max_acceleration_mps2 <= 0.0 || config.max_acceleration_mps2 > 1000.0)
    return bad("max_acceleration_mps2");
  if (!finite_double(config.air_acceleration_mps2) ||
      config.air_acceleration_mps2 <= 0.0 || config.air_acceleration_mps2 > 1000.0)
    return bad("air_acceleration_mps2");
  if (!finite_double(config.jump_speed_mps) || config.jump_speed_mps < 0.0 ||
      config.jump_speed_mps > 50.0)
    return bad("jump_speed_mps");
  if (!finite_double(config.gravity_scale) || config.gravity_scale < 0.0 ||
      config.gravity_scale > 10.0)
    return bad("gravity_scale");
  if (!finite_double(config.max_fall_speed_mps) ||
      config.max_fall_speed_mps <= 0.0 || config.max_fall_speed_mps > 500.0)
    return bad("max_fall_speed_mps");
  if (!finite_double(config.max_slope_degrees) || config.max_slope_degrees < 0.0 ||
      config.max_slope_degrees > 89.0)
    return bad("max_slope_degrees");
  if (!finite_double(config.step_height_m) || config.step_height_m < 0.0 ||
      config.step_height_m > 2.0)
    return bad("step_height_m");
  if (!finite_double(config.snap_distance_m) || config.snap_distance_m < 0.0 ||
      config.snap_distance_m > 2.0)
    return bad("snap_distance_m");
  if (!finite_double(config.skin_width_m) || config.skin_width_m <= 0.0 ||
      config.skin_width_m > 0.1)
    return bad("skin_width_m");
  if (!finite_double(config.mass_kg) || config.mass_kg <= 0.0 ||
      config.mass_kg > 1e5)
    return bad("mass_kg");
  if (config.max_slide_iterations < 1 || config.max_slide_iterations > 8)
    return bad("max_slide_iterations");
  if (!finite_double(config.stick_speed_mps) || config.stick_speed_mps < 0.0 ||
      config.stick_speed_mps > 20.0)
    return bad("stick_speed_mps");
  return ok_status();
}

Status validate_character_input(const CharacterInput& input) {
  if (!std::isfinite(input.wish_velocity.x) ||
      !std::isfinite(input.wish_velocity.y) ||
      !std::isfinite(input.wish_velocity.z)) {
    return make_error(ErrorCode::InvalidArgument,
                      "character wish velocity must be finite");
  }
  return ok_status();
}

const char* to_string(CharacterEventKind kind) {
  switch (kind) {
    case CharacterEventKind::Contact: return "Contact";
    case CharacterEventKind::Pushed: return "Pushed";
    case CharacterEventKind::Landed: return "Landed";
    case CharacterEventKind::LeftGround: return "LeftGround";
    case CharacterEventKind::DepenetrationFailed: return "DepenetrationFailed";
    case CharacterEventKind::QueryFailed: return "QueryFailed";
    case CharacterEventKind::Detached: return "Detached";
    case CharacterEventKind::Teleported: return "Teleported";
  }
  return "Unknown";
}

// --- Controller registry API -------------------------------------------------

Status PhysicsWorld::attach_character(BodyId id, const CharacterConfig& config) {
  if (Status status = require_running(); !status) return status;
  if (Status status = validate_character_config(config); !status) return status;
  auto it = bodies_.find(id);
  if (it == bodies_.end()) {
    return make_error(ErrorCode::NotFound, "body id is not registered");
  }
  if (characters_.find(id) != characters_.end()) {
    return make_error(ErrorCode::AlreadyExists,
                      "character controller is already attached to this body");
  }
  const BodyDesc& desc = it->second.desc;
  if (!desc.character) {
    return make_error(ErrorCode::InvalidArgument,
                      "WEFT BODY attaches only to character bodies "
                      "(BodyDesc.character)");
  }
  if (desc.type != BodyType::Kinematic) {
    return make_error(ErrorCode::InvalidArgument,
                      "character bodies must be Kinematic (WEFT BODY is a "
                      "kinematic controller)");
  }
  if (!desc.shape.valid()) {
    return make_error(ErrorCode::InvalidArgument,
                      "character body has no collision shape");
  }
  auto cooked = cooked_shape(desc.shape);
  if (!cooked) return cooked.error();
  if (!castable_kind(cooked.value()->kind)) {
    return make_error(ErrorCode::InvalidArgument,
                      "character shape must be a cast volume "
                      "(Sphere/Box/Capsule/ConvexHull/Compound); surface "
                      "shapes cannot be swept");
  }
  CharacterRecord record;
  record.config = config;
  record.config_applied_step = step_index_ + 1;
  record.own_velocity = from_vec3d(detail::to_d(desc.linear_velocity));
  auto inserted = characters_.emplace(id, record);
  refresh_character_probe_geometry(id, inserted.first->second);
  wake_region_locked(world::chunk_of(desc.position),
                     RegionWakeReason::CharacterActivity);
  if (auto bit = bodies_.find(id); bit != bodies_.end()) {
    refresh_body_save_fingerprint(bit->second);  // WF-M5-008 P2
  }
  return ok_status();
}

void PhysicsWorld::refresh_character_probe_geometry(BodyId id,
                                                    CharacterRecord& record) {
  auto bit = bodies_.find(id);
  if (bit == bodies_.end()) return;
  auto cooked = cooked_shape(bit->second.desc.shape);
  if (!cooked) return;
  const ShapeBounds& bounds = cooked.value()->bounds;
  const Quatd orientation = Quatd::from_f(bit->second.desc.orientation);
  double footprint = 0.05;
  double bottom = 0.05;
  for (int corner = 0; corner < 8; ++corner) {
    const Vec3d local{(corner & 1) ? bounds.max.x : bounds.min.x,
                      (corner & 2) ? bounds.max.y : bounds.min.y,
                      (corner & 4) ? bounds.max.z : bounds.min.z};
    const Vec3d rotated = orientation.rotate(local);
    footprint = std::max({footprint, std::abs(rotated.x), std::abs(rotated.z)});
    bottom = std::max(bottom, -rotated.y);
  }
  record.footprint_radius_m = footprint;
  record.bottom_offset_m = bottom;
}

Result<CharacterConfig> PhysicsWorld::character_config(BodyId id) const {
  auto it = characters_.find(id);
  if (it == characters_.end()) {
    return make_error(ErrorCode::NotFound,
                      "no character controller is attached to this body");
  }
  return it->second.config;
}

Status PhysicsWorld::detach_character(BodyId id) {
  if (Status status = require_running(); !status) return status;
  auto it = characters_.find(id);
  if (it == characters_.end()) {
    return make_error(ErrorCode::NotFound,
                      "no character controller is attached to this body");
  }
  characters_.erase(it);
  // The controller owned the body's velocity while attached;
  // detach leaves a stationary plain kinematic body (gameplay
  // may script velocity again explicitly).
  if (auto bit = bodies_.find(id); bit != bodies_.end()) {
    bit->second.desc.linear_velocity = Vec3{};
  }
  CharacterContactEvent event;
  event.kind = CharacterEventKind::Detached;
  event.step_index = step_index_;
  event.character = id;
  character_events_.push_back(event);
  if (auto bit = bodies_.find(id); bit != bodies_.end()) {
    refresh_body_save_fingerprint(bit->second);  // WF-M5-008 P2
  }
  return ok_status();
}

Status PhysicsWorld::set_character_config(BodyId id,
                                          const CharacterConfig& config) {
  if (Status status = require_running(); !status) return status;
  if (Status status = validate_character_config(config); !status) return status;
  auto it = characters_.find(id);
  if (it == characters_.end()) {
    return make_error(ErrorCode::NotFound,
                      "no character controller is attached to this body");
  }
  it->second.config = config;
  it->second.config_applied_step = step_index_ + 1;
  if (auto bit = bodies_.find(id); bit != bodies_.end()) {
    refresh_body_save_fingerprint(bit->second);  // WF-M5-008 P2
  }
  return ok_status();
}

Status PhysicsWorld::set_character_input(BodyId id, const CharacterInput& input) {
  if (Status status = require_running(); !status) return status;
  if (Status status = validate_character_input(input); !status) return status;
  auto it = characters_.find(id);
  if (it == characters_.end()) {
    return make_error(ErrorCode::NotFound,
                      "no character controller is attached to this body");
  }
  it->second.input = input;
  if (input.wish_velocity.x != 0.0f || input.wish_velocity.y != 0.0f ||
      input.wish_velocity.z != 0.0f || input.jump_requested) {
    if (auto body_it = bodies_.find(id); body_it != bodies_.end()) {
      wake_region_locked(world::chunk_of(body_it->second.desc.position),
                         RegionWakeReason::CharacterActivity);
    }
  }
  if (auto bit = bodies_.find(id); bit != bodies_.end()) {
    refresh_body_save_fingerprint(bit->second);  // WF-M5-008 P2
  }
  return ok_status();
}

Result<CharacterState> PhysicsWorld::character_state(BodyId id) const {
  auto it = characters_.find(id);
  if (it == characters_.end()) {
    return make_error(ErrorCode::NotFound,
                      "no character controller is attached to this body");
  }
  const CharacterRecord& record = it->second;
  CharacterState state;
  state.body = id;
  state.attached = true;
  state.grounded = record.grounded;
  state.slope_contact = record.slope_contact;
  state.ceiling_contact = record.ceiling_contact;
  state.stuck = record.stuck;
  state.ground_body = record.ground_body;
  state.ground_normal = record.ground_normal;
  state.ground_slope_degrees = record.ground_slope_degrees;
  state.ground_surface_type = record.ground_surface_type;
  state.velocity = detail::to_f(to_vec3d(record.own_velocity));
  {
    // Teleport momentum: strip the grounded stick component
    // (own velocity's normal part while grounded is exactly
    // the motor's -normal stick, not momentum).
    Vec3d momentum = to_vec3d(record.own_velocity);
    if (record.grounded) {
      const Vec3d n = detail::to_d(record.ground_normal);
      momentum = momentum - n * momentum.dot(n);
    }
    state.teleport_momentum_velocity = detail::to_f(momentum);
  }
  state.actual_velocity = detail::to_f(to_vec3d(record.actual_velocity));
  state.carry_velocity = detail::to_f(to_vec3d(record.carry_velocity));
  state.config_applied_step = record.config_applied_step;
  state.steps_moved = record.steps_moved;
  state.contacts_total = record.contacts_total;
  state.pushes_total = record.pushes_total;
  state.last_push_impulse_ns = record.last_push_impulse_ns;
  state.depenetration_failures = record.depenetration_failures;
  state.query_failures = record.query_failures;
  state.jump_requests_ignored = record.jump_requests_ignored;
  state.landings = record.landings;
  state.last_landing_impact_mps = record.last_landing_impact_mps;
  state.teleports_total = record.teleports_total;
  state.last_teleport_step = record.last_teleport_step;
  state.last_teleport_policy = record.last_teleport_policy;
  state.last_teleport_applied_velocity =
      detail::to_f(to_vec3d(record.last_teleport_applied_velocity));
  state.last_teleport_position = record.last_teleport_position;
  state.probe_footprint_radius_m = record.footprint_radius_m;
  state.probe_bottom_offset_m = record.bottom_offset_m;
  return state;
}

Status PhysicsWorld::apply_character_impulse(BodyId id, const Vec3& impulse_ns) {
  if (Status status = require_running(); !status) return status;
  if (!std::isfinite(impulse_ns.x) || !std::isfinite(impulse_ns.y) ||
      !std::isfinite(impulse_ns.z)) {
    return make_error(ErrorCode::InvalidArgument, "impulse must be finite");
  }
  auto it = characters_.find(id);
  if (it == characters_.end()) {
    return make_error(ErrorCode::NotFound,
                      "no character controller is attached to this body");
  }
  CharacterRecord& record = it->second;
  const double inv_mass = 1.0 / record.config.mass_kg;
  record.own_velocity[0] += impulse_ns.x * inv_mass;
  record.own_velocity[1] += impulse_ns.y * inv_mass;
  record.own_velocity[2] += impulse_ns.z * inv_mass;
  if (auto body_it = bodies_.find(id); body_it != bodies_.end()) {
    wake_region_locked(world::chunk_of(body_it->second.desc.position),
                       RegionWakeReason::CharacterActivity);
    refresh_body_save_fingerprint(body_it->second);  // WF-M5-008 P2
  }
  return ok_status();
}

std::vector<CharacterContactEvent> PhysicsWorld::drain_character_events() {
  std::vector<CharacterContactEvent> out = std::move(character_events_);
  character_events_.clear();
  return out;
}

void PhysicsWorld::character_on_body_removed(BodyId id) {
  auto it = characters_.find(id);
  if (it == characters_.end()) return;
  characters_.erase(it);
  CharacterContactEvent event;
  event.kind = CharacterEventKind::Detached;
  event.step_index = step_index_;
  event.character = id;
  character_events_.push_back(event);
}

void PhysicsWorld::character_on_teleport(BodyId id,
                                         const TeleportCommitRequest& request,
                                         const Quat& old_orientation) {
  auto it = characters_.find(id);
  if (it == characters_.end()) return;
  CharacterRecord& record = it->second;
  // E-006 section 20.2: policies act on teleport momentum —
  // own velocity minus the grounded stick component (the
  // motor's -normal stick is contact maintenance, not
  // momentum; carrying it would fabricate a landing impact
  // and a spurious normal velocity at the destination).
  Vec3d momentum = to_vec3d(record.own_velocity);
  if (record.grounded) {
    const Vec3d n = detail::to_d(record.ground_normal);
    momentum = momentum - n * momentum.dot(n);
  }
  record.grounded = false;
  record.slope_contact = false;
  record.ceiling_contact = false;
  record.stuck = false;
  record.ground_body = kInvalidBodyId;
  record.edge_support_active = false;
  switch (request.velocity_policy) {
    case TeleportVelocityPolicy::Preserve:
      record.own_velocity = from_vec3d(momentum);
      break;
    case TeleportVelocityPolicy::Reset:
      record.own_velocity = {0.0, 0.0, 0.0};
      break;
    case TeleportVelocityPolicy::Set:
      record.own_velocity = from_vec3d(detail::to_d(request.set_velocity));
      break;
    case TeleportVelocityPolicy::Transform: {
      const Quatd delta =
          Quatd::from_f(request.orientation.normalized()) *
          Quatd::from_f(old_orientation).conjugate();
      record.own_velocity = from_vec3d(delta.rotate(momentum));
      break;
    }
  }
  // E-006 observability: the applied own velocity is the audit
  // counterpart of the world-layer applied_velocity for
  // character actors (design section 20.2). The Teleported
  // event precedes any Landed the re-probe emits this step;
  // no LeftGround is emitted (teleport is not locomotion
  // leaving the ground). Probe geometry follows the new
  // orientation. The jump edge is deliberately untouched: the
  // next character phase consumes it after the ground re-probe.
  ++record.teleports_total;
  ++character_teleports_total_;
  record.last_teleport_step = step_index_ + 1;
  record.last_teleport_policy = static_cast<int>(request.velocity_policy);
  record.last_teleport_applied_velocity = record.own_velocity;
  record.last_teleport_position = request.position;
  refresh_character_probe_geometry(id, record);
  CharacterContactEvent event;
  event.kind = CharacterEventKind::Teleported;
  event.step_index = step_index_ + 1;
  event.character = id;
  event.point = request.position;
  event.teleport_policy = record.last_teleport_policy;
  character_events_.push_back(event);
}

// --- Movement solve ----------------------------------------------------------

namespace {

// One screened collision candidate for the character phase.
struct Candidate {
  BodyId id = kInvalidBodyId;
  std::shared_ptr<const CookedShape> cooked;
  world::WorldPosition position{};
  Quat orientation{};
  BodyType type = BodyType::Static;
  ResolvedCharacterInteraction resolved;
  Vec3d lin_vel{};
  Vec3d ang_vel{};
  Vec3d com{};

  bool blocking() const {
    return resolved.mode != CharacterInteractionMode::Ignore;
  }
  Vec3d point_velocity(const Vec3d& world_point) const {
    return lin_vel + ang_vel.cross(world_point - com);
  }
};

struct CastHit {
  const Candidate* candidate = nullptr;
  double distance = 0.0;
  Vec3d normal{};        // target surface normal toward the character
  Vec3d point_world{};   // contact point in world space
  bool started_overlapping = false;
};

struct GroundInfo {
  BodyId body = kInvalidBodyId;
  double distance = 0.0;
  // Signed separation at the probe position (negative =
  // penetrating). The rest separation is skin - sinkage:
  // deformable surfaces rest with the capsule sunk sinkage
  // below the surface, so cast distance alone cannot express
  // the rest state.
  double separation = 0.0;
  Vec3d normal{0.0, 1.0, 0.0};
  Vec3d point_world{};
  SurfaceMaterial sample;
  SurfaceFactors factors;
  bool walkable = false;
  // Supporting-but-nonwalkable contact at a step edge with a
  // walkable top within one step height (see edge support in
  // the phase): grounded persistence, motor-driven climb.
  bool edge_support = false;
  // Owning copy of the hit candidate (probe candidate lists are
  // transient; GroundInfo outlives them within the phase).
  Candidate candidate;
  // Ground-body motion snapshot for carry computation (values,
  // never a pointer into a transient candidate list).
  Vec3d lin_vel{};
  Vec3d ang_vel{};
  Vec3d com{};

  Vec3d point_velocity(const Vec3d& world_point) const {
    return lin_vel + ang_vel.cross(world_point - com);
  }
};

}  // namespace

void PhysicsWorld::run_character_phase() {
  if (characters_.empty()) return;
  const auto started = std::chrono::steady_clock::now();
  // std::map iteration is BodyId order (deterministic). Collect
  // ids first: step_character may emit events but never mutates
  // the registry.
  std::vector<BodyId> ids;
  ids.reserve(characters_.size());
  for (const auto& [id, record] : characters_) {
    (void)record;
    ids.push_back(id);
  }
  for (BodyId id : ids) {
    auto cit = characters_.find(id);
    auto bit = bodies_.find(id);
    if (cit == characters_.end() || bit == bodies_.end()) continue;
    // WF-M5-007 Q2: a character whose home region is not
    // collidable (absent or StaticPending) is dormant — it does
    // not move, fall, or consume input until the region's
    // statics and restore are real.
    auto region_it = regions_.find(world::chunk_of(bit->second.desc.position));
    if (region_it == regions_.end() || !region_it->second.static_ready()) continue;
    step_character(id, bit->second, cit->second);
  }
  character_phase_ms_ =
      std::chrono::duration<double, std::milli>(
          std::chrono::steady_clock::now() - started)
          .count();
}

void PhysicsWorld::step_character(BodyId id, BodyRecord& body,
                                  CharacterRecord& record) {
  const CharacterConfig& cfg = record.config;
  const double dt = config_.step_seconds;
  const double g = std::abs(config_.gravity_y) * cfg.gravity_scale;
  const double skin = cfg.skin_width_m;
  const double cos_slope = std::cos(cfg.max_slope_degrees * kPi / 180.0);
  const std::uint64_t event_step = step_index_ + 1;

  const world::WorldPosition start_pos = body.desc.position;
  const Quat orientation = body.desc.orientation;
  const bool was_grounded = record.grounded;
  const bool jump = record.input.jump_requested;
  record.input.jump_requested = false;  // edge-triggered: consumed once
  record.ceiling_contact = false;

  auto emit_event = [&](CharacterEventKind kind, BodyId other,
                        const Vec3d& point, const Vec3d& normal) {
    CharacterContactEvent event;
    event.kind = kind;
    event.step_index = event_step;
    event.character = id;
    event.other = other;
    event.point = world::WorldPosition{point.x, point.y, point.z};
    event.normal = detail::to_f(normal);
    character_events_.push_back(event);
    return character_events_.size() - 1;
  };

  auto hold_position = [&](bool query_failed, ErrorCode code) {
    // Named failure: the character holds its phase-start
    // placement; actual velocity is zero for the step. Own
    // velocity is retained so the next step retries honestly.
    body.desc.position = start_pos;
    body.desc.linear_velocity = Vec3{};
    record.actual_velocity = {0.0, 0.0, 0.0};
    record.carry_velocity = {0.0, 0.0, 0.0};
    if (query_failed) {
      ++record.query_failures;
      ++character_query_failures_total_;
      const std::size_t idx = emit_event(CharacterEventKind::QueryFailed,
                                         kInvalidBodyId, detail::to_d(start_pos),
                                         Vec3d{0.0, 1.0, 0.0});
      character_events_[idx].error_code = code;
    }
  };

  // Dormant in an inactive region: no movement, input retained.
  if (regions_.find(world::chunk_of(start_pos)) == regions_.end()) {
    record.actual_velocity = {0.0, 0.0, 0.0};
    record.carry_velocity = {0.0, 0.0, 0.0};
    body.desc.linear_velocity = Vec3{};
    return;
  }

  // A stale own-shape cook version is a named query failure:
  // the broadphase generation excludes stale-version shapes,
  // so sweeping would silently pass through geometry. Hold
  // position until the shape is recooked and re-registered.
  if (body.desc.shape.version != shape_cook_version()) {
    hold_position(true, ErrorCode::ParseError);
    return;
  }
  auto cooked_result = cooked_shape(body.desc.shape);
  if (!cooked_result) {
    hold_position(true, cooked_result.error().code);
    return;
  }
  const std::shared_ptr<const CookedShape> char_cooked = cooked_result.value();
  auto half_result = shape_required_half_extents(body.desc.shape, orientation);
  if (!half_result) {
    hold_position(true, half_result.error().code);
    return;
  }
  const Vec3 char_half = half_result.value();

  // Candidate gathering over a swept segment. A candidate whose
  // cooked shape cannot be resolved (stale version, not ready)
  // is a named query failure, never a silent pass-through.
  auto gather_candidates = [&](const Vec3d& from, const Vec3d& to,
                               double margin,
                               std::vector<Candidate>& out) -> Status {
    out.clear();
    BroadphaseAabb bounds;
    bounds.min = world::WorldPosition{
        std::min(from.x, to.x) - char_half.x - margin,
        std::min(from.y, to.y) - char_half.y - margin,
        std::min(from.z, to.z) - char_half.z - margin};
    bounds.max = world::WorldPosition{
        std::max(from.x, to.x) + char_half.x + margin,
        std::max(from.y, to.y) + char_half.y + margin,
        std::max(from.z, to.z) + char_half.z + margin};
    AabbQuery query;
    query.bounds = bounds;
    query.filter.filter = body.desc.filter;
    query.filter.exclude_body = id;
    query.filter.include_sleeping = true;
    auto result = query_aabb(query);
    if (!result) return result.error();
    for (const SpatialQueryHit& hit : result.value().hits) {
      auto bit = bodies_.find(hit.body);
      if (bit == bodies_.end()) continue;
      const BodyRecord& other = bit->second;
      if (!other.desc.shape.valid()) continue;  // no collision geometry
      auto other_cooked = cooked_shape(other.desc.shape);
      if (!other_cooked) return other_cooked.error();
      auto resolved = resolve_character_interaction_for(hit.body);
      if (!resolved) return resolved.error();
      Candidate candidate;
      candidate.id = hit.body;
      candidate.cooked = other_cooked.value();
      candidate.position = other.desc.position;
      candidate.orientation = other.desc.orientation;
      candidate.type = other.desc.type;
      candidate.resolved = resolved.value();
      candidate.lin_vel = detail::to_d(other.desc.linear_velocity);
      candidate.ang_vel = detail::to_d(other.desc.angular_velocity);
      candidate.com = detail::to_d(other.desc.position) +
                      Quatd::from_f(other.desc.orientation)
                          .rotate(detail::to_d(other.com_local));
      out.push_back(std::move(candidate));
    }
    return ok_status();
  };

  auto make_instances = [&](const Vec3d& char_pos, const Candidate& candidate,
                            ShapeInstance& char_inst,
                            ShapeInstance& target_inst) {
    char_inst = ShapeInstance{char_cooked.get(), Vec3{0.0f, 0.0f, 0.0f},
                              orientation, 0};
    const Vec3d local = detail::to_d(candidate.position) - char_pos;
    target_inst = ShapeInstance{candidate.cooked.get(), detail::to_f(local),
                                candidate.orientation, 0};
  };

  // Earliest blocking cast hit along a segment; ties break by
  // (distance, BodyId) because candidates arrive BodyId-sorted
  // and only strictly nearer hits replace the incumbent.
  auto cast_segment = [&](const Vec3d& pos, const Vec3d& dir, double dist,
                          const std::vector<Candidate>& candidates,
                          std::optional<CastHit>& out) -> Status {
    out.reset();
    if (dist <= 0.0) return ok_status();
    for (const Candidate& candidate : candidates) {
      if (!candidate.blocking()) continue;
      ShapeInstance char_inst, target_inst;
      make_instances(pos, candidate, char_inst, target_inst);
      auto hit = shapecast_pair(char_inst, detail::to_f(dir),
                                static_cast<float>(dist), target_inst,
                                narrowphase_config_);
      if (!hit) return hit.error();
      if (!hit.value().has_value()) continue;
      const ShapeCastHit& h = hit.value().value();
      // A cast that starts overlapped but moves tangentially or
      // away from the surface does not block: a capsule resting
      // sunk into a deformable surface overlaps the ground
      // plane, and counting that overlap as a blocking hit
      // would freeze horizontal movement entirely.
      if (h.started_overlapping &&
          dir.dot(detail::to_d(h.normal)) >= 0.0) {
        continue;
      }
      if (out.has_value() && h.distance >= out->distance) continue;
      CastHit cast_hit;
      cast_hit.candidate = &candidate;
      cast_hit.distance = h.distance;
      cast_hit.normal = detail::to_d(h.normal);
      cast_hit.point_world = pos + detail::to_d(h.point);
      cast_hit.started_overlapping = h.started_overlapping;
      out = cast_hit;
    }
    return ok_status();
  };

  auto overlap_at = [&](const Vec3d& pos, const Candidate& candidate,
                        double& separation, Vec3d& normal) -> Status {
    ShapeInstance char_inst, target_inst;
    make_instances(pos, candidate, char_inst, target_inst);
    auto info = overlap_pair(char_inst, target_inst, narrowphase_config_);
    if (!info) return info.error();
    separation = info.value().separation;
    normal = detail::to_d(info.value().normal);
    return ok_status();
  };

  Vec3d pos = detail::to_d(start_pos);

  // --- Depenetration (bounded MTV push-out; all-or-nothing) ---
  {
    const Vec3d depen_start = pos;
    bool resolved_penetration = false;
    for (int iter = 0; iter < 4; ++iter) {
      // Re-gather each iteration: push-out may enter a new
      // body's neighborhood.
      std::vector<Candidate> candidates;
      if (Status status = gather_candidates(pos, pos, skin + 0.5, candidates);
          !status) {
        hold_position(true, status.error().code);
        return;
      }
      double deepest_sep = 0.0;
      Vec3d deepest_normal{};
      bool found = false;
      for (const Candidate& candidate : candidates) {
        if (!candidate.blocking()) continue;
        double separation = 0.0;
        Vec3d normal{};
        if (Status status = overlap_at(pos, candidate, separation, normal);
            !status) {
          hold_position(true, status.error().code);
          return;
        }
        // Deformable ground: resting sunk into the surface
        // layer is the rest state, not penetration to resolve.
        // The overlap normal points character -> target, so a
        // ground contact below has normal.y <= -cos_slope.
        double allowed = 0.0;
        if (normal.y <= -cos_slope) {
          const SurfaceMaterial sample = surface_sample_at(
              candidate.id,
              world::WorldPosition{pos.x, pos.y, pos.z},
              detail::to_f(normal * -1.0));
          allowed = surface_factors(sample, cfg).sinkage_m;
        }
        const double excess = separation + allowed;
        if (excess < -kPenetrationEpsilonM && excess < deepest_sep) {
          deepest_sep = excess;
          deepest_normal = normal;
          found = true;
        }
      }
      if (!found) {
        resolved_penetration = true;
        break;
      }
      // Overlap normal points character -> target; pushing the
      // character along -normal increases separation.
      pos -= deepest_normal * (-deepest_sep + skin);
    }
    if (!resolved_penetration) {
      // Budget exhausted: verify residual penetration before
      // declaring failure (the last push may have resolved it).
      std::vector<Candidate> candidates;
      if (Status status = gather_candidates(pos, pos, skin + 0.5, candidates);
          !status) {
        hold_position(true, status.error().code);
        return;
      }
      bool residual = false;
      for (const Candidate& candidate : candidates) {
        if (!candidate.blocking()) continue;
        double separation = 0.0;
        Vec3d normal{};
        if (Status status = overlap_at(pos, candidate, separation, normal);
            !status) {
          hold_position(true, status.error().code);
          return;
        }
        double allowed = 0.0;
        if (normal.y <= -cos_slope) {
          const SurfaceMaterial sample = surface_sample_at(
              candidate.id,
              world::WorldPosition{pos.x, pos.y, pos.z},
              detail::to_f(normal * -1.0));
          allowed = surface_factors(sample, cfg).sinkage_m;
        }
        if (separation + allowed < -kResidualPenetrationM) residual = true;
      }
      if (residual) {
        pos = depen_start;
        record.stuck = true;
        ++record.depenetration_failures;
        ++character_depenetration_failures_total_;
        emit_event(CharacterEventKind::DepenetrationFailed, kInvalidBodyId,
                   pos, Vec3d{0.0, 1.0, 0.0});
        body.desc.position = start_pos;
        body.desc.linear_velocity = Vec3{};
        record.actual_velocity = {0.0, 0.0, 0.0};
        record.carry_velocity = {0.0, 0.0, 0.0};
        return;
      }
    }
    record.stuck = false;
  }

  // --- Ground probe ----------------------------------------------------------
  auto probe_ground = [&](const Vec3d& at, double max_dist,
                          std::optional<GroundInfo>& out) -> Status {
    out.reset();
    std::vector<Candidate> candidates;
    if (Status status = gather_candidates(
            at, at + Vec3d{0.0, -max_dist, 0.0}, skin + 0.05, candidates);
        !status) {
      return status;
    }
    std::optional<CastHit> hit;
    if (Status status =
            cast_segment(at, Vec3d{0.0, -1.0, 0.0}, max_dist, candidates, hit);
        !status) {
      return status;
    }
    if (!hit.has_value()) return ok_status();
    GroundInfo info;
    info.body = hit->candidate->id;
    info.distance = hit->distance;
    info.normal = normalized_or_zero(hit->normal);
    if (info.normal.length_sq() <= 0.0) info.normal = Vec3d{0.0, 1.0, 0.0};
    info.point_world = hit->point_world;
    info.lin_vel = hit->candidate->lin_vel;
    info.ang_vel = hit->candidate->ang_vel;
    info.com = hit->candidate->com;
    info.candidate = *hit->candidate;
    {
      Vec3d onormal{};
      if (Status status =
              overlap_at(at, info.candidate, info.separation, onormal);
          !status) {
        return status;
      }
    }
    info.sample = surface_sample_at(
        hit->candidate->id,
        world::WorldPosition{info.point_world.x, info.point_world.y,
                             info.point_world.z},
        detail::to_f(info.normal));
    info.factors = surface_factors(info.sample, cfg);
    info.walkable = info.normal.y >= cos_slope;
    out = info;
    return ok_status();
  };

  // Rest separation for a ground contact: skin above the
  // surface, reduced by sinkage on deformable surfaces (the
  // capsule rests sunk into the surface layer).
  auto rest_separation = [&](const GroundInfo& info) {
    return skin - info.factors.sinkage_m;
  };
  auto in_rest_band = [&](const GroundInfo& info, double tol) {
    const double rest = rest_separation(info);
    return info.separation <= rest + tol + 1e-9 &&
           info.separation >= rest - tol - 1e-9;
  };

  // Edge support: a supporting-but-nonwalkable contact (capsule
  // resting on a step edge, diagonal normal) counts as ground
  // when a walkable top face exists within one step height of
  // the support point in the travel direction. Without this,
  // step-up lands on the edge and the slope branch slides the
  // capsule back off: the edge contact angle exceeds the slope
  // limit even though the capsule is genuinely supported and
  // the step top is right there. The motor (leg force through
  // the combined edge+face contacts) climbs the remaining arc.
  auto edge_supported = [&](const Vec3d& at,
                            const GroundInfo& support) -> bool {
    if (support.normal.y <= 0.0) return false;
    // Edge geometry: the support point sits at the capsule's
    // periphery (sphere-on-edge contact), not under its center
    // (continuous ground/slope contact).
    const double horiz_dist = std::hypot(support.point_world.x - at.x,
                                         support.point_world.z - at.z);
    if (horiz_dist < 0.5 * record.footprint_radius_m) return false;
    std::vector<Vec3d> dirs;
    const Vec3d wish_h{record.input.wish_velocity.x, 0.0,
                       record.input.wish_velocity.z};
    const Vec3d vel_h{record.own_velocity[0], 0.0, record.own_velocity[2]};
    if (wish_h.length() > 1e-9) {
      dirs.push_back(wish_h * (1.0 / wish_h.length()));
    } else if (vel_h.length() > 1e-9) {
      dirs.push_back(vel_h * (1.0 / vel_h.length()));
    } else {
      dirs = {Vec3d{1.0, 0.0, 0.0}, Vec3d{-1.0, 0.0, 0.0},
              Vec3d{0.0, 0.0, 1.0}, Vec3d{0.0, 0.0, -1.0}};
    }
    const double fwd_dist = record.footprint_radius_m * 0.9;
    const double probe_len = record.bottom_offset_m + cfg.step_height_m +
                             skin + kMaxSinkageM + 0.05;
    for (const Vec3d& dir : dirs) {
      std::optional<GroundInfo> fwd;
      if (Status status = probe_ground(at + dir * fwd_dist, probe_len, fwd);
          !status) {
        return false;
      }
      // The forward surface must be a flatter top face than the
      // support contact: on a continuous slope the forward
      // probe sees the same slope normal, which is slope
      // contact, not a step edge.
      if (fwd.has_value() && fwd->walkable &&
          fwd->normal.y > support.normal.y + 0.05 &&
          std::abs(fwd->point_world.y - support.point_world.y) <=
              cfg.step_height_m + 0.02) {
        return true;
      }
    }
    return false;
  };

  // Ground snap covers at least one step height so stepping
  // down a maximum step stays grounded instead of becoming a
  // fall + landing (design section 4).
  const double snap_tol = std::max(cfg.snap_distance_m, cfg.step_height_m);
  std::optional<GroundInfo> ground;
  {
    const double probe_dist =
        skin + (was_grounded && !jump ? snap_tol : kGroundToleranceM) +
        kMaxSinkageM;
    if (Status status = probe_ground(pos, probe_dist, ground); !status) {
      hold_position(true, status.error().code);
      return;
    }
  }
  bool grounded_now = false;
  bool slope_now = false;
  if (ground.has_value()) {
    const double tol = (was_grounded && !jump) ? snap_tol : kGroundToleranceM;
    if (in_rest_band(*ground, tol)) {
      if (was_grounded && !jump &&
          (!ground->walkable || record.edge_support_active) &&
          edge_supported(pos, *ground)) {
        ground->edge_support = true;
        grounded_now = true;
      } else if (ground->walkable) {
        grounded_now = true;
      } else {
        slope_now = true;
      }
    }
  }

  // --- Carry velocity --------------------------------------------------------
  Vec3d carry{};
  if ((grounded_now || slope_now) && ground.has_value()) {
    carry = ground->point_velocity(ground->point_world);
    if (ground->sample.has_surface_velocity) {
      carry += detail::to_d(ground->sample.surface_velocity);
    }
  }

  // --- Velocity update -------------------------------------------------------
  Vec3d v = to_vec3d(record.own_velocity);
  // E-006: downward own velocity at phase start. A character
  // materializing at a resting pose (teleport arrival) reports
  // this as its landing impact; a descending character reports
  // the integrated fall speed (see the Landed block).
  const double arrival_vy = v.y;
  Vec3d wish{record.input.wish_velocity.x, 0.0, record.input.wish_velocity.z};
  bool jumped = false;
  const double wish_len = wish.length();
  // E-006: an externally written upward own velocity (teleport
  // Set/Preserve, apply_character_impulse) leaves the ground
  // instead of being projected away by the grounded motor or
  // the slope projection. Ground carry folds into own velocity
  // (momentum transfer at liftoff); the airborne branch then
  // integrates gravity. Jump requests keep the grounded jump
  // path below.
  if (grounded_now && ground.has_value() && !jump &&
      v.dot(ground->normal) > 0.0) {
    v += carry;
    carry = Vec3d{};
    grounded_now = false;
  } else if (slope_now && ground.has_value() &&
             v.dot(ground->normal) > 0.0) {
    v += carry;
    carry = Vec3d{};
    slope_now = false;
  }
  if (grounded_now && ground.has_value()) {
    const Vec3d n = ground->normal;
    const SurfaceFactors& factors = ground->factors;
    const double cos_theta = clampd(n.y, 0.0, 1.0);
    Vec3d wish_plane = wish - n * wish.dot(n);
    const double wish_plane_len = wish_plane.length();
    if (wish_plane_len > factors.effective_max_speed && wish_plane_len > 0.0) {
      wish_plane = wish_plane * (factors.effective_max_speed / wish_plane_len);
    }
    const Vec3d v_plane0 = v - n * v.dot(n);
    const Vec3d gravity_vec{0.0, -g, 0.0};
    const Vec3d gp_plane = gravity_vec - n * gravity_vec.dot(n);
    const double static_capacity =
        factors.mu_static * g * cos_theta * factors.support_factor;
    const double kinetic_rate =
        factors.mu_dynamic * g * cos_theta * factors.support_factor;
    Vec3d v_plane;
    if (wish_len < 1e-9 && !ground->edge_support &&
        gp_plane.length() <= static_capacity) {
      // Static friction holds the slope: gravity does not slide
      // the character; existing motion decays kinetically.
      v_plane = approach(v_plane0, Vec3d{}, kinetic_rate * dt);
    } else {
      v_plane = v_plane0 + gp_plane * dt;
      const Vec3d delta = wish_plane - v_plane;
      const bool accelerating =
          delta.dot(v_plane) > 0.0 || v_plane.length() < wish_plane.length();
      // Edge support: the motor drives through the combined
      // edge+face contacts (leg force), so the single-contact
      // friction cone of the diagonal edge normal does not cap
      // the climb; the full motor budget applies.
      const double rate =
          ground->edge_support
              ? cfg.max_acceleration_mps2
              : (accelerating
                     ? std::min(cfg.max_acceleration_mps2, static_capacity)
                     : kinetic_rate);
      v_plane = approach(v_plane, wish_plane, rate * dt);
    }
    v = v_plane;
    if (jump) {
      v.y += cfg.jump_speed_mps;
      jumped = true;
      grounded_now = false;
    } else {
      // Ground stick: a minimum into-ground speed keeps contact
      // over convex crests; the sweep/snap absorbs it (design
      // section 4). The stick is applied along -normal, never
      // along -Y: a -Y stick has a downhill tangential
      // component on slopes that the slide would convert into
      // creep, defeating static friction hold.
      v -= n * cfg.stick_speed_mps;
    }
  } else if (slope_now && ground.has_value()) {
    const Vec3d n = ground->normal;
    const SurfaceFactors& factors = ground->factors;
    const double cos_theta = clampd(n.y, 0.0, 1.0);
    Vec3d v_plane = v - n * v.dot(n);
    const Vec3d gravity_vec{0.0, -g, 0.0};
    const Vec3d gp_plane = gravity_vec - n * gravity_vec.dot(n);
    v_plane += gp_plane * dt;
    const double sp = v_plane.length();
    if (sp > 0.0) {
      const double friction =
          factors.mu_dynamic * g * cos_theta * factors.support_factor * dt;
      v_plane -= v_plane * (std::min(sp, friction) / sp);
    }
    v = v_plane;
    // Air control: accelerate-only along the wish direction.
    // Approaching the wish velocity vector would brake an
    // existing slide (wish = 0 would cancel downhill motion),
    // which is not air control but a hidden friction force.
    if (wish_len > 1e-9) {
      const Vec3d wish_dir = wish * (1.0 / wish_len);
      const double wish_speed = std::min(wish_len, cfg.max_speed_mps);
      const double proj = v.x * wish_dir.x + v.z * wish_dir.z;
      if (proj < wish_speed) {
        const double add =
            std::min(cfg.air_acceleration_mps2 * dt, wish_speed - proj);
        v.x += wish_dir.x * add;
        v.z += wish_dir.z * add;
      }
    }
    if (jump) ++record.jump_requests_ignored;
  } else {
    v.y -= g * dt;
    if (v.y < -cfg.max_fall_speed_mps) v.y = -cfg.max_fall_speed_mps;
    // Air control: accelerate-only along the wish direction
    // (see the slope branch; never brakes existing motion).
    if (wish_len > 1e-9) {
      const Vec3d wish_dir = wish * (1.0 / wish_len);
      const double wish_speed = std::min(wish_len, cfg.max_speed_mps);
      const double proj = v.x * wish_dir.x + v.z * wish_dir.z;
      if (proj < wish_speed) {
        const double add =
            std::min(cfg.air_acceleration_mps2 * dt, wish_speed - proj);
        v.x += wish_dir.x * add;
        v.z += wish_dir.z * add;
      }
    }
    if (jump) ++record.jump_requests_ignored;
  }
  const Vec3d total_velocity = v + carry;

  // --- Sweep-and-slide -------------------------------------------------------
  std::map<BodyId, bool> contacted;
  auto handle_contact = [&](const CastHit& hit) {
    const Candidate& candidate = *hit.candidate;
    const bool first = contacted.find(candidate.id) == contacted.end();
    contacted[candidate.id] = true;
    if (!first) return;
    ++record.contacts_total;
    ++character_contacts_total_;
    const double closing =
        -(total_velocity - candidate.point_velocity(hit.point_world))
             .dot(hit.normal);
    if (candidate.type == BodyType::Dynamic &&
        candidate.resolved.mode == CharacterInteractionMode::Push) {
      const double impulse = std::min(
          static_cast<double>(candidate.resolved.impulse_limit_ns),
          cfg.mass_kg * std::max(0.0, closing));
      if (impulse > 0.0) {
        const Vec3d impulse_vec = hit.normal * (-impulse);
        (void)apply_impulse(
            candidate.id, detail::to_f(impulse_vec),
            world::WorldPosition{hit.point_world.x, hit.point_world.y,
                                 hit.point_world.z});
        ++record.pushes_total;
        ++character_pushes_total_;
        record.last_push_impulse_ns = impulse;
        if (candidate.resolved.emit_event) {
          const std::size_t idx = emit_event(CharacterEventKind::Pushed,
                                             candidate.id, hit.point_world,
                                             hit.normal);
          character_events_[idx].impulse_ns = impulse;
          character_events_[idx].closing_speed_mps = closing;
        }
        return;
      }
    }
    if (candidate.resolved.emit_event) {
      const std::size_t idx = emit_event(CharacterEventKind::Contact,
                                         candidate.id, hit.point_world,
                                         hit.normal);
      character_events_[idx].closing_speed_mps = closing;
    }
  };

  Vec3d pos_cur = pos;
  Vec3d remaining = total_velocity * dt;
  bool step_attempted = false;
  bool ceiling_hit = false;
  std::optional<GroundInfo> contact_ground;
  for (std::uint32_t iter = 0; iter < cfg.max_slide_iterations; ++iter) {
    const double dist = remaining.length();
    if (dist < 1e-12) break;
    const Vec3d dir = remaining * (1.0 / dist);
    std::vector<Candidate> candidates;
    if (Status status = gather_candidates(pos_cur, pos_cur + remaining,
                                          skin + 0.05, candidates);
        !status) {
      hold_position(true, status.error().code);
      return;
    }
    std::optional<CastHit> hit;
    if (Status status = cast_segment(pos_cur, dir, dist, candidates, hit);
        !status) {
      hold_position(true, status.error().code);
      return;
    }
    if (!hit.has_value()) {
      pos_cur += remaining;
      remaining = Vec3d{};
      break;
    }
    const Vec3d n = normalized_or_zero(hit->normal);
    const double advance = std::max(0.0, hit->distance - skin);
    pos_cur += dir * advance;
    const Vec3d rem_after = remaining - dir * advance;
    handle_contact(*hit);
    const bool walkable = n.y >= cos_slope;
    if (walkable) {
      GroundInfo info;
      info.body = hit->candidate->id;
      info.distance = hit->distance;
      info.normal = n;
      info.point_world = hit->point_world;
      info.lin_vel = hit->candidate->lin_vel;
      info.ang_vel = hit->candidate->ang_vel;
      info.com = hit->candidate->com;
      info.sample = surface_sample_at(
          hit->candidate->id,
          world::WorldPosition{info.point_world.x, info.point_world.y,
                               info.point_world.z},
          detail::to_f(n));
      info.factors = surface_factors(info.sample, cfg);
      info.walkable = true;
      contact_ground = info;
    }
    if (n.y < kCeilingNormalY && v.y > 0.0) {
      v.y = 0.0;
      ceiling_hit = true;
    }
    // Step-up: once per step, from the contact placement. The
    // blocking contact must lie ahead of the travel direction:
    // a support-edge contact during edge descent has its
    // normal aligned with travel, and stepping up there would
    // undo the descent every step.
    bool stepped = false;
    const Vec3d travel_dir =
        wish_len > 1e-9
            ? wish * (1.0 / wish_len)
            : (Vec3d{total_velocity.x, 0.0, total_velocity.z}.length() > 1e-9
                   ? Vec3d{total_velocity.x, 0.0, total_velocity.z} *
                         (1.0 / Vec3d{total_velocity.x, 0.0, total_velocity.z}
                                    .length())
                   : Vec3d{});
    if (!step_attempted && (grounded_now || slope_now) && !walkable &&
        n.y > kCeilingNormalY && n.dot(travel_dir) < -0.3) {
      step_attempted = true;
      const Vec3d horiz{rem_after.x, 0.0, rem_after.z};
      const double horiz_len = horiz.length();
      if (horiz_len > 1e-9) {
        const Vec3d dir_h = horiz * (1.0 / horiz_len);
        const Vec3d lifted = pos_cur + Vec3d{0.0, cfg.step_height_m + skin, 0.0};
        // Fresh candidates around the lifted segment (the slide
        // gather may miss bodies above the step).
        std::vector<Candidate> step_candidates;
        if (Status status = gather_candidates(
                lifted, lifted + horiz, skin + 0.05, step_candidates);
            !status) {
          hold_position(true, status.error().code);
          return;
        }
        bool clear = true;
        for (const Candidate& candidate : step_candidates) {
          if (!candidate.blocking()) continue;
          double separation = 0.0;
          Vec3d onormal{};
          if (Status status = overlap_at(lifted, candidate, separation, onormal);
              !status) {
            hold_position(true, status.error().code);
            return;
          }
          if (separation < -kResidualPenetrationM) clear = false;
        }
        if (clear) {
          std::optional<CastHit> fwd;
          if (Status status =
                  cast_segment(lifted, dir_h, horiz_len, step_candidates, fwd);
              !status) {
            hold_position(true, status.error().code);
            return;
          }
          const double fwd_advance =
              fwd.has_value() ? std::max(0.0, fwd->distance - skin) : horiz_len;
          if (fwd_advance > 1e-4) {
            const Vec3d stepped_pos = lifted + dir_h * fwd_advance;
            std::optional<GroundInfo> down;
            if (Status status = probe_ground(
                    stepped_pos, cfg.step_height_m + skin + kMaxSinkageM, down);
                !status) {
              hold_position(true, status.error().code);
              return;
            }
            // Landing acceptance: a walkable top face, or a
            // step-edge support (diagonal sphere-on-edge normal
            // with a walkable top within one step height; the
            // edge-support motor climbs the remaining arc). A
            // plain supporting slope normal is NOT accepted:
            // stepping onto a steep slope surface must not
            // convert slide contact into ground. The landed
            // support may also not rise more than one step
            // height above the support the character came from
            // (a taller obstacle is a wall, not a step).
            const double start_support_y =
                ground.has_value() ? ground->point_world.y
                                   : pos.y - record.bottom_offset_m;
            if (down.has_value() &&
                down->point_world.y <=
                    start_support_y + cfg.step_height_m + 0.02 &&
                (down->walkable || edge_supported(stepped_pos, *down))) {
              if (!down->walkable) down->edge_support = true;
              const double gap =
                  down->separation - rest_separation(*down);
              pos_cur = stepped_pos;
              pos_cur.y -= gap;
              contact_ground = down;
              stepped = true;
            }
          }
        }
      }
    }
    if (stepped) {
      remaining = Vec3d{};
      break;
    }
    remaining = rem_after - n * rem_after.dot(n);
    if (!walkable && remaining.y > 0.0) remaining.y = 0.0;
  }

  // --- Final ground determination, snap, landing -----------------------------
  bool grounded_final = false;
  bool slope_final = false;
  std::optional<GroundInfo> final_ground;
  if (!jumped) {
    const double probe_dist =
        skin + (was_grounded ? snap_tol : kGroundToleranceM) + kMaxSinkageM;
    std::optional<GroundInfo> probe;
    if (Status status = probe_ground(pos_cur, probe_dist, probe); !status) {
      hold_position(true, status.error().code);
      return;
    }
    if (probe.has_value()) {
      const double tol = was_grounded ? snap_tol : kGroundToleranceM;
      // E-006: a character moving upward away from the ground
      // (teleport/impulse liftoff) is not grounded; snap must
      // not glue it back. Slope contact survives while the
      // velocity does not separate from the surface.
      const bool liftoff =
          v.y > 0.0 && v.dot(probe->normal) > 0.0;
      if (in_rest_band(*probe, tol) && !liftoff) {
        const double gap = probe->separation - rest_separation(*probe);
        if (was_grounded &&
            (!probe->walkable || record.edge_support_active) &&
            edge_supported(pos_cur, *probe)) {
          probe->edge_support = true;
          pos_cur -= probe->normal * gap;
          grounded_final = true;
          final_ground = probe;
        } else if (probe->walkable) {
          // Settle to the rest separation: close a positive gap
          // downward; a negative gap (sunk deeper than rest)
          // rises back. On deformable surfaces the rest
          // separation is skin - sinkage, so this descends into
          // the surface layer to the sunk rest height.
          pos_cur.y -= gap;
          grounded_final = true;
          final_ground = probe;
        } else {
          // Slope contact: settle along the normal to the rest
          // separation (sinkage applies on deformable slopes).
          pos_cur -= probe->normal * gap;
          slope_final = true;
          final_ground = probe;
        }
      }
    }
    if (!grounded_final && contact_ground.has_value() &&
        contact_ground->walkable && v.y <= 0.0) {
      // A walkable sweep contact this step is ground proof even
      // when the final probe's tolerance band missed (e.g. the
      // contact sits at the probe's lateral edge).
      grounded_final = true;
      final_ground = contact_ground;
    }
  }

  if (grounded_final && !was_grounded) {
    ++record.landings;
    // Descent landing: impact is the integrated fall speed.
    // Arrival landing (ground already in the rest band at
    // phase start, e.g. a teleport commit to a resting pose):
    // the grounded motor has already absorbed the downward
    // velocity, so impact is the arrival speed the character
    // materialized with.
    record.last_landing_impact_mps =
        grounded_now ? std::max(0.0, -arrival_vy) : std::abs(v.y);
    const std::size_t idx = emit_event(
        CharacterEventKind::Landed,
        final_ground.has_value() ? final_ground->body : kInvalidBodyId,
        final_ground.has_value() ? final_ground->point_world : pos_cur,
        final_ground.has_value() ? final_ground->normal : Vec3d{0.0, 1.0, 0.0});
    character_events_[idx].impact_speed_mps = record.last_landing_impact_mps;
    v.y = 0.0;
  }
  if (was_grounded && !grounded_final) {
    emit_event(CharacterEventKind::LeftGround, kInvalidBodyId, pos_cur,
               Vec3d{0.0, 1.0, 0.0});
  }
  if (grounded_final && v.y > 0.0 && !jumped) v.y = 0.0;

  record.grounded = grounded_final;
  record.edge_support_active =
      grounded_final && final_ground.has_value() && final_ground->edge_support;
  record.slope_contact = slope_final;
  record.ceiling_contact = ceiling_hit;
  if (final_ground.has_value() && (grounded_final || slope_final)) {
    record.ground_body = final_ground->body;
    record.ground_normal = detail::to_f(final_ground->normal);
    record.ground_slope_degrees =
        std::acos(clampd(final_ground->normal.y, -1.0, 1.0)) * 180.0 / kPi;
    record.ground_surface_type = final_ground->sample.type;
    if (grounded_final && surface_state_provider_) {
      // Snow compacts underfoot through the same feedback
      // channel as solver contacts (design section 7).
      surface_state_provider_->report_contact_load(
          final_ground->body,
          world::WorldPosition{final_ground->point_world.x,
                               final_ground->point_world.y,
                               final_ground->point_world.z},
          cfg.mass_kg * g * dt, dt);
    }
  } else {
    record.ground_body = kInvalidBodyId;
    record.ground_slope_degrees = 0.0;
  }
  record.own_velocity = from_vec3d(v);
  record.carry_velocity = from_vec3d(carry);

  // Ignore-policy overlaps: pass-through bodies never block, but
  // overlap still reports contact when the policy enables it
  // (design section 6.2).
  {
    std::vector<Candidate> candidates;
    if (Status status = gather_candidates(pos_cur, pos_cur, skin + 0.05,
                                          candidates);
        status) {
      for (const Candidate& candidate : candidates) {
        if (candidate.blocking() || !candidate.resolved.emit_event) continue;
        if (contacted.find(candidate.id) != contacted.end()) continue;
        double separation = 0.0;
        Vec3d normal{};
        if (Status ostatus = overlap_at(pos_cur, candidate, separation, normal);
            !ostatus) {
          ++record.query_failures;
          ++character_query_failures_total_;
          const std::size_t idx = emit_event(CharacterEventKind::QueryFailed,
                                             candidate.id, pos_cur, normal);
          character_events_[idx].error_code = ostatus.error().code;
          continue;
        }
        if (separation <= 0.0) {
          contacted[candidate.id] = true;
          ++record.contacts_total;
          ++character_contacts_total_;
          const double closing =
              -(total_velocity - candidate.point_velocity(pos_cur)).dot(normal);
          const std::size_t idx = emit_event(CharacterEventKind::Contact,
                                             candidate.id, pos_cur, normal);
          character_events_[idx].closing_speed_mps = closing;
        }
      }
    }
  }

  // --- Write-back --------------------------------------------------------------
  body.desc.position = world::WorldPosition{pos_cur.x, pos_cur.y, pos_cur.z};
  if (world::chunk_of(body.desc.position) != body.home_region) {
    body.migration_pending = true;
  }
  const Vec3d actual = (pos_cur - detail::to_d(start_pos)) * (1.0 / dt);
  body.desc.linear_velocity = detail::to_f(actual);
  record.actual_velocity = from_vec3d(actual);
  ++record.steps_moved;
}

}  // namespace wf::physics
